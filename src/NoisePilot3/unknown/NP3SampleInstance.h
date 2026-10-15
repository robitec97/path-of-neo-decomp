// NP3SampleInstance.h - CNP3SampleInstance, a playing sample: it captures its
// sample (a "Wave") and a play state ("PlayState" / "Voice") from the audio
// manager and forwards its settings to that voice. Code: NP3SampleInstance.cpp
// (0x000D6678-0x000D75CA); two flag setters of this class are emitted in
// CNP3PresetInstance's file (0x000D41CC, 0x000D41E2).
//
// Class name and base from RTTI (.?AVCNP3SampleInstance@@, base CNP3Instance,
// vftable 0x00290C2C with 33 slots). Method names from the
// "CNP3SampleInstance::<name>()" messages where a method has one; others are
// descriptive (the onAudioMan* names are NP3Views.h's, kept so that both
// spellings bind the same addresses). Two base slots carry names that the
// messages contradict: slot 12 (CNP3Instance::setPan) is "setReverbWetness",
// slot 19 (CNP3Instance::setReverbMix) is "setDopplerFactor"; the overrides
// keep the base names (NP3Instance.h).
#pragma once
#include "NoisePilot3/unknown/NP3Instance.h"

class CNP3SampleInstance : public CNP3Instance {
public:
    // m_flags bits of this class (the base keeps bits 0-2; names descriptive).
    enum {
        FLAG_SETUP = 0x100,
        FLAG_STOP = 0x200,           // stop requested (slot 30)
        FLAG_PLAYING = 0x400,        // notify(7) when the voice stops
        FLAG_LAYER_1 = 0x800,        // the preset layer's flags bit 0 (capture argument)
        FLAG_LAYER_2 = 0x1000,       // the preset layer's flags bit 1 (capture argument)
        FLAG_POSITIONAL = 0x2000,    // the preset layer's flags bit 2: position / distances apply
        FLAG_4000 = 0x4000,          // capture argument
        FLAG_8000 = 0x8000,          // FLAG_20 of the master preset (capture argument)
        FLAG_10000 = 0x10000,        // groups 0x15 / 0x58 (capture argument)
    };
    // m_state values (names descriptive; see update()).
    enum {
        STATE_NONE = 0,
        STATE_READY = 1,            // capture the sample
        STATE_LOADING = 2,          // waiting for onAudioMan0 / 1
        STATE_LOADED = 3,           // capture a play state (voice)
        STATE_LOAD_FAILED = 4,
        STATE_WAITING = 5,          // no voice free: waiting for onAudioMan9
        STATE_VOICE_FREE = 6,       // back to STATE_LOADED
        STATE_STARTING = 7,         // waiting for onAudioMan2 / 3
        STATE_PLAYING = 8,
        STATE_START_FAILED = 9,
        STATE_PRE_STOPPING = 10,    // release the play state
        STATE_STOPPING = 11,        // waiting for onAudioMan7
        STATE_STOPPED = 12,
        STATE_UNLOADING = 13,       // release the sample
        STATE_UNLOADED = 14,
        STATE_DONE = 15,
        STATE_PURGE = 16,
    };

    CNP3SampleInstance();                                                         // 0x000D6678
    virtual ~CNP3SampleInstance();                                                // slot 0 (0x000D7478); 0x000D73BC
    virtual BOOL setup(s32 index, u16 soundId, NP3InstanceCallback callback, u32 user1, u32 user2);  // slot 3
    virtual BOOL shutdown();                                                      // slot 4
    virtual BOOL pause();                                                         // slot 5
    virtual BOOL resume(BOOL all);                                                // slot 6
    virtual BOOL setPan(f32 wetness);                                             // slot 12 ("setReverbWetness")
    virtual BOOL setPosition(const CAudioManVector* position);                    // slot 14
    virtual BOOL setMinMaxDistance(f32 minDistance, f32 maxDistance);             // slot 17
    virtual BOOL setReverbMix(f32 doppler);                                       // slot 19 ("setDopplerFactor")
    virtual BOOL setChannelGains(f32 g0, f32 g1, f32 g2, f32 g3, f32 g4, f32 g5);  // slot 21
    virtual s32 getType();                                                        // slot 24 (0x000187A3: 0)
    virtual CNP3SampleInstance& operator=(const CNP3SampleInstance& other);       // slot 25
    virtual BOOL operator==(const CNP3SampleInstance& other);                     // slot 26 (0x000EB872, folded)
    virtual BOOL update();                                                        // slot 27
    virtual BOOL play();                                                          // slot 28
    virtual BOOL playAbort();                                                     // slot 29
    virtual BOOL stop();                                                          // slot 30 (0x000E2A50, folded)
    virtual BOOL setSampleGain(f32 gain, BOOL aux);                               // slot 31 ("setGain")
    virtual BOOL setSamplePitch(f32 pitch, BOOL aux);                             // slot 32 ("setPitch")

