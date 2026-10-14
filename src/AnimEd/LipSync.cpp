// LipSync.cpp - Z:\M3\Code\AnimEd\LipSync.cpp (__FILE__ of the allocations
// in 0x000673FA), functions 0x0006729D-0x00067606: the lip-sync index
// (common\dialog\<language>\LipSync.LTM: per audio id the size of its LTB
// data) and the dialog manager's callback that loads an LTBFile for a line
// and hands it to the speaker. See docs/findings/LipSync.md.
//
// Bounds: 0x0006729D and 0x0006731F have no __FILE__ string but use the
// index table 0x002F3B20 with 0x000673FA, and 0x0006731F's .data word
// (0x002D063C) lies after 0x000673FA's (0x002D0638), so they are in this
// object, not in LTFFile.cpp. 0x00067607 starts Skeleton.cpp's header math
// (its .bss 0x002FBB2C follows this file's 0x002FBB28).
#include "AnimEd/LTFFile.h"

#include <pon/crt.h>

#include "Matrix/Shared/General/SX3Ticker.h"
#include "Matrix/Shared/General/SXCamera.h"   // Text_* parsers
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"

#define LIPSYNC_CPP "Z:\\M3\\Code\\AnimEd\\LipSync.cpp"

// ---- externals -------------------------------------------------------------------------
void* operator new(unsigned int size, const char* file, int line) throw();   // 0x00046D5B
void operator delete(void* p);                                                // 0x0004697B

extern "C" {
int isspace(int c);                              // 0x001FA9CD
char* strcpy(char* dst, const char* src);        // 0x001FA1D0
char* strcat(char* dst, const char* src);        // 0x001FA1E0
}

void LipLabel_00023ECD(const void* object, const char* label);
PON_REF(0x00023ECD, &LipLabel_00023ECD);

// The language of the speech (0x002EF5A0; 1 French, 3 Spanish, 4 German,
// 5 Italian, otherwise English; the text language is 0x002EF59C).
extern s32 g_speechLanguage_002EF5A0;
PON_REF(0x002EF5A0, &g_speechLanguage_002EF5A0);

// Path fix-up of the file system (another file): returns the full name in a
// static buffer (0x00311E60).
const char* File_FullPath_00156FFD(const char* name);
PON_REF(0x00156FFD, &File_FullPath_00156FFD);
// Loads a whole file (SG_ShaderManager_Xbox.cpp's File_Incbin_001576CD).
void* LipFile_Incbin_001576CD(const char* name, bool inWad, bool a3);
PON_REF(0x001576CD, &LipFile_Incbin_001576CD);

// The dialog manager (CDialogMan, 0x0030FDE4).
struct LipDialogMan {
    static LipDialogMan* GetInstance_00149747();
    s32 Continue_00148DA7(DialogRequest* request);   // see LTFFile.cpp
    // "CDialogMan::registerCallback()": stores the callback at +0x260.
    bool RegisterCallback_001486A6(void (*callback)(s32, DialogRequest*, s32));
};
PON_REF(0x00149747, &LipDialogMan::GetInstance_00149747);
PON_REF(0x00148DA7, &LipDialogMan::Continue_00148DA7);
PON_REF(0x001486A6, &LipDialogMan::RegisterCallback_001486A6);

// The record SetAction returns (an action instance of the actor AI).
struct LipSyncAction {
    u8 m_00[0x54];
    f32 m_54;       // 0x54: set from g_lipSyncActionTime
    u8 m_58[0x64 - 0x58];
    u32 flags;      // 0x64: |= 8
};
PON_OFFSET(LipSyncAction, m_54, 0x54);
PON_OFFSET(LipSyncAction, flags, 0x64);

// The speaker's AI (actor+0x178): starts action `action` (Skeleton.cpp).
struct LipSyncActorAI {
    LipSyncAction* SetAction_0008016C(s32 action, s32 a2, s32 a3, s32 a4);
};
PON_REF(0x0008016C, &LipSyncActorAI::SetAction_0008016C);

struct LipSyncActor {
    u8 m_000[0x178];
    LipSyncActorAI* ai;             // 0x178
    u8 m_17C[0x4DC - 0x17C];
    LTFFile* lipSyncFile;           // 0x4DC: set through SetLipSyncFile
    CSX3Ticker* lipSyncTicker;      // 0x4E0: time since the line started

    // Releases the previous file (LTFFile::Release) and stores `file`.
    void SetLipSyncFile_000AF4A7(LTFFile* file);
};
PON_OFFSET(LipSyncActor, ai, 0x178);
PON_OFFSET(LipSyncActor, lipSyncTicker, 0x4E0);
PON_REF(0x000AF4A7, &LipSyncActor::SetLipSyncFile_000AF4A7);

