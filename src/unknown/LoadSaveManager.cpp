// LoadSaveManager.cpp - the memory card and save-game manager (0x0003B68E-0x0003DBA3,
// between Inventory.cpp and MoviePlayer.cpp). See LoadSaveManager.h for the data
// layout and what is known and what is hypothesis.
#include "LoadSaveManager.h"

#include <pon/crt.h>

#include "Matrix/Shared/General/SX3Player.h"
#include "unknown/RimTrace.h"

#define SU_COMMONFUNCTIONS_FILE "z:\\m3\\code\\su\\sumath\\..\\SU_CommonFunctions.h"

extern "C" int sprintf(char* buffer, const char* format, ...);

// Placement new (no <new> in the freestanding build).
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}
// Global operator new with source position (SXAlloc.cpp, 0x00046D5B).
void* operator new(unsigned int size, const char* file, int line) throw();

// ---- externals -----------------------------------------------------------------------------
PON_REF(0x001396D9, &LouieFile::GetHookValue);
PON_REF(0x00139A0F, &LouieFile::SendEvent);
PON_REF(0x000F8760, &LouieFile::Close);
PON_REF(0x000F9762, &LouieFile::ShowChoicePrompt);
PON_REF(0x00145AB5, &LoadSaveLouie::CloseFile);
PON_REF(0x0016A70A, &SU_SafeDelete_0016A70A);

// The CRT's "vector constructor iterator" (no unwinding): calls ctor on `count`
// objects of `size` bytes.
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
// The constructors this file passes to it, by address.
extern "C" void LoadSaveMessage_Ctor_0003B722();
PON_REF(0x0003B722, &LoadSaveMessage_Ctor_0003B722);
extern "C" void SaveGameLevelSpecific_Ctor_0003BA26();
PON_REF(0x0003BA26, &SaveGameLevelSpecific_Ctor_0003BA26);

// Louie (UI) functions of other files (names descriptive).
LouieFile* Louie_OpenFile_00145B7C(s32 id, s32 a2);       // opens overlay `id` while the shell is enabled
PON_REF(0x00145B7C, &Louie_OpenFile_00145B7C);
void Louie_ApplySetting_0013E5AD(s32 index, PonSettings* settings);   // NULL: the manager's own settings
PON_REF(0x0013E5AD, &Louie_ApplySetting_0013E5AD);
bool IsFrontEnd_0013F031();                                // level 19, load point 2
PON_REF(0x0013F031, &IsFrontEnd_0013F031);
void ShowStaticPopup_000F88E7(s32 text, s32* args);        // "CStaticPromptOverlay::ShowStaticPopupMessage"
PON_REF(0x000F88E7, &ShowStaticPopup_000F88E7);
void ScheduleLoadLevel_001383B3(s32 level, s32 loadpoint, s32 a3, s32 a4);
PON_REF(0x001383B3, &ScheduleLoadLevel_001383B3);
s32 MemCard_FreeBlocks_00155272();                         // returns 0x0030FF60
PON_REF(0x00155272, &MemCard_FreeBlocks_00155272);
void LaunchDashboard_001553C6();                           // XLaunchNewImage(NULL, ...): the dashboard
PON_REF(0x001553C6, &LaunchDashboard_001553C6);

// ---- globals of other files ------------------------------------------------------------------
extern LoadSaveLouie* g_loadSaveLouie_002EFB4C;            // the Louie shell
PON_REF(0x002EFB4C, &g_loadSaveLouie_002EFB4C);
extern CMemoryCard* g_memoryCard_002EFB50;                 // the memory card (sfMemoryCard_HardDisk)
PON_REF(0x002EFB50, &g_memoryCard_002EFB50);
extern SaveGame g_saveGame;                                // 0x002EFB60 (SX2Game.cpp)
PON_REF(0x002EFB60, &g_saveGame);
extern SaveGameLevelSpecific* g_levelSave_002EED60;        // record of the current level
PON_REF(0x002EED60, &g_levelSave_002EED60);
extern u8 g_newGameStarted_002EEC94;
PON_REF(0x002EEC94, &g_newGameStarted_002EEC94);
extern s32 g_pendingLoad_002EED44[4];                      // ScheduleLoadLevel's resumed arguments
PON_REF(0x002EED44, &g_pendingLoad_002EED44);
extern u8 g_pendingLoadSet_002EED58;
PON_REF(0x002EED58, &g_pendingLoadSet_002EED58);
extern s32 g_language_002EEC58;                            // 0-2 give settings default m_80 = 0 (hypothesis: language)
PON_REF(0x002EEC58, &g_language_002EEC58);
extern s32 g_dashboardBlocks_0030FF5C;
PON_REF(0x0030FF5C, &g_dashboardBlocks_0030FF5C);
// The game's option values (platform block), copied into PonSettings.
extern s32 g_opt_002EF5A4;
PON_REF(0x002EF5A4, &g_opt_002EF5A4);
extern u8 g_opt_002EF5A8;
PON_REF(0x002EF5A8, &g_opt_002EF5A8);
extern s32 g_optInvertY_002EF5AC;
PON_REF(0x002EF5AC, &g_optInvertY_002EF5AC);
extern s32 g_optInvertX_002EF5B0;
PON_REF(0x002EF5B0, &g_optInvertX_002EF5B0);
extern u8 g_opt_002EF5B4;
PON_REF(0x002EF5B4, &g_opt_002EF5B4);
extern f32 g_opt_002EF5B8;
PON_REF(0x002EF5B8, &g_opt_002EF5B8);
extern f32 g_opt_002EF5BC;
PON_REF(0x002EF5BC, &g_opt_002EF5BC);
extern f32 g_opt_002EF5C0;
PON_REF(0x002EF5C0, &g_opt_002EF5C0);
extern f32 g_opt_002EF5C4;
PON_REF(0x002EF5C4, &g_opt_002EF5C4);
extern f32 g_opt_002EF5C8;
PON_REF(0x002EF5C8, &g_opt_002EF5C8);
extern f32 g_opt_002EF5CC;
PON_REF(0x002EF5CC, &g_opt_002EF5CC);
extern s32 g_opt_002EF5D0;
PON_REF(0x002EF5D0, &g_opt_002EF5D0);
extern s32 g_opt_002EF5D4[2];
PON_REF(0x002EF5D4, &g_opt_002EF5D4);
extern u8 g_opt_002EF5E0;
PON_REF(0x002EF5E0, &g_opt_002EF5E0);
extern f32 g_optBrightness_002EF5E4;
PON_REF(0x002EF5E4, &g_optBrightness_002EF5E4);

// ---- data of this file -----------------------------------------------------------------------
// Text ids of the queued messages (LoadSaveMessage::id 0-12).
PON_DATA(0x002CE474) s16 g_loadSaveTextIds[13] = {
    0x1DD4, 0x1DD5, 0x1DC3, 0x1DC4, 0x1DE2, 0x1DAC, 0x1DE3, 0x1DAC, 0x1DB6, 0x1DB3, 0x1DBA, 0x1DD6, 0x2453,
};

// The levels by name text id: level, load point and chapter.
PON_RDATA(0x00282A50) const LoadSaveLevelRecord g_loadSaveLevels[50] = {
    {0x1993, 3, 0, 0, 0}, {0x1994, 4, 0, 0, 1}, {0x1995, 4, 1, 0, 35}, {0x1996, 4, 2, 0, 2},
    {0x1997, 5, 0, 0, 3}, {0x1998, 5, 1, 0, 4}, {0x1999, 5, 2, 0, 5}, {0x199A, 5, 3, 0, 6},
    {0x199B, 5, 4, 0, 7}, {0x199C, 5, 5, 0, 8}, {0x199D, 6, 0, 0, 9}, {0x199E, 6, 2, 0, 10},
    {0x199F, 7, 0, 0, 11}, {0x19A0, 7, 1, 0, 12}, {0x19A1, 7, 2, 0, 13}, {0x19A2, 8, 0, 0, 14},
    {0x19A3, 8, 1, 0, 15}, {0x19A4, 8, 3, 0, 16}, {0x19A5, 9, 0, 0, 17}, {0x19A6, 10, 5, 0, 36},
    {0x19A7, 10, 1, 0, 37}, {0x19A8, 10, 2, 0, 38}, {0x19A9, 10, 3, 0, 39}, {0x19AA, 10, 8, 0, 40},
    {0x19AB, 11, 0, 0, 19}, {0x19AC, 11, 3, 0, 41}, {0x19AD, 11, 1, 0, 42}, {0x19AE, 11, 4, 0, 43},
    {0x19AF, 11, 2, 0, 44}, {0x19B0, 12, 0, 0, 21}, {0x19B1, 12, 2, 0, 45}, {0x19B2, 12, 3, 0, 46},
    {0x19B3, 12, 1, 0, 47}, {0x19B4, 13, 0, 0, 22}, {0x19B5, 14, 0, 0, 23}, {0x19B6, 14, 1, 0, 24},
    {0x19B7, 14, 2, 0, 25}, {0x19B8, 14, 3, 0, 26}, {0x19B9, 15, 0, 0, 27}, {0x19BA, 15, 1, 0, 28},
    {0x19BB, 15, 2, 0, 29}, {0x19BC, 16, 0, 0, 34}, {0x19BD, 17, 1, 0, 30}, {0x19BE, 17, 2, 0, 48},
    {0x19BF, 17, 4, 0, 31}, {0x1F84, 17, 5, 0, 32}, {0x20BC, 11, 7, 0, 20}, {0x20BA, 10, 9, 0, 18},
    {0x1FB1, 19, 3, 0, 33}, {0x20B8, 19, 4, 0, 34},
};
#define LOADSAVE_LEVEL_COUNT 50

// Save slot names: game slots 0-3 (text ids), 0x1DD3 for an empty slot; hook
// value ids of the four slot names. The overlay code (0x0013F1E6) reads them too.
PON_RDATA(0x00282CA8) const s16 g_loadSaveSlotTexts[5] = {0x2450, 0x1DD0, 0x1DD1, 0x1DD2, 0x1DD3};
PON_RDATA(0x00282CB4) const s16 g_loadSaveSlotHooks[4] = {1, 2, 3, 4};

#define LOADSAVE_DIR "PON"
#define LOADSAVE_GAME_SIZE 0x2570
#define LOADSAVE_SETTINGS_SIZE 0x400
#define LOADSAVE_IDLE 11

// Stack probe that clang emits for frames over 4 KB (IsFileCorrupt and
// Update_LoadSettings keep a SaveGame on the stack). MSVC 7.1 compiled this
// file with a plain `sub esp` and the game image has no __chkstk, so this
// object brings its own (__chkstk is the symbol of C `_chkstk`): it lowers ESP by EAX (clang's convention) without
// touching the pages, which changes nothing the original does.
extern "C" __attribute__((naked)) void _chkstk() {
    __asm__ volatile(
        "pushl %ecx\n\t"
        "leal 8(%esp), %ecx\n\t"
        "subl %eax, %ecx\n\t"
        "movl %esp, %eax\n\t"
        "movl %ecx, %esp\n\t"
        "movl (%eax), %ecx\n\t"
        "movl 4(%eax), %eax\n\t"
        "pushl %eax\n\t"
        "ret");
}

static inline LouieFile* LoadSave_ActiveFile() {
    return g_loadSaveLouie_002EFB4C != NULL ? g_loadSaveLouie_002EFB4C->file : NULL;
}

// ---- test fixtures -------------------------------------------------------------------------
// `this` is 0x4F000100 (a CLoadSaveManager).
// "card": the memory card at 0x40A00000 with sfMemoryCard_HardDisk's vftable
// (0x002ABFAC), so virtual calls reach the original slot functions (stubbed).
// PON_FIXTURE card: poke=0x002EFB50:0x40A00000 poke=0x40A00000:0x002ABFAC
// "louie": the Louie shell at 0x40B00000, its active file 0x40C00000.
// PON_FIXTURE louie: poke=0x002EFB4C:0x40B00000 poke=0x40B00000:0x40C00000
// "dbg": debug settings at 0x40D00000 (+0x2E8: the memory-card shell is enabled).
// PON_FIXTURE dbg: poke=0x002EF594:0x40D00000

