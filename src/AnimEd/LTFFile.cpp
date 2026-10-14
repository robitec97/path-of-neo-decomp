// LTFFile.cpp - Z:\M3\Code\AnimEd\LTFFile.cpp (__FILE__ of the allocations in
// 0x00066CB8, 0x00066F88 and 0x000671DB), functions 0x00066A8B-0x0006729C:
// the out-of-line LTFFile.h curve helpers (z:\m3\code\animed\LTFFile.h,
// 0x00066AC4), then LTFFile / LTBFile. See LTFFile.h and
// docs/findings/LTFFile.md.
#include "LTFFile.h"

#include "unknown/SXAlloc.h"
#include "Matrix/Shared/General/SXCamera.h"   // Text_* parsers (0x0004C908-0x0004C9FC)

#define LTFFILE_H "z:\\m3\\code\\animed\\LTFFile.h"
#define LTFFILE_CPP "Z:\\M3\\Code\\AnimEd\\LTFFile.cpp"

// ---- externals -------------------------------------------------------------------------
// Tracked operator new (SXAlloc.cpp, 0x00046D5B). Declared non-throwing so that
// the result is tested for NULL before the constructor runs, as MSVC does.
void* operator new(unsigned int size, const char* file, int line) throw();
void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)

// The empty function allocation labels go to (DebugDrawSweep in SX3Collide.cpp).
void LtfLabel_00023ECD(const void* object, const char* label);
PON_REF(0x00023ECD, &LtfLabel_00023ECD);

// MSVC's EH-aware array iterators (CRT).
void __stdcall LtfVecCtor_001F93BA(void* p, u32 size, s32 count, void* ctor, void* dtor);
PON_REF(0x001F93BA, &LtfVecCtor_001F93BA);
void __stdcall LtfVecDtor_001F92F8(void* p, u32 size, s32 count, void* dtor);
PON_REF(0x001F92F8, &LtfVecDtor_001F92F8);
// The curve constructor / destructor as plain code addresses for the iterators.
extern "C" void LTFCurve_Ctor_00066A8B();
PON_REF(0x00066A8B, &LTFCurve_Ctor_00066A8B);
extern "C" void LTFCurve_Dtor_00066A98();
PON_REF(0x00066A98, &LTFCurve_Dtor_00066A98);

// The NP3 sound engine (0x002EA6D8, created by 0x00022E10): its lip-sync data
// loader ("CNP3::loadLipsyncData()", 0x000CC592) reads `size` bytes of sound
// `sound`'s lip-sync data into `buffer` and calls `done(result, user, user2)`.
struct LtfSoundEngine {
    s32 LoadLipsyncData_000CC592(s32 sound, s32 priority, void* buffer, u32 size,
                                 void (*done)(s32, LTFLoadParam*, DialogRequest*),
                                 LTFLoadParam* user, DialogRequest* user2);
};
PON_REF(0x000CC592, &LtfSoundEngine::LoadLipsyncData_000CC592);
extern LtfSoundEngine* g_ltfSound_002EA6D8;
PON_REF(0x002EA6D8, &g_ltfSound_002EA6D8);
bool LtfSound_Ensure_00022E10();
PON_REF(0x00022E10, &LtfSound_Ensure_00022E10);

// The dialog manager (CDialogMan, instance 0x0030FDE4; another file).
// 0x00148DA7 (hypothesis: lets the request's sound go on) un-pauses the
// request's sound handle (+0x1C) when set and clears +0x20.
struct LtfDialogMan {
    static LtfDialogMan* GetInstance_00149747();
    s32 Continue_00148DA7(DialogRequest* request);
};
PON_REF(0x00149747, &LtfDialogMan::GetInstance_00149747);
PON_REF(0x00148DA7, &LtfDialogMan::Continue_00148DA7);

