// AudioManBankBack.cpp - CAudioManBankBack (see AudioManBankBack.h),
// 0x000DD4B5-0x000DED4E, with what the compiler emitted here for the classes it
// uses: CAudioManWaveBack::getIsLoaded, the CSingleton<CAudioManBankBack>
// members, NP3New / NP3Delete of voice buffers and wave headers, their vector
// deleting destructors and two CChain<CAudioManWaveBack> helpers.
//
// One translation unit by its .rdata: the messages from getWave's
// (0x00293224) to loadWave's (0x002945A0), with the CSingleton vftable
// (0x002934E0) and the class's (0x00294210) among them, between CAudioManBack's
// setup messages and CAudioManPerformanceBack's. The code starts right after
// CAudioManBack::setup (0x000DD2B7-0x000DD4B4) and ends before
// CAudioManPerformanceBack's DirectSound wrappers (0x000DED4F). File name after
// the class (a hypothesis).
#include "NoisePilot3/unknown/AudioManBankBack.h"

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/ChainImpl.h"
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Heap.h"
#include "NoisePilot3/unknown/AudioManBackViews.h"
#include "NoisePilot3/unknown/DiskManBack.h"
#include "NoisePilot3/unknown/Utility.h"
#include "unknown/RimTrace.h"

extern "C" void* memset(void* dst, int value, unsigned int size);   // CRT 0x001F9DF0 (transparent)
extern "C" unsigned int strlen(const char* s);                      // CRT 0x001FA140
extern "C" char* strcpy(char* dst, const char* src);                // CRT 0x001FA1D0 (config/symbols.d/DiskManFile.tsv)

// ---- other translation units -------------------------------------------------------------
PON_REF(0x000EF426, &CHeap::getIsAllocationPossible);
PON_REF(0x000F2686, &CDiskManBack::requestRead);
PON_REF(0x000F0959, &CDiskManBack::suspend);
PON_REF(0x000F07F4, &NP3_MemCopy);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);
PON_REF(0x00117B6A, &CAudioManVoiceBuffer::update);
PON_REF(0x000EC337, &CAudioManVoiceBack::getIsBackSetup);
BOOL Get2DVoiceTypeForChannelCount(u32 channels, s32* type);   // AudioManUtility.cpp

// NP3Delete of classes with a virtual destructor: the folded body 0x000D8EED
// (AudioManBack.cpp).
template <> void NP3Delete<CAudioManVoiceBuffer>(CAudioManVoiceBuffer*& p, BOOL array);
PON_REF(0x000D8EED, &NP3Delete<CAudioManVoiceBuffer>);

// Constructors and destructors the array forms pass to the runtime iterators.
extern "C" void CAudioManVoiceBuffer_Ctor_000E19A0();
PON_REF(0x000E19A0, &CAudioManVoiceBuffer_Ctor_000E19A0);
extern "C" void CAudioManVoiceBuffer_Dtor_000E1DFF();
PON_REF(0x000E1DFF, &CAudioManVoiceBuffer_Dtor_000E1DFF);
extern "C" void CAudioManWaveHeader_Ctor_000E4077();   // (the bank front end's file)
PON_REF(0x000E4077, &CAudioManWaveHeader_Ctor_000E4077);
extern "C" void CAudioManWaveHeader_Dtor_00023ECD();   // the folded empty function
PON_REF(0x00023ECD, &CAudioManWaveHeader_Dtor_00023ECD);
extern "C" void CChain_VoiceBack_Ctor_000DCC8E();
PON_REF(0x000DCC8E, &CChain_VoiceBack_Ctor_000DCC8E);
extern "C" void CChain_VoiceBack_Dtor_000DA9FE();       // out-of-line ~CChain<CAudioManVoiceBack>
PON_REF(0x000DA9FE, &CChain_VoiceBack_Dtor_000DA9FE);
PON_REF(0x000E408B, &CAudioManWaveHeader::operator new[]);
PON_REF(0x00011724, &CAudioManWaveHeader::operator delete[]);

// KSDATAFORMAT_SUBTYPE_PCM (.rdata), the surround format's sub-format.
extern const u8 g_np3SubtypePCM_00260EC8[16];
PON_REF(0x00260EC8, &g_np3SubtypePCM_00260EC8);

// The wave list's next free index (growing the list when it is full and may
// grow): inline in loadWave's source, emitted out of line as a thiscall.
s32 __thiscall CChain_WaveBack_GetFreeIndex_000DEC21(CChain<CAudioManWaveBack>* chain);

// Hides an object's type from clang, so that a virtual call on it goes
// through its vptr (MSVC did not devirtualize these calls).
template <class T>
static inline __attribute__((always_inline)) T* opaque(T* p) {
    __asm__("" : "+r"(p));
    return p;
}

static inline __attribute__((always_inline)) CDiskManBack* bankDiskMan() {
    return CSingleton<CDiskManBack>::getInstance();
}

#define NP3_SOURCE_GLOBAL 1   // setFilenameSource(): the source that needs no check
#define NP3_LOAD_BUFFER_SIZE 0x6000
#define NP3_SAMPLE_RATE 44100

// ---- test fixtures ---------------------------------------------------------------------------
// "bank": a set-up (or not) bank at `this`: the wave list with the real
// CChain<CAudioManWaveBack> vftable (get 0x000DA2D9, remove 0x000DA377), the
// voice lists with the real CChain<CAudioManVoiceBack> vftable (get
// 0x000DAA09, remove 0x000DAAAD) and set up or not, operator[] (0x00014878)
// stubbed with the wave / voice 0x40500100 (its vftable poked per test);
// 4 voice buffers at 0x40600100.
// PON_FIXTURE bank: poke=0x4F000104:{1|1|1|0} poke=0x4F00031C:0x00292C14 poke=0x4F000320:1
// PON_FIXTURE bank: poke=0x4F000350:0x00292C54 poke=0x4F000384:0x00292C54 poke=0x4F0003B8:0x00292C54
// PON_FIXTURE bank: poke=0x4F0003EC:0x00292C54 poke=0x4F000354:{1|0|1} poke=0x4F000388:{1|1|0}
// PON_FIXTURE bank: poke=0x4F0003BC:{0|1|1} poke=0x4F0003F0:{1|1|0} poke=0x4F000174:0x40600100
// PON_FIXTURE bank: poke=0x4F000420:{4|0|2} stub=0x00014878:{0x40500100}
// "voice": getVoice stubbed with the voice 0x40500100.
// PON_FIXTURE voice: stub=0x000DDA67:{0|1|1|1} out=0x000DDA67:1:{0x40500100}

// ==== CAudioManWaveBack::getIsLoaded =============================================================

// PON_TEST: conv=thiscall ret=int poke=0x4F000114:{7|6|7|0} poke=0x4F000104:{0|0x200|0x100|0x300}
PON_FUNC(0x000DD4B5) BOOL CAudioManWaveBack::getIsLoaded() {
    return m_state == STATE_LOADED && !(m_flags & FLAG_UNLOAD);
}

// ==== CAudioManBankBack (1/3) ======================================================================

// PON_TEST: conv=thiscall args=int,0x40000100 ret=int use=bank stub=0x000DA2D9:{0|1} out=0x000DA2D9:1:{0x40500100}
PON_FUNC(0x000DD4C8) BOOL CAudioManBankBack::getWave(s32 handle, CAudioManWaveBack** out) {
    if (!m_isSetup)
        return FALSE;
    *out = NULL;
    if (!opaque(&m_waves)->get(handle, out)) {
        RimTrace("CAudioManBankBack::getWave():  Failed to get Wave!\n");
        return FALSE;
    }
    return TRUE;
}

