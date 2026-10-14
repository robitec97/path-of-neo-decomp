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
    BOOL getIsAged();                 // 0x000C9A4F: state 6 and not flag 2 (name descriptive)
    BOOL unload_D3F1D();              // 0x000D3F1D
    BOOL update();                    // 0x000D3E01
    BOOL setup_D3FE7(u16 id, CNP3PresetData* data);   // 0x000D3FE7 (arguments: see NP3.cpp)
    BOOL fn_D353E();                  // 0x000D353E
    BOOL fn_D35D6();                  // 0x000D35D6
    BOOL fn_D38F5();                  // 0x000D38F5

    u32 m_flags;          // 0x04
    s32 m_index;          // 0x08 index in CNP3's preset train
    u32 m_id;             // 0x0C (the train's key: its low halfword)
    u8 m_10[0x18 - 0x10];
    s32 m_state;          // 0x18
    u8 m_1C[0xA0 - 0x1C];
    u16 m_refCount;       // 0xA0
    u8 m_A2[0xB0 - 0xA2];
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
    virtual BOOL vf27();                                                      // slot 27
    virtual BOOL play();                                                      // slot 28
    virtual BOOL vf29();                                                      // slot 29
    virtual BOOL stop();                                                      // slot 30
    virtual BOOL setSampleGain(f32 gain, BOOL a2);                            // slot 31
    virtual BOOL setSamplePitch(f32 pitch, BOOL a2);                          // slot 32

    BOOL enqueue(u32 sample);       // 0x000D6B46
    BOOL dequeue();                 // 0x000D6B8D

    u8 m_60[0x94 - 0x60];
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
    virtual BOOL vf27();                                                      // slot 27
    virtual BOOL load();                                                      // slot 28
    virtual BOOL stop();                                                      // slot 29

    u8 m_60[0x64 - 0x60];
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
    virtual BOOL vf27();                                                          // slot 27
    virtual BOOL load();                                                          // slot 28
    virtual BOOL stop();                                                          // slot 29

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

    u8 m_04[0x208 - 4];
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

    u8 m_04[0x40 - 4];
};
PON_SIZE(CNP3ResourceMan, 0x40);

// The interactive music system (RTTI CIMS; its file precedes NP3.cpp). Only
// what CNP3 calls: the out-of-line getInstance (0x000C87EE), the set-up flag,
// pause and resume.
class CIMS {
public:
    static CIMS* getInstance();      // 0x000C87EE (create, then the instance)
    static BOOL create();            // 0x000C87C7
    BOOL pause();                    // 0x000C7F94
    BOOL resume(BOOL all);           // 0x000C7FD3

    void* m_vptr;     // 0x00
    u32 m_isSetup;    // 0x04
};

// The reverb manager (name from "CNP3::setup():  Failed to setup ReverbMan!";
// its file follows NP3.cpp's neighbours). getInstance is out of line
// (0x000D8EA9: create, then the instance 0x0030ACC0).
class CNP3ReverbMan {
public:
    static CNP3ReverbMan* getInstance();     // 0x000D8EA9
    BOOL setup();                            // 0x000D8D0F
    BOOL setIsPaused(BOOL paused, BOOL a2);  // 0x000D8BD5 (name descriptive)
};
