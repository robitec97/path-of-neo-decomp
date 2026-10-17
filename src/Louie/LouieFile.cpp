// LouieFile.cpp - Z:\M3\Code\Louie\LouieFile.cpp (from 0x001383B3): the Louie UI library's
// file class and its helpers (see LouieFile.h).
//
// Bounds (observed): particleMain.cpp ends at 0x001383B2. This TU's .rdata starts after
// "PURGE: Particle Engine\n" with the language letters "EFJSGIKCTPD" and names (its .data
// table 0x002D7F18, read by 0x00138460), then the ScheduleLoadLevel messages (0x001383B3, the
// first function), "common\Louie\" and the LouieFile strings up to "Louie" (0x002A8310, the
// loader 0x0013BBCA, which uses __FILE__); no float triplet (no math header).
#include "LouieFile.h"

#include "Matrix/Shared/General/SX2Game.h"
#include "NoisePilot3/unknown/DiskManFront.h"
#include "unknown/GamePointers.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"
#include <pon/crt.h>

extern "C" {
char* strcpy(char* dst, const char* src);
char* strchr(const char* s, int c);
char* strrchr(const char* s, int c);
const char* strstr(const char* s, const char* sub);
void* memmove(void* dst, const void* src, unsigned int n);
int sprintf(char* buffer, const char* format, ...);
int memcmp(const void* a, const void* b, unsigned int n);
int _stricmp(const char* a, const char* b);
}

#define LOUIEFILE_FILE "Z:\\M3\\Code\\Louie\\LouieFile.cpp"

inline void* operator new(unsigned int, void* p) throw() {
    return p;
}

// ---- externals -------------------------------------------------------------------------
// The level-load request (SX2Game.cpp's globals): level / loadpoint (-1: none), the two
// flags of a pending load and the "load scheduled" byte.
extern s32 g_louiePendingLoad_002EED44;
PON_REF(0x002EED44, &g_louiePendingLoad_002EED44);
extern s32 g_louiePendingGame_002EED48;
PON_REF(0x002EED48, &g_louiePendingGame_002EED48);
extern s32 g_louieNextLevel_002EED4C;
PON_REF(0x002EED4C, &g_louieNextLevel_002EED4C);
extern s32 g_louieNextLoadpoint_002EED50;
PON_REF(0x002EED50, &g_louieNextLoadpoint_002EED50);
extern u8 g_louieLoadScheduled_002EED58;
PON_REF(0x002EED58, &g_louieLoadScheduled_002EED58);
BOOL LoadSave_IsEnabled();
PON_REF(0x0003B68E, &LoadSave_IsEnabled);
BOOL CanScheduleLevelLoad();
PON_REF(0x0003E49D, &CanScheduleLevelLoad);
// The save manager at +0x20 of the Louie manager (LoadSaveManager.h's CLoadSaveManager).
struct LouieLoadSave {
    void SetPendingLoad(const s32* pending);          // 0x0003B770
};
PON_REF(0x0003B770, &LouieLoadSave::SetPendingLoad);
struct LouieManagerView {
    u8 m_00[0x20];
    LouieLoadSave m_loadSave;                          // 0x20
    void StartFile(LouieFile* file, s32 mode, s32 start);   // 0x00145A2D
    LouieFile* FindFile(s32 id, s32 subId);                 // 0x00144DA7
};
PON_REF(0x00145A2D, &LouieManagerView::StartFile);
PON_REF(0x00144DA7, &LouieManagerView::FindFile);
extern LouieManagerView* g_louieManagerView_002EFB4C;
PON_REF(0x002EFB4C, &g_louieManagerView_002EFB4C);
extern LouieControllerConfig* g_louieControllerConfig_002FBE10;
PON_REF(0x002FBE10, &g_louieControllerConfig_002FBE10);
extern LouieControllerConfig* g_louieOldControllerConfig_002FBE14;
PON_REF(0x002FBE14, &g_louieOldControllerConfig_002FBE14);
PON_REF(0x000A8F8A, &LouieMaterialLib::FindByCrc);
PON_REF(0x000A8DD9, &LouieMaterialLib::GetAt);
PON_REF(0x000A896F, &MovieTexture::GetFrame);
PON_REF(0x0003E04D, &Texture_StartMovie);
PON_REF(0x0003E153, &MoviePlayer_StopMovie);
PON_REF(0x001413EC, &LouieLayerGroup::Activate_001413EC);
PON_REF(0x00142A4C, &LouieLayerGroup::Start_00142A4C);
// "common\Louie\" (a static string of this file: length 15 at 0x002D7F60, text at +4).
extern const char* g_louieRootDir_002D7F64;
PON_REF(0x002D7F64, &g_louieRootDir_002D7F64);

// ---- globals -------------------------------------------------------------------------------
// Language names by the language option (DebugSettings / 0x002EF59C), "EFJSGIKCTPD" after
// them (one letter per language).
PON_DATA(0x002D7F18) const char* g_louieLanguageNames[11] = {
    "English", "French", "Japanese", "Spanish", "German", "Italian", "Korean",
    "Chinese_Simplified", "Chinese_Traditional", "Portuguese", "Danish",
};

// ---- level loading ------------------------------------------------------------------------
// Requests a level / loadpoint unless one is pending; while the memory card is busy the
// request is queued in the save manager (the message prints the old, unset request).
// PON_TEST: args={3|0x13},{1|2},int,{0|1|7} ret=void poke=0x002EED4C:{0xFFFFFFFF|0xFFFFFFFF|5}
// PON_TEST: stub=0x0003B68E:{0|1|1} stub=0x0003E49D:{0|1} poke=0x002EFB4C:0x40600000 deref=0x0003B770:0:16
PON_FUNC(0x001383B3) void ScheduleLoadLevel(s32 level, s32 loadpoint, s32, s32 loadGame) {
    if (g_louieNextLevel_002EED4C != -1)
        return;
    s32 pending[4];
    pending[0] = 0;
    pending[1] = loadGame != 0;
    pending[2] = level;
    pending[3] = loadpoint;
    if (LoadSave_IsEnabled() && !CanScheduleLevelLoad()) {
        RimTrace("Waiting on Memory card.  ScheduleLoadLevel: [%d,%d] has been queued\n",
                 g_louieNextLevel_002EED4C, g_louieNextLoadpoint_002EED50);
        g_louieManagerView_002EFB4C->m_loadSave.SetPendingLoad(pending);
        return;
    }
    g_louiePendingGame_002EED48 = pending[0];
    g_louiePendingLoad_002EED44 = pending[1];
    g_louieNextLevel_002EED4C = pending[2];
    g_louieNextLoadpoint_002EED50 = pending[3];
    g_louieLoadScheduled_002EED58 = 1;
    RimTrace("ScheduleLoadLevel: [%d,%d]\n", pending[2], pending[3]);
}

// PON_TEST: args={0|1|10|11|0xFFFFFFFF|5} ret=ptr
PON_FUNC(0x00138460) const char* Louie_GetLanguageName(s32 language) {
    if (language >= 0 && language < 11)
        return g_louieLanguageNames[language];
    return g_louieLanguageNames[0];
}

// PON_TEST: conv=thiscall this=ptr ret=void
PON_FUNC(0x0013847B) void LouieViewport::SetDefaults() {
    m_30 = 0;
    m_34 = 0.5f;
    m_38 = 0.2f;
    m_3C = 0.05f;
    m_40 = 0.1f;
    m_44 = 100.0f;
    m_48 = 45.0f;
    m_04 = 0.0f;
    m_00 = 0.0f;
}

// ---- the file: state ----------------------------------------------------------------------
// PON_TEST: conv=thiscall this=ptr args={0|1|2} ret=void
PON_FUNC(0x001384DA) void LouieFile::SetActive(s32 active) {
    if (active) {
        m_flags |= 1;
    } else {
        m_210 = 0;
        m_flags &= ~1u;
    }
}

// Swaps the two buttons of the new controller configuration in the remap table (the old
// configuration's buttons are cleared first); fails unless both configurations exist and
// the buttons are 0..24.
// PON_TEST: conv=thiscall this=ptr ret=void poke=0x002FBE14:{0x40600000|0x40600000|0} poke=0x002FBE10:0x40700000
// PON_TEST: poke=0x40600028:{3|24|0} poke=0x4060002C:{7|1|24} poke=0x40700028:{5|0xFFFFFFFF|25|2|0} poke=0x4070002C:{9|24|0xFFFFFFFF|25|1}
PON_FUNC(0x001384FB) void LouieFile::OnUpdateControllerConfig() {
    LouieControllerConfig* old = g_louieOldControllerConfig_002FBE14;
    if (old != NULL) {
        LouieControllerConfig* cur = g_louieControllerConfig_002FBE10;
        if (cur->m_button0 >= 0 && cur->m_button0 < 25 && cur->m_button1 >= 0 && cur->m_button1 < 25) {
            s32 b1 = old->m_button1;
            s16 v1 = m_buttonMap[b1];
            s16* p0 = &m_buttonMap[old->m_button0];
            s16 v0 = *p0;
            *p0 = -1;
            m_buttonMap[g_louieOldControllerConfig_002FBE14->m_button1] = -1;
            m_buttonMap[g_louieControllerConfig_002FBE10->m_button0] = v0;
            m_buttonMap[g_louieControllerConfig_002FBE10->m_button1] = v1;
            return;
        }
    }
    RimTrace("LouieFile::OnUpdateControllerConfig failed!  Controller config will remain unchanged.\n");
}

// Restarts the file (flag 0x400) or deactivates it; clears flag 0x100.
// PON_TEST: conv=thiscall this=ptr ret=void poke=0x4F00035C:{0|0x400|0x501|0x101|0xFFFFFFFF} poke=0x002EFB4C:0x40600000
PON_FUNC(0x00138582) void LouieFile::OnFinished() {
    if (m_flags & 0x400) {
        g_louieManagerView_002EFB4C->StartFile(this, 0, 1);
    } else {
        m_210 = 0;
        m_flags &= ~1u;
    }
    *((u8*)&m_flags + 1) &= ~1;
}

// PON_TEST: conv=thiscall this=ptr args=ptr ret=void
PON_FUNC(0x001385BB) void LouieFile::SetLinkedFile(LouieFile* file) {
    m_linkedFile = file;
    m_218 = *(s32*)((u8*)file + 0x288);
}

// Copies the path and drops everything up to its first backslash.
// (The third argument only places the test string; the SUString at 0x40000100 points to it.)
// PON_TEST: args=ptr,ptr,str:common\Louie\x|abc|\|a\b\c ret=void execute=0x001176E6,0x001FA1D0,0x001FB120
// PON_TEST: poke=0x40000100:0x40200100
PON_FUNC(0x001385D4) void Louie_StripToFirstBackslash(SUString* path, char* out) {
    strcpy(out, path->GetBuffer(0));
    char* p = strchr(out, '\\');
    if (p != NULL)
        memmove(out, p + 1, strlen(p));
}

// ---- the file: movies on materials ------------------------------------------------------
// Movie frames of an object's material keep their slot when they played last frame, else
// take a free slot; the texture's movies are started when a new one was added.
// PON_FIXTURE movies: poke=0x4F0002F0:{0x40500000|0x40500000|0} stub=0x000A8F8A:{0x40600000|0x40600000|0} poke=0x4060001C:{0|0x01000000|0x01000000}
// PON_FIXTURE movies: poke=0x40600054:{2|3|0} stub=0x000A896F:{0x40700000|0x40710000|0x40720000} poke=0x40700020:{0x200|0x200|0}
// PON_FIXTURE movies: poke=0x40710020:{0x200|0} poke=0x40720020:0x200 poke=0x4F000208:{0|0x40700000|0x40710000} poke=0x4F00020C:{0x40720000|0}
// PON_FIXTURE movies: poke=0x4F000210:{0|0x40710000} poke=0x4F000214:0 poke=0x4F000218:{0x40700000|0x40800000}
// PON_FIXTURE movies: poke=0x4F0001F4:{0|0x40900000|0x40900000} poke=0x4F0001F8:{0|0x40900000|0x40900000} poke=0x4F0001FC:{0x40900000|0|0x40900000}
// PON_FIXTURE movies: poke=0x4F000200:{0x40900000|0|0x40900000} poke=0x4F000204:{0|0x40900000|0x40900000}
// PON_TEST: conv=thiscall this=ptr args=ptr ret=void use=movies poke=0x4000011C:{0x1234|0|0x77}
PON_FUNC(0x00138615) void LouieFile::AddMovie(LouieRenderObjectView* object) {
    if (m_materials == NULL)
        return;
    s32 crc = object->m_material;
    if (crc == 0)
        return;
    MovieTexture* tex = m_materials->FindByCrc(crc, 0);
    if (tex == NULL) {
        RimTrace("LouieFile::AddMovie -- Material CRC %d not found!\n", crc);
        return;
    }
    if (!(tex->flags25 & 1))
        return;
    s32 added = 0;
    for (u32 i = 0; i < tex->frameCount; i++) {
        MovieTextureFrame* f = tex->GetFrame(i);
        if (!(f->flags21 & 2))
            continue;
        s32 j;
        for (j = 0; j < 5; j++) {
            if (m_oldMovies[j] == f)
                break;
        }
        if (j < 5) {
            m_movies[j] = f;
            continue;
        }
        for (j = 0; j < 5; j++) {
            if (m_movies[j] == NULL) {
                m_movies[j] = f;
                added = 1;
                break;
            }
        }
    }
    if (added)
        Texture_StartMovie(tex, 1, (s32)this);
}

// Stops the movies of last frame whose slot is empty this frame (by slot, not by frame);
// this frame's become last frame's.
// PON_TEST: conv=thiscall this=ptr ret=void use=movies
PON_FUNC(0x001386D8) void LouieFile::StopOldMovies() {
    for (s32 i = 0; i < 5; i++) {
        if (m_movies[i] == NULL && m_oldMovies[i] != NULL) {
            MovieString name(m_oldMovies[i]->name);
            MoviePlayer_StopMovie(name);
        }
    }
    memcpy(m_oldMovies, m_movies, sizeof(m_movies));
    memset(m_movies, 0, sizeof(m_movies));
}

// Clears both slot arrays and stops every movie frame of the file's textures.
// PON_TEST: conv=thiscall this=ptr ret=void use=movies poke=0x40500074:{0|1|3} stub=0x000A8DD9:{0x40600000|0|0x40600000}
// PON_TEST: poke=0x40600025:{0|1|1}
PON_FUNC(0x0013875A) void LouieFile::StopAllMovies() {
    memset(m_oldMovies, 0, sizeof(m_oldMovies));
    memset(m_movies, 0, sizeof(m_movies));
    if (m_materials == NULL)
        return;
    for (s32 i = 0; i < m_materials->m_count; i++) {
        MovieTexture* tex = m_materials->GetAt(i, 0);
        if (tex == NULL)
            return;
        if ((tex->flags25 & 1) && tex->frameCount != 0) {
            u32 j = 0;
            do {
                MovieTextureFrame* f = tex->GetFrame(j);
                if (f->flags21 & 2) {
                    MovieString name(f->name);
                    MoviePlayer_StopMovie(name);
                }
                j++;
            } while (j < tex->frameCount);
        }
    }
}

// PON_TEST: conv=thiscall this=ptr ret=void poke=0x4F000384:{0|0x40500000}
PON_FUNC(0x00138816) void LouieFile::ApplyPendingGroup() {
    LouieLayerGroup* g = m_pendingGroup;
    if (g == NULL)
        return;
    m_pendingGroup = NULL;
    m_group = g;
    m_currentGroup = g;
    g->Activate_001413EC();
    m_currentGroup->Start_00142A4C();
}