// ---- data -------------------------------------------------------------------------------
// .data 0x002CFB48-0x002D0607: a phoneme -> mouth shape table (43 records of
// 0x40 bytes: name, 15 weights). Nothing in this build references it; it is
// this file's first .data (FlightFight.cpp's ends at 0x002CFB43) and its
// names are the strings 0x002855A4-0x00285656 (stored in reverse order).
struct LTFPhonemeShape {
    const char* name;
    f32 weight[15];
};
PON_DATA(0x002CFB48) LTFPhonemeShape g_ltfPhonemeShapes[43] = {
    {"Iy", {0.85f}},
    {"Ih", {0, 0, 0.85f}},
    {"Eh", {0, 0, 0.85f}},
    {"Ey", {0, 0, 0.85f}},
    {"Ae", {0, 0, 0.85f}},
    {"Aa", {0, 0, 0, 0.85f}},
    {"Aw", {0, 0, 0.85f}},
    {"Ay", {0, 0, 0.85f}},
    {"Ah", {0, 0, 0.85f}},
    {"Ao", {0, 0, 0, 0.85f}},
    {"Oy", {0, 0, 0, 0, 0.85f}},
    {"Ow", {0, 0, 0, 0, 0.85f}},
    {"Uh", {0, 0, 0, 0, 0.85f}},
    {"Uw", {0, 0, 0, 0, 0.85f}},
    {"Er", {0, 0.85f}},
    {"Ax", {0, 0, 0.85f}},
    {"S", {0, 0, 0, 0, 0, 0, 0.85f}},
    {"Sh", {0, 0, 0, 0, 0, 0, 0, 0.85f}},
    {"Z", {0, 0, 0, 0, 0, 0, 0.85f}},
    {"Zh", {0, 0, 0, 0, 0, 0, 0, 0.85f}},
    {"F", {0, 0, 0, 0, 0, 0, 0, 0, 0.7f}},
    {"Th", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0.85f}},
    {"V", {0, 0, 0, 0, 0, 0, 0, 0, 0.7f}},
    {"Dh", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0.85f}},
    {"M", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.85f}},
    {"N", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.85f}},
    {"Ng", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.85f}},
    {"L", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.85f}},
    {"R", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.85f}},
    {"W", {0, 0, 0, 0, 0, 0.85f}},
    {"Y", {0, 0, 0, 0, 0, 0.85f}},
    {"Hh", {0, 0, 0.85f}},
    {"B", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.85f}},
    {"D", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.85f}},
    {"Jh", {0, 0, 0, 0, 0, 0, 0, 0.85f}},
    {"G", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.2f}},
    {"P", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.85f}},
    {"T", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.85f}},
    {"K", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.2f}},
    {"Ch", {0, 0, 0, 0, 0, 0, 0, 0.85f}},
    {"Sil", {0}},
    {"ShortSil", {0, 0, 0.2f}},
    {"Flap", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.5f}},
};

// .bss 0x002F3B04-0x002F3B1B: statistics counters (only written).
// 0x002F3B00, 0x002F3B0C and 0x002F3B1C are not referenced.
PON_DATA(0x002F3B04) s32 g_ltfLoadsRequested;
PON_DATA(0x002F3B08) s32 g_ltfDeferredDeletesDone;
PON_DATA(0x002F3B10) s32 g_ltfDeletesDeferred;
PON_DATA(0x002F3B14) s32 g_ltfReleases;
PON_DATA(0x002F3B18) s32 g_ltfLoadsDone;

// ==== LTFFile.h: LTFCurve =====================================================================
// Out-of-line copy of the inline constructor; the linker folded it with every
// other three-word clear (also used by SX2Game.cpp and SF_Serialiser.cpp).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00066A8B) LTFCurve::LTFCurve() {
    m_count = 0;
    m_times = NULL;
    m_values = NULL;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000104:{0|0x40100000|0|0x40100000} poke=0x4F000108:{0|0|0x40200000|0x40200000}
PON_FUNC(0x00066A98) LTFCurve::~LTFCurve() {
    m_count = 0;
    if (m_times != NULL) {
        operator delete(m_times);
        m_times = NULL;
    }
    if (m_values != NULL) {
        operator delete(m_values);
        m_values = NULL;
    }
}