// NoisePilot3's NP3Delete<T>(T*&, BOOL array) (one folded body for classes
// with a virtual destructor, 0x000D8EED).
void LipDeleteTicker_000D8EED(CSX3Ticker** p, s32 array);
PON_REF(0x000D8EED, &LipDeleteTicker_000D8EED);

// Hides a pointer's value from the optimiser: clang deletes the NULL tests of
// `new` and `delete` once the pointer was used as `this` (a NULL `this` is
// undefined behaviour); MSVC keeps them.
template <class T>
static inline T* LipOpaque(T* p) {
    __asm__("" : "+r"(p));
    return p;
}

// ---- data -------------------------------------------------------------------------------
// .data 0x002D0638: the time given to a dialog line's action (as a float).
PON_DATA(0x002D0638) s32 g_lipSyncActionTime = 10;
// .data 0x002D063C: the language the index was loaded for (-1: none).
PON_DATA(0x002D063C) s32 g_lipSyncLanguage = -1;
// .bss 0x002F3B20: LTB data size per audio id (0: no lip sync).
PON_DATA(0x002F3B20) s16 g_lipSyncSizes[0x4000];
// .bss 0x002FBB20-0x002FBB2B: statistics counters (only written).
PON_DATA(0x002FBB20) s32 g_lipSyncLoadsFailed;
PON_DATA(0x002FBB24) s32 g_lipSyncLoadsStarted;
PON_DATA(0x002FBB28) s32 g_lipSyncFilesCreated;

// ==== the index ==================================================================================
// Parses LipSync.LTM: lines "<name> <audio id> <size>" up to "EOF". The word
// buffer has no bound (64 bytes).
// Text: words then stubbed number parsing; Text_SkipSpace returns "EOF", the
// end, or another line (0x40600020).
// PON_FIXTURE ltm: poke=0x40600000:0x00464F45 poke=0x40600010:0 poke=0x40600020:0x00327777
// PON_TEST: args=str:abc|EOF||x9|EOFX|EO ret=void use=ltm seeds=96
// PON_TEST: stub=0x0004C945:{0x40500000} out=0x0004C945:1:{0|5|0x3FFF|7|0|0xFFFFFFFD} stub=0x0004C908:{0x40600000|0x40600010|0x40600020}
PON_FUNC(0x0006729D) void LipSync_ParseIndex(const char* text) {
    char word[64];
    s32 id, size;
    while (*text) {
        char* w = word;
        while (*text && !isspace(*text))
            *w++ = *text++;
        *w = 0;
        if (strcmp(word, "EOF") == 0)
            return;
        text = Text_SkipSpace(Text_ParseInt(Text_ParseInt(text, &id), &size));
        if (size != 0)
            g_lipSyncSizes[id] = (s16)size;
    }
}

// Loads the index for the speech language (once per language).
// The path is built for real (strcpy/strcat executed) and compared at the
// path fix-up (33 bytes: the shortest path, French).
// PON_TEST: ret=void seeds=96 poke=0x002EF5A0:{0|1|2|3|4|5|6} poke=0x002D063C:{-1|-1|1|4}
// PON_TEST: execute=0x001FA1D0,0x001FA1E0 deref=0x00156FFD:0:33 stub=0x00156FFD:{0x40500000}
// PON_TEST: poke=0x40500000:0x615C3A64 poke=0x40500004:0 stub=0x001576CD:{0x40600000|0} poke=0x002EFB0C:0x7C100000
PON_FUNC(0x0006731F) void LipSync_LoadIndex() {
    char path[256];
    if (g_speechLanguage_002EF5A0 == g_lipSyncLanguage)
        return;
    g_lipSyncLanguage = g_speechLanguage_002EF5A0;
    memset(g_lipSyncSizes, 0, sizeof(g_lipSyncSizes));
    strcpy(path, "common\\dialog\\");
    switch (g_speechLanguage_002EF5A0) {
    case 1:
        strcat(path, "French\\");
        break;
    case 3:
        strcat(path, "Spanish\\");
        break;
    case 4:
        strcat(path, "German\\");
        break;
    case 5:
        strcat(path, "Italian\\");
        break;
    default:
        strcat(path, "English\\");
        break;
    }
    strcat(path, "LipSync.LTM");
    strcpy(path, File_FullPath_00156FFD(path));
    void* text = LipFile_Incbin_001576CD(path, true, false);
    LipSync_ParseIndex((const char*)text);
    g_pfnFree(text);
}

