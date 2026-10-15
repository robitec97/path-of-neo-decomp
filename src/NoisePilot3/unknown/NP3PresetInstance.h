// NP3PresetInstance.h - CNP3PresetInstance, a playing preset: it captures its
// master preset (CNP3Preset) and plays one sample instance per layer, applying
// the layers' gain / pitch / delay / distance settings and the group's mix
// every frame. Code: NP3PresetInstance.cpp (0x000D41CC-0x000D591C).
//
// Class name and base from RTTI (.?AVCNP3PresetInstance@@, base CNP3Instance,
// vftable 0x0028F194 with 30 slots). Method names come from the
// "CNP3PresetInstance::<name>()" messages where a method has one; the others
// are descriptive.
#pragma once
#include "NoisePilot3/unknown/NP3Instance.h"

class CNP3Preset;
class CNP3PresetData;
class CNP3PresetLayer;
class CNP3SampleInstance;

class CNP3PresetInstance : public CNP3Instance {
public:
    // m_flags bits of this class (the base keeps bits 0-2; names descriptive).
    enum {
        FLAG_SETUP = 0x100,
        FLAG_STOP = 0x200,        // stop requested (slot 29)
        FLAG_PLAYING = 0x400,     // notify(7) when every layer stopped
        FLAG_800 = 0x800,         // set by CNP3 for instances started while the game is paused
        FLAG_NO_PAUSE = 0x1000,   // pause() / resume() do nothing
    };
    // m_state values (names descriptive; see update()).
    enum {
        STATE_NONE = 0,
        STATE_READY = 1,            // capture the master preset
        STATE_LOADING_MASTER = 2,   // waiting for onPresetLoaded / onPresetFailed
        STATE_LOADED_MASTER = 3,    // start one paused sample instance per layer
        STATE_CAPTURING = 4,        // waiting for the sample instances' captures
        STATE_CAPTURED = 5,
        STATE_LOADED = 6,
        STATE_PRE_PLAYING = 7,
        STATE_PLAYING = 8,
        STATE_PRE_STOPPING = 9,
        STATE_STOPPING = 10,
        STATE_STOPPED = 11,
        STATE_UNLOADING = 12,
        STATE_UNLOADED = 13,
        STATE_DONE = 14,
        STATE_PURGE = 15,
    };

    CNP3PresetInstance();                                                         // 0x000D41F7
    virtual ~CNP3PresetInstance();                                                // slot 0 (0x000D5771); 0x000D4FC3
    virtual BOOL setup(s32 index, u16 soundId, NP3InstanceCallback callback, u32 user1, u32 user2);  // slot 3
    virtual BOOL shutdown();                                                      // slot 4
    virtual BOOL pause();                                                         // slot 5
    virtual BOOL resume(BOOL all);                                                // slot 6
    virtual BOOL notify(s32 event);                                               // slot 23 (0x000D7866: the base's)
    virtual s32 getType();                                                        // slot 24
    virtual CNP3PresetInstance& operator=(const CNP3PresetInstance& other);       // slot 25
    virtual BOOL operator==(const CNP3PresetInstance& other);                     // slot 26 (0x000EB872, folded)
    virtual BOOL update(f32 dt, f32 pitch);                                       // slot 27
    virtual BOOL play();                                                          // slot 28
    virtual BOOL stop();                                                          // slot 29 (0x000E2A50, folded)

    BOOL onPresetLoaded();                                            // 0x000D4314
    BOOL onPresetFailed();                                            // 0x000D4325
    // A sample instance's events (CNP3::callbackNP3; the layer, the instance).
    BOOL onSampleInstanceCaptured(u32 layer, s32 sampleIndex);        // 0x000D4346 (event 0)
    BOOL onSampleInstanceCaptureFailed(u32 layer, s32 sampleIndex);   // 0x000D4356 (event 1)
    // Event 2 only tests the set-up bit: one folded body with
    // CNP3SequenceInstance::onPreset (0x000D782D, NP3SequenceInstance.cpp; NP3.cpp binds it).
    BOOL onSampleInstancePlaying(u32 layer, s32 sampleIndex);         // 0x000D782D (event 2)
    BOOL onSampleInstanceDone(u32 layer, s32 sampleIndex);            // 0x000D4375 (event 9)
    BOOL stateCapturing();                                            // 0x000D4392
    BOOL stateCaptured();                                             // 0x000D43CF
    BOOL statePrePlaying();                                           // 0x000D43E7
    BOOL stateStopping();                                             // 0x000D4409
    BOOL setInitialSettings();                                        // 0x000D442C
    BOOL setSampleInstanceLoopingSettings(CNP3SampleInstance* instance, const CNP3PresetLayer* layer);   // 0x000D44E8
    BOOL onSampleInstancePlayingFailed(u32 layer, s32 sampleIndex);   // 0x000D47C0 (event 3)
    BOOL onSampleInstanceStopped(u32 layer, s32 sampleIndex);         // 0x000D4837 (event 7)
    BOOL onSampleInstanceLooped(u32 layer, s32 sampleIndex);          // 0x000D48AE (event 8)
    BOOL stateReady();                                                // 0x000D4948
    BOOL stateLoaded();                                               // 0x000D49BF
    BOOL statePreStopping();                                          // 0x000D4A93
    BOOL stateUnloading();                                            // 0x000D4AE5
    BOOL setSampleInstanceInitialSettings(CNP3SampleInstance* instance, const CNP3PresetData* data,
                                          const CNP3PresetLayer* layer, const CNP3Preset* preset);   // 0x000D4B20
    BOOL checkRange(CNP3SampleInstance* instance, BOOL* inRange);     // 0x000D4F1E
    BOOL stateLoadedMaster();                                         // 0x000D4FFB
    BOOL statePlaying(f32 dt, f32 pitch);                             // 0x000D5174
    BOOL stateDone();                                                 // 0x000D69C1 (CNP3SampleInstance's file)

    s32 m_state;                  // 0x60 STATE_*
    s32 m_presetIndex;            // 0x64 the master preset, -1 = none
    f32 m_time;                   // 0x68 time since the start (frames while loading)
    u8 m_numLayers;               // 0x6C layers started
    u8 m_priority;                // 0x6D the preset's priority byte
    u16 m_numCaptured;            // 0x6E
    u16 m_numCaptureFailed;       // 0x70
    u16 m_numDone;                // 0x72
    s32 m_sampleInstances[32];    // 0x74 one per layer, -1 = none
};
PON_SIZE(CNP3PresetInstance, 0xF4);
PON_OFFSET(CNP3PresetInstance, m_state, 0x60);
PON_OFFSET(CNP3PresetInstance, m_sampleInstances, 0x74);
