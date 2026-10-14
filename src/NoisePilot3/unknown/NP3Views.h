// NP3Views.h - minimal views of NoisePilot3 classes whose code lies in other
// files' ranges (presets, instances, sequences, resource manager, audio
// manager front end, interactive music), as NP3.cpp uses them: sizes, the
// fields it touches, the virtual slots it calls and the out-of-line members
// it calls (bound by address in NP3.cpp). Class names from RTTI or their
// messages; member names descriptive unless a message names them. These are
// not full declarations: the files that reconstruct these classes should
// replace them with their own headers.
#pragma once
#include "NoisePilot3/unknown/NP3Group.h"
#include "NoisePilot3/unknown/NP3Instance.h"

// ---- presets (RTTI CNP3Preset, vftable 0x0028EEAC, 0xC0 bytes) ------------------------------
class CNP3Preset : public CHeapBase {
public:
    CNP3Preset();                                                   // 0x000D3496
    virtual ~CNP3Preset();                                          // 0x000D3F9D
    virtual CNP3Preset& operator=(const CNP3Preset& other);         // slot 1
    virtual BOOL operator==(const CNP3Preset& other);               // slot 2

    BOOL addRef();                    // 0x000C9A1B: ++m_refCount unless 0xFFFF
    BOOL release();                   // 0x000C9A36: --m_refCount unless 0
    BOOL getIsLoaded();               // 0x000C9A4F: state 6 and not flag 2 (name descriptive)
    BOOL unload_D3F1D();              // 0x000D3F1D
    BOOL update();                    // 0x000D3E01
    BOOL setup(s32 index, u16 id, u32 offset, u32 a4, u32 a5, u32 a6, u32 a7, u32 a8);   // 0x000D3FE7
    BOOL unloadData();                // 0x000D353E ("CNP3Preset::unloadData()")
    BOOL loadAbort();                 // 0x000D35D6 ("CNP3Preset::loadAbort()")
    BOOL load();                      // 0x000D38F5

    u32 m_flags;          // 0x04
    s32 m_index;          // 0x08 index in CNP3's preset train
    u32 m_id;             // 0x0C (the train's key: its low halfword)
    u8 m_10[0x18 - 0x10];
    s32 m_state;          // 0x18
    u8 m_1C[0xA0 - 0x1C];
    u16 m_refCount;       // 0xA0
    u16 m_loadRetries;    // 0xA2
    u8 m_A4[0xB0 - 0xA4];
    CNP3PresetData m_data;   // 0xB0 (m_data.m_06 = group id, 0xFFFF = none)
};
PON_SIZE(CNP3Preset, 0xC0);

// ---- instances --------------------------------------------------------------------------------
// RTTI CNP3SampleInstance (vftable 0x00290C2C, 33 slots, 0x94 bytes).
class CNP3SampleInstance : public CNP3Instance {
public:
    CNP3SampleInstance();                                                     // 0x000D6678
    virtual ~CNP3SampleInstance();                                            // 0x000D73BC
    virtual s32 getType();                                                    // slot 24
    virtual CNP3SampleInstance& operator=(const CNP3SampleInstance& other);   // slot 25
    virtual BOOL operator==(const CNP3SampleInstance& other);                 // slot 26
    virtual BOOL update();                                                    // slot 27
    virtual BOOL play();                                                      // slot 28
    virtual BOOL giveUp();                                                    // slot 29 (name descriptive)
    virtual BOOL stop();                                                      // slot 30
    virtual BOOL setSampleGain(f32 gain, BOOL a2);                            // slot 31
    virtual BOOL setSamplePitch(f32 pitch, BOOL a2);                          // slot 32

    BOOL enqueue(u32 sample);       // 0x000D6B46
    BOOL dequeue();                 // 0x000D6B8D
    BOOL getIsFailed();             // 0x000C9A07: state 4 or 9 (descriptive)
    // The audio manager's events 0-9 (callbackAudioMan; names descriptive).
    BOOL onAudioMan0();             // 0x000D70AD
    BOOL onAudioMan1();             // 0x000D70EF
    BOOL onAudioMan2();             // 0x000D68DD
    BOOL onAudioMan3();             // 0x000D7131
    BOOL onAudioMan4();             // 0x000D6909
    BOOL onAudioMan5();             // 0x000D691D
    BOOL onAudioMan6();             // 0x000D6931
    BOOL onAudioMan7();             // 0x000D6945
    BOOL onAudioMan8();             // 0x000D696F
    BOOL onAudioMan9();             // 0x000D6983