// ---- text paths -----------------------------------------------------------------------------
// "<root>Text\<name>_28" from the part after "\Text\" (else after the last backslash, with a
// warning).
// PON_TEST: args=ptr,str:x\Text\abc|common\Louie\Text\t1|a\b\c|plain|\Text\ ret=void execute=0x001FA490
PON_FUNC(0x00138844) void Louie_FormatTextPath(char* out, const char* path) {
    char key[] = "\\Text\\";
    const char* p = strstr(path, key);
    if (p == NULL) {
        RimTrace("Warning, found atypical source path for text -- %s\n", path);
        p = strrchr(path, '\\');
        p = p == NULL ? path : p + 1;
    } else {
        p += 6;
    }
    sprintf(out, "%sText\\%s_%d", g_louieRootDir_002D7F64, p, 0x1C);
}

// The text path rule is applied once (*resolved).
// PON_TEST: args=ptr,ptr ret=void poke=0x40100100:{0|1|2}
PON_FUNC(0x001388D0) void Louie_ResolveTextPath(SUString* path, s32* resolved) {
    if (*resolved != 0)
        return;
    char buffer[0x104];
    Louie_FormatTextPath(buffer, path->m_str);
    *path = buffer;
    *resolved = 1;
}

// ---- resource list elements -----------------------------------------------------------------
// PON_TEST: conv=thiscall this=ptr ret=ptr
PON_FUNC(0x001388AB) CLouieResourceElement::CLouieResourceElement() {
    m_id = -1;
    m_pathResolved = 0;
    m_crc = 0;
    m_platform = -1;
}

// PON_TEST: conv=thiscall this=ptr ret=ptr
PON_FUNC(0x0013890E) SUString* CLouieResourceElement::GetPath() {
    Louie_ResolveTextPath(&m_path, &m_pathResolved);
    return &m_path;
}

// PON_TEST: conv=thiscall this=ptr args=ptr ret=void
PON_FUNC(0x00138922) void CLouieResourceElement::GetName(char* out) {
    strcpy(out, m_path.m_str);
}

// PON_TEST: conv=thiscall this=ptr args=ptr,ptr ret=void poke=0x40100134:{0x1A|0x1B|0x40} poke=0x4F000114:{0xFFFFFFFF|3|6|7|0x80000000}
// PON_TEST: stub=0x0011818F:{0|1} stub=0x001175C5:{0|5|0x20} deref=0x001184D9:0:4
PON_FUNC(0x00138933) void CLouieResourceElement::SerialiseCommon(sfSerialiser* s, sfFileHeader* header) {
    s->Serialise(&m_id, "ID:\t\t");
    s32 length = m_path.GetLength() + 1;
    s->Serialise(&length, "FilenameLength:\t");
    s->Serialise(m_path.GetBuffer(length - 1), length, "Filename:\t");
    if (header->m_version > 26) {
        s32 zero = 0;
        s->Serialise(&m_crc, "CRC:\t");
        s->Serialise(&zero, "Loadpoint:\t");
        s->Serialise(&zero, "Language:\t");
        s->Serialise(&m_platform, "Platform:\t");
        if (s->IsReading() && (m_platform < 0 || m_platform > 6))
            m_platform = -1;
    }
}

// PON_TEST: conv=thiscall this=ptr args=ptr,ptr ret=void
PON_FUNC(0x001389F3) void LouieFontListElement::Serialise(sfSerialiser* s, sfFileHeader* header) {
    s->BeginBlock("Begin Font List Element");
    SerialiseCommon(s, header);
    s->EndBlock("End Font List Element");
}

// PON_TEST: conv=thiscall this=ptr ret=ptr
PON_FUNC(0x00138A25) LouieTextListElement::LouieTextListElement() {
    m_18 = -1;
}

// PON_TEST: conv=thiscall this=ptr args=ptr,ptr ret=void
PON_FUNC(0x00138A3B) void LouieTextListElement::Serialise(sfSerialiser* s, sfFileHeader* header) {
    s->BeginBlock("Start Text List Element");
    SerialiseCommon(s, header);
    s->EndBlock("End Text List Element");
}

// PON_TEST: conv=thiscall this=ptr ret=ptr
PON_FUNC(0x00138A6D) LouieMaterialListElement::LouieMaterialListElement() {
    ;
}

// PON_TEST: conv=thiscall this=ptr args=ptr,ptr ret=void
PON_FUNC(0x00138A7F) void LouieMaterialListElement::Serialise(sfSerialiser* s, sfFileHeader* header) {
    s->BeginBlock("Start Material List Element");
    SerialiseCommon(s, header);
    s->EndBlock("End Material List Element");
}

// ---- pairs ----------------------------------------------------------------------------------
// PON_TEST: conv=thiscall this=ptr ret=ptr
PON_FUNC(0x00138AB1) LouiePair::LouiePair() {
    m_key = -1;
    m_value = -1;
}

void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
// The pairs' constructor as the iterator gets it.
void LouiePair_Ctor_00138AB1();
PON_REF(0x00138AB1, &LouiePair_Ctor_00138AB1);

// PON_TEST: conv=thiscall this=ptr args={0|3|0x40} ret=ptr stub=0x00046D5B:{0x40600000|0}
PON_FUNC(0x00138ABB) LouiePairArray::LouiePairArray(s32 capacity) {
    m_count = 0;
    m_capacity = capacity;
    LouiePair* data = (LouiePair*)operator new(capacity * 8, "z:\\m3\\code\\su\\sumath\\..\\SU_CommonFunctions.h", 338);
    if (data != NULL)
        VectorConstructorIterator_00011087(data, 8, capacity, (void*)&LouiePair_Ctor_00138AB1);
    else
        data = NULL;
    m_data = data;
}

// ==== the rest of the file (0x00138B20-0x0013C2B1) ==============================================

// ---- more externals ------------------------------------------------------------------------
// The empty debug hook (0x00023ECD), called with the object in ECX.
void __thiscall LouieFile_DebugHook_00023ECD(void* self);
PON_REF(0x00023ECD, &LouieFile_DebugHook_00023ECD);
PON_REF(0x0016A70A, &LouiePairArray_Free_0016A70A);
BOOL LouieManager_GetSubtitleFile(s32* id, s32* subId);   // 0x0014487A (LouieManager.cpp)
PON_REF(0x0014487A, &LouieManager_GetSubtitleFile);
extern s32 g_language_002EF59C;                     // the language option
PON_REF(0x002EF59C, &g_language_002EF59C);
// The resource manager (0x0030FDE8) that loads a file's texture library.
struct LouieResourceManagerView {
    LouieMaterialLib* LoadMaterials_0016B321(const char* path, s32 strip, s32 a3);   // 0x0016B321
};
PON_REF(0x0016B321, &LouieResourceManagerView::LoadMaterials_0016B321);
extern LouieResourceManagerView* g_louieResourceManager_0030FDE8;
PON_REF(0x0030FDE8, &g_louieResourceManager_0030FDE8);
// Turns a resource path into the platform's texture path (cdecl).
void Louie_MakeMaterialPath_000A8E35(char* path, s32 a2, s32 a3, s32 version, s32 a5);
PON_REF(0x000A8E35, &Louie_MakeMaterialPath_000A8E35);
u32 File_GetSize_001572E0(const char* name, bool inWad);
PON_REF(0x001572E0, &File_GetSize_001572E0);
extern const int g_sfOpenModeRead_002A0B30;
PON_REF(0x002A0B30, &g_sfOpenModeRead_002A0B30);
void __thiscall sfFileDataBlock_Construct_00117B53(void* self);
PON_REF(0x00117B53, &sfFileDataBlock_Construct_00117B53);
bool __thiscall sfFileDataBlock_Open_00117BB0(void* self, u8* data, int size, int mode);
PON_REF(0x00117BB0, &sfFileDataBlock_Open_00117BB0);
PON_REF(0x0003A84C, &LouiePadView::IsPressed);
PON_REF(0x0013C5FE, &LouieFont::RemapButtonIcons);
PON_REF(0x0013C63B, &LouieFont::BuildMaterialMap);
PON_REF(0x0013D0DA, static_cast<s32 (LouieFontSource::*)(SUString*, s32, s32, LouieFont**)>(&LouieFontSource::LoadFile));
// Level 0x13, loadpoint 2 (0x0013F031, LouieKeyframe.cpp area).
u8 Louie_IsLevel13Point2_0013F031();
PON_REF(0x0013F031, &Louie_IsLevel13Point2_0013F031);
PON_REF(0x0013FAB7, &LouieMessage::Serialise);
PON_REF(0x0013FB27, &LouieHook::Serialise);
PON_REF(0x00142D7D, &LouieLayerGroup::Restart_00142D7D);
PON_REF(0x0014241A, &LouieLayerGroup::Stop_0014241A);
PON_REF(0x00143E9F, &LouieLayerGroup::Prepare_00143E9F);
PON_REF(0x00140A52, &LouieLayerGroup::SendEvent_00140A52);
PON_REF(0x0013FC89, &LouieLayerGroup::IsLinked_0013FC89);
PON_REF(0x0014231D, &LouieLayerGroup::ForwardEvent_0014231D);
PON_REF(0x00141ACE, &LouieLayerGroup::Update_00141ACE);
PON_REF(0x00144028, &LouieLayerGroup::Serialise);
PON_REF(0x001480CB, &LouieViewport::Refresh_001480CB);
PON_REF(0x001480AD, static_cast<s32 (LouieTextSource::*)(SUString*, s32)>(&LouieTextSource::LoadFile));

// ---- this file's globals ----------------------------------------------------------------------
PON_DATA(0x0030F8E8) s32 g_louieLoadCount = 0;            // files loaded so far (each file's load index)
PON_DATA(0x0030F8EC) s32 g_louie_0030F8EC = 0;            // cleared when a file starts loading
PON_DATA(0x0030F8F0) LouieViewport* g_louieViewport = NULL;   // created by the first load
extern LouieHookList g_louieHooks;                        // 0x0030F8F4
PON_REF(0x0030F8F4, &g_louieHooks);
extern LouieTextSource g_louieTextSource;                 // 0x0030F914
PON_REF(0x0030F914, &g_louieTextSource);
extern LouieFontSource g_louieFonts;                      // 0x0030F93C
PON_REF(0x0030F93C, &g_louieFonts);
extern LouieNameList g_louieOverlays;                     // 0x0030F960: "ActiveOverlays"
PON_REF(0x0030F960, &g_louieOverlays);

// ---- template instances: declarations ------------------------------------------------------------
// SUList (SU/SUList.h layout). Message, variable and hook lists of this file; the bodies
// below differ from SUList.h's where the code differs (block initialisation is an
// out-of-line function here, node arrays have constructors, another header path).
template <> SUList<LouieMessage>::~SUList();
template <> void SUList<LouieMessage>::Clear();
template <> void SUList<LouieMessage>::AllocNodes(Node** out, s32 count);
template <> void SUList<LouieMessage>::AddBlock(s32 count);
template <> SUList<LouieMessage>::Node* SUList<LouieMessage>::GetFreeNode();
template <> SUList<LouieMessage>::Node* SUList<LouieMessage>::Iterator::Insert();
template <> s32 SUList<LouieMessage>::GetTotalCount();
template <> SUList<LouieIntVariable>::~SUList();
template <> void SUList<LouieIntVariable>::Clear();
template <> void SUList<LouieIntVariable>::AllocNodes(Node** out, s32 count);
template <> void SUList<LouieIntVariable>::AddBlock(s32 count);
template <> SUList<LouieIntVariable>::Node* SUList<LouieIntVariable>::GetFreeNode();
template <> SUList<LouieIntVariable>::Node* SUList<LouieIntVariable>::Iterator::Insert();
template <> s32 SUList<LouieIntVariable>::GetTotalCount();
template <> SUList<LouieIntVariable>::Node* SUList<LouieIntVariable>::GetAt(u32 index);
template <> SUList<LouieFloatVariable>::~SUList();
template <> void SUList<LouieFloatVariable>::Clear();
template <> void SUList<LouieFloatVariable>::AllocNodes(Node** out, s32 count);
template <> void SUList<LouieFloatVariable>::AddBlock(s32 count);
template <> SUList<LouieFloatVariable>::Node* SUList<LouieFloatVariable>::GetFreeNode();
template <> SUList<LouieFloatVariable>::Node* SUList<LouieFloatVariable>::Iterator::Insert();
template <> s32 SUList<LouieFloatVariable>::GetTotalCount();
template <> SUList<LouieFloatVariable>::Node* SUList<LouieFloatVariable>::GetAt(u32 index);
template <> SUList<LouieStringVariable>::~SUList();
template <> void SUList<LouieStringVariable>::Clear();
template <> void SUList<LouieStringVariable>::AllocNodes(Node** out, s32 count);
template <> void SUList<LouieStringVariable>::AddBlock(s32 count);
template <> SUList<LouieStringVariable>::Node* SUList<LouieStringVariable>::GetFreeNode();
template <> SUList<LouieStringVariable>::Node* SUList<LouieStringVariable>::Iterator::Insert();
template <> s32 SUList<LouieStringVariable>::GetTotalCount();
template <> SUList<LouieHook>::~SUList();
template <> void SUList<LouieHook>::Clear();
template <> void SUList<LouieHook>::AllocNodes(Node** out, s32 count);
template <> void SUList<LouieHook>::AddBlock(s32 count);
template <> SUList<LouieHook>::Node* SUList<LouieHook>::GetFreeNode();
template <> SUList<LouieHook>::Node* SUList<LouieHook>::Iterator::Insert();
template <> s32 SUList<LouieHook>::GetTotalCount();
template <> void SUList<LouieHook>::ReleaseAll();
// Folded with other instances elsewhere.
PON_REF(0x000F6A20, &LouieIntVariableList::GetTotalCount);      // Overlays.cpp area
PON_REF(0x000F6A36, &LouieStringVariableList::GetTotalCount);   // Overlays.cpp area
PON_REF(0x000F9233, &LouieIntVariableList::GetAt);
PON_REF(0x000F9233, &LouieFloatVariableList::GetAt);
PON_REF(0x001395A1, &LouieFloatVariableList::AllocNodes);       // the int list's (identical)

// Block initialisation (`count` nodes, all free; `append` links them all; `fixed` stops
// the block from growing) and appending at the end, out of line for these lists.
void __thiscall LouieMessageList_InitBlock(LouieMessageList* list, s32 count, s32 append, s32 fixed);
void __thiscall LouieIntVariableList_InitBlock(LouieIntVariableList* list, s32 count, s32 append, s32 fixed);
void __thiscall LouieStringVariableList_InitBlock(LouieStringVariableList* list, s32 count, s32 append, s32 fixed);
void __thiscall LouieFloatVariableList_InitBlock(LouieFloatVariableList* list, s32 count, s32 append, s32 fixed);
LouieMessageList::Node* __thiscall LouieMessageList_Append(LouieMessageList* list);
LouieIntVariableList::Node* __thiscall LouieIntVariableList_Append(LouieIntVariableList* list);
LouieStringVariableList::Node* __thiscall LouieStringVariableList_Append(LouieStringVariableList* list);
LouieFloatVariableList::Node* __thiscall LouieFloatVariableList_Append(LouieFloatVariableList* list);
LouieHookList::Node* __thiscall LouieHookList_Append(LouieHookList* list);