// ---- free functions --------------------------------------------------------------------------
// Whether the memory-card UI runs: the Louie shell exists and debugsettings+0x2E8.
// PON_TEST: ret=int seeds=96 poke=0x002EFB4C:{0|0x40B00000|0x40B00000} poke=0x002EF594:{0|0x40D00000|0x40D00000}
// PON_TEST: poke=0x40D002E8:{0|1|5}
PON_FUNC(0x0003B68E) BOOL LoadSave_IsEnabled() {
    if (g_loadSaveLouie_002EFB4C != NULL && g_debugSettings != NULL && g_debugSettings->m_2E8 != 0)
        return TRUE;
    return FALSE;
}

// The display name of game slot `slot` ("Matrix PON Game 1"...). /GL: slot in EAX.
// PON_TEST: args={0|1|3|-1|0x7FFFFFFF},ptr ret=void
PON_FUNC(0x0003B6B0) void LoadSave_FormatGameName(s32 slot, char* buffer) {
    sprintf(buffer, "%s %d", "Matrix PON Game", slot + 1);
}

// ---- CMemoryCard (inline header code emitted here) ---------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0003B6C9) CMemoryCard::CMemoryCard() {
    m_04 = 0;
    m_08 = 1;
    m_0C = 0;
}

// PON_TEST: conv=thiscall args=int ret=int
PON_FUNC(0x0003B6E1) s32 CMemoryCard::GetBlocks(s32 size) {
    return size;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0003B6E8) void __thiscall CMemoryCard_Destruct(CMemoryCard* self) {
    self->CMemoryCard::~CMemoryCard();
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0003B6EF) void CMemoryCard::GetSettingsName(char* buf) {
    sprintf(buf, "%s%d", "PON Settings", 4);
}

// PON_TEST: conv=thiscall args=ptr,{0|1|4|-1} ret=void
PON_FUNC(0x0003B70A) void CMemoryCard::GetSaveName(char* buf, s32 index) {
    sprintf(buf, "SHINYSHINY%d", index);
}

// ---- LoadSaveMessage ---------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0003B722) LoadSaveMessage::LoadSaveMessage() {
    id = -1;
    memset(args, 0, sizeof(args));
}

// An index outside 0..1 writes argument 0.
// PON_TEST: conv=thiscall args={-1|0|1|2|5|0x80000000},int ret=void
PON_FUNC(0x0003B73C) void LoadSaveMessage::SetArg(s32 index, s16 value) {
    if (index < 0 || index > 1)
        index = 0;
    args[index] = value;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000100:{-1|0|1|5|12|13|100|0x80000000}
PON_FUNC(0x0003B758) s32 LoadSaveMessage::GetTextId() {
    if (id >= 0 && id < 13)
        return g_loadSaveTextIds[id];
    return -1;
}

// ---- CLoadSaveManager: small helpers --------------------------------------------------------------
// Called by ScheduleLoadLevel (0x001383B3) when it has to wait for the card.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0003B770) void CLoadSaveManager::SetPendingLoad(const s32* pending) {
    memcpy(m_pendingLoad, pending, sizeof(m_pendingLoad));
}

// A request runs and no error bit (0x200/0x400/0x800) is set.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|8|0x208|0x408|0x808|0x108|0xFFFFF1FF|9}
PON_FUNC(0x0003B785) BOOL CLoadSaveManager::IsBusy() {
    if ((m_flags & 8) && !(m_flags & 0xE00))
        return TRUE;
    return FALSE;
}

// The level and load point of a level name text id (-1, -1 if unknown).
// PON_TEST: args=ptr,ptr,{0x1993|0x19A6|0x20B8|0x1FB1|0|-1|0x199E|0x1F84} ret=void
PON_FUNC(0x0003B798) void LoadSave_LevelFromTextId(s32* level, s32* loadpoint, s32 textId) {
    for (s32 i = 0; i < LOADSAVE_LEVEL_COUNT; i++) {
        if (textId == g_loadSaveLevels[i].textId) {
            *level = g_loadSaveLevels[i].level;
            *loadpoint = g_loadSaveLevels[i].loadpoint;
            return;
        }
    }
    *loadpoint = -1;
    *level = -1;
}

// Two-step wait for a card operation: start it (StartWait(op) == 1 moves on and
// returns -1 = busy), then poll the status: 1 or 3 -> 1 (done), 0 or 2 -> 0,
// anything else -> -1. The status goes to *status.
// PON_TEST: conv=thiscall args={0|2|3|8},ptr ret=int seeds=128 use=card poke=0x4F0002A1:{0|1|1|1|2}
// PON_TEST: stub=0x00155950:{0|1|2|-1} stub=0x000D4240:{-1|0|1|2|3|4}
PON_FUNC(0x0003B7E5) s32 CLoadSaveManager::WaitForCard(s32 op, s32* status) {
    switch (m_waitState) {
    case 0: {
        s32 result = g_memoryCard_002EFB50->StartWait(op);
        if (result != 1)
            return result;
        m_waitState++;
        return -1;
    }
    case 1: {
        s32 result = g_memoryCard_002EFB50->GetStatus();
        *status = result;
        switch (result) {
        case 0:
            return 0;
        case 1:
            return 1;
        case 2:
            return 0;
        case 3:
            return 1;
        }
        return -1;
    }
    }
    return 0;
}

// Closes `file` if it is open and its hook value 0xD is 1.
// PON_TEST: conv=thiscall args={0|0x40C00000|0x40C00000} ret=int use=louie poke=0x40C0025C:{0|1|3}
// PON_TEST: stub=0x001396D9:0x40E00000 poke=0x40E00000:{0|1|2}
PON_FUNC(0x0003B840) BOOL CLoadSaveManager::ClosePopup(LouieFile* file) {
    if (file != NULL && (file->m_25C & 1) && *file->GetHookValue(0xD) == 1) {
        g_loadSaveLouie_002EFB4C->file->Close();
        return TRUE;
    }
    return FALSE;
}

// Counts nested busy periods; the first opens overlay 0x45 (a "busy" screen,
// hypothesis), the last closes it. Only while the shell is enabled.
// PON_TEST: conv=thiscall args={0|1} ret=void seeds=128 use=dbg,louie poke=0x40D002E8:{0|1|1|1}
// PON_TEST: poke=0x4F0002C8:{-1|0|1|2} poke=0x4F0002CC:{0|0x40C10000} stub=0x00145B7C:{0|0x40C20000}
PON_FUNC(0x0003B873) void CLoadSaveManager::SetBusy(BOOL busy) {
    if (g_debugSettings->m_2E8 == 0)
        return;
    if (busy) {
        if (m_busyCount++ == 0)
            m_busyFile = Louie_OpenFile_00145B7C(0x45, 0);
    } else if (m_busyCount > 0) {
        if (--m_busyCount == 0 && m_busyFile != NULL)
            g_loadSaveLouie_002EFB4C->CloseFile(m_busyFile);
    }
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000280:{0|0x40C10000}
PON_FUNC(0x0003B8D5) void CLoadSaveManager::CloseMessage() {
    if (m_files[4] != NULL)
        m_files[4]->SendEvent(7, 0);
}

// Reads the "PON Settings" file (0x400 bytes) into `buffer`.
// PON_TEST: conv=thiscall args=ptr ret=int use=card poke=0x4F000148:{8|0} poke=0x4F00014C:{0|1}
// PON_TEST: stub=0x0015568E:{0|1|2}
PON_FUNC(0x0003B8E9) s32 CLoadSaveManager::LoadSettings(void* buffer) {
    char name[64];
    g_memoryCard_002EFB50->GetSettingsName(name);
    return g_memoryCard_002EFB50->ReadFile(m_port, m_slot, LOADSAVE_DIR, name, buffer, LOADSAVE_SETTINGS_SIZE);
}

// Copies the game's option values into m_settings before they are saved.
// PON_TEST: conv=thiscall ret=void seeds=96 poke=0x002EF5A4:{0|1|5} poke=0x002EF5A8:int poke=0x002EF5AC:int
// PON_TEST: poke=0x002EF5B0:int poke=0x002EF5B4:int poke=0x002EF5D0:int poke=0x002EF5D4:int poke=0x002EF5D8:int
// PON_TEST: poke=0x002EF5E0:int poke=0x002EF5B8:{0x42C80000|0x3F000000|0xC2480000|0x7FC00000|0x4F800000}
// PON_TEST: poke=0x002EF5BC:{0x42C70000|0x3FC00000|0xBF000000} poke=0x002EF5C0:{0x41200000|0x3F7FFFFF|0xC1A00000}
// PON_TEST: poke=0x002EF5C4:{0x3F000000|0x40400000|0xC0200000} poke=0x002EF5C8:{0x3F800000|0x3FC00000|0x42C80000}
// PON_TEST: poke=0x002EF5CC:{0x3F800000|0x3F000000|0x3E99999A|0x3DCCCCCD|0x7FC00000}
// PON_TEST: poke=0x002EF5E4:{0x3F800000|0x3F333333|0x3C23D70A|0xBF800000}
PON_FUNC(0x0003B928) void CLoadSaveManager::CopySettingsFromGame() {
    m_settings.m_80 = g_opt_002EF5A8;
    m_settings.m_44 = g_optInvertY_002EF5AC;
    m_settings.m_48 = g_optInvertX_002EF5B0;
    m_settings.m_78 = g_opt_002EF5B4;
    m_settings.m_34 = (s32)g_opt_002EF5B8;
    m_settings.m_30 = (s32)g_opt_002EF5BC;
    m_settings.m_3C = (s32)g_opt_002EF5C0;
    m_settings.m_60 = g_opt_002EF5D0;
    m_settings.m_58 = (f32)(s32)g_opt_002EF5C4;
    m_settings.m_5C = (f32)(s32)g_opt_002EF5C8;
    m_settings.m_74 = (s32)(g_opt_002EF5CC * 50.0f);
    m_settings.m_70 = (s32)(g_optBrightness_002EF5E4 * 50.0f);
    for (s32 i = 0; i < 2; i++)
        m_settings.m_64[i] = g_opt_002EF5D4[i];
    m_settings.m_54 = g_opt_002EF5A4 == 0;
    m_settings.m_6C = g_opt_002EF5E0;
}

// ---- SX2Game.h's save game: implicit constructors emitted here --------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0003BA26) SaveGameLevelSpecific* __thiscall SaveGameLevelSpecific_Construct(SaveGameLevelSpecific* self) {
    new (&self->flags98) Flags_0003A3E1;
    new (&self->flagsC0) Flags_0003A3E1;
    return self;
}

// ---- CLoadSaveManager: file operations --------------------------------------------------------------
// The size of game slot m_gameSlot's file into m_fileSize.
// PON_TEST: conv=thiscall ret=int use=card poke=0x4F0002B4:{0|1|3} poke=0x4F000148:{8|2} poke=0x4F00014C:{0|1}
// PON_TEST: stub=0x001554EA:{0|1|2}
PON_FUNC(0x0003BA3D) s32 CLoadSaveManager::GetGameFileSize() {
    char name[64];
    LoadSave_FormatGameName(m_gameSlot, name);
    return g_memoryCard_002EFB50->GetFileSize(m_port, m_slot, LOADSAVE_DIR, name, &m_fileSize);
}

// PON_TEST: conv=thiscall ret=int use=card poke=0x4F0002B4:{0|1|3} poke=0x4F0002AC:{0|0x40100000}
// PON_TEST: poke=0x4F0002B0:{0x2570|0x400} stub=0x0015568E:{0|1|2}
PON_FUNC(0x0003BA7A) s32 CLoadSaveManager::LoadGameFile() {
    char name[64];
    LoadSave_FormatGameName(m_gameSlot, name);
    return g_memoryCard_002EFB50->ReadFile(m_port, m_slot, LOADSAVE_DIR, name, m_loadBuffer, m_loadSize);
}

// PON_TEST: conv=thiscall ret=int use=card poke=0x4F0002B4:{0|1|3} poke=0x4F0002C0:{0|0x40100000}
// PON_TEST: poke=0x4F0002B8:{0x2570|0x400} stub=0x001557E9:{0|1|2}
PON_FUNC(0x0003BABC) s32 CLoadSaveManager::SaveGameFile() {
    char name[64];
    LoadSave_FormatGameName(m_gameSlot, name);
    return g_memoryCard_002EFB50->WriteFile(m_port, m_slot, LOADSAVE_DIR, name, m_saveBuffer, m_saveSize);
}

