// LoadSaveManager.h - the memory card and save-game manager (functions
// 0x0003B68E-0x0003DBA3, between Inventory.cpp and MoviePlayer.cpp).
//
// File name: unknown (hypothesis "LoadSaveManager.cpp", after the class named by
// its messages, "CLoadSaveManager::..."; directory probably Matrix\Shared\General,
// whose files are linked alphabetically around it). It also emits the inline
// code of the abstract memory-card interface CMemoryCard (RTTI; implemented by
// sfMemoryCard_HardDisk in SF_FileSystem), an array class from
// z:\m3\code\su\sumath\..\SU_CommonFunctions.h, and the implicit constructors of
// SX2Game.h's SaveGame / SaveGameLevelSpecific.
//
// Names come from the messages where they exist; everything else is descriptive.
// Field meanings marked "hypothesis" are unconfirmed.
#pragma once
#include <pon/pon.h>

#include "Matrix/Shared/General/SX2Game.h"
#include "unknown/GamePointers.h"

class CLoadSaveManager;

// ---- the memory card interface ---------------------------------------------------------------
// Abstract base (vftable 0x00282CDC, 26 slots). Slots 1-5, 7-16 and 18-24 are
// _purecall in the original; they are declared non-pure here (clang replaces the
// deleting destructor of an abstract class with a trap) and are never defined:
// the reconstruction uses the original vftable. Slot names describe how this
// file uses them (hypothesis); the return value 1 means "done / succeeded".
// `port`/`slot` are CLoadSaveManager::m_port/m_slot (8, 0: the hard disk),
// `dir` is "PON".
class CMemoryCard {
public:
    CMemoryCard();                                                   // 0x0003B6C9
    // Inline in the original: the deleting destructor (slot 0, 0x0003C0F1) and
    // sfMemoryCard_HardDisk's destructor use it; its out-of-line copy is
    // 0x0003B6E8. The empty statement keeps the vftable store.
    virtual ~CMemoryCard() { ; }
    virtual s32 Initialise();                                        // slot 1 (+0x04)
    virtual s32 Format(s32 port, s32 slot);                          // slot 2 (+0x08)
    virtual s32 GetState(s32 port, s32 slot);                        // slot 3 (+0x0C): -1 = no state ("SHELLMEMCARD_STATE_NULL")
    virtual s32 HasFreeSpace(s32 port, s32 slot, s32 size);          // slot 4 (+0x10): 0 = not enough
    virtual s32 vf05(s32 a, s32 b);                                  // slot 5
    virtual s32 GetBlocks(s32 size);                                 // slot 6 (+0x18): 0x0003B6E1
    virtual s32 CreateDir(s32 port, s32 slot, const char* dir);      // slot 7 (+0x1C)
    virtual s32 FindDir(s32 port, s32 slot, const char* dir, s32* found);   // slot 8 (+0x20)
    virtual s32 vf09(s32 a, s32 b, s32 c, s32 d);                    // slot 9
    virtual s32 vf10(s32 a, s32 b, s32 c, s32 d);                    // slot 10
    virtual s32 vf11(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f);      // slot 11
    virtual s32 vf12(s32 a, s32 b, s32 c);                           // slot 12
    virtual s32 GetFileSize(s32 port, s32 slot, const char* dir, const char* file, s32* size);   // slot 13 (+0x34)
    virtual s32 vf14(s32 a, s32 b, s32 c, s32 d);                    // slot 14
    virtual s32 ReadFile(s32 port, s32 slot, const char* dir, const char* file, void* buf, s32 size);    // slot 15 (+0x3C)
    virtual s32 WriteFile(s32 port, s32 slot, const char* dir, const char* file, void* buf, s32 size);   // slot 16 (+0x40)
    virtual void GetSettingsName(char* buf);                         // slot 17 (+0x44): 0x0003B6EF
    virtual s32 DeleteDir(s32 port, s32 slot, const char* dir);      // slot 18 (+0x48; name hypothesis)
    virtual s32 OpenDir(s32 port, s32 slot, const char* dir);        // slot 19 (+0x4C; name hypothesis)
    virtual s32 vf20();                                              // slot 20
    virtual s32 vf21(s32 a);                                         // slot 21
    virtual s32 GetStatus();                                         // slot 22 (+0x58): -1 busy, 0 no card, 1, 2, 3
    virtual s32 vf23();                                              // slot 23
    virtual s32 StartWait(s32 op);                                   // slot 24 (+0x60)
    virtual void GetSaveName(char* buf, s32 index);                  // slot 25 (+0x64): 0x0003B70A