// LouieTree (Louie/LouieTree.h).
template <> void LouieFontListTree::Clear();
template <> void LouieFontListTree::AllocNodes(Node** out, s32 count);
template <> void LouieFontListTree::AddBlock(s32 count);
template <> void LouieFontListTree::Grow(s32 count);
template <> LouieFontListTree::Node* LouieFontListTree::GetFreeNode();
template <> void LouieTextListTree::Clear();
template <> void LouieTextListTree::AllocNodes(Node** out, s32 count);
template <> void LouieTextListTree::AddBlock(s32 count);
template <> void LouieTextListTree::Grow(s32 count);
template <> LouieTextListTree::Node* LouieTextListTree::GetFreeNode();
template <> void LouieMaterialListTree::Clear();
template <> void LouieMaterialListTree::AllocNodes(Node** out, s32 count);
template <> void LouieMaterialListTree::AddBlock(s32 count);
template <> void LouieMaterialListTree::Grow(s32 count);
template <> LouieMaterialListTree::Node* LouieMaterialListTree::GetFreeNode();
template <> void LouieSymbolTree::Clear();
template <> void LouieSymbolTree::AllocNodes(Node** out, s32 count);
template <> void LouieSymbolTree::AddBlock(s32 count);
template <> void LouieSymbolTree::Grow(s32 count);
template <> LouieSymbolTree::Node* LouieSymbolTree::GetFreeNode();
template <> void LouieFontTree::Clear();
template <> void LouieTextTree::Clear();
template <> void LouieTextGroupTree::Clear();
template <> s32 LouieFontListTree::GetTotalCount();
template <> s32 LouieTextListTree::GetTotalCount();
template <> s32 LouieMaterialListTree::GetTotalCount();
template <> s32 LouieSymbolTree::GetTotalCount();
template <> s32 LouieFontTree::GetTotalCount();
template <> s32 LouieTextGroupTree::GetTotalCount();
template <> void LouieFontListTree::Insert(Node* node, s32 key);
template <> void LouieTextListTree::Insert(Node* node, s32 key);
template <> void LouieMaterialListTree::Insert(Node* node, s32 key);
template <> void LouieSymbolTree::Insert(Node* node, s32 key);
template <> LouieTextIter* LouieSymbolTree::Find(LouieTextIter* result, s32 key);
PON_REF(0x000A8DC3, &LouieFontListTree::GetTotalCount);   // folded for every tree
PON_REF(0x000A8DC3, &LouieTextListTree::GetTotalCount);
PON_REF(0x000A8DC3, &LouieMaterialListTree::GetTotalCount);
PON_REF(0x000A8DC3, &LouieSymbolTree::GetTotalCount);
PON_REF(0x000A8DC3, &LouieFontTree::GetTotalCount);
PON_REF(0x000A8DC3, &LouieTextGroupTree::GetTotalCount);
PON_REF(0x0014769E, &LouieFontListTree::Insert);          // folded for every int-keyed tree
PON_REF(0x0014769E, &LouieTextListTree::Insert);
PON_REF(0x0014769E, &LouieMaterialListTree::Insert);
PON_REF(0x0014769E, &LouieSymbolTree::Insert);
PON_REF(0x000F7E2F, &LouieSymbolTree::Find);

// SU_LinkList (SU/SU_LinkList.h).
template <> SULinkNode<LouieLayerGroup>::~SULinkNode();
template <> LouieSceneList::Node* LouieSceneList::NewNode(Node* prev, Node* next, const char* name);
template <> LouieLayerGroup* LouieSceneList::AddTail(const char* name);
template <> void LouieSceneList::Clear();
template <> LouieNameList::Node* LouieNameList::NewNode(Node* prev, Node* next, const char* name);
template <> LouieNameList::Node* LouieNameList::AddTailRef(char* const& value, const char* name);
template <> void LouieNameList::Clear();
PON_REF(0x0014A9F7, &LouieNameList::Clear);

// ---- test fixtures ------------------------------------------------------------------------------
// `this` = 0x4F000100. Trees hold the nodes 0x4E000000 (key 3, the root) and 0x4E100000 (key 9,
// its right child); a node's payload starts at +0x14. The iterator (Begin 0x0013C5D0, Next
// 0x0013FFAC, SUTreeNode::Next 0x00117848) runs for real.
// "symbols": m_symbols (+0x22C, root +0x234); a symbol's m_20 at node +0x34, m_id at +0x7C.
// PON_FIXTURE iter: execute=0x0013C5D0,0x0013FFAC,0x00117848
// PON_FIXTURE nodes: poke=0x4E000000:0 poke=0x4E000004:0x4E100000 poke=0x4E000008:0 poke=0x4E000010:3
// PON_FIXTURE nodes: poke=0x4E100000:0 poke=0x4E100004:0 poke=0x4E100008:0x4E000000 poke=0x4E100010:9
// PON_FIXTURE symbols: use=iter,nodes poke=0x4F000334:{0x4E000000|0x4E000000|0}
// PON_FIXTURE symbols: poke=0x4E000034:{0|1|1} poke=0x4E100034:{1|0|2} poke=0x4E00007C:{3|5} poke=0x4E10007C:{9|4}
// "fonttree": the shared font tree 0x0030F93C (root 0x0030F944).
// PON_FIXTURE fonttree: use=iter,nodes poke=0x0030F944:{0x4E000000|0x4E000000|0}
// "fontlist": the font, text and material lists (+0x11C / +0x13C / +0x15C; roots +8) share
// the nodes; an element's path at node +0x1C, m_fontId / m_18 at +0x2C.
// PON_FIXTURE fontlist: use=iter,nodes poke=0x4F000224:{0x4E000000|0x4E000000|0}
// PON_FIXTURE fontlist: poke=0x4F000244:{0x4E000000|0x4E000000|0} poke=0x4F000264:{0x4E000000|0x4E000000|0}
// "groups": the text source 0x0030F914 (root 0x0030F91C); a group's m_fontId at node +0x18,
// m_fontFile +0x1C, m_id +0x48.
// PON_FIXTURE groups: use=iter,nodes poke=0x0030F91C:{0x4E000000|0x4E000000|0}
// PON_FIXTURE groups: poke=0x4E000048:{3|1|9} poke=0x4E100048:{9|4|3}

// ---- template instance bodies used here ----------------------------------------------------------
// MSVC's "vector deleting destructor" of a node type (`delete[]` passes 3: the count is in
// the word before the array).
__forceinline void* LouieVectorDeletingDtor(void* nodes, u32 flags, u32 size, SUVectorDtor dtor) {
    if (flags & 2) {
        s32* cookie = (s32*)nodes - 1;
        SU_EhVectorDestructorIterator(nodes, size, *cookie, dtor);
        if (flags & 1)
            operator delete(cookie);
        return cookie;
    }
    dtor(nodes);
    if (flags & 1)
        operator delete(nodes);
    return nodes;
}

template <class T>
__forceinline void LouieListAllocBody(SUList<T>* list, SUListNode<T>** out, s32 count, SUVectorCtor ctor, SUVectorDtor dtor) {
    typedef SUListNode<T> Node;
    s32* block = (s32*)operator new(count * sizeof(Node) + 4, LOUIE_SULIST_FILE, 111);
    Node* nodes;
    if (block == NULL) {
        nodes = NULL;
    } else {
        *block = count;
        nodes = (Node*)(block + 1);
        SU_EhVectorConstructorIterator(nodes, sizeof(Node), count, ctor, dtor);
    }
    *out = nodes;
    for (s32 i = 0; i < count; i++) {
        if (i == count - 1)
            nodes[i].m_next = NULL;
        else
            nodes[i].m_next = &nodes[i + 1];
        if (i == 0)
            nodes[i].m_prev = NULL;
        else
            nodes[i].m_prev = &nodes[i - 1];
    }
    list->m_capacity += count;
}

template <class T>
__forceinline void LouieListDestroyBody(SUList<T>* list, void* (__thiscall* vdd)(SUListNode<T>*, u32)) {
    if (list->m_pool != NULL)
        vdd(list->m_pool, 3);
    if (list->m_nextBlock != NULL)
        delete list->m_nextBlock;
}

template <class T>
__forceinline void LouieListClearBody(SUList<T>* list, void* (__thiscall* vdd)(SUListNode<T>*, u32)) {
    if (list->m_pool != NULL)
        vdd(list->m_pool, 3);
    if (list->m_nextBlock != NULL)
        delete list->m_nextBlock;
    list->m_pool = NULL;
    list->m_nextBlock = NULL;
    list->m_capacity = 0;
    list->m_head = NULL;
    list->m_count = 0;
    list->m_free = NULL;
    list->m_tail = NULL;
    list->m_canGrow = 1;
}

template <class T>
__forceinline void LouieListInitBlockBody(SUList<T>* list, s32 count, s32 append, s32 fixed,
                                   SUListNode<T>* (__thiscall* appendNode)(SUList<T>*)) {
    if (count != 0) {
        list->AllocNodes(&list->m_pool, count);
        list->m_free = list->m_pool;
        list->m_canGrow = fixed == 0;
        if (append != 0) {
            for (; count > 0; count--)
                appendNode(list);
        }
    }
}

template <class T>
__forceinline void LouieListAddBlockBody(SUList<T>* list, s32 count,
                                  void (__thiscall* initBlock)(SUList<T>*, s32, s32, s32)) {
    if (list->m_pool == NULL) {
        initBlock(list, count, 0, 0);
    } else if (list->m_nextBlock != NULL) {
        list->m_nextBlock->m_canGrow = 1;
        list->m_nextBlock->AddBlock(count);
    } else {
        SUList<T>* block = new (LOUIE_SULIST_FILE, 0x25A) SUList<T>;
        list->m_nextBlock = block;
        initBlock(block, count, 0, 1);
        list->m_nextBlock->m_canGrow = list->m_canGrow;
    }
}

// Appends at the iterator one past the tail (the tail's next: NULL).
template <class T>
__forceinline SUListNode<T>* LouieListAppendBody(SUList<T>* list) {
    typename SUList<T>::Iterator it(list);
    it.m_node = list->m_tail != NULL ? list->m_tail->m_next : NULL;
    return it.Insert();
}

template <class T>
__forceinline void LouieTreeClearNodesBody(LouieTree<T>* tree, void* (__thiscall* vdd)(LouieTreeNode<T>*, u32)) {
    if (tree->m_pool != NULL)
        vdd(tree->m_pool, 3);
    LouieTree<T>* next = tree->m_next;
    if (next != NULL) {
        next->Clear();
        operator delete(next);
    }
    tree->m_pool = NULL;
    tree->m_next = NULL;
    tree->m_capacity = 0;
    tree->m_count = 0;
    tree->m_free = NULL;
    tree->m_root = NULL;
    tree->m_canGrow = 1;
}

// ---- node constructors / destructors and vector deleting destructors ------------------------------
void __thiscall LouieNode_DestructName(void* node);                   // 0x00139344
void __thiscall LouieStringVariableNode_Destruct(void* node);         // 0x0013933F
void __thiscall LouieResourceNode_Destruct(void* node);               // 0x00139479
void __thiscall LouieTextNode_Destruct_001394F9(void* node);          // 0x001394F9
void __thiscall LouieTextGroupNode_Destruct_0013B67D(void* node);     // 0x0013B67D
void __thiscall LouieFontNode_Destruct(void* node);                   // 0x00138C0E
void __thiscall LouieSymbolNode_Destruct(void* node);                 // 0x00138C5A
void* __thiscall LouieMessageNode_VectorDeletingDtor(LouieMessageList::Node* nodes, u32 flags);          // 0x00139C56
void* __thiscall LouieIntVariableNode_VectorDeletingDtor(LouieIntVariableList::Node* nodes, u32 flags);  // 0x001392F4
void* __thiscall LouieStringVariableNode_VectorDeletingDtor(LouieStringVariableList::Node* nodes, u32 flags);   // 0x00139CEC
void* __thiscall LouieHookNode_VectorDeletingDtor(LouieHookList::Node* nodes, u32 flags);                // 0x00139CA1
void* __thiscall LouieResourceNode_VectorDeletingDtor(LouieTreeNode<LouieFontListElement>* nodes, u32 flags);  // 0x0013A04F
void* __thiscall LouieMaterialNode_VectorDeletingDtor(LouieTreeNode<LouieMaterialListElement>* nodes, u32 flags);  // 0x0013A09A
void* __thiscall LouieSymbolNode_VectorDeletingDtor(LouieTreeNode<LouieLayerGroup>* nodes, u32 flags);   // 0x001394AB
void* __thiscall LouieFontNode_VectorDeletingDtor(LouieTreeNode<LouieFont>* nodes, u32 flags);           // 0x001392A6
void* __thiscall LouieTextNode_VectorDeletingDtor(LouieTreeNode<LouieText>* nodes, u32 flags);           // 0x0013A0E5
void* __thiscall LouieTextGroupNode_VectorDeletingDtor(LouieTreeNode<LouieTextGroup>* nodes, u32 flags); // 0x0013BAC5
// The text and material list nodes share the font list nodes' code (identical).
void* __thiscall LouieTextListNode_VectorDeletingDtor(LouieTreeNode<LouieTextListElement>* nodes, u32 flags);
PON_REF(0x0013A04F, &LouieTextListNode_VectorDeletingDtor);
// The float list's nodes are the int list's (identical code).
void* __thiscall LouieFloatVariableNode_VectorDeletingDtor(LouieFloatVariableList::Node* nodes, u32 flags);
PON_REF(0x001392F4, &LouieFloatVariableNode_VectorDeletingDtor);
void* __thiscall LouieIntVariableNode_Construct(void* node);          // 0x00138CA5 (also the float list's)
void __thiscall LouieTextGroup_Destruct(LouieTextGroup* group);       // 0x0013B2E0

// ---- SUList<LouieMessage> / <LouieHook> / <LouieFloatVariable>: counts, release ---------------------
// "blocks": three chained blocks with counts (this 0x4F000100 -> 0x40300000 -> 0x40310000).
// PON_FIXTURE blocks: poke=0x4F000110:{0|3|-1} poke=0x4F000118:{0|0x40300000} poke=0x40300010:{2|7} poke=0x40300018:{0|0x40310000}
// PON_FIXTURE blocks: poke=0x40310010:{5|1} poke=0x40310018:0
// PON_TEST: conv=thiscall ret=int use=blocks
template <> PON_FUNC(0x00138B20) s32 LouieMessageList::GetTotalCount() {
    return GetTotalCountBody();
}

// The out-of-line destructors of the font and text list trees (EH unwind code of the
// constructor calls them): ~LouieTree is Clear.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00138B36) void __thiscall LouieFontListTree_Destroy(LouieFontListTree* tree) {
    tree->Clear();
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00138B3B) void __thiscall LouieTextListTree_Destroy(LouieTextListTree* tree) {
    tree->Clear();
}

// The material list tree's (m_materialList, +0x15C): only EH unwind code calls
// it (0x00214AE2, 0x00214BEB), so Ghidra never made it a function.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00138B40) void __thiscall LouieMaterialListTree_Destroy(LouieMaterialListTree* tree) {
    tree->Clear();
}

// Only the tail goes back to the free list (SUList.h). Folded with SX3Player's goal list
// (same node size), which calls it too.
// PON_TEST: conv=thiscall ret=void poke=0x4F00010C:{0|0x40300000} poke=0x4F000114:{0|0x40400000}
template <> PON_FUNC(0x00138B45) void LouieHookList::ReleaseAll() {
    ReleaseAllBody();
}

// PON_TEST: conv=thiscall ret=int use=blocks
template <> PON_FUNC(0x00138B66) s32 LouieHookList::GetTotalCount() {
    return GetTotalCountBody();
}

// PON_TEST: conv=thiscall ret=int use=blocks
template <> PON_FUNC(0x00138B7C) s32 LouieFloatVariableList::GetTotalCount() {
    return GetTotalCountBody();
}

// The symbol tree's out-of-line destructor (LouieFile::m_symbols, +0x22C): only
// EH unwind code calls it (0x00214B28, 0x00214C31), so Ghidra never made it a function.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00138B92) void __thiscall LouieSymbolTree_Destroy(LouieSymbolTree* tree) {
    tree->Clear();
}

