// LouieFile.cpp - Z:\M3\Code\Louie\LouieFile.cpp (from 0x001383B3): the Louie UI library's
// file class and its helpers (see LouieFile.h).
//
// Bounds (observed): particleMain.cpp ends at 0x001383B2. This TU's .rdata starts after
// "PURGE: Particle Engine\n" with the language letters "EFJSGIKCTPD" and names (its .data
// table 0x002D7F18, read by 0x00138460), then the ScheduleLoadLevel messages (0x001383B3, the
// first function), "common\Louie\" and the LouieFile strings up to "Louie" (0x002A8310, the
// loader 0x0013BBCA, which uses __FILE__); no float triplet (no math header).
#include "LouieFile.h"

#include "unknown/RimTrace.h"
#include <pon/crt.h>

extern "C" {
char* strcpy(char* dst, const char* src);
char* strchr(const char* s, int c);
char* strrchr(const char* s, int c);
const char* strstr(const char* s, const char* sub);
void* memmove(void* dst, const void* src, unsigned int n);
int sprintf(char* buffer, const char* format, ...);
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
};
PON_REF(0x00145A2D, &LouieManagerView::StartFile);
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
PON_REF(0x001413EC, &LouieGroupRef::Activate_001413EC);
PON_REF(0x00142A4C, &LouieGroupRef::Start_00142A4C);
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
    LouieGroupRef* g = m_pendingGroup;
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