    s32 m_04;               // 0x04: 0
    s32 m_08;               // 0x08: 1; tested after OpenDir (0: the directory has to be made)
    u8 m_0C;                // 0x0C: cleared when FindDir found the directory
};
PON_OFFSET(CMemoryCard, m_04, 0x04);
PON_OFFSET(CMemoryCard, m_0C, 0x0C);

// Out-of-line copy of the inline ~CMemoryCard (sfMemoryCard_HardDisk's destructor
// 0x00155405 jumps to it).
void __thiscall CMemoryCard_Destruct(CMemoryCard* self);             // 0x0003B6E8

// ---- the Louie UI as seen from here ---------------------------------------------------------
// A Louie overlay "file" (screen; the active one is a CChoicePromptOverlay). Hook
// values are int slots addressed by id.
class LouieFile {
public:
    s32* GetHookValue(s32 id);                                       // 0x001396D9
    void SendEvent(s32 event, s32 a2);                               // 0x00139A0F
    void Close();                                                    // 0x000F8760
    // "CChoicePromptOverlay::ShowChoicePrompt": `choices` holds `count` words,
    // passed in pairs to 0x000F967D; `extra`, if any, goes to hook values 0xE/0xF.
    void ShowChoicePrompt(s32* choices, s32 count, s32 a3, s32* extra);   // 0x000F9762

    u8 m_000[0x25C];
    u32 m_25C;              // 0x25C: bit 0: open (hypothesis)
    u8 m_260[0x2C0 - 0x260];
    s32 m_2C0;              // 0x2C0: set by ShowSpaceMessage
};
PON_OFFSET(LouieFile, m_25C, 0x25C);
PON_OFFSET(LouieFile, m_2C0, 0x2C0);

// The data of a Louie hook ("LouieHookData", named by the SaveOptions message).
struct LouieHookData {
    u8 m_00[0x0C];
    s32 valueId;            // 0x0C: hook value the result is written to
    s32 eventId;            // 0x10: event sent when done
};

// The Louie shell (pointer at 0x002EFB4C): its active file at +0 and this
// manager at +0x20.
class LoadSaveLouie {
public:
    void CloseFile(LouieFile* file);                                 // 0x00145AB5

    LouieFile* file;        // 0x000
    u8 m_004[0x5F4 - 0x004];
    u8 m_5F4;               // 0x5F4: messages are queued only while set
};
PON_OFFSET(LoadSaveLouie, m_5F4, 0x5F4);

// ---- SU_CommonFunctions.h array ------------------------------------------------------------
// A queued message: index into the text-id table 0x002CE474 and two short arguments.
struct LoadSaveMessage {
    LoadSaveMessage();                                               // 0x0003B722
    void SetArg(s32 index, s16 value);                               // 0x0003B73C
    s32 GetTextId();                                                 // 0x0003B758

    s32 id;                 // 0x00
    s16 args[2];            // 0x04
};
PON_SIZE(LoadSaveMessage, 8);

// The fixed-size array of z:\m3\code\su\sumath\..\SU_CommonFunctions.h (line
// 0x152 allocates it; class name unknown). Its destructor is inline (it frees
// the data with 0x0016A70A); 0x0003CBB7 is the out-of-line copy for the unwind
// handler of CLoadSaveManager's constructor.
void SU_SafeDelete_0016A70A(void* pointerToPointer);
struct LoadSaveMessageArray {
    LoadSaveMessageArray(s32 capacity);                              // 0x0003C08C
    ~LoadSaveMessageArray() { SU_SafeDelete_0016A70A(&data); }

    LoadSaveMessage* data;  // 0x00
    s32 capacity;           // 0x04
    s32 count;              // 0x08
};
PON_SIZE(LoadSaveMessageArray, 0x0C);
void __thiscall LoadSaveMessageArray_Destruct(LoadSaveMessageArray* self);   // 0x0003CBB7

