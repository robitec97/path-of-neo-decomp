// Overlays.h - the game's HUD and menu overlays: Louie UI "files" (screens)
// with game-side behaviour (functions 0x000F5DB3-0x000F9BBB, between the WAD
// file loader and the code that allocates "gooptrs").
//
// File name unknown (no __FILE__ string; "Overlays.cpp" is a hypothesis after
// the class names). One translation unit: the classes' methods interleave in
// .text, their vftables, strings and RTTI type descriptors form one run of
// .rdata (0x0029E07C-0x0029EA13) and .data (0x002D5D88-0x002D5FB4), and their
// statics one run of BSS (0x0030B8F8-0x0030B9D7). The factory that creates the
// overlays by file id is in Z:\M3\Code\Louie\LouieManager.cpp (0x0014501B).
//
// Class names and bases from RTTI (every overlay derives from LouieFile, whose
// LouieLayerGroup base sits at +4). Method names come from messages where they
// exist (Update, OnStop, CalculatePotentialHealthBarWidth, ChangeCurrentWeapon,
// ShowStaticPopupMessage, ShowChoicePrompt); every other name is descriptive.
// The LouieFile slot names are hypotheses from the overriders' behaviour and the
// manager's calls (slot 2 is called after a file is started, slot 3 decides
// whether it may be stopped, slot 4 runs when its animation ends).
#pragma once
#include <pon/pon.h>

#include "Matrix/Shared/General/SX3Player.h"
#include "SU/SUList.h"
#include "SU/SU_LinkList.h"
#include "SU/SUString.h"
#include "unknown/GamePointers.h"
#include "unknown/SUTree.h"

// ==== the Louie library (Z:\M3\Code\Louie\, not reconstructed) =================================

// A Louie variable ("hook value") as stored in the file's lists: the value at +4.
template <class T>
struct LouieVar {
    s32 m_id;   // 0x00 (hypothesis)
    T value;    // 0x04
    s32 m_08;
};
typedef LouieVar<s32> LouieIntVar;
typedef LouieVar<SUString> LouieStringVar;
typedef LouieVar<f32> LouieFloatVar;
PON_SIZE(LouieIntVar, 0x0C);
PON_SIZE(LouieStringVar, 0x0C);

// SUList members emitted in this file (SUList.h; see Overlays.cpp).
template <> s32 SUList<LouieIntVar>::GetTotalCount();                         // 0x000F6A20
template <> s32 SUList<LouieStringVar>::GetTotalCount();                      // 0x000F6A36
template <> s32 SUList<SX3PlayerGoal>::GetTotalCount();                       // 0x000F8D65
template <> SUList<LouieIntVar>::Node* SUList<LouieIntVar>::GetAt(u32 index);   // 0x000F9233

// Iterator over an SUTree-based container (node payload from +0x10): Begin()
// moves to the leftmost node, Next(0) to the in-order successor (Begin when at
// NULL). Names descriptive.
struct LouieTreeIter {
    SUTreeNode* m_node;
    void* m_tree;

    void Begin();          // 0x0013C5D0
    void Next(s32 a1);     // 0x0013FFAC
};

// A Louie object ("layer"; 0x0013A465 returns the payload of a tree node + 0x14).
// Objects are tree payloads (node + 0x14) of their parent's child tree.
struct LouieObject {
    u8 m_00[0x28];
    SUString m_name;         // 0x28
    u8 m_2C[0x34 - 0x2C];
    u32 m_34;                // 0x34: bit 0 tested by the reticle (hypothesis: visible)
    u8 m_38[0x3C - 0x38];
    u8 m_children[0x0C];     // 0x3C: tree of child objects (iterated with LouieTreeIter)
    u8 m_48[0xBC - 0x48];
    struct LouieLabel* m_labels;   // 0xBC: named frame labels
};
PON_OFFSET(LouieObject, m_name, 0x28);
PON_OFFSET(LouieObject, m_children, 0x3C);
PON_OFFSET(LouieObject, m_labels, 0xBC);

// A render object (pointer at +0x18 of a node of an object's render tree, +0x2C).
struct LouieRenderObject {
    u8 m_00[0x14];
    s32 m_type;              // 0x14: 2 = button icon
    u8 m_18[0x1C - 0x18];
    s32 m_material;          // 0x1C
    u8 m_20[0x3C - 0x20];
    u32 m_colour;            // 0x3C: ARGB
    u8 m_40[0x54 - 0x40];
    u32 m_buttons;           // 0x54: pad buttons the icon shows (one bit each)

    void GetColour(f32* c0, f32* c1, f32* c2, f32* c3);     // 0x00145F36
    void SetColour(f32 c0, f32 c1, f32 c2, f32 c3);         // 0x00146C9C
};
PON_OFFSET(LouieRenderObject, m_colour, 0x3C);
PON_OFFSET(LouieRenderObject, m_buttons, 0x54);

