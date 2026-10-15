// AudioManWaveBack.cpp - CAudioManWaveBack (see AudioManWaveBack.h),
// 0x000E288C-0x000E328E, and CAudioManWave's slot 2 (0x000E28B9), emitted
// here. One translation unit by its .rdata: the vftable (0x00297450) and its
// messages (0x00297470-0x002977C7), between CAudioManVoiceFrame's messages
// and CAudioManPlayState's vftable. File name after the class (a hypothesis).
#include "NoisePilot3/unknown/AudioManWaveBack.h"

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Heap.h"
#include "NoisePilot3/unknown/AudioManBackViews.h"
#include "NoisePilot3/unknown/AudioManBankBack.h"
#include "NoisePilot3/unknown/DiskManBack.h"
#include "NoisePilot3/unknown/Sleeper.h"
#include "unknown/RimTrace.h"

// ---- other translation units -------------------------------------------------------------
PON_REF(0x0002BEFB, &CSingleton<CSleeper>::create);
PON_REF(0x002EB6A4, &CSingleton<CSleeper>::s_instance);
PON_REF(0x000F0405, &CSleeper::sleep);
PON_REF(0x000F2686, &CDiskManBack::requestRead);
PON_REF(0x000EF426, &CHeap::getIsAllocationPossible);
PON_REF(0x000DD765, &CAudioManBankBack::getHeader);
PON_REF(0x000DD917, &NP3New<CAudioManWaveHeader>);
PON_REF(0x000DDF91, &NP3Delete<CAudioManWaveHeader>);
// NP3New<u8> 0x000C7D32 / NP3Delete<u8> 0x000E3A19: config/symbols.d/NP3.tsv.

// The disc requests' priority from the attribute bits (inlined in each load).
static inline __attribute__((always_inline)) s32 wavePriority(u32 flags) {
    if ((u8)(flags & CAudioManWave::FLAG_PRIORITY_10) == CAudioManWave::FLAG_PRIORITY_10)
        return 10;
    return (u8)(flags & CAudioManWave::FLAG_PRIORITY_9) == CAudioManWave::FLAG_PRIORITY_9 ? 9 : 7;
}

static inline CCourier* waveCourier() {
    return &CSingleton<CAudioManBack>::getInstance()->m_courier;
}

// ---- test fixtures ---------------------------------------------------------------------------
// "wave": a back-end wave at `this` with the real vftable (its virtual calls
// go to the original slots), set up or not, unload / batch / shared-header
// bits; its header at 0x40B00100 (size, channels, rate).
// PON_FIXTURE wave: poke=0x4F000100:0x00297450
// PON_FIXTURE wave: poke=0x4F00011C:0x40B00100 poke=0x40B00100:{0x1000|0|0x20000} poke=0x40B00104:{1|2|6|3}
// PON_FIXTURE wave: poke=0x4F000108:{0x00020001|0x00050003}
// "bank": the bank at 0x40800100 (batch state), the back end at 0x40900100 (its
// courier at +0x10), the disk manager at 0x40A00100.
// PON_FIXTURE bank: poke=0x0030ACC4:0x40800100 poke=0x40800108:{0|1|2|3|4|5} poke=0x40800424:{0|0x10000}
// PON_FIXTURE bank: poke=0x0030ACD0:0x40900100 poke=0x0030ACCC:0x40A00100

// ==== CAudioManWaveBack (1/2) ======================================================================

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000104:{0|0xFFFFFFFF}
PON_FUNC(0x000E288C) CAudioManWaveBack::CAudioManWaveBack() {
    m_flags &= ~(u32)FLAG_BACK;
    m_frontHandle = -1;
    m_state = STATE_NONE;
    m_header = NULL;
    m_body = NULL;
    m_loadsDone = 0;
    m_loadsRequested = 0;
}

// ==== CAudioManWave's slot 2 =====================================================================

// Same file and sample; the flags may differ in bits 4-6 only.
// PON_TEST: conv=thiscall args=ptr ret=int poke=0x4F000108:{0x10002|0x20002} poke=0x40000108:{0x10002|0x20002}
// PON_TEST: poke=0x4F000104:{0|0x70|0x80|0x101} poke=0x40000104:{0|0x10|0x80|0x101}
PON_FUNC(0x000E28B9) BOOL CAudioManWave::operator==(const CAudioManWave& other) {
    if (m_file != other.m_file || m_sample != other.m_sample)
        return FALSE;
    return ((other.m_flags ^ m_flags) & 0xFFFFFF8F) == 0;
}