// PON_TEST: conv=thiscall ret=int use=card stub=0x001557E9:{0|1|2}
PON_FUNC(0x0003BAFE) s32 CLoadSaveManager::SaveSettings() {
    char name[64];
    g_memoryCard_002EFB50->GetSettingsName(name);
    CopySettingsFromGame();
    return g_memoryCard_002EFB50->WriteFile(m_port, m_slot, LOADSAVE_DIR, name, &m_settings, LOADSAVE_SETTINGS_SIZE);
}

// Saving is enabled (flag 1) and the buffer, if any, is a whole save game.
// PON_TEST: conv=thiscall args={0|0x40100000},{0x2570|0|0x400} ret=int poke=0x4F000104:{0|1|3|2}
PON_FUNC(0x0003BB46) BOOL CLoadSaveManager::CanSave(void* buffer, s32 size) {
    BOOL ok = TRUE;
    if (!(m_flags & 1) || (buffer != NULL && size != LOADSAVE_GAME_SIZE))
        ok = FALSE;
    return ok;
}

// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x4F000120:{0|0|0|1} poke=0x4F000124:{0|0|0|2}
// PON_TEST: poke=0x4F000128:{0|0|0|3} poke=0x4F00012C:{0|0|0|4} poke=0x4F00010C:{11|11|11|3}
PON_FUNC(0x0003BB64) BOOL CLoadSaveManager::IsIdle() {
    BOOL idle = FALSE;
    if (m_checkState == 0 && m_saveState == 0 && m_createState == 0 && m_formatState == 0 &&
        m_request == LOADSAVE_IDLE)
        idle = TRUE;
    return idle;
}

// Starts a new game: a fresh save game, level 3 load point 0.
// PON_TEST: conv=thiscall args=int,int ret=void poke=0x002EED60:0x40100000 poke=0x002CF220:0x40200000
PON_FUNC(0x0003BB82) void CLoadSaveManager::StartNewGame(s32, s32) {
    SaveGame_Init();
    m_flags |= 0x80;
    g_levelSave_002EED60->m_04 = 3;
    g_levelSave_002EED60->m_06 = 0;
    g_levelSave_002EED60->m_00 = -1;
    g_levelSave_002EED60->m_02 = -1;
    g_pPlayer->Reset(true);
    ScheduleLoadLevel_001383B3(g_levelSave_002EED60->m_04, g_levelSave_002EED60->m_06, 0, 0);
    g_newGameStarted_002EEC94 = 1;
}

// The chapter of a level / load point (-1 if none); *isMain: chapter < 0x22.
// PON_TEST: args={3|10|19|5|0|-1},{0|5|4|3|9|1},{0|0x40100000} ret=int seeds=160
PON_FUNC(0x0003BBE8) s32 LoadSave_ChapterOfLevel(s32 level, s32 loadpoint, s32* isMain) {
    for (s32 i = 0; i < LOADSAVE_LEVEL_COUNT; i++) {
        if (g_loadSaveLevels[i].level == level && g_loadSaveLevels[i].loadpoint == loadpoint) {
            if (isMain != NULL)
                *isMain = g_loadSaveLevels[i].chapter < 0x22;
            return g_loadSaveLevels[i].chapter;
        }
    }
    return -1;
}

// PON_TEST: args={0x1993|0x19A6|0x20B8|0x1FB1|0|-1|0x199E|0x19BC},{0|0x40100000} ret=int seeds=96
PON_FUNC(0x0003BC3C) s32 LoadSave_ChapterOfTextId(s32 textId, s32* isMain) {
    for (s32 i = 0; i < LOADSAVE_LEVEL_COUNT; i++) {
        if (g_loadSaveLevels[i].textId == textId) {
            if (isMain != NULL)
                *isMain = g_loadSaveLevels[i].chapter < 0x22;
            return g_loadSaveLevels[i].chapter;
        }
    }
    if (isMain != NULL)
        *isMain = 0;
    return -1;
}

// The overlay event for a load-check result: 0 -> 7, 2 -> 8, else 1.
// PON_TEST: conv=thiscall args={0|1|2|3|-1} ret=int
PON_FUNC(0x0003BC8F) s32 CLoadSaveManager::LoadResultEvent(s32 result) {
    switch (result) {
    case 0:
        return 7;
    case 2:
        return 8;
    }
    return 1;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0003BCAB) void CLoadSaveManager::ResetSlotNames() {
    for (s32 i = 0; i < 5; i++)
        m_fileSizes[i] = -1;
    for (s32 i = 0; i < 4; i++)
        m_settings.m_20[i] = 0x1DD3;
}

// Applies all 17 option values of the manager's settings.
// PON_TEST: ret=void
PON_FUNC(0x0003BCC8) void LoadSave_ApplyAllSettings() {
    for (s32 i = 0; i < 0x11; i++)
        Louie_ApplySetting_0013E5AD(i, NULL);
}

// The size of the "PON Settings" file into m_fileSize.
// PON_TEST: conv=thiscall ret=int use=card stub=0x001554EA:{0|1|2}
PON_FUNC(0x0003BCDD) s32 CLoadSaveManager::GetSettingsFileSize() {
    char name[64];
    g_memoryCard_002EFB50->GetSettingsName(name);
    return g_memoryCard_002EFB50->GetFileSize(m_port, m_slot, LOADSAVE_DIR, name, &m_fileSize);
}

// Reads the sizes of the settings file and the four game files into
// m_fileSizes (-1: no file): -1 while busy, 1 when done, 0 on failure.
// PON_TEST: conv=thiscall ret=int seeds=160 use=card poke=0x4F000150:{0|0x100|0x101|0x103|0x104|0x105|0x1FF|0x200|4}
// PON_TEST: stub=0x001554EA:{0|1|1|2} stub=0x0003B7E5:{1|1|0|-1} stub=0x0003BCDD:{0|1|1}
// PON_TEST: poke=0x4F0002BC:{-1|0x400|0x2570}
PON_FUNC(0x0003BD19) s32 CLoadSaveManager::Update_FileSizes() {
    switch (m_sizeState) {
    case 0:
        if (GetSettingsFileSize() == 1) {
            for (s32 i = 0; i < 5; i++)
                m_fileSizes[i] = -1;
            m_waitResult = -1;
            m_sizeState++;
            m_fileIndex = 0;
            m_waitState = 0;
            return -1;
        }
        break;
    case 1: {
        s32 result = WaitForCard(8, &m_waitResult);
        if (result != 1)
            return result;
        m_fileSizes[m_fileIndex] = m_fileSize;
        if (m_fileIndex == 4)
            return 1;
        if (m_fileIndex < 4) {
            char name[64];
            LoadSave_FormatGameName(m_fileIndex++, name);
            if (g_memoryCard_002EFB50->GetFileSize(m_port, m_slot, LOADSAVE_DIR, name, &m_fileSize) == 1) {
                m_waitState = 0;
                return -1;
            }
        }
        break;
    }
    }
    return 0;
}

// Starts request `request` (see m_request) with all sub-state machines at 0.
// PON_TEST: conv=thiscall args={0|3|4|5} ret=void
PON_FUNC(0x0003BDD5) void CLoadSaveManager::SetRequest(s32 request) {
    m_flags |= 8;
    m_checkState = 0;
    m_saveState = 0;
    m_createState = 0;
    m_formatState = 0;
    m_loadState = 0;
    m_request = request;
}

// Retries the last save (flag 0x10); `file`, if any, gets hook value 0xD = 1
// and event 6 and becomes the message file.
// PON_TEST: conv=thiscall args={0|0x40C00000} ret=void stub=0x0003BB46:{0|1|1} stub=0x001396D9:0x40E00000
PON_FUNC(0x0003BDF4) void CLoadSaveManager::SetRetrySaveState(LouieFile* file) {
    if (!CanSave(m_saveBuffer, m_saveSize)) {
        RimTrace("CLoadSaveManager::SetRetrySaveState called, but save was disabled because of no space\n");
        return;
    }
    if (file != NULL) {
        *file->GetHookValue(0xD) = 1;
        m_files[4] = file;
        file->SendEvent(6, 0);
    }
    m_flags |= 0x10;
    SetRequest(3);
}

// The boot check of the card (context 0). /GL: the original keeps `this` in ECX
// across IsIdle (which preserves it), so the test runs IsIdle.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void execute=0x0003BB64 poke=0x4F000120:{0|0|1}
// PON_TEST: poke=0x4F00010C:{11|11|11|0}
PON_FUNC(0x0003BE54) void CLoadSaveManager::Hook_MemCardBoot(LouieHookData* hook, LouieFile* file) {
    if (!IsIdle()) {
        RimTrace("CLoadSaveManager::Hook_MemCardBoot -- MEMORY CARD WAS NOT IDLE!  skipping.\n");
        return;
    }
    m_hooks[0] = hook;
    m_files[0] = file;
    m_op = 3;
    m_saveSize = LOADSAVE_GAME_SIZE;
    SetRequest(0);
}

extern s32 g_pendingLoad_002EED48;
PON_REF(0x002EED48, &g_pendingLoad_002EED48);
extern s32 g_pendingLoad_002EED4C;
PON_REF(0x002EED4C, &g_pendingLoad_002EED4C);
extern s32 g_pendingLoad_002EED50;
PON_REF(0x002EED50, &g_pendingLoad_002EED50);

// Hands the deferred ScheduleLoadLevel arguments back (the first two swapped).
// PON_TEST: conv=thiscall ret=void poke=0x002EED4C:int poke=0x002EED50:int
PON_FUNC(0x0003BE99) void CLoadSaveManager::DoPendingLoad() {
    RimTrace("DoPendingLoad -- ScheduleLoadLevel: [%d,%d] has been resumed\n", g_pendingLoad_002EED4C,
             g_pendingLoad_002EED50);
    g_pendingLoad_002EED48 = m_pendingLoad[0];
    g_pendingLoad_002EED44[0] = m_pendingLoad[1];
    g_pendingLoad_002EED4C = m_pendingLoad[2];
    g_pendingLoad_002EED50 = m_pendingLoad[3];
    g_pendingLoadSet_002EED58 = 1;
    for (s32 i = 0; i < 4; i++)
        m_pendingLoad[i] = -1;
}

// Ends the current request (idle) and resumes a deferred level load.
// PON_TEST: conv=thiscall ret=void poke=0x4F000110:{-1|-1|0|3}
PON_FUNC(0x0003BEE9) void CLoadSaveManager::Finish() {
    m_flags &= ~0x40u;
    m_checkState = 0;
    m_saveState = 0;
    m_createState = 0;
    m_formatState = 0;
    m_request = LOADSAVE_IDLE;
    if (m_pendingLoad[0] != -1)
        DoPendingLoad();
}

// Writes `value` to the hook value of context `context` and sends its event.
// PON_TEST: conv=thiscall args={-1|0|1|2|4|5},int ret=void poke=0x4F000270:{0|0x40C00000|0x40C00000}
// PON_TEST: poke=0x4F000284:{0|0x40C10000|0x40C10000} poke=0x4F000274:{0|0x40C00000} poke=0x4F000288:{0|0x40C10000}
// PON_TEST: poke=0x4F000278:0x40C00000 poke=0x4F00028C:0x40C10000 poke=0x4F000280:0x40C00000 poke=0x4F000294:0x40C10000
// PON_TEST: stub=0x001396D9:0x40E00000
PON_FUNC(0x0003BF0E) void CLoadSaveManager::SendOverlayCallback(s32 context, s32 value) {
    if (context < 0 || context >= 5) {
        RimTrace("CLoadSaveManager::SendOverlayCallback.  Invalid context %d\n", context);
        return;
    }
    LouieHookData** hook = &m_hooks[context];
    LouieFile** file = &m_files[context];
    if (*hook != NULL && *file != NULL) {
        *(*file)->GetHookValue((*hook)->valueId) = value;
        (*file)->SendEvent((*hook)->eventId, 0);
        *file = NULL;
        *hook = NULL;
    }
}