// ---- the options block ("PON Settings" file, 0x400 bytes) --------------------------------------
// Written from the game's option globals (0x002EF5A4-0x002EF5E7) by
// CopySettingsFromGame and applied to them by 0x0013E5AD (index 0-16).
struct PonSettings {
    PonSettings();                                                   // 0x0003C10E

    s32 m_00[4];            // 0x00: -1
    s32 m_10[4];            // 0x10: -1
    s32 m_20[4];            // 0x20: 0x1DD3 (text id, hypothesis: empty slot names)
    s32 m_30;               // 0x30: (int)0x002EF5BC
    s32 m_34;               // 0x34: (int)0x002EF5B8
    s32 m_38;               // 0x38
    s32 m_3C;               // 0x3C: (int)0x002EF5C0
    s32 m_40;
    s32 m_44;               // 0x44: 0x002EF5AC (camera invert Y)
    s32 m_48;               // 0x48: 0x002EF5B0 (camera invert X)
    s32 m_4C;
    s32 m_50;
    s32 m_54;               // 0x54: 0x002EF5A4 == 0
    f32 m_58;               // 0x58: (float)(int)0x002EF5C4
    f32 m_5C;               // 0x5C: (float)(int)0x002EF5C8
    s32 m_60;               // 0x60: 0x002EF5D0
    s32 m_64[2];            // 0x64: 0x002EF5D4[2]
    s32 m_6C;               // 0x6C: 0x002EF5E0 (byte)
    s32 m_70;               // 0x70: (int)(0x002EF5E4 * 50)
    s32 m_74;               // 0x74: (int)(0x002EF5CC * 50)
    s32 m_78;               // 0x78: 0x002EF5B4 (byte)
    s32 m_7C;
    s32 m_80;               // 0x80: 0x002EF5A8 (byte); default from 0x002EEC58
    s32 m_84;
    s32 m_88;
    u8 m_8C[0x400 - 0x8C];
};
PON_SIZE(PonSettings, 0x400);
PON_OFFSET(PonSettings, m_58, 0x58);
PON_OFFSET(PonSettings, m_80, 0x80);

// ---- CLoadSaveManager ------------------------------------------------------------------------
// Member of the Louie shell (+0x20), 0x5D0 bytes. Requests (m_request) are
// started by the overlay hooks and run by Update() through the sub-state
// machines below; 11 = idle. Results go back to the overlay through the hook
// data / file pairs m_hooks[i] / m_files[i] (contexts 0-4).
class CLoadSaveManager {
public:
    CLoadSaveManager();                                              // 0x0003CBBF
    ~CLoadSaveManager();                                             // 0x0003CC94