// ==== CAudioManWaveBack (2/2) ======================================================================

// The base part, then shut down and, when the other wave is set up on the
// back end, set up the same way and copy the load state.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr use=wave poke=0x4F000104:{0x101|0x1FF|0x1|0x501}
// PON_TEST: poke=0x40000104:{0|0x100|0x1FF|0x3AB} stub=0x000E299D:{0|1|2}
PON_FUNC(0x000E28DC) CAudioManWaveBack& CAudioManWaveBack::operator=(const CAudioManWaveBack& other) {
    if (this != &other) {
        CAudioManWave::operator=(other);
        shutdown();
        u32 f = other.m_flags;
        if (f & FLAG_BACK_SETUP) {
            if (setup(other.m_handle, other.m_sample, other.m_file, other.m_offset, (f >> 1) & 1, (f >> 2) & 1,
                      (f >> 3) & 1, (f >> 4) & 1, (f >> 5) & 1, (f >> 6) & 1, (f >> 7) & 1,
                      other.m_frontHandle) == TRUE) {
                m_state = other.m_state;
                m_frontHandle = other.m_frontHandle;
                m_header = other.m_header;
                m_body = other.m_body;
                m_loadsDone = other.m_loadsDone;
                m_loadsRequested = other.m_loadsRequested;
            } else {
                RimTrace("CAudioManWaveBack::operator=():  Failed to setup this Wave!\n");
            }
        }
    }
    return *this;
}

// Once: the base, then the front end's handle; clears the unload, batch and
// shared-header bits and sets its own set-up bit.
// PON_TEST: conv=thiscall args=int,int,int,int,int,int,int,int,int,int,int,int ret=int use=wave
// PON_TEST: poke=0x4F000104:{0x101|0x1FF|0x1|0xE01|0x0}
// PON_TEST: stub=0x000E3FB2:{0|1|1}
PON_FUNC(0x000E299D) BOOL CAudioManWaveBack::setup(s32 handle, u16 sample, u16 file, u32 offset, BOOL streaming,
                                                 BOOL looping, BOOL queueable, BOOL budgeted, BOOL priority9,
                                                 BOOL priority10, BOOL priorityUp, s32 frontHandle) {
    BOOL ok = FALSE;
    if (m_flags & FLAG_BACK_SETUP)
        return TRUE;
    if (CAudioManWave::setup(handle, sample, file, offset, streaming, looping, queueable, budgeted, priority9,
                             priority10, priorityUp)) {
        m_frontHandle = frontHandle;
        m_state = STATE_NONE;
        m_header = NULL;
        m_body = NULL;
        m_loadsDone = 0;
        m_loadsRequested = 0;
        m_flags = (m_flags & ~(u32)(FLAG_UNLOAD | FLAG_BATCHED | FLAG_SHARED_HEADER)) | FLAG_BACK_SETUP;
        ok = TRUE;
    } else {
        RimTrace("CAudioManWaveBack::setup():  Failed to setup base!\n");
        shutdown();
    }
    return ok;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100|0x100} poke=0x4F000114:{0|0|3}
PON_FUNC(0x000E2A2F) BOOL CAudioManWaveBack::load() {
    if (m_flags & FLAG_BACK_SETUP) {
        if (m_state == STATE_NONE) {
            m_state = STATE_READY;
            return TRUE;
        }
        RimTrace("CAudioManWaveBack::load():  Wave is not in the none state!\n");
    }
    return FALSE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100|0x3FF|0xFFFFFEFF}