// PON_TEST: conv=thiscall ret=int seeds=96 poke=0x4F00015C:{-1|0|-5} poke=0x4F000160:{-1|0x2570}
// PON_TEST: poke=0x4F000164:{-1|-2} poke=0x4F000168:{-1|7}
PON_FUNC(0x0003BF6D) BOOL CLoadSaveManager::HasGameFile() {
    for (s32 i = 1; i < 5; i++) {
        if (m_fileSizes[i] >= 0)
            return TRUE;
    }
    return FALSE;
}

// Free blocks after the missing files are written (3 blocks per existing file
// are counted as reusable); returns whether a file is missing.
// PON_TEST: conv=thiscall args=ptr ret=int seeds=96 poke=0x4F000158:{-1|0x400} poke=0x4F00015C:{-1|0x2570}
// PON_TEST: poke=0x4F000160:{-1|0} poke=0x4F000164:{-1|5} poke=0x4F000168:{-1|-2}
PON_FUNC(0x0003BF88) BOOL CLoadSaveManager::GetFreeBlocks(s32* blocks) {
    s32 used = 0;
    BOOL missing = FALSE;
    for (s32 i = 0; i < 5; i++) {
        if (m_fileSizes[i] == -1)
            missing = TRUE;
        else
            used += 3;
    }
    *blocks = MemCard_FreeBlocks_00155272() - used;
    return missing;
}

// PON_TEST: conv=thiscall args={0|1|3|-1},int ret=int
PON_FUNC(0x0003BFBB) s32 CLoadSaveManager::SetCardInfo(s32 result, u8 info) {
    m_cardInfo = info;
    if (result == 0) {
        for (s32 i = 0; i < 5; i++)
            m_fileSizes[i] = -1;
    }
    return result;
}

// Initialises the card once (flag 2; 0x800 on failure). 1 if it was done before.
// PON_TEST: conv=thiscall ret=int use=card poke=0x4F000104:{0|2|0x801|0xFFFFFFFD} stub=0x000D4240:{0|1|2}
PON_FUNC(0x0003BFE0) BOOL CLoadSaveManager::InitCard() {
    if (m_flags & 2)
        return TRUE;
    if (g_memoryCard_002EFB50->Initialise() == 1)
        m_flags |= 2;
    else
        m_flags = (m_flags & ~2u) | 0x800;
    return FALSE;
}

// *removed = whether the card went away (only when its status changed).
// PON_TEST: conv=thiscall args=ptr ret=void use=card poke=0x4F000100:{0|1|2} stub=0x000D4240:{-1|0|1|2}
PON_FUNC(0x0003C016) void CLoadSaveManager::CheckCardRemoved(s32* removed) {
    s32 status = g_memoryCard_002EFB50->GetStatus();
    if (status != -1 && m_cardStatus != status)
        *removed = status == 0;
}

// Context 3 (load check / load game) gets event 0xE.
// PON_TEST: conv=thiscall ret=void poke=0x4F000290:{0|0x40C10000} poke=0x4F00027C:{0|0x40C00000}
PON_FUNC(0x0003C03E) void CLoadSaveManager::SendOptionsEvent() {
    if (m_hooks[3] != NULL && m_files[3] != NULL) {
        m_files[3]->SendEvent(0xE, 0);
        m_hooks[3] = NULL;
        m_files[3] = NULL;
    }
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=void stub=0x001396D9:0x40E00000 poke=0x40E00000:int
PON_FUNC(0x0003C06D) void CLoadSaveManager::SetGameSlotFromHook(LouieHookData* hook, LouieFile* file) {
    m_gameSlot = *file->GetHookValue(hook->valueId);
}

// `new LoadSaveMessage[capacity]` (SU_CommonFunctions.h line 0x152) as MSVC 7.1
// compiled it: no count cookie, the CRT's vector constructor iterator.
// PON_TEST: conv=thiscall args={5|1|0} ret=ptr stub=0x00046D5B:{0|0x40100000}
PON_FUNC(0x0003C08C) LoadSaveMessageArray::LoadSaveMessageArray(s32 capacity) {
    count = 0;
    this->capacity = capacity;
    void* block = operator new(capacity * sizeof(LoadSaveMessage), SU_COMMONFUNCTIONS_FILE, 0x152);
    LoadSaveMessage* array = NULL;
    if (block != NULL) {
        VectorConstructorIterator_00011087(block, sizeof(LoadSaveMessage), capacity, (void*)&LoadSaveMessage_Ctor_0003B722);
        array = (LoadSaveMessage*)block;
    }
    data = array;
}

// The default options; then every option is applied to the game.
// PON_TEST: conv=thiscall ret=ptr poke=0x002EEC58:{0|1|2|3|-1}
PON_FUNC(0x0003C10E) PonSettings::PonSettings() {
    m_88 = 0;
    memset(m_00, -1, sizeof(m_00));
    memset(m_10, -1, sizeof(m_10));
    for (s32 i = 0; i < 4; i++)
        m_20[i] = 0x1DD3;
    m_74 = 50;
    m_70 = 50;
    m_30 = 100;
    m_34 = 100;
    m_7C = 0;
    s32 value = 1;
    if (g_language_002EEC58 == 0 || g_language_002EEC58 == 1 || g_language_002EEC58 == 2)
        value = 0;
    m_38 = 100;
    m_3C = 100;
    m_58 = 0.5f;
    m_80 = value;
    m_78 = 1;
    m_40 = 0;
    m_44 = 1;
    m_48 = 0;
    m_4C = 0;
    m_50 = 0;
    m_54 = 1;
    m_5C = 1.0f;
    m_60 = 1;
    m_64[0] = 0;
    m_64[1] = 0;
    m_6C = 1;
    m_84 = 0;
    memset(m_8C, 0, sizeof(m_8C));
    for (s32 i = 0; i < 0x11; i++)
        Louie_ApplySetting_0013E5AD(i, this);
}

// Drops every overlay context; outside the front end the new-game flag too.
// /GL: the original calls Finish with the ECX that IsIdle preserved, so the
// test runs IsIdle.
// PON_TEST: conv=thiscall ret=void execute=0x0003BB64 poke=0x4F000120:{0|0|2} poke=0x4F00010C:{11|11|5}
// PON_TEST: stub=0x0013F031:{0|1|0x100}
PON_FUNC(0x0003C1EA) void CLoadSaveManager::ResetHooks() {
    if (!IsIdle())
        Finish();
    m_busyFile = NULL;
    memset(m_files, 0, sizeof(m_files));
    memset(m_hooks, 0, sizeof(m_hooks));
    for (s32 i = 0; i < 5; i++)
        m_fileSizes[i] = -1;
    if (!IsFrontEnd_0013F031())
        m_flags &= ~0x80u;
}

// Makes sure the "PON" directory exists: -1 while busy, 1 done, 0 failed.
// PON_TEST: conv=thiscall ret=int seeds=160 use=card poke=0x4F000128:{0|1|2|3|4|5|6|7|-1}
// PON_TEST: poke=0x4F000140:{0|1} poke=0x40A00008:{0|1} stub=0x0015546B:{0|1|1|2} stub=0x0003B7E5:{1|1|0|-1}
// PON_TEST: stub=0x00155410:{0|1|1|-1} stub=0x00155459:{0|1|1|2} stub=0x00155950:{0|1|1|-1}
PON_FUNC(0x0003C240) s32 CLoadSaveManager::Update_CreateDir() {
    s32 result;
    switch (m_createState) {
    case 0:
        result = g_memoryCard_002EFB50->FindDir(m_port, m_slot, LOADSAVE_DIR, &m_dirFound);
        if (result == 1) {
            m_waitResult2 = -1;
            m_waitState = 0;
            m_createState = 1;
            return -1;
        }
        break;
    case 1:
        result = WaitForCard(3, &m_waitResult);
        if (result == 1) {
            if (m_dirFound != 0) {
                g_memoryCard_002EFB50->m_0C = 0;
                m_createState++;
                return -1;
            }
            m_createState = 3;
            return -1;
        }
        break;
    case 2:
        result = g_memoryCard_002EFB50->OpenDir(m_port, m_slot, LOADSAVE_DIR);
        if (result == 1) {
            if (g_memoryCard_002EFB50->m_08 == 0) {
                m_createState = 5;
                return -1;
            }
            m_createState = 6;
            return 1;
        }
        break;
    case 3:
        result = g_memoryCard_002EFB50->CreateDir(m_port, m_slot, LOADSAVE_DIR);
        if (result == 1) {
            m_createState = 4;
            return -1;
        }
        break;
    case 4:
        result = g_memoryCard_002EFB50->StartWait(4);
        if (result == 1) {
            m_createState = 5;
            return -1;
        }
        break;
    case 5:
        result = g_memoryCard_002EFB50->DeleteDir(8, 0, LOADSAVE_DIR);
        if (result == 1) {
            m_createState = 6;
            return 1;
        }
        break;
    case 6:
        return -1;
    default:
        Finish();
        return -1;
    }
    if (result != 0)
        return -1;
    return 0;
}

// Shows a message box in `file` (closing an open popup first); `file` becomes
// the message file (context 4).
// PON_TEST: conv=thiscall args={0|0x40C00000},ptr,int,int,ptr ret=void
PON_FUNC(0x0003C38F) void CLoadSaveManager::ShowMessage(LouieFile* file, s32* desc, s32 count, s32 a3, s32* extra) {
    if (file != NULL) {
        ClosePopup(file);
        m_files[4] = file;
        file->ShowChoicePrompt(desc, count, a3, extra);
    }
}

// Format check, state 0: *result = 4 (card removed), 3 (formatted) or the
// "format?" question (status 2: unformatted).
// PON_TEST: conv=thiscall args=ptr ret=void use=card poke=0x002EFB4C:{0|0x40B00000|0x40B00000}
// PON_TEST: poke=0x40B00000:{0|0x40C00000} stub=0x000D4240:{-1|0|1|2|2|2|3}
PON_FUNC(0x0003C3C2) void CLoadSaveManager::Update_GetCardFormattedStatus(s32* result) {
    s32 status = g_memoryCard_002EFB50->GetStatus();
    if (status == -1)
        return;
    if (status == 0) {
        RimTrace("CLoadSaveManager::Update_GetCardFormattedStatus -- card removed!\n");
        *result = 4;
        return;
    }
    if (status != 2) {
        *result = 3;
        return;
    }
    LouieFile* file = LoadSave_ActiveFile();
    if (file != NULL) {
        s32 desc[8];
        desc[0] = 0x1DA9;
        desc[1] = 0;
        desc[2] = 3;
        desc[3] = 0x69;
        desc[4] = 2;
        desc[5] = 0x68;
        desc[6] = 0x1988;
        desc[7] = 1;
        ShowMessage(file, desc, 8, 1, NULL);
        m_formatState = 5;
    }
}

// The format check: -1 busy, 0 error, 1 formatted now, 2 declined, 3/4 from state 0.
// PON_TEST: conv=thiscall ret=int seeds=160 use=card poke=0x4F00012C:{0|1|2|3|4|5|6}
// PON_TEST: stub=0x000D4240:{-1|0|1|2|2} stub=0x00155926:{0|1|1} stub=0x0003B7E5:{1|1|0|-1}
// PON_TEST: out=0x0003B7E5:1:{0|1|2|3} out=0x0003C3C2:0:{-1|3|4}
// Finish (0x0003BEE9) takes no arguments, but it ends in a tail jump, so the
// harness cannot cap the words it compares and takes the local `result` at
// [esp] for an argument: argmask=0x0003BEE9:0:0.
// PON_TEST: argmask=0x0003BEE9:0:0
PON_FUNC(0x0003C46B) s32 CLoadSaveManager::Update_FormatCheck() {
    s32 result = -1;
    switch (m_formatState) {
    case 0:
        Update_GetCardFormattedStatus(&result);
        return result;
    case 1: {
        s32 status = g_memoryCard_002EFB50->GetStatus();
        if (status == 2) {
            if (g_memoryCard_002EFB50->Format(m_port, m_slot) == 1) {
                m_formatState++;
                m_waitState = 0;
                return result;
            }
        } else {
            if (status == -1)
                return result;
            m_cardStatus = status;
        }
        break;
    }
    case 2: {
        s32 status;
        s32 wait = WaitForCard(2, &status);
        if (wait == 1) {
            m_cardStatus = status;
            return 1;
        }
        if (wait != 0)
            return result;
        break;
    }
    case 3:
        return 2;
    case 5:
        if (g_memoryCard_002EFB50->GetStatus() == 0) {
            RimTrace("CLoadSaveManager::Update_FormatCheck -- FORMATCHECK_IDLE card removed!\n");
            result = 4;
        }
        return result;
    default:
        Finish();
        return result;
    }
    RimTrace("Update_FormatCheck -- error.  last state was %d\n", m_formatState);
    return 0;
}

// "Saving options" message (ECX passes through to ShowMessage).
// PON_TEST: conv=thiscall ret=void poke=0x002EFB4C:{0|0x40B00000|0x40B00000} poke=0x40B00000:{0|0x40C00000}
PON_FUNC(0x0003C545) void CLoadSaveManager::ShowSavingOptions() {
    LouieFile* file = LoadSave_ActiveFile();
    if (file != NULL) {
        s32 desc[8];
        desc[0] = 0x1DC5;
        desc[1] = 0;
        desc[2] = 3;
        desc[3] = 0x75;
        desc[4] = 2;
        desc[5] = 0x74;
        desc[6] = 0x1988;
        desc[7] = 1;
        ShowMessage(file, desc, 8, 1, NULL);
    }
}

// PON_TEST: conv=thiscall ret=int stub=0x0003BAFE:{0|1|1|1|2} poke=0x4F000104:{0|5|0xFFFFFFFF}
// PON_TEST: poke=0x4F0002C0:{0|0x40100000|0x40100000} poke=0x4F0002B8:{0|0x2570|-1}
PON_FUNC(0x0003C5A3) BOOL CLoadSaveManager::SaveSettingsNow() {
    if (SaveSettings() == 1) {
        u32 flags = (m_flags & ~4u) | 0x1000;
        m_flags = flags;
        if (m_saveBuffer != NULL && m_saveSize > 0)
            m_flags = flags | 4;
        m_fileIndex = 0;
        return TRUE;
    }
    return FALSE;
}

// SaveGame's implicit constructor (emitted here; SX2Game.cpp's static
// initializer 0x00218E20 jumps to it for g_saveGame).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0003C5E2) SaveGame* __thiscall SaveGame_Construct(SaveGame* self) {
    new (&self->flags98All) Flags_0003A3E1;
    new (&self->flagsAC) Flags_0003A3E1;
    VectorConstructorIterator_00011087(self->levels, sizeof(SaveGameLevelSpecific), 51,
                                       (void*)&SaveGameLevelSpecific_Ctor_0003BA26);
    return self;
}

