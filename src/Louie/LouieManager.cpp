// LouieManager.cpp - Z:\M3\Code\Louie\LouieManager.cpp (0x001446C0-0x00145DF6): the
// Louie UI manager. See LouieManager.h for the classes and what is hypothesis.
//
// Bounds: the file's .rdata starts at 0x002A9294 (its own FLT_EPSILON, FLT_MAX,
// pi, 2/3, then the subtitle file table) right after LouieKeyframe.cpp's
// strings, and its strings run to "00:00" (0x002A9524), followed by the
// LouieRenderObject vftable. The first function using the manager's layout is
// 0x001446C0; LouieRenderObject.cpp starts at 0x00145DF7.
#include "Louie/LouieManager.h"

#include <pon/crt.h>

#include "SF_FileSystem/SF_Serialiser.h"
#include "unknown/GamePointers.h"
#include "unknown/RimTrace.h"

extern "C" {
int sprintf(char* buffer, const char* format, ...);
char* strrchr(const char* s, int c);
char* strncpy(char* dst, const char* src, unsigned int n);
}

#define LOUIEMANAGER_FILE "Z:\\M3\\Code\\Louie\\LouieManager.cpp"
// MSVC tests new's result before the constructor even where the object is used
// unconditionally afterwards; the barrier keeps clang from dropping that test.
#define KEEP_NULL_CHECK() __asm__ volatile("" ::: "memory")

// ---- the Louie library ------------------------------------------------------------------------
PON_REF(0x002EFB4C, &g_louieManager_002EFB4C);
PON_REF(0x0013BBCA, &LouieFile::Load);
PON_REF(0x001384DA, &LouieFile::SetActive);
PON_REF(0x00139A0F, &LouieFile::SendEvent);
PON_REF(0x001396D9, &LouieFile::GetHookValue);
PON_REF(0x001398EC, &LouieFile::Restart_001398EC);
PON_REF(0x001385BB, &LouieFile::SetLinkedFile);
PON_REF(0x0013875A, &LouieFile::OnStopped_0013875A);
PON_REF(0x0013A48E, &LouieFile::Tick_0013A48E);
PON_REF(0x0013A4B5, &LouieFile::Idle_0013A4B5);
PON_REF(0x001386D8, &LouieFile::PreRender_001386D8);
PON_REF(0x0013AAF4, &LouieFile::RefreshText_0013AAF4);
PON_REF(0x001405C6, &LouieLayerGroupView::SetValue_001405C6);
PON_REF(0x00141D69, &LouieGroupView::Render_00141D69);
PON_REF(0x001484CC, &LouieViewport::Clear_001484CC);
PON_REF(0x0013C5D0, &LouieTreeIterator::Begin);
PON_REF(0x0013FFAC, &LouieTreeIterator::Next);
PON_REF(0x001562C8, &LouiePad::SetRumbleEnabled);
PON_REF(0x00145F36, &LouieRenderObject::GetColour);
PON_REF(0x0013EF94, &LouieRenderObject::GetPosition);
PON_REF(0x0013EFB6, &LouieRenderObject::GetSize);
PON_REF(0x00145EB1, &LouieRenderObject::GetMaterial);
// The overlay constructors and statics resolve to Overlays.cpp's definitions;
// LouieFile's constructor and the string view are in config/symbols.d/LouieManager.tsv.

// The file name of a Louie file id (the table behind "AvailableOverlays.txt").
const char* Louie_GetFileName_001391AD(s32 id);
PON_REF(0x001391AD, &Louie_GetFileName_001391AD);
// The id of a file name ("<name>.lou"), -1 if unknown.
s32 Louie_GetFileId_0013917B(const char* name);
PON_REF(0x0013917B, &Louie_GetFileId_0013917B);
// Reads the file list (LouieFile.cpp's 0x0013A22A).
void Louie_LoadFileList_0013A22A(const char* path, s32 a2);
PON_REF(0x0013A22A, &Louie_LoadFileList_0013A22A);
void Louie_Init_0013B266(s32 a1);
PON_REF(0x0013B266, &Louie_Init_0013B266);
// Reloads the text tables (0x0030F93C, 0x0030F914) after a language change.
void Louie_ReloadText_0013C154();
PON_REF(0x0013C154, &Louie_ReloadText_0013C154);
// Walks the text sources of 0x0030F93C (LouieFile.cpp).
void Louie_UpdateTextSources_001397A5();
PON_REF(0x001397A5, &Louie_UpdateTextSources_001397A5);

// "common\Louie\" (pointer in .data).
extern const char* g_louieDataDir_002D7F64;
PON_REF(0x002D7F64, &g_louieDataDir_002D7F64);
// Counts the files loaded so far (each gets its index at +0x228).
extern s32 g_louieLoadCount_0030F8E8;
PON_REF(0x0030F8E8, &g_louieLoadCount_0030F8E8);
extern s32 g_louie_0030F968;
PON_REF(0x0030F968, &g_louie_0030F968);
extern s32 g_louie_0030F984;
PON_REF(0x0030F984, &g_louie_0030F984);
// The UI viewport (LouieViewport.cpp).
extern LouieViewport* g_louieViewport_0030F8F0;
PON_REF(0x0030F8F0, &g_louieViewport_0030F8F0);
// Pads: the default pad (right after g_pads), the player's and the debug port's pad.
extern LouiePad g_louieDefaultPad_002EC300;
PON_REF(0x002EC300, &g_louieDefaultPad_002EC300);
extern LouiePad* g_playerPad_00310188;
PON_REF(0x00310188, &g_playerPad_00310188);
extern LouiePad* g_debugPad_0031018C;
PON_REF(0x0031018C, &g_debugPad_0031018C);
// The debug controller port, -1 if none (0x002D8988).
s32 Pads_GetDebugPort_00156106();
PON_REF(0x00156106, &Pads_GetDebugPort_00156106);

// ---- the game ----------------------------------------------------------------------------------
void Pads_StopRumble();                          // 0x0003AC87 (Pad.cpp)
void SX2Game_PauseFrame(s32 a, s32 b);           // 0x00043F2D (SX2Game.cpp)
void SX2Game_ResumeFrame(s32 a, s32 b);          // 0x00043F53 (SX2Game.cpp)
BOOL LoadSave_IsEnabled();                       // 0x0003B68E (LoadSaveManager.cpp)
u32 Hash_String(const char* s);                  // 0x0004C8F1
PON_REF(0x0004C8F1, &Hash_String);
// Lower-cases ASCII letters in place (library code, 0x00211E30).
char* StrLowerAscii_00211E30(char* s);
PON_REF(0x00211E30, &StrLowerAscii_00211E30);

// The game viewport (0x002EEC5C): +0x4C0 is set to 3 when the game pauses or resumes.
struct LouieGameViewport {
    u8 m_000[0x4C0];
    s32 m_4C0;
};
extern LouieGameViewport* g_louieGameViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_louieGameViewport_002EEC5C);

// A streamed resource (SX3ResourceManager.cpp): its data, size and the file's movies.
struct LouieResource {
    u8 m_00[8];
    u8* m_data;                  // 0x08
    void* m_movies;              // 0x0C
    s32 m_size;                  // 0x10
};
struct LouieResourceManager {
    LouieResource* Find_0014ACC9(u32 hash, s32 a2);   // 0x0014ACC9
};
PON_REF(0x0014ACC9, &LouieResourceManager::Find_0014ACC9);
extern LouieResourceManager* g_resourceManager_0030FDE8;
PON_REF(0x0030FDE8, &g_resourceManager_0030FDE8);
extern s32 g_streaming_002EEC64;
PON_REF(0x002EEC64, &g_streaming_002EEC64);
// The empty string LouieFile::Load gets: the linker pooled "" with the end of
// another literal ("...\0PathRoutineList"), so it is referenced by address.
extern const char g_emptyString_0027F6FF[];
PON_REF(0x0027F6FF, &g_emptyString_0027F6FF);
extern const int g_sfOpenModeRead_002A0B30;
PON_REF(0x002A0B30, &g_sfOpenModeRead_002A0B30);
// sfFileDataBlock as this file uses it: a local whose destructor is not called.
void __thiscall sfFileDataBlock_Construct_00117B53(void* self);
PON_REF(0x00117B53, &sfFileDataBlock_Construct_00117B53);
bool __thiscall sfFileDataBlock_Open_00117BB0(void* self, u8* data, int size, int mode);
PON_REF(0x00117BB0, &sfFileDataBlock_Open_00117BB0);

