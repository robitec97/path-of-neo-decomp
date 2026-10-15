// NP3ResourceManRequest.cpp - CNP3ResourceManRequest (see
// NP3ResourceManRequest.h), 0x000D5DC7-0x000D6677.
//
// Bounds (no __FILE__ string): this unit's .rdata continues the resource
// manager's (0x002907F0 "CNP3ResourceMan::load()", whose code is the request's
// load(), to 0x00290C27) with the CNP3ResourceManRequest vftable (0x00290A10)
// among the messages; the CNP3SampleInstance vftable (0x00290C2C) starts the
// next unit. The code runs from load() (0x000D5DC7) to operator= (0x000D65EF);
// CNP3SampleInstance's constructor starts at 0x000D6678. File name after the
// class (a hypothesis; one setup() message calls the class
// "CNP3ResourceManFront").
#include "NoisePilot3/unknown/NP3ResourceManRequest.h"

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Heap.h"
#include "NoisePilot3/unknown/DiskManFront.h"
#include "NoisePilot3/unknown/NP3.h"
#include "NoisePilot3/unknown/Sleeper.h"
#include "NoisePilot3/unknown/Ticker.h"
#include "unknown/RimTrace.h"

extern "C" void* memset(void* dst, int value, unsigned int size);   // CRT 0x001F9DF0 (transparent)
extern "C" unsigned int strlen(const char* s);                     // CRT 0x001FA140 (transparent)
extern "C" char* strcpy(char* dst, const char* src);               // CRT 0x001FA1D0 (config/symbols.d)

// ---- other translation units -------------------------------------------------------------
PON_REF(0x002EA6D8, &CSingleton<CNP3>::s_instance);
PON_REF(0x00022E10, &CSingleton<CNP3>::create);
PON_REF(0x0002BEFB, &CSingleton<CSleeper>::create);
PON_REF(0x002EB6A4, &CSingleton<CSleeper>::s_instance);
PON_REF(0x000F0405, &CSleeper::sleep);
u32 AlignUpU32(u32 value, u32 align);
PON_REF(0x00170432, &AlignUpU32);

// The audio manager's front end (its own files): two calls without
// arguments around the presets' capture (hypothesis: the wave-batching
// begin / end of CAudioManBankBack's "batchWaveLoadBegin" /
// "batchWaveLoadEnd" messages).
class CAudioManFront;
PON_REF(0x000CB5B9, &CSingleton<CAudioManFront>::create);
PON_REF(0x0030ACA8, &CSingleton<CAudioManFront>::s_instance);
BOOL __thiscall CAudioManFront_BatchWaveLoadBegin_000E9C04(CAudioManFront* self);
PON_REF(0x000E9C04, &CAudioManFront_BatchWaveLoadBegin_000E9C04);
BOOL __thiscall CAudioManFront_BatchWaveLoadEnd_000E9C1D(CAudioManFront* self);
PON_REF(0x000E9C1D, &CAudioManFront_BatchWaveLoadEnd_000E9C1D);

// Presets with FLAG_10 whose data load is under way (NP3Preset.cpp).
extern s32 g_np3PresetsLoading_0030ACB4;
PON_REF(0x0030ACB4, &g_np3PresetsLoading_0030ACB4);
// Requests whose id list load / capture is under way (.bss; at most 16 load
// at once). Name descriptive.
extern u32 g_np3RequestsLoading_0030ACBC;
PON_REF(0x0030ACBC, &g_np3RequestsLoading_0030ACBC);

#define NP3_REQUEST_LIST_SIZE 0x800
#define NP3_REQUEST_TIMEOUT_MS 10000
#define NP3_REQUEST_TIMEOUT_UPDATES 300

static inline CNP3* np3() {
    return CSingleton<CNP3>::getInstance();
}

// The id list's virtual members are called through a pointer, so that clang
// keeps them virtual as MSVC did.
static inline CChain<u16>* np3Ids(CNP3ResourceManRequest* self) {
    return &self->m_ids;
}