    s32 m_state;                    // 0x60
    u8 m_64[0x74 - 0x64];
    s32 m_priority;                 // 0x74 0..100 (CNP3 keeps the instances sorted by it)
    u8 m_78[0x7E - 0x78];
    u16 m_retries;                  // 0x7E load / play retries
    u8 m_80[0x94 - 0x80];
};
PON_SIZE(CNP3SampleInstance, 0x94);

// RTTI CNP3PresetInstance (vftable 0x0028F194, 30 slots, 0xF4 bytes).
class CNP3PresetInstance : public CNP3Instance {
public:
    CNP3PresetInstance();                                                     // 0x000D41F7
    virtual ~CNP3PresetInstance();                                            // 0x000D4FC3
    virtual s32 getType();                                                    // slot 24
    virtual CNP3PresetInstance& operator=(const CNP3PresetInstance& other);   // slot 25
    virtual BOOL operator==(const CNP3PresetInstance& other);                 // slot 26
    virtual BOOL update(f32 dt, f32 a2);                                      // slot 27
    virtual BOOL load();                                                      // slot 28
    virtual BOOL stop();                                                      // slot 29

    BOOL onPresetLoaded();                    // 0x000D4314 (name descriptive)
    BOOL onPresetFailed();                    // 0x000D4325 (name descriptive)
    // A sample instance's events 0-3, 7-9 (callbackNP3; names descriptive).
    BOOL onSample0(u32 user2, s32 sampleIndex);   // 0x000D4346
    BOOL onSample1(u32 user2, s32 sampleIndex);   // 0x000D4356
    BOOL onSample2(u32 user2, s32 sampleIndex);   // 0x000D782D (folded)
    BOOL onSample3(u32 user2, s32 sampleIndex);   // 0x000D47C0
    BOOL onSample7(u32 user2, s32 sampleIndex);   // 0x000D4837
    BOOL onSample8(u32 user2, s32 sampleIndex);   // 0x000D48AE
    BOOL onSample9(u32 user2, s32 sampleIndex);   // 0x000D4375

    s32 m_state;          // 0x60 2 = waiting for its preset
    s32 m_presetIndex;    // 0x64 -1 = none
    u8 m_68[0xF4 - 0x68];
};
PON_SIZE(CNP3PresetInstance, 0xF4);

// RTTI CNP3SequenceInstance (vftable 0x00291A0C, 30 slots, 0x88 bytes).
class CNP3SequenceInstance : public CNP3Instance {
public:
    CNP3SequenceInstance();                                                       // 0x000D7760
    virtual ~CNP3SequenceInstance();                                              // 0x000D7C6B
    virtual s32 getType();                                                        // slot 24
    virtual CNP3SequenceInstance& operator=(const CNP3SequenceInstance& other);   // slot 25
    virtual BOOL operator==(const CNP3SequenceInstance& other);                   // slot 26
    virtual BOOL update(f32 dt);                                                  // slot 27
    virtual BOOL load();                                                          // slot 28
    virtual BOOL stop();                                                          // slot 29

    // A preset instance's events (callbackNP3; names descriptive).
    BOOL onPreset(u32 user2, s32 presetInstanceIndex);    // 0x000D782D: events 0, 1, 3, 7, 8
    BOOL onPreset2(u32 user2, s32 presetInstanceIndex);   // 0x000D7839
    BOOL onPreset9(u32 user2, s32 presetInstanceIndex);   // 0x000D7A8E

    u8 m_60[0x88 - 0x60];
};
PON_SIZE(CNP3SequenceInstance, 0x88);