// PON_TEST: conv=thiscall args={-1|0|1|2|9999|10000|0x7FFFFFFF|500},str:ltf_curves ret=int
// PON_TEST: stub=0x00046D5B:{0x40100000|0|0x40200000}
PON_FUNC(0x00066AC4) s32 LTFCurve::Init(s32 count, const char* label) {
    if (count < 1 || count >= 10000) {
        m_count = 0;
        return 0;
    }
    m_count = count;
    m_times = (f32*)operator new(count * 4, LTFFILE_H, 0x2F);
    m_values = (f32*)operator new(m_count * 4, LTFFILE_H, 0x30);
    LtfLabel_00023ECD(m_times, label);
    LtfLabel_00023ECD(m_values, label);
    return m_count * 8;
}

// `delete[]` (flags & 2) destroys the array through the eh vector destructor
// iterator, using the count in front of it.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
PON_FUNC(0x00066B5B) void* LTFCurve::VecDelDtor(u32 flags) {
    if (flags & 2) {
        s32* cookie = (s32*)this - 1;
        LtfVecDtor_001F92F8(this, sizeof(LTFCurve), *cookie, (void*)&LTFCurve_Dtor_00066A98);
        if (flags & 1)
            operator delete(cookie);
        return cookie;
    }
    this->~LTFCurve();
    if (flags & 1)
        operator delete(this);
    return this;
}

// ==== LTFFile ===================================================================================
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00066B2A) LTFFile::LTFFile() {
    m_loading = 0;
    m_deletePending = 0;
    m_numPhonemes = 0;
    m_numCurves = 0;
    m_pPhonemes = NULL;
    m_pCurves = NULL;
    m_pEvalResults = NULL;
    m_loaded = 0;
    m_duration = 0.0f;
    m_dataSize = 0;
    m_Data = NULL;
}

// Release: deletes the file, unless a load is under way (then the load
// callback deletes it). The original tests m_loading twice.
// PON_FIXTURE file: poke=0x4F000100:0x0028567C
// PON_TEST: conv=thiscall ret=void use=file
// PON_TEST: poke=0x4F00011C:{0|1|1|0x101|0x100|1} poke=0x4F00011D:{0|0|1|0|1}
PON_FUNC(0x00066BA6) void LTFFile::Release() {
    g_ltfReleases++;
    if (m_loading && !m_loaded && m_loading) {
        g_ltfDeletesDeferred++;
        m_deletePending = 1;
        return;
    }
    delete this;
}

// Fixture "curves": three curves at 0x40100000 (count, times, values):
// keys {0, 0.5, 1.5} -> {1, 3, -2}; one key; keys {-1, 0.5 or NaN, 0.75, 2}
// with a NaN value. Rare variants: no curves, no arrays, no times.
// PON_FIXTURE curves: poke=0x4F000108:{3|3|3|3|3|3|3|0} poke=0x4F000110:{0x40100000|0x40100000|0x40100000|0x40100000|0x40100000|0}
// PON_FIXTURE curves: poke=0x4F000114:{0x40200000|0x40200000|0x40200000|0x40200000|0x40200000|0}
// PON_FIXTURE curves: poke=0x40100000:{3|3|3|3|3|2|0|-1} poke=0x40100004:{0x40300000|0x40300000|0x40300000|0x40300000|0}
// PON_FIXTURE curves: poke=0x40100008:0x40400000
// PON_FIXTURE curves: poke=0x4010000C:{1|1|0} poke=0x40100010:0x40300100 poke=0x40100014:0x40400100
// PON_FIXTURE curves: poke=0x40100018:{4|4|4|3} poke=0x4010001C:0x40300200 poke=0x40100020:0x40400200
// PON_FIXTURE curves: poke=0x40300000:0 poke=0x40300004:0x3F000000 poke=0x40300008:0x3FC00000
// PON_FIXTURE curves: poke=0x40400000:0x3F800000 poke=0x40400004:0x40400000 poke=0x40400008:0xC0000000
// PON_FIXTURE curves: poke=0x40300100:0x3E800000 poke=0x40400100:0x3F800000
// PON_FIXTURE curves: poke=0x40300200:0xBF800000 poke=0x40300204:{0x3F000000|0x3F000000|0x7FC00000} poke=0x40300208:0x3F400000 poke=0x4030020C:0x40000000
// PON_FIXTURE curves: poke=0x40400200:0x3F800000 poke=0x40400204:0x41200000 poke=0x40400208:0x7FC00000 poke=0x4040020C:0x3DCCCCCD
// PON_TEST: conv=thiscall args={0x3E800000|0|0x3F000000|0x3F800000|0x3FBFDF3B|0x3FC00000|0xBF000000|0x3F333333|0x7FC00000|0xBF800000|0x3FE00000|0x3F400000} ret=ptr use=curves seeds=240
PON_FUNC(0x00066BD0) f32* LTFFile::Evaluate(f32 t) {
    if (m_numCurves != 0 && m_pCurves != NULL && m_pEvalResults != NULL) {
        for (s32 c = 0; c < m_numCurves; c++) {
            s32 i = m_pCurves[c].FindSegment(t);
            if (i >= 0) {
                f32* times = &m_pCurves[c].m_times[i];
                f32 f = (t - times[0]) / (times[1] - times[0]);
                f32* values = &m_pCurves[c].m_values[i];
                f32 v0 = values[0];
                m_pEvalResults[c] = (f * f * 3.0f - f * f * f * 2.0f) * (values[1] - v0) + v0;
            } else {
                m_pEvalResults[c] = 0.0f;
            }
        }
    }
    return m_pEvalResults;
}