// ---- variable objects -------------------------------------------------------------------------
// One body for the int, string and float kinds (identical code, folded).
// PON_TEST: conv=thiscall args=ptr ret=int stub=0x001175C5:{0|4|0x1F}
template <> PON_FUNC(0x00138B97) s32 LouieIntVariable::Serialise(sfSerialiser* s) {
    s->BeginBlock("Begin Variable Object");
    s->Serialise(&m_id, "VariableObjID:\t");
    s32 length = m_name.Str()->GetLength() + 1;
    s->Serialise(&length, "NameLength:\t");
    s->Serialise(m_name.Str()->GetBuffer(length), length, "Name:\t\t");
    LouieFile_DebugHook_00023ECD(this);
    s->EndBlock("End Variable Object");
    return 1;
}
template <> s32 LouieFloatVariable::Serialise(sfSerialiser* s);
PON_REF(0x00138B97, &LouieFloatVariable::Serialise);
s32 __thiscall LouieStringVariable_Serialise(LouieStringVariable* v, sfSerialiser* s);
PON_REF(0x00138B97, &LouieStringVariable_Serialise);

// The shared font tree's node destructor (LouieFont at +0x14).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00138C0E) void __thiscall LouieFontNode_Destruct(void* node) {
    ((LouieTreeNode<LouieFont>*)node)->m_data.~LouieFont();
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00138C16) LouieStringVariable::~LouieStringVariable() {
}

// The symbol tree's node constructor / destructor (LouieLayerGroup at +0x14).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00138C4B) void* __thiscall LouieSymbolNode_Construct(void* node) {
    new (&((LouieTreeNode<LouieLayerGroup>*)node)->m_data) LouieLayerGroup;
    return node;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00138C5A) void __thiscall LouieSymbolNode_Destruct(void* node) {
    ((LouieTreeNode<LouieLayerGroup>*)node)->m_data.~LouieLayerGroup();
}

// "free": the block chain this -> 0x40300000 -> 0x40310000 with or without free nodes;
// AddBlock is stubbed.
// PON_FIXTURE free: poke=0x4F000114:{0|0x40500000} poke=0x4F000118:{0|0x40300000} poke=0x4F00011C:{0|1}
// PON_FIXTURE free: poke=0x40300014:{0|0x40600000} poke=0x40300018:{0|0x40310000} poke=0x4030001C:{0|1}
// PON_FIXTURE free: poke=0x40310014:{0|0x40700000} poke=0x40310018:0 poke=0x4031001C:{1|0}
// PON_TEST: conv=thiscall ret=ptr use=free out=0x0013AF20:ecx@0x14:{0x4E0000C0}
template <> PON_FUNC(0x00138C62) LouieHookList::Node* LouieHookList::GetFreeNode() {
    return GetFreeNodeBody();
}

// The int (and float) variable node constructor.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00138CA5) void* __thiscall LouieIntVariableNode_Construct(void* node) {
    new (&((LouieIntVariableList::Node*)node)->m_data) LouieIntVariable;
    return node;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00138CB5) LouieStringVariable::LouieStringVariable() {
    m_id = -1;
}

// The index-th node of a name list (NULL out of range).
// PON_TEST: conv=thiscall args={0|1|2|3|-1} ret=ptr poke=0x4F000100:0x40300000 poke=0x4F000108:{0|1|3}
// PON_TEST: poke=0x40300000:0x40310000 poke=0x40310000:0x40320000
PON_FUNC(0x00138CEA) LouieNameList::Node* __thiscall LouieNameList_GetAt(LouieNameList* list, s32 index) {
    if (index < list->m_count && index >= 0) {
        LouieNameList::Node* node = list->m_head;
        for (; index != 0; index--)
            node = node->m_next;
        return node;
    }
    return NULL;
}

// ---- the file: resource paths ---------------------------------------------------------------
// The element's path, or (`plain` = 0: the first font / text of a file) the overlay text of
// the current level ("common\Louie\Text\<language>\B<beat>_<part>\OverlayText<extension>",
// written into the element's path); a test level (no subtitle file) gets beat 15 part 2.
// PON_TEST: conv=thiscall args=ptr,{0|1|1|2} ret=ptr stub=0x0014487A:{0|1} out=0x0014487A:0:{3|0xF} out=0x0014487A:1:{1|2}
// PON_TEST: stub=0x0013890E:{0x40500000} poke=0x40500000:0x40600000 poke=0x40600000:{0x2E747874|0x00747874|0x632E6261}
PON_FUNC(0x00138D07) SUString* LouieFile::GetResourceFilePath(CLouieResourceElement* element, s32 plain) {
    if (plain != 0)
        return element->GetPath();
    s32 beat = -1;
    s32 part = -1;
    if (!LouieManager_GetSubtitleFile(&beat, &part)) {
        RimTrace("LouieFile::GetResourceFilePath -- Test level detected.  Using default beat1 text.\n");
        beat = 0xF;
        part = 2;
    }
    const char* language = Louie_GetLanguageName(g_language_002EF59C);
    SUString* path = element->GetPath();
    char* extension = strrchr(path->m_str, '.');
    if (extension != NULL)
        path->Format("common\\Louie\\Text\\%s\\B%d_%d\\OverlayText%s", language, beat, part, extension);
    return path;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr poke=0x4F000108:{0|5} stub=0x00046D5B:{0x40500000}
template <> PON_FUNC(0x00138D97) LouieNameList::Node* LouieNameList::NewNode(Node* prev, Node* next, const char* name) {
    return NewNodeBody(prev, next, name);
}

// The scene list's node destructor (LouieLayerGroup at +8).
// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x00138DC2) SULinkNode<LouieLayerGroup>::~SULinkNode() {
}

// ---- the file: state ------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00138DCA) void LouieFile::Reset() {
    m_1FC = 0.0f;
    m_1F8 = 0.0f;
    m_1F4 = 0.0f;
    m_minY = 0.0f;
    m_minX = 0.0f;
    m_pendingGroup = NULL;
    m_group = NULL;
    m_1E4 = 0;
    m_backgroundColor = 0x7F3F14;
    m_version = 0x1C;
    m_lastSymbolSuffix = 1;
    m_width = 0x280;
    m_height = 0x1E0;
    m_200 = 0;
    m_flags = 0;
    m_hasDirections = 0;
    m_1E8 = 0;
    m_owner = this;
    m_maxY = 1.0f;
    m_maxX = 1.0f;
    for (s32 i = 0; i < 25; i++)
        m_buttonMap[i] = -1;
    memset(m_movies, 0, sizeof(m_movies));
    memset(m_oldMovies, 0, sizeof(m_oldMovies));
    m_pairs.m_count = 0;
    m_linkedFile = NULL;
    m_218 = 0;
}

// Maps the "input..." messages to buttons (up / down / left / right also to the d-pad;
// select and cancel follow the controller configuration); notes whether the map changed
// and whether all four directions were given.
// CompareNoCase is stubbed (nonzero mostly: the later names are reached too).
// PON_FIXTURE messages: poke=0x4F0001DC:0x40500000 poke=0x40500004:{7|0x10007} poke=0x4050000C:0x40510000
// PON_FIXTURE messages: poke=0x40510004:{9|3} poke=0x4051000C:{0x40520000|0} poke=0x40520004:{11|5}
// PON_FIXTURE messages: poke=0x4052000C:{0x40530000|0} poke=0x40530004:12 poke=0x4053000C:0
// PON_TEST: conv=thiscall ret=void use=messages seeds=256 poke=0x002FBE10:{0|0x40600000} poke=0x40600028:{1|9} poke=0x4060002C:{2|7}
// PON_TEST: stub=0x001177C0:{1|1|1|1|1|0} poke=0x4F00038C:{0xFFFFFFFF|0x00070007}
PON_FUNC(0x00138EBA) void LouieFile::ApplyInputMessages() {
    s16 saved[25];
    memcpy(saved, m_buttonMap, sizeof(saved));
    s32 directions = 0;
    LouieMessageList::Node* node = m_messages.m_head;
    while (node != NULL) {
        SUString* name = node->m_data.m_name.Str();
        if (name->CompareNoCase("inputup") == 0) {
            m_buttonMap[16] = (s16)node->m_data.m_id;
            m_buttonMap[2] = (s16)node->m_data.m_id;
            directions++;
        } else if (name->CompareNoCase("inputdown") == 0) {
            m_buttonMap[18] = (s16)node->m_data.m_id;
            m_buttonMap[4] = (s16)node->m_data.m_id;
            directions++;
        } else if (name->CompareNoCase("inputleft") == 0) {
            m_buttonMap[19] = (s16)node->m_data.m_id;
            m_buttonMap[5] = (s16)node->m_data.m_id;
            directions++;
        } else if (name->CompareNoCase("inputright") == 0) {
            m_buttonMap[17] = (s16)node->m_data.m_id;
            m_buttonMap[3] = (s16)node->m_data.m_id;
            directions++;
        } else if (name->CompareNoCase("inputdpadup") == 0) {
            m_buttonMap[2] = (s16)node->m_data.m_id;
        } else if (name->CompareNoCase("inputdpaddown") == 0) {
            m_buttonMap[4] = (s16)node->m_data.m_id;
        } else if (name->CompareNoCase("inputdpadleft") == 0) {
            m_buttonMap[5] = (s16)node->m_data.m_id;
        } else if (name->CompareNoCase("inputdpadright") == 0) {
            m_buttonMap[3] = (s16)node->m_data.m_id;
        } else if (name->CompareNoCase("inputselect") == 0 || name->CompareNoCase("inputrbdown") == 0) {
            s32 button = g_louieControllerConfig_002FBE10 != NULL ? g_louieControllerConfig_002FBE10->m_button0 : 8;
            m_buttonMap[button] = (s16)node->m_data.m_id;
        } else if (name->CompareNoCase("inputcancel") == 0) {
            s32 button = g_louieControllerConfig_002FBE10 != NULL ? g_louieControllerConfig_002FBE10->m_button1 : 6;
            m_buttonMap[button] = (s16)node->m_data.m_id;
        } else if (name->CompareNoCase("inputstart") == 0) {
            m_buttonMap[1] = (s16)node->m_data.m_id;
        } else if (name->CompareNoCase("inputl1") == 0) {
            m_buttonMap[10] = (s16)node->m_data.m_id;
        } else if (name->CompareNoCase("inputr1") == 0) {
            m_buttonMap[13] = (s16)node->m_data.m_id;
        }
        node = node->m_next;
    }
    if (memcmp(saved, m_buttonMap, sizeof(saved)) != 0)
        m_inputMapped = 1;
    m_hasDirections = directions == 4;
}

// ---- texture libraries and overlays ----------------------------------------------------------
// Loads a file's texture library (from the path after its first backslash when `strip`).
// PON_TEST: args=ptr,ptr,int,{0|1|0x101} ret=void poke=0x0030FDE8:0x40600000 stub=0x0016B321:{0x40700000}
// PON_TEST: poke=0x40000100:0x40300000 poke=0x40300000:{0x5C6E6F6D|0x00616263|0x5C5C6261} poke=0x40300004:{0x0063625C|0x00000062|0x00000061}
// PON_TEST: execute=0x001385D4,0x001FA1D0,0x001FB120
PON_FUNC(0x0013910A) void Louie_LoadMaterials(SUString* path, LouieMaterialLib** out, s32 index, s32 strip) {
    char stripped[0x104];
    char name[0x200];
    Louie_StripToFirstBackslash(path, stripped);
    strcpy(name, (u8)strip ? stripped : path->m_str);
    Louie_MakeMaterialPath_000A8E35(name, 2, 4, 0x1C, 0);
    *out = g_louieResourceManager_0030FDE8->LoadMaterials_0016B321(name, strip, 0);
}

// The index of an available overlay by name (case-insensitive), -1 if unknown.
// PON_TEST: args=str:abc|ABC|x|q ret=int poke=0x0030F960:{0x40300000|0}
// PON_TEST: poke=0x40300000:0x40310000 poke=0x40300008:0x40500000 poke=0x40500000:{0x00636261|0x00007A79}
// PON_TEST: poke=0x40310000:0 poke=0x40310008:0x40510000 poke=0x40510000:{0x00000078|0x00434241}
PON_FUNC(0x0013917B) s32 Louie_FindAvailableOverlay(const char* name) {
    LouieNameList::Node* node = g_louieOverlays.m_head;
    s32 index = -1;
    while (node != NULL) {
        LouieNameList::Node* cur = node;
        node = node->m_next;
        index++;
        if (_stricmp(name, cur->m_data) == 0)
            return index;
    }
    return -1;
}

// PON_TEST: args={0|1|5} ret=ptr stub=0x00138CEA:{0x40300000|0}
PON_FUNC(0x001391AD) const char* Louie_GetAvailableOverlay(s32 index) {
    LouieNameList::Node* node = LouieNameList_GetAt(&g_louieOverlays, index);
    return node != NULL ? node->m_data : NULL;
}

// The file itself (its own layer group), a scene by id, or the current group for -1.
// PON_TEST: conv=thiscall args={-1|7|3|5|9} ret=ptr poke=0x4F00016C:{7|4} poke=0x4F000374:{0x40300000|0}
// PON_TEST: poke=0x40300000:0x40310000 poke=0x40300070:{3|9} poke=0x40310000:0 poke=0x40310070:{5|3}
PON_FUNC(0x001391C7) LouieLayerGroup* LouieFile::FindLayerGroup(s32 id) {
    if (id == -1)
        return m_currentGroup;
    if (id == m_id)
        return this;
    LouieSceneList::Node* node = m_scenes.m_head;
    while (node != NULL) {
        LouieSceneList::Node* cur = node;
        node = node->m_next;
        if (cur->m_data.m_id == id)
            return &cur->m_data;
    }
    return NULL;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001391FF) LouieFontListElement::LouieFontListElement() {
}

// Frees every name, then empties the list (the static overlay list's destructor).
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0x40300000|0} poke=0x40300000:0x40310000 poke=0x40300008:{0x40500000|0}
// PON_TEST: poke=0x40310000:0 poke=0x40310008:{0|0x40510000}
PON_FUNC(0x00139211) void __thiscall LouieNameList_DeleteAll(LouieNameList* list) {
    LouieNameList::Node* node = list->m_head;
    while (node != NULL) {
        LouieNameList::Node* cur = node;
        node = node->m_next;
        if (cur->m_data != NULL)
            operator delete(cur->m_data);
    }
    list->Clear();
}