// ==== the dialog callback ======================================================================
// CDialogMan's callback for a line of `request` (audio id `audioId`):
// event 0 prepares it (loads the LTB file; the request continues when it is
// loaded, at once when there is nothing to load), 1 starts it (the line's
// action, or the lip-sync clock), 3 ends it.
// Fixture: request 0x40100000 (actor 0x4B000000, anim 0x40200000), the actor's
// AI 0x4C000000, its ticker 0x4D000000; sizes for audio ids 5 and 0x3FFF.
// PON_FIXTURE req: poke=0x4010000C:{0x4B000000|0x4B000000|0x4B000000|0} poke=0x40100010:{0|0|1}
// PON_FIXTURE req: poke=0x40100014:{0x40200000|0x40200000|0} poke=0x40200000:{0x00050000|0|0xFFFF0000|0x00010000}
// PON_FIXTURE req: poke=0x4B000178:0x4C000000 poke=0x4B0004E0:{0x4D000000|0x4D000000|0}
// PON_FIXTURE req: poke=0x002F3B2A:{0x0100|0|0x7FFF} poke=0x002FBB1E:{0x40|0x40|0}
// PON_FIXTURE req: poke=0x4E000000:0x00285748
// PON_TEST: args={0|0|0|0|0|1|1|2|3|3|4|-1},0x40100000,{5|5|0x3FFF|0x3FFF|2} ret=void use=req seeds=512
// PON_TEST: stub=0x00046D5B:{0x4E000000|0|0x4E000000|0x4E000000} stub=0x000671DB:{0|0|1|1|0} stub=0x0008016C:{0|0x4E100000}
PON_FUNC(0x000673FA) void LipSync_DialogEvent(s32 event, DialogRequest* request, s32 audioId) {
    LipSyncActor* actor = request->actor;
    if (actor == NULL) {
        if (event == 0)
            LipDialogMan::GetInstance_00149747()->Continue_00148DA7(request);
        return;
    }
    switch (event) {
    case 0: {
        bool noAction = request->m_10 == 0;
        if (noAction && request->anim->action > 0)
            break;
        s32 size = g_lipSyncSizes[audioId];
        if (size == 0) {
            RimTrace("\nLIPSYNC FAILED - could not find file for text with audioID:%d, dialogID:%d.\n\n",
                     audioId, request->dialogId);
            break;
        }
        LTBFile* file = LipOpaque(new (LIPSYNC_CPP, 0xCD) LTBFile);
        g_lipSyncFilesCreated++;
        LipLabel_00023ECD(file, "syncfile");
        if (file->RequestLoad(size, request->sound, request)) {
            g_lipSyncLoadsStarted++;
            actor->SetLipSyncFile_000AF4A7(file);
            actor->lipSyncTicker = new (LIPSYNC_CPP, 0xD8) CSX3Ticker;
        } else {
            LipDialogMan::GetInstance_00149747()->Continue_00148DA7(request);
            delete LipOpaque(file);
            g_lipSyncLoadsFailed++;
        }
        return;
    }
    case 1: {
        LipSyncAnim* anim = request->anim;
        if (anim != NULL && anim->action > 0) {
            LipSyncAction* action = actor->ai->SetAction_0008016C(anim->action, -1, 0, 0);
            if (action != NULL) {
                action->flags |= 8;
                action->m_54 = (f32)g_lipSyncActionTime;
            }
        } else if (actor->lipSyncTicker != NULL) {
            actor->lipSyncTicker->beginTracking();
            actor->lipSyncTicker->reset();
        }
        return;
    }
    case 2:
        return;
    case 3: {
        LipSyncAnim* anim = request->anim;
        if (anim == NULL || anim->action <= 0) {
            if (actor->lipSyncTicker != NULL) {
                actor->lipSyncTicker->endTracking();
                LipDeleteTicker_000D8EED(&actor->lipSyncTicker, 0);
                actor->lipSyncTicker = NULL;
            }
            actor->SetLipSyncFile_000AF4A7(NULL);
        }
        return;
    }
    default:
        return;
    }
    LipDialogMan::GetInstance_00149747()->Continue_00148DA7(request);
}

// Loads the index and registers the dialog callback.
// PON_TEST: ret=void
PON_FUNC(0x000675F0) void LipSync_Init() {
    LipSync_LoadIndex();
    LipDialogMan::GetInstance_00149747()->RegisterCallback_001486A6(LipSync_DialogEvent);
}