// Slot 0. The text is parsed with SXCamera.cpp's helpers (stubbed in tests).
// PON_TEST: conv=thiscall args={0|0x40800000},int ret=bool use=file seeds=96
// PON_TEST: out=0x0004C945:1:{0|1|2|3} stub=0x0004C945:{0x40810000|0x40820000} stub=0x0004C9AE:{0x40830000}
// PON_TEST: stub=0x0004C9FC:{0x40840000} stub=0x00046D5B:{0x40100000|0x40200000|0|0x40300000}
// PON_TEST: stub=0x00066AC4:{8|16|0|24} poke=0x40100004:0x40500000 poke=0x40100008:0x40600000
// PON_TEST: poke=0x40100010:0x40500100 poke=0x40100014:0x40600100 poke=0x4010001C:0x40500200 poke=0x40100020:0x40600200
PON_FUNC(0x00066CB8) bool LTFFile::Load(const char* data, s32 size) {
    if (data == NULL)
        return true;
    const char* text = Text_ParseInt(Text_Find(data, "Num. Phonemes") + 13, &m_numPhonemes);
    m_pPhonemes = (LTFPhoneme*)operator new(m_numPhonemes * sizeof(LTFPhoneme), LTFFILE_CPP, 0x19D);
    LtfLabel_00023ECD(m_pPhonemes, "ltf m_pPhonemes");
    for (s32 i = 0; i < m_numPhonemes; i++) {
        text = Text_ParseInt(text, &m_pPhonemes[i].id);
        text = Text_ParseFloat(text, &m_pPhonemes[i].start);
        text = Text_ParseFloat(text, &m_pPhonemes[i].end);
    }

    text = Text_ParseInt(Text_Find(text, "Num. Curves"), &m_numCurves);
    s32 count = m_numCurves;
    s32* block = (s32*)operator new(count * sizeof(LTFCurve) + 4, LTFFILE_CPP, 0x1AA);
    LTFCurve* curves = NULL;
    if (block != NULL) {
        *block = count;
        curves = (LTFCurve*)(block + 1);
        LtfVecCtor_001F93BA(curves, sizeof(LTFCurve), count, (void*)&LTFCurve_Ctor_00066A8B,
                            (void*)&LTFCurve_Dtor_00066A98);
    }
    m_pCurves = curves;
    m_pEvalResults = (f32*)operator new(m_numCurves * 4, LTFFILE_CPP, 0x1AB);
    LtfLabel_00023ECD(m_pCurves, "ltf m_pCurves");
    LtfLabel_00023ECD(m_pEvalResults, "ltf m_pEvalResults");

    text = Text_Find(text, "Curve 0") + 7;
    for (s32 c = 0; c < m_numCurves; c++) {
        s32 keys;
        text = Text_ParseInt(text, &keys);
        if (keys != 0) {
            if (m_pCurves[c].Init(keys, "ltf_curves") == 0) {
                if (m_pCurves != NULL)
                    m_pCurves->VecDelDtor(3);
                m_pCurves = NULL;
                operator delete(m_pEvalResults);
                m_pEvalResults = NULL;
                operator delete(m_pPhonemes);
                m_pPhonemes = NULL;
                return false;
            }
            for (s32 k = 0; k < keys; k++) {
                s32 ms;
                text = Text_ParseInt(text, &ms);
                m_pCurves[c].m_times[k] = (f32)ms * 0.001f;
                text = Text_ParseFloat(text, &m_pCurves[c].m_values[k]);
            }
        }
        text = Text_SkipLine(Text_Find(text, "Curve"));
    }
    return true;
}