PON_FUNC(0x000E2A50) BOOL CAudioManWaveBack::unload() {
    u32 f = m_flags;
    if (!(f & FLAG_BACK_SETUP))
        return FALSE;
    m_flags = f | FLAG_UNLOAD;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000E2A67) u32 CAudioManWaveBack::getBodyOffset() {
    return m_offset + 8;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000120:{0x00020002|0x00030002|0}
PON_FUNC(0x000E2A6E) BOOL CAudioManWaveBack::stateLoadingHeader() {
    if (m_loadsRequested == m_loadsDone)
        m_state = STATE_LOADED_HEADER;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000120:{0x00020002|0x00030002|0}
PON_FUNC(0x000E2A83) BOOL CAudioManWaveBack::stateLoadingBody() {
    if (m_loadsRequested == m_loadsDone)
        m_state = STATE_LOADED_BODY;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0x100|0x300}
PON_FUNC(0x000E2A98) BOOL CAudioManWaveBack::stateLoaded() {
    if (m_flags & FLAG_UNLOAD)
        m_state = STATE_UNLOADING;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F00011C:0x40B00100 poke=0x40B00100:{0x1000|0|0x20000}
// PON_TEST: poke=0x40B00104:{1|2|6|3|0x20001|0}
PON_FUNC(0x000E2AA9) BOOL CAudioManWaveBack::checkWaveHeader() {
    if (m_header->m_size == 0) {
        RimTrace("CAudioManWaveBack::checkWaveHeader():  Wave is empty!\n");
        return FALSE;
    }
    u32 channels = m_header->m_channels;
    if (channels == 1 || channels == 2 || channels == 6)
        return TRUE;
    RimTrace("CAudioManWaveBack::checkWaveHeader():  Wave has invalid channel count (%u)!\n", channels);
    return FALSE;
}

// PON_TEST: args={8|0x1000|4},{8|0x1000},0x4F000100 ret=void
PON_FUNC(0x000E2AE4) void CAudioManWaveBack::callbackLoaded(u32 bytesRead, u32 expected, CAudioManWaveBack* wave) {
    if (bytesRead != expected) {
        RimTrace("CAudioManWaveBack::callbackLoaded():  Wave only loaded %i/%i bytes!\n", bytesRead, expected);
        wave->m_state = STATE_FAILED;
        return;
    }
    wave->m_loadsDone++;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F00011C:0x40B00100 poke=0x40B00104:{1|2|6|3|0x10002|0x20006}
PON_FUNC(0x000E2B15) u32 CAudioManWaveBack::getFrameSize() {
    u16 channels = m_header->m_channels;
    u32 bytes;
    if (channels == 6)
        bytes = 0xE300;
    else if (channels == 2)
        bytes = 0x7FB0;
    else
        bytes = 0x1FEC;
    return channels * bytes;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0x100|0x300}
PON_FUNC(0x000E2B3F) BOOL CAudioManWaveBack::stateLoadedBody() {
    if (m_flags & FLAG_UNLOAD) {
        m_state = STATE_UNLOADING;
    } else {
        m_loadsDone = 0;
        m_loadsRequested = 0;
        m_state = STATE_NOTIFY_LOADED;
    }
    return TRUE;
}

// The bank's preloaded header is only forgotten; an own one is freed.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0x100|0x900}
PON_FUNC(0x000E2B63) BOOL CAudioManWaveBack::releaseHeader() {
    if (m_flags & FLAG_SHARED_HEADER)
        m_header = NULL;
    else
        NP3Delete<CAudioManWaveHeader>(m_header, FALSE);
    return TRUE;
}

// Requests the unload and runs update() (one 60 Hz frame apart) until the
// wave is back in the none state.
// PON_TEST: conv=thiscall ret=int use=wave poke=0x4F000114:{0|0|3} poke=0x002EB6A4:0x40600100
// PON_TEST: poke=0x4F000104:{0x101|0x1FF|0xFFFFFFFF|0x501}
// PON_TEST: stub=0x000E316A:{1} out=0x000E316A:ecx@0x14:{0}
PON_FUNC(0x000E2B80) BOOL CAudioManWaveBack::shutdown() {
    unload();
    while (m_state != STATE_NONE) {
        CSingleton<CSleeper>::getInstance()->sleep(16666);
        update();
    }
    CAudioManWave::shutdown();
    m_frontHandle = -1;
    m_flags &= ~(u32)(FLAG_BACK_SETUP | FLAG_UNLOAD | FLAG_SHARED_HEADER);
    m_state = STATE_NONE;
    m_header = NULL;
    m_body = NULL;
    m_loadsDone = 0;
    m_loadsRequested = 0;
    return TRUE;
}

// Once every load is back: tells the front end (handles, channel count) and
// the new memory total.
// PON_TEST: conv=thiscall ret=int use=wave use=bank poke=0x4F000120:{0x00020002|0x00030002} poke=0x4F000104:0x101
PON_FUNC(0x000E2BD4) BOOL CAudioManWaveBack::stateNotifyLoaded() {
    if (m_loadsRequested == m_loadsDone) {
        CCourier* courier = waveCourier();
        courier->enqueuePacketBegin(CCourier::TYPE_NOTIFY, NP3_NOTIFY_WAVE_LOADED);
        courier->enqueuePacketDataU32s(3, m_frontHandle, m_handle, (u32)m_header->m_channels);
        courier->enqueuePacketEnd();
        courier->enqueuePacketBegin(CCourier::TYPE_NOTIFY, NP3_NOTIFY_MEMORY);
        courier->enqueuePacketDataU32(CSingleton<CAudioManBankBack>::getInstance()->m_memoryUsed);
        courier->enqueuePacketEnd();
        m_state = STATE_LOADED;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=wave use=bank
PON_FUNC(0x000E2C51) BOOL CAudioManWaveBack::stateFailed() {
    CCourier* courier = waveCourier();
    courier->enqueuePacketBegin(CCourier::TYPE_NOTIFY, NP3_NOTIFY_WAVE_FAILED);
    courier->enqueuePacketDataU32(m_frontHandle);
    courier->enqueuePacketEnd();
    m_state = STATE_UNLOADING;
    return TRUE;
}

// The bank's preloaded header when there is one, else a new header read from
// the source file (8 bytes at the wave's offset).
// PON_TEST: conv=thiscall ret=int use=wave use=bank seeds=128 stub=0x000DD765:{0|0x40C00100|0}
// PON_TEST: out=0x000EF426:1:{0|1|1} out=0x000DD917:0:{0x40D00100} stub=0x000F2686:{0|1|1}
// PON_TEST: poke=0x4F000104:{0x101|0x109|0x189|0x141|0x121|0x1A1|0x1C1}
PON_FUNC(0x000E2C8C) BOOL CAudioManWaveBack::loadHeader() {
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    BOOL possible = FALSE;
    m_loadsDone = 0;
    m_loadsRequested = 0;
    m_header = bank->getHeader(m_file, m_sample);
    if (m_header) {
        m_flags |= FLAG_SHARED_HEADER;
        return TRUE;
    }
    possible = FALSE;
    CHeap::getIsAllocationPossible(8, &possible);
    if (!possible)
        return FALSE;
    NP3New<CAudioManWaveHeader>(m_header, 0);
    u32 f = m_flags;
    s32 priority;
    if ((u8)(f & FLAG_QUEUEABLE) == FLAG_QUEUEABLE)
        priority = (u8)(f & FLAG_PRIORITY_UP) == FLAG_PRIORITY_UP ? 12 : 11;
    else
        priority = wavePriority(f);
    if (!CSingleton<CDiskManBack>::getInstance()->requestRead(
            (u8)priority, bank->m_sources[m_file], m_offset, 0, m_header, 8, 1,
            (CDiskManRequest::Callback)callbackLoaded, (void*)8, (u32)this, NULL)) {
        RimTrace("CAudioManWaveBack::loadHeader():  Failed to request load of Wave header!\n");
        return FALSE;
    }
    m_loadsRequested++;
    return TRUE;
}

// The whole body into memory (counted when budgeted).
// PON_TEST: conv=thiscall args=int ret=int use=wave use=bank seeds=128
// PON_TEST: out=0x000EF426:1:{0|1|1|1} stub=0x000F2686:{0|1|1} poke=0x4F000104:{0x101|0x141|0x1A1|0x121|0x111|0x1D1}
PON_FUNC(0x000E2D95) BOOL CAudioManWaveBack::loadBodyStatic(u32 offset) {
    BOOL possible = FALSE;
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    u32 f = m_flags;
    s32 priority = wavePriority(f);
    u8 cacheType;
    if ((u8)(f & FLAG_PRIORITY_UP) == FLAG_PRIORITY_UP) {
        priority++;
        cacheType = 2;
    } else {
        cacheType = 1;
    }
    possible = FALSE;
    CHeap::getIsAllocationPossible(m_header->m_size, &possible);
    if (!possible)
        return FALSE;
    NP3New<u8>(m_body, m_header->m_size);
    if ((u8)(m_flags & FLAG_BUDGETED) == FLAG_BUDGETED)
        bank->m_memoryUsed += m_header->m_size;
    u32 size = m_header->m_size;
    if (!CSingleton<CDiskManBack>::getInstance()->requestRead(
            (u8)priority, bank->m_sources[m_file], offset, 0, m_body, size, cacheType,
            (CDiskManRequest::Callback)callbackLoaded, (void*)size, (u32)this, NULL)) {
        RimTrace("CAudioManWaveBack::loadBodyStatic():  Failed to request load of Wave body!\n");
        return FALSE;
    }
    m_loadsRequested++;
    return TRUE;
}

// The first frame only (the rest is read frame by frame); nothing for waves
// read straight from the disc.
// PON_TEST: conv=thiscall args=int ret=int use=wave use=bank seeds=128
// PON_TEST: out=0x000EF426:1:{0|1|1|1} stub=0x000F2686:{0|1|1} poke=0x4F000104:{0x101|0x141|0x1A1|0x121|0x10B|0x1D1}
PON_FUNC(0x000E2E90) BOOL CAudioManWaveBack::loadBodyStreaming(u32 offset) {
    BOOL possible = FALSE;
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    u32 f = m_flags;
    if ((u8)(f & FLAG_QUEUEABLE) == FLAG_QUEUEABLE)
        return TRUE;
    s32 priority = wavePriority(f);
    u8 cacheType;
    if ((u8)(f & FLAG_PRIORITY_UP) == FLAG_PRIORITY_UP) {
        priority++;
        cacheType = 2;
    } else {
        cacheType = 0;
    }
    u32 size = getFrameSize();
    possible = FALSE;
    CHeap::getIsAllocationPossible(size, &possible);
    if (!possible)
        return FALSE;
    NP3New<u8>(m_body, size);
    if ((u8)(m_flags & FLAG_BUDGETED) == FLAG_BUDGETED)
        bank->m_memoryUsed += size;
    if (!CSingleton<CDiskManBack>::getInstance()->requestRead(
            (u8)priority, bank->m_sources[m_file], offset, 0, m_body, size, cacheType,
            (CDiskManRequest::Callback)callbackLoaded, (void*)size, (u32)this, NULL)) {
        RimTrace("CAudioManWaveBack::loadBodyStreaming():  Failed to request load of Wave body!\n");
        return FALSE;
    }
    m_loadsRequested++;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0x100|0x102} stub=0x000E2D95:{0|1|2} stub=0x000E2E90:{0|1|2}
PON_FUNC(0x000E2F99) BOOL CAudioManWaveBack::loadBody() {
    m_loadsDone = 0;
    m_loadsRequested = 0;
    u32 offset = m_offset + 8;
    BOOL ok;
    if (!(m_flags & FLAG_STREAMING))
        ok = loadBodyStatic(offset);
    else
        ok = loadBodyStreaming(offset);
    if (!ok)
        return FALSE;
    return TRUE;
}

// Takes a budgeted body's bytes off the bank's total, then frees it.
// PON_TEST: conv=thiscall ret=int use=wave use=bank poke=0x4F000124:{0|0x40E00100}
// PON_TEST: poke=0x4F000104:{0x111|0x113|0x101|0x103} execute=0x000E2B15
PON_FUNC(0x000E2FC8) BOOL CAudioManWaveBack::releaseBody() {
    if (m_body && (u8)(m_flags & FLAG_BUDGETED) == FLAG_BUDGETED) {
        CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
        u32 used = bank->m_memoryUsed;
        u32 size = (m_flags & FLAG_STREAMING) ? getFrameSize() : m_header->m_size;
        bank->m_memoryUsed = used - size;
    }
    NP3Delete<u8>(m_body, TRUE);
    return TRUE;
}

// Shuts down (its own shutdown(), directly), then the base.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000E3020) CAudioManWaveBack::~CAudioManWaveBack() {
    shutdown();
}

// Waves of a batch wait while the batch collects or its headers are due.
// PON_TEST: conv=thiscall ret=int use=wave use=bank stub=0x000E2C8C:{0|1|1} poke=0x4F000104:{0x101|0x501|0x501}
PON_FUNC(0x000E3058) BOOL CAudioManWaveBack::stateReady() {
    CSingleton<CAudioManBankBack>::create();
    u32 batch = CSingleton<CAudioManBankBack>::s_instance->m_batchState;
    if (!(m_flags & FLAG_BATCHED) ||
        (batch != CAudioManBankBack::BATCH_COLLECTING && batch != CAudioManBankBack::BATCH_HEADERS))
        m_state = loadHeader() ? STATE_LOADING_HEADER : STATE_FAILED;
    return TRUE;
}

// Waves of a batch wait while the headers load and the bodies are due.
// PON_TEST: conv=thiscall ret=int use=wave use=bank stub=0x000E2AA9:{0|1|1} stub=0x000E2F99:{0|1|1}
// PON_TEST: poke=0x4F000104:{0x101|0x501|0x501|0x301}
PON_FUNC(0x000E3091) BOOL CAudioManWaveBack::stateLoadedHeader() {
    if (m_flags & FLAG_UNLOAD) {
        m_state = STATE_UNLOADING;
        return TRUE;
    }
    CSingleton<CAudioManBankBack>::create();
    u32 batch = CSingleton<CAudioManBankBack>::s_instance->m_batchState;
    if (!(m_flags & FLAG_BATCHED) ||
        (batch != CAudioManBankBack::BATCH_HEADERS_LOADING && batch != CAudioManBankBack::BATCH_BODIES)) {
        if (!checkWaveHeader()) {
            RimTrace("CAudioManWaveBack::stateLoadedHeader():  Wave header failed checks!\n");
            m_state = STATE_FAILED;
        } else {
            m_state = loadBody() ? STATE_LOADING_BODY : STATE_FAILED;
        }
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=wave use=bank
PON_FUNC(0x000E30F8) BOOL CAudioManWaveBack::stateUnloading() {
    CCourier* courier = waveCourier();
    releaseBody();
    releaseHeader();
    courier->enqueuePacketBegin(CCourier::TYPE_NOTIFY, NP3_NOTIFY_MEMORY);
    courier->enqueuePacketDataU32(CSingleton<CAudioManBankBack>::getInstance()->m_memoryUsed);
    courier->enqueuePacketEnd();
    m_state = STATE_UNLOADED;
    return TRUE;
}

// Runs the state handlers until the state stops changing or one fails; a
// failure moves the wave to purge (or, when it already was there, to none).
// Shuts the wave down once it is back in the none state.
// PON_TEST: conv=thiscall ret=int seeds=256 use=wave poke=0x4F000114:{0|1|2|3|4|5|6|7|8|9|10|11|12|13|-1}
// PON_TEST: poke=0x4F000104:{0x101|0x1FF|0x1|0x301}
// PON_TEST: stub=0x000E3058:{0|1} stub=0x000E2A6E:{0|1} stub=0x000E3091:{0|1} stub=0x000E2A83:{0|1}
// PON_TEST: stub=0x000E2B3F:{0|1} stub=0x000E2BD4:{0|1} stub=0x000E2A98:{0|1} stub=0x000E2C51:{0|1}
// PON_TEST: stub=0x000E30F8:{0|1} out=0x000E3058:ecx@0x14:{2|1} out=0x000E3091:ecx@0x14:{4|3}
// PON_TEST: out=0x000E2BD4:ecx@0x14:{7|6} out=0x000E30F8:ecx@0x14:{10} out=0x000E2C51:ecx@0x14:{12|9}
PON_FUNC(0x000E316A) BOOL CAudioManWaveBack::update() {
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    BOOL done = FALSE;
    BOOL ok;
    do {
        s32 state = m_state;
        switch (state) {
        case STATE_NONE:
            ok = TRUE;
            break;
        case STATE_READY:
            ok = stateReady();
            break;
        case STATE_LOADING_HEADER:
            ok = stateLoadingHeader();
            break;
        case STATE_LOADED_HEADER:
            ok = stateLoadedHeader();
            break;
        case STATE_LOADING_BODY:
            ok = stateLoadingBody();
            break;
        case STATE_LOADED_BODY:
            ok = stateLoadedBody();
            break;
        case STATE_NOTIFY_LOADED:
            ok = stateNotifyLoaded();
            break;
        case STATE_LOADED:
            ok = stateLoaded();
            break;
        case STATE_FAILED:
            ok = stateFailed();
            break;
        case STATE_UNLOADING:
            ok = stateUnloading();
            break;
        case STATE_UNLOADED:
            m_state = STATE_DONE;
            ok = TRUE;
            break;
        case STATE_DONE:
        case STATE_PURGE:
            m_state = STATE_NONE;
            ok = TRUE;
            break;
        default:
            RimTrace("CAudioManWaveBack::updateWaves():  Invalid state %i!\n", state);
            ok = FALSE;
            break;
        }
        if (!ok || state == m_state)
            done = TRUE;
    } while (!done);
    if (!ok) {
        RimTrace("CAudioManWaveBack::update():  Failed to update state!\n");
        if (m_state != STATE_PURGE) {
            m_state = STATE_PURGE;
        } else {
            RimTrace("CAudioManWaveBack::update():  Wave will be purged!\n");
            m_state = STATE_NONE;
        }
    }
    if (m_state == STATE_NONE)
        shutdown();
    return TRUE;
}