// A save failed: report the card status, close the message file (event 9) and
// show the error (m_errorText or 0x1DD4).
// PON_TEST: conv=thiscall ret=int seeds=96 use=card poke=0x4F000100:{0|1|2} stub=0x000D4240:{-1|0|1|2}
// PON_TEST: poke=0x4F000280:{0|0x40C10000} poke=0x4F0002C4:{-1|0x1DE0} poke=0x002EFB4C:{0|0x40B00000}
// PON_TEST: poke=0x40B00000:0x40C00000
PON_FUNC(0x0003C617) s32 CLoadSaveManager::HandleSaveError() {
    s32 status = g_memoryCard_002EFB50->GetStatus();
    if (status != -1) {
        if (status == 0)
            RimTrace("CLoadSaveManager::HandleSaveError() -- card was removed!\n");
        if (m_cardStatus != status) {
            RimTrace("CLoadSaveManager::HandleSaveError() -- detected card status changed from %d to %d!\n",
                     m_cardStatus, status);
            m_cardStatus = status;
        }
        SetBusy(FALSE);
        if (m_files[4] != NULL) {
            m_files[4]->SendEvent(9, 0);
            m_files[4] = NULL;
            m_hooks[4] = NULL;
        }
        s32 desc[8];
        desc[0] = 0x1DD4;
        desc[1] = 0;
        desc[2] = 4;
        desc[3] = 0x6E;
        desc[4] = 1;
        desc[5] = 0x6F;
        desc[6] = 0x1988;
        desc[7] = 1;
        if (m_errorText != -1) {
            desc[0] = m_errorText;
            m_errorText = -1;
        }
        ShowMessage(LoadSave_ActiveFile(), desc, 8, 1, NULL);
        m_saveState = 6;
    }
    return status;
}

// The function-local `static SaveGame` of SaveSlotBackup (guard bit 0 at
// 0x002EEBA0), written out: SaveGame has no destructor, so no atexit.
PON_DATA(0x002EC630) u32 g_saveSlotBackup[LOADSAVE_GAME_SIZE / 4];
PON_DATA(0x002EEBA0) u32 g_saveSlotBackupGuard;

// Writes an empty save game (zeros) to save file `index` ("SHINYSHINY%d").
// PON_TEST: conv=thiscall args={0|1|3} ret=int use=card poke=0x002EEBA0:{0|1|0x101} stub=0x001557E9:{0|1}
PON_FUNC(0x0003C6F9) s32 CLoadSaveManager::SaveSlotBackup(s32 index) {
    if (!(g_saveSlotBackupGuard & 1)) {
        g_saveSlotBackupGuard |= 1;
        SaveGame_Construct((SaveGame*)g_saveSlotBackup);
    }
    char name[32];
    memset(g_saveSlotBackup, 0, LOADSAVE_GAME_SIZE);
    g_memoryCard_002EFB50->GetSaveName(name, index);
    return g_memoryCard_002EFB50->WriteFile(m_port, m_slot, LOADSAVE_DIR, name, g_saveSlotBackup, LOADSAVE_GAME_SIZE);
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int poke=0x4F000104:{0|1|0xFFFFFFFE}
PON_FUNC(0x0003C782) BOOL CLoadSaveManager::SaveOptions(LouieHookData*, LouieFile*) {
    if (m_flags & 1) {
        ShowSavingOptions();
        return TRUE;
    }
    RimTrace("CLoadSaveManager::SaveOptions(LouieHookData* , LouieFile*) called, but autosave is disabled!  Skipping save!\n");
    return FALSE;
}

// Louie's save entry (0x00144831). /GL: the original keeps `buffer`/`size` in
// ESI/EDX and `this` in ECX across CanSave and IsIdle, so the test runs them.
// PON_TEST: conv=thiscall args={0|0x40100000},{0x2570|0x400} ret=int seeds=96 execute=0x0003BB46,0x0003BB64
// PON_TEST: poke=0x4F000104:{0|1|1|1} poke=0x4F000120:{0|0|1} poke=0x4F00010C:{11|11|11|3}
PON_FUNC(0x0003C7A2) BOOL CLoadSaveManager::Save(void* buffer, s32 size) {
    if (!CanSave(buffer, size)) {
        RimTrace("CLoadSaveManager::Save(void*, int) was called but autosave was disabled!  Skipping save!\n");
        return FALSE;
    }
    if (!IsIdle())
        return FALSE;
    m_saveBuffer = buffer;
    m_saveSize = size;
    SetRequest(3);
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,int,int,ptr ret=void
PON_FUNC(0x0003C7E8) void CLoadSaveManager::Load(void* buffer, s32 size, s32 slot, void (*onLoaded)()) {
    m_loadBuffer = buffer;
    m_loadSize = size;
    m_onLoaded = onLoaded;
    m_gameSlot = slot;
    Finish();
    SetRequest(5);
}

// The load check (context 3): the hook value chooses the options (2: 3, 0: 2).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void stub=0x0003BB64:{0|1|1|1} stub=0x001396D9:0x40E00000
// PON_TEST: poke=0x40E00000:{0|1|2|3}
PON_FUNC(0x0003C825) void CLoadSaveManager::Hook_LoadCheck(LouieHookData* hook, LouieFile* file) {
    if (!IsIdle())
        return;
    m_op = 0;
    s32 value = *file->GetHookValue(hook->valueId);
    if (value == 2)
        m_op |= 3;
    else if (value == 0)
        m_op |= 2;
    m_hooks[3] = hook;
    m_files[3] = file;
    SetRequest(4);
}

// Closes the message file (event 8); after a completed save (flag 0x40) the
// save state machine shows "saved" for 30 frames, else the request ends.
// PON_TEST: conv=thiscall ret=void poke=0x4F000280:{0|0x40C10000|0x40C10000} poke=0x4F000104:{0|0x40|0xFFFFFFFF}
PON_FUNC(0x0003C879) void CLoadSaveManager::FinishSave() {
    if (m_files[4] != NULL) {
        m_files[4]->SendEvent(8, 0);
        m_files[4] = NULL;
        m_hooks[4] = NULL;
        if (m_flags & 0x40) {
            m_saveState++;
            m_finishDelay = 0x1E;
            return;
        }
    }
    Finish();
}

// PON_TEST: conv=thiscall ret=void stub=0x0003B68E:{0|1} poke=0x002EFB4C:0x40B00000 poke=0x40B00000:int
PON_FUNC(0x0003C8B5) void CLoadSaveManager::RetrySave() {
    SetRetrySaveState(LoadSave_IsEnabled() ? g_loadSaveLouie_002EFB4C->file : NULL);
}

// "Not enough space" (context 2), with the blocks a save game needs.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void seeds=96 poke=0x002EFB4C:{0|0x40B00000|0x40B00000}
// PON_TEST: poke=0x40B00000:{0|0x40C00000} poke=0x002EFB50:{0|0x40A00000|0x40A00000} poke=0x40A00000:0x002ABFAC
// PON_TEST: stub=0x00155454:{0|3|7|0x2570|-1}
PON_FUNC(0x0003C8D6) void CLoadSaveManager::ShowNoSpace(LouieHookData* hook, LouieFile* file) {
    LouieFile* active = LoadSave_ActiveFile();
    if (active != NULL) {
        m_hooks[2] = hook;
        m_files[2] = file;
        s32 extra[2];
        extra[0] = 0;
        extra[1] = 0;
        s32 needed = g_memoryCard_002EFB50 != NULL ? g_memoryCard_002EFB50->GetBlocks(LOADSAVE_GAME_SIZE)
                                                   : LOADSAVE_GAME_SIZE;
        u32 blocks = g_memoryCard_002EFB50 != NULL ? (u32)g_memoryCard_002EFB50->GetBlocks(LOADSAVE_GAME_SIZE)
                                                   : LOADSAVE_GAME_SIZE;
        s32 desc[8];
        desc[0] = 0x1DA7;
        desc[1] = 0;
        desc[2] = 3;
        desc[3] = 0x67;
        desc[4] = 2;
        desc[5] = 0x66;
        desc[6] = 0x1988;
        desc[7] = 1;
        extra[0] = needed - blocks % 5 + 10;
        ShowMessage(active, desc, 8, 1, extra);
    }
}

// PON_TEST: conv=thiscall args=ptr,int ret=void poke=0x002EFB4C:{0|0x40B00000|0x40B00000}
// PON_TEST: poke=0x40B00000:{0|0x40C00000} poke=0x0030FF5C:int
PON_FUNC(0x0003C9A5) void CLoadSaveManager::ShowPrompt(s32* desc, s32 count) {
    LouieFile* file = LoadSave_ActiveFile();
    if (file != NULL) {
        s32 extra[2];
        extra[0] = g_dashboardBlocks_0030FF5C;
        extra[1] = 0;
        ShowMessage(file, desc, count, 1, extra);
    }
}

// PON_TEST: conv=thiscall args=int,{-1|0|7},{-1|0|9} ret=void poke=0x002EFB4C:{0|0x40B00000|0x40B00000}
// PON_TEST: poke=0x40B00000:{0|0x40C00000}
PON_FUNC(0x0003C9E0) void CLoadSaveManager::ShowSpaceMessage(s32 text, s32 a2, s32 a3) {
    LouieFile* file = LoadSave_ActiveFile();
    if (file != NULL) {
        s32 extra[2];
        extra[0] = 0;
        extra[1] = 0;
        if (a2 != -1)
            extra[0] = a2;
        if (a3 != -1)
            extra[1] = a3;
        s32 desc[8];
        desc[0] = text;
        desc[1] = 0;
        desc[2] = 4;
        desc[3] = 0x6B;
        desc[4] = 2;
        desc[5] = 0x6A;
        desc[6] = 0x1988;
        desc[7] = 1;
        ShowMessage(file, desc, 8, 1, extra);
    }
}

// PON_TEST: conv=thiscall args=int ret=void poke=0x002EFB4C:{0|0x40B00000|0x40B00000} poke=0x40B00000:{0|0x40C00000}
PON_FUNC(0x0003CA60) void CLoadSaveManager::ShowErrorMessage(s32 text) {
    LouieFile* file = LoadSave_ActiveFile();
    if (file != NULL) {
        s32 desc[8];
        desc[0] = text;
        desc[1] = 0;
        desc[2] = 2;
        desc[3] = 0x6C;
        desc[4] = 3;
        desc[5] = 0x6D;
        desc[6] = 0x1988;
        desc[7] = 1;
        ShowMessage(file, desc, 8, 1, NULL);
    }
}

// PON_TEST: conv=thiscall args=int ret=void poke=0x002EFB4C:{0|0x40B00000|0x40B00000} poke=0x40B00000:{0|0x40C00000}
PON_FUNC(0x0003CAC1) void CLoadSaveManager::ShowCardMessage(s32 text) {
    LouieFile* file = LoadSave_ActiveFile();
    if (file != NULL) {
        file->m_2C0 = 1;
        s32 desc[8];
        desc[0] = text;
        desc[1] = 0;
        desc[2] = 2;
        desc[3] = 0x70;
        desc[4] = 0x1DB4;
        desc[5] = 0x71;
        desc[6] = 0x1988;
        desc[7] = 1;
        ShowMessage(file, desc, 8, 1, NULL);
    }
}

// Shows the queued messages as static popups, newest first, and empties the queue.
// PON_TEST: conv=thiscall ret=void seeds=96 poke=0x4F00013C:{-1|0|1|3|4|5} poke=0x4F000134:0x40100000
// PON_TEST: poke=0x40100000:int poke=0x40100004:int poke=0x40100008:int poke=0x4010000C:int poke=0x40100010:int
// PON_TEST: poke=0x40100014:int poke=0x40100018:int poke=0x4010001C:int stub=0x0003B758:int
PON_FUNC(0x0003CB28) void CLoadSaveManager::ShowQueuedMessages() {
    s32 count = m_messages.count;
    if (count > 0 && count < 5) {
        for (s32 i = count - 1; i >= 0; i--) {
            s32 args[2];
            args[0] = m_messages.data[i].args[0];
            args[1] = m_messages.data[i].args[1];
            ShowStaticPopup_000F88E7(m_messages.data[i].GetTextId(), args);
        }
        m_messages.count = 0;
    }
}

// Queues a message while the shell shows them (Louie +0x5F4), at most 5.
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x002EFB4C:{0|0x40B00000|0x40B00000} poke=0x40B005F4:{0|1|0x100}
// PON_TEST: poke=0x4F00013C:{0|2|4|5} poke=0x4F000134:0x40200000 poke=0x40000100:int poke=0x40000104:int
PON_FUNC(0x0003CB7F) void CLoadSaveManager::QueueMessage(LoadSaveMessage* message) {
    if (g_loadSaveLouie_002EFB4C != NULL && g_loadSaveLouie_002EFB4C->m_5F4 != 0 && m_messages.count < 5) {
        m_messages.data[m_messages.count] = *message;
        m_messages.count++;
    }
}

// The out-of-line copy of the array's inline destructor (only the unwind handler
// of the constructor below uses it).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0003CBB7) void __thiscall LoadSaveMessageArray_Destruct(LoadSaveMessageArray* self) {
    self->LoadSaveMessageArray::~LoadSaveMessageArray();
}

// Louie's constructor (0x00144981) builds it at +0x20.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0003CBBF) CLoadSaveManager::CLoadSaveManager()
    : m_cardStatus(1), m_flags(9), m_op(0), m_request(LOADSAVE_IDLE), m_checkState(0), m_saveState(0),
      m_createState(0), m_formatState(0), m_loadState(0), m_messages(5), m_port(8), m_slot(0), m_fileIndex(0),
      m_sizeState(0), m_finishDelay(0x1E), m_053(0), m_054(0), m_onLoaded(NULL), m_19C(0), m_cardInfo(0),
      m_loadBuffer(NULL), m_loadSize(0), m_gameSlot(0), m_saveSize(0), m_fileSize(0), m_saveBuffer(NULL),
      m_errorText(-1), m_busyCount(0) {
    m_070 = 0;
    ResetHooks();
    for (s32 i = 0; i < 4; i++)
        m_pendingLoad[i] = -1;
}

// Louie's destructor (0x001449A9) calls it for +0x20; only the array frees memory.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0003CC94) CLoadSaveManager::~CLoadSaveManager() {
}