// ---- sequences (RTTI CNP3Sequence, vftable 0x00291980, 0x1A bytes, packed) -------------------
#pragma pack(push, 2)
class CNP3Sequence : public CHeapBase {
public:
    CNP3Sequence();                                                 // 0x000D75CB
    virtual ~CNP3Sequence();                                        // slot 0 (0x000CA7DE); 0x000D7676
    virtual CNP3Sequence& operator=(const CNP3Sequence& other);     // slot 1
    virtual BOOL operator==(const CNP3Sequence& other);             // slot 2

    // The compiler's vector deleting destructor (slot 0), emitted in NP3.cpp's range.
    void* vectorDeletingDestructor(u32 flags);                      // 0x000CA7DE
    BOOL shutdown();                                                // 0x000D762B
    BOOL set(const u8* record);                                     // 0x000D76EA

    u32 m_flags;              // 0x04 bit 0 set up
    u8 m_08[0x1A - 0x08];
};
#pragma pack(pop)
PON_SIZE(CNP3Sequence, 0x1A);

// ---- singletons NP3.cpp creates / uses -----------------------------------------------------
#include "NoisePilot3/unknown/Singleton.h"

// RTTI CAudioManFront (base CSingleton<CAudioManFront>, vftable 0x00298C00,
// 0x208 bytes): the audio manager's front end (its own files).
class CAudioManFront : public CSingleton<CAudioManFront> {
public:
    CAudioManFront();                // 0x000E9A06
    virtual ~CAudioManFront();       // 0x000EA45F

    // The compiler's vector deleting destructor (slot 0), emitted in NP3.cpp's range.
    void* vectorDeletingDestructor(u32 flags);   // 0x000CAA85

    BOOL setSourceFilename(u32 index, const char* name, s32 kind);   // 0x000E9AE3
    BOOL releaseWave(u32 sample, BOOL a2);                           // 0x000E9BD0
    BOOL removeSampleCallback(u32 a1, u32 a2);                       // 0x000E9C36
    BOOL releasePlayState(u32 playState);                            // 0x000E9EBE
    BOOL setIsUsingHeadphones(BOOL on);                              // 0x000E9FF2
    BOOL setListener(const CAudioManVector* position, const CAudioManVector* up,
                     const CAudioManVector* front);                  // 0x000E9DC8
    BOOL captureWave(u32 sampleId, s32 kind, u32 offset, u32 a4, u32 a5, u32 a6, u32 a7, u32 a8, u32 a9, u32 a10,
                     u32 a11, u32 a12, u32 a13, u32 a14, u32 a15);   // 0x000E9BB0
    BOOL unloadAgedWaves();                                          // 0x000E9BEB
    BOOL update(BOOL a1, BOOL a2);                                   // 0x000EA3C2
    BOOL setup(const class CAudioManConfig* config);                 // 0x000EA4B8
    BOOL getAreVoicesFree(u32 a1, u32 a2, BOOL* out);                // 0x000E9DE3 (name descriptive)
    BOOL queuePlayState(u32 a1, u32 a2, u32 a3, u32 callback, s32 user1, u32 user2);   // 0x000E9F0F
    BOOL playPlayState(u32 a1, u32 a2, u32 callback, s32 user1, u32 user2, s32* outHandle1,
                       s32* outHandle2);                             // 0x000E9DFE

    u8 m_04[0x84 - 4];
    u32 m_memoryUsed;     // 0x84 (compared with the resource manager's budget; name descriptive)
    u8 m_88[0x208 - 0x88];
};
PON_SIZE(CAudioManFront, 0x208);

// RTTI CNP3ResourceManRequest (vftable 0x00290A10, 0xC8 bytes): a resource
// manager request; it holds a CChain<unsigned short> at +0x2C.
class CNP3ResourceManRequest : public CHeapBase {
public:
    CNP3ResourceManRequest();                                                       // 0x000D61B5
    virtual ~CNP3ResourceManRequest();                                              // 0x000D64F2
    virtual CNP3ResourceManRequest& operator=(const CNP3ResourceManRequest& other); // slot 1
    virtual BOOL operator==(const CNP3ResourceManRequest& other);                   // slot 2