    // Flag setters emitted in CNP3PresetInstance's file (names descriptive).
    BOOL setFlag8000(BOOL on);           // 0x000D41CC
    BOOL setFlag10000(BOOL on);          // 0x000D41E2
    BOOL getIsFailed();                  // 0x000C9A07 (CIMS's file): state 4 or 9

    // The audio manager's events 0-9 (CNP3::callbackAudioMan; NP3Views.h's names).
    BOOL onAudioMan0();                  // 0x000D70AD: sample captured
    BOOL onAudioMan1();                  // 0x000D70EF: sample capture failed
    BOOL onAudioMan2();                  // 0x000D68DD: voice started
    BOOL onAudioMan3();                  // 0x000D7131: voice start failed
    BOOL onAudioMan4();                  // 0x000D6909
    BOOL onAudioMan5();                  // 0x000D691D
    BOOL onAudioMan6();                  // 0x000D6931
    BOOL onAudioMan7();                  // 0x000D6945: voice stopped
    BOOL onAudioMan8();                  // 0x000D696F
    BOOL onAudioMan9();                  // 0x000D6983: play state captured

    BOOL stateLoadFailed();              // 0x000D698E
    BOOL statePlaying();                 // 0x000D699F
    BOOL stateStartFailed();             // 0x000D69B0
    BOOL stateDone();                    // 0x000D69C1 (one body for the three instance classes)
    BOOL setNativeGain(f32 gain);        // 0x000D69D0: [0.0001, 1]
    BOOL setAuxGain(f32 gain);           // 0x000D6A0B
    BOOL setNativePitch(f32 pitch);      // 0x000D6A46: [0.25, 4]
    BOOL setAuxPitch(f32 pitch);         // 0x000D6A81
    BOOL enqueue(u32 sample);            // 0x000D6B46
    BOOL dequeue();                      // 0x000D6B8D
    BOOL getSampleQueued(u32* out);      // 0x000D6BD5
    BOOL setPriority(s32 priority);      // 0x000D6CD1: 0..100
    BOOL stateReady();                   // 0x000D7162
    BOOL statePreStopping();             // 0x000D7207
    BOOL stateUnloading();               // 0x000D726C
    BOOL setInitialSettings();           // 0x000D72A7
    BOOL stateLoaded();                  // 0x000D73F4

    s32 m_state;          // 0x60 STATE_*
    s32 m_sample;         // 0x64 the captured sample, -1 = none
    s32 m_voice;          // 0x68 the capture's second handle, -1 = none (removeSampleCallback)
    s32 m_playVoice;      // 0x6C the play state's voice, -1 = none
    s32 m_playState;      // 0x70 the play state, -1 = none
    s32 m_priority;       // 0x74 0..100 (CNP3 keeps the instances sorted by it)
    s32 m_offset;         // 0x78 capture argument (-1)
    u16 m_kind;           // 0x7C capture kind (set by the preset instance)
    u16 m_retries;        // 0x7E
    f32 m_nativeGain;     // 0x80
    f32 m_auxGain;        // 0x84
    f32 m_nativePitch;    // 0x88
    f32 m_auxPitch;       // 0x8C
    s32 m_delay;          // 0x90 start delay (set by the preset instance)
};
PON_SIZE(CNP3SampleInstance, 0x94);
PON_OFFSET(CNP3SampleInstance, m_state, 0x60);
PON_OFFSET(CNP3SampleInstance, m_kind, 0x7C);
PON_OFFSET(CNP3SampleInstance, m_delay, 0x90);