// A colour as four floats in ARGB order (0x0010FEA4 unpacks a packed ARGB value;
// ToARGB clamps to 0..1 and packs). Class name unknown.
struct HudColour {
    f32 m_c[4];

    HudColour(u32 argb);     // 0x0010FEA4
    u32 ToARGB();            // 0x000F6A4C
};

// An entry of the file's button tree (+0x15C): name at +8, material at +0x10.
struct LouieButton {
    u8 m_00[0x10];
    s32 m_material;          // 0x10

    void GetName(char* buffer);   // 0x00138922: strcpy of +8
};

// The tree-map instance with Find emitted here (0x000F7E2F): node payload key
// at +0x10 (0x0014078A looks it up).
struct LouieMap {
    SUTreeNode* Lookup(s32 key);                         // 0x0014078A
    struct LouieTreeIter* Find(struct LouieTreeIter* result, s32 key);   // 0x000F7E2F
};

// A counted SUTree container (0x000A8DC3 sums +0xC over the blocks chained at +0x14).
struct LouieTree {
    s32 GetTotalCount();     // 0x000A8DC3
};

// The data of a Louie hook (LoadSaveManager.h: LouieHookData).
struct HudHookData {
    u8 m_00[0x0C];
    s32 m_valueId;           // 0x0C
    s32 m_eventId;           // 0x10
};

// The pad a file's Update gets (0x0003A84C tests a button by index).
struct LouiePad {
    u8 IsPressed(s32 button);     // 0x0003A84C: the callers test AL only
};

// A named frame label of a Louie object (list at +0xBC).
struct LouieLabel {
    LouieLabel* m_next;      // 0x00
    u32 m_04;
    SUString m_name;         // 0x08
    s32 m_value;             // 0x0C
};

// A named label of a file's own list (+0xDC): "fmvdone", "fmvready".
struct LouieFileLabel {
    SUString m_name;         // 0x00
    s16 m_value;             // 0x04
    u8 m_06[0x0C - 0x06];
    LouieFileLabel* m_next;  // 0x0C
};

// A (key, value) pair of the file's table at +0x21C (weapon icons, NPC icons).
struct LouiePair {
    s32 m_key;
    s32 m_value;
};

// The group of render objects the file shows now (+0x1EC); +0x64 its name.
struct LouieGroup {
    u8 m_00[0x64];
    const char* m_name;      // 0x64
};

// A file's movie list (+0x1F0): records of 0xE4 bytes (0x000A8DD9 indexes them).
struct LouieMovie {
    u8 m_00[0x24];
    u32 m_flags;             // 0x24: 0x100 has materials; 0x4000 set by MarkMoviesLooping
    u8 m_28[0x2C - 0x28];
    s32 m_materialCrc;       // 0x2C
    u8 m_30[0x54 - 0x30];
    u32 m_materialCount;     // 0x54
};
struct LouieMovieMaterial {
    u8 m_00[0x20];
    u32 m_flags;             // 0x20: 0x200 tested, 0x4000 set
};
struct LouieMovieList {
    u8 m_00[0x74];
    s32 m_count;             // 0x74

    LouieMovie* GetMovie(s32 index, s32 a2);   // 0x000A8DD9 (index past the end gives movie 0)
};
// The material list behind a movie (0x000A896F reads +0xC0[index]).
LouieMovieMaterial* __thiscall LouieMovie_GetMaterial_000A896F(LouieMovie* movie, u32 index);

class LouieFile {
public:
    LouieFile();                            // 0x0013B110
    virtual ~LouieFile();                   // 0x0013C168
    virtual void Update(LouiePad* pad);     // slot 1, 0x0013B255: animates while +0x204 is set
    virtual void OnStart();                 // slot 2, 0x00023ECD (empty)
    virtual BOOL OnStop();                  // slot 3, 0x000D4240 (returns TRUE)
    virtual void OnFinished();              // slot 4, 0x00138582: restarts (flag 0x400) or deactivates
    virtual void OnUpdateControllerConfig();  // slot 5, 0x001384FB ("LouieFile::OnUpdateControllerConfig failed!")
    virtual void vf06();                    // slot 6, 0x00023ECD
    virtual void vf07();                    // slot 7, 0x00023ECD

    s32* GetHookValue(s32 index);           // 0x001396D9: int variable (list +0x17C)
    f32* GetFloatHookValue(s32 index);      // 0x001396EE: float variable (list +0x1BC)
    void SendEvent(s32 event, s32 a2);      // 0x00139A0F
    LouieObject* FindObject(s32 id);        // 0x0013A465
    void SetActive(BOOL active);            // 0x001384DA
    void Restart_001398EC(s32 a1);          // 0x001398EC
    void Animate_0013AA36(LouiePad* pad);   // 0x0013AA36 (what Update runs while +0x204 is set)
    s32 GetMaterial_0013C2F7(s32 index);    // 0x0013C2F7: (+0x54)[index] for index 0..21