    void SetPendingLoad(const s32* pending);                         // 0x0003B770
    BOOL IsBusy();                                                   // 0x0003B785
    s32 WaitForCard(s32 op, s32* status);                            // 0x0003B7E5
    BOOL ClosePopup(LouieFile* file);                                // 0x0003B840
    void SetBusy(BOOL busy);                                         // 0x0003B873
    void CloseMessage();                                             // 0x0003B8D5
    s32 LoadSettings(void* buffer);                                  // 0x0003B8E9
    void CopySettingsFromGame();                                     // 0x0003B928
    s32 GetGameFileSize();                                           // 0x0003BA3D
    s32 LoadGameFile();                                                // 0x0003BA7A
    s32 SaveGameFile();                                                // 0x0003BABC
    s32 SaveSettings();                                              // 0x0003BAFE
    BOOL CanSave(void* buffer, s32 size);                            // 0x0003BB46
    BOOL IsIdle();                                                   // 0x0003BB64
    void StartNewGame(s32 a1, s32 a2);                               // 0x0003BB82
    s32 LoadResultEvent(s32 result);                                 // 0x0003BC8F (does not use `this`)
    void ResetSlotNames();                                           // 0x0003BCAB
    s32 GetSettingsFileSize();                                       // 0x0003BCDD
    s32 Update_FileSizes();                                          // 0x0003BD19
    void SetRequest(s32 request);                                    // 0x0003BDD5
    void SetRetrySaveState(LouieFile* file);                         // 0x0003BDF4
    void Hook_MemCardBoot(LouieHookData* hook, LouieFile* file);     // 0x0003BE54
    void DoPendingLoad();                                            // 0x0003BE99
    void Finish();                                                   // 0x0003BEE9
    void SendOverlayCallback(s32 context, s32 value);                // 0x0003BF0E
    BOOL HasGameFile();                                              // 0x0003BF6D
    BOOL GetFreeBlocks(s32* blocks);                                 // 0x0003BF88
    s32 SetCardInfo(s32 result, u8 info);                            // 0x0003BFBB
    BOOL InitCard();                                                 // 0x0003BFE0
    void CheckCardRemoved(s32* removed);                             // 0x0003C016
    void SendOptionsEvent();                                         // 0x0003C03E
    void SetGameSlotFromHook(LouieHookData* hook, LouieFile* file);  // 0x0003C06D
    void ResetHooks();                                               // 0x0003C1EA
    s32 Update_CreateDir();                                          // 0x0003C240
    void ShowMessage(LouieFile* file, s32* desc, s32 count, s32 a3, s32* extra);   // 0x0003C38F
    void Update_GetCardFormattedStatus(s32* result);                 // 0x0003C3C2
    s32 Update_FormatCheck();                                        // 0x0003C46B
    void ShowSavingOptions();                                        // 0x0003C545
    BOOL SaveSettingsNow();                                          // 0x0003C5A3
    s32 HandleSaveError();                                           // 0x0003C617
    s32 SaveSlotBackup(s32 index);                                   // 0x0003C6F9
    BOOL SaveOptions(LouieHookData* hook, LouieFile* file);          // 0x0003C782
    BOOL Save(void* buffer, s32 size);                               // 0x0003C7A2
    void Load(void* buffer, s32 size, s32 slot, void (*onLoaded)());   // 0x0003C7E8
    void Hook_LoadCheck(LouieHookData* hook, LouieFile* file);       // 0x0003C825
    void FinishSave();                                               // 0x0003C879
    void RetrySave();                                                // 0x0003C8B5
    void ShowNoSpace(LouieHookData* hook, LouieFile* file);          // 0x0003C8D6
    void ShowPrompt(s32* desc, s32 count);                           // 0x0003C9A5
    void ShowSpaceMessage(s32 text, s32 a2, s32 a3);                 // 0x0003C9E0
    void ShowErrorMessage(s32 text);                                 // 0x0003CA60
    void ShowCardMessage(s32 text);                                  // 0x0003CAC1
    void ShowQueuedMessages();                                       // 0x0003CB28
    void QueueMessage(LoadSaveMessage* message);                     // 0x0003CB7F
    void QueueMessageArgs(s32 id, s32* args);                        // 0x0003CC9F
    void Update_StartSave();                                         // 0x0003CCDC
    BOOL IsFileCorrupt(s32 index, s32 size);                         // 0x0003CD7B
    void QueueNoSpaceMessage();                                      // 0x0003CE3D
    void Hook_LoadGame(LouieHookData* hook, LouieFile* file);        // 0x0003CE9B
    void Update_MemCardLoad();                                       // 0x0003CEF9
    void Update_LoadSettings(s32* status, s32* error, s32 context);  // 0x0003D056
    void OnOverlayEvent(s32 event, LouieFile* file);                 // 0x0003D10E
    void ShowDashboardPrompt(LouieHookData* hook, LouieFile* file);  // 0x0003D22F
    BOOL AllFilesValid();                                            // 0x0003D28B
    void FillSlotNames(LouieFile* file);                             // 0x0003D2CB
    s32 Update_MemCardStatusCheck();                                 // 0x0003D329
    void Update_MemCardSave();                                       // 0x0003D54C
    s32 Update_MemCardLoadCheck(s32 context);                        // 0x0003D884
    void Update();                                                   // 0x0003DAAE