// (The message names CAudioManVoiceBack.)
// PON_TEST: conv=thiscall args={0|1|3|4|0xFFFFFFFF},0x40000100 ret=int use=bank
PON_FUNC(0x000DD4FE) BOOL CAudioManBankBack::getVoiceBuffer(u32 voice, CAudioManVoiceBuffer** out) {
    if (!m_isSetup)
        return FALSE;
    *out = NULL;
    if (voice >= m_numBuffers) {
        RimTrace("CAudioManVoiceBack::getVoiceBuffer():  Invalid Voice handle %u!\n", voice);
        return FALSE;
    }
    *out = &m_buffers[voice];
    return TRUE;
}

// Xbox ADPCM (WAVE_FORMAT_XBOX_ADPCM 0x69): 36-byte blocks of 64 samples per
// channel.
// PON_TEST: conv=thiscall args={44100|22050|0|0xFFFFFFFF},0x40000100 ret=int
PON_FUNC(0x000DD536) BOOL CAudioManBankBack::setupFormatMono(u32 rate, NP3WaveFormat* format) {
    memset(format, 0, sizeof(*format));
    format->nSamplesPerSec = rate;
    format->nAvgBytesPerSec = rate * 36 / 64;
    format->wFormatTag = 0x69;
    format->nChannels = 1;
    format->wBitsPerSample = 4;
    format->nBlockAlign = 36;
    format->cbSize = 2;
    format->wSamplesPerBlock = 64;
    return TRUE;
}

// PON_TEST: conv=thiscall args={44100|22050|0|0xFFFFFFFF},0x40000100 ret=int
PON_FUNC(0x000DD585) BOOL CAudioManBankBack::setupFormatStereo(u32 rate, NP3WaveFormat* format) {
    memset(format, 0, sizeof(*format));
    format->nSamplesPerSec = rate;
    format->nAvgBytesPerSec = rate * 72 / 64;
    format->wFormatTag = 0x69;
    format->nChannels = 2;
    format->wBitsPerSample = 4;
    format->nBlockAlign = 72;
    format->cbSize = 2;
    format->wSamplesPerBlock = 64;
    return TRUE;
}

// 16-bit PCM, 6 channels (WAVE_FORMAT_EXTENSIBLE, the 5.1 channel mask).
// PON_TEST: conv=thiscall args={44100|22050|0|0xFFFFFFFF},0x40000100 ret=int
PON_FUNC(0x000DD5D4) BOOL CAudioManBankBack::setupFormatSurround(u32 rate, NP3WaveFormatExtensible* format) {
    memset(format, 0, sizeof(*format));
    format->wValidBitsPerSample = 0;
    format->nSamplesPerSec = rate;
    format->wFormatTag = 0xFFFE;
    format->nChannels = 6;
    format->wBitsPerSample = 16;
    format->nBlockAlign = 12;
    format->nAvgBytesPerSec = rate * 12;
    format->cbSize = 22;
    struct Guid {
        u32 words[4];
    };
    *(Guid*)format->SubFormat = *(const Guid*)g_np3SubtypePCM_00260EC8;
    format->dwChannelMask = 0x3F;
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=bank stub=0x000DA2D9:{0|1|1} out=0x000DA2D9:1:{0x40500100}
// PON_TEST: stub=0x000E2A50:{0|1}
PON_FUNC(0x000DD636) BOOL CAudioManBankBack::unloadWave(s32 handle) {
    CAudioManWaveBack* wave = NULL;
    if (!m_isSetup)
        return FALSE;
    const char* failure;
    if (!opaque(&m_waves)->get(handle, &wave))
        failure = "CAudioManBankBack::unloadWave():  Failed to get target Wave!\n";
    else if (!wave->unload())
        failure = "CAudioManBankBack::unloadWave():  Failed to unload Wave!\n";
    else
        return TRUE;
    RimTrace(failure);
    return FALSE;
}

// PON_TEST: conv=thiscall args=int,0x40000100 ret=int use=bank stub=0x000DA2D9:{0|1|1} out=0x000DA2D9:1:{0x40500100}
// PON_TEST: stub=0x000DD4B5:{0|1|2}
PON_FUNC(0x000DD683) BOOL CAudioManBankBack::getIsWaveLoaded(s32 handle, BOOL* loaded) {
    CAudioManWaveBack* wave = NULL;
    if (!m_isSetup)
        return FALSE;
    if (!opaque(&m_waves)->get(handle, &wave)) {
        RimTrace("CAudioManBankBack::getIsWaveLoaded():  Failed to get target Wave!\n");
        return FALSE;
    }
    *loaded = wave->getIsLoaded();
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1|1} poke=0x4F00010C:{0|0xFFFFFFFF|5|0xFFFFFFFE}
PON_FUNC(0x000DD6CA) BOOL CAudioManBankBack::batchWaveLoadBegin() {
    if (!m_isSetup)
        return FALSE;
    if (m_batchCount == 0xFFFFFFFF) {
        RimTrace("CAudioManBankBack::batchWaveLoadBegin():  Batching count is maxed at %u!\n", m_batchCount);
        return FALSE;
    }
    m_batchCount++;
    m_batchState = BATCH_COLLECTING;
    return TRUE;
}

// The last end of nested batches starts the header pass.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1|1|1} poke=0x4F00010C:{0|1|2|0|1}
// PON_TEST: poke=0x4F000108:{1|1|0|2|1}
PON_FUNC(0x000DD6F3) BOOL CAudioManBankBack::batchWaveLoadEnd() {
    if (!m_isSetup)
        return FALSE;
    if (m_batchCount == 0 || m_batchState != BATCH_COLLECTING) {
        RimTrace("CAudioManBankBack::batchWaveLoadEnd():  We aren't batching to begin with!\n");
        return FALSE;
    }
    if (m_batchCount == 1)
        m_batchState = BATCH_HEADERS;
    m_batchCount--;
    return TRUE;
}

// Every voice type's buffer format at 44.1 kHz (3D voices are mono).
// PON_TEST: conv=thiscall ret=int stub=0x000DD536:{1} stub=0x000DD585:{1} stub=0x000DD5D4:{1}
PON_FUNC(0x000DD728) BOOL CAudioManBankBack::setupFormats() {
    setupFormatMono(NP3_SAMPLE_RATE, &m_format3D);
    setupFormatMono(NP3_SAMPLE_RATE, &m_formatMono);
    setupFormatStereo(NP3_SAMPLE_RATE, &m_formatStereo);
    setupFormatSurround(NP3_SAMPLE_RATE, &m_formatSurround);
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|3},{0|2|5|6|7} ret=ptr poke=0x4F0002FC:{0|0x40500100}
// PON_TEST: poke=0x4F000300:{0x40500100|0} poke=0x4F000308:0x40500100 poke=0x4F00030C:{0|6|6}
// PON_TEST: poke=0x4F000310:{6|0|6} poke=0x4F000318:{5|8} poke=0x40500114:{0|1|2} poke=0x40500124:{1|0}
// PON_TEST: poke=0x40500134:{1|2} poke=0x4050013C:{0|1}
PON_FUNC(0x000DD765) CAudioManWaveHeader* CAudioManBankBack::getHeader(u32 source, u32 sample) {
    CAudioManWaveHeader* headers = m_headers[source];
    if (headers && sample < m_headerCounts[source] && headers[sample].m_channels != 0)
        return &headers[sample];
    return NULL;
}

// The wave shut down and taken off the list.
// PON_TEST: conv=thiscall args=int ret=int use=bank poke=0x40500100:0x00297450 stub=0x000E2B80:{0|1}
// PON_TEST: stub=0x000DA377:{0|1}
PON_FUNC(0x000DD792) BOOL CAudioManBankBack::removeWave(s32 handle) {
    CChain<CAudioManWaveBack>* waves = opaque(&m_waves);
    (*waves)[handle]->shutdown();
    if (!waves->remove(handle, NULL)) {
        RimTrace("CAudioManBankBack::removeWave():  Failed to remove Wave from list!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int,{0|1|2|3} ret=int use=bank poke=0x40500100:0x0029597C stub=0x000E0851:{0|1}
// PON_TEST: stub=0x000DAAAD:{0|1}
PON_FUNC(0x000DD7D2) BOOL CAudioManBankBack::removeVoice(s32 index, u32 type) {
    CChain<CAudioManVoiceBack>* voices = opaque(getVoices(type));
    (*voices)[index]->shutdown();
    if (!voices->remove(index, NULL)) {
        RimTrace("CAudioManBankBack::removeVoice():  Failed to remove Voice from list!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=bank stub=0x00117B6A:{1|1|1|0}
PON_FUNC(0x000DD81A) BOOL CAudioManBankBack::updateVoiceBuffers() {
    for (u32 i = 0; i < m_numBuffers; i++) {
        if (!m_buffers[i].update()) {
            RimTrace("CAudioManBankBack::updateVoiceBuffers():  Failed to update Voice Buffer!\n");
            return FALSE;
        }
    }
    return TRUE;
}

// ==== CSingleton<CAudioManBankBack> ===============================================================

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000DD85B) CSingleton<CAudioManBankBack>::CSingleton() {}

// 0x000DD86D: inline, so that ~CAudioManBankBack inlines it as MSVC did; its
// out-of-line copy is a generated function. The empty statement keeps clang
// from skipping the vptr store.
template <> inline __attribute__((used)) CSingleton<CAudioManBankBack>::~CSingleton() {
    ;
}

void __thiscall CSingleton_BankBack_Dtor_000DD86D(void* self);
PON_REF(0x000DD86D, &CSingleton_BankBack_Dtor_000DD86D);

// ==== NP3New / NP3Delete and vector deleting destructors ==========================================

// `p = count ? new CAudioManVoiceBuffer[count] : new CAudioManVoiceBuffer`.
// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x000DD878) void NP3New<CAudioManVoiceBuffer>(CAudioManVoiceBuffer*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CAudioManVoiceBuffer_Ctor_000E19A0,
                         (void*)&CAudioManVoiceBuffer_Dtor_000E1DFF);
}

// `p = count ? new CAudioManWaveHeader[count] : new CAudioManWaveHeader`
// (NoisePilot3's class operators).
// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100} stub=0x000E408B:{0|0x40800100}
template <> PON_FUNC(0x000DD917) void NP3New<CAudioManWaveHeader>(CAudioManWaveHeader*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CAudioManWaveHeader_Ctor_000E4077,
                         (void*)&CAudioManWaveHeader_Dtor_00023ECD);
}

// Slot 0 of the CSingleton<CAudioManBankBack> vftable (compiler-generated).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
template <> PON_FUNC(0x000DD9B5) void* CSingleton<CAudioManBankBack>::scalarDeletingDestructor(u32 flags) {
    CSingleton_BankBack_Dtor_000DD86D(this);
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
PON_FUNC(0x000DD9D1) void* CAudioManWaveHeader::vectorDeletingDestructor(u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)this - 1;
        eh_vector_destructor_iterator_001F92F8(this, sizeof(*this), *cookie, (void*)&CAudioManWaveHeader_Dtor_00023ECD);
        if (flags & 1)
            CAudioManWaveHeader::operator delete[](cookie);
        return cookie;
    }
    this->~CAudioManWaveHeader();
    if (flags & 1)
        CAudioManWaveHeader::operator delete(this);
    return this;
}

// Slot 0 of the CAudioManVoiceBuffer vftable.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
PON_FUNC(0x000DDA1C) void* CAudioManVoiceBuffer::vectorDeletingDestructor(u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)this - 1;
        eh_vector_destructor_iterator_001F92F8(this, sizeof(*this), *cookie, (void*)&CAudioManVoiceBuffer_Dtor_000E1DFF);
        if (flags & 1)
            CHeapBase::operator delete[](cookie);
        return cookie;
    }
    this->CAudioManVoiceBuffer::~CAudioManVoiceBuffer();
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}