// "req": a set-up request at `this` whose id list has the real vftable; the
// engine at 0x40800100.
// PON_FIXTURE req: poke=0x4F000104:{1|1|1|0} poke=0x4F000108:{3|7} poke=0x4F00012C:0x0028CFDC
// PON_FIXTURE req: poke=0x002EA6D8:0x40800100 poke=0x4F000110:{0|0|1}

// ==== requests ====================================================================================

// Starts the load (message "CNP3ResourceMan::load()").
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1} poke=0x4F00010C:{0|0|5}
PON_FUNC(0x000D5DC7) BOOL CNP3ResourceManRequest::load() {
    if (!m_isSetup)
        return FALSE;
    if (m_state != STATE_NONE) {
        RimTrace("CNP3ResourceMan::load():  Cannot load Request in state %u!\n", m_state);
        return FALSE;
    }
    m_state = STATE_READY;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1}
PON_FUNC(0x000D5DE9) BOOL CNP3ResourceManRequest::unload() {
    if (!m_isSetup)
        return FALSE;
    m_unload = TRUE;
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,int,int ret=int poke=0x4F000104:{0|1}
PON_FUNC(0x000D5DF5) BOOL CNP3ResourceManRequest::setCallback(NP3ResourceCallback callback, u32 user1, u32 user2) {
    if (!m_isSetup)
        return FALSE;
    m_callback = callback;
    m_user1 = user1;
    m_user2 = user2;
    return TRUE;
}

// STATE_LOADING: loaded when every requested read completed.
// PON_TEST: conv=thiscall ret=int poke=0x4F00011C:{0x00000000|0x00010001|0x00020001|0x00010002}
PON_FUNC(0x000D5E1A) BOOL CNP3ResourceManRequest::stateLoading() {
    if (m_numLoaded == m_numRequested) {
        m_numLoaded = 0;
        m_numRequested = 0;
        m_state = STATE_LOADED;
    }
    return TRUE;
}

// STATE_CAPTURED: waits for the unload request.
// PON_TEST: conv=thiscall ret=int poke=0x4F000110:{0|1|2}
PON_FUNC(0x000D5E39) BOOL CNP3ResourceManRequest::stateCaptured() {
    if (m_unload == TRUE)
        m_state = STATE_UNLOADING;
    return TRUE;
}

// Tells the owner (event, this request's handle, the user words).
// PON_TEST: conv=thiscall args={0|1|2} ret=int poke=0x4F000120:{0|0x40100000}
PON_FUNC(0x000D5E49) BOOL CNP3ResourceManRequest::notify(s32 event) {
    if (m_callback)
        m_callback(event, m_handle, m_user1, m_user2);
    return TRUE;
}

// The disk manager's callback for the id list (context: the size asked for,
// user data: the request).
// PON_TEST: args={0x800|0x7FF|0},{0x800|0x800|0},ptr ret=void poke=0x0030ACBC:{1|4} stub=0x000D5E49:{1}
PON_FUNC(0x000D5E68) void CNP3ResourceManRequest::callbackDiskMan(u32 bytesRead, u32 size,
                                                                  CNP3ResourceManRequest* request) {
    if (bytesRead != size) {
        RimTrace("CNP3ResourceManRequest::callbackDiskMan():  Only loaded %u/%u bytes from\n", bytesRead, size);
        RimTrace("\t%s!\n", request->m_name);
        g_np3RequestsLoading_0030ACBC--;
        request->m_state = STATE_RELEASING;
        request->notify(1);
        return;
    }
    request->m_numLoaded++;
}

// STATE_DONE / STATE_PURGE: done (event 2).
// PON_TEST: conv=thiscall ret=int stub=0x000D5E49:{1}
PON_FUNC(0x000D5EB8) BOOL CNP3ResourceManRequest::stateDone() {
    m_state = STATE_NONE;
    notify(2);
    return TRUE;
}

// STATE_READY: reads the id list (0x800 bytes) unless 16 loads are under
// way; without memory for the buffer aged presets are unloaded first.
// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x0030ACBC:{0|5|15|16|0xFFFFFFFF} stub=0x000EF426:{1}
// PON_TEST: out=0x000EF426:1:{1|1|1|0} poke=0x002EA6D8:0x40800100 poke=0x4F000118:0x40A00010
// PON_TEST: out=0x000C7D32:0:0x40A00010 execute=0x00170432 poke=0x002EB708:0x40900100 stub=0x000F5044:{0|1|1}
// PON_TEST: stub=0x000D5E49:{1}
PON_FUNC(0x000D5EC7) BOOL CNP3ResourceManRequest::stateReady() {
    BOOL possible = FALSE;
    if (g_np3RequestsLoading_0030ACBC >= 0x10)
        return TRUE;
    CHeap::getIsAllocationPossible(NP3_REQUEST_LIST_SIZE + 0x40, &possible);
    if (!possible) {
        RimTrace("CNP3ResourceManRequest::stateReady():  Not enough memory for load buffer!  Unloading aged "
                 "Presets!\n");
        np3()->unloadAgedPresets(TRUE);
        return TRUE;
    }
    m_numLoaded = 0;
    m_numRequested = 0;
    NP3New<u8>(m_bufferBlock, NP3_REQUEST_LIST_SIZE + 0x40);
    memset(m_bufferBlock, 0, NP3_REQUEST_LIST_SIZE + 0x40);
    m_buffer = (u8*)AlignUpU32((u32)m_bufferBlock, 0x40);
    g_np3RequestsLoading_0030ACBC++;
    if (!CSingleton<CDiskManFront>::getInstance()->requestRead(
            9, m_name, 0, 0, m_buffer, NP3_REQUEST_LIST_SIZE, 1, (CDiskManRequest::Callback)&callbackDiskMan,
            (void*)NP3_REQUEST_LIST_SIZE, (u32)this, NULL, TRUE, 0)) {
        RimTrace("CNP3ResourceMan::addRequest():  Failed to request data load!\n");
        g_np3RequestsLoading_0030ACBC--;
        m_state = STATE_RELEASED;
        notify(1);
        return TRUE;
    }
    m_numRequested++;
    m_state = STATE_LOADING;
    return TRUE;
}

// STATE_WAITING: once no FLAG_10 preset is loading, the capture's clock
// starts (and a batch the list opened is closed).
// PON_TEST: conv=thiscall ret=int poke=0x0030ACB4:{0|0|2} poke=0x4F000130:{0|1|2} poke=0x0030ACA8:0x40900100
// PON_TEST: stub=0x000F064A:{0x1000|0x7FFFFFFF}
PON_FUNC(0x000D5FB9) BOOL CNP3ResourceManRequest::stateWaiting() {
    if (g_np3PresetsLoading_0030ACB4 == 0) {
        if (m_ids.m_isSetup == TRUE)
            CAudioManFront_BatchWaveLoadEnd_000E9C1D(CSingleton<CAudioManFront>::getInstance());
        m_startTime = g_np3Ticker_0030ACE4.getTime();
        m_waitFrames = 0;
        m_state = STATE_CAPTURING;
    }
    return TRUE;
}

// STATE_CAPTURING: captured once every listed preset is loaded; fails when
// memory is low, when unloaded, or after 10 s and 300 updates (reported).
// PON_TEST: conv=thiscall ret=int seeds=256 use=req stub=0x000CCA98:{1} out=0x000CCA98:0:{0|0|0|0|1}
// PON_TEST: poke=0x4F0001C0:{1000|1000|0xFFFFFFFF} poke=0x4F0001C4:{0|300|299|1000} stub=0x000F064A:{900|1500|20000|11000}
// PON_TEST: stub=0x00013833:{-1|3|5} stub=0x000CDDF2:{5|-1|3|-1} stub=0x00014878:{0x40500100} poke=0x40500100:{0x22|0x10022}
// PON_TEST: stub=0x000C9D01:{1} out=0x000C9D01:1:{1|1|1|0} stub=0x000D5E49:{1} poke=0x0030ACBC:{1|4}
PON_FUNC(0x000D5FFE) BOOL CNP3ResourceManRequest::stateCapturing() {
    CNP3* engine = np3();
    BOOL loaded = FALSE;
    BOOL low = FALSE;
    engine->getIsMemoryLow(&low);
    u32 start = m_startTime;
    u32 now = g_np3Ticker_0030ACE4.getTime();
    if (now <= start)
        now = start;
    u32 elapsed = now - m_startTime;
    m_waitFrames++;
    u32 updates = m_waitFrames;
    if (low == TRUE) {
        RimTrace("CNP3ResourceManRequest::stateCapturing():  cannot capture\n");
        RimTrace("\t%s -- budget for Local WADs exceeded!\n", m_name);
    } else {
        if (m_unload != TRUE && (elapsed <= NP3_REQUEST_TIMEOUT_MS || updates <= NP3_REQUEST_TIMEOUT_UPDATES)) {
            CChain<u16>* ids = np3Ids(this);
            s32 i = ids->getFirst();
            for (; i != -1; i = ids->getNext(i)) {
                engine->getIsPresetLoaded(*(*ids)[i], &loaded);
                if (!loaded)
                    return TRUE;
            }
            m_startTime |= i;
            m_waitFrames = 0;
            m_state = STATE_CAPTURED;
            RimTrace("CNP3ResourceManRequest::stateCapturing():  %s is captured!\n", m_name);
            notify(0);
            g_np3RequestsLoading_0030ACBC--;
            return TRUE;
        }
        if (elapsed > NP3_REQUEST_TIMEOUT_MS && updates > NP3_REQUEST_TIMEOUT_UPDATES)
            RimTrace("Local WAD %s timeout exceeded (%u %u)!  Bug this to Eric H.!\n", m_name, elapsed, updates);
    }
    g_np3RequestsLoading_0030ACBC--;
    m_state = STATE_UNLOADING;
    notify(1);
    return TRUE;
}

// STATE_UNLOADING: releases every listed preset.
// PON_TEST: conv=thiscall ret=int use=req stub=0x00013833:{-1|3|5} stub=0x000CDDF2:{5|-1|3|-1}
// PON_TEST: stub=0x00014878:{0x40500100} poke=0x40500100:{0x22|0x10022}
PON_FUNC(0x000D613F) BOOL CNP3ResourceManRequest::stateUnloading() {
    CNP3* engine = np3();
    CChain<u16>* ids = np3Ids(this);
    for (s32 i = ids->getFirst(); i != -1; i = ids->getNext(i))
        engine->releasePresetByID(*(*ids)[i]);
    m_state = STATE_UNLOADED;
    return TRUE;
}

// STATE_RELEASING: frees the id list and the buffer.
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000D618D) BOOL CNP3ResourceManRequest::stateReleasing() {
    m_ids.shutdown();
    NP3Delete<u8>(m_bufferBlock, TRUE);
    m_buffer = NULL;
    m_state = STATE_RELEASED;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000D61B5) CNP3ResourceManRequest::CNP3ResourceManRequest() {
    m_handle = -1;
    m_startTime = 0xFFFFFFFF;
    m_isSetup = FALSE;
    m_state = STATE_NONE;
    m_unload = FALSE;
    m_name[0] = 0;
    m_buffer = NULL;
    m_bufferBlock = NULL;
    m_numLoaded = 0;
    m_numRequested = 0;
    m_callback = NULL;
    m_user1 = 0;
    m_user2 = 0;
    m_waitFrames = 0;
}