// PON_TEST: conv=thiscall args={0|3|0x40|-2} ret=void stub=0x00046D5B:{0x40600000|0}
PON_FUNC(0x00139238) void LouieActorMaterialMap::Reset(s32 capacity) {
    LouiePairArray_Free_0016A70A(this);
    if (capacity > 0) {
        LouiePair* data = (LouiePair*)operator new(capacity * 8, "z:\\m3\\code\\su\\sumath\\..\\SU_CommonFunctions.h", 0x175);
        if (data != NULL)
            VectorConstructorIterator_00011087(data, 8, capacity, (void*)&LouiePair_Ctor_00138AB1);
        else
            data = NULL;
        m_data = data;
    }
    m_count = 0;
    m_capacity = capacity;
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{1|2}
PON_FUNC(0x001392A6) void* __thiscall LouieFontNode_VectorDeletingDtor(LouieTreeNode<LouieFont>* nodes, u32 flags) {
    return LouieVectorDeletingDtor(nodes, flags, sizeof(*nodes), LouieFontNode_Destruct);
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{1|2}
PON_FUNC(0x001392F4) void* __thiscall LouieIntVariableNode_VectorDeletingDtor(LouieIntVariableList::Node* nodes, u32 flags) {
    return LouieVectorDeletingDtor(nodes, flags, sizeof(*nodes), LouieNode_DestructName);
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0013933F) void __thiscall LouieStringVariableNode_Destruct(void* node) {
    ((LouieStringVariableList::Node*)node)->m_data.~LouieStringVariable();
}

// The node destructor of every node type that starts with an SUString.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00139344) void __thiscall LouieNode_DestructName(void* node) {
    ((LouieFileString*)node)->~LouieFileString();
}

// PON_TEST: conv=thiscall args=ptr,{1|2|3} ret=void stub=0x00046D5B:{0x4E000000|0x4E000000|0}
template <> PON_FUNC(0x00139349) void LouieSymbolTree::AllocNodes(Node** out, s32 count) {
    LouieTreeAllocBody(this, out, count, (SUVectorCtor)LouieSymbolNode_Construct, LouieSymbolNode_Destruct);
}

// "insert": the iterator (this) {node, list 0x40300000}; the list's tail / head; the new
// node 0x40500000 (stubbed GetFreeNode).
// PON_FIXTURE insert: poke=0x4F000100:{0|0x40600000} poke=0x4F000104:0x40300000
// PON_FIXTURE insert: poke=0x40300008:{0|0x40600000|0x40700000} poke=0x4030000C:{0|0x40700000}
// PON_TEST: conv=thiscall ret=ptr use=insert poke=0x40600014:{0|0x40800000} stub=0x00138C62:{0x40500000}
template <> PON_FUNC(0x001393FA) LouieHookList::Node* LouieHookList::Iterator::Insert() {
    return InsertBody();
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013946A) void* __thiscall LouieFontListNode_Construct(void* node) {
    new (&((LouieTreeNode<LouieFontListElement>*)node)->m_data) LouieFontListElement;
    return node;
}

// The font / text / material list node destructor (the element's path).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00139479) void __thiscall LouieResourceNode_Destruct(void* node) {
    ((LouieFileString*)&((LouieTreeNode<LouieFontListElement>*)node)->m_data.m_path)->~LouieFileString();
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00139481) void* __thiscall LouieTextListNode_Construct(void* node) {
    new (&((LouieTreeNode<LouieTextListElement>*)node)->m_data) LouieTextListElement;
    return node;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00139490) void* __thiscall LouieMaterialListNode_Construct(void* node) {
    new (&((LouieTreeNode<LouieMaterialListElement>*)node)->m_data) LouieMaterialListElement;
    return node;
}

// The message and hook node constructor (the name).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013949F) void* __thiscall LouieNode_ConstructName(void* node) {
    new (node) LouieFileString;
    return node;
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{1|2}
PON_FUNC(0x001394AB) void* __thiscall LouieSymbolNode_VectorDeletingDtor(LouieTreeNode<LouieLayerGroup>* nodes, u32 flags) {
    return LouieVectorDeletingDtor(nodes, flags, sizeof(*nodes), LouieSymbolNode_Destruct);
}

// The text source's text node destructor (LouieTextSource.cpp's texts).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001394F9) void __thiscall LouieTextNode_Destruct_001394F9(void* node) {
    ((LouieFileString*)&((LouieTreeNode<LouieText>*)node)->m_data.m_text)->~LouieFileString();
}

// PON_TEST: conv=thiscall args=ptr,{1|2|3} ret=void stub=0x00046D5B:{0x4E000000|0x4E000000|0}
template <> PON_FUNC(0x00139501) void LouieMessageList::AllocNodes(Node** out, s32 count) {
    LouieListAllocBody(this, out, count, (SUVectorCtor)LouieNode_ConstructName, LouieNode_DestructName);
}