// The graphics device (0x003282D8; sgGraphicsDevice_Xbox) and the quad drawing call.
struct LouieGraphicsDevice {
    void GetDepthRange_00160323(s32 layer, f32* a, f32* b);   // 0x00160323
};
PON_REF(0x00160323, &LouieGraphicsDevice::GetDepthRange_00160323);
extern LouieGraphicsDevice* g_louieDevice_003282D8;
PON_REF(0x003282D8, &g_louieDevice_003282D8);
struct LouieVec2 {
    f32 x, y;
};
struct LouieColour4 {
    f32 r, g, b, a;
};
// SX3Prim.cpp: creates a primitive buffer; draws a textured screen quad.
LouiePrim* SX3Prim_Create_000AB6C8();
PON_REF(0x000AB6C8, &SX3Prim_Create_000AB6C8);
void SX3Prim_DrawQuad_0016F5D1(LouieVec2* p0, LouieVec2* p1, LouieVec2* uv0, LouieVec2* uv1, LouieColour4 colour,
                               LouieMaterial* material, f32 depth, f32 rotation, f32 z);
PON_REF(0x0016F5D1, &SX3Prim_DrawQuad_0016F5D1);
// Screen scale of blits that are not full-screen (both 0.95) and a flag cleared
// when a blit has no material.
extern f32 g_louieBlitScaleY_002D85B0;
PON_REF(0x002D85B0, &g_louieBlitScaleY_002D85B0);
extern f32 g_louieBlitScaleX_002D85B4;
PON_REF(0x002D85B4, &g_louieBlitScaleX_002D85B4);
extern u8 g_louieBlitHasMaterial_002D85B8;
PON_REF(0x002D85B8, &g_louieBlitHasMaterial_002D85B8);
// The widescreen option (Overlays.cpp's g_opt_002EF5A4).
extern s32 g_louieWidescreen_002EF5A4;
PON_REF(0x002EF5A4, &g_louieWidescreen_002EF5A4);

// ---- SU_LinkList<LouieFile*> --------------------------------------------------------------------
// NewNode is a folded copy in the havok code (0x00103839), Clear and DeleteNode
// are in SX3ResourceManager.cpp's range.
template <> SU_LinkList<LouieFile*>::Node* SU_LinkList<LouieFile*>::NewNode(Node* prev, Node* next, const char* name);
template <> void SU_LinkList<LouieFile*>::Clear();
template <> void SU_LinkList<LouieFile*>::DeleteNode(Node* node);
PON_REF(0x00103839, &SU_LinkList<LouieFile*>::NewNode);
PON_REF(0x0014A9F7, &SU_LinkList<LouieFile*>::Clear);
PON_REF(0x0014AA73, &SU_LinkList<LouieFile*>::DeleteNode);

// ---- test fixtures ------------------------------------------------------------------------------
// `this` (the manager) is 0x4F000100. "files": m_files (+0x608) holds two
// LouieFiles (0x4E100000, 0x4E200000) in nodes 0x4E000000 / 0x4E000010, or is
// empty; both files have LouieFile's vftable.
// PON_FIXTURE files: poke=0x4F000708:{0x4E000000|0x4E000000|0x4E000000|0} poke=0x4F00070C:0x4E000010 poke=0x4F000710:2
// PON_FIXTURE files: poke=0x4E000000:0x4E000010 poke=0x4E000004:0 poke=0x4E000008:0x4E100000
// PON_FIXTURE files: poke=0x4E000010:0 poke=0x4E000014:0x4E000000 poke=0x4E000018:0x4E200000
// PON_FIXTURE files: poke=0x4E100000:0x002A8070 poke=0x4E200000:0x002A8070
// "ids": file ids and sub ids.
// PON_FIXTURE ids: poke=0x4E100208:{5|4|0x55} poke=0x4E10020C:{0|1} poke=0x4E200208:{5|4|0x55} poke=0x4E20020C:{0|2}
// "flags": file flags (+0x25C).
// PON_FIXTURE flags: poke=0x4E10025C:{0|1|5|0x21|0x20|0x847|0x3043} poke=0x4E20025C:{0|1|4|0x22|0x41|0x800|0x2061}
// "modal": the modal stack (+0x644) is empty or holds one of the files.
// PON_FIXTURE modal: poke=0x4F000744:0x4E000020 poke=0x4F000748:0x4E000020 poke=0x4F00074C:{0|1|1}
// PON_FIXTURE modal: poke=0x4E000020:0 poke=0x4E000024:0 poke=0x4E000028:{0x4E100000|0x4E200000|0x4E300000}
// "pausefile": the file that paused the game (+0x640).
// PON_FIXTURE pausefile: poke=0x4F000740:{0|0x4E100000|0x4E200000}
// "hud": the HUD is on or off (debugsettings+0x2E8), the manager pointer.
// PON_FIXTURE hud: poke=0x002EF594:0x4D000000 poke=0x4D0002E8:{1|1|0} poke=0x002EFB4C:0x4F000100
// "gp": game pointers and the game viewport.
// PON_FIXTURE gp: poke=0x002EEC54:0x4D100000 poke=0x4D100000:{0|0x48|0xFFFF} poke=0x002EEC5C:0x4D200000

// ==== LouieGameUI ================================================================================

// PON_TEST: conv=thiscall ret=void poke=0x0031018C:{0x40000100|0}
PON_FUNC(0x001446C0) void LouieManager::UsePlayerPad() {
    m_pad = g_playerPad_00310188;
}

// PON_TEST: args={0|5|0x54},ptr ret=void
PON_FUNC(0x001446CC) void LouieManager_GetFilePath(s32 id, char* path) {
    sprintf(path, "%s%s_%d", g_louieDataDir_002D7F64, Louie_GetFileName_001391AD(id), 28);
}

// Loads a new file's data: from its streamed resource when the resource
// manager has one (named after the file without directory and extension, lower
// case), else from the file itself. Without a backslash the name starts at the
// path's second character (original quirk).
// Paths: "c:\AbC.lou", "NoSlash.TXT", "x\y\NoDot" (0x40700000/20/40).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void seeds=128 poke=0x0030F8E8:{0|7}
// PON_TEST: poke=0x0030FDE8:{0|0x4D300000|0x4D300000|0x4D300000} poke=0x002EEC64:{0|1|1|1}
// PON_TEST: poke=0x40100100:{0x40700000|0x40700020|0x40700040}
// PON_TEST: poke=0x40700000:0x415C3A63 poke=0x40700004:0x6C2E4362 poke=0x40700008:0x0000756F
// PON_TEST: poke=0x40700020:0x6C536F4E poke=0x40700024:0x2E687361 poke=0x40700028:0x00545854
// PON_TEST: poke=0x40700040:0x5C795C78 poke=0x40700044:0x6F446F4E poke=0x40700048:0x00000074
// PON_TEST: stub=0x0014ACC9:{0|0x4D400000|0x4D400000} poke=0x4D400008:{0|0x4D500000|0x4D500000}
// PON_TEST: poke=0x4D40000C:0x4D600000 poke=0x4D400010:0x100 execute=0x00211E30 deref=0x0004C8F1:0:63
PON_FUNC(0x001446F0) void LouieManager::LoadFileData(LouieFile* file, SUString* path) {
    file->m_loadIndex = g_louieLoadCount_0030F8E8++;
    if (g_resourceManager_0030FDE8 != NULL && g_streaming_002EEC64 != 0) {
        const char* p = strrchr(path->m_str, '\\');
        if (p == NULL)
            p = path->m_str;
        char name[64];
        strncpy(name, p + 1, 63);
        char* dot = strrchr(name, '.');
        if (dot != NULL)
            *dot = 0;
        StrLowerAscii_00211E30(name);
        LouieResource* res = g_resourceManager_0030FDE8->Find_0014ACC9(Hash_String(name), 0);
        if (res != NULL) {
            if (res->m_data == NULL) {
                path->GetBuffer(0);
            } else {
                u32 block[5];
                sfFileDataBlock_Construct_00117B53(block);
                sfFileDataBlock_Open_00117BB0(block, res->m_data, res->m_size, g_sfOpenModeRead_002A0B30);
                sfSerialiser s((sfFileBase*)block, 0, 1);
                file->m_movies = res->m_movies;
                file->Load(path, 0, 0, g_emptyString_0027F6FF, &s);
            }
            return;
        }
    }
    file->Load(path, 0, 0, g_emptyString_0027F6FF, NULL);
}

