// AudioManPerformanceBack.h - CAudioManPerformanceBack, the audio manager's
// back-end performance (a CSingleton, instance 0x0030ACC8): the play states,
// the listener (DirectSound listener position / orientation, headphones) and
// the I3DL2 reverb presets.
//
// Class name and base from RTTI (.?AVCAudioManPerformanceBack@@, base
// CSingleton<CAudioManPerformanceBack>, vftable 0x002950A8: one slot, the
// vector deleting destructor 0x000D919F in CAudioManBack's range). Code:
// AudioManPerformanceBack.cpp (0x000DED4F-0x000DFEE9). Method names from the
// messages (stop, release, pause, resume, setReverbWetness,
// onPlayStateStopped, onPlayStateLooped, onPlayStatePlayingQueued,
// removePlayState, addPlayState, play, enqueue, dequeue, setListenerStance,
// setIsUsingHeadphones, updateVoiceReverb, triggerVoices, updateReverb,
// commit, update, shutdownReverb, setup) or descriptive.
#pragma once
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Chain.h"
#include "NoisePilot3/unknown/AudioManPlayStateBack.h"
#include "NoisePilot3/unknown/NP3Instance.h"
#include "NoisePilot3/unknown/Singleton.h"

// DSI3DL2LISTENER (XDK dsound.h): one reverb preset, 12 words.
struct NP3I3DL2Listener {
    s32 lRoom;
    s32 lRoomHF;
    f32 flRoomRolloffFactor;
    f32 flDecayTime;
    f32 flDecayHFRatio;
    s32 lReflections;
    f32 flReflectionsDelay;
    s32 lReverb;
    f32 flReverbDelay;
    f32 flDiffusion;
    f32 flDensity;
    f32 flHFReference;
};

// The CChain<CAudioManPlayStateBack> members CAudioManBack.cpp (an earlier
// file) holds; declared here, bound by address.
template <> CChain<CAudioManPlayStateBack>::CChain();                                             // 0x000DCF8B
template <> BOOL CChain<CAudioManPlayStateBack>::shutdown();                                      // 0x000D95D2
template <> BOOL CChain<CAudioManPlayStateBack>::setup(u32 count, u32 growBy, Compare less, Compare greater);   // 0x000DC464
template <> s32 CChain<CAudioManPlayStateBack>::getNext(s32 index) const;                         // 0x000DB71C
template <> s32 CChain<CAudioManPlayStateBack>::getFirst() const;                                 // 0x00013833 (folded)

class CAudioManPerformanceBack;
template <> CSingleton<CAudioManPerformanceBack>::CSingleton();                                   // 0x000DF05B

class CAudioManPerformanceBack : public CSingleton<CAudioManPerformanceBack> {
public:
    enum { NUM_REVERB_PRESETS = 7 };

    CAudioManPerformanceBack();             // 0x000DF7B7
    virtual ~CAudioManPerformanceBack();    // 0x000DFC6E

    BOOL stop(s32 playState);                                    // 0x000DEDB6
    BOOL release(s32 playState);                                 // 0x000DEE0C
    BOOL pause(s32 playState);                                   // 0x000DEE4B
    BOOL resume(s32 playState);                                  // 0x000DEE95
    BOOL activateReverb();                                       // 0x000DEEDF
    BOOL setReverbType(u32 type);                                // 0x000DEEF6
    BOOL setReverbWetness(s32 wetness);                          // 0x000DEF10
    BOOL onPlayStateStopped(s32 playState);                      // 0x000DEF40
    BOOL onPlayStateLooped(s32 playState);                       // 0x000DEF8A
    BOOL onPlayStatePlayingQueued(s32 playState);                // 0x000DEFD4
    BOOL removePlayState(s32 index);                             // 0x000DF01E
    BOOL addPlayState(const CAudioManPlayStateBack* playState, s32* index);   // 0x000DF17E
    BOOL pauseAll();                                             // 0x000DF1E8
    BOOL resumeAll();                                            // 0x000DF223
    BOOL updatePlayStates();                                     // 0x000DF25E
    BOOL play(s32 frontHandle, s32 wave, s32 voice, BOOL paused);   // 0x000DF2B3
    BOOL enqueue(s32 playState, s32 wave);                       // 0x000DF3D4
    BOOL dequeue(s32 playState);                                 // 0x000DF456
    BOOL setListenerStance(const CAudioManVector* position, const CAudioManVector* top,
                           const CAudioManVector* front);        // 0x000DF4CD
    BOOL setIsUsingHeadphones(BOOL on);                          // 0x000DF5B6
    BOOL updateVoiceReverb();                                    // 0x000DF5FD
    BOOL triggerVoices();                                        // 0x000DF62A
    BOOL updateReverb();                                         // 0x000DF650
    BOOL commit();                                               // 0x000DF6BD
    BOOL update();                                               // 0x000DF6E5
    BOOL deactivateReverb();                                     // 0x000DF741
    BOOL shutdownReverb();                                       // 0x000DF787
    BOOL shutdown();                                             // 0x000DF862
    BOOL setupReverb();                                          // 0x000DF8D8: the presets
    BOOL setup(u32 numPlayStates);                               // 0x000DFCE5

    u32 m_isSetup;                                 // 0x04
    CChain<CAudioManPlayStateBack> m_playStates;   // 0x08
    u32 m_reverbActive;                            // 0x3C
    u32 m_reverbTypeDirty;                         // 0x40
    u32 m_reverbWetnessDirty;                      // 0x44
    u32 m_reverbType;                              // 0x48 preset index
    s32 m_reverbWetness;                           // 0x4C mB (-8000..0)
    CAudioManVector m_listenerPosition;            // 0x50
    CAudioManVector m_listenerTop;                 // 0x60
    CAudioManVector m_listenerFront;               // 0x70
    u32 m_isUsingHeadphones;                       // 0x80
    NP3I3DL2Listener m_reverbPresets[NUM_REVERB_PRESETS];   // 0x84
};
PON_SIZE(CAudioManPerformanceBack, 0x1D4);
PON_OFFSET(CAudioManPerformanceBack, m_playStates, 0x08);
PON_OFFSET(CAudioManPerformanceBack, m_reverbPresets, 0x84);

PON_REF(0x0030ACC8, &CSingleton<CAudioManPerformanceBack>::s_instance);
PON_REF(0x000D92D2, &CSingleton<CAudioManPerformanceBack>::create);
