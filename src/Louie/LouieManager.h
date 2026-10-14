// LouieManager.h - the Louie UI manager (Z:\M3\Code\Louie\LouieManager.cpp,
// 0x001446C0-0x00145DF6): the list of loaded Louie files (screens), the file
// factory, pause / modal bookkeeping, per-frame update and the render pass of
// the files' blit objects.
//
// The manager is one 0x654-byte object (allocated by SX2Game.cpp, pointer at
// 0x002EFB4C). Its first 0x5F0 bytes are a separate class with its own
// out-of-line constructor (0x00144981), destructor (0x001449A9) and reset
// (0x0014495D): the game's overlay pointers and the CLoadSaveManager at +0x20.
// Class names are hypotheses ("LouieManager" after the file name); method names
// are descriptive unless a message names them.
//
// Overlays.h and LoadSaveManager.h have their own partial views of LouieFile and
// of this manager; this header is not meant to be included together with them.
#pragma once
#include <pon/pon.h>

#include "Louie/LouieRenderObject.h"
#include "SU/SU_LinkList.h"
#include "SU/SUString.h"

class sfSerialiser;

// ==== the Louie library (Louie\LouieFile.cpp etc., previous range) ===========================

// SUString (SU/SUString.h) as this file's locals use it: SUString.h defines the
// destructor inline, but the code here calls the out-of-line copy (0x00117479);
// config/symbols.d/LouieManager.tsv maps the view's constructor and destructor.
class LouieString {
public:
    LouieString();                     // 0x00117671 SUString::SUString()
    ~LouieString();                    // 0x00117479 SUString::~SUString()
    SUString* Str() { return (SUString*)this; }
    char* m_str;
};
PON_SIZE(LouieString, 4);

// The pad a file's Update gets (Pad.h's Pad; 0x002EC300 is the object right after
// the five pads of g_pads, the default until a player port is locked).
struct LouiePad {
    void SetRumbleEnabled(u8 on);      // 0x001562C8: stops both motors, stores `on` at +0x10
};

// A string variable node of a file's SUList at +0x19C (the list's head at +0x1A4).
struct LouieStringVarNode {
    s32 m_id;
    SUString m_value;                  // 0x04
};

// A file's layer group (LouieLayerGroup base at +4).
struct LouieLayerGroupView {
    void SetValue_001405C6(s32 value);  // 0x001405C6
};

// The group of render objects a file shows now (+0x1EC).
struct LouieGroupView {
    void Render_00141D69(struct LouieViewport* viewport, s32 a2);   // 0x00141D69
};

// The UI viewport (0x0030F8F0): its render-object tree at +8.
struct LouieViewport {
    u8 m_00[8];
    u8 m_tree[0x0C];                   // 0x08
    void Clear_001484CC();             // 0x001484CC (LouieViewport.cpp)
};

// In-order iterator over an SUTree (Overlays.h LouieTreeIter): node payload at +0x14.
struct LouieTreeIterator {
    struct LouieTreeNodeView* m_node;
    void* m_tree;

    void Begin();                      // 0x0013C5D0
    void Next(s32 a1);                 // 0x0013FFAC
};
struct LouieTreeNodeView {
    u8 m_00[0x14];
    LouieRenderObject* m_object;       // 0x14
};

// A Louie "file" (screen). Virtual slots as Overlays.h names them.
class LouieFile {
public:
    LouieFile();                                  // 0x0013B110
    virtual ~LouieFile();                         // 0: scalar deleting destructor via the vftable
    virtual void Update(LouiePad* pad);           // 1
    virtual void OnStart();                       // 2
    virtual BOOL OnStop();                        // 3
    virtual void OnFinished();                    // 4
    virtual void OnUpdateControllerConfig();      // 5
    virtual void vf06();
    virtual void vf07();

    // Loads the file from `path` (a serialiser over a resource block, or the file itself).
    void Load(SUString* path, s32 a2, s32 a3, const char* a4, sfSerialiser* s);   // 0x0013BBCA
    void SetActive(BOOL active);                  // 0x001384DA
    void SendEvent(s32 event, s32 a2);            // 0x00139A0F
    s32* GetHookValue(s32 id);                    // 0x001396D9
    void Restart_001398EC(s32 a1);                // 0x001398EC
    void SetLinkedFile(LouieFile* file);          // 0x001385BB: +0x214 = file, +0x218 = file->+0x288
    void OnStopped_0013875A();                    // 0x0013875A (called for files with flag 2)
    void Tick_0013A48E();                         // 0x0013A48E (active files, before Update)
    void Idle_0013A4B5();                         // 0x0013A4B5 (inactive files)
    void PreRender_001386D8();                    // 0x001386D8
    void RefreshText_0013AAF4();                  // 0x0013AAF4