// Also the float list's (identical).
// PON_TEST: conv=thiscall args=ptr,{1|2|3} ret=void stub=0x00046D5B:{0x4E000000|0x4E000000|0}
template <> PON_FUNC(0x001395A1) void LouieIntVariableList::AllocNodes(Node** out, s32 count) {
    LouieListAllocBody(this, out, count, (SUVectorCtor)LouieIntVariableNode_Construct, LouieNode_DestructName);
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00139643) void* __thiscall LouieStringVariableNode_Construct(void* node) {
    new (&((LouieStringVariableList::Node*)node)->m_data) LouieStringVariable;
    return node;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr poke=0x4F000104:{0|0x40300000} stub=0x00138D97:{0x40500000}
template <> PON_FUNC(0x0013964F) LouieNameList::Node* LouieNameList::AddTailRef(char* const& value, const char* name) {
    return AddTailRefBody(value, name);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr poke=0x4F000108:{0|5} stub=0x00046D5B:{0x40500000|0}
template <> PON_FUNC(0x0013967D) LouieSceneList::Node* LouieSceneList::NewNode(Node* prev, Node* next, const char* name) {
    return NewNodeBody(prev, next, name);
}

// PON_TEST: conv=thiscall args={0|3} ret=ptr stub=0x000F9233:{0x40300000}
PON_FUNC(0x001396D9) s32* LouieFile::GetHookValue(s32 index) {
    return &m_intVars.GetAt(index)->m_data.m_value;
}

// PON_TEST: conv=thiscall args={0|3} ret=ptr stub=0x000F9233:{0x40300000}
PON_FUNC(0x001396EE) f32* LouieFile::GetFloatHookValue(s32 index) {
    return &m_floatVars.GetAt(index)->m_data.m_value;
}

// Loads the texture library of the file at `path` (index from the running load count; the
// system heap is used for level 0x13 loadpoint 2).
// PON_TEST: args=ptr,ptr,ptr ret=void poke=0x0030F8E8:{0|4} poke=0x002EEC54:0x40600000 poke=0x40600120:{0x13|0x13|2}
// PON_TEST: poke=0x40600124:{2|1|2}
PON_FUNC(0x00139703) void Louie_LoadMaterialsForPath(const char* path, LouieMaterialLib** out, s32* index) {
    if (g_gamePointers->level == 0x13 && g_gamePointers->loadpoint == 2)
        SXAlloc_SetThreadHeap(0, 1);
    LouieFileString name;
    *name.Str() = path;
    *index = g_louieLoadCount;
    g_louieLoadCount++;
    Louie_LoadMaterials(name.Str(), out, *index, 0);
    if (g_gamePointers->level == 0x13 && g_gamePointers->loadpoint == 2)
        SXAlloc_SetThreadHeap(-1, 1);
}

// Every shared font remaps its button icons (controller configuration changed).
// PON_TEST: ret=void use=fonttree
PON_FUNC(0x001397A5) void Louie_RemapFontIcons() {
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &g_louieFonts.m_fonts;
    it.Begin();
    while (it.m_node != NULL) {
        ((LouieTreeNode<LouieFont>*)it.m_node)->m_data.RemapButtonIcons();
        it.Next(0);
    }
}

// The out-of-line SU_LinkList constructor (folded for every element type).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001397DC) void* __thiscall LouieLinkList_Construct(LouieNameList* list) {
    list->m_count = 0;
    list->m_0C = 0;
    list->m_tail = NULL;
    list->m_head = NULL;
    return list;
}

// Two passes (first, then second) over the symbols, the scenes and the file's own group.
// PON_TEST: conv=thiscall ret=void use=symbols poke=0x4F000374:{0x40300000|0} poke=0x40300000:{0x40310000|0} poke=0x40310000:0
PON_FUNC(0x001397EC) void LouieFile::PrepareGroups() {
    for (s32 pass = 0; pass < 2; pass++) {
        LouieTextIter it;
        it.m_node = NULL;
        it.m_tree = &m_symbols;
        it.Begin();
        while (it.m_node != NULL) {
            ((LouieSymbolTree::Node*)it.m_node)->m_data.Prepare_00143E9F(pass == 0);
            it.Next(0);
        }
        LouieSceneList::Node* node = m_scenes.m_head;
        while (node != NULL) {
            LouieSceneList::Node* cur = node;
            node = node->m_next;
            cur->m_data.Prepare_00143E9F(pass == 0);
        }
        Prepare_00143E9F(pass == 0);
    }
}

// The id of the font list element whose path matches (0 if none).
// PON_TEST: conv=thiscall args=ptr ret=int use=fontlist stub=0x001177C0:{1|0|1}
PON_FUNC(0x0013987B) s32 LouieFile::FindFontId(SUString* path) {
    s32 found = 0;
    const char* name = path->GetBuffer(0);
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_fonts;
    LouieFontListElement* element = NULL;
    it.Begin();
    while (it.m_node != NULL) {
        element = &((LouieFontListTree::Node*)it.m_node)->m_data;
        if (element->GetPath()->CompareNoCase(name) == 0) {
            found = 1;
            break;
        }
        it.Next(0);
    }
    return found ? element->m_fontId : 0;
}

// PON_TEST: conv=thiscall args=int ret=void use=symbols poke=0x4F000374:{0x40300000|0} poke=0x40300000:{0x40310000|0} poke=0x40310000:0
PON_FUNC(0x001398EC) void LouieFile::Restart(s32 a1) {
    Restart_00142D7D(a1);
    LouieSceneList::Node* node = m_scenes.m_head;
    while (node != NULL) {
        LouieSceneList::Node* cur = node;
        node = node->m_next;
        cur->m_data.Start_00142A4C();
    }
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_symbols;
    it.Begin();
    while (it.m_node != NULL) {
        ((LouieSymbolTree::Node*)it.m_node)->m_data.Restart_00142D7D(a1);
        it.Next(0);
    }
    m_group = this;
    m_currentGroup = this;
}

// PON_TEST: conv=thiscall ret=void use=symbols poke=0x4F000388:{0|0x40700000}
PON_FUNC(0x00139960) void LouieFile::ClearSymbolStates() {
    if (m_group != NULL)
        m_group->m_20 = 0;
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_symbols;
    it.Begin();
    while (it.m_node != NULL) {
        ((LouieSymbolTree::Node*)it.m_node)->m_data.m_20 = 0;
        it.Next(0);
    }
}

// PON_TEST: conv=thiscall ret=void use=symbols poke=0x4F000374:{0x40300000|0} poke=0x40300000:{0x40310000|0} poke=0x40310000:0
// PON_TEST: poke=0x0030F8F0:{0|0x40700000}
PON_FUNC(0x001399A2) void LouieFile::StopGroups() {
    Stop_0014241A();
    LouieSceneList::Node* node = m_scenes.m_head;
    while (node != NULL) {
        LouieSceneList::Node* cur = node;
        node = node->m_next;
        cur->m_data.Stop_0014241A();
    }
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_symbols;
    it.Begin();
    while (it.m_node != NULL) {
        ((LouieSymbolTree::Node*)it.m_node)->m_data.Stop_0014241A();
        it.Next(0);
    }
    if (g_louieViewport != NULL)
        g_louieViewport->Refresh_001480CB();
}

// The current group gets the event; so does every active symbol, the first linked one
// that takes it through the group.
// PON_TEST: conv=thiscall args=int,int ret=void use=symbols poke=0x4F000388:{0x40700000|0x40700000|0}
// PON_TEST: stub=0x0013FC89:{0|1|1} stub=0x0014231D:{0|1}
PON_FUNC(0x00139A0F) void LouieFile::SendEvent(s32 event, s32 a2) {
    if (m_group == NULL)
        return;
    m_group->SendEvent_00140A52(event, a2);
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_symbols;
    u8 handled = 0;
    it.Begin();
    while (it.m_node != NULL) {
        LouieLayerGroup* symbol = &((LouieSymbolTree::Node*)it.m_node)->m_data;
        if (symbol->m_20 != 0) {
            if (!handled && m_group->IsLinked_0013FC89(symbol))
                handled = m_group->ForwardEvent_0014231D(event, symbol);
            symbol->SendEvent_00140A52(event, a2);
        }
        it.Next(0);
    }
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00139A9A) LouieActorMaterialMap::LouieActorMaterialMap() : LouiePairArray(100) {
}

// Note: Reset() also runs when writing, so a written map is the freshly reset one.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void poke=0x40100134:{0x1B|0x1C|0x1C} stub=0x00118196:{0|1} stub=0x0011818F:{1|0}
// PON_TEST: out=0x001184D9:0:{2|1|0} poke=0x4F000100:0x40600000 poke=0x4F000108:{0|1}
PON_FUNC(0x00139AA8) void LouieActorMaterialMap::Serialise(sfSerialiser* s, sfFileHeader* header) {
    if (header->m_version <= 0x1B)
        return;
    s->BeginBlock("Begin ActorIDToLMT Map");
    s32 count = m_count;
    s->Serialise(&count, "Num Map Entries:\t");
    Reset(count);
    s32 actor = -1;
    s32 crc = -1;
    for (s32 i = 0; i < count; i++) {
        if (s->IsWriting()) {
            actor = m_data[i].m_key;
            crc = m_data[i].m_value;
        }
        s->Serialise(&actor, "Actor ID:\t");
        s->Serialise(&crc, "Material CRC:\t");
        if (s->IsReading()) {
            m_data[m_count].m_key = actor;
            m_data[m_count].m_value = crc;
            m_count++;
        }
    }
    s->EndBlock("End ActorIDToLMT Map");
}

// The shared font tree's Clear (LouieFont nodes).
// PON_TEST: conv=thiscall ret=void use=treeclear
template <> PON_FUNC(0x00139B73) void LouieFontTree::Clear() {
    LouieTreeClearNodesBody(this, LouieFontNode_VectorDeletingDtor);
}

// The payload of a tree's index-th node in order (node + 0x14; the folded helper of the
// shared trees).
// PON_TEST: conv=thiscall args={0|1|2|5} ret=ptr use=fonttree
PON_FUNC(0x00139BB8) void* __thiscall LouieTree_GetPayloadAt(void* tree, u32 index) {
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = tree;
    it.Begin();
    for (; index != 0; index--)
        it.Next(0);
    return (u8*)it.m_node + 0x14;
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F00010C:{0|0x40300000} poke=0x40300018:{0|0x40400000} stub=0x001393FA:{0x40500000}
// PON_TEST: deref=0x001393FA:ecx:8
PON_FUNC(0x00139BEC) LouieHookList::Node* __thiscall LouieHookList_Append(LouieHookList* list) {
    return LouieListAppendBody(list);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40300000} poke=0x4F000118:{0|0x40400000}
// PON_TEST: poke=0x40400000:{0|0x40500000} poke=0x40400018:0
template <> PON_FUNC(0x00139C0E) LouieIntVariableList::~SUList() {
    LouieListDestroyBody(this, LouieIntVariableNode_VectorDeletingDtor);
}

// PON_TEST: conv=thiscall args={0|2} ret=void
template <> PON_FUNC(0x00139C35) void LouieSymbolTree::AddBlock(s32 count) {
    LouieTreeAddBlockBody(this, count);
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{1|2}
PON_FUNC(0x00139C56) void* __thiscall LouieMessageNode_VectorDeletingDtor(LouieMessageList::Node* nodes, u32 flags) {
    return LouieVectorDeletingDtor(nodes, flags, sizeof(*nodes), LouieNode_DestructName);
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{1|2}
PON_FUNC(0x00139CA1) void* __thiscall LouieHookNode_VectorDeletingDtor(LouieHookList::Node* nodes, u32 flags) {
    return LouieVectorDeletingDtor(nodes, flags, sizeof(*nodes), LouieNode_DestructName);
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{1|2}
PON_FUNC(0x00139CEC) void* __thiscall LouieStringVariableNode_VectorDeletingDtor(LouieStringVariableList::Node* nodes, u32 flags) {
    return LouieVectorDeletingDtor(nodes, flags, sizeof(*nodes), LouieStringVariableNode_Destruct);
}

// PON_TEST: conv=thiscall args=ptr,{1|2|3} ret=void stub=0x00046D5B:{0x4E000000|0x4E000000|0}
template <> PON_FUNC(0x00139D37) void LouieFontListTree::AllocNodes(Node** out, s32 count) {
    LouieTreeAllocBody(this, out, count, (SUVectorCtor)LouieFontListNode_Construct, LouieResourceNode_Destruct);
}

// PON_TEST: conv=thiscall args=ptr,{1|2|3} ret=void stub=0x00046D5B:{0x4E000000|0x4E000000|0}
template <> PON_FUNC(0x00139DDB) void LouieTextListTree::AllocNodes(Node** out, s32 count) {
    LouieTreeAllocBody(this, out, count, (SUVectorCtor)LouieTextListNode_Construct, LouieResourceNode_Destruct);
}

// PON_TEST: conv=thiscall args=ptr,{1|2|3} ret=void stub=0x00046D5B:{0x4E000000|0x4E000000|0}
template <> PON_FUNC(0x00139E7F) void LouieMaterialListTree::AllocNodes(Node** out, s32 count) {
    LouieTreeAllocBody(this, out, count, (SUVectorCtor)LouieMaterialListNode_Construct, LouieResourceNode_Destruct);
}

// PON_TEST: conv=thiscall args=ptr,{1|2|3} ret=void stub=0x00046D5B:{0x4E000000|0x4E000000|0}
template <> PON_FUNC(0x00139F22) void LouieHookList::AllocNodes(Node** out, s32 count) {
    LouieListAllocBody(this, out, count, (SUVectorCtor)LouieNode_ConstructName, LouieNode_DestructName);
}

// PON_TEST: conv=thiscall ret=void use=listclear
template <> PON_FUNC(0x00139FC2) void LouieIntVariableList::Clear() {
    LouieListClearBody(this, LouieIntVariableNode_VectorDeletingDtor);
}

// PON_TEST: conv=thiscall ret=void use=treeclear
template <> PON_FUNC(0x0013A00A) void LouieSymbolTree::Clear() {
    LouieTreeClearNodesBody(this, LouieSymbolNode_VectorDeletingDtor);
}

// The font and text list nodes (identical code).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{1|2}
PON_FUNC(0x0013A04F) void* __thiscall LouieResourceNode_VectorDeletingDtor(LouieTreeNode<LouieFontListElement>* nodes, u32 flags) {
    return LouieVectorDeletingDtor(nodes, flags, sizeof(*nodes), LouieResourceNode_Destruct);
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{1|2}
PON_FUNC(0x0013A09A) void* __thiscall LouieMaterialNode_VectorDeletingDtor(LouieTreeNode<LouieMaterialListElement>* nodes, u32 flags) {
    return LouieVectorDeletingDtor(nodes, flags, sizeof(*nodes), LouieResourceNode_Destruct);
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{1|2}
PON_FUNC(0x0013A0E5) void* __thiscall LouieTextNode_VectorDeletingDtor(LouieTreeNode<LouieText>* nodes, u32 flags) {
    return LouieVectorDeletingDtor(nodes, flags, sizeof(*nodes), LouieTextNode_Destruct_001394F9);
}

// PON_TEST: conv=thiscall args=ptr,{1|2|3} ret=void stub=0x00046D5B:{0x4E000000|0x4E000000|0}
template <> PON_FUNC(0x0013A130) void LouieStringVariableList::AllocNodes(Node** out, s32 count) {
    LouieListAllocBody(this, out, count, (SUVectorCtor)LouieStringVariableNode_Construct, LouieStringVariableNode_Destruct);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:{0|0x40300000} stub=0x0013967D:{0x40500000}
template <> PON_FUNC(0x0013A1D2) LouieLayerGroup* LouieSceneList::AddTail(const char* name) {
    return AddTailBody(name);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0x40300000|0} poke=0x40300000:{0x40310000|0} poke=0x40310000:0
template <> PON_FUNC(0x0013A1FA) void LouieSceneList::Clear() {
    ClearBody();
}

// Reads the names of the available overlays (the read buffer is not freed). A non-zero
// second argument hangs (an endless loop).
// PON_TEST: args=ptr,{0|0|0|0|0|0|0|1} ret=void poke=0x002EFB04:0x7C100000 stub=0x7C100000:{0x40600000}
// PON_TEST: poke=0x002EB708:0x40300000 stub=0x001572E0:{0x100}
// PON_TEST: poke=0x0030F968:{0|2} out=0x001184D9:0:{2|0|3} stub=0x00046D5B:{0x40800000|0x40810000}
// PON_TEST: deref=0x0013964F:0:4
PON_FUNC(0x0013A22A) void Louie_LoadAvailableOverlays(const char* name, s32 a2) {
    if (a2 != 0) {
        for (;;) {
        }
    }
    u32 size = File_GetSize_001572E0(name, true);
    void* data = g_pfnMemAlign(0x40, size, "louie_available_overlays");
    CSingleton<CDiskManFront>::getInstance()->requestRead(8, name, 0, 0, data, size, 0, NULL, NULL, 0, NULL, TRUE, 1);
    u32 block[5];
    sfFileDataBlock_Construct_00117B53(block);
    sfFileDataBlock_Open_00117BB0(block, (u8*)data, size, g_sfOpenModeRead_002A0B30);
    sfSerialiser s((sfFileBase*)block, 0, 1);
    sfFileHeader header;
    header.Serialise(&s);
    s.BeginBlock("Begin Available Overlays Data");
    s32 count = g_louieOverlays.m_count;
    s.Serialise(&count, "NumAvailOverlays:\t");
    for (s32 i = 0; i < count; i++) {
        s32 length;
        s.Serialise(&length, "FileNameLength:\t");
        char* str = (char*)operator new(length, LOUIEFILE_FILE, 0x5AB);
        s.Serialise(str, length, "FileName:\t");
        g_louieOverlays.AddTailRef(str, "ActiveOverlays");
    }
    s.EndBlock("End Available Overlays Data");
}

// ---- resolving resources against the shared tables -----------------------------------------
// The first fonts take the ids of the shared fonts loaded so far (by position); the rest are
// loaded (localised paths for all but the first).
// PON_TEST: conv=thiscall ret=void use=fontlist stub=0x000A8DC3:{0|1|5} stub=0x00139BB8:{0x40700000}
// PON_TEST: stub=0x00138D07:{0x40800000} stub=0x0013D0DA:{3|7} out=0x0013D0DA:3:{0x40900000}
PON_FUNC(0x0013A379) void LouieFile::ResolveFonts() {
    s32 shared = g_louieFonts.m_fonts.GetTotalCount();
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_fonts;
    it.Begin();
    for (s32 i = 0; it.m_node != NULL; i++) {
        LouieFontListElement* element = &((LouieFontListTree::Node*)it.m_node)->m_data;
        if (i < shared) {
            element->m_fontId = ((LouieFont*)LouieTree_GetPayloadAt(&g_louieFonts, i))->m_id;
        } else {
            LouieFont* font;
            element->m_fontId = g_louieFonts.LoadFile(GetResourceFilePath(element, i > 0), 0, -1, &font);
            font->BuildMaterialMap();
        }
        it.Next(0);
    }
}

// The text group `group` of the text source gets the id of the font its font file names.
// PON_TEST: conv=thiscall args={3|9|4} ret=void use=groups stub=0x000A8DC3:{0|2} stub=0x0013987B:{6}
PON_FUNC(0x0013A40C) void LouieFile::ResolveTextFont(s32 group) {
    if (g_louieTextSource.m_groups.GetTotalCount() <= 0)
        return;
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &g_louieTextSource.m_groups;
    it.Begin();
    LouieTextGroupTree::Node* node;
    while ((node = (LouieTextGroupTree::Node*)it.m_node) != NULL) {
        if (node->m_data.m_id == group) {
            node->m_data.m_fontId = FindFontId(&node->m_data.m_fontFile);
            return;
        }
        it.Next(0);
    }
}

// PON_TEST: conv=thiscall args=int ret=ptr stub=0x000F7E2F:this out=0x000F7E2F:0:{0x40300000|0}
PON_FUNC(0x0013A465) LouieLayerGroup* LouieFile::FindSymbol(s32 key) {
    LouieTextIter result;
    m_symbols.Find(&result, key);
    return result.m_node != NULL ? &((LouieSymbolTree::Node*)result.m_node)->m_data : NULL;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000388:{0|0x40700000}
PON_FUNC(0x0013A48E) void LouieFile::Tick() {
    ApplyPendingGroup();
    if (m_group != NULL) {
        ClearSymbolStates();
        m_group->Update_00141ACE();
    }
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000310:{0|1|2|-1}
PON_FUNC(0x0013A4B5) void LouieFile::Idle() {
    if (++m_210 == 2)
        StopGroups();
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=void poke=0x40100134:{0x11|0x12|0x1C} stub=0x00118196:{1|0}
// PON_TEST: out=0x001184D9:0:{2|0|1} poke=0x4F000374:0x40300000 poke=0x40300000:{0x40310000|0} stub=0x0013A1D2:{0x40500000|0x40510000}
PON_FUNC(0x0013A4C8) void LouieFile::SerialiseScenes(sfSerialiser* s, sfFileHeader* header) {
    if (header->m_version <= 0x11)
        return;
    s->BeginBlock("Begin Scenes Data");
    s32 count = m_scenes.m_count;
    s->Serialise(&count, "NumScenes:\t");
    s32 i = 0;
    LouieSceneList::Node* node = m_scenes.m_head;
    if (count > 0) {
        do {
            LouieLayerGroup* group;
            if (s->IsWriting()) {
                group = &node->m_data;
                node = node->m_next;
            } else {
                group = m_scenes.AddTail("LouieLayerGroup");
                group->m_owner = this;
                group->m_type = 2;
            }
            group->Serialise(s, header);
            i++;
        } while (i < count);
    }
    s->EndBlock("End Scenes Data");
}

// A pressed button sends its mapped message; modal / paused files (and level 0x13
// loadpoints 1 and 2) swallow the pad input.
// PON_TEST: conv=thiscall args={0|3|24} ret=void poke=0x4F00038C:{0xFFFF0005|0x0007FFFF} poke=0x4F000392:{0x0003FFFF|9}
// PON_TEST: poke=0x4F0003BC:{0xFFFF0004|2} poke=0x4F00035C:{0|2|0x40|0x101} poke=0x002EEC54:0x40600000
// PON_TEST: poke=0x40600120:{0x13|0x13|0x13|5} poke=0x40600124:{2|1|3}
PON_FUNC(0x0013A56F) void LouieFile::OnButton(s32 button) {
    s16* message = &m_buttonMap[button];
    if (*message == -1)
        return;
    if ((m_flags & 0x42) != 0 || (g_gamePointers->level == 0x13 && g_gamePointers->loadpoint == 2) ||
        (g_gamePointers->level == 0x13 && g_gamePointers->loadpoint == 1))
        SX2Game_ClearPadInput();
    SendEvent(*message, 0);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40300000} poke=0x4F000118:{0|0x40400000}
// PON_TEST: poke=0x40400000:{0|0x40500000} poke=0x40400018:0
template <> PON_FUNC(0x0013A5CA) LouieMessageList::~SUList() {
    LouieListDestroyBody(this, LouieMessageNode_VectorDeletingDtor);
}

// PON_TEST: conv=thiscall args={0|2} ret=void
template <> PON_FUNC(0x0013A5F1) void LouieFontListTree::AddBlock(s32 count) {
    LouieTreeAddBlockBody(this, count);
}

// PON_TEST: conv=thiscall args={0|2} ret=void
template <> PON_FUNC(0x0013A612) void LouieTextListTree::AddBlock(s32 count) {
    LouieTreeAddBlockBody(this, count);
}

// PON_TEST: conv=thiscall args={0|2} ret=void
template <> PON_FUNC(0x0013A633) void LouieMaterialListTree::AddBlock(s32 count) {
    LouieTreeAddBlockBody(this, count);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40300000} poke=0x4F000118:{0|0x40400000}
// PON_TEST: poke=0x40400000:{0|0x40500000} poke=0x40400018:0
template <> PON_FUNC(0x0013A654) LouieHookList::~SUList() {
    LouieListDestroyBody(this, LouieHookNode_VectorDeletingDtor);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40300000} poke=0x4F000118:{0|0x40400000}
// PON_TEST: poke=0x40400000:{0|0x40500000} poke=0x40400018:0
template <> PON_FUNC(0x0013A67B) LouieStringVariableList::~SUList() {
    LouieListDestroyBody(this, LouieStringVariableNode_VectorDeletingDtor);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40300000} poke=0x4F000118:{0|0x40400000}
// PON_TEST: poke=0x40400000:{0|0x40500000} poke=0x40400018:0
template <> PON_FUNC(0x0013A6A2) LouieFloatVariableList::~SUList() {
    LouieListDestroyBody(this, LouieFloatVariableNode_VectorDeletingDtor);
}

// "listclear" / "treeclear": a pool and a chained block / overflow tree, or none.
// PON_FIXTURE listclear: poke=0x4F000100:{0|0x40300000} poke=0x4F000118:{0|0x40400000}
// PON_FIXTURE treeclear: poke=0x4F000100:{0|0x40300000} poke=0x4F000114:{0|0x40400000}
// PON_FIXTURE treeclear: poke=0x40400000:{0|0x40500000} poke=0x40400014:0
// PON_TEST: conv=thiscall ret=void use=listclear
template <> PON_FUNC(0x0013A6C9) void LouieMessageList::Clear() {
    LouieListClearBody(this, LouieMessageNode_VectorDeletingDtor);
}

// PON_TEST: conv=thiscall ret=void use=treeclear
template <> PON_FUNC(0x0013A711) void LouieFontListTree::Clear() {
    LouieTreeClearNodesBody(this, LouieResourceNode_VectorDeletingDtor);
}

// PON_TEST: conv=thiscall ret=void use=treeclear
template <> PON_FUNC(0x0013A756) void LouieTextListTree::Clear() {
    LouieTreeClearNodesBody(this, LouieTextListNode_VectorDeletingDtor);
}

// PON_TEST: conv=thiscall ret=void use=treeclear
template <> PON_FUNC(0x0013A79B) void LouieMaterialListTree::Clear() {
    LouieTreeClearNodesBody(this, LouieMaterialNode_VectorDeletingDtor);
}

// PON_TEST: conv=thiscall ret=void use=listclear
template <> PON_FUNC(0x0013A7E0) void LouieHookList::Clear() {
    LouieListClearBody(this, LouieHookNode_VectorDeletingDtor);
}

// PON_TEST: conv=thiscall ret=void use=listclear
template <> PON_FUNC(0x0013A828) void LouieStringVariableList::Clear() {
    LouieListClearBody(this, LouieStringVariableNode_VectorDeletingDtor);
}

// PON_TEST: conv=thiscall ret=void use=listclear
template <> PON_FUNC(0x0013A870) void LouieFloatVariableList::Clear() {
    LouieListClearBody(this, LouieFloatVariableNode_VectorDeletingDtor);
}

// The text source's text tree (LouieTextSource.cpp's instance).
// PON_TEST: conv=thiscall ret=void use=treeclear
template <> PON_FUNC(0x0013A8B8) void LouieTextTree::Clear() {
    LouieTreeClearNodesBody(this, LouieTextNode_VectorDeletingDtor);
}

// PON_TEST: conv=thiscall args={4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000114:{0|0x4E100000}
// PON_TEST: poke=0x4E100000:{0|0x4E300000} poke=0x4E100014:0 stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x0013A8FD) void LouieSymbolTree::Grow(s32 count) {
    LouieTreeGrowBody(this, count);
}

// PON_TEST: conv=thiscall args={4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000118:{0|0x4E100000}
// PON_TEST: poke=0x4F00011C:{0|1} poke=0x4E100000:{0|0x4E300000} poke=0x4E100018:0 stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x0013A991) void LouieIntVariableList::AddBlock(s32 count) {
    LouieListAddBlockBody(this, count, LouieIntVariableList_InitBlock);
}

// The static font tree's and scene list's out-of-line destructors.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0013AA2C) void __thiscall LouieFontTree_Destroy(LouieFontTree* tree) {
    tree->Clear();
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0013AA31) void __thiscall LouieSceneList_Destroy(LouieSceneList* list) {
    list->Clear();
}

// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F00035C:{0|1|0x41} stub=0x0003A84C:{0|1|0|0|1}
PON_FUNC(0x0013AA36) void LouieFile::HandleInput(LouiePadView* pad) {
    if (m_flags & 1) {
        for (s32 i = 0; i < 25; i++) {
            if (pad->IsPressed(i))
                OnButton(i);
        }
    }
}

// The first texts take the ids of the text source's groups loaded so far (by position);
// the rest are loaded into it (localised paths for all but the first) and get their fonts.
// PON_TEST: conv=thiscall ret=void use=fontlist stub=0x000A8DC3:{0|1|5} stub=0x00139BB8:{0x40700000}
// PON_TEST: stub=0x00138D07:{0x40800000} stub=0x001480AD:{3|7}
PON_FUNC(0x0013AA66) void LouieFile::ResolveTexts() {
    s32 shared = g_louieTextSource.m_groups.GetTotalCount();
    LouieTextIter it;
    it.m_node = NULL;
    s32 i = 0;
    it.m_tree = &m_texts;
    it.Begin();
    while (it.m_node != NULL) {
        LouieTextListElement* element = &((LouieTextListTree::Node*)it.m_node)->m_data;
        if (i < shared) {
            element->m_18 = ((LouieTextGroup*)LouieTree_GetPayloadAt(&g_louieTextSource, i))->m_id;
        } else {
            s32 id = g_louieTextSource.LoadFile(GetResourceFilePath(element, i > 0), 0);
            element->m_18 = id;
            ResolveTextFont(id);
        }
        i++;
        it.Next(0);
    }
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0013AAF4) void LouieFile::ResolveResources() {
    ResolveFonts();
    ResolveTexts();
}

// Reads the shared hooks (the read buffer is not freed). A non-zero second argument hangs.
// PON_TEST: args=ptr,{0|0|0|0|0|0|0|1} ret=void poke=0x002EFB04:0x7C100000 stub=0x7C100000:{0x40600000}
// PON_TEST: poke=0x002EB708:0x40300000 stub=0x001572E0:{0x100}
// PON_TEST: out=0x001184D9:0:{2|0|3} stub=0x00138B66:{0|2} stub=0x00139BEC:{0x40800000|0x40810000}
PON_FUNC(0x0013AB04) void Louie_LoadHooks(const char* name, s32 a2) {
    if (a2 != 0) {
        for (;;) {
        }
    }
    u32 size = File_GetSize_001572E0(name, true);
    void* data = g_pfnMemAlign(0x40, size, "louie_hooks");
    CSingleton<CDiskManFront>::getInstance()->requestRead(8, name, 0, 0, data, size, 0, NULL, NULL, 0, NULL, TRUE, 1);
    u32 block[5];
    sfFileDataBlock_Construct_00117B53(block);
    sfFileDataBlock_Open_00117BB0(block, (u8*)data, size, g_sfOpenModeRead_002A0B30);
    sfSerialiser s((sfFileBase*)block, 0, 1);
    sfFileHeader header;
    header.Serialise(&s);
    s.BeginBlock("Begin Hook Data");
    s32 count = g_louieHooks.GetTotalCount();
    s.Serialise(&count, "NumHooks:\t");
    if (count != 0) {
        g_louieHooks.AllocNodes(&g_louieHooks.m_pool, count);
        g_louieHooks.m_free = g_louieHooks.m_pool;
        g_louieHooks.m_canGrow = 0;
    }
    for (s32 i = 0; i < count; i++)
        LouieHookList_Append(&g_louieHooks)->m_data.Serialise(&s);
    s.EndBlock("End Hook Data");
}

// PON_TEST: conv=thiscall ret=ptr use=treefree out=0x0013A8FD:ecx@0x10:{0x4E0000C0}
template <> PON_FUNC(0x0013AC40) LouieSymbolTree::Node* LouieSymbolTree::GetFreeNode() {
    return LouieTreeGetFreeNodeBody(this);
}

// PON_TEST: conv=thiscall args={4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000114:{0|0x4E100000}
// PON_TEST: poke=0x4E100000:{0|0x4E300000} poke=0x4E100014:0 stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x0013AC86) void LouieFontListTree::Grow(s32 count) {
    LouieTreeGrowBody(this, count);
}

// PON_TEST: conv=thiscall args={4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000114:{0|0x4E100000}
// PON_TEST: poke=0x4E100000:{0|0x4E300000} poke=0x4E100014:0 stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x0013AD1A) void LouieTextListTree::Grow(s32 count) {
    LouieTreeGrowBody(this, count);
}

// PON_TEST: conv=thiscall args={4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000114:{0|0x4E100000}
// PON_TEST: poke=0x4E100000:{0|0x4E300000} poke=0x4E100014:0 stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x0013ADAE) void LouieMaterialListTree::Grow(s32 count) {
    LouieTreeGrowBody(this, count);
}

// PON_TEST: conv=thiscall ret=ptr use=free out=0x0013A991:ecx@0x14:{0x4E0000C0}
template <> PON_FUNC(0x0013AE42) LouieIntVariableList::Node* LouieIntVariableList::GetFreeNode() {
    return GetFreeNodeBody();
}

// PON_TEST: conv=thiscall args={4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000118:{0|0x4E100000}
// PON_TEST: poke=0x4F00011C:{0|1} poke=0x4E100000:{0|0x4E300000} poke=0x4E100018:0 stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x0013AE85) void LouieMessageList::AddBlock(s32 count) {
    LouieListAddBlockBody(this, count, LouieMessageList_InitBlock);
}

// The hook list's AddBlock initialises its blocks inline (as SUList.h's body).
// PON_TEST: conv=thiscall args={0|4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000118:{0|0x4E100000}
// PON_TEST: poke=0x4F00011C:{0|1} poke=0x4E100000:{0|0x4E300000} poke=0x4E100018:0 stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x0013AF20) void LouieHookList::AddBlock(s32 count) {
    if (m_pool == NULL) {
        if (count != 0) {
            AllocNodes(&m_pool, count);
            m_free = m_pool;
            m_canGrow = 1;
        }
    } else if (m_nextBlock != NULL) {
        m_nextBlock->m_canGrow = 1;
        m_nextBlock->AddBlock(count);
    } else {
        LouieHookList* block = new (LOUIE_SULIST_FILE, 0x25A) LouieHookList;
        m_nextBlock = block;
        if (count != 0) {
            block->AllocNodes(&block->m_pool, count);
            block->m_free = block->m_pool;
            block->m_canGrow = 0;
        }
        m_nextBlock->m_canGrow = m_canGrow;
    }
}

// PON_TEST: conv=thiscall args={4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000118:{0|0x4E100000}
// PON_TEST: poke=0x4F00011C:{0|1} poke=0x4E100000:{0|0x4E300000} poke=0x4E100018:0 stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x0013AFDA) void LouieStringVariableList::AddBlock(s32 count) {
    LouieListAddBlockBody(this, count, LouieStringVariableList_InitBlock);
}

// PON_TEST: conv=thiscall args={4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000118:{0|0x4E100000}
// PON_TEST: poke=0x4F00011C:{0|1} poke=0x4E100000:{0|0x4E300000} poke=0x4E100018:0 stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x0013B075) void LouieFloatVariableList::AddBlock(s32 count) {
    LouieListAddBlockBody(this, count, LouieFloatVariableList_InitBlock);
}

// ---- construction / destruction --------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013B110) LouieFile::LouieFile()
    : m_currentGroup(NULL), m_materials(NULL), m_inputMapped(0), m_fileId(-1), m_fileSubId(-1), m_210(0),
      m_loadIndex(-1) {
    Reset();
}

// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000304:{0|1}
PON_FUNC(0x0013B255) void LouieFile::Update(LouiePadView* pad) {
    if (m_inputMapped != 0)
        HandleInput(pad);
}

// Loads "common\Louie\Hooks.hok_28" once (when there are no hooks yet; `a1` = 0).
// PON_TEST: args={0|1} ret=void stub=0x00138B66:{0|2|-1}
PON_FUNC(0x0013B266) void Louie_InitHooks(s32 a1) {
    if (a1 != 0)
        return;
    if (g_louieHooks.GetTotalCount() > 0)
        return;
    g_louieHooks.ReleaseAll();
    LouieFileString path;
    path.Str()->Format("%sHooks.hok_%d", g_louieRootDir_002D7F64, 0x1C);
    Louie_LoadHooks(path.Str()->GetBuffer(0), 0);
}

// The text source's group destructor (the texts, the font file, the language name).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0013B2E0) void __thiscall LouieTextGroup_Destruct(LouieTextGroup* group) {
    group->m_texts.Clear();
    ((LouieFileString*)&group->m_fontFile)->~LouieFileString();
    ((LouieFileString*)&group->m_langName)->~LouieFileString();
}