// STATE_LOADED: (aged presets unloaded first) captures every preset of the
// list (count, then the ids) for this request; each captured id is listed.
// PON_TEST: conv=thiscall ret=int seeds=256 use=req stub=0x000CCA98:{1} out=0x000CCA98:0:{0|0|0|0|1}
// PON_TEST: poke=0x4F000114:0x40400000 poke=0x40400000:{0|1|3} poke=0x40400004:{0x00220011|0xFFFF0005} poke=0x40400008:7
// PON_TEST: stub=0x000CECA9:{1|1|1|0} poke=0x0030ACA8:0x40900100 stub=0x000D00CE:{1|1|0|2}
// PON_TEST: stub=0x000D5E49:{1} poke=0x0030ACBC:{1|4}
PON_FUNC(0x000D6205) BOOL CNP3ResourceManRequest::stateLoaded() {
    u32 id = 0xFFFF;
    CNP3* engine = np3();
    BOOL low = FALSE;
    np3()->unloadAgedPresets(TRUE);
    engine->getIsMemoryLow(&low);
    if (low == TRUE) {
        RimTrace("CNP3ResourceManRequest::stateLoaded():  cannot capture\n");
        RimTrace("\t%s -- budget for Local WADs exceeded!\n", m_name);
        g_np3RequestsLoading_0030ACBC--;
        m_state = STATE_RELEASING;
        notify(1);
        return TRUE;
    }
    u32 count = *(u32*)m_buffer;
    if (count != 0) {
        if (!m_ids.setup(count, 0, NULL, NULL)) {
            RimTrace("CNP3ResourceManRequest::stateLoaded():  Not enough memory for ID list!  Unloading aged "
                     "Presets!\n");
            engine->unloadAgedPresets(TRUE);
            return TRUE;
        }
        CAudioManFront_BatchWaveLoadBegin_000E9C04(CSingleton<CAudioManFront>::getInstance());
        u32 offset = 4;
        RimTrace("CNP3ResourceRequest::stateLoaded():  Capturing %s...\n", m_name);
        for (u32 n = count; n != 0; n--) {
            u32 preset = *(u16*)(m_buffer + offset);
            id = preset;
            if (engine->capturePreset((u16)preset, FALSE, TRUE, FALSE, (u32)&CNP3::callbackPreset, (u16)preset, TRUE,
                                      TRUE) == TRUE)
                np3Ids(this)->append((const u16*)&id, NULL);
            offset += 2;
        }
        engine->updatePresets(FALSE);
    }
    NP3Delete<u8>(m_bufferBlock, TRUE);
    m_buffer = NULL;
    m_state = STATE_WAITING;
    return TRUE;
}