// The sound engine's callback (LoadLipsyncData's `done`): parses the data,
// frees it, deletes the file when it was released meanwhile, then lets the
// dialog request go on. `param->file` is used even when NULL.
// PON_FIXTURE param: poke=0x40100000:{0x4F000100|0x4F000100|0x4F000100|0}
// PON_TEST: args={0|0x200|1},0x40100000,ptr ret=void use=file,param seeds=96
// PON_TEST: poke=0x4F000124:{0x40300000|0|0x40300000} poke=0x4F00011E:{0|1|0|1}
// PON_TEST: poke=0x002EFB0C:0x7C100000 poke=0x0000001C:0
PON_FUNC(0x00066F0E) void LTFFile::LoadDone(s32 result, LTFLoadParam* param, DialogRequest* request) {
    g_ltfLoadsDone++;
    LTFFile* file = param->file;
    if (result != 0 && file != NULL && file->m_Data != NULL) {
        file->m_loaded = 1;
        file->Load((const char*)file->m_Data, result);
        g_pfnFree(file->m_Data);
        file->m_Data = NULL;
    } else if (file != NULL && file->m_Data != NULL) {
        g_pfnFree(file->m_Data);
        file->m_Data = NULL;
    }
    operator delete(param);
    if (file->m_deletePending) {
        g_ltfDeferredDeletesDone++;
        delete file;
    }
    LtfDialogMan::GetInstance_00149747()->Continue_00148DA7(request);
}

// ==== LTBFile =====================================================================================
// Slot 0: the binary form, 16-bit words in 1/256 units: curve count, per
// curve a key count and (time value) pairs, then the duration.
// Fixture "ltb": 0x40800000 = {2 curves, 2 keys (1, 2) (3, -4), 0 keys, 0x300}
// or {1 curve, -2 keys} or {3 curves, 1 key (-0x8000, 0x7FFF), 1 key, 0 keys, 0x10}.
// PON_FIXTURE ltb: poke=0x40800000:{0x00020002|0x00010002|0x00030001} poke=0x40800004:{0x00020001|0xFFFE0000|0x7FFF8000}
// PON_FIXTURE ltb: poke=0x40800008:{0xFFFC0003|0|0x00050001} poke=0x4080000C:{0x03000000|0|0x00000006} poke=0x40800010:{0|0x0010|0}
// PON_TEST: conv=thiscall args={0|0x40800000|0x40800000|0x40800000},int ret=bool use=file,ltb seeds=96
// PON_TEST: stub=0x00046D5B:{0x40100000|0x40200000|0|0x40300000} stub=0x00066AC4:{8|16|0|24}
// PON_TEST: poke=0x40100004:0x40500000 poke=0x40100008:0x40600000 poke=0x40100010:0x40500100 poke=0x40100014:0x40600100
// PON_TEST: poke=0x4010001C:0x40500200 poke=0x40100020:0x40600200
PON_FUNC(0x00066F88) bool LTBFile::Load(const char* data, s32 size) {
    if (data == NULL)
        return true;
    const s16* p = (const s16*)data;
    s32 count = *p++;
    m_numCurves = count;
    s32* block = (s32*)operator new(count * sizeof(LTFCurve) + 4, LTFFILE_CPP, 0x2B5);
    LTFCurve* curves = NULL;
    if (block != NULL) {
        *block = count;
        curves = (LTFCurve*)(block + 1);
        LtfVecCtor_001F93BA(curves, sizeof(LTFCurve), count, (void*)&LTFCurve_Ctor_00066A8B,
                            (void*)&LTFCurve_Dtor_00066A98);
    }
    m_pCurves = curves;
    m_pEvalResults = (f32*)operator new(m_numCurves * 4, LTFFILE_CPP, 0x2B6);
    LtfLabel_00023ECD(m_pCurves, "ltb m_pCurves");
    LtfLabel_00023ECD(m_pEvalResults, "ltb m_pEvalResults");

    for (s16 c = 0; c < m_numCurves; c++) {
        s16 keys = *p++;
        if (keys != 0) {
            if (m_pCurves[c].Init(keys, "ltb_curves") == 0) {
                if (m_pCurves != NULL)
                    m_pCurves->VecDelDtor(3);
                m_pCurves = NULL;
                operator delete(m_pEvalResults);
                m_pEvalResults = NULL;
                operator delete(m_pPhonemes);
                m_pPhonemes = NULL;
                return false;
            }
            for (s16 k = 0; k < keys; k++) {
                m_pCurves[c].m_times[k] = (f32)*p++ * (1.0f / 256.0f);
                m_pCurves[c].m_values[k] = (f32)*p++ * (1.0f / 256.0f);
            }
        }
    }
    m_duration = (f32)*p * (1.0f / 256.0f);
    return true;
}

