// AudioManPlayStateBack.h - CAudioManPlayStateBack, a play state as the audio
// manager's back end runs it: it starts its wave on its voice, follows the
// voice's events and reports them to the front end (courier packets with the
// front end's handle).
//
// Class name and base from RTTI (.?AVCAudioManPlayStateBack@@, base
// CAudioManPlayState, vftable 0x00295338, 9 slots: the base's slots 0-4 with
// shutdown overridden, then operator=, operator== (0x000EB872, one body with
// the front end's), setup and update). Code: AudioManPlayStateBack.cpp
// (0x000DFEEA-0x000E0503). Method names from the messages (operator=, play,
// setup, pause, resume, enqueue, dequeue, stateReady, statePreStopping,
// update) or descriptive.
#pragma once
#include "NoisePilot3/unknown/AudioManPlayState.h"

class CAudioManPlayStateBack : public CAudioManPlayState {
public:
    // m_flags, the back end's bit.
    enum {
        FLAG_BACK_SETUP = 0x100,
    };
    // m_state (update()).
    enum {
        STATE_NONE = 0,
        STATE_READY = 1,            // start the voice
        STATE_PLAYING = 2,          // until a stop is requested
        STATE_PRE_STOPPING = 3,     // stop the voice
        STATE_STOPPING = 4,         // wait for the voice
        STATE_STOPPED = 5,          // the voice reported the stop: tell the front end
        STATE_DONE = 6,
        STATE_PURGE = 7,
    };

    CAudioManPlayStateBack();                                                      // 0x000DFEEA
    virtual ~CAudioManPlayStateBack();                                             // 0x000E03D3 (slot 0: 0x000E04E8)
    virtual BOOL shutdown();                                                       // slot 4, 0x000E003C
    virtual CAudioManPlayStateBack& operator=(const CAudioManPlayStateBack& other); // slot 5, 0x000DFF08
    virtual BOOL operator==(const CAudioManPlayStateBack& other);                  // slot 6, 0x000EB872
    virtual BOOL setup(s32 index, s32 wave, s32 voice, s32 frontHandle);           // slot 7, 0x000DFFA0
    virtual BOOL update();                                                         // slot 8, 0x000E040B

    BOOL play();                     // 0x000DFF59: none -> ready
    BOOL onStopped();                // 0x000DFF7A: state stopped
    BOOL statePlaying();             // 0x000DFF8B
    BOOL onLooped();                 // 0x000E0089: tells the front end
    BOOL pause();                    // 0x000E00C7
    BOOL resume();                   // 0x000E011B
    BOOL enqueue(s32 wave);          // 0x000E016F
    BOOL dequeue();                  // 0x000E01EA
    BOOL onPlayingQueued();          // 0x000E0251: tells the front end
    BOOL stateReady();               // 0x000E0293
    BOOL statePreStopping();         // 0x000E0343
    BOOL stateStopped();             // 0x000E0398
    // The base's stop request (one body with the front end's; sets FLAG_STOP
    // when set up).
    BOOL requestStop();              // 0x000EB946

    s32 m_frontHandle;    // 0x18 the front end's handle (packets; -1 = none)
    s32 m_state;          // 0x1C STATE_*
};
PON_SIZE(CAudioManPlayStateBack, 0x20);