// The state machine runs until a handler fails or leaves the state as it was;
// a failure moves to STATE_PURGE (from STATE_PURGE: purged). Back at
// STATE_NONE the request shuts down.
// PON_TEST: conv=thiscall ret=int seeds=256 poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F00010C:{0|1|2|3|4|5|6|7|8|9|10|11|12|13|-1|0|12|8}
// PON_TEST: stub=0x000D5EC7:{0|1|1} out=0x000D5EC7:ecx@0xC:{12|1|12|2} stub=0x000D5E1A:{0|1|1} stub=0x000D6205:{0|1|1}
// PON_TEST: stub=0x000D5FB9:{0|1|1} stub=0x000D5FFE:{0|1|1} stub=0x000D5E39:{0|1|1} stub=0x000D613F:{0|1|1}
// PON_TEST: stub=0x000D618D:{0|1|1} stub=0x000D5EB8:{0|1|1} out=0x000D5EB8:ecx@0xC:0 stub=0x000D6478:{1}
PON_FUNC(0x000D6351) BOOL CNP3ResourceManRequest::update() {
    if (!m_isSetup)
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
        case STATE_LOADING:
            ok = stateLoading();
            break;
        case STATE_LOADED:
            ok = stateLoaded();
            break;
        case STATE_WAITING:
            ok = stateWaiting();
            break;
        case STATE_CAPTURING:
            ok = stateCapturing();
            break;
        case STATE_CAPTURED:
            ok = stateCaptured();
            break;
        case STATE_UNLOADING:
            ok = stateUnloading();
            break;
        case STATE_UNLOADED:
            m_state = STATE_RELEASING;
            ok = TRUE;
            break;
        case STATE_RELEASING:
            ok = stateReleasing();
            break;
        case STATE_RELEASED:
            m_state = STATE_DONE;
            ok = TRUE;
            break;
        case STATE_DONE:
        case STATE_PURGE:
            ok = stateDone();
            break;
        default:
            RimTrace("CNP3ResourceManRequest::update():  Invalid state %i!\n", state);
            ok = FALSE;
            break;
        }
        if (!ok || state == m_state)
            done = TRUE;
    } while (!done);
    if (!ok) {
        RimTrace("CNP3ResourceManRequest::update():  Failed to update state!\n");
        if (m_state != STATE_PURGE) {
            m_state = STATE_PURGE;
        } else {
            RimTrace("CNP3ResourceManRequest::update():  Request will be purged!\n");
            m_state = STATE_NONE;
        }
    }
    if (m_state == STATE_NONE)
        shutdown();
    return TRUE;
}