    u8 m_004[0x30 - 0x04];
    f32 m_30;                               // 0x030 (hypothesis: position y)
    u8 m_034[0x38 - 0x34];
    f32 m_38;                               // 0x038 (hypothesis: position x)
    u8 m_03C[0x40 - 0x3C];
    u8 m_objects[0x14];                     // 0x040: tree of the file's objects
    u8 m_054[0xDC - 0x54];
    LouieFileLabel* m_labels;               // 0x0DC
    u8 m_0E0[0x15C - 0xE0];
    u8 m_buttonMap[0x20];                   // 0x15C: tree of button names (payload +0x10 id, +0x08 name)
    SUList<LouieIntVar> m_intVars;          // 0x17C
    SUList<LouieStringVar> m_stringVars;    // 0x19C
    SUList<LouieFloatVar> m_floatVars;      // 0x1BC
    u8 m_1DC[0x1EC - 0x1DC];
    LouieGroup* m_currentGroup;             // 0x1EC
    LouieMovieList* m_movies;               // 0x1F0
    f32 m_offsetX;                          // 0x1F4
    f32 m_offsetY;                          // 0x1F8
    u8 m_1FC[0x200 - 0x1FC];
    u32 m_200;                              // 0x200: bit 1 set while a weapon switch is shown
    u8 m_204[0x208 - 0x204];
    s32 m_fileId;                           // 0x208: set by the factory (0x0014501B)
    s32 m_fileSubId;                        // 0x20C
    u8 m_210[0x21C - 0x210];
    LouiePair* m_pairs;                     // 0x21C
    u8 m_220[0x224 - 0x220];
    s32 m_pairCount;                        // 0x224
    u8 m_228[0x250 - 0x228];
    s32 m_250;                              // 0x250: (hypothesis) frame rate of the file
    u8 m_254[0x25C - 0x254];
    u32 m_flags;                            // 0x25C: 1 active, 0x20 (set when it should go)
    u8 m_260[0x2C0 - 0x260];
};
PON_OFFSET(LouieFile, m_objects, 0x40);
PON_OFFSET(LouieFile, m_labels, 0xDC);
PON_OFFSET(LouieFile, m_buttonMap, 0x15C);
PON_OFFSET(LouieFile, m_intVars, 0x17C);
PON_OFFSET(LouieFile, m_stringVars, 0x19C);
PON_OFFSET(LouieFile, m_floatVars, 0x1BC);
PON_OFFSET(LouieFile, m_currentGroup, 0x1EC);
PON_OFFSET(LouieFile, m_movies, 0x1F0);
PON_OFFSET(LouieFile, m_fileId, 0x208);
PON_OFFSET(LouieFile, m_pairs, 0x21C);
PON_OFFSET(LouieFile, m_pairCount, 0x224);
PON_OFFSET(LouieFile, m_250, 0x250);
PON_OFFSET(LouieFile, m_flags, 0x25C);
PON_SIZE(LouieFile, 0x2C0);

// The game options the manager keeps (manager + 0x1F0; written to the "PON
// Settings" file by CLoadSaveManager). Names of the fields unknown.
struct LouieOptions {
    u8 m_00[0x30];
    s32 m_30;                // 0x220: 0..100 (sound volume, channel 1)
    s32 m_34;                // 0x224: 0..100 (sound volume, channels 0, 5, 2, 3, 6)
    s32 m_38;
    s32 m_3C;                // 0x22C: 0..100 (sound volume, channel 4)
    s32 m_40;                // 0x230: 0..11
    s32 m_44;                // 0x234: flag
    s32 m_48;                // 0x238: flag
    s32 m_4C;                // 0x23C: flag
    s32 m_50;
    s32 m_54;                // 0x244: flag
    u8 m_58[0x64 - 0x58];
    s32 m_64;                // 0x254
    s32 m_68;
    s32 m_6C;                // 0x25C: flag
    s32 m_70;                // 0x260: 1..100
    s32 m_74;                // 0x264: 1..100
    s32 m_78;                // 0x268: flag (vibration, hypothesis: 0x00144839)
    s32 m_7C;
    s32 m_80;                // 0x270: flag
    s32 m_84;                // 0x274: flag
    s32 m_88;                // 0x278: flag
};
PON_OFFSET(LouieOptions, m_88, 0x88);

class CChoicePromptOverlay;
class CReticleOverlay;
class CPauseMenuOverlay;
class CWeaponSelectorOverlay;
class CSubtitleOverlay;
class CLoadSaveManager;

