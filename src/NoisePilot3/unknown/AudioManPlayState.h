// AudioManPlayState.h - CAudioManPlayState, the audio manager's play state: one
// sound playing a wave on a voice. CAudioManPlayStateBack (the back end, worker
// thread) and CAudioManPlayStateFront (the game thread's mirror) derive from it.
//
// Class name from RTTI (.?AVCAudioManPlayState@@, base CHeapBase, vftable
// 0x002977D0, 5 slots) and the message "CAudioManPlayState::operator=():
// Failed to setup this PlayState!". Code: AudioManPlayState.cpp
// (0x000E328F-0x000E3389; file name after the class, a hypothesis). Member
// names are descriptive: CAudioManPlayStateBack::stateReady plays m_wave on
// the voice m_voice for the play state m_index (CAudioManVoiceBack::play), and
// CAudioManPlayStateBack::enqueue keeps the queued wave in m_queuedWave.
#pragma once
#include "NoisePilot3/unknown/HeapBase.h"

class CAudioManPlayState : public CHeapBase {
public:
    enum {
        FLAG_SETUP = 0x1,
        FLAG_STOP = 0x2,       // stop requested (CAudioManPlayStateBack, state "playing")
    };

    CAudioManPlayState();                                                    // 0x000E328F
    virtual ~CAudioManPlayState();                                           // 0x000E335E (slot 0: 0x000E336E)
    virtual CAudioManPlayState& operator=(const CAudioManPlayState& other);  // slot 1, 0x000E32B4
    // Slot 2: the set-up bits are equal (one body with CNP3Instance's slot 2).
    virtual BOOL operator==(const CAudioManPlayState& other);                // slot 2, 0x000E3304
    virtual BOOL setup(s32 index, s32 wave, s32 voice);                      // slot 3, 0x000E331C
    virtual BOOL shutdown();                                                 // slot 4, 0x000E3347

    u32 m_flags;          // 0x04 FLAG_*; the derived classes use bit 8 for their own set-up flag
    s32 m_index;          // 0x08 this play state's handle (-1 = none)
    s32 m_wave;           // 0x0C the wave it plays
    s32 m_voice;          // 0x10 the voice it plays on
    s32 m_queuedWave;     // 0x14 a wave queued to follow (-1 = none)
};
PON_SIZE(CAudioManPlayState, 0x18);
