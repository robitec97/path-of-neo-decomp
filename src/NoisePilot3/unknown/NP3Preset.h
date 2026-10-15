// NP3Preset.h - CNP3Preset, a loaded NoisePilot3 preset: its data (header and
// layers, read from the presets' WAD) and the samples it captured for its
// layers, driven by a state machine (update()). CNP3 keeps the presets in a
// CTrain<CNP3Preset>, keyed by the id's low halfword. Code: NP3Preset.cpp
// (0x000D3454-0x000D41CB).
//
// Class name and base from RTTI (.?AVCNP3Preset@@, base CHeapBase, vftable
// 0x0028EEAC: scalar deleting destructor 0x000D40AC, operator= 0x000D40C8,
// operator== 0x000D352C). Method names come from the "CNP3Preset::<name>()"
// messages where a method has one (loadAbort, unloadData, callbackLoaded,
// callbackAudioMan, stateReady, update, setup, operator=); the others are
// descriptive. NP3.cpp sees this class through NP3Views.h (a minimal view).
#pragma once
#include "NoisePilot3/unknown/NP3Group.h"

// The preset's owner callback (cdecl): event (0 loaded, 1 load aborted), the
// preset's index, the user word. CNP3::callbackPreset is one.
typedef void (*NP3PresetCallback)(s32 event, s32 index, u32 user);

// The header record read from the load buffer (a local of stateLoaded()). Its
// destructor is out of line and empty (the folded empty function 0x00023ECD,
// called at the end of the local's life), while ~CNP3PresetData has the
// header's destructor inlined: so the original header class most likely had
// an inline empty destructor that MSVC called out of line here (hypothesis).
// The wrapper gives clang an out-of-line destructor without changing
// NP3Group.h (config/symbols.d/NP3Preset.tsv maps it).
class CNP3PresetHeaderLocal : public CNP3PresetHeader {
public:
    ~CNP3PresetHeaderLocal();   // 0x00023ECD (empty)
};

class CNP3Preset : public CHeapBase {
public:
    // m_flags bits (names descriptive).
    enum {
        FLAG_SETUP = 0x01,
        FLAG_UNLOAD = 0x02,      // unload requested (unload(), loadAbort())
        FLAG_CAPTURING = 0x04,   // set around each sample capture of stateLoaded()
        FLAG_08 = 0x08,          // setup argument: counts loads in m_loadCount
        FLAG_10 = 0x10,          // capturePreset argument: counted in g_np3PresetsLoading10_0030ACB4
        FLAG_20 = 0x20,          // capturePreset argument: fast disk priority
        FLAG_40 = 0x40,          // setup argument: fast disk priority (ignored with FLAG_80)
        FLAG_80 = 0x80,          // setup argument: fastest disk priority
    };
    // m_state values (names descriptive; see update()).
    enum {
        STATE_NONE = 0,
        STATE_READY = 1,            // request the data load
        STATE_LOADING = 2,          // waiting for callbackLoaded
        STATE_LOADED = 3,           // parse the data, capture the layers' samples
        STATE_CAPTURING = 4,        // waiting for callbackAudioMan
        STATE_CAPTURED = 5,
        STATE_PLAYABLE = 6,
        STATE_CAPTURE_FAILED = 7,
        STATE_FAILED = 8,
        STATE_UNLOADING = 9,
        STATE_UNLOADED = 10,
        STATE_DONE = 11,
        STATE_PURGE = 12,
    };

    CNP3Preset();                                                   // 0x000D3496
    virtual ~CNP3Preset();                                          // slot 0 (0x000D40AC); 0x000D3F9D
    virtual CNP3Preset& operator=(const CNP3Preset& other);         // slot 1, 0x000D40C8
    virtual BOOL operator==(const CNP3Preset& other);               // slot 2, 0x000D352C

    // Header helpers emitted before NP3.cpp's range (CIMS's file).
    BOOL addRef();                    // 0x000C9A1B: ++m_refCount unless 0xFFFF
    BOOL release();                   // 0x000C9A36: --m_refCount unless 0
    BOOL getIsLoaded();               // 0x000C9A4F: state 6 and not FLAG_UNLOAD

    // Flag setters (one folded body each, shared with other classes' setters
    // of the same bit; names descriptive).
    BOOL setFlag08(BOOL on);          // 0x000D3454
    BOOL setFlag40(BOOL on);          // 0x000D346A
    BOOL setFlag80(BOOL on);          // 0x000D3480

    BOOL unload();                    // 0x000D353E: requests the unload (NP3Views.h: "unloadData")
    BOOL stateLoading();              // 0x000D3552
    BOOL stateCapturing();            // 0x000D356D
    BOOL stateFailed();               // 0x000D3588
    BOOL stateUnloaded();             // 0x000D359D
    BOOL notify(s32 event);           // 0x000D35BA
    BOOL loadAbort();                 // 0x000D35D6
    BOOL stateCaptured();             // 0x000D360E
    BOOL statePlayable();             // 0x000D36A5
    BOOL stateCaptureFailed();        // 0x000D36D5
    // 0x000D372A: its message says "CNP3Preset::unloadData()"; NP3.cpp binds
    // that name to 0x000D353E (NP3Views.h), so this one is releaseData.
    BOOL releaseData();
    static void callbackLoaded(u32 bytesRead, u32 size, s32 index);              // 0x000D37DB
    static void callbackAudioMan(s32 event, u32 a2, s32 index, u32 layer);       // 0x000D3885
    BOOL load();                      // 0x000D38F5
    BOOL stateReady();                // 0x000D393C
    BOOL stateLoaded();               // 0x000D3B0E
    BOOL stateUnloading();            // 0x000D3DD6
    BOOL update();                    // 0x000D3E01
    BOOL shutdown();                  // 0x000D3F1D (NP3Views.h: "unload_D3F1D")
    BOOL setup(s32 index, u16 id, s32 fileOffset, BOOL flag08, BOOL flag40, BOOL flag80,
               NP3PresetCallback callback, u32 user);   // 0x000D3FE7

    u32 m_flags;                    // 0x04 FLAG_*
    s32 m_index;                    // 0x08 index in CNP3's preset train, -1 = none
    u32 m_id;                       // 0x0C (a halfword)
    NP3PresetCallback m_callback;   // 0x10
    u32 m_user;                     // 0x14
    s32 m_state;                    // 0x18 STATE_*
    s32 m_fileOffset;               // 0x1C offset of the data in the presets' WAD, -1 = none
    u16 m_samples[32];              // 0x20 captured sample per layer, 0xFFFF = none
    u16 m_voices[32];               // 0x60 the capture's second handle per layer (removeSampleCallback)
    u16 m_refCount;                 // 0xA0
    u16 m_loadCount;                // 0xA2 loads with FLAG_08
    u8* m_buffer;                   // 0xA4 load buffer (m_bufferBlock aligned to 0x40)
    u8* m_bufferBlock;              // 0xA8
    u16 m_numLoaded;                // 0xAC samples captured / data loaded
    u16 m_numRequested;             // 0xAE samples requested / loads requested
    CNP3PresetData m_data;          // 0xB0
};
PON_SIZE(CNP3Preset, 0xC0);
PON_OFFSET(CNP3Preset, m_samples, 0x20);
PON_OFFSET(CNP3Preset, m_refCount, 0xA0);
PON_OFFSET(CNP3Preset, m_data, 0xB0);