// The Louie manager (pointer at 0x002EFB4C; its file factory 0x0014501B is in
// LouieManager.cpp, hence the name). Only what this file uses.
class LouieManager {
public:
    LouieFile* FindFile(s32 id, s32 subId);                   // 0x00144DA7
    LouieFile* LoadFile(s32 id, s32 subId);                   // 0x00145551: finds or creates
    void StartFile(LouieFile* file, s32 mode, s32 start);     // 0x00145A2D
    void StopFile(LouieFile* file);                           // 0x00145AB5
    void Pause(s32 resume);                                   // 0x00145886: counted pause / resume
    void ReleaseFocus_001459D3(LouieFile* file);              // 0x001459D3
    void SetVibration_00144839(s32 on);                       // 0x00144839

    CChoicePromptOverlay* m_choicePrompt;     // 0x000
    CReticleOverlay* m_reticle;               // 0x004
    s32 m_reticleType;                        // 0x008: 1 = none (CReticleOverlay::Update)
    CPauseMenuOverlay* m_pauseMenu;           // 0x00C
    CWeaponSelectorOverlay* m_weaponSelector; // 0x010
    CSubtitleOverlay* m_subtitles;            // 0x014
    u8 m_018[0x20 - 0x18];
    u8 m_loadSave[0x24 - 0x20];               // 0x020: the CLoadSaveManager (LoadSaveManager.h)
    u8 m_24;
    u8 m_25;                                  // 0x025: bit 1 set while an FMV file runs
    u8 m_026[0x1F0 - 0x26];
    LouieOptions m_options;                   // 0x1F0
};
PON_OFFSET(LouieManager, m_25, 0x25);
PON_OFFSET(LouieManager, m_options, 0x1F0);

// Static helpers of the manager: the weapon selector (+0x10, 0x00144A1D), a
// file found and shut (0x00145DBD), file 4 (0x00144F56), load and start
// (0x00145B7C). All of them do nothing while the HUD is off
// (debugsettings+0x2E8).
CWeaponSelectorOverlay* LouieManager_GetWeaponSelector_00144A1D();
void LouieManager_StopFileById_00145DBD(s32 id, s32 subId);
LouieFile* LouieManager_FindFile4_00144F56();
LouieFile* LouieManager_ShowFile_00145B7C(s32 id, s32 subId);

extern LouieManager* g_louieManager_002EFB4C;

// ==== the game ===================================================================================

// The actors as the HUD sees them (other files: WeaponStats.h WeaponActor,
// SX3Player.h SX2Actor).
struct HudActorDesc {
    u8 m_00[0x28];
    s32 m_category;          // 0x28: 0x1E is never dual-wielded
    s32 m_weaponType;        // 0x2C: 0xB0 has a special icon
};
struct HudActorAI {
    u8 m_000[0x5D5];
    u8 m_5D5;                // 0x5D5: bit 1 hides the NPC health bar
};
struct HudWeaponStats {
    u8 m_00[0x2C];
    s32 m_clipSize;          // 0x2C
    s32 m_30;
    s32 m_34;                // 0x34: (reticle) range or spread
    u8 m_38[0x40 - 0x38];
    s32 m_range;             // 0x40: the reticle's range
};
struct HudWeaponFX {
    u8 m_00[0x14];
    f32 m_14;                // 0x14: > 0 for guns with a spread reticle
    u8 m_18[0x128 - 0x18];
    HudWeaponStats* m_stats; // 0x128
};
struct HudBrainStats { u8 m_00[0x16C]; void* m_16C; };
struct HudTargetInfo {
    u8 m_00[0x04];
    s32 m_04;
    s32 m_08;
};
struct HudFocusInfo { u8 m_00[0xAA]; s8 m_stage; };   // 0x000AF102's result
struct HudSpreadInfo { u8 m_00[0x64]; f32 m_scale; };
struct HudActor {
    u8 m_000[0x88];
    u32 m_flags88;           // 0x088: 0x10 dead (hypothesis)
    u8 m_08C[0x144 - 0x8C];
    HudActorDesc* m_desc;    // 0x144
    s32 m_type;              // 0x148
    u8 m_14C[0x178 - 0x14C];
    HudActorAI* m_ai;        // 0x178
    u8 m_17C[0x3C0 - 0x17C];
    f32 m_health;            // 0x3C0
    f32 m_potentialHealth;   // 0x3C4
    u8 m_3C8[0x3D0 - 0x3C8];
    f32 m_focus;             // 0x3D0
    f32 m_maxFocus;          // 0x3D4
    u8 m_3D8[0x3E0 - 0x3D8];
    HudTargetInfo* m_target; // 0x3E0
    u8 m_3E4[0x3E8 - 0x3E4];
    HudSpreadInfo* m_spread; // 0x3E8
    u8 m_3EC[0x3F4 - 0x3EC];
    HudBrainStats* m_3F4;    // 0x3F4
    HudActor* m_owner;       // 0x3F8
    u8 m_3FC[0x400 - 0x3FC];
    s32 m_400;               // 0x400
    u8 m_404[0x43C - 0x404];
    HudWeaponFX* m_weaponFX; // 0x43C
    u8 m_440[0x4C8 - 0x440];
    u8 m_4C8;                // 0x4C8: 4 and 8 tested
};
PON_OFFSET(HudActor, m_health, 0x3C0);
PON_OFFSET(HudActor, m_target, 0x3E0);
PON_OFFSET(HudActor, m_owner, 0x3F8);
PON_OFFSET(HudActor, m_weaponFX, 0x43C);
PON_OFFSET(HudActor, m_4C8, 0x4C8);