// PON_TEST: conv=thiscall args=ptr,int ret=int
PON_FUNC(0x00144831) BOOL LouieGameUI::Save(void* buffer, s32 size) {
    return m_loadSave.Save(buffer, size);
}

// PON_TEST: conv=thiscall args={0|1|0x100} ret=void poke=0x4F00072C:{0|0x40100000} stub=0x00156106:{-1|0|2}
// PON_TEST: poke=0x0031018C:0x40200000
PON_FUNC(0x00144839) void LouieManager::SetVibration(s32 on) {
    m_pad->SetRumbleEnabled(on != 0);
    if (m_debugPad == NULL && Pads_GetDebugPort_00156106() != -1) {
        m_debugPad = g_debugPad_0031018C;
        m_debugPad->SetRumbleEnabled(on != 0);
    }
}

// The subtitle file (id, sub id) of the current level and load point: levels
// 3..19 have g_subtitleLoadpoints[level - 3] load points each. The index check
// allows 69, one past the table (it then reads the "%s%s" bytes that follow).
struct LouieSubtitleFile {
    s16 id;
    s16 subId;
};
PON_RDATA(0x002A92A0) const s32 g_subtitleLoadpoints[17] = {1, 3, 7, 3, 3, 6, 1, 10, 8, 4, 1, 4, 3, 1, 6, 1, 7};
PON_RDATA(0x002A92E4) const s32 g_subtitleFileCount = 69;
PON_RDATA(0x002A92E8) const LouieSubtitleFile g_subtitleFiles[69] = {
    {1, 1},   {2, 1},   {2, 2},   {2, 3},   {3, 1},   {3, 2},   {3, 3},   {3, 4},   {3, 5},   {3, 6},
    {-1, -1}, {4, 1},   {-1, -1}, {4, 3},   {5, 1},   {5, 2},   {5, 3},   {6, 1},   {6, 3},   {-1, -1},
    {6, 4},   {-1, -1}, {-1, -1}, {6, 5},   {-1, -1}, {7, 3},   {7, 4},   {7, 5},   {-1, -1}, {7, 2},
    {-1, -1}, {-1, -1}, {7, 6},   {7, 9},   {8, 1},   {8, 4},   {8, 5},   {8, 2},   {8, 3},   {-1, -1},
    {-1, -1}, {8, 7},   {9, 1},   {9, 4},   {9, 2},   {9, 3},   {10, 1},  {11, 1},  {11, 2},  {11, 3},
    {11, 4},  {12, 1},  {12, 2},  {12, 3},  {12, 5},  {13, 5},  {13, 1},  {13, 2},  {13, 3},  {13, 4},
    {13, 6},  {-1, -1}, {-1, -1}, {15, 1},  {15, 2},  {15, 3},  {15, 4},  {-1, -1}, {-1, -1},
};

