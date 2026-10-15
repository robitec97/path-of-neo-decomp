// AudioManWaveBack.h - CAudioManWaveBack, a wave as the audio manager's back
// end (worker thread) loads it: its header and body come from the source file
// through CDiskManBack; the state machine (update) runs once per back-end
// update; the front end hears about it through courier packets.
//
// Class name and base from RTTI (.?AVCAudioManWaveBack@@, base CAudioManWave,
// vftable 0x00297450, 8 slots: the base's slots 0-4 with shutdown overridden,
// then operator=, setup and update). Code: AudioManWaveBack.cpp (0x000E288C-
// 0x000E328E). Method names from the messages (operator=, setup, load,
// checkWaveHeader, callbackLoaded, loadHeader, loadBodyStatic,
// loadBodyStreaming, stateLoadedHeader, update) or descriptive.
//
// CAudioManWaveHeader, the 8-byte record at the start of a wave in its source
// file, is declared here too (its constructor 0x000E4077 starts the next
// translation unit, the bank front end's).
#pragma once
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Chain.h"
#include "NoisePilot3/unknown/AudioManWave.h"

// A wave's header (name a hypothesis): data size, channel count and sample
// rate. CAudioManBankBack preloads the headers of a whole source file into
// arrays of these (index = sample), or a wave loads its own.
class CAudioManWaveHeader {
public:
    CAudioManWaveHeader();        // 0x000E4077 (memset 0; next unit)
    ~CAudioManWaveHeader();       // empty: 0x00023ECD (folded)

    // `delete[]` of a header array (flags & 2) or `delete` of one header
    // (compiler-generated, emitted in CAudioManBankBack's range).
    void* vectorDeletingDestructor(u32 flags);   // 0x000DD9D1

    // NoisePilot3's class-level operators; operator new[] / delete[] are the
    // folded tail calls 0x000E408B / 0x00011724.
    static void* operator new(unsigned int size) noexcept { return NP3_ClassNew_000E6242(size); }
    static void* operator new[](unsigned int size) noexcept;   // 0x000E408B
    static void operator delete(void* p) { NP3_ClassDelete_000E449A(p); }
    static void operator delete[](void* p);                    // 0x00011724

    u32 m_size;         // 0x00 data bytes (0 = empty)
    u16 m_channels;     // 0x04 1, 2 or 6
    u16 m_sampleRate;   // 0x06
};
PON_SIZE(CAudioManWaveHeader, 8);

// Header arrays and single headers (emitted in CAudioManBankBack's range).
template <> void NP3New<CAudioManWaveHeader>(CAudioManWaveHeader*& p, u32 count);       // 0x000DD917
template <> void NP3Delete<CAudioManWaveHeader>(CAudioManWaveHeader*& p, BOOL array);   // 0x000DDF91

class CAudioManWaveBack : public CAudioManWave {
public:
    // m_flags, the back end's bits.
    enum {
        FLAG_BACK_SETUP = 0x100,
        FLAG_UNLOAD = 0x200,          // unload requested
        FLAG_BATCHED = 0x400,         // loaded within a batch (CAudioManBankBack::batchWaveLoadBegin)
        FLAG_SHARED_HEADER = 0x800,   // m_header points into the bank's preloaded headers
        FLAG_BACK = 0xF00,
    };
    // m_state (update()).
    enum {
        STATE_NONE = 0,
        STATE_READY = 1,              // load the header (or take the preloaded one)
        STATE_LOADING_HEADER = 2,
        STATE_LOADED_HEADER = 3,      // check it, load the body
        STATE_LOADING_BODY = 4,
        STATE_LOADED_BODY = 5,
        STATE_NOTIFY_LOADED = 6,      // tell the front end, once the loads are done
        STATE_LOADED = 7,             // playable until an unload is requested
        STATE_FAILED = 8,             // tell the front end
        STATE_UNLOADING = 9,          // free header and body
        STATE_UNLOADED = 10,
        STATE_DONE = 11,
        STATE_PURGE = 12,             // failed: shut down on the next pass
    };

    CAudioManWaveBack();                                                   // 0x000E288C
    virtual ~CAudioManWaveBack();                                          // 0x000E3020 (slot 0: 0x000E314E)
    virtual BOOL shutdown();                                               // slot 4, 0x000E2B80
    virtual CAudioManWaveBack& operator=(const CAudioManWaveBack& other);  // slot 5, 0x000E28DC
    virtual BOOL setup(s32 handle, u16 sample, u16 file, u32 offset, BOOL streaming, BOOL looping,
                       BOOL queueable, BOOL budgeted, BOOL priority9, BOOL priority10, BOOL priorityUp,
                       s32 frontHandle);                                   // slot 6, 0x000E299D
    virtual BOOL update();                                                 // slot 7, 0x000E316A

    BOOL load();                    // 0x000E2A2F: none -> ready
    // Requests the unload (one body with the NP3 instances' vftable slot 30).
    BOOL unload();                  // 0x000E2A50
    // State 7 and no unload requested (emitted with CAudioManBankBack's code).
    BOOL getIsLoaded();             // 0x000DD4B5
    u32 getBodyOffset();            // 0x000E2A67: header offset + 8
    BOOL stateLoadingHeader();      // 0x000E2A6E
    BOOL stateLoadingBody();        // 0x000E2A83
    BOOL stateLoaded();             // 0x000E2A98
    BOOL checkWaveHeader();         // 0x000E2AA9
    // CDiskManBack completion callback (context: the expected size).
    static void callbackLoaded(u32 bytesRead, u32 expected, CAudioManWaveBack* wave);   // 0x000E2AE4
    // Bytes of one frame (both voice frames' size) for the wave's channel count.
    u32 getFrameSize();             // 0x000E2B15
    BOOL stateLoadedBody();         // 0x000E2B3F
    BOOL releaseHeader();           // 0x000E2B63
    BOOL stateNotifyLoaded();       // 0x000E2BD4
    BOOL stateFailed();             // 0x000E2C51
    BOOL loadHeader();              // 0x000E2C8C
    BOOL loadBodyStatic(u32 offset);       // 0x000E2D95
    BOOL loadBodyStreaming(u32 offset);    // 0x000E2E90
    BOOL loadBody();                // 0x000E2F99
    BOOL releaseBody();             // 0x000E2FC8
    BOOL stateReady();              // 0x000E3058
    BOOL stateLoadedHeader();       // 0x000E3091
    BOOL stateUnloading();          // 0x000E30F8

    s32 m_state;                     // 0x14 STATE_*
    s32 m_frontHandle;               // 0x18 the front end's handle (packets)
    CAudioManWaveHeader* m_header;   // 0x1C
    u16 m_loadsDone;                 // 0x20 completed disc requests
    u16 m_loadsRequested;            // 0x22 disc requests made
    u8* m_body;                      // 0x24 the body (static) or the first frame (streaming)
};
PON_SIZE(CAudioManWaveBack, 0x28);