// ==== the overlays ===============================================================================

// Overlay without game code of its own (file id 0x91 is signalled by 0x000F5DE0;
// hypothesis: the "interact" prompt). Its destructor and scalar deleting
// destructor are the ones the linker shares between all overlays without one.
class CInteractOverlay : public LouieFile {
public:
    CInteractOverlay();                          // 0x000F5DCE
    virtual ~CInteractOverlay();                 // 0x000F6842 (folded: every trivial overlay)
    virtual void OnFinished();                   // 0x000F66A0 (folded: CHealthBar, CFocusBar)
};
PON_SIZE(CInteractOverlay, 0x2C0);

// A queued subtitle: text id (-2 = free, -1 = cancelled) and frames shown.
struct SubtitleEntry {
    s16 m_textId;
    s16 m_frames;
};

class CSubtitleOverlay : public LouieFile {
public:
    CSubtitleOverlay();                          // 0x000F6B21
    virtual void Update(LouiePad* pad);                 // 0x000F5F31
    virtual void OnFinished();                   // 0x000F5FD5

    void ClearQueue();                           // 0x000F5E1E
    BOOL IsQueueEmpty();                         // 0x000F5E45
    void Queue(s32 textId);                      // 0x000F5E5D
    void Pop();                                  // 0x000F5EA9
    void Cancel(s32 textId);                     // 0x000F5EDC
    void Reset();                                // 0x000F5FB4
    void OnSubtitle(s32 textId, BOOL show);      // 0x000F7EA3
    s32 FindTextValue(s32 key);                  // 0x000F746B (does not use `this`)
    BOOL IsTextForced(s32 textId);               // 0x000F7E56 (does not use `this`)

    u8 m_read;                                   // 0x2C0
    u8 m_write;                                  // 0x2C1
    SubtitleEntry m_queue[5];                    // 0x2C2
};
PON_OFFSET(CSubtitleOverlay, m_queue, 0x2C2);
PON_SIZE(CSubtitleOverlay, 0x2D8);

class CHealthBarOverlay : public LouieFile {
public:
    CHealthBarOverlay();                         // 0x000F6B3A
    virtual void Update(LouiePad* pad);                 // 0x000F6C23
    virtual void OnStart();                      // 0x000F74CE
    virtual void OnFinished();                   // folded with CInteractOverlay's (0x000F66A0)

    void Init();                                 // 0x000F5FF8
    x87 ScaleMaxHealth(f32 maxHealth);           // 0x000F6027
    f32 CalculateHealthBarWidth();               // 0x000F604B
    void SetHealthBarWidth(f32 width);           // 0x000F6125
    void UpdateHealth();                         // 0x000F6148
    void PlayHit(s32 direction);                 // 0x000F6174
    f32 CalculatePotentialHealthBarWidth();      // 0x000F619A
    void SetPotentialHealthBarWidth(f32 width);  // 0x000F623A
    void ReadHitLabels();                        // 0x000F6B53
    static void PlayHitOnHud(s32 direction);     // 0x000F6BE3
    void UpdatePotentialHealth();                // 0x000F6BF7

    f32 m_health;                                // 0x2C0: health shown
    f32 m_potentialHealth;                       // 0x2C4: potential health shown
    f32 m_2C8;
    f32 m_2CC;
    s32 m_hitLabels[4];                          // 0x2D0: left, front, right, behind

    static CHealthBarOverlay* s_instance;        // 0x0030B8FC
};
PON_SIZE(CHealthBarOverlay, 0x2E0);

class CWeaponSelectorOverlay : public LouieFile {
public:
    CWeaponSelectorOverlay();                    // 0x000F6CB3
    virtual void Update(LouiePad* pad);                 // 0x000F804D
    virtual void OnStart();                      // 0x000F7F1A
    virtual void OnFinished();                   // 0x000F6ED3

