// AudioManPerformanceFront.h - CAudioManPerformanceFront, the audio manager
// front end's performance: the play states (CAudioManPlayStateFront), the
// thieves of robbed voices (CAudioManPlayStateThief), the listener (position,
// up and front vectors, and the matrix built from them) and the listener
// space gains. A CSingleton (instance 0x0030ACDC).
//
// Class name and bases from RTTI (.?AVCAudioManPerformanceFront@@, base
// CSingleton<CAudioManPerformanceFront>, vftable 0x00299F60: its only slot is
// the vector deleting destructor 0x000E4594; 0xF4 bytes,
// NP3New<CAudioManPerformanceFront> 0x000E44D6) and the messages
// "CAudioManPerformanceFront::stop()", "::pause()", "::resume()", "::dequeue()",
// "::onPlaying()", "::onStopped()", "::onLooped()", "::onEnqueueFailed()",
// "::onPlayingQueued()", "::onDequeued()", "::getListenerSpaceGain()",
// "::stopAll()", "::removePlayState()", "::updatePlayStates()", "::rob()",
// "::enqueue()", "::onPlayingFailed()", "::addPlayState()", "::update()",
// "::play()", "::setup()" (some spelled "CAudioManPerfromanceFront"). Code:
// AudioManPerformanceFront.cpp (0x000EA6D9-0x000EB7AA; file name after the
// class, a hypothesis). Other names descriptive.
#pragma once
#include "NoisePilot3/unknown/AudioManFrontChains.h"
#include "NoisePilot3/unknown/AudioManMatrix.h"
#include "NoisePilot3/unknown/Singleton.h"

class CAudioManPerformanceFront : public CSingleton<CAudioManPerformanceFront> {
public:
    CAudioManPerformanceFront();                                     // 0x000EB4E3
    virtual ~CAudioManPerformanceFront();                            // 0x000EB5A8 (slot 0: 0x000E4594)

    BOOL setup(u32 numPlayStates, const f32* spaceGains, u32 numSpaceGains);   // 0x000EB646
    BOOL shutdown();                                                 // 0x000EB2D5
    BOOL update();                                                   // 0x000EB367

    // Play states (handles are indices in m_playStates).
    BOOL play(s32 wave, s32 voice, CAudioManPlayStateFront::Callback callback, u32 user1, u32 user2,
              s32* outPlayState);                                    // 0x000EB39F
    BOOL rob(s32 wave, BOOL is3D, u32 maxPriority, CAudioManPlayStateFront::Callback callback, u32 user1,
             u32 user2);                                             // 0x000EAD78
    BOOL stop(s32 playState);                                        // 0x000EA8C9
    BOOL stopAll(s32 wave);                                          // 0x000EAC14
    BOOL pause(s32 playState);                                       // 0x000EA8FB
    BOOL resume(s32 playState, BOOL all);                            // 0x000EA92D
    BOOL enqueue(s32 playState, s32 wave);                           // 0x000EAF4B
    BOOL dequeue(s32 playState);                                     // 0x000EA988
    BOOL getQueuedWave(s32 playState, s32* out);                     // 0x000EA963
    BOOL addPlayState(const CAudioManPlayStateFront* playState, s32* outIndex);   // 0x000EB286
    BOOL removePlayState(s32 playState);                             // 0x000EAC83
    BOOL updatePlayStates();                                         // 0x000EAD10
    // Performance commands 8 / 7 / 9 / 10: the back end's reverb (its messages
    // "Failed to activate reverb!", "...deactivate reverb!", "...set reverb
    // type!", "...set reverb wetness!" in CAudioManBack::receivePackets()).
    BOOL activateReverb();                                           // 0x000EAFF9
    BOOL deactivateReverb();                                         // 0x000EB039
    BOOL setReverbType(u32 type);                                    // 0x000EB077
    BOOL setReverbWetness(f32 wetness);                              // 0x000EB0B8: hundredths of a dB, -8000..0
    BOOL setIsUsingHeadphones(BOOL on);                              // 0x000EB126
    // TRUE when set up (asked before a source file name changes).
    BOOL getIsSourceChangeAllowed(u32 source);                       // 0x000EA9BA
    // The back end's notifications (through CAudioManFront::receivePackets).
    BOOL onPlaying(s32 playState, s32 backHandle);                   // 0x000EA9C5
    BOOL onStopped(s32 playState);                                   // 0x000EA9FB
    BOOL onLooped(s32 playState);                                    // 0x000EAA2D
    BOOL onEnqueueFailed(s32 playState);                             // 0x000EAA5F
    BOOL onPlayingQueued(s32 playState);                             // 0x000EAA91
    BOOL onDequeued(s32 playState);                                  // 0x000EAAC3
    BOOL onPlayingFailed(s32 playState);                             // 0x000EB167

    // Listener.
    BOOL getListener(CAudioManVector** position, CAudioManVector** up, CAudioManVector** front);   // 0x000EA76E
    BOOL getListenerTransform(CAudioManMatrix** out);                // 0x000EA7AB
    BOOL setListener(const CAudioManVector* position, const CAudioManVector* up,
                     const CAudioManVector* front);                  // 0x000EA7C7
    BOOL commitListener();                                           // 0x000EB1B8
    // Gain for a direction (degrees 0..359), interpolated between the space gains.
    BOOL getListenerSpaceGain(u32 angle, f32* out);                  // 0x000EAB4F

    // The compiler's vector deleting destructor (slot 0), written out.
    void* vectorDeletingDestructor(u32 flags);                       // 0x000E4594

    u32 m_isSetup;                                     // 0x04
    u32 m_reverbActive;                                // 0x08 activateReverb() / deactivateReverb()
    u32 m_listenerDirty;                               // 0x0C
    CChain<CAudioManPlayStateFront> m_playStates;      // 0x10
    CChain<CAudioManPlayStateThief> m_thieves;         // 0x44
    CAudioManVector m_listenerPosition;                // 0x78
    CAudioManVector m_listenerUp;                      // 0x88
    CAudioManVector m_listenerFront;                   // 0x98
    CAudioManMatrix m_listenerTransform;               // 0xA8
    f32* m_spaceGains;                                 // 0xEC
    u32 m_numSpaceGains;                               // 0xF0
};
PON_SIZE(CAudioManPerformanceFront, 0xF4);