// Unloads (updating until done) and resets.
// PON_TEST: conv=thiscall ret=int poke=0x4F00010C:{0|0|6|6} poke=0x002EB6A4:0x40800100 stub=0x000D6351:{1}
// PON_TEST: out=0x000D6351:ecx@0xC:{0|6|0}
PON_FUNC(0x000D6478) BOOL CNP3ResourceManRequest::shutdown() {
    unload();
    while (m_state != STATE_NONE) {
        CSleeper::getInstance()->sleep(16666);
        update();
    }
    m_handle = -1;
    m_state = STATE_NONE;
    m_unload = FALSE;
    m_name[0] = 0;
    NP3Delete<u8>(m_bufferBlock, TRUE);
    m_buffer = NULL;
    m_ids.shutdown();
    m_startTime = 0xFFFFFFFF;
    m_numLoaded = 0;
    m_numRequested = 0;
    m_callback = NULL;
    m_user1 = 0;
    m_user2 = 0;
    m_waitFrames = 0;
    m_isSetup = FALSE;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000D64F2) CNP3ResourceManRequest::~CNP3ResourceManRequest() {
    shutdown();
}

// Sets the request up (names of 0x60 characters or more are refused).
// PON_TEST: conv=thiscall args=int,str:Sound/NP3_PSTL_Level01|a|0123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789,ptr,int,int ret=int
// PON_TEST: poke=0x4F000104:{0|0|1} stub=0x000D6478:{1}
PON_FUNC(0x000D653F) BOOL CNP3ResourceManRequest::setup(s32 handle, const char* name, NP3ResourceCallback callback,
                                                        u32 user1, u32 user2) {
    BOOL ok = FALSE;
    if (m_isSetup == TRUE)
        return TRUE;
    m_handle = handle;
    if (strlen(name) < 0x60) {
        strcpy(m_name, name);
        m_startTime = 0xFFFFFFFF;
        m_callback = callback;
        m_user1 = user1;
        m_user2 = user2;
        m_state = STATE_NONE;
        m_unload = FALSE;
        m_numLoaded = 0;
        m_buffer = NULL;
        m_bufferBlock = NULL;
        m_numRequested = 0;
        m_waitFrames = 0;
        m_isSetup = TRUE;
        ok = TRUE;
    } else {
        RimTrace("CNP3ResourceManFront::setup():  Filename %s is too long!\n", name);
        shutdown();
    }
    return ok;
}

// vftable slot 1: shuts this request down and, when the other one is set up,
// sets it up the same way and copies its state (not the buffer, not the ids).
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr poke=0x40000104:{0|1|2} stub=0x000D653F:{1|1|0}
PON_FUNC(0x000D65EF) CNP3ResourceManRequest& CNP3ResourceManRequest::operator=(const CNP3ResourceManRequest& other) {
    if (this != &other) {
        shutdown();
        if (other.m_isSetup == TRUE) {
            if (setup(other.m_handle, other.m_name, other.m_callback, other.m_user1, other.m_user2) == TRUE) {
                m_handle = other.m_handle;
                m_state = other.m_state;
                m_buffer = NULL;
                m_bufferBlock = NULL;
                m_unload = other.m_unload;
                m_numLoaded = other.m_numLoaded;
                m_numRequested = other.m_numRequested;
                m_startTime = other.m_startTime;
                m_waitFrames = other.m_waitFrames;
            } else {
                RimTrace("CNP3ResourceManRequest::operator=():  Failed to setup this Request!\n");
            }
        }
    }
    return *this;
}