    u8 m_04[0xC8 - 4];
};
PON_SIZE(CNP3ResourceManRequest, 0xC8);

// RTTI CNP3ResourceMan (base CSingleton<CNP3ResourceMan>, vftable 0x002906B8,
// 0x40 bytes): loads the local WADs; holds a CChain<CNP3ResourceManRequest> at +8.
class CNP3ResourceMan : public CSingleton<CNP3ResourceMan> {
public:
    CNP3ResourceMan();               // 0x000D5BD5
    virtual ~CNP3ResourceMan();      // 0x000D5BF7

    // The compiler's vector deleting destructor (slot 0), emitted in NP3.cpp's range.
    void* vectorDeletingDestructor(u32 flags);   // 0x000CAB1E

    BOOL unload(s32 handle);                                          // 0x000D591D
    BOOL release(s32 handle);                                         // 0x000D5AA1 (name descriptive)
    BOOL update();                                                    // 0x000D5B59
    BOOL setup(u32 budget);                                           // 0x000D5C4A
    BOOL setCallback(u32 a1, u32 a2, u32 a3, u32 a4);                 // 0x000D596C
    BOOL load(const char* name, u32 a2, u32 a3, u32 a4, s32* outHandle);   // 0x000D5CE3

    u8 m_04[0x3C - 4];
    u32 m_budget;         // 0x3C 0x200000 or 0x280000 (name descriptive)
};
PON_SIZE(CNP3ResourceMan, 0x40);

// The audio manager's configuration (RTTI CAudioManConfig, base CHeapBase,
// vftable 0x00298BE8, 0xEC bytes): names of the DSP image and the global sample
// WAD, voice / buffer counts and the listener space factors. Its name setters
// are emitted before NP3.cpp's range.
class CAudioManConfig : public CHeapBase {
public:
    CAudioManConfig();                              // 0x000E9737
    virtual ~CAudioManConfig();                     // 0x000E9785
    BOOL setDspImageName(const char* name);         // 0x000C9996 (refused when 0x60 chars or longer)
    BOOL setSampleWadName(const char* name);        // 0x000C99C2

    char m_dspImage[0x60];      // 0x04
    u32 m_64;                   // 0x64
    u32 m_68;                   // 0x68
    u32 m_6C;                   // 0x6C
    u32 m_70;                   // 0x70
    u32 m_74;                   // 0x74
    u32 m_78;                   // 0x78
    u32 m_7C;                   // 0x7C
    char m_sampleWad[0x60];     // 0x80
    f32 m_E0;                   // 0xE0 30
    void* m_spaceFactors;       // 0xE4
    u32 m_numSpaceFactors;      // 0xE8
};
PON_SIZE(CAudioManConfig, 0xEC);

// The interactive music system (RTTI CIMS; its file precedes NP3.cpp). Only
// what CNP3 calls: the out-of-line getInstance (0x000C87EE), the set-up flag,
// pause and resume.
class CIMS {
public:
    static CIMS* getInstance();      // 0x000C87EE (create, then the instance)
    static BOOL destroy();           // 0x000C7A25
    BOOL update(f32 dt);             // 0x000C9840
    static BOOL create();            // 0x000C87C7
    BOOL pause();                    // 0x000C7F94
    BOOL resume(BOOL all);           // 0x000C7FD3
    BOOL stop(BOOL a1);              // 0x000C8342 (name descriptive)

    void* m_vptr;     // 0x00
    u32 m_isSetup;    // 0x04
};

// The reverb manager (name from "CNP3::setup():  Failed to setup ReverbMan!";
// its file follows NP3.cpp's neighbours). getInstance is out of line
// (0x000D8EA9: create, then the instance 0x0030ACC0).
class CNP3ReverbMan {
public:
    static CNP3ReverbMan* getInstance();     // 0x000D8EA9
    static BOOL destroy();                   // 0x000D8594
    BOOL update();                           // 0x000D85AF
    BOOL setup();                            // 0x000D8D0F
    BOOL setIsPaused(BOOL paused, BOOL a2);  // 0x000D8BD5 (name descriptive)
};