    void SetHands(BOOL changed, HudActor* right, HudActor* left);    // 0x000F625D
    void ResetState();                           // 0x000F62C2
    BOOL ChangeCurrentWeapon(s32 direction);     // 0x000F62DE
    s32 GetIcon(HudActor* weapon);               // 0x000F6CE0
    void UpdateInventory();                      // 0x000F6D56
    void ShowWeapon(BOOL selected);              // 0x000F6E81
    void SetIconHook(s32 index);                 // 0x000F6F35
    void UpdateSwitchTimer();                    // 0x000F6F58
    void OnWeaponChanged(HudActor** right, HudActor** left, class Inventory* inventory, HudActor* owner,
                         HudActor* selected);   // 0x000F7509 (called through 0x000F7EE8)
    void SetAmmoText(BOOL show);                 // 0x000F759E
    void UpdateAmmo();                           // 0x000F7F41

    s32 m_2C0;                                   // 0x2C0: -1
    s32 m_ammo;                                  // 0x2C4: -1 = none shown
    s32 m_switching;                             // 0x2C8
    u32 m_switchFlags;                           // 0x2CC: 4 switch requested
    HudActor* m_selected;                        // 0x2D0
    s32 m_rightType;                             // 0x2D4
    s32 m_leftType;                              // 0x2D8
};
PON_SIZE(CWeaponSelectorOverlay, 0x2DC);

class CNPCHealthBarOverlay : public LouieFile {
public:
    CNPCHealthBarOverlay();                      // 0x000F6FAE
    virtual ~CNPCHealthBarOverlay();             // 0x000F6FDE
    virtual void Update(LouiePad* pad);                 // 0x000F7622
    virtual void OnStart();                      // 0x000F704C
    virtual BOOL OnStop();                       // 0x000F63DB

    static void ResetCount();                    // 0x000F63F4
    void UpdatePosition();                       // 0x000F6410
    static void Hide(s32 slot);                  // 0x000F64A2
    void SetFlag8(BOOL on);                      // 0x000F64BA
    static void Show(s32 actorA, s32 actorB, s32 icon, s32 slot);   // 0x000F64E2
    void UpdateIcon();                           // 0x000F6FF7
    s32 CalculateBarWidth(HudActor* actor);      // 0x000F707E
    static void SetFlag8For(s32 slot, BOOL on);  // 0x000F70E1

    f32 m_health;                                // 0x2C0
    s32 m_stopped;                               // 0x2C4
    s32 m_slot;                                  // 0x2C8: screen position 0..5

    static s32 s_count;                          // 0x0030B900
};
PON_SIZE(CNPCHealthBarOverlay, 0x2CC);

class CReticleOverlay : public LouieFile {
public:
    CReticleOverlay();                           // 0x000F7110
    virtual void Update(LouiePad* pad);                 // 0x000F84D7
    virtual void OnStart();                      // 0x000F721A
    virtual BOOL OnStop();                       // 0x000F655A
    virtual void OnFinished();                   // 0x000F7864

    void SignalHit();                            // 0x000F656D
    BOOL IsLockedOn();                           // 0x000F6589
    x87 GetRangeFraction();                      // 0x000F659B
    s32 GetReticleType();                        // 0x000F65F2
    BOOL UpdateWeapon();                         // 0x000F6664
    static void OnActorHit(HudActor* actor);     // 0x000F7166
    void ShowLockOn();                           // 0x000F71A9
    u32 GetColour();                             // 0x000F71D9
    s32 GetMaxSpread();                          // 0x000F724D
    void StepSpread(s32* spread);                // 0x000F7286
    static void ShowLockOnFromHud();             // 0x000F76DC
    void FindLockOnAnimation();                  // 0x000F7702
    void FindCurves();                           // 0x000F7776
    void SetCurveColour(void* tree, f32 alpha, u32 colour, BOOL setColour);   // 0x000F78AE (tree of objects)
    void UpdateCurveVisibility();                // 0x000F79BD
    void UpdateReticleType();                    // 0x000F7A34
    void FadeCurves();                           // 0x000F8157
    void UpdateCurveAlpha(f32 fraction);         // 0x000F81B8
    void UpdateSpreadCurves();                   // 0x000F8229
    void UpdateCurves(f32 fraction);             // 0x000F84B5

    s32 m_type;                                  // 0x2C0: reticle type shown, -1 none
    s32 m_lockOnFrame;                           // 0x2C4: last frame of "end_lockon_anim"
    s32 m_weaponType;                            // 0x2C8: from GetReticleType
    u32 m_curveFlags;                            // 0x2CC: 1 curves faded in
    HudActor* m_weapon;                          // 0x2D0
    u32 m_colour;                                // 0x2D4
    LouieObject* m_object;                       // 0x2D8
    LouieObject* m_curves[8];                    // 0x2DC: curves, -, heavypistol, glauncher, assrifle, SMG, -, shotgun
};
PON_SIZE(CReticleOverlay, 0x2FC);