    u8 m_004[0x1A4 - 0x004];
    LouieStringVarNode* m_firstStringVar;         // 0x1A4: head of the string variables (SUList +0x19C)
    u8 m_1A8[0x1EC - 0x1A8];
    LouieGroupView* m_currentGroup;               // 0x1EC
    void* m_movies;                               // 0x1F0: set from the resource record's +0xC
    f32 m_offsetX;                                // 0x1F4
    f32 m_offsetY;                                // 0x1F8
    u8 m_1FC[0x208 - 0x1FC];
    s32 m_fileId;                                 // 0x208
    s32 m_fileSubId;                              // 0x20C
    u8 m_210[0x214 - 0x210];
    LouieFile* m_linkedFile;                      // 0x214
    u8 m_218[0x228 - 0x218];
    s32 m_loadIndex;                              // 0x228: running count of loaded files (0x0030F8E8)
    u8 m_22C[0x25C - 0x22C];
    // 0x25C: 1 active, 2 pauses the game while shown, 4 stays in pauses
    // (disabled while paused), 0x20 updated while inactive, 0x40 modal,
    // 0x100 set before a forced stop, 0x800 stopping, bit 11 cleared at start
    // (byte +0x25D & ~8), bits 12/13: arguments of the game pause.
    u32 m_flags;
    u8 m_260[0x270 - 0x260];
    const char* m_name;                           // 0x270: "FREEING %s"
    u8 m_274[0x2C0 - 0x274];

    LouieLayerGroupView* LayerGroup() { return (LouieLayerGroupView*)&m_004; }
};
PON_OFFSET(LouieFile, m_firstStringVar, 0x1A4);
PON_OFFSET(LouieFile, m_currentGroup, 0x1EC);
PON_OFFSET(LouieFile, m_fileId, 0x208);
PON_OFFSET(LouieFile, m_linkedFile, 0x214);
PON_OFFSET(LouieFile, m_loadIndex, 0x228);
PON_OFFSET(LouieFile, m_flags, 0x25C);
PON_OFFSET(LouieFile, m_name, 0x270);
PON_SIZE(LouieFile, 0x2C0);

// The overlay classes the factory creates (Overlays.cpp; sizes from the factory).
#define LOUIE_OVERLAY(Name, Size)                                   \
    class Name : public LouieFile {                                 \
    public:                                                         \
        Name();                                                     \
        u8 m_2C0[(Size) - 0x2C0];                                   \
    };                                                              \
    PON_SIZE(Name, Size)
#define LOUIE_OVERLAY0(Name)                                        \
    class Name : public LouieFile {                                 \
    public:                                                         \
        Name();                                                     \
    };                                                              \
    PON_SIZE(Name, 0x2C0)
LOUIE_OVERLAY0(CInteractOverlay);
LOUIE_OVERLAY(CWeaponSelectorOverlay, 0x2DC);
LOUIE_OVERLAY(CReticleOverlay, 0x2FC);
LOUIE_OVERLAY(CFocusBarOverlay, 0x2E0);
LOUIE_OVERLAY(FMVLouieFile, 0x2C8);
LOUIE_OVERLAY(CFMVOverlay, 0x2CC);
LOUIE_OVERLAY0(CAnimedInputsOverlay);
LOUIE_OVERLAY0(CPauseMenuOverlay);
LOUIE_OVERLAY0(CPromptManager);
LOUIE_OVERLAY0(CStartScreenManager);
LOUIE_OVERLAY(CChoicePromptOverlay, 0x3B0);
#undef LOUIE_OVERLAY
#undef LOUIE_OVERLAY0

class CHealthBarOverlay : public LouieFile {
public:
    CHealthBarOverlay();                          // 0x000F6B3A
    static CHealthBarOverlay* s_instance;         // 0x0030B8FC (Overlays.cpp)
    u8 m_2C0[0x2E0 - 0x2C0];
};
PON_SIZE(CHealthBarOverlay, 0x2E0);

class CSubtitleOverlay : public LouieFile {
public:
    CSubtitleOverlay();                           // 0x000F6B21
    void Reset();                                 // 0x000F5FB4
    void OnSubtitle(s32 textId, BOOL show);       // 0x000F7EA3
    s32 FindTextValue(s32 key);                   // 0x000F746B
    u8 m_2C0[0x2D8 - 0x2C0];
};
PON_SIZE(CSubtitleOverlay, 0x2D8);