// Queues message `id` with up to two arguments. Without arguments the queued
// copy keeps whatever the stack held (the original does not initialise them).
// PON_TEST: conv=thiscall args={0|3|12},{0|0x40100000} ret=void poke=0x40100000:int poke=0x40100004:int
PON_FUNC(0x0003CC9F) void CLoadSaveManager::QueueMessageArgs(s32 id, s32* args) {
    u32 raw[2];
    LoadSaveMessage* message = (LoadSaveMessage*)raw;
    message->id = id;
    if (args != NULL) {
        for (s32 i = 0; i < 2; i++)
            message->SetArg(i, (s16)args[i]);
    }
    QueueMessage(message);
}

// The save request, state 0 after the status check (card present = status 1).
// PON_TEST: conv=thiscall ret=void seeds=128 poke=0x4F000100:{0|1|1|1|1|2} poke=0x4F000104:{0|1|0x10|0x11|0xFFFFFFFF}
// PON_TEST: poke=0x4F0002A0:{0|1|2|4|0x10|0x11|0xFF}
PON_FUNC(0x0003CCDC) void CLoadSaveManager::Update_StartSave() {
    if (m_cardStatus != 1) {
        m_cardStatus = 1;
        if (m_cardInfo & 2)
            ShowCardMessage(0x1DB2);
        else
            ShowErrorMessage(0x1DF8);
        m_saveState = 6;
        return;
    }
    u32 flags = m_flags;
    if (flags & 0x10) {
        if (!(flags & 1)) {
            m_flags = flags & ~0x10u;
            ShowErrorMessage(0x1DCD);
            return;
        }
    } else if (!(flags & 1)) {
        m_saveState = 8;
        return;
    }
    u8 info = m_cardInfo;
    if ((info & 4) || ((info & 1) && (info & 0x10))) {
        m_createState = 0;
        m_saveState = 2;
    } else {
        m_1A2 = 0;
        m_saveState = 4;
    }
    CloseMessage();
    SetBusy(TRUE);
}

// Whether file `index` (0 settings, 1-4 games) exists with the wrong size or
// cannot be read. The index test can never be true (`< 0 && > 4`: an original
// bug), so its message is dead: dead=0x0003CD94-0x0003CDA0.
// PON_TEST: conv=thiscall args={0|1|2|4|-1},{0x400|0x2570|0x100} ret=int seeds=160 dead=0x0003CD94-0x0003CDA0
// PON_TEST: poke=0x4F000158:{-1|0x400|0x400|0x100} poke=0x4F00015C:{-1|0x2570|0x2570} poke=0x4F000160:{0x2570|0x400}
// PON_TEST: poke=0x4F000168:{0x2570|-3} poke=0x4F000154:{-1|0x400} stub=0x0003B8E9:{0|1|2} stub=0x0003BA7A:{0|1|2}
PON_FUNC(0x0003CD7B) BOOL CLoadSaveManager::IsFileCorrupt(s32 index, s32 size) {
    if (index < 0 && index > 4) {
        RimTrace("CLoadSaveManager::IsFileCorrupt, unexpected index %d, returning FALSE\n", index);
        return FALSE;
    }
    s32 fileSize = m_fileSizes[index];
    if (fileSize < 0)
        return FALSE;
    if (fileSize != size)
        return TRUE;
    u32 game[LOADSAVE_GAME_SIZE / 4];
    u8 settings[LOADSAVE_SETTINGS_SIZE];
    SaveGame_Construct((SaveGame*)game);
    if (index == 0)
        return LoadSettings(settings) == 0;
    s32 slot = m_gameSlot;
    void* buffer = m_loadBuffer;
    m_loadBuffer = game;
    s32 loadSize = m_loadSize;
    m_loadSize = size;
    m_gameSlot = index - 1;
    s32 result = LoadGameFile();
    m_gameSlot = slot;
    m_loadSize = loadSize;
    m_loadBuffer = buffer;
    return result == 0;
}

// Queues message 3 (no space) with the blocks a save game needs.
// PON_TEST: conv=thiscall ret=void poke=0x002EFB50:{0|0x40A00000|0x40A00000} poke=0x40A00000:0x002ABFAC
// PON_TEST: stub=0x00155454:{0|3|7|0x2570|-1}
PON_FUNC(0x0003CE3D) void CLoadSaveManager::QueueNoSpaceMessage() {
    s32 needed = g_memoryCard_002EFB50 != NULL ? g_memoryCard_002EFB50->GetBlocks(LOADSAVE_GAME_SIZE)
                                               : LOADSAVE_GAME_SIZE;
    u32 blocks = g_memoryCard_002EFB50 != NULL ? (u32)g_memoryCard_002EFB50->GetBlocks(LOADSAVE_GAME_SIZE)
                                               : LOADSAVE_GAME_SIZE;
    s32 args[2];
    args[1] = 0;
    args[0] = needed - blocks % 5 + 10;
    QueueMessageArgs(3, args);
}

// Loads the save game of the slot in the hook value into g_saveGame (context 3).
// PON_TEST: conv=thiscall args={0|0x40100000},{0|0x40200000} ret=void poke=0x002CF220:0x40300000
// PON_TEST: stub=0x001396D9:0x40E00000 poke=0x40E00000:int
PON_FUNC(0x0003CE9B) void CLoadSaveManager::Hook_LoadGame(LouieHookData* hook, LouieFile* file) {
    if (file != NULL && hook != NULL) {
        g_pPlayer->Reset(true);
        m_files[3] = file;
        m_hooks[3] = hook;
        Load(&g_saveGame, LOADSAVE_GAME_SIZE, *file->GetHookValue(hook->valueId), SaveGameLevel_Reset);
        g_newGameStarted_002EEC94 = 1;
    }
}

// ---- the request state machines ---------------------------------------------------------------
// Blocks a save game needs, as the "no space" messages show it.
static inline s32 LoadSave_NoSpaceBlocks() {
    s32 needed = g_memoryCard_002EFB50 != NULL ? g_memoryCard_002EFB50->GetBlocks(LOADSAVE_GAME_SIZE)
                                               : LOADSAVE_GAME_SIZE;
    u32 blocks = g_memoryCard_002EFB50 != NULL ? (u32)g_memoryCard_002EFB50->GetBlocks(LOADSAVE_GAME_SIZE)
                                               : LOADSAVE_GAME_SIZE;
    return needed - blocks % 5 + 10;
}

