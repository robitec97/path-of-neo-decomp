// NP3ResourceManRequest.h - CNP3ResourceManRequest, one "local WAD" load of the
// resource manager: it reads the file's preset id list (0x800 bytes) and
// captures every preset in it, then releases them on unload. Code:
// NP3ResourceManRequest.cpp (0x000D5DC7-0x000D6677).
//
// Class name and base from RTTI (.?AVCNP3ResourceManRequest@@, base CHeapBase,
// vftable 0x00290A10: scalar deleting destructor 0x000D65D3, operator=
// 0x000D65EF, operator== 0x000F0919 (folded: compares the set-up flags)).
// Method names from the "CNP3ResourceManRequest::<name>()" messages where a
// method has one (load() prints "CNP3ResourceMan::load()", setup() prints
// "CNP3ResourceManFront::setup()"); the others are descriptive.
#pragma once
#include "NoisePilot3/unknown/NP3Chains.h"

// The owner's callback (cdecl): event (0 captured, 1 failed, 2 done), the
// request's handle, the two user words.
typedef void (*NP3ResourceCallback)(s32 event, s32 handle, u32 user1, u32 user2);

class CNP3ResourceManRequest : public CHeapBase {
public:
    // m_state values (names descriptive; see update()).
    enum {
        STATE_NONE = 0,
        STATE_READY = 1,        // request the id list
        STATE_LOADING = 2,      // waiting for callbackDiskMan
        STATE_LOADED = 3,       // capture the presets
        STATE_WAITING = 4,      // until no FLAG_10 preset is loading
        STATE_CAPTURING = 5,    // until every preset is loaded
        STATE_CAPTURED = 6,     // until the unload request
        STATE_UNLOADING = 7,    // release the presets
        STATE_UNLOADED = 8,
        STATE_RELEASING = 9,    // free the id list and the buffer
        STATE_RELEASED = 10,
        STATE_DONE = 11,
        STATE_PURGE = 12,
    };

    CNP3ResourceManRequest();                                                         // 0x000D61B5
    virtual ~CNP3ResourceManRequest();                                                // slot 0 (0x000D65D3); 0x000D64F2
    virtual CNP3ResourceManRequest& operator=(const CNP3ResourceManRequest& other);   // slot 1, 0x000D65EF
    virtual BOOL operator==(const CNP3ResourceManRequest& other);                     // slot 2, 0x000F0919 (folded)

    BOOL load();                                                      // 0x000D5DC7
    BOOL unload();                                                    // 0x000D5DE9
    BOOL setCallback(NP3ResourceCallback callback, u32 user1, u32 user2);   // 0x000D5DF5
    BOOL stateLoading();                                              // 0x000D5E1A
    BOOL stateCaptured();                                             // 0x000D5E39
    BOOL notify(s32 event);                                           // 0x000D5E49
    static void callbackDiskMan(u32 bytesRead, u32 size, CNP3ResourceManRequest* request);   // 0x000D5E68
    BOOL stateDone();                                                 // 0x000D5EB8
    BOOL stateReady();                                                // 0x000D5EC7
    BOOL stateWaiting();                                              // 0x000D5FB9
    BOOL stateCapturing();                                            // 0x000D5FFE
    BOOL stateUnloading();                                            // 0x000D613F
    BOOL stateReleasing();                                            // 0x000D618D
    BOOL stateLoaded();                                               // 0x000D6205
    BOOL update();                                                    // 0x000D6351
    BOOL shutdown();                                                  // 0x000D6478
    BOOL setup(s32 handle, const char* name, NP3ResourceCallback callback, u32 user1, u32 user2);   // 0x000D653F

    u32 m_isSetup;                    // 0x04
    s32 m_handle;                     // 0x08 index in the resource manager's list, -1 = none
    s32 m_state;                      // 0x0C STATE_*
    u32 m_unload;                     // 0x10 unload requested
    u8* m_buffer;                     // 0x14 the id list (m_bufferBlock aligned to 0x40)
    u8* m_bufferBlock;                // 0x18
    u16 m_numLoaded;                  // 0x1C
    u16 m_numRequested;               // 0x1E
    NP3ResourceCallback m_callback;   // 0x20
    u32 m_user1;                      // 0x24
    u32 m_user2;                      // 0x28
    CChain<u16> m_ids;                // 0x2C the presets captured
    char m_name[0x60];                // 0x60 the file name
    u32 m_startTime;                  // 0xC0 when capturing started (ms), -1 = not
    u32 m_waitFrames;                 // 0xC4 updates spent capturing
};
PON_SIZE(CNP3ResourceManRequest, 0xC8);
PON_OFFSET(CNP3ResourceManRequest, m_ids, 0x2C);
PON_OFFSET(CNP3ResourceManRequest, m_name, 0x60);