// ==== CAudioManBankBack (2/3) ======================================================================

// A voice handle counts over the set-up voice lists in type order.
// PON_TEST: conv=thiscall args={0|1|3|5|9},0x40000100 ret=int use=bank stub=0x000DAFC1:{2|4|3}
// PON_TEST: stub=0x000DAA09:{0|1|1} out=0x000DAA09:1:{0x40500100}
PON_FUNC(0x000DDA67) BOOL CAudioManBankBack::getVoice(u32 voice, CAudioManVoiceBack** out) {
    if (!m_isSetup)
        return FALSE;
    *out = NULL;
    u32 type;
    for (type = 0; type <= 3; type++) {
        CChain<CAudioManVoiceBack>* voices = getVoices(type);
        u32 capacity = voices->m_isSetup == 1 ? voices->getCapacity() : 0;
        if (voice < capacity)
            break;
        voice -= capacity;
    }
    if (!opaque(getVoices(type))->get(voice, out)) {
        RimTrace("CAudioManBankBack::getVoice():  Failed to get Voice!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int,int ret=int use=bank use=voice stub=0x000E0B2D:{0|1}
PON_FUNC(0x000DDADB) BOOL CAudioManBankBack::setVoiceGain(u32 voice, s32 gain) {
    CAudioManVoiceBack* v = NULL;
    if (!m_isSetup)
        return FALSE;
    const char* failure;
    if (!getVoice(voice, &v))
        failure = "CAudioManBankBack::setVoiceGain():  Failed to get Voice!\n";
    else if (!v->setGain(gain))
        failure = "CAudioManBankBack::setVoiceGain():  Failed to set Voice's gain!\n";
    else
        return TRUE;
    RimTrace(failure);
    return FALSE;
}

// PON_TEST: conv=thiscall args=int,int ret=int use=bank use=voice stub=0x000E0B95:{0|1}
PON_FUNC(0x000DDB25) BOOL CAudioManBankBack::setVoicePitch(u32 voice, s32 pitch) {
    CAudioManVoiceBack* v = NULL;
    if (!m_isSetup)
        return FALSE;
    const char* failure;
    if (!getVoice(voice, &v))
        failure = "CAudioManBankBack::setVoicePitch():  Failed to get Voice!\n";
    else if (!v->setPitch(pitch))
        failure = "CAudioManBankBack::setVoicePitch():  Failed to set Voice's pitch!\n";
    else
        return TRUE;
    RimTrace(failure);
    return FALSE;
}

// PON_TEST: conv=thiscall args=int,int ret=int use=bank use=voice stub=0x000E0788:{0|1}
PON_FUNC(0x000DDB6F) BOOL CAudioManBankBack::setVoicePan(u32 voice, s32 pan) {
    CAudioManVoiceBack* v = NULL;
    if (!m_isSetup)
        return FALSE;
    const char* failure;
    if (!getVoice(voice, &v))
        failure = "CAudioManBankBack::setVoicePan():  Failed to get Voice!\n";
    else if (!v->setPan(pan))
        failure = "CAudioManBankBack::setVoicePan():  Failed to set Voice's pan!\n";
    else
        return TRUE;
    RimTrace(failure);
    return FALSE;
}

// PON_TEST: conv=thiscall args=int,int ret=int use=bank use=voice stub=0x000E0794:{0|1}
PON_FUNC(0x000DDBB9) BOOL CAudioManBankBack::setVoiceReverbWetness(u32 voice, s32 wetness) {
    CAudioManVoiceBack* v = NULL;
    if (!m_isSetup)
        return FALSE;
    const char* failure;
    if (!getVoice(voice, &v))
        failure = "CAudioManBankBack::setVoiceReverbWetness():  Failed to get Voice!\n";
    else if (!v->setReverbWetness(wetness))
        failure = "CAudioManBankBack::setVoiceReverbWetness():  Failed to set Voice's reverb wetness!\n";
    else
        return TRUE;
    RimTrace(failure);
    return FALSE;
}

// PON_TEST: conv=thiscall args=int,ptr ret=int use=bank use=voice stub=0x000E0C45:{0|1}
PON_FUNC(0x000DDC03) BOOL CAudioManBankBack::setVoicePosition(u32 voice, const CAudioManVector* position) {
    CAudioManVoiceBack* v = NULL;
    if (!m_isSetup)
        return FALSE;
    const char* failure;
    if (!getVoice(voice, &v))
        failure = "CAudioManBankBack::setVoicePosition():  Failed to get Voice!\n";
    else if (!v->setPosition(position))
        failure = "CAudioManBankBack::setVoicePosition():  Failed to set Voice's position!\n";
    else
        return TRUE;
    RimTrace(failure);
    return FALSE;
}

// PON_TEST: conv=thiscall args=int,float,float ret=int use=bank use=voice stub=0x000E0CE3:{0|1}
PON_FUNC(0x000DDC4D) BOOL CAudioManBankBack::setVoiceMinMaxDistance(u32 voice, f32 minDistance, f32 maxDistance) {
    CAudioManVoiceBack* v = NULL;
    if (!m_isSetup)
        return FALSE;
    const char* failure;
    if (!getVoice(voice, &v))
        failure = "CAudioManBankBack::setVoiceMinMaxDistance():  Failed to get Voice!\n";
    else if (!v->setMinMaxDistance(minDistance, maxDistance))
        failure = "CAudioManBankBack::setVoiceMinMaxDistance():  Failed to set Voice's min/max distances!\n";
    else
        return TRUE;
    RimTrace(failure);
    return FALSE;
}

// PON_TEST: conv=thiscall args=int,ptr ret=int use=bank use=voice stub=0x000E0DB0:{0|1}
PON_FUNC(0x000DDCA3) BOOL CAudioManBankBack::setVoiceVelocity(u32 voice, const CAudioManVector* velocity) {
    CAudioManVoiceBack* v = NULL;
    if (!m_isSetup)
        return FALSE;
    const char* failure;
    if (!getVoice(voice, &v))
        failure = "CAudioManBankBack::setVoiceVelocity():  Failed to get Voice!\n";
    else if (!v->setVelocity(velocity))
        failure = "CAudioManBankBack::setVoiceVelocity():  Failed to set Voice's velocity!\n";
    else
        return TRUE;
    RimTrace(failure);
    return FALSE;
}

// PON_TEST: conv=thiscall args=int,int,int,int,int,int,int ret=int use=bank use=voice stub=0x000E0E4E:{0|1}
PON_FUNC(0x000DDCED) BOOL CAudioManBankBack::setVoiceChannelGains(u32 voice, s32 frontLeft, s32 frontRight,
                                                                 s32 center, s32 lfe, s32 backLeft,
                                                                 s32 backRight) {
    CAudioManVoiceBack* v = NULL;
    if (!m_isSetup)
        return FALSE;
    const char* failure;
    if (!getVoice(voice, &v))
        failure = "CAudioManBankBack::setVoiceChannelGains():  Failed to get Voice!\n";
    else if (!v->setChannelGains(frontLeft, frontRight, center, lfe, backLeft, backRight))
        failure = "CAudioManBankBack::setVoiceChannelGains():  Failed to set Voice channel gains!\n";
    else
        return TRUE;
    RimTrace(failure);
    return FALSE;
}

// One buffer per voice (m_numBuffers), set up in type order with the type's
// format.
// PON_TEST: conv=thiscall args={0|1|2},{0|1|2},{0|1},{0|1|2} ret=int seeds=128 poke=0x4F000174:0x40600100
// PON_TEST: poke=0x4F000420:{0|7} stub=0x000E1E37:{1|1|1|1|1|1|1|0}
PON_FUNC(0x000DDD46) BOOL CAudioManBankBack::setupVoiceBuffers(u32 num3D, u32 numMono, u32 numStereo,
                                                              u32 numSurround) {
    NP3New(m_buffers, m_numBuffers);
    u32 n = 0;
    u32 i;
    for (i = 0; i < num3D; i++, n++)
        if (!m_buffers[n].setup(CAudioManVoice::TYPE_3D, &m_format3D))
            goto failed;
    for (i = 0; i < numMono; i++, n++)
        if (!m_buffers[n].setup(CAudioManVoice::TYPE_2D_MONO, &m_formatMono))
            goto failed;
    for (i = 0; i < numStereo; i++, n++)
        if (!m_buffers[n].setup(CAudioManVoice::TYPE_2D_STEREO, &m_formatStereo))
            goto failed;
    for (i = 0; i < numSurround; i++, n++)
        if (!m_buffers[n].setup(CAudioManVoice::TYPE_2D_SURROUND, &m_formatSurround))
            goto failed;
    return TRUE;
failed:
    RimTrace("CAudioManBankBack::setupVoiceBuffers():  Failed to setup Voice Buffer!\n");
    return FALSE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000174:{0|0x40600100} poke=0x4F000420:{0|3}
PON_FUNC(0x000DDE49) BOOL CAudioManBankBack::shutdownVoiceBuffers() {
    for (u32 i = 0; i < m_numBuffers; i++)
        m_buffers[i].shutdown();
    NP3Delete(m_buffers, TRUE);
    return TRUE;
}

// Appends a copy of the wave; a failed append is undone.
// PON_TEST: conv=thiscall args=ptr,0x40000100 ret=int use=bank stub=0x000F18C8:{0|0|1} out=0x000F18C8:1:{-1|3}
// PON_TEST: stub=0x000DD792:{1}
PON_FUNC(0x000DDE84) BOOL CAudioManBankBack::addWave(const CAudioManWaveBack* wave, s32* handle) {
    s32 added = -1;
    BOOL ok = FALSE;
    if (opaque(&m_waves)->append(wave, &added)) {
        *handle = added;
        ok = TRUE;
    } else {
        RimTrace("CAudioManBankBack::addWave():  Failed to add Wave to list!\n");
        if (added != -1)
            removeWave(added);
    }
    return ok;
}

// PON_TEST: conv=thiscall args=ptr,{0|1|2|3},0x40000100 ret=int use=bank stub=0x000F18C8:{0|0|1}
// PON_TEST: out=0x000F18C8:1:{-1|3} stub=0x000DD7D2:{1}
PON_FUNC(0x000DDED6) BOOL CAudioManBankBack::addVoice(const CAudioManVoiceBack* voice, u32 type, s32* index) {
    s32 added = -1;
    BOOL ok = FALSE;
    if (opaque(getVoices(type))->append(voice, &added)) {
        *index = added;
        ok = TRUE;
    } else {
        RimTrace("CAudioManBankBack::addVoice():  Failed to add Voice to list!\n");
        if (added != -1)
            removeVoice(added, type);
    }
    return ok;
}

// (Unlike getVoice, every list's capacity counts here, set up or not.)
// PON_TEST: conv=thiscall args={0|1|3|5|9|20} ret=int stub=0x000DAFC1:{2|4|3|0} stub=0x000DD7D2:{0|1}
PON_FUNC(0x000DDF32) BOOL CAudioManBankBack::removeVoiceByHandle(u32 voice) {
    u32 type;
    for (type = 0; type <= 3; type++) {
        u32 capacity = getVoices(type)->getCapacity();
        if (voice < capacity)
            break;
        voice -= capacity;
    }
    return removeVoice(voice, type);
}

// isFull(): no growth step and every link in use.
// PON_TEST: conv=thiscall ret=int poke=0x4F00011C:{0|0|0|2} poke=0x4F000104:{0|1|1}
// PON_TEST: poke=0x4F000124:0x4F000100 poke=0x4F00010C:{0|5} stub=0x000DA88B:{0|5}
template <> PON_FUNC(0x000DDF6A) BOOL CChain<CAudioManWaveBack>::isFull() const {
    return m_growBy == 0 && getCount() == getCapacity();
}

// PON_TEST: args=ptr,{0|1|2} ret=void poke=0x40000100:{0|0x40800100}
template <> PON_FUNC(0x000DDF91) void NP3Delete<CAudioManWaveHeader>(CAudioManWaveHeader*& p, BOOL array) {
    if (p) {
        if (!array)
            delete p;
        else
            p->vectorDeletingDestructor(3);
        CHeap::trackFree(p);
        p = NULL;
    }
}

// A voice of the list the wave fits (3D: mono waves only; 2D: by channel
// count) for the wave: a default voice appended, then set up with its handle
// (the index plus the capacities of the set-up lists before it). The first
// argument is not read.
// PON_TEST: conv=thiscall args=int,int,{0|1|2} ret=int seeds=128 use=bank execute=0x000E0556
// PON_TEST: poke=0x40500100:0x00297450 poke=0x4050011C:0x40510000 poke=0x40510004:{1|2|6|1|0}
// PON_TEST: stub=0x000DA2D9:{0|1|1|1|1|1} out=0x000DA2D9:1:{0x40500100} stub=0x000DD4B5:{0|1|1|1}
// PON_TEST: stub=0x000E3987:{1} out=0x000E3987:1:{1|2|3|0} stub=0x000DDED6:{0|1|1|1}
// PON_TEST: out=0x000DDED6:2:{2|0} stub=0x000DAA09:{0|1|1} out=0x000DAA09:1:{0x40700100}
// PON_TEST: poke=0x40700100:0x0029597C stub=0x000DAFC1:{3|5} stub=0x000E1300:{0|1|1} stub=0x000E0851:{1}
// PON_TEST: stub=0x000DD7D2:{1} stub=0x000E090A:{1}
PON_FUNC(0x000DDFC9) BOOL CAudioManBankBack::captureVoice(s32 voice, s32 wave, BOOL is3D) {
    CAudioManWaveBack* target = NULL;
    CAudioManVoiceBack tmp;
    s32 index = -1;
    CAudioManVoiceBack* v = NULL;
    BOOL result = FALSE;
    s32 type = CAudioManVoice::TYPE_2D_MONO;
    if (!m_isSetup)
        return FALSE;
    CChain<CAudioManWaveBack>* waves = opaque(&m_waves);
    const char* failure;
    if (!waves->get(wave, &target) || !waves->get(wave, &target)) {
        failure = "CAudioManBankBack::captureVoice():  Failed to grab target Wave!\n";
    } else if (!target->getIsLoaded()) {
        failure = "CAudioManBankBack::captureVoice():  Target Wave is not loaded!\n";
    } else {
        u32 channels = target->m_header->m_channels;
        if (is3D == TRUE) {
            if (channels != 1) {
                failure = "CAudioManBankBack::captureVoice():  Cannot play multi-channel Waves on 3D Voices!\n";
                goto failed;
            }
            type = CAudioManVoice::TYPE_3D;
        } else {
            Get2DVoiceTypeForChannelCount(channels, &type);
        }
        if (!getVoices(type)->m_isSetup) {
            failure = "CAudioManBankBack::captureVoice():  No Voices of this type!\n";
        } else if (!addVoice(&tmp, type, &index)) {
            failure = "CAudioManBankBack::captureVoice():  Failed to add Voice!\n";
        } else if (opaque(getVoices(type))->get(index, &v)) {
            s32 handle = index;
            for (u32 t = 0; t < (u32)type; t++) {
                CChain<CAudioManVoiceBack>* voices = getVoices(t);
                handle += voices->m_isSetup == 1 ? voices->getCapacity() : 0;
            }
            if (v->setup(handle, wave, type)) {
                result = TRUE;
                return result;
            }
            failure = "CAudioManBankBack::captureVoice():  Failed to setup Voice!\n";
        } else {
            RimTrace("CAudioManBankBack::captureVoice():  Failed to grab new Voice!\n");
            if (v)
                v->shutdown();
            if (index != -1)
                removeVoice(index, type);
            return result;
        }
    }
failed:
    RimTrace(failure);
    return FALSE;
}

// The voice's buffer reset, then the voice removed.
// PON_TEST: conv=thiscall args=int ret=int use=bank use=voice stub=0x000DD4FE:{0|1|1|1}
// PON_TEST: out=0x000DD4FE:1:{0x40600100} stub=0x000E1D9B:{0|1|1} stub=0x000DDF32:{0|1}
PON_FUNC(0x000DE17B) BOOL CAudioManBankBack::releaseVoice(u32 voice) {
    CAudioManVoiceBack* v = NULL;
    if (!m_isSetup)
        return FALSE;
    const char* failure;
    if (!getVoice(voice, &v)) {
        failure = "CAudioManBankBack::releaseVoice():  Failed to get target Voice!\n";
    } else {
        CAudioManVoiceBuffer* buffer = NULL;
        if (!getVoiceBuffer(voice, &buffer))
            failure = "CAudioManBankBack::releaseVoice():  Failed to get Voice Buffer!\n";
        else if (!buffer->reset(TRUE))
            failure = "CAudioManBankBack::releaseVoice():  Failed to reset Voice Buffer!\n";
        else if (!removeVoiceByHandle(voice))
            failure = "CAudioManBankBack::releaseVoice():  Failed to remove Voice!\n";
        else
            return TRUE;
    }
    RimTrace(failure);
    return FALSE;
}

// Every voice's buffer gets the voice's reverb wetness plus the global one,
// clamped to -8000..0 mB.
// PON_TEST: conv=thiscall args={0|-100|-8000|100|1} ret=int use=bank stub=0x00013833:{-1|2}
// PON_TEST: stub=0x000DAFDA:{5|-1} poke=0x40500108:{0|3} poke=0x40500178:{0|-500|-7999|200|0x80000000}
// PON_TEST: stub=0x000DD4FE:{1|1|1|1|1|0} out=0x000DD4FE:1:{0x40600100} stub=0x000E1BB5:{1|1|1|1|1|0}
PON_FUNC(0x000DE1FB) BOOL CAudioManBankBack::updateVoiceReverb(s32 wetness) {
    CAudioManVoiceBuffer* buffer = NULL;
    for (u32 type = 0; type <= 3; type++) {
        CChain<CAudioManVoiceBack>* voices = getVoices(type);
        if (!voices->m_isSetup)
            continue;
        for (s32 i = voices->getFirst(); i != -1; i = voices->getNext(i)) {
            CAudioManVoiceBack* v = (*opaque(voices))[i];
            s32 sum = v->m_reverbWetness + wetness;
            s32 gain;
            if (sum < -8000) {
                gain = -8000;
            } else {
                gain = sum;
                if (sum > 0)
                    gain = 0;
            }
            if (!getVoiceBuffer(v->m_index, &buffer)) {
                RimTrace("CAudioManBankBack::updateVoiceReverb():  Failed to get Voice Buffer!\n");
                return FALSE;
            }
            if (!buffer->setGainReverb(gain)) {
                RimTrace("CAudioManBankBack::updateVoiceReverb():  Failed to set Voice Buffer reverb gain!\n");
                return FALSE;
            }
        }
    }
    return TRUE;
}

// Carries out the voices' play / stop / stopped commands.
// PON_TEST: conv=thiscall ret=int use=bank stub=0x00013833:{-1|2} stub=0x000DAFDA:{5|-1}
// PON_TEST: poke=0x40500124:{0|1|2|4|7|0x100} stub=0x000E07AB:{1} stub=0x000E1480:{1} stub=0x000E07BC:{1}
// PON_TEST: stub=0x000E07CA:{1} stub=0x000E148E:{1} stub=0x000E07DB:{1} stub=0x000EC337:{1} stub=0x000E07E9:{1}
PON_FUNC(0x000DE2AA) BOOL CAudioManBankBack::triggerVoices() {
    if (!m_isSetup)
        return FALSE;
    for (u32 type = 0; type < NUM_VOICE_TYPES; type++) {
        CChain<CAudioManVoiceBack>* voices = getVoices(type);
        if (!voices->m_isSetup)
            continue;
        for (s32 i = voices->getFirst(); i != -1; i = voices->getNext(i)) {
            CAudioManVoiceBack* v = (*opaque(voices))[i];
            if ((u8)(v->m_commands & CAudioManVoiceBack::COMMAND_PLAY) == CAudioManVoiceBack::COMMAND_PLAY) {
                v->startPlaying();
                v->startBuffer();
                v->clearPlayCommand();
            }
            if ((u8)(v->m_commands & CAudioManVoiceBack::COMMAND_STOP) == CAudioManVoiceBack::COMMAND_STOP) {
                v->startStopping();
                v->stopBuffer();
                v->clearStopCommand();
            }
            if ((u8)(v->m_commands & CAudioManVoiceBack::COMMAND_STOPPED) == CAudioManVoiceBack::COMMAND_STOPPED) {
                // Two calls whose results are not used (left from a check
                // compiled out?).
                v->getIsBackSetup();
                v->getIsBackSetup();
                v->startFinishing();
            }
        }
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=bank stub=0x00013833:{-1|2} stub=0x000DAFDA:{5|-1}
// PON_TEST: poke=0x40500100:0x0029597C stub=0x000E18E0:{1|1|1|0}
PON_FUNC(0x000DE357) BOOL CAudioManBankBack::updateVoices() {
    for (u32 type = 0; type <= 3; type++) {
        CChain<CAudioManVoiceBack>* voices = getVoices(type);
        if (!voices->m_isSetup)
            continue;
        for (s32 i = voices->getFirst(); i != -1; i = voices->getNext(i)) {
            if (!(*opaque(voices))[i]->update()) {
                RimTrace("CAudioManBankBack::updateVoices():  Failed to update Voice!\n");
                return FALSE;
            }
        }
    }
    return TRUE;
}

// Checks that a source file can be read. A file starting with -1 has a header
// table (word 1: its size; then 12-byte entries: sample index, wave header)
// that is preloaded into the source's header array (shared with the sharee
// source when that one has an array; then the file may not hold more
// entries than it).
// PON_TEST: conv=thiscall args={0|2|3},0x40000100,{-1|1|0},0x40100100 ret=int seeds=384
// PON_TEST: poke=0x4F0002FC:{0|0x40400100} poke=0x4F000300:{0x40400100|0} poke=0x4F00030C:{2|9}
// PON_TEST: poke=0x4F000310:{0|4} poke=0x4F0002F8:{0|0x40A00000} poke=0x0030ACCC:0x40900100 stub=0x000D92ED:{1}
// PON_TEST: stub=0x000F2686:{1|1|0} out=0x000F2686:4:{0xFFFFFFFF|36|0xFFFFFFFF|7|24|0|12}
// PON_TEST: stub=0x000EF426:{1} out=0x000EF426:1:{1|1|0} stub=0x000DD917:{1} out=0x000DD917:0:{0x40400200}
// PON_TEST: stub=0x000C7D32:{1} out=0x000C7D32:0:{0x40C00000} poke=0x40C00000:{0|1|0xFFFFFFFF}
// PON_TEST: poke=0x40C0000C:{0xFFFFFFFF|1} stub=0x000E3A19:{1} execute=0x000F07F4
PON_FUNC(0x000DE3B2) BOOL CAudioManBankBack::verifySource(u32 source, const char* name, s32 sharee, BOOL* verified) {
    s32 tag = 0;
    *verified = FALSE;
    RimTrace("CAudioManBankBack::verifySource():  Verifying %s (index %u, sharee %u)...\n", name, source, sharee);
    if (!bankDiskMan()->requestRead(10, name, 0, 0, &tag, 4, 2, NULL, NULL, 0, NULL))
        goto readFailed;
    if (tag == -1) {
        s32 sample = -1;
        u32 tableSize = 0;
        BOOL possible = FALSE;
        BOOL ok = FALSE;
        if (!bankDiskMan()->requestRead(10, name, 4, 0, &tableSize, 4, 2, NULL, NULL, 0, NULL))
            goto readFailed;
        u32 numHeaders = tableSize / 12;
        u32 offset = 8;
        if (sharee != -1 && m_headers[sharee]) {
            m_headers[source] = m_headers[sharee];
            m_headerCounts[source] = m_headerCounts[sharee];
        }
        CAudioManWaveHeader** slot = &m_headers[source];
        if (*slot) {
            if (numHeaders > m_headerCounts[source]) {
                RimTrace("CAudioManBankBack::verifySource():  File %s has %u headers, but only %u can be preloaded!\n",
                         name, numHeaders, m_headerCounts[source]);
                return FALSE;
            }
        } else {
            CHeap::getIsAllocationPossible(numHeaders * sizeof(CAudioManWaveHeader) + 4, &possible);
            if (!possible) {
                RimTrace("CAudioManBankBack::verifySource():  Not enough memory for header array!\n");
                return FALSE;
            }
            NP3New(*slot, numHeaders);
            m_headerCounts[source] = numHeaders;
        }
        CAudioManWaveHeader* headers = *slot;
        CHeap::getIsAllocationPossible(NP3_LOAD_BUFFER_SIZE, &possible);
        if (!possible) {
            RimTrace("CAudioManBankBack::verifySource():  Not enough memory for load buffer!\n");
        } else {
            NP3New<u8>(m_loadBuffer, NP3_LOAD_BUFFER_SIZE);
            memset(m_loadBuffer, 0, NP3_LOAD_BUFFER_SIZE);
            u32 position = NP3_LOAD_BUFFER_SIZE;
            for (u32 i = 0; i < numHeaders; i++) {
                if (position >= NP3_LOAD_BUFFER_SIZE) {
                    if (!bankDiskMan()->requestRead(10, name, offset, 0, m_loadBuffer, NP3_LOAD_BUFFER_SIZE, 2, NULL,
                                                    NULL, 0, NULL)) {
                        RimTrace("CAudioManBankBack::verifySource():  Failed to read headers from %s!\n", name);
                        goto release;
                    }
                    offset += NP3_LOAD_BUFFER_SIZE;
                    position = 0;
                }
                NP3_MemCopy(&sample, m_loadBuffer + position, 4);
                position += 4;
                if (sample != -1)
                    NP3_MemCopy(&headers[sample], m_loadBuffer + position, sizeof(CAudioManWaveHeader));
                position += sizeof(CAudioManWaveHeader);
            }
            ok = TRUE;
        }
    release:
        NP3Delete<u8>(m_loadBuffer, TRUE);
        if (!ok)
            return FALSE;
    }
    RimTrace("CAudioManBankBack::verifySource():  Verified!\n");
    *verified = TRUE;
    return TRUE;
readFailed:
    RimTrace("CAudioManBankBack::verifySource():  Failed to read from file %s!\n", name);
    return FALSE;
}

// Runs every wave (a batch pass in progress keeps the disk manager suspended
// meanwhile); waves no longer set up are removed. The header pass ends when no
// batched wave is still loading its header, the body pass after one update.
// PON_TEST: conv=thiscall ret=int use=bank poke=0x4F000108:{0|2|3|4|5|1} poke=0x0030ACCC:0x40900100
// PON_TEST: stub=0x000D92ED:{1} stub=0x000F0959:{1} stub=0x00013833:{-1|2} stub=0x000DA8A4:{5|-1}
// PON_TEST: poke=0x40500100:0x00297450 poke=0x40500104:{0x100|0x500|0|0x400} poke=0x40500114:{2|1|2}
// PON_TEST: stub=0x000E316A:{0|1|1} stub=0x000DD792:{1}
PON_FUNC(0x000DE61F) BOOL CAudioManBankBack::updateWaves() {
    u32 loading = 0;
    BOOL suspended = FALSE;
    if (m_batchState == BATCH_HEADERS) {
        bankDiskMan()->suspend(TRUE);
        m_batchState = BATCH_HEADERS_LOADING;
        suspended = TRUE;
    } else if (m_batchState == BATCH_BODIES) {
        bankDiskMan()->suspend(TRUE);
        m_batchState = BATCH_BODIES_LOADING;
        suspended = TRUE;
    }
    for (s32 i = m_waves.getFirst(); i != -1;) {
        CAudioManWaveBack* wave = (*opaque(&m_waves))[i];
        if (!wave->update())
            RimTrace("CAudioManBankBack::updateWaves():  Failed to update Wave!\n");
        u32 flags = wave->m_flags;
        if ((flags & CAudioManWaveBack::FLAG_BATCHED) && wave->m_state == CAudioManWaveBack::STATE_LOADING_HEADER)
            loading++;
        s32 next = m_waves.getNext(i);
        if (!(flags & CAudioManWaveBack::FLAG_BACK_SETUP))
            removeWave(i);
        i = next;
    }
    if (m_batchState == BATCH_HEADERS_LOADING) {
        if (loading == 0)
            m_batchState = BATCH_BODIES;
    } else if (m_batchState == BATCH_BODIES_LOADING) {
        m_batchState = BATCH_NONE;
    }
    if (suspended == TRUE)
        bankDiskMan()->suspend(FALSE);
    return TRUE;
}

// Slot 2: every wave and voice removed, the lists and the buffers shut down,
// the header arrays freed (once each when shared), the sources forgotten.
// PON_TEST: conv=thiscall ret=int stub=0x00013833:{-1|2} stub=0x000DA8A4:{5|-1} stub=0x000DAFDA:{5|-1}
// PON_TEST: stub=0x000DD792:{1} stub=0x000DD7D2:{1} stub=0x000D954E:{1} stub=0x000D9590:{1} stub=0x000DDE49:{1}
// PON_TEST: poke=0x4F0002FC:{0|0x40400100} poke=0x4F000300:{0x40400100|0} poke=0x4F000304:{0x40400200|0x40400100}
// PON_TEST: poke=0x4F000308:{0x40400100|0x40400300} stub=0x000DDF91:{1} stub=0x000E3A19:{1}
PON_FUNC(0x000DE729) BOOL CAudioManBankBack::shutdown() {
    for (s32 i = m_waves.getFirst(); i != -1;) {
        s32 next = m_waves.getNext(i);
        removeWave(i);
        i = next;
    }
    m_waves.shutdown();
    for (u32 type = 0; type <= 3; type++) {
        CChain<CAudioManVoiceBack>* voices = getVoices(type);
        for (s32 i = voices->getFirst(); i != -1;) {
            s32 next = voices->getNext(i);
            removeVoice(i, type);
            i = next;
        }
        voices->shutdown();
    }
    shutdownVoiceBuffers();
    for (u32 s = 0; s < NUM_SOURCES; s++) {
        if (m_headers[s]) {
            for (u32 t = s + 1; t < NUM_SOURCES; t++)
                if (m_headers[t] == m_headers[s])
                    m_headers[t] = NULL;
            NP3Delete(m_headers[s], TRUE);
        }
    }
    for (u32 s = 0; s < NUM_SOURCES; s++)
        m_headerCounts[s] = 0;
    NP3Delete<u8>(m_loadBuffer, TRUE);
    m_batchState = BATCH_NONE;
    m_batchCount = 0;
    for (u32 s = 0; s < NUM_SOURCES; s++)
        m_sources[s][0] = '\0';
    m_numBuffers = 0;
    m_memoryUsed = 0;
    m_isSetup = 0;
    return TRUE;
}

// Slot 3. (The voice buffers' message names CAudioManVoiceBack.)
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1|1|1} stub=0x000DE61F:{0|1|1|1}
// PON_TEST: stub=0x000DD81A:{0|1|1} stub=0x000DE357:{0|1}
PON_FUNC(0x000DE83D) BOOL CAudioManBankBack::update() {
    if (!m_isSetup)
        return FALSE;
    const char* failure;
    if (!updateWaves())
        failure = "CAudioManBankBack::update():  Failed to update Waves!\n";
    else if (!updateVoiceBuffers())
        failure = "CAudioManVoiceBack::update():  Failed to update Voice Buffers!\n";
    else if (!updateVoices())
        failure = "CAudioManBankBack::update():  Failed to update Voices!\n";
    else
        return TRUE;
    RimTrace(failure);
    return FALSE;
}

// A source's file name (source 1 is taken unchecked).
// PON_TEST: conv=thiscall args={0|1|2|3},{0x40000100|0x00296900},{-1|0} ret=int poke=0x4F000104:{1|1|1|0}
// PON_TEST: poke=0x40000100:0x6C6C6966 poke=0x40000104:0x00000065 stub=0x000DE3B2:{0|1|1|1}
// PON_TEST: out=0x000DE3B2:3:{0|1|1}
PON_FUNC(0x000DE887) BOOL CAudioManBankBack::setFilenameSource(u32 source, const char* name, s32 sharee) {
    BOOL verified = FALSE;
    if (!m_isSetup)
        return FALSE;
    if (strlen(name) >= SOURCE_NAME_SIZE) {
        RimTrace("CAudioManBankBack::setFilenameSource():  Filename %s is too long!\n", name);
        return FALSE;
    }
    if (source != NP3_SOURCE_GLOBAL) {
        if (!verifySource(source, name, sharee, &verified)) {
            RimTrace("CAudioManBankBack::setFilenameSource():  Failed to verify source file %s exists!\n", name);
            return FALSE;
        }
        if (!verified) {
            RimTrace("CAudioManBankBack::setFilenameSource():  Source file %s does not exist!\n", name);
            return FALSE;
        }
    }
    strcpy(m_sources[source], name);
    return TRUE;
}

// ==== CAudioManBankBack (3/3) ======================================================================

// PON_TEST: conv=thiscall ret=ptr stub=0x000DC9A6:this
PON_FUNC(0x000DE914) CAudioManBankBack::CAudioManBankBack() {
    eh_vector_constructor_iterator_001F93BA(m_voiceStorage, 0x34, NUM_VOICE_TYPES, (void*)&CChain_VoiceBack_Ctor_000DCC8E,
                                            (void*)&CChain_VoiceBack_Dtor_000DA9FE);
    m_isSetup = 0;
    m_batchState = BATCH_NONE;
    m_batchCount = 0;
    for (u32 s = 0; s < NUM_SOURCES; s++) {
        m_sources[s][0] = '\0';
        m_loadBuffer = NULL;
        m_headers[s] = NULL;
        m_headerCounts[s] = 0;
    }
    m_numBuffers = 0;
    m_memoryUsed = 0;
}

// Shuts down (its own shutdown(), directly); the voice lists, the wave list
// (its inline destructor) and the singleton base follow.
// PON_TEST: conv=thiscall ret=void stub=0x000DE729:{1}
PON_FUNC(0x000DE9A6) CAudioManBankBack::~CAudioManBankBack() {
    shutdown();
    eh_vector_destructor_iterator_001F92F8(m_voiceStorage, 0x34, NUM_VOICE_TYPES, (void*)&CChain_VoiceBack_Dtor_000DA9FE);
}

// Slot 1: the source file checked (and its headers preloaded), the formats,
// one buffer per voice, the wave and voice lists. Any failure after the
// argument checks shuts down again.
// (0x00296900: a 121-character message, a source name too long.)
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0x00296900},{0|8|8},{0|4|4|65},{0|2|2|129},{0|1|1|33},{0|1|1|33}
// PON_TEST: ret=int seeds=512 poke=0x4F000100:0x00294210 poke=0x4F000104:{0|0|0|1} poke=0x40000100:0x6C6C6966
// PON_TEST: poke=0x40000104:0x00000065 stub=0x000DE3B2:{0|1|1|1|1|1|1} out=0x000DE3B2:3:{0|1|1|1|1|1}
// PON_TEST: stub=0x000DD728:{0|1|1|1|1|1|1} stub=0x000DDD46:{0|1|1|1|1|1|1} stub=0x000DC1ED:{0|1|1|1|1|1|1}
// PON_TEST: stub=0x000DC324:{0|1|1} stub=0x000DE729:{1}
PON_FUNC(0x000DEA15) BOOL CAudioManBankBack::setup(const char* source, u32 numWaves, u32 num3D, u32 numMono,
                                                  u32 numStereo, u32 numSurround) {
    BOOL ok = FALSE;
    BOOL verified = FALSE;
    if (m_isSetup == 1)
        return TRUE;
    if (!numWaves) {
        RimTrace("CAudioManBankBack::setup():  Invalid number of Waves!\n");
        return FALSE;
    }
    if (num3D > 0x40 || numMono > 0x80 || numStereo > 0x20 || numSurround > 0x20) {
        RimTrace("CAudioManBankBack::setup():  Invalid number of Voices!\n");
        return FALSE;
    }
    if (strlen(source) >= SOURCE_NAME_SIZE) {
        RimTrace("CAudioManBankBack::setup():  Source filename (%s) is too long!\n", source);
        return FALSE;
    }
    for (u32 s = 0; s < NUM_SOURCES; s++) {
        m_headers[s] = NULL;
        m_headerCounts[s] = 0;
    }
    if (!verifySource(0, source, -1, &verified)) {
        RimTrace("CAudioManBankBack::setup():  Failed to verify source file %s exists!\n", source);
        goto failed;
    }
    if (!verified) {
        RimTrace("CAudioManBankBack::setup():  Source file %s does not exist!\n", source);
        goto failed;
    }
    {
        const char* failure;
        m_numBuffers = num3D + numMono + numStereo + numSurround;
        if (!setupFormats()) {
            failure = "CAudioManBankBack::setup():  Failed to setup buffer formats!\n";
        } else if (!setupVoiceBuffers(num3D, numMono, numStereo, numSurround)) {
            failure = "CAudioManBankBack::setup():  Failed to setup Voice Buffers!\n";
        } else {
            strcpy(m_sources[0], source);
            if (!m_waves.setup(numWaves, 0, NULL, NULL))
                failure = "CAudioManBankBack::setup():  Failed to setup Wave list!\n";
            else if (num3D && !getVoices(CAudioManVoice::TYPE_3D)->setup(num3D, 0, NULL, NULL))
                failure = "CAudioManBankBack::setup():  Failed to setup 3D Voice list!\n";
            else if (numMono && !getVoices(CAudioManVoice::TYPE_2D_MONO)->setup(numMono, 0, NULL, NULL))
                failure = "CAudioManBankBack::setup():  Failed to setup 2DMono Voice list!\n";
            else if (numStereo && !getVoices(CAudioManVoice::TYPE_2D_STEREO)->setup(numStereo, 0, NULL, NULL))
                failure = "CAudioManBankBack::setup():  Failed to setup 2DStereo Voice list!\n";
            else if (numSurround && !getVoices(CAudioManVoice::TYPE_2D_SURROUND)->setup(numSurround, 0, NULL, NULL))
                failure = "CAudioManBankBack::setup():  Failed to setup 2DSurround Voice list!\n";
            else {
                m_batchState = BATCH_NONE;
                m_batchCount = 0;
                m_memoryUsed = 0;
                m_isSetup = 1;
                ok = TRUE;
                return ok;
            }
        }
        RimTrace(failure);
    }
failed:
    opaque(this)->shutdown();
    return ok;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1|1} poke=0x4F000124:{0x4F000100|0x4F000100|0x40000100}
// PON_TEST: poke=0x40000104:0 poke=0x40000118:0
// PON_TEST: poke=0x4F000118:{0|0|0x40100100} poke=0x40100100:{3|7} poke=0x4F00010C:{4|2}
// PON_TEST: poke=0x4F00011C:{0|1} stub=0x000DA88B:{4|5} stub=0x000DC811:{1}
PON_FUNC(0x000DEC21) s32 __thiscall CChain_WaveBack_GetFreeIndex_000DEC21(CChain<CAudioManWaveBack>* chain) {
    if (!chain->m_isSetup)
        return -1;
    if (!chain->m_root->m_free) {
        if (chain->m_root->getCount() == chain->m_root->getCapacity() && chain->m_growBy != 0)
            chain->grow();
        if (!chain->m_root->m_free)
            return -1;
    }
    return chain->m_root->m_free->m_index;
}

// A new wave (a default one set up, appended and started; marked batched
// while a batch collects).
// PON_TEST: conv=thiscall args=int,int,int,int,{0|1},{0|1},{0|1},{0|1},{0|1},{0|1},{0|1} ret=int seeds=128
// PON_TEST: use=bank poke=0x4F000108:{0|1|2} stub=0x000DDF6A:{1|0|0|0|0|2} stub=0x000DEC21:{3|-1}
// PON_TEST: stub=0x000E299D:{0|1|1|1} stub=0x000DDE84:{0|1|1} out=0x000DDE84:1:{3} stub=0x000E2A2F:{1}
// PON_TEST: poke=0x40500104:{0x100|0x500|0} stub=0x000E3020:{1}
PON_FUNC(0x000DEC6E) BOOL CAudioManBankBack::loadWave(s32 frontHandle, u16 sample, u16 file, u32 offset,
                                                     BOOL streaming, BOOL looping, BOOL queueable, BOOL budgeted,
                                                     BOOL priority9, BOOL priority10, BOOL priorityUp) {
    CAudioManWaveBack tmp;
    s32 index = -1;
    if (!m_isSetup)
        return FALSE;
    const char* failure;
    if (m_waves.isFull() == TRUE) {
        failure = "CAudioManBankBack::loadWave():  Wave list is full!\n";
    } else if (!tmp.setup(CChain_WaveBack_GetFreeIndex_000DEC21(&m_waves), sample, file, offset, streaming, looping,
                          queueable, budgeted, priority9, priority10, priorityUp, frontHandle)) {
        failure = "CAudioManBankBack::loadWave():  Failed to setup new Wave!\n";
    } else if (!addWave(&tmp, &index)) {
        failure = "CAudioManBack::loadWave():  Failed to add Wave to list!\n";
    } else {
        CAudioManWaveBack* wave = (*opaque(&m_waves))[index];
        if (m_batchState == BATCH_COLLECTING)
            wave->m_flags |= CAudioManWaveBack::FLAG_BATCHED;
        wave->load();
        return TRUE;
    }
    RimTrace(failure);
    return FALSE;
}