class CFocusBarOverlay : public LouieFile {
public:
    CFocusBarOverlay();                          // 0x000F72A0
    virtual void Update(LouiePad* pad);                 // 0x000F8449
    virtual void OnStart();                      // 0x000F82FD
    virtual void OnFinished();                   // folded with CInteractOverlay's (0x000F66A0)

    void Init();                                 // 0x000F66B1
    void SetBackgroundSize(f32 size);            // 0x000F6707
    void SetSize(f32 size);                      // 0x000F674E
    x87 GetStageScale(const s32* hooks);         // 0x000F6795
    x87 GetDefaultSize();                        // 0x000F67E8
    x87 GetBackgroundDefaultSize(f32 a1);        // 0x000F72B9 (argument unused)
    f32 GetSize(f32 focus);                      // 0x000F7315
    void UpdateFocus();                          // 0x000F7A52
    void UpdateBackground();                     // 0x000F7AD7
    void UpdateStage();                          // 0x000F83AF

    f32 m_step;                                  // 0x2C0: 1 / frame rate
    s32 m_stage;                                 // 0x2C4
    s32 m_2C8;
    f32 m_focus;                                 // 0x2CC
    f32 m_maxFocus;                              // 0x2D0
    s32 m_playerStage;                           // 0x2D4
    s32 m_2D8;
    s32 m_2DC;
};
PON_SIZE(CFocusBarOverlay, 0x2E0);

class FMVLouieFile : public LouieFile {
public:
    FMVLouieFile();                              // 0x000F68A9
    virtual void OnStart();                      // 0x000F73EE
    virtual BOOL OnStop();                       // 0x000F692B
    virtual void vf06();                         // 0x000F68D2
    virtual void vf07();                         // 0x000F6913

    void MarkMoviesLooping();                    // 0x000F6941

    s16 m_doneEvent;                             // 0x2C0: label "fmvdone"
    s16 m_readyEvent;                            // 0x2C2: label "fmvready"
    u8 m_fmvFlags;                               // 0x2C4: bit 0
};
PON_SIZE(FMVLouieFile, 0x2C8);

class CFMVOverlay : public FMVLouieFile {
public:
    CFMVOverlay();                               // 0x000F7371
    virtual void Update(LouiePad* pad);                 // 0x000F6847
    virtual void OnStart();                      // 0x000F849E
    virtual BOOL OnStop();                       // 0x000F738A

    void InitSeenIndex();                        // 0x000F687B
    void ShowSubtitleLayer();                    // 0x000F7B01

    s32 m_seenIndex;                             // 0x2C8: word of the "seen" bits (file id >> 5)
};
PON_SIZE(CFMVOverlay, 0x2CC);

class CAnimedInputsOverlay : public LouieFile {
public:
    CAnimedInputsOverlay();                      // 0x000F69BC
    virtual void OnUpdateControllerConfig();     // 0x000F7D5E

    s32 FindMaterial(s32 crc);                   // 0x000F69CE
    void RemapButton(s32* material);             // 0x000F7B55
    void UpdateButtonIcon(struct LouieRenderObject* object, LouieFile* source);   // 0x000F7CC3
};
PON_SIZE(CAnimedInputsOverlay, 0x2C0);

class CPauseMenuOverlay : public LouieFile {
public:
    CPauseMenuOverlay();                         // 0x000F8652
    virtual void OnStart();                      // 0x000F86BC
    virtual BOOL OnStop();                       // 0x000F86D8
    virtual void OnFinished();                   // 0x000F870D

    void Toggle();                               // 0x000F8664 (on any file)
    static void RestartLevel();                  // 0x000F86F7
};
PON_SIZE(CPauseMenuOverlay, 0x2C0);

// A queued prompt (0x30B9C8 list): id and two words of data.
struct PendingPrompt {
    s32 m_id;
    s32 m_data[2];

    PendingPrompt();                             // 0x000F877E
    PendingPrompt(s32 id);                       // 0x000F8798
    bool operator==(const PendingPrompt& other) const { return m_id == other.m_id; }
};
PON_SIZE(PendingPrompt, 0x0C);

// A choice of the choice prompt: text id and event (both -1 when made).
struct ChoiceEntry {
    s32 m_text;
    s32 m_event;

    ChoiceEntry() {
        m_text = -1;
        m_event = -1;
    }
};

class CPromptManager : public LouieFile {
public:
    CPromptManager();                            // 0x000F87B7
    virtual ~CPromptManager();                   // 0x000F9565
    virtual void Update(LouiePad* pad);                 // 0x000F9595
    virtual BOOL OnStop();                       // 0x000F87C9
    virtual void OnFinished();                   // 0x000F957B

    static void SetAnswer(s32 id);               // 0x000F87EB
    void Show(PendingPrompt* prompt);            // 0x000F87F5
    static void ClearPending();                  // 0x000F8FC6
    static void QueuePrompt(s32 id, const s32* data);   // 0x000F9845
    static void QueuePromptNoData(s32 id);       // 0x000F989D