// Request 5: loads game slot m_gameSlot into m_loadBuffer (m_loadSize bytes);
// errors are queued as messages (1 failed, 4 wrong size, 6 no file, 7 card
// error) and close context 3 with event 0xE. The queued message's arguments
// are not initialised by the original (the test stubs QueueMessage).
// PON_TEST: conv=thiscall ret=void seeds=192 use=card poke=0x4F000104:{0|0|0|0x100} poke=0x4F0002AC:{0|0x40100000|0x40100000|0x40100000}
// PON_TEST: poke=0x4F000130:{0|1|1|2|3|4|-1} poke=0x4F0002BC:{-1|0x2570|0x2570|0x400} poke=0x4F0002B0:{0x2570|0x2570|0x400}
// PON_TEST: poke=0x4F000298:{0|0x00040AEA} poke=0x4F00027C:{0|0x40C00000} stub=0x0003BA3D:{0|1|1|-1}
// PON_TEST: stub=0x0003B7E5:{1|1|0|-1} stub=0x0003BA7A:{0|1|1} stub=0x00155950:{0|1|1|-1}
PON_FUNC(0x0003CEF9) void CLoadSaveManager::Update_MemCardLoad() {
    s32 error = 0;
    if (m_flags & 0x100) {
        RimTrace("CLoadSaveManager::Update_MemCardLoad MC_MANAGER_UPDATE_ERROR, last state was %d\n", m_loadState);
        error = 7;
        m_loadState = 3;
    } else if (m_loadBuffer == NULL) {
        error = 1;
        m_loadState = 3;
    }
    switch (m_loadState) {
    case 0:
        if (GetGameFileSize() != 1) {
            error = 1;
            break;
        }
        m_waitResult = -1;
        m_waitState = 0;
        m_loadState++;
        break;
    case 1: {
        s32 result = WaitForCard(8, &m_waitResult);
        if (result != 1) {
            if (result == 0)
                error = 1;
            break;
        }
        s32 size = m_fileSize;
        if (size < 0) {
            RimTrace("Attempting to load %s%d_%d, but file is not created yet.  This is OK only if coming from UI Debug menu.\n",
                     "Matrix PON Game", m_gameSlot, 8);
            error = 6;
            goto report;
        }
        if (size != m_loadSize) {
            RimTrace("Failed to load.  Game save data in slot %d is %d bytes!\n", m_gameSlot, size);
            error = 4;
            goto report;
        }
        if (LoadGameFile() == 1)
            m_loadState++;
        else
            error = 1;
        break;
    }
    case 2: {
        s32 result = g_memoryCard_002EFB50->StartWait(10);
        if (result != 1) {
            if (result == 0)
                error = 1;
            break;
        }
        Finish();
        if (m_onLoaded != NULL)
            m_onLoaded();
        if (m_files[3] != NULL)
            m_files[3]->SendEvent(0xD, 0);
        break;
    }
    case 3:
        break;
    default:
        Finish();
        break;
    }
    if (error <= 0)
        return;
report:
    if (m_files[3] != NULL)
        m_files[3]->SendEvent(0xE, 0);
    u32 raw[2];
    LoadSaveMessage* message = (LoadSaveMessage*)raw;
    message->id = error;
    QueueMessage(message);
    Finish();
}

// Load check: reads the options file into m_settings (checking it first when
// the status check found it corrupt, info 4: error 0xB). Same code as
// IsFileCorrupt(0, 0x400), written out in the original.
// PON_TEST: conv=thiscall args=ptr,ptr,{0|3|4} ret=void seeds=160 poke=0x40000100:{0|1|3|2|-1|1|3}
// PON_TEST: poke=0x4F0002A0:{0|4|0x10|0x14|5|4} poke=0x4F000158:{-1|0x400|0x400|0x401} stub=0x0003B8E9:{0|1|1|2}
// PON_TEST: poke=0x4F000270:{0|0x40C00000} poke=0x4F00027C:{0|0x40C00000} poke=0x4F000280:{0|0x40C00000}
PON_FUNC(0x0003D056) void CLoadSaveManager::Update_LoadSettings(s32* status, s32* error, s32 context) {
    s32 s = *status;
    if ((s != 1 && s != 3) || (m_cardInfo & 0x10)) {
        m_loadState = 3;
        return;
    }
    if (m_cardInfo & 4) {
        BOOL corrupt;
        if (m_fileSizes[0] < 0) {
            corrupt = FALSE;
        } else if (m_fileSizes[0] != LOADSAVE_SETTINGS_SIZE) {
            corrupt = TRUE;
        } else {
            u32 game[LOADSAVE_GAME_SIZE / 4];
            u8 settings[LOADSAVE_SETTINGS_SIZE];
            SaveGame_Construct((SaveGame*)game);
            corrupt = LoadSettings(settings) == 0;
        }
        if (corrupt) {
            *error = 0xB;
            m_op &= ~2u;
            return;
        }
    }
    if (LoadSettings(&m_settings) == 1) {
        *status = -1;
        if (m_files[context] != NULL)
            m_files[context]->SendEvent(0xC, 0);
        m_loadState++;
    } else {
        *error = 1;
    }
}

// Events of the memory-card overlays (100-0x74).
// PON_TEST: conv=thiscall args={0x63|100|0x65|0x66|0x67|0x68|0x69|0x6A|0x6B|0x6C|0x6D|0x6E|0x6F|0x70|0x71|0x72|0x73|0x74|0x75},ptr
// PON_TEST: ret=void seeds=256 stub=0x001396D9:0x40E00000
PON_FUNC(0x0003D10E) void CLoadSaveManager::OnOverlayEvent(s32 event, LouieFile* file) {
    switch (event) {
    case 100:
        m_flags &= ~0x11u;
        SendOverlayCallback(1, 1);
        break;
    case 0x65:
        SendOverlayCallback(1, 0);
        break;
    case 0x66:
        SendOverlayCallback(2, 1);
        break;
    case 0x67:
        SendOverlayCallback(2, 0);
        break;
    case 0x68:
        m_formatState = 1;
        m_files[4] = file;
        *file->GetHookValue(0xD) = 1;
        file->SendEvent(10, 0);
        break;
    case 0x69:
        m_formatState = 3;
        break;
    case 0x6A:
        m_flags |= 0x2000;
        // fall through
    case 0x6D:
    case 0x6F:
    case 0x71:
        m_files[4] = NULL;
        m_hooks[4] = NULL;
        m_flags &= ~0x11u;
        QueueNoSpaceMessage();
        m_saveState = 8;
        break;
    case 0x72:
        LaunchDashboard_001553C6();
        break;
    case 0x73:
        m_files[4] = NULL;
        m_hooks[4] = NULL;
        m_flags &= ~0x11u;
        m_saveState = 8;
        break;
    case 0x74:
        m_saveBuffer = NULL;
        m_saveSize = 0;
        // fall through
    case 0x6C:
    case 0x6E:
    case 0x70:
        m_flags |= 1;
        // fall through
    case 0x6B:
        SetRetrySaveState(file);
        break;
    }
}

// The prompt to free space in the dashboard (context 1).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void
PON_FUNC(0x0003D22F) void CLoadSaveManager::ShowDashboardPrompt(LouieHookData* hook, LouieFile* file) {
    m_hooks[1] = hook;
    m_files[1] = file;
    s32 desc[8];
    desc[0] = 0x244C;
    desc[1] = 0;
    desc[2] = 0x2452;
    desc[3] = 0x72;
    desc[4] = 0x200F;
    desc[5] = 100;
    desc[6] = 0x1988;
    desc[7] = 1;
    ShowPrompt(desc, 8);
}

// No existing file is corrupt.
// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x4F000158:{-1|0x400} poke=0x4F00015C:{-1|0x2570}
// PON_TEST: poke=0x4F000160:{-1|0x2570} poke=0x4F000164:{-1|5} poke=0x4F000168:{-1|0x2570} stub=0x0003CD7B:{0|0|0|1}
PON_FUNC(0x0003D28B) BOOL CLoadSaveManager::AllFilesValid() {
    for (s32 i = 0; i < 5; i++) {
        if (m_fileSizes[i] >= 0 && IsFileCorrupt(i, i != 0 ? LOADSAVE_GAME_SIZE : LOADSAVE_SETTINGS_SIZE))
            return FALSE;
    }
    return TRUE;
}

// The names of the four game slots into the hook values 1-4 of `file`.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=96 poke=0x4F00015C:{-1|0x2570} poke=0x4F000160:{-1|0x2570}
// PON_TEST: poke=0x4F000164:{-1|0x2570} poke=0x4F000168:{-1|0x2570} stub=0x0003CD7B:{0|1|0}
// PON_TEST: stub=0x001396D9:{0x40E00000|0x40E00010|0x40E00020}
PON_FUNC(0x0003D2CB) void CLoadSaveManager::FillSlotNames(LouieFile* file) {
    for (s32 i = 0; i < 4; i++) {
        s32 text;
        if (m_fileSizes[i + 1] < 0) {
            text = 0x1DD3;
        } else {
            BOOL corrupt = IsFileCorrupt(i + 1, LOADSAVE_GAME_SIZE);
            text = g_loadSaveTextIds[4];
            if (!corrupt)
                text = g_loadSaveSlotTexts[i];
        }
        *file->GetHookValue(g_loadSaveSlotHooks[i]) = text;
    }
}

// The card status check run first by every request: -1 busy, else the result
// (1 usable, 3 no space, 0/2 card status) with m_cardInfo describing the files.
// PON_TEST: conv=thiscall ret=int seeds=256 use=card poke=0x4F000120:{0|1|1|2|2|3|4|4|5|6}
// PON_TEST: stub=0x000D4240:{-1|0|1|1|2} stub=0x0015546B:{0|1|1|2} stub=0x0003B7E5:{1|1|0|-1}
// PON_TEST: poke=0x4F000140:{0|1} stub=0x00155416:{0|1|7} stub=0x0003BFBB:{1|3|0} stub=0x00155410:{0|1|1|-1}
// PON_TEST: poke=0x40A00008:{0|1} stub=0x0003BD19:{1|1|0|-1} stub=0x0003BF6D:{0|1} poke=0x4F000158:{-1|0x400}
// PON_TEST: stub=0x0003D28B:{0|1} poke=0x4F00010C:{0|0|3} stub=0x0003BF88:{0|1} out=0x0003BF88:0:{5|100}
PON_FUNC(0x0003D329) s32 CLoadSaveManager::Update_MemCardStatusCheck() {
    s32 result = -1;
    s32 r;
    switch (m_checkState) {
    case 0:
        m_cardInfo = 0;
        m_checkState = 1;
        for (s32 i = 0; i < 5; i++)
            m_fileSizes[i] = result;
        return result;
    case 1:
        result = g_memoryCard_002EFB50->GetStatus();
        if (result == 0) {
            for (s32 i = 0; i < 5; i++)
                m_fileSizes[i] = -1;
            goto done;
        }
        if (result != 1)
            goto checkDone;
        r = g_memoryCard_002EFB50->FindDir(m_port, m_slot, LOADSAVE_DIR, &m_dirFound);
        if (r != 1)
            goto error;
        result = -1;
        m_waitState = 0;
        m_waitResult2 = -1;
        m_checkState++;
        return result;
    case 2:
        r = WaitForCard(3, &m_waitResult2);
        if (r != 1)
            goto busyOrError;
        if (m_dirFound != 0) {
            g_memoryCard_002EFB50->m_0C = 0;
            m_checkState++;
            return result;
        }
        result = SetCardInfo(g_memoryCard_002EFB50->HasFreeSpace(m_port, m_slot, m_saveSize) != 0 ? 1 : 3, 0x11);
        goto checkDone;
    case 3:
        r = g_memoryCard_002EFB50->OpenDir(m_port, m_slot, LOADSAVE_DIR);
        if (r != 1)
            goto busyOrError;
        if (g_memoryCard_002EFB50->m_08 == 0) {
            m_cardInfo = 4;
            result = 1;
            goto done;
        }
        m_sizeState = 0;
        m_checkState++;
        return result;
    case 4: {
        r = Update_FileSizes();
        if (r != 1)
            goto busyOrError;
        u32 info = 0;
        if (!HasGameFile())
            info = 1;
        if (m_fileSizes[0] == -1)
            info |= 0x10;
        if (AllFilesValid())
            info |= 2;
        else
            info |= 4;
        s32 blocks = 0;
        if (m_request == 0 && GetFreeBlocks(&blocks)) {
            s32 space = g_memoryCard_002EFB50->HasFreeSpace(m_port, m_slot, blocks);
            if (space == 0) {
                m_cardInfo = (u8)space;
                result = 3;
                goto done;
            }
        }
        m_cardInfo = (u8)info;
        result = 1;
        goto done;
    }
    case 5:
        result = g_memoryCard_002EFB50->GetStatus();
        if (result == -1)
            return result;
        RimTrace("CLoadSaveManager::Update_MemCardStatusCheck -- status recheck on error.  Setting card status to %d\n",
                 result);
        SetCardInfo(result, 0);
        goto checkDone;
    default:
        return result;
    }
busyOrError:
    if (r != 0)
        return result;
error:
    RimTrace("CLoadSaveManager::Update_MemCardStatusCheck error, last state was %d\n", m_checkState);
    m_cardInfo = 0x20;
    return result;
checkDone:
    if (result == -1)
        return result;
done:
    m_checkState = 0;
    return result;
}