// ==== destructors ===============================================================================
// PON_FIXTURE owned: poke=0x4F00010C:{0|0x40100000} poke=0x4F000110:{0|0x40200000} poke=0x4F000114:{0|0x40300000}
// PON_FIXTURE owned: poke=0x4F000124:{0|0x40400000} poke=0x002EFB0C:0x7C100000
// PON_TEST: conv=thiscall ret=void use=owned seeds=96
PON_FUNC(0x00067131) LTFFile::~LTFFile() {
    if (m_pPhonemes != NULL) {
        m_numPhonemes = 0;
        operator delete(m_pPhonemes);
        m_pPhonemes = NULL;
    }
    if (m_pCurves != NULL) {
        m_numCurves = 0;
        m_pCurves->VecDelDtor(3);
        m_pCurves = NULL;
    }
    if (m_pEvalResults != NULL) {
        operator delete(m_pEvalResults);
        m_pEvalResults = NULL;
    }
    if (m_Data != NULL)
        g_pfnFree(m_Data);
}

// The LTFFile constructor keeps EDX (/GL): executed.
// PON_TEST: conv=thiscall ret=ptr execute=0x00066B2A
PON_FUNC(0x00067188) LTBFile::LTBFile() {}

// PON_TEST: conv=thiscall ret=void use=owned seeds=96
PON_FUNC(0x00067198) LTBFile::~LTBFile() {
    ;   // keeps clang's vptr store
}

// ==== LTFFile::RequestLoad ======================================================================
// PON_TEST: conv=thiscall args={0|0x1000|1|0x41},int,0x40100000 ret=bool seeds=96
// PON_TEST: poke=0x40100014:{0|1|0|0x40200000} poke=0x002EA6D8:0x40300000 poke=0x002EFB04:0x7C100000 poke=0x002EFB0C:0x7C110000
// PON_TEST: stub=0x00046D5B:{0x40400000|0} stub=0x000CC592:{0|1|0|1}
PON_FUNC(0x000671DB) bool LTFFile::RequestLoad(u32 size, s32 sound, DialogRequest* request) {
    m_deletePending = 0;
    m_loaded = 0;
    LTFLoadParam* param = (LTFLoadParam*)operator new(sizeof(LTFLoadParam), LTFFILE_CPP, 0xC3);
    LtfLabel_00023ECD(param, "ltf p");
    param->file = this;
    if (size != 0) {
        m_dataSize = (size + 0x3F) & ~0x3Fu;
        m_Data = g_pfnMemAlign(0x40, m_dataSize, "ltf m_Data");
        LtfLabel_00023ECD(param, "ltf m_Data");
    }
    s32 priority = request->anim != NULL ? 10 : 7;
    LtfSound_Ensure_00022E10();
    if (g_ltfSound_002EA6D8->LoadLipsyncData_000CC592(sound, priority, m_Data, m_dataSize, &LTFFile::LoadDone,
                                                      param, request)) {
        g_ltfLoadsRequested++;
        m_loading = 1;
        return true;
    }
    g_pfnFree(m_Data);
    m_Data = NULL;
    operator delete(param);
    return false;
}