    static s32 s_answer;                         // 0x002D5EEC: -1 none
    static SU_LinkList<PendingPrompt> s_pending; // 0x0030B9C8
};
PON_SIZE(CPromptManager, 0x2C0);

// A static popup message (text id and two arguments).
struct StaticPrompt {
    s32 m_text;
    s32 m_arg0;
    s32 m_arg1;
};

class CStaticPromptOverlay : public LouieFile {
public:
    CStaticPromptOverlay();                      // 0x000F8840
    virtual BOOL OnStop();                       // 0x000F885A

    static void ResetCount();                    // 0x000F8852
    static void ShowStaticPopupMessage(s32 text, const s32* args);   // 0x000F88E7

    static s32 s_count;                          // 0x0030B94C
    static StaticPrompt s_prompts[10];           // 0x0030B950
};
PON_SIZE(CStaticPromptOverlay, 0x2C0);

class CStartScreenManager : public LouieFile {
public:
    CStartScreenManager();                       // 0x000F89B4
    virtual void Update(LouiePad* pad);                 // 0x000F89D2
    virtual void OnStart();                      // 0x000F89D7
    virtual BOOL OnStop();                       // 0x000F89C6
};
PON_SIZE(CStartScreenManager, 0x2C0);

// `final` (not in the original, MSVC 7.1 had no such keyword) only keeps clang
// from storing the vptr in the empty destructor: with a member whose destructor
// has a body (the list's Clear) clang stores it unless the class is final; MSVC
// did not (0x000F9513).
class CChoicePromptOverlay final : public LouieFile {
public:
    CChoicePromptOverlay();                      // 0x000F94BE
    virtual ~CChoicePromptOverlay();             // 0x000F9513
    virtual void OnStart();                      // 0x000F871F
    virtual BOOL OnStop();                       // 0x000F9ABA
    virtual void OnFinished();                   // 0x000F876D

    void SendEventC();                           // 0x000F8756
    void Close();                                // 0x000F8760 (LoadSaveManager.h: LouieFile::Close)
    void ClearChoices();                         // 0x000F8D7B
    void PushState();                            // 0x000F8DA7
    void RefreshDisplay();                       // 0x000F8E12
    void MoveSelection(BOOL up);                 // 0x000F8EDB
    void Select();                               // 0x000F8F69
    void Show();                                 // 0x000F9529
    void AddChoice(s32 text, s32 event);         // 0x000F967D
    void PopState();                             // 0x000F96C1
    void ShowChoicePrompt(const s32* data, s32 size, BOOL push, const s32* extra);   // 0x000F9762
    void ShowYesNo(s32 title);                   // 0x000F9B16
    void ShowDefault(const s32* extra);          // 0x000F9B59

    s32 m_selection;                             // 0x2C0
    s32 m_scroll;                                // 0x2C4
    s32 m_title;                                 // 0x2C8
    s32 m_cancelEvent;                           // 0x2CC
    SU_LinkList<ChoiceEntry> m_choices;          // 0x2D0
    s32 m_letterbox;                             // 0x2E0: letterbox levels taken away, -1 none
    s16 m_stack[100];                            // 0x2E4: saved prompts (title, pairs, -2, cancel)
    u8 m_stackTop;                               // 0x3AC
};
PON_OFFSET(CChoicePromptOverlay, m_choices, 0x2D0);
PON_OFFSET(CChoicePromptOverlay, m_letterbox, 0x2E0);
PON_OFFSET(CChoicePromptOverlay, m_stackTop, 0x3AC);
PON_SIZE(CChoicePromptOverlay, 0x3B0);

// SU_LinkList members emitted in this file (SU_LinkList.h).
template <> SULinkNode<PendingPrompt>* SU_LinkList<PendingPrompt>::Find(const PendingPrompt& value,
                                                                         SULinkNode<PendingPrompt>* after);   // 0x000F924B
template <> SULinkNode<ChoiceEntry>* SU_LinkList<ChoiceEntry>::NewNode(SULinkNode<ChoiceEntry>* prev,
                                                                       SULinkNode<ChoiceEntry>* next, const char* name);   // 0x000F9273
template <> SULinkNode<PendingPrompt>* SU_LinkList<PendingPrompt>::NewNode(SULinkNode<PendingPrompt>* prev,
                                                                           SULinkNode<PendingPrompt>* next,
                                                                           const char* name);   // 0x000F92AE
template <> ChoiceEntry* SU_LinkList<ChoiceEntry>::AddTail(const char* name);       // 0x000F962D
template <> PendingPrompt* SU_LinkList<PendingPrompt>::AddTail(const char* name);   // 0x000F9655