    s32 m_cardStatus;       // 0x000: last GetStatus() result (1 at start)
    u32 m_flags;            // 0x004: 1 autosave enabled, 2 card initialised, 4 save the game
                            //        after the options, 8 request running, 0x10 retry,
                            //        0x40 save done, 0x80 new game, 0x100 error,
                            //        0x800 init failed, 0x1000 backups, 0x2000 no space
    u32 m_op;               // 0x008: load-check options (3 boot, bits 1/2)
    s32 m_request;          // 0x00C: 0 load check, 3 save, 4 load check, 5 load, 11 idle
    s32 m_pendingLoad[4];   // 0x010: deferred ScheduleLoadLevel arguments (-1: none)
    s32 m_checkState;       // 0x020: Update_MemCardStatusCheck
    s32 m_saveState;        // 0x024: Update_MemCardSave
    s32 m_createState;      // 0x028: Update_CreateDir
    s32 m_formatState;      // 0x02C: Update_FormatCheck
    s32 m_loadState;        // 0x030: Update_MemCardLoad / Update_MemCardLoadCheck
    LoadSaveMessageArray m_messages;    // 0x034: queued messages (at most 5)
    s32 m_dirFound;         // 0x040: FindDir result
    s32 m_044;
    s32 m_port;             // 0x048: 8
    s32 m_slot;             // 0x04C: 0
    s8 m_fileIndex;         // 0x050: file whose size is read / backup counter
    s8 m_sizeState;         // 0x051: Update_FileSizes
    u8 m_finishDelay;       // 0x052: frames the "saved" message stays (30)
    u8 m_053;
    s32 m_054;
    s32 m_fileSizes[5];     // 0x058: settings + 4 game files (-1: none)
    u8 m_06C[4];
    u8 m_070;               // 0x070
    u8 m_071[0x170 - 0x071];
    LouieFile* m_files[5];          // 0x170
    LouieHookData* m_hooks[5];      // 0x184
    void (*m_onLoaded)();           // 0x198
    s32 m_19C;
    u8 m_cardInfo;          // 0x1A0: 1 no game file, 2 files valid, 4 corrupt, 0x10 no settings,
                            //        0x20 error (from Update_MemCardStatusCheck)
    u8 m_waitState;         // 0x1A1: WaitForCard
    u8 m_1A2;
    u8 m_1A3;
    s32 m_waitResult;       // 0x1A4
    s32 m_waitResult2;      // 0x1A8
    void* m_loadBuffer;     // 0x1AC
    s32 m_loadSize;         // 0x1B0
    s32 m_gameSlot;         // 0x1B4
    s32 m_saveSize;         // 0x1B8
    s32 m_fileSize;         // 0x1BC: GetFileSize result
    void* m_saveBuffer;     // 0x1C0
    s32 m_errorText;        // 0x1C4: text of the next save error (-1: default)
    s32 m_busyCount;        // 0x1C8
    LouieFile* m_busyFile;  // 0x1CC
    PonSettings m_settings; // 0x1D0
};
PON_SIZE(CLoadSaveManager, 0x5D0);
PON_OFFSET(CLoadSaveManager, m_messages, 0x34);
PON_OFFSET(CLoadSaveManager, m_fileSizes, 0x58);
PON_OFFSET(CLoadSaveManager, m_070, 0x70);
PON_OFFSET(CLoadSaveManager, m_files, 0x170);
PON_OFFSET(CLoadSaveManager, m_onLoaded, 0x198);
PON_OFFSET(CLoadSaveManager, m_cardInfo, 0x1A0);
PON_OFFSET(CLoadSaveManager, m_waitResult, 0x1A4);
PON_OFFSET(CLoadSaveManager, m_busyFile, 0x1CC);
PON_OFFSET(CLoadSaveManager, m_settings, 0x1D0);

// ---- free functions --------------------------------------------------------------------------
BOOL LoadSave_IsEnabled();                                           // 0x0003B68E
void LoadSave_FormatGameName(s32 slot, char* buffer);                // 0x0003B6B0 (/GL: slot in EAX)
void LoadSave_LevelFromTextId(s32* level, s32* loadpoint, s32 textId);   // 0x0003B798
s32 LoadSave_ChapterOfLevel(s32 level, s32 loadpoint, s32* isMain);   // 0x0003BBE8
s32 LoadSave_ChapterOfTextId(s32 textId, s32* isMain);               // 0x0003BC3C
void LoadSave_ApplyAllSettings();                                    // 0x0003BCC8
SaveGameLevelSpecific* __thiscall SaveGameLevelSpecific_Construct(SaveGameLevelSpecific* self);   // 0x0003BA26
SaveGame* __thiscall SaveGame_Construct(SaveGame* self);             // 0x0003C5E2

// A level record: the text id of its name, level, load point and chapter
// (values below 0x22 are the main chapters, hypothesis).
struct LoadSaveLevelRecord {
    s16 textId;
    s16 level;
    s16 loadpoint;
    s16 pad;
    s32 chapter;
};
PON_SIZE(LoadSaveLevelRecord, 12);