// "treefree": the overflow chain this -> 0x4E100000 -> 0x4E200000 (Grow stubbed).
// PON_FIXTURE treefree: poke=0x4F000110:{0|0x4E000000} poke=0x4F000114:{0|0x4E100000} poke=0x4F000118:{0|1}
// PON_FIXTURE treefree: poke=0x4E100010:{0|0x4E000040} poke=0x4E100014:{0|0x4E200000} poke=0x4E100018:{0|1}
// PON_FIXTURE treefree: poke=0x4E200010:{0|0x4E000080} poke=0x4E200014:0 poke=0x4E200018:{0|1}
// PON_TEST: conv=thiscall ret=ptr use=treefree out=0x0013AC86:ecx@0x10:{0x4E0000C0}
template <> PON_FUNC(0x0013B324) LouieFontListTree::Node* LouieFontListTree::GetFreeNode() {
    return LouieTreeGetFreeNodeBody(this);
}

// PON_TEST: conv=thiscall ret=ptr use=treefree out=0x0013AD1A:ecx@0x10:{0x4E0000C0}
template <> PON_FUNC(0x0013B36A) LouieTextListTree::Node* LouieTextListTree::GetFreeNode() {
    return LouieTreeGetFreeNodeBody(this);
}

// PON_TEST: conv=thiscall ret=ptr use=treefree out=0x0013ADAE:ecx@0x10:{0x4E0000C0}
template <> PON_FUNC(0x0013B3B0) LouieMaterialListTree::Node* LouieMaterialListTree::GetFreeNode() {
    return LouieTreeGetFreeNodeBody(this);
}

// PON_TEST: conv=thiscall ret=ptr use=insert poke=0x40600010:{0|0x40800000} stub=0x0013AE42:{0x40500000}
template <> PON_FUNC(0x0013B3F6) LouieIntVariableList::Node* LouieIntVariableList::Iterator::Insert() {
    return InsertBody();
}

// PON_TEST: conv=thiscall ret=ptr use=free out=0x0013AE85:ecx@0x14:{0x4E0000C0}
template <> PON_FUNC(0x0013B466) LouieMessageList::Node* LouieMessageList::GetFreeNode() {
    return GetFreeNodeBody();
}

// PON_TEST: conv=thiscall ret=ptr use=free out=0x0013AFDA:ecx@0x14:{0x4E0000C0}
template <> PON_FUNC(0x0013B4A9) LouieStringVariableList::Node* LouieStringVariableList::GetFreeNode() {
    return GetFreeNodeBody();
}

// PON_TEST: conv=thiscall ret=ptr use=free out=0x0013B075:ecx@0x14:{0x4E0000C0}
template <> PON_FUNC(0x0013B4EC) LouieFloatVariableList::Node* LouieFloatVariableList::GetFreeNode() {
    return GetFreeNodeBody();
}

// Symbols ("Symbol Data", header versions > 6): read ones are allocated (from heap 0 for
// level 0x13 loadpoint 2), read and inserted by their id.
// PON_TEST: conv=thiscall args=ptr,ptr ret=int use=symbols poke=0x40100134:{6|7|8|0x1C} stub=0x0011818F:{1|0}
// PON_TEST: out=0x001184D9:0:{2|1|0} stub=0x0013F031:{0|1} stub=0x0013AC40:{0x40800000|0x40810000}
PON_FUNC(0x0013B52F) s32 LouieFile::SerialiseSymbols(sfSerialiser* s, sfFileHeader* header) {
    if (header->m_version > 6) {
        s->BeginBlock("Begin Symbol Data");
        s32 count = m_symbols.GetTotalCount();
        s->Serialise(&count, "NumSymbols:\t");
        m_symbols.AddBlock(count);
        if (header->m_version > 7)
            s->Serialise(&m_lastSymbolSuffix, "LastSymbolSuffix:\t");
        LouieTextIter it;
        it.m_node = NULL;
        it.m_tree = &m_symbols;
        it.Begin();
        for (s32 i = 0; i < count; i++) {
            if (s->IsReading()) {
                if (Louie_IsLevel13Point2_0013F031())
                    SXAlloc_SetThreadHeap(0, 1);
                LouieSymbolTree::Node* node = m_symbols.GetFreeNode();
                m_symbols.m_count++;
                SXAlloc_SetThreadHeap(-1, 1);
                LouieLayerGroup* symbol = &node->m_data;
                symbol->m_owner = this;
                symbol->m_type = 1;
                symbol->Serialise(s, header);
                m_symbols.Insert(node, symbol->m_id);
            } else {
                ((LouieSymbolTree::Node*)it.m_node)->m_data.Serialise(s, header);
            }
            it.Next(0);
        }
        s->EndBlock("End Symbol Data");
    }
    return 1;
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F00010C:{0|0x40300000} poke=0x40300010:{0|0x40400000} stub=0x0013B3F6:{0x40500000}
// PON_TEST: deref=0x0013B3F6:ecx:8
PON_FUNC(0x0013B65B) LouieIntVariableList::Node* __thiscall LouieIntVariableList_Append(LouieIntVariableList* list) {
    return LouieListAppendBody(list);
}

// The text source's group node destructor.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0013B67D) void __thiscall LouieTextGroupNode_Destruct_0013B67D(void* node) {
    LouieTextGroup_Destruct(&((LouieTreeNode<LouieTextGroup>*)node)->m_data);
}

// PON_TEST: conv=thiscall ret=ptr use=insert poke=0x4060000C:{0|0x40800000} stub=0x0013B466:{0x40500000}
template <> PON_FUNC(0x0013B685) LouieMessageList::Node* LouieMessageList::Iterator::Insert() {
    return InsertBody();
}

// PON_TEST: conv=thiscall ret=ptr use=insert poke=0x40600010:{0|0x40800000} stub=0x0013B4A9:{0x40500000}
template <> PON_FUNC(0x0013B6F5) LouieStringVariableList::Node* LouieStringVariableList::Iterator::Insert() {
    return InsertBody();
}

// PON_TEST: conv=thiscall ret=ptr use=insert poke=0x40600010:{0|0x40800000} stub=0x0013B4EC:{0x40500000}
template <> PON_FUNC(0x0013B765) LouieFloatVariableList::Node* LouieFloatVariableList::Iterator::Insert() {
    return InsertBody();
}

// PON_TEST: conv=thiscall args={0|1|3},{0|1},{0|1} ret=void stub=0x00046D5B:{0x4E000000}
// PON_TEST: stub=0x001395A1:{0}
PON_FUNC(0x0013B7D5) void __thiscall LouieIntVariableList_InitBlock(LouieIntVariableList* list, s32 count, s32 append, s32 fixed) {
    LouieListInitBlockBody(list, count, append, fixed, LouieIntVariableList_Append);
}