class CStaticPromptOverlay : public LouieFile {
public:
    CStaticPromptOverlay();                       // 0x000F8840
    static void ResetCount();                     // 0x000F8852
};
PON_SIZE(CStaticPromptOverlay, 0x2C0);
class CNPCHealthBarOverlay : public LouieFile {
public:
    CNPCHealthBarOverlay();                       // 0x000F6FAE
    static void ResetCount();                     // 0x000F63F4
    u8 m_2C0[0x2CC - 0x2C0];
};
PON_SIZE(CNPCHealthBarOverlay, 0x2CC);

// The memory card / save manager (LoadSaveManager.h), only what is called here.
class CLoadSaveManager {
public:
    CLoadSaveManager();                           // 0x0003CBBF
    ~CLoadSaveManager();                          // 0x0003CC94
    BOOL IsBusy();                                // 0x0003B785
    void ResetHooks();                            // 0x0003C1EA
    BOOL Save(void* buffer, s32 size);            // 0x0003C7A2
    void Update();                                // 0x0003DAAE
    u8 m_000[0x5D0];
};
PON_SIZE(CLoadSaveManager, 0x5D0);

// The data of a Louie hook (LoadSaveManager.h: LouieHookData).
struct LouieHookData {
    u8 m_00[0x0C];
    s32 m_valueId;                                // 0x0C
};

// ==== the manager ===============================================================================

// The first 0x5F0 bytes of the manager: the game's overlays and the save manager.
// (Name hypothesis.)
class LouieGameUI {
public:
    LouieGameUI();                                // 0x00144981
    ~LouieGameUI();                               // 0x001449A9
    void Reset();                                 // 0x0014495D
    BOOL Save(void* buffer, s32 size);            // 0x00144831
    void ShowSubtitle(s32 textId);                // 0x00144907
    s32 FindSubtitleText(s32 key);                // 0x0014491C
    void ResetSubtitles();                        // 0x0014492E
    void HideSubtitle(s32 textId);                // 0x0014493B

    CChoicePromptOverlay* m_choicePrompt;         // 0x000
    CReticleOverlay* m_reticle;                   // 0x004
    s32 m_reticleType;                            // 0x008
    CPauseMenuOverlay* m_pauseMenu;               // 0x00C
    CWeaponSelectorOverlay* m_weaponSelector;     // 0x010
    CSubtitleOverlay* m_subtitles;                // 0x014
    LouieFile* m_timerFile;                       // 0x018: file 0x5A / 0x5B ("00:00")
    s32 m_01C;
    CLoadSaveManager m_loadSave;                  // 0x020
};
PON_OFFSET(LouieGameUI, m_loadSave, 0x20);
PON_SIZE(LouieGameUI, 0x5F0);

// The stack of modal files (a list used from its head).
class LouieFileStack : public SU_LinkList<LouieFile*> {
public:
    LouieFile* Top();                             // 0x0014570B
    void Push(LouieFile* file);                   // 0x00145718 ("ModalDialogStack")
    void Pop();                                   // 0x0014572A
};
PON_SIZE(LouieFileStack, 0x10);

class LouieManager : public LouieGameUI {
public:
    LouieManager();                               // 0x00145737

    void UsePlayerPad();                          // 0x001446C0
    void LoadFileData(LouieFile* file, SUString* path);   // 0x001446F0 (does not use `this`)
    void SetVibration(s32 on);                    // 0x00144839
    void SetPendingStop(LouieFile* file);         // 0x00144950
    void RefreshText(BOOL deferred);              // 0x00144A2D
    void Shutdown();                              // 0x00144D3C
    LouieFile* FindFile(s32 id, s32 subId);       // 0x00144DA7
    void FinishAll();                             // 0x00144DD7
    void ReenableFiles();                         // 0x00144E06
    BOOL BeginGamePause(LouieFile* file);         // 0x00144E2D
    void EndGamePause(LouieFile* file);           // 0x00144E76
    void OnPauseHook(LouieHookData* hook, LouieFile* file);   // 0x00144EB7 (does not use `this`)
    void UpdateControllerConfig();                // 0x00144F00
    LouieFile* CreateFile(s32 id, s32 subId);     // 0x0014501B
    void FinishFile(s32 id, s32 subId);           // 0x00145490
    LouieFile* LoadFile(s32 id, s32 subId);       // 0x00145551
    void DisableFiles(LouieFile* except, BOOL onlyPausable);  // 0x001455F8
    void LinkFile(s32 id, LouieFile* linked);     // 0x0014565C
    BOOL HasFocus(LouieFile* file);               // 0x00145829
    BOOL IsFileRunning(LouieFile* file);          // 0x00145861
    void Pause(s32 resume);                       // 0x00145886
    BOOL Render();                                // 0x001458C0
    LouieFile* LoadFileByName(const char* name);  // 0x0014592A
    BOOL PushModal(LouieFile* file);              // 0x0014598A
    void ReleaseFocus(LouieFile* file);           // 0x001459D3
    void StartFile(LouieFile* file, s32 mode, s32 start);    // 0x00145A2D
    void StopFile(LouieFile* file);               // 0x00145AB5
    void UpdatePending();                         // 0x00145B0F
    void Update();                                // 0x00145C5D
    void StopAll();                               // 0x00145CF6
    void ForceStopFile(s32 id, s32 subId);        // 0x00145D62
    void StopFileById(s32 id, s32 subId);         // 0x00145D95

