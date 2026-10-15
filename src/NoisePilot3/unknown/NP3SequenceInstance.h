// NP3SequenceInstance.h - CNP3SequenceInstance, a playing sequence: it plays
// the sequence's presets one after another (in order or at random, prefetching
// one that is not loaded), as up to 8 preset instances, with a random gap.
// Code: NP3SequenceInstance.cpp (0x000D7760-0x000D821C).
//
// Class name and base from RTTI (.?AVCNP3SequenceInstance@@, base
// CNP3Instance, vftable 0x00291A0C with 30 slots). Method names from the
// "CNP3SequenceInstance::<name>()" messages where a method has one; the others
// are descriptive (onPreset / onPreset2 are the first NP3.cpp view's names).
#pragma once
#include "NoisePilot3/unknown/NP3Instance.h"

class CNP3SequenceInstance : public CNP3Instance {
public:
    // m_flags bits of this class (the base keeps bits 0-2; names descriptive).
    enum {
        FLAG_SETUP = 0x100,
        FLAG_STOP = 0x200,       // stop requested (slot 29), or nothing left to play
        FLAG_PLAYING = 0x400,    // a preset instance started (event 2 sent)
    };
    // m_state values (names descriptive; see update()).
    enum {
        STATE_NONE = 0,
        STATE_READY = 1,
        STATE_PRE_PLAYING = 2,
        STATE_PLAYING = 3,
        STATE_PRE_STOPPING = 4,
        STATE_STOPPING = 5,    // waiting for the preset instances to finish
        STATE_STOPPED = 6,
        STATE_DONE = 7,
        STATE_PURGE = 8,
    };

    CNP3SequenceInstance();                                                       // 0x000D7760
    virtual ~CNP3SequenceInstance();                                              // slot 0 (0x000D810E); 0x000D7C6B
    virtual BOOL setup(s32 index, u16 soundId, NP3InstanceCallback callback, u32 user1, u32 user2);  // slot 3
    virtual BOOL shutdown();                                                      // slot 4
    virtual BOOL pause();                                                         // slot 5
    virtual BOOL resume(BOOL all);                                                // slot 6
    virtual BOOL notify(s32 event);                                               // slot 23 (0x000D7866: the base's)
    virtual s32 getType();                                                        // slot 24
    virtual CNP3SequenceInstance& operator=(const CNP3SequenceInstance& other);   // slot 25
    virtual BOOL operator==(const CNP3SequenceInstance& other);                   // slot 26 (0x000EB872, folded)
    virtual BOOL update(f32 dt);                                                  // slot 27
    virtual BOOL play();                                                          // slot 28
    virtual BOOL stop();                                                          // slot 29 (0x000E2A50, folded)

    // A preset instance's events (CNP3::callbackNP3: the layer, the instance).
    BOOL onPreset(u32 layer, s32 index);                  // 0x000D782D: events 0, 1, 3, 7, 8
    BOOL onPreset2(u32 layer, s32 index);                 // 0x000D7839: event 2 (it plays)
    BOOL onPresetInstanceDone(u32 layer, s32 index);      // 0x000D7A8E: event 9
    BOOL stateReady();                                    // 0x000D786B
    BOOL setInitialSettings();                            // 0x000D788C
    BOOL statePrePlaying();                               // 0x000D7B15
    BOOL statePreStopping();                              // 0x000D7B88
    // The callback of the presets this instance prefetches.
    static void callbackPreset(s32 event, s32 presetIndex, u32 soundId);   // 0x000D7C02
    BOOL statePlaying(f32 dt);                            // 0x000D7CA3
    BOOL stateDone();                                     // 0x000D69C1 (CNP3SampleInstance's file)

    s32 m_state;         // 0x60 STATE_*
    f32 m_time;          // 0x64 until the next layer starts
    s32 m_handles[8];    // 0x68 the preset instances, -1 = none
};
PON_SIZE(CNP3SequenceInstance, 0x88);
PON_OFFSET(CNP3SequenceInstance, m_state, 0x60);
PON_OFFSET(CNP3SequenceInstance, m_handles, 0x68);