// The font, text and material lists ("... Data"): read elements are numbered by position
// (their serialised ID is overwritten) and inserted under that number.
template <class E>
__forceinline void LouieSerialiseResources(LouieTree<E>* tree, sfSerialiser* s, sfFileHeader* header, const char* begin,
                                    const char* countLabel, const char* end) {
    s->BeginBlock(begin);
    s32 count = tree->GetTotalCount();
    s->Serialise(&count, countLabel);
    tree->AddBlock(count);
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = tree;
    it.Begin();
    for (s32 i = 0; i < count; i++) {
        if (s->IsReading()) {
            LouieTreeNode<E>* node = tree->GetFreeNode();
            tree->m_count++;
            CLouieResourceElement* element = &node->m_data;
            element->Serialise(s, header);
            element->m_id = i;
            tree->Insert(node, i);
        } else {
            CLouieResourceElement* element = &((LouieTreeNode<E>*)it.m_node)->m_data;
            element->Serialise(s, header);
        }
        it.Next(0);
    }
    s->EndBlock(end);
}

// "resources": the stubbed count / free node; the elements (free nodes and the tree's nodes)
// have a vftable whose slot 0 is the material element's Serialise (stubbed). The trees are
// never empty here: writing more elements than a tree holds reads node 0 (as in the original,
// but the stub of a call through address 0 cannot pop its arguments).
// PON_FIXTURE resources: stub=0x0011818F:{1|0} out=0x001184D9:0:{2|1|0}
// PON_FIXTURE resources: poke=0x40800014:0x002A7CD8 poke=0x40810014:0x002A7CD8 poke=0x4E000014:0x002A7CD8
// PON_FIXTURE resources: poke=0x4E100014:0x002A7CD8 poke=0x4F000224:0x4E000000 poke=0x4F000244:0x4E000000
// PON_FIXTURE resources: poke=0x4F000264:0x4E000000
// PON_TEST: conv=thiscall args=ptr,ptr,int ret=void use=fontlist,resources stub=0x0013B3B0:{0x40800000|0x40810000}
PON_FUNC(0x0013B813) void LouieFile::SerialiseMaterials(sfSerialiser* s, sfFileHeader* header, s32) {
    LouieSerialiseResources(&m_materialList, s, header, "Begin Material Data", "NumMaterials:\t", "End Material Data");
}

// PON_TEST: conv=thiscall args=ptr,ptr,int ret=void use=fontlist,resources stub=0x0013B36A:{0x40800000|0x40810000}
PON_FUNC(0x0013B8D7) void LouieFile::SerialiseTexts(sfSerialiser* s, sfFileHeader* header, s32) {
    LouieSerialiseResources(&m_texts, s, header, "Begin Text Data", "NumText:\t", "End Text Data");
}

// PON_TEST: conv=thiscall args=ptr,ptr,int ret=void use=fontlist,resources stub=0x0013B324:{0x40800000|0x40810000}
PON_FUNC(0x0013B99B) void LouieFile::SerialiseFonts(sfSerialiser* s, sfFileHeader* header, s32) {
    LouieSerialiseResources(&m_fonts, s, header, "Begin Font Data", "NumFonts:\t", "End Font Data");
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F00010C:{0|0x40300000} poke=0x4030000C:{0|0x40400000} stub=0x0013B685:{0x40500000}
// PON_TEST: deref=0x0013B685:ecx:8
PON_FUNC(0x0013BA5F) LouieMessageList::Node* __thiscall LouieMessageList_Append(LouieMessageList* list) {
    return LouieListAppendBody(list);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F00010C:{0|0x40300000} poke=0x40300010:{0|0x40400000} stub=0x0013B6F5:{0x40500000}
// PON_TEST: deref=0x0013B6F5:ecx:8
PON_FUNC(0x0013BA81) LouieStringVariableList::Node* __thiscall LouieStringVariableList_Append(LouieStringVariableList* list) {
    return LouieListAppendBody(list);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F00010C:{0|0x40300000} poke=0x40300010:{0|0x40400000} stub=0x0013B765:{0x40500000}
// PON_TEST: deref=0x0013B765:ecx:8
PON_FUNC(0x0013BAA3) LouieFloatVariableList::Node* __thiscall LouieFloatVariableList_Append(LouieFloatVariableList* list) {
    return LouieListAppendBody(list);
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{1|2}
PON_FUNC(0x0013BAC5) void* __thiscall LouieTextGroupNode_VectorDeletingDtor(LouieTreeNode<LouieTextGroup>* nodes, u32 flags) {
    return LouieVectorDeletingDtor(nodes, flags, sizeof(*nodes), LouieTextGroupNode_Destruct_0013B67D);
}

// PON_TEST: conv=thiscall args={0|1|3},{0|1},{0|1} ret=void stub=0x00139501:{0}
PON_FUNC(0x0013BB10) void __thiscall LouieMessageList_InitBlock(LouieMessageList* list, s32 count, s32 append, s32 fixed) {
    LouieListInitBlockBody(list, count, append, fixed, LouieMessageList_Append);
}

// PON_TEST: conv=thiscall args={0|1|3},{0|1},{0|1} ret=void stub=0x0013A130:{0}
PON_FUNC(0x0013BB4E) void __thiscall LouieStringVariableList_InitBlock(LouieStringVariableList* list, s32 count, s32 append, s32 fixed) {
    LouieListInitBlockBody(list, count, append, fixed, LouieStringVariableList_Append);
}

// PON_TEST: conv=thiscall args={0|1|3},{0|1},{0|1} ret=void stub=0x001395A1:{0}
PON_FUNC(0x0013BB8C) void __thiscall LouieFloatVariableList_InitBlock(LouieFloatVariableList* list, s32 count, s32 append, s32 fixed) {
    LouieListInitBlockBody(list, count, append, fixed, LouieFloatVariableList_Append);
}

// ---- the loader -----------------------------------------------------------------------------
// Reads (or writes) a "Louie" file (version 28; newer files are refused, returning 0 and
// leaking a serialiser created here). Then the texture library (shared with file `m_fileId`
// for sub-files), the variables, scenes, symbols and the file's own timeline; reading
// resolves the fonts and texts. The first load creates the viewport; loading also reads the
// shared hooks once.
// The header version comes from the stubbed sfFileHeader::Serialise (out= through ECX); the
// serialiser's mode is read for real (IsReading / IsWriting run) so it stays the same.
// PON_TEST: conv=thiscall args=ptr,{0|1},int,int,{0|0x40400100} ret=int seeds=128
// PON_TEST: out=0x001186F6:ecx@0x34:{0x1C|0x1D|0x18|2} stub=0x00046D5B:{0x40600000|0x40680000|0} poke=0x40600000:0x002A0D30
// PON_TEST: poke=0x40680000:0x002A0D30 stub=0x00144DA7:{0x40500000} stub=0x00118922:this stub=0x0014845D:this
// When the viewport gets the serialiser's address its x (1.0f) becomes the serialiser's vptr: slot 0
// there is the serialiser's deleting destructor too (a stub must know what the callee pops).
// PON_TEST: poke=0x3F800000:0x00118906
// PON_TEST: execute=0x00118196,0x0011818F poke=0x40400104:0x40700000 poke=0x40600004:0x40700000 poke=0x40680004:0x40700000
// PON_TEST: poke=0x40700004:{0|1|0x100} stub=0x00138B20:{0|2} stub=0x000F6A20:{0|2}
// PON_TEST: stub=0x000F6A36:{0|2} stub=0x00138B7C:{0|2} stub=0x0013BA5F:{0x40800000} stub=0x0013B65B:{0x40810000}
// PON_TEST: stub=0x0013BA81:{0x40820000} stub=0x0013BAA3:{0x40830000}
// PON_TEST: poke=0x4F0001DC:{0|0x40900000} poke=0x4090000C:0 poke=0x4F000284:{0|0x40910000} poke=0x40910010:0
// PON_TEST: poke=0x4F0002A4:{0|0x40920000} poke=0x40920010:0 poke=0x4F0002C4:{0|0x40930000} poke=0x40930010:0
// PON_TEST: poke=0x4F00030C:{0|1|2} stub=0x00144028:{0|1|1} poke=0x0030F8F0:{0|0x40A00000} poke=0x4F00035C:{0|2|0x13}
PON_FUNC(0x0013BBCA) s32 LouieFile::Load(SUString* path, s32 write, s32 a3, s32, sfSerialiser* s) {
    g_louie_0030F8EC = 0;
    sfFileHeader header;
    sfFile_SXSystem file;
    sfSerialiser* ser = s;
    if (ser == NULL) {
        ser = new (LOUIEFILE_FILE, 0x5E6) sfSerialiser(path->GetBuffer(0), write, 0, 1);
        __asm__ volatile("" : "+r"(ser));   // keeps new's NULL test
    }
    *m_name.Str() = *path;
    if (ser->IsWriting()) {
        header.m_version = 0x1C;
        header.SetFileIdentifier("Louie");
    }
    header.Serialise(ser);
    m_version = header.m_version;
    if (header.m_version > 0x1C)
        return 0;
    ser->Serialise((s32*)&m_backgroundColor, "Background Color:\t");
    ser->Serialise(&m_width, "Document Width:\t");
    ser->Serialise(&m_height, "Document Height:\t");
    if (m_version < 0x19) {
        s32 fullScreen = (m_flags >> 1) & 1;
        ser->Serialise(&fullScreen, "Full Screen Overlay:\t");
        if (fullScreen != 0)
            m_flags |= 2;
    } else {
        ser->Serialise((s32*)&m_flags, "File State Flags:\t");
    }
    ser->Serialise(&m_minX, "MinX Safe:\t");
    ser->Serialise(&m_minY, "MinY Safe:\t");
    ser->Serialise(&m_maxX, "MaxX Safe:\t");
    ser->Serialise(&m_maxY, "MaxY Safe:\t");

    ser->BeginBlock("Begin Message Data");
    s32 count = m_messages.GetTotalCount();
    ser->Serialise(&count, "NumMessages:\t");
    LouieMessageList::Node* message = m_messages.m_head;
    for (s32 i = 0; i < count; i++) {
        LouieMessage* m = ser->IsReading() ? &LouieMessageList_Append(&m_messages)->m_data : &message->m_data;
        m->Serialise(ser);
        if (message != NULL)
            message = message->m_next;
    }
    if (ser->IsReading())
        ApplyInputMessages();
    ser->EndBlock("End Message Data");

    SerialiseFonts(ser, &header, a3);
    SerialiseTexts(ser, &header, a3);
    SerialiseMaterials(ser, &header, a3);
    if (m_fileSubId > 0)
        m_materials = g_louieManagerView_002EFB4C->FindFile(m_fileId, 0)->m_materials;
    else
        Louie_LoadMaterials(path, &m_materials, m_loadIndex, 1);

    ser->BeginBlock("Begin Integer Object Data");
    count = m_intVars.GetTotalCount();
    ser->Serialise(&count, "NumIntObjs:\t");
    LouieIntVariableList::Node* intVar = m_intVars.m_head;
    for (s32 i = 0; i < count; i++) {
        LouieIntVariable* v;
        if (ser->IsReading()) {
            v = &LouieIntVariableList_Append(&m_intVars)->m_data;
            v->m_value = 0;
        } else {
            v = &intVar->m_data;
        }
        v->Serialise(ser);
        if (intVar != NULL)
            intVar = intVar->m_next;
    }
    ser->EndBlock("End Integer Object Data");

    ser->BeginBlock("Begin String Object Data");
    count = m_stringVars.GetTotalCount();
    ser->Serialise(&count, "NumStrObjs:\t");
    LouieStringVariableList::Node* stringVar = m_stringVars.m_head;
    for (s32 i = 0; i < count; i++) {
        LouieStringVariable* v = ser->IsReading() ? &LouieStringVariableList_Append(&m_stringVars)->m_data
                                                  : &stringVar->m_data;
        LouieStringVariable_Serialise(v, ser);
        if (stringVar != NULL)
            stringVar = stringVar->m_next;
    }
    ser->EndBlock("End String Object Data");

    if (m_version > 2) {
        ser->BeginBlock("Begin Float Object Data");
        count = m_floatVars.GetTotalCount();
        ser->Serialise(&count, "NumFloatObjs:\t");
        LouieFloatVariableList::Node* floatVar = m_floatVars.m_head;
        for (s32 i = 0; i < count; i++) {
            if (ser->IsReading()) {
                LouieFloatVariable* v = &LouieFloatVariableList_Append(&m_floatVars)->m_data;
                v->Serialise(ser);
                v->m_value = 0.0f;
            } else {
                LouieFloatVariable* v = &floatVar->m_data;
                __asm__ volatile("" : "+r"(v));   // MSVC still tests the node for NULL below
                v->Serialise(ser);
            }
            if (floatVar != NULL)
                floatVar = floatVar->m_next;
        }
        ser->EndBlock("End Float Object Data");
    }

    SerialiseScenes(ser, &header);
    SerialiseSymbols(ser, &header);
    if (!LouieLayerGroup::Serialise(ser, &header))
        return 0;
    if (ser->IsReading()) {
        PrepareGroups();
        ResolveResources();
        m_loaded = 1;
    }
    m_pairs.Serialise(ser, &header);
    if (g_louieViewport == NULL) {
        g_louieViewport = new (LOUIEFILE_FILE, 0x6A2) LouieViewport(0x1F4, 0x3E8);
        __asm__ volatile("" ::: "memory");   // keeps new's NULL test (MSVC does not assume `this` != NULL)
        g_louieViewport->SetDefaults();
        g_louieViewport->m_00 = 1.0f;
        g_louieViewport->m_04 = 1.0f;
        g_louieViewport->m_4C = 0.0f;
        g_louieViewport->m_50 = 0.0f;
    }
    __asm__ volatile("" : "+r"(ser));   // MSVC tests it again (clang would assume `this` != NULL)
    if (s == NULL && ser != NULL)
        delete ser;
    Louie_InitHooks(write);
    return 1;
}

// PON_TEST: conv=thiscall ret=void use=treeclear
template <> PON_FUNC(0x0013C10A) void LouieTextGroupTree::Clear() {
    LouieTreeClearNodesBody(this, LouieTextGroupNode_VectorDeletingDtor);
}

// The text source's out-of-line group tree destructor.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0013C14F) void __thiscall LouieTextGroupTree_Destroy(LouieTextGroupTree* tree) {
    tree->Clear();
}

// Frees the shared fonts and texts (the last file is gone).
// PON_TEST: ret=void
PON_FUNC(0x0013C154) void Louie_FreeShared() {
    g_louieFonts.m_fonts.Clear();
    g_louieTextSource.m_groups.Clear();
}

// PON_TEST: conv=thiscall ret=void poke=0x4F00030C:{0|1} poke=0x4F0002F0:{0|0x40700000} poke=0x40700000:0x002ABC74
// PON_TEST: poke=0x0030F8F0:{0|0x40800000} poke=0x0030F8E8:{0|3|-1}
// The texture library's vftable in the test is a real one (sfFile_SXSystem's): a stubbed
// deleting destructor must pop its argument.
PON_FUNC(0x0013C168) LouieFile::~LouieFile() {
    if (m_fileSubId == 0 && m_materials != NULL)
        m_materials->Delete(1);
    m_materials = NULL;
    if (g_louieViewport != NULL) {
        delete g_louieViewport;
        g_louieViewport = NULL;
    }
    if (g_louieLoadCount > 0) {
        g_louieLoadCount = 0;
        Louie_FreeShared();
    }
}