// PON_TEST: args=ptr,ptr ret=int seeds=128 use=gp
// PON_TEST: poke=0x4D100120:{2|3|4|10|19|20|-1} poke=0x4D100124:{0|1|2|6|7|-5}
PON_FUNC(0x0014487A) BOOL LouieManager_GetSubtitleFile(s32* id, s32* subId) {
    s32 level = g_gamePointers->level;
    if (level < 3 || level > 19) {
        RimTrace("This is not a game level.  Level %d, Loadpoint %d.  Loading default text\n", level,
                 g_gamePointers->loadpoint);
        return FALSE;
    }
    s32 index = 0;
    if (level > 3) {
        const s32* count = g_subtitleLoadpoints;
        for (s32 n = level - 3; n != 0; n--)
            index += *count++;
    }
    index += g_gamePointers->loadpoint;
    if (index < 0 || index > 0x45) {
        RimTrace("invalid subtitle file index (%d) requested\n", index);
        return FALSE;
    }
    const LouieSubtitleFile* entry = (const LouieSubtitleFile*)((const u8*)g_subtitleFiles + index * 4);
    *id = entry->id;
    s32 sub = entry->subId;
    *subId = sub;
    if (*id == -1 || sub == -1)
        return FALSE;
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=void poke=0x4F000114:{0|0x40100000}
PON_FUNC(0x00144907) void LouieGameUI::ShowSubtitle(s32 textId) {
    if (m_subtitles != NULL)
        m_subtitles->OnSubtitle(textId, TRUE);
}

// PON_TEST: conv=thiscall args=int ret=int poke=0x4F000114:{0|0x40100000}
PON_FUNC(0x0014491C) s32 LouieGameUI::FindSubtitleText(s32 key) {
    if (m_subtitles != NULL)
        return m_subtitles->FindTextValue(key);
    return -1;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000114:{0|0x40100000}
PON_FUNC(0x0014492E) void LouieGameUI::ResetSubtitles() {
    if (m_subtitles != NULL)
        m_subtitles->Reset();
}

// PON_TEST: conv=thiscall args=int ret=void poke=0x4F000114:{0|0x40100000}
PON_FUNC(0x0014493B) void LouieGameUI::HideSubtitle(s32 textId) {
    if (m_subtitles != NULL)
        m_subtitles->OnSubtitle(textId, FALSE);
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00144950) void LouieManager::SetPendingStop(LouieFile* file) {
    m_pendingStop = file;
}

// Clears the overlay pointers (not the reticle type or +0x1C) and the save
// manager's hooks, and forgets the health bar instance.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0014495D) void LouieGameUI::Reset() {
    m_pauseMenu = NULL;
    m_weaponSelector = NULL;
    m_subtitles = NULL;
    m_timerFile = NULL;
    m_choicePrompt = NULL;
    m_reticle = NULL;
    m_loadSave.ResetHooks();
    CHealthBarOverlay::s_instance = NULL;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00144981) LouieGameUI::LouieGameUI() {
    m_choicePrompt = NULL;
    m_reticle = NULL;
    m_reticleType = 0;
    m_pauseMenu = NULL;
    m_weaponSelector = NULL;
    m_subtitles = NULL;
    m_timerFile = NULL;
    m_01C = 0;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001449A9) LouieGameUI::~LouieGameUI() {}

// Pauses the game for a UI file (stops rumble, clears three debug settings).
// PON_TEST: args=int,int ret=void poke=0x002EF594:0x4D000000
PON_FUNC(0x001449B1) void LouieManager_PauseGame(s32 a, s32 b) {
    Pads_StopRumble();
    g_debugSettings->m_130 = 0;
    g_debugSettings->m_1F8 = 0;
    g_debugSettings->m_128 = 0;
    SX2Game_PauseFrame(a, b);
}

// PON_TEST: args=int,int ret=void poke=0x002EF594:0x4D000000
PON_FUNC(0x001449E1) void LouieManager_ResumeGame(s32 a, s32 b) {
    Pads_StopRumble();
    SX2Game_ResumeFrame(a, b);
    g_debugSettings->m_130 = 1;
    g_debugSettings->m_1F8 = 1;
    g_debugSettings->m_128 = 1;
}

// PON_TEST: ret=ptr poke=0x002EFB4C:{0|0x40100000}
PON_FUNC(0x00144A1D) CWeaponSelectorOverlay* LouieManager_GetWeaponSelector() {
    if (g_louieManager_002EFB4C != NULL)
        return g_louieManager_002EFB4C->m_weaponSelector;
    return NULL;
}

// Reloads the text of every file (now, or deferred by five frames: Update).
// PON_TEST: conv=thiscall args={0|1} ret=void use=files poke=0x4F00073C:{-1|0|3}
// PON_TEST: poke=0x4E000008:{0x4E100000|0}
PON_FUNC(0x00144A2D) void LouieManager::RefreshText(BOOL deferred) {
    if (deferred) {
        if (m_refreshDelay == -1)
            m_refreshDelay = 5;
        return;
    }
    Louie_ReloadText_0013C154();
    for (SU_LinkList<LouieFile*>::Node* node = m_files.m_head; node != NULL;) {
        LouieFile* file = node->m_data;
        node = node->m_next;
        if (file != NULL)
            file->RefreshText_0013AAF4();
    }
}

// Draws a blit render object of a file: the object's rectangle moved by the
// file's offset, shrunk to 95% around the screen centre unless it covers the
// whole screen (or its material says so), or, for aspect-corrected materials
// (flags 0x84500), scaled vertically around its own centre. Each frame uses
// the other of two prim buffers (created on first use). Colours are passed in
// 1/128 steps of the object's ARGB colour.
// PON_TEST: args=ptr,ptr,float ret=void seeds=1024 stub=0x00145EB1:{0|0x4D000000|0x4D000000|0x4D000000}
// PON_TEST: poke=0x4D000024:{0|0x400|0x84500|0x84501|0x4500|0x80000} poke=0x002EF5A4:{0|1}
// PON_TEST: out=0x00145F36:0:{0x3F800000|0x3F000000|0x3E99999A|0|0x3C000000|0x3F7FFFFF}
// PON_TEST: out=0x00145F36:1:{0x3F800000|0x3F000000|0x3E99999A|0|0x3C000000|0x3F7FFFFF|0x3F400000|0x3E800000|0x3F800000}
// PON_TEST: out=0x00145F36:2:{0x3F800000|0x3E99999A|0}
// PON_TEST: out=0x00145F36:3:{0x3F800000|0x3F000000|0x3E99999A|0|0x3C000000|0x3F7FFFFF|0x3F800000|0x3F000000|0x3E99999A|0|0x3C000000|0x3F7FFFFF|0x3F400000|0x3E800000|0x3D000000|0x3F7FFFFF|0x3F000000}
// PON_TEST: out=0x0013EFB6:0:{0x3F800000|0x3F000000|0x3F7D70A4|0x3F7851EC}
// PON_TEST: out=0x0013EFB6:1:{0x3F800000|0x3F800000|0x3F000000|0x3F7D70A4|0x3F7851EC|0x3F800000|0x3F7D70A4|0x3F7851EC|0x3F800000}
// PON_TEST: out=0x0013EFB6:2:{0|0x3F800000}
// PON_TEST: out=0x0013EF94:0:{0|0x7FC00000|0x3C23D70A|0xBC23D70A|0x3F000000}
// PON_TEST: out=0x0013EF94:1:{0|0|0|0x3C23D70A|0xBC23D70A|0x3F000000|0x7FC00000|0|0x3C23D70A}
// PON_TEST: out=0x0013EF94:2:{0x3F800000|0x41200000}
// PON_TEST: poke=0x401002F4:{0|0|0x3CA3D70A} poke=0x401002F8:{0|0|0x3CA3D70A}
// PON_TEST: poke=0x40000104:{0|1|-1|2} poke=0x40000108:{0|0x40500000} poke=0x4000010C:{0|0x40600000}
// PON_TEST: deref=0x0016F5D1:0:8 deref=0x0016F5D1:1:8 deref=0x0016F5D1:2:8 deref=0x0016F5D1:3:8
PON_FUNC(0x00144A6C) void LouieManager_RenderBlit(LouieRenderObject* object, LouieFile* file, f32 depth) {
    LouieRenderObjectBlit* blit = (LouieRenderObjectBlit*)object;
    f32 colour[4];
    blit->GetColour(&colour[0], &colour[1], &colour[2], &colour[3]);
    union {
        u32 word;
        u8 bytes[4];
    } c;
    for (s32 i = 0; i < 4; i++)
        c.bytes[i] = (u8)(s32)(colour[i] * 128.0f);
    f32 sizeX, sizeY, sizeZ;
    blit->GetSize(&sizeX, &sizeY, &sizeZ);
    blit->m_frame = (blit->m_frame + 1) % 2;
    if (blit->m_frame == 0) {
        if (blit->m_prims[0] == NULL)
            blit->m_prims[0] = SX3Prim_Create_000AB6C8();
    } else if (blit->m_prims[1] == NULL) {
        blit->m_prims[1] = SX3Prim_Create_000AB6C8();
    }
    f32 x, y, z;
    blit->GetPosition(&x, &y, &z);
    f32 x0 = file->m_offsetX + x;
    f32 y0 = file->m_offsetY + y;
    f32 x1 = sizeX + x0;
    f32 y1 = sizeY + y0;
    f32 rotation = blit->m_rotation;
    f32 depthA, depthB;
    g_louieDevice_003282D8->GetDepthRange_00160323(1, &depthA, &depthB);
    LouieMaterial* material = blit->GetMaterial();
    if (material == NULL) {
        g_louieBlitHasMaterial_002D85B8 = 0;
        return;
    }
    f32 centre, scale;
    if ((material->m_flags & 0x84500) == 0x84500) {
        centre = (y1 + y0) * 0.5f;
        scale = g_louieWidescreen_002EF5A4 != 0 ? 1.7777778f : 1.3333334f;
        scale *= 0.42553192f;
    } else {
        if (material->m_flags & 0x400)
            goto draw;
        if (!(x0 >= 0.03f) && !(y0 >= 0.03f) && !(0.97f >= x1) && !(0.97f >= y1))
            goto draw;
        centre = 0.5f;
        x0 = (x0 - centre) * g_louieBlitScaleX_002D85B4 + centre;
        x1 = (x1 - centre) * g_louieBlitScaleX_002D85B4 + centre;
        scale = g_louieBlitScaleY_002D85B0;
    }
    y0 = (y0 - centre) * scale + centre;
    y1 = (y1 - centre) * scale + centre;
draw:
    LouieColour4 rgba;
    rgba.r = (f32)(s32)c.bytes[0] * 0.0078125f;
    rgba.g = (f32)(s32)c.bytes[1] * 0.0078125f;
    rgba.b = (f32)(s32)c.bytes[2] * 0.0078125f;
    rgba.a = (f32)(s32)c.bytes[3] * 0.0078125f;
    LouieVec2 p0, p1, uv0, uv1;
    uv1.x = blit->m_texRight;
    uv1.y = blit->m_texBottom;
    uv0.x = blit->m_texLeft;
    uv0.y = blit->m_texTop;
    p1.x = x1;
    p1.y = y1;
    p0.x = x0;
    p0.y = y0;
    SX3Prim_DrawQuad_0016F5D1(&p0, &p1, &uv0, &uv1, rgba, material, depth, rotation, z);
}

// Deletes every file (last first), empties the lists and resets the overlays.
// PON_TEST: conv=thiscall ret=void use=files poke=0x4E000008:{0x4E100000|0} poke=0x4E100270:0x40500000
// PON_TEST: poke=0x4E200270:0x40600000
PON_FUNC(0x00144D3C) void LouieManager::Shutdown() {
    m_finished = 0;
    for (SU_LinkList<LouieFile*>::Node* node = m_files.m_tail; node != NULL;) {
        LouieFile* file = node->m_data;
        node = node->m_prev;
        if (file != NULL) {
            RimTrace("FREEING %s\n", file->m_name);
            delete file;
        }
    }
    m_files.Clear();
    m_modalStack.Clear();
    m_disabledFiles.Clear();
    Reset();
}

// PON_TEST: conv=thiscall args={5|4|0x55},{0|1|2} ret=ptr use=files,ids
PON_FUNC(0x00144DA7) LouieFile* LouieManager::FindFile(s32 id, s32 subId) {
    for (SU_LinkList<LouieFile*>::Node* node = m_files.m_head; node != NULL;) {
        LouieFile* file = node->m_data;
        node = node->m_next;
        if (file->m_fileId == id && file->m_fileSubId == subId)
            return file;
    }
    return NULL;
}

// Calls every file's slot 4 once (until StopAll / Shutdown clears the flag).
// PON_TEST: conv=thiscall ret=void use=files poke=0x4F0006F4:{0|1}
PON_FUNC(0x00144DD7) void LouieManager::FinishAll() {
    if (m_finished == 0) {
        for (SU_LinkList<LouieFile*>::Node* node = m_files.m_head; node != NULL;) {
            LouieFile* file = node->m_data;
            node = node->m_next;
            file->OnFinished();
        }
        m_finished = 1;
    }
}

// Reactivates the files disabled by a pause and empties the list.
// PON_TEST: conv=thiscall ret=void poke=0x4F000718:{0x4E000000|0x4E000000|0} poke=0x4F00071C:0x4E000010
// PON_TEST: poke=0x4E000000:0x4E000010 poke=0x4E000008:0x4E100000 poke=0x4E000010:0 poke=0x4E000018:0x4E200000
PON_FUNC(0x00144E06) void LouieManager::ReenableFiles() {
    for (SU_LinkList<LouieFile*>::Node* node = m_disabledFiles.m_head; node != NULL;) {
        LouieFile* file = node->m_data;
        node = node->m_next;
        file->SetActive(TRUE);
    }
    m_disabledFiles.Clear();
}

// A file with flag 2 pauses the game while it is shown (one at a time).
// PON_TEST: conv=thiscall args={0x4E100000|0x4E200000} ret=int use=gp,pausefile
// PON_TEST: poke=0x4E10025C:{0|2|0xFD|0x102} poke=0x4E20025C:{2|0}
PON_FUNC(0x00144E2D) BOOL LouieManager::BeginGamePause(LouieFile* file) {
    if ((file->m_flags & 2) && m_pauseFile == NULL) {
        LouieManager_PauseGame(0, 0);
        m_pauseFile = file;
        g_gamePointers->m_000 |= 8;
        g_louieGameViewport_002EEC5C->m_4C0 = 3;
        return TRUE;
    }
    return FALSE;
}

// PON_TEST: conv=thiscall args={0x4E100000|0x4E200000} ret=void use=gp,pausefile
// PON_TEST: poke=0x4E10025C:{0|2|0xFD|0x102} poke=0x4E20025C:{2|0}
PON_FUNC(0x00144E76) void LouieManager::EndGamePause(LouieFile* file) {
    if ((file->m_flags & 2) && m_pauseFile == file) {
        LouieManager_ResumeGame(0, 0);
        m_pauseFile = NULL;
        g_gamePointers->m_000 &= ~8;
        g_louieGameViewport_002EEC5C->m_4C0 = 3;
    }
}

// The pause hook of a Louie file: its hook value pauses (non-zero) or resumes the game.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void use=gp stub=0x001396D9:{0x40300000|0x40300010}
// PON_TEST: poke=0x40300000:{0|1} poke=0x40300010:{0|-1}
PON_FUNC(0x00144EB7) void LouieManager::OnPauseHook(LouieHookData* hook, LouieFile* file) {
    if (*file->GetHookValue(hook->m_valueId) == 0) {
        LouieManager_ResumeGame(1, 1);
        g_gamePointers->m_000 &= ~8;
    } else {
        LouieManager_PauseGame(1, 1);
        g_gamePointers->m_000 |= 8;
    }
    g_louieGameViewport_002EEC5C->m_4C0 = 3;
}

// PON_TEST: conv=thiscall ret=void use=files
PON_FUNC(0x00144F00) void LouieManager::UpdateControllerConfig() {
    Louie_UpdateTextSources_001397A5();
    for (SU_LinkList<LouieFile*>::Node* node = m_files.m_head; node != NULL;) {
        LouieFile* file = node->m_data;
        node = node->m_next;
        file->OnUpdateControllerConfig();
    }
}

// PON_TEST: args=int,int,int ret=void poke=0x002EFB4C:0x4F000100 stub=0x00144DA7:{0|0x40300000}
PON_FUNC(0x00144F22) void LouieManager_SetFileValue(s32 id, s32 subId, s32 value) {
    LouieFile* file = g_louieManager_002EFB4C->FindFile(id, subId);
    if (file != NULL)
        file->LayerGroup()->SetValue_001405C6(value);
}

// PON_TEST: ret=ptr poke=0x002EFB4C:0x4F000100
PON_FUNC(0x00144F46) LouieFile* LouieManager_FindFile5() {
    return g_louieManager_002EFB4C->FindFile(5, 0);
}

// PON_TEST: ret=ptr poke=0x002EFB4C:0x4F000100
PON_FUNC(0x00144F56) LouieFile* LouieManager_FindFile4() {
    return g_louieManager_002EFB4C->FindFile(4, 0);
}

// PON_TEST: ret=ptr poke=0x002EFB4C:0x4F000100
PON_FUNC(0x00144F66) LouieFile* LouieManager_FindScoreFile() {
    return g_louieManager_002EFB4C->FindFile(0x55, 0);
}

// ---- SU_LinkList<LouieFile*> instances emitted here --------------------------------------------
// "list": a list at `this` with one or two nodes.
// PON_FIXTURE list: poke=0x4F000100:0x4E000000 poke=0x4F000104:{0x4E000010|0x4E000000} poke=0x4F000108:{2|1}
// PON_FIXTURE list: poke=0x4E000000:{0x4E000010|0} poke=0x4E000004:0 poke=0x4E000008:0x4E100000
// PON_FIXTURE list: poke=0x4E000010:0 poke=0x4E000014:0x4E000000 poke=0x4E000018:0x4E200000

// PON_TEST: conv=thiscall ret=ptr use=list
template <> PON_FUNC(0x00144F76) LouieFile* SU_LinkList<LouieFile*>::RemoveHead() {
    return RemoveHeadBody();
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr stub=0x00103839:{0x4E000100|0x4E000200}
// PON_TEST: poke=0x4F000100:{0x4E000000|0} poke=0x4F000104:{0x4E000000|0}
template <> PON_FUNC(0x00144F98) SU_LinkList<LouieFile*>::Node* SU_LinkList<LouieFile*>::AddHeadRef(
    LouieFile* const& value, const char* name) {
    return AddHeadRefBody(value, name);
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr stub=0x00103839:{0x4E000100|0x4E000200}
// PON_TEST: poke=0x4F000100:{0x4E000000|0} poke=0x4F000104:{0x4E000000|0}
template <> PON_FUNC(0x00144FC5) SU_LinkList<LouieFile*>::Node* SU_LinkList<LouieFile*>::AddTailRef(
    LouieFile* const& value, const char* name) {
    return AddTailRefBody(value, name);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr stub=0x00103839:{0x4E000100|0x4E000200}
// PON_TEST: poke=0x4F000100:{0x4E000000|0} poke=0x4F000104:{0x4E000000|0}
template <> PON_FUNC(0x00144FF3) LouieFile** SU_LinkList<LouieFile*>::AddTail(const char* name) {
    return AddTailBody(name);
}

// ==== the manager ================================================================================

// The file factory: the overlay class for a Louie file id (LouieFile for every
// other id), appended to the file list.
// PON_TEST: conv=thiscall args={2|0x87|3|0x86|4|5|6|0x13|0x21|7|0x88|0xC|0x95|0x2D|0xF|0x9D|0x54|0x5C|0x84|0x85|0x90|0x91|0x92|0|1|0x9E|0x200|-1},int
// PON_TEST: ret=ptr seeds=192 stub=0x00144FF3:{0x4E000008} stub=0x00046D5B:{0x4E100000|0x4E200000|0}
PON_FUNC(0x0014501B) LouieFile* LouieManager::CreateFile(s32 id, s32 subId) {
    LouieFile** slot = m_files.AddTail("LouieFileList");
    LouieFile* file;
    switch (id) {
    case 3:
    case 0x86:
        file = new (LOUIEMANAGER_FILE, 0x266) CHealthBarOverlay;
        break;
    case 2:
    case 0x87:
        file = new (LOUIEMANAGER_FILE, 0x26A) CFocusBarOverlay;
        break;
    case 5:
        file = new (LOUIEMANAGER_FILE, 0x26D) CReticleOverlay;
        break;
    case 7:
    case 0x88:
        file = new (LOUIEMANAGER_FILE, 0x271) CWeaponSelectorOverlay;
        break;
    case 0x90:
        file = new (LOUIEMANAGER_FILE, 0x274) CAnimedInputsOverlay;
        break;
    case 0x5C:
        file = new (LOUIEMANAGER_FILE, 0x27A) CPromptManager;
        break;
    case 6:
    case 0x13:
    case 0x14:
    case 0x15:
    case 0x16:
    case 0x17:
    case 0x19:
    case 0x21:
        file = new (LOUIEMANAGER_FILE, 0x284) CStartScreenManager;
        break;
    case 0x54:
        file = new (LOUIEMANAGER_FILE, 0x287) CNPCHealthBarOverlay;
        break;
    case 4:
        file = new (LOUIEMANAGER_FILE, 0x28A) CPauseMenuOverlay;
        break;
    case 0x84:
        file = new (LOUIEMANAGER_FILE, 0x28D) CStaticPromptOverlay;
        break;
    case 0x92:
        file = new (LOUIEMANAGER_FILE, 0x290) CSubtitleOverlay;
        break;
    case 0x91:
        file = new (LOUIEMANAGER_FILE, 0x293) CInteractOverlay;
        break;
    case 0x85:
        file = new (LOUIEMANAGER_FILE, 0x296) CChoicePromptOverlay;
        break;
    case 0x0C:
    case 0x11:
    case 0x12:
    case 0x18:
    case 0x1B:
    case 0x1D:
    case 0x1E:
    case 0x1F:
    case 0x29:
    case 0x2D:
    case 0x30:
    case 0x32:
    case 0x36:
    case 0x37:
    case 0x38:
    case 0x39:
    case 0x3A:
    case 0x3B:
    case 0x3C:
    case 0x3D:
    case 0x3E:
    case 0x3F:
    case 0x48:
    case 0x49:
    case 0x4A:
    case 0x4C:
    case 0x4D:
    case 0x4E:
    case 0x4F:
    case 0x50:
    case 0x51:
    case 0x52:
    case 0x5E:
    case 0x5F:
    case 0x81:
    case 0x82:
    case 0x95:
        file = new (LOUIEMANAGER_FILE, 0x2BF) CFMVOverlay;
        break;
    case 0x0F:
    case 0x22:
    case 0x2A:
    case 0x2B:
    case 0x60:
    case 0x96:
    case 0x9D:
        file = new (LOUIEMANAGER_FILE, 0x2C8) FMVLouieFile;
        break;
    default:
        file = new (LOUIEMANAGER_FILE, 0x2CB) LouieFile;
        break;
    }
    KEEP_NULL_CHECK();
    *slot = file;
    file->m_fileId = id;
    (*slot)->m_fileSubId = subId;
    return *slot;
}

// PON_TEST: conv=thiscall args=int,int ret=void stub=0x00144DA7:{0|0x4E100000} poke=0x4E100000:0x002A8070
PON_FUNC(0x00145490) void LouieManager::FinishFile(s32 id, s32 subId) {
    LouieFile* file = FindFile(id, subId);
    if (file != NULL)
        file->OnFinished();
}

// PON_TEST: args={0x4E100000|0x4E200000|0} ret=bool stub=0x00144F46:{0x4E100000|0x4E200000|0}
PON_FUNC(0x001454AB) u8 LouieManager_IsFile5(LouieFile* file) {
    return file == LouieManager_FindFile5();
}

// Draws the blit objects of the viewport's render tree for a file; objects get
// increasing depths 1, 2, ... except in file 5 (the reticle), where all get -1.
// The viewport's tree: root 0x4D710000 with two children (in-order 0x4D710100,
// root, 0x4D710200) pointing to objects of type 2 (blit) or not.
// PON_TEST: args=ptr ret=void seeds=128 execute=0x0013C5D0,0x0013FFAC,0x00117848 stub=0x001454AB:{0|1|0}
// PON_TEST: poke=0x0030F8F0:0x4D700000 poke=0x4D700010:{0x4D710000|0x4D710000|0}
// PON_TEST: poke=0x4D710000:0x4D710100 poke=0x4D710004:0x4D710200 poke=0x4D710008:0 poke=0x4D710014:0x4D800000
// PON_TEST: poke=0x4D710100:0 poke=0x4D710104:0 poke=0x4D710108:0x4D710000 poke=0x4D710114:0x4D810000
// PON_TEST: poke=0x4D710200:0 poke=0x4D710204:0 poke=0x4D710208:0x4D710000 poke=0x4D710214:0x4D820000
// PON_TEST: poke=0x4D800014:{2|1} poke=0x4D810014:{2|0} poke=0x4D820014:{2|3}
PON_FUNC(0x001454BC) void LouieManager_RenderFile(LouieFile* file) {
    LouieTreeIterator it;
    it.m_node = NULL;
    it.m_tree = g_louieViewport_0030F8F0->m_tree;
    f32 depth = 1.0f;
    it.Begin();
    while (it.m_node != NULL) {
        LouieRenderObject* object = it.m_node->m_object;
        f32 d = LouieManager_IsFile5(file) ? -1.0f : depth;
        if (object->m_type == 2)
            LouieManager_RenderBlit(object, file, d);
        it.Next(0);
        depth += 1.0f;
    }
}

// Finds a file or creates and loads it ("common\Louie\<name>_28"); NULL while
// the HUD is off.
// PON_TEST: conv=thiscall args=int,int ret=ptr use=hud,gp stub=0x00144DA7:{0|0x4E100000}
// PON_TEST: stub=0x0014501B:{0x4E200000}
PON_FUNC(0x00145551) LouieFile* LouieManager::LoadFile(s32 id, s32 subId) {
    if (g_debugSettings->m_2E8 == 0)
        return NULL;
    LouieFile* file = FindFile(id, subId);
    if (file == NULL) {
        LouieString path;
        char buffer[256];
        LouieManager_GetFilePath(id, buffer);
        path.Str()->Format(buffer);
        file = CreateFile(id, subId);
        LoadFileData(file, path.Str());
        g_gamePointers->m_000 |= 4;
    }
    return file;
}

// Deactivates the active files (all but `except`; with onlyPausable only those
// with flag 4) and remembers them for ReenableFiles.
// PON_TEST: conv=thiscall args={0|0x4E100000|0x4E200000},{0|1} ret=void use=files,flags
// PON_TEST: deref=0x00144FC5:0:4
PON_FUNC(0x001455F8) void LouieManager::DisableFiles(LouieFile* except, BOOL onlyPausable) {
    for (SU_LinkList<LouieFile*>::Node* node = m_files.m_head; node != NULL;) {
        LouieFile* file = node->m_data;
        node = node->m_next;
        if ((except == NULL || except != file) && (file->m_flags & 1) && (!onlyPausable || (file->m_flags & 4))) {
            m_disabledFiles.AddTailRef(file, "DisabledFiles");
            file->SetActive(FALSE);
        }
    }
}

// Loads file `id` and makes it start next frame, linked to `linked`
// (LouieKeyframeCommandLinkFile).
// PON_TEST: conv=thiscall args=int,ptr ret=void stub=0x00145551:{0|0x4E100000}
PON_FUNC(0x0014565C) void LouieManager::LinkFile(s32 id, LouieFile* linked) {
    LouieFile* file = LoadFile(id, 0);
    if (file != NULL) {
        file->SetLinkedFile(linked);
        m_pendingStart = file;
    }
}

// The score display (file 0x55): its first string variable shows `score`.
// PON_TEST: args={-1|0|7|999999|1000000} ret=void stub=0x00144F66:{0|0x4E100000}
// PON_TEST: poke=0x4E1001A4:0x4E000000
PON_FUNC(0x00145687) void LouieManager_SetScore(s32 score) {
    LouieFile* file = LouieManager_FindScoreFile();
    if (file != NULL && score >= 0 && score < 1000000) {
        file->m_firstStringVar->m_value.Format("%d", score);
        file->SendEvent(1, 0);
    }
}

// The timer display (file 0x5A / 0x5B) shows `text` (fewer than 10 characters).
// PON_TEST: args=ptr ret=void stub=0x0003B68E:{0|1|1} poke=0x002EFB4C:0x4F000100
// PON_TEST: poke=0x4F000118:{0x4E100000|0} poke=0x4E1001A4:0x4E000000 stub=0x001175C5:{3|9|10|12}
PON_FUNC(0x001456C8) void LouieManager_SetTimerText(SUString& text) {
    if (LoadSave_IsEnabled()) {
        LouieFile* file = g_louieManager_002EFB4C->m_timerFile;
        if (file != NULL && text.GetLength() < 10) {
            file->m_firstStringVar->m_value = text;
            file->SendEvent(1, 0);
        }
    }
}

// ---- the modal stack ---------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr poke=0x4F000100:0x4E000000 poke=0x4F000108:{0|1|2} poke=0x4E000008:ptr
PON_FUNC(0x0014570B) LouieFile* LouieFileStack::Top() {
    if (m_count != 0)
        return m_head->m_data;
    return NULL;
}

// PON_TEST: conv=thiscall args=ptr ret=void deref=0x00144F98:0:4
PON_FUNC(0x00145718) void LouieFileStack::Push(LouieFile* file) {
    AddHeadRef(file, "ModalDialogStack");
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000108:{0|1|2}
PON_FUNC(0x0014572A) void LouieFileStack::Pop() {
    if (m_count != 0)
        RemoveHead();
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00145737) LouieManager::LouieManager() {
    m_pauseCount = 0;
    m_finished = 0;
    m_pad = NULL;
    m_debugPad = NULL;
    m_630 = 0;
    m_pendingStart = NULL;
    m_pendingStop = NULL;
    m_refreshDelay = -1;
    m_pauseFile = NULL;
    char path[260];
    sprintf(path, "common\\Louie\\%s_%d", "AvailableOverlays.txt", 28);
    Louie_LoadFileList_0013A22A(path, 0);
    g_louie_0030F984 = g_louie_0030F968;
    m_pad = &g_louieDefaultPad_002EC300;
    Louie_Init_0013B266(0);
}

// Whether a file may update and draw: the top modal file only, else the file
// that paused the game only, else every file.
// PON_TEST: conv=thiscall args={0x4E100000|0x4E200000|0x4E300000} ret=int use=modal,pausefile execute=0x0014570B
PON_FUNC(0x00145829) BOOL LouieManager::HasFocus(LouieFile* file) {
    if (m_modalStack.m_count != 0)
        return m_modalStack.Top() == file;
    if (m_pauseFile != NULL)
        return file == m_pauseFile;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|0x4E100000|0x4E200000} ret=int use=modal,pausefile,flags
// PON_TEST: execute=0x00145829,0x0014570B
PON_FUNC(0x00145861) BOOL LouieManager::IsFileRunning(LouieFile* file) {
    if (file != NULL && HasFocus(file) && (file->m_flags & 0x21))
        return TRUE;
    return FALSE;
}

// Counted pause of the UI: the first pause disables the pausable files, the
// last resume re-enables them.
// PON_TEST: conv=thiscall args={0|1|2} ret=void poke=0x4F0006F0:{0|1|2|-1}
PON_FUNC(0x00145886) void LouieManager::Pause(s32 resume) {
    if (resume) {
        if (m_pauseCount > 0 && --m_pauseCount == 0)
            ReenableFiles();
    } else {
        if (m_pauseCount == 0)
            DisableFiles(NULL, TRUE);
        m_pauseCount++;
    }
}

// Draws every active file that has the focus: the viewport is cleared, the
// file's current group drawn into it, then its blit objects.
// PON_TEST: conv=thiscall ret=int use=files,flags stub=0x00145829:{0|1|1} poke=0x0030F8F0:0x4D300000
// PON_TEST: poke=0x4E1001EC:{0|0x4D400000} poke=0x4E2001EC:{0x4D500000|0}
PON_FUNC(0x001458C0) BOOL LouieManager::Render() {
    for (SU_LinkList<LouieFile*>::Node* node = m_files.m_head; node != NULL;) {
        LouieFile* file = node->m_data;
        node = node->m_next;
        if (HasFocus(file) && (file->m_flags & 1)) {
            LouieGroupView* group = file->m_currentGroup;
            g_louieViewport_0030F8F0->Clear_001484CC();
            file->PreRender_001386D8();
            if (group != NULL)
                group->Render_00141D69(g_louieViewport_0030F8F0, 0);
            LouieManager_RenderFile(file);
        }
    }
    return TRUE;
}

// Loads the file "<name>.lou" (file 0x54, the NPC health bars, six times).
// PON_TEST: conv=thiscall args=ptr ret=ptr stub=0x0013917B:{-1|0x54|3|0} stub=0x00145551:{0x4E100000|0}
PON_FUNC(0x0014592A) LouieFile* LouieManager::LoadFileByName(const char* name) {
    LouieFile* file = NULL;
    char buffer[128];
    sprintf(buffer, "%s.lou", name);
    s32 id = Louie_GetFileId_0013917B(buffer);
    if (id >= 0) {
        if (id == 0x54) {
            for (s32 i = 0; i < 6; i++)
                file = LoadFile(0x54, i);
        } else {
            file = LoadFile(id, 0);
        }
    }
    return file;
}

// A modal file (flag 0x40) pauses the game frame and goes on the modal stack.
// PON_TEST: conv=thiscall args={0x4E100000|0x4E200000} ret=int use=gp,flags
PON_FUNC(0x0014598A) BOOL LouieManager::PushModal(LouieFile* file) {
    u32 flags = file->m_flags;
    if (flags & 0x40) {
        SX2Game_PauseFrame((flags >> 12) & 1, (flags >> 13) & 1);
        m_modalStack.Push(file);
        g_gamePointers->m_000 |= 0x40;
        return TRUE;
    }
    return FALSE;
}

// Not covered: the "stack now empty" branch (0x00145A16-0x00145A24) needs Pop to
// run (Pop tail-jumps to RemoveHead, whose DeleteNode decrements the count): as
// shallow callees the tail jump leaves two pass-through entries with one return
// address and the harness takes the caller's next block for a call; executed for
// real, operator delete fails on arena memory. A stubbed Top would clobber EDX,
// which the original keeps across it.
// PON_TEST: conv=thiscall args={0x4E100000|0x4E200000} ret=void use=gp,flags,modal execute=0x0014570B
PON_FUNC(0x001459D3) void LouieManager::ReleaseFocus(LouieFile* file) {
    u32 flags = file->m_flags;
    if (flags & 0x40) {
        if (file == m_modalStack.Top()) {
            SX2Game_ResumeFrame((flags >> 12) & 1, (flags >> 13) & 1);
            m_modalStack.Pop();
            if (m_modalStack.m_count == 0)
                g_gamePointers->m_000 &= ~0x40;
        }
    }
}

// Starts a file: mode 0 = active unless it is pausable while the UI is paused
// (then it waits in the disabled list), 1 = active, other = inactive.
// PON_TEST: conv=thiscall args={0x4E100000|0x4E200000},{0|1|2},{0|1} ret=void use=flags
// PON_TEST: poke=0x4F0006F0:{0|1} stub=0x00144E2D:{0|1} poke=0x4E100000:0x002A8070 poke=0x4E200000:0x002A8070
// PON_TEST: deref=0x00144FC5:0:4
PON_FUNC(0x00145A2D) void LouieManager::StartFile(LouieFile* file, s32 mode, s32 start) {
    BOOL active = TRUE;
    if (mode == 0) {
        if ((file->m_flags & 4) && m_pauseCount != 0) {
            m_disabledFiles.AddTailRef(file, "DisabledFiles");
            active = FALSE;
        }
    } else {
        active = mode == 1;
    }
    if (!BeginGamePause(file))
        PushModal(file);
    file->SetActive(active);
    file->m_flags &= ~0x800;
    if (start) {
        file->Restart_001398EC(1);
        file->OnStart();
    }
}

// Stops a file unless it is already stopping or its slot 3 refuses.
// PON_TEST: conv=thiscall args={0|0x4E100000|0x4E200000} ret=void use=flags stub=0x000D4240:{0|1|1}
// PON_TEST: poke=0x4E100000:0x002A8070 poke=0x4E200000:0x002A8070
PON_FUNC(0x00145AB5) void LouieManager::StopFile(LouieFile* file) {
    if (file != NULL && !(file->m_flags & 0x800) && file->OnStop()) {
        file->m_flags |= 0x800;
        file->SetActive(FALSE);
        if (file->m_flags & 2)
            file->OnStopped_0013875A();
        EndGamePause(file);
        ReleaseFocus(file);
    }
}

// The file start / stop requested by keyframe commands last frame.
// PON_TEST: conv=thiscall ret=void poke=0x4F000734:{0|0x4E100000} poke=0x4F000738:{0|0x4E200000}
// PON_TEST: poke=0x4E100214:{0|0x4E300000} poke=0x4E200214:{0|0x4E400000}
PON_FUNC(0x00145B0F) void LouieManager::UpdatePending() {
    if (m_pendingStart != NULL) {
        LouieFile* linked = m_pendingStart->m_linkedFile;
        if (linked != NULL)
            StopFile(linked);
        StartFile(m_pendingStart, 0, 1);
        m_pendingStart = NULL;
    } else if (m_pendingStop != NULL) {
        StopFile(m_pendingStop);
        LouieFile* linked = m_pendingStop->m_linkedFile;
        if (linked != NULL)
            StartFile(linked, 0, 0);
        m_pendingStop = NULL;
    }
}

// PON_TEST: args=int,int ret=ptr use=hud
PON_FUNC(0x00145B7C) LouieFile* LouieManager_ShowFile(s32 id, s32 subId) {
    if (g_debugSettings->m_2E8 == 0)
        return NULL;
    LouieFile* file = g_louieManager_002EFB4C->LoadFile(id, subId);
    g_louieManager_002EFB4C->StartFile(file, 0, 1);
    return file;
}

// PON_TEST: ret=void stub=0x00145B7C:{0|0x4E100000} poke=0x4E1001A4:0x4E000000
PON_FUNC(0x00145BB7) void LouieManager_ShowScore() {
    LouieFile* file = LouieManager_ShowFile(0x55, 0);
    if (file != NULL) {
        file->m_firstStringVar->m_value = "0";
        file->SendEvent(1, 0);
    }
}

// PON_TEST: args={0|1|2} ret=void stub=0x0003B68E:{0|1|1} stub=0x00145B7C:{0|0x4E100000}
// PON_TEST: poke=0x002EFB4C:0x4F000100 poke=0x4E1001A4:0x4E000000
PON_FUNC(0x00145BE9) void LouieManager_ShowTimer(s32 type) {
    if (LoadSave_IsEnabled()) {
        g_louieManager_002EFB4C->m_timerFile = LouieManager_ShowFile(type == 1 ? 0x5A : 0x5B, 0);
        LouieFile* file = g_louieManager_002EFB4C->m_timerFile;
        if (file != NULL) {
            file->m_firstStringVar->m_value = "00:00";
            file->SendEvent(1, 0);
        }
    }
}

// PON_TEST: ret=void stub=0x0003B68E:{0|1|1} poke=0x002EFB4C:0x4F000100 poke=0x4F000118:{0x4E100000|0}
PON_FUNC(0x00145C40) void LouieManager_HideTimer() {
    if (LoadSave_IsEnabled() && g_louieManager_002EFB4C->m_timerFile != NULL)
        g_louieManager_002EFB4C->StopFile(g_louieManager_002EFB4C->m_timerFile);
}

// The per-frame update: the save manager, a pending text refresh (which takes
// the frame), pending starts / stops, then every file with the focus.
// PON_TEST: conv=thiscall ret=void use=files,flags stub=0x0003B785:{0|1} stub=0x00145829:{0|1|1}
// PON_TEST: poke=0x4F00073C:{-1|-1|-1|0|3|0x80} poke=0x4F000728:0x40300000
PON_FUNC(0x00145C5D) void LouieManager::Update() {
    if (m_loadSave.IsBusy())
        m_loadSave.Update();
    s8 delay = m_refreshDelay;
    if (delay >= 0) {
        m_refreshDelay = delay - 1;
        if (delay == 0)
            RefreshText(FALSE);
        return;
    }
    UpdatePending();
    for (SU_LinkList<LouieFile*>::Node* node = m_files.m_head; node != NULL;) {
        LouieFile* file = node->m_data;
        node = node->m_next;
        if (HasFocus(file)) {
            if (file->m_flags & 1) {
                file->Tick_0013A48E();
                file->Update(m_pad);
            } else if (file->m_flags & 0x20) {
                file->Update(m_pad);
            }
        }
        if (!(file->m_flags & 1))
            file->Idle_0013A4B5();
    }
}

// Stops every file (the pausing one first) and resets the pause state.
// PON_TEST: conv=thiscall ret=void use=files,pausefile poke=0x4F0006F0:{0|1|3|-1}
PON_FUNC(0x00145CF6) void LouieManager::StopAll() {
    if (m_pauseFile != NULL)
        StopFile(m_pauseFile);
    m_pauseFile = NULL;
    for (SU_LinkList<LouieFile*>::Node* node = m_files.m_head; node != NULL;) {
        LouieFile* file = node->m_data;
        node = node->m_next;
        StopFile(file);
    }
    m_finished = 0;
    CStaticPromptOverlay::ResetCount();
    CNPCHealthBarOverlay::ResetCount();
    if (m_pauseCount > 0) {
        m_pauseCount = 1;
        Pause(1);
    }
    m_pendingStop = NULL;
    m_pendingStart = NULL;
}

// PON_TEST: conv=thiscall args=int,int ret=void stub=0x00144DA7:{0|0x4E100000} poke=0x4E10025C:{0|0x20|0x1FF}
PON_FUNC(0x00145D62) void LouieManager::ForceStopFile(s32 id, s32 subId) {
    LouieFile* file = FindFile(id, subId);
    if (file != NULL) {
        file->m_flags = (file->m_flags & ~0x20) | 0x100;
        StopFile(file);
    }
}

// PON_TEST: conv=thiscall args=int,int ret=void stub=0x00144DA7:{0|0x4E100000}
PON_FUNC(0x00145D95) void LouieManager::StopFileById(s32 id, s32 subId) {
    StopFile(FindFile(id, subId));
}

// PON_TEST: ret=void
PON_FUNC(0x00145DB1) void LouieManager_ShowFile8() {
    LouieManager_ShowFile(8, 0);
}

// PON_TEST: args=int,int ret=void use=hud
PON_FUNC(0x00145DBD) void LouieManager_StopFile(s32 id, s32 subId) {
    if (g_debugSettings->m_2E8 != 0)
        g_louieManager_002EFB4C->StopFileById(id, subId);
}

// PON_TEST: ret=void
PON_FUNC(0x00145DDF) void LouieManager_StopFile8() {
    LouieManager_StopFile(8, 0);
}

// PON_TEST: ret=void
PON_FUNC(0x00145DEB) void LouieManager_HideScore() {
    LouieManager_StopFile(0x55, 0);
}