// Request 3: the save (status check, optional format, directory, options,
// game file / backups, then the "saved" message), errors in state 7.
// PON_TEST: conv=thiscall ret=void seeds=512 use=card poke=0x4F000104:{0|0|0x100|0x10|0x1000|0x1004|4|4|0x20|0x11|0x1010|4|0x1000}
// A NULL card is tested only on the "no space" paths; elsewhere the original
// would call through address 0, so page 0 gets the same vftable to keep those
// seeds comparable.
// PON_TEST: poke=0x002EFB50:{0x40A00000|0x40A00000|0x40A00000|0} poke=0x00000000:0x002ABFAC
// PON_TEST: poke=0x4F000124:{0|0|1|1|2|3|4|5|5|5|5|6|7|8|9|9|10} poke=0x4F000100:{0|1|2}
// PON_TEST: poke=0x4F000150:{0x00010000|0x00020001|0x001E0003|0x001F00FF|0x00FF0001|0|0x00010003}
// PON_TEST: stub=0x0003D329:{-1|0|1|2|3} stub=0x0003C46B:{-1|0|1|2|3|4} stub=0x0003C240:{0|1|-1}
// PON_TEST: stub=0x0003C5A3:{0|1} stub=0x00155950:{0|1|1|-1} stub=0x0003C6F9:{0|1} stub=0x0003BABC:{0|1}
// PON_TEST: out=0x0003C016:0:{0|1} stub=0x00155454:{3|7|0x2570}
PON_FUNC(0x0003D54C) void CLoadSaveManager::Update_MemCardSave() {
    BOOL failed = FALSE;
    if (m_flags & 0x100) {
        ShowSpaceMessage(0x1DA7, LoadSave_NoSpaceBlocks(), -1);
        RimTrace("CLoadSaveManager::Update_MemCardSave MC_MANAGER_UPDATE_ERROR, last state was %d\n", m_saveState);
        m_saveState = 6;
        return;
    }
    switch (m_saveState) {
    case 0: {
        s32 result = Update_MemCardStatusCheck();
        if (result == 1) {
            if (m_flags & 0x20)
                goto report;
            Update_StartSave();
            return;
        }
        if (result == 2) {
            if (m_cardStatus == 2 && !(m_flags & 0x10)) {
                m_saveState = 8;
                return;
            }
            if (m_flags & 0x10)
                m_flags &= ~0x10u;
            if (m_cardStatus != 2)
                m_cardStatus = 2;
            m_saveState++;
            m_formatState = 0;
            m_cardStatus = 2;
            return;
        }
        if (result == 3)
            goto report;
        if (result != 0)
            return;
        if (m_cardStatus == 0 && !(m_flags & 0x10)) {
            m_saveState = 8;
            return;
        }
        if (m_flags & 0x10)
            m_flags &= ~0x10u;
        if (m_cardStatus != 0)
            m_cardStatus = 0;
        m_cardStatus = 0;
        ShowSpaceMessage(0x1DA7, LoadSave_NoSpaceBlocks(), -1);
        m_saveState = 6;
        return;
    }
    case 1:
        switch (Update_FormatCheck()) {
        case 0:
            m_errorText = 0x1DC3;
            goto report;
        case 1:
        case 3:
            CloseMessage();
            SetBusy(TRUE);
            m_saveState++;
            return;
        case 2:
            m_errorText = 0x1DCE;
            goto report;
        case 4:
            RetrySave();
            return;
        }
        return;
    case 2:
        m_createState = 0;
        m_saveState = 3;
        return;
    case 3: {
        s32 result = Update_CreateDir();
        if (result == 1) {
            m_saveState++;
            m_1A2 = 0;
            return;
        }
        if (result != 0)
            return;
        goto report;
    }
    case 4:
        if (SaveSettingsNow() != 1)
            goto report;
        m_saveState++;
        return;
    case 5: {
        s32 result = g_memoryCard_002EFB50->StartWait(0xB);
        if (result == 1) {
            u32 flags = m_flags;
            if (flags & 0x1000) {
                s8 index = m_fileIndex;
                if (index > 0) {
                    m_fileIndex = --index;
                    failed = SaveSlotBackup(index) != 1;
                } else {
                    m_flags = flags & ~0x1000u;
                }
            } else if (flags & 4) {
                m_flags = flags & ~4u;
                failed = SaveGameFile() != 1;
            } else {
                m_flags = flags | 0x40;
                m_saveState = 8;
            }
        } else {
            if (result != 0)
                return;
            failed = TRUE;
        }
        break;
    }
    case 6: {
        if (m_cardStatus == 0)
            return;
        s32 removed = 0;
        CheckCardRemoved(&removed);
        if (removed == 0)
            return;
        RimTrace("CLoadSaveManager::Update_MemCardSave -- CARD was removed during AUTOSAVE_IDLE\n");
        m_cardStatus = 0;
        return;
    }
    case 7:
        HandleSaveError();
        return;
    case 8:
        SetBusy(FALSE);
        FinishSave();
        return;
    case 9:
        if (m_finishDelay > 0x1E) {
            RimTrace("AUT0SAVE_DELAY_TO_SHOW_FINISH_MESSAGE -- Unexpected counter value %d, setting properly.\n",
                     m_finishDelay);
            m_finishDelay = 0x1E;
        }
        if (--m_finishDelay == 0)
            Finish();
        return;
    default:
        m_saveState = 8;
        break;
    }
    if (!failed)
        return;
report:
    RimTrace("CLoadSaveManager::Update_MemCardSave ERROR -- last state was %d\n", m_saveState);
    m_saveState = 7;
}

// Requests 0 (boot, context 0) and 4 (context 3): status check, options file;
// returns the status for the overlay (-1 while busy). Errors are queued as
// messages unless the load-check options bit 2 is set. The queued message's
// arguments are not initialised by the original (the test stubs QueueMessage).
// PON_TEST: conv=thiscall args={0|3|4} ret=int seeds=256 use=card poke=0x4F000104:{0|0|0|0x100}
// PON_TEST: poke=0x4F000130:{0|1|1|1|2|3|3|4|5|6} stub=0x0003D329:{-1|0|1|2|3|1} poke=0x4F0002A0:{0|1|0x20|0x21}
// PON_TEST: poke=0x4F000108:{0|1|2|3|4|6|7} stub=0x00155950:{0|1|-1} stub=0x000D4240:{-1|0|1} poke=0x4F000100:{0|1}
// PON_TEST: poke=0x4F000270:{0|0x40C00000} poke=0x4F00027C:{0|0x40C00000} poke=0x4F000280:{0|0x40C00000}
// PON_TEST: stub=0x0003BC8F:{1|7|8|-1|0} out=0x0003D056:1:{0xB|1|0} out=0x0003D056:0:{-1|1|3}
// /GL: state 0 stores EDX (0, set before the call) after ResetSlotNames, which
// preserves it, so the test runs ResetSlotNames.
// PON_TEST: execute=0x0003BCAB
PON_FUNC(0x0003D884) s32 CLoadSaveManager::Update_MemCardLoadCheck(s32 context) {
    s32 error = -1;
    s32 status = -1;
    if (m_flags & 0x100) {
        RimTrace("CLoadSaveManager::Update_MemCardLoadCheck MC_MANAGER_UPDATE_ERROR, last state was %d\n", m_loadState);
        status = 0;
        if (context != 0)
            error = 7;
        m_loadState = 5;
    }
    switch (m_loadState) {
    case 0:
        ResetSlotNames();
        m_loadState = 1;
        m_checkState = 0;
        break;
    case 1:
        status = Update_MemCardStatusCheck();
        if (status == -1)
            break;
        if (status == 1 && (m_cardInfo & 0x20)) {
            m_op &= ~2u;
            error = 0xC;
            goto report;
        }
        if (m_op & 2) {
            if (m_op & 1) {
                if (status == 3) {
                    m_loadState = 3;
                    break;
                }
                Update_LoadSettings(&status, &error, context);
                break;
            }
            if (status == 0)
                m_op |= 4;
            m_loadState = 3;
            break;
        }
        if (status != 1 && status != 3) {
            error = LoadResultEvent(status);
            break;
        }
        if (m_cardInfo & 1) {
            error = 6;
            goto report;
        }
        m_loadState = 3;
        break;
    case 2: {
        s32 result = g_memoryCard_002EFB50->StartWait(10);
        if (result == 1) {
            LoadSave_ApplyAllSettings();
            m_loadState++;
        } else if (result == 0) {
            m_loadState = 4;
        }
        break;
    }
    case 3: {
        LouieFile** file = &m_files[context];
        if (*file != NULL) {
            (*file)->SendEvent(0xC, 0);
            if (m_op & 4) {
                *file = NULL;
                m_hooks[context] = NULL;
            }
        }
        if (m_op & 4) {
            m_op &= ~6u;
            error = 7;
            goto report;
        }
        Finish();
        break;
    }
    case 4:
        status = g_memoryCard_002EFB50->GetStatus();
        if (status == -1)
            break;
        if (m_cardStatus != status)
            RimTrace("CLoadSaveManager::Update_MemCardLoadCheck -- Error loading options file. Card status was %d, changed to %d\n",
                     m_cardStatus, status);
        else
            RimTrace("CLoadSaveManager::Update_MemCardLoadCheck -- Error loading options file.  Card status (%d) was unchanged\n",
                     status);
        error = 1;
        break;
    }
    if (error < 0)
        return status;
report: {
    LouieFile** file = &m_files[context];
    if (*file != NULL) {
        (*file)->SendEvent(0xE, 0);
        *file = NULL;
        m_hooks[context] = NULL;
    }
    if (!(m_op & 2)) {
        ResetSlotNames();
        u32 raw[2];
        LoadSaveMessage* message = (LoadSaveMessage*)raw;
        message->id = error;
        QueueMessage(message);
    }
    Finish();
    return status;
}
}

// Called every frame by Louie (0x00145C5D): runs the current request and shows
// the queued messages.
// PON_TEST: conv=thiscall ret=void seeds=192 use=card stub=0x0003BFE0:{0|1|1|1} stub=0x00155938:{-1|0|1}
// PON_TEST: poke=0x4F00010C:{0|3|4|5|11|11|7} stub=0x0003D884:{-1|0|1|3} poke=0x4F000100:{0|1}
// PON_TEST: out=0x0003C016:0:{0|1} poke=0x4F000104:{0|0x2000|0x2108|8|0x100}
// Update_MemCardSave and Update_MemCardLoad take no arguments (their bodies read
// no [ebp+8..]); they take the address of a local, so the harness cannot cap the
// compared words and counts the saved EDI pushed before the switch:
// PON_TEST: argmask=0x0003D54C:0:0 argmask=0x0003CEF9:0:0
PON_FUNC(0x0003DAAE) void CLoadSaveManager::Update() {
    if (!InitCard())
        return;
    if (g_memoryCard_002EFB50->GetState(m_port, m_slot) == -1) {
        RimTrace("CLoadSaveManager::Update -- SHELLMEMCARD_STATE_NULL\n");
        m_flags |= 0x100;
    } else {
        m_flags &= ~0x100u;
    }
    switch (m_request) {
    case 0: {
        s32 status = Update_MemCardLoadCheck(0);
        if (status != -1) {
            SendOverlayCallback(0, status);
            m_files[0] = NULL;
            m_hooks[0] = NULL;
            Finish();
        }
        break;
    }
    case 3:
        Update_MemCardSave();
        break;
    case 4:
        Update_MemCardLoadCheck(3);
        break;
    case 5:
        Update_MemCardLoad();
        break;
    case LOADSAVE_IDLE:
        if (m_cardStatus != 0) {
            s32 removed = 0;
            CheckCardRemoved(&removed);
            if (removed != 0) {
                RimTrace("CLoadSaveManager::Update() -- CARD was removed during MEM_CARD_IDLE\n");
                m_flags |= 0x10;
                m_cardStatus = 0;
                SendOptionsEvent();
            }
        }
        break;
    }
    ShowQueuedMessages();
    if (m_flags & 0x2000) {
        m_flags &= ~0x2000u;
        Finish();
        m_flags &= ~8u;
    }
}