    s32 m_pauseCount;                             // 0x5F0
    u8 m_finished;                                // 0x5F4: FinishAll ran (cleared by StopAll / Shutdown)
    SU_LinkList<LouieFile*> m_5F8;                // 0x5F8: not used in this file
    SU_LinkList<LouieFile*> m_files;              // 0x608: "LouieFileList"
    SU_LinkList<LouieFile*> m_disabledFiles;      // 0x618: "DisabledFiles"
    LouiePad* m_pad;                              // 0x628
    LouiePad* m_debugPad;                         // 0x62C
    s32 m_630;
    LouieFile* m_pendingStart;                    // 0x634
    LouieFile* m_pendingStop;                     // 0x638
    s8 m_refreshDelay;                            // 0x63C: frames until RefreshText(0); -1 none
    LouieFile* m_pauseFile;                       // 0x640
    LouieFileStack m_modalStack;                  // 0x644
};
PON_OFFSET(LouieManager, m_pauseCount, 0x5F0);
PON_OFFSET(LouieManager, m_files, 0x608);
PON_OFFSET(LouieManager, m_disabledFiles, 0x618);
PON_OFFSET(LouieManager, m_pad, 0x628);
PON_OFFSET(LouieManager, m_refreshDelay, 0x63C);
PON_OFFSET(LouieManager, m_pauseFile, 0x640);
PON_OFFSET(LouieManager, m_modalStack, 0x644);
PON_SIZE(LouieManager, 0x654);

extern LouieManager* g_louieManager_002EFB4C;

// Static helpers (cdecl).
void LouieManager_GetFilePath(s32 id, char* path);                      // 0x001446CC
BOOL LouieManager_GetSubtitleFile(s32* id, s32* subId);                 // 0x0014487A
void LouieManager_PauseGame(s32 a, s32 b);                              // 0x001449B1
void LouieManager_ResumeGame(s32 a, s32 b);                             // 0x001449E1
CWeaponSelectorOverlay* LouieManager_GetWeaponSelector();               // 0x00144A1D
void LouieManager_RenderBlit(LouieRenderObject* obj, LouieFile* file, f32 depth);   // 0x00144A6C
void LouieManager_SetFileValue(s32 id, s32 subId, s32 value);           // 0x00144F22
LouieFile* LouieManager_FindFile5();                                    // 0x00144F46
LouieFile* LouieManager_FindFile4();                                    // 0x00144F56
LouieFile* LouieManager_FindScoreFile();                                // 0x00144F66 (file 0x55)
u8 LouieManager_IsFile5(LouieFile* file);                               // 0x001454AB
void LouieManager_RenderFile(LouieFile* file);                          // 0x001454BC
void LouieManager_SetScore(s32 score);                                  // 0x00145687
void LouieManager_SetTimerText(SUString& text);                         // 0x001456C8
LouieFile* LouieManager_ShowFile(s32 id, s32 subId);                    // 0x00145B7C
void LouieManager_ShowScore();                                          // 0x00145BB7
void LouieManager_ShowTimer(s32 type);                                  // 0x00145BE9
void LouieManager_HideTimer();                                          // 0x00145C40
void LouieManager_ShowFile8();                                          // 0x00145DB1
void LouieManager_StopFile(s32 id, s32 subId);                          // 0x00145DBD
void LouieManager_StopFile8();                                          // 0x00145DDF
void LouieManager_HideScore();                                          // 0x00145DEB
