// AudioManPlayState.cpp - CAudioManPlayState (see AudioManPlayState.h),
// 0x000E328F-0x000E3389. One translation unit by its .rdata: the vftable
// (0x002977D0) and its one message (0x002977E8), between CAudioManWaveBack's
// messages and CAudioManMatrix's vftable. File name after the class (a
// hypothesis).
#include "NoisePilot3/unknown/AudioManPlayState.h"

#include "unknown/RimTrace.h"

// "ps": a play state at `this` with the real vftable (its virtual calls go to
// the original slots), set up or not; the other one at 0x40000100.
// PON_FIXTURE ps: poke=0x4F000100:0x002977D0 poke=0x4F000104:{0|1|3|0x101}
// PON_FIXTURE ps: poke=0x40000104:{0|1|3|0x100}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000E328F) CAudioManPlayState::CAudioManPlayState() {
    m_flags = 0;
    m_index = -1;
    m_wave = -1;
    m_queuedWave = -1;
    m_voice = -1;
}

// Shuts this play state down and, when the other one is set up, sets it up the
// same way and copies its flags and queued wave.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr use=ps
// PON_TEST: stub=0x000E331C:{0|1|2}
PON_FUNC(0x000E32B4) CAudioManPlayState& CAudioManPlayState::operator=(const CAudioManPlayState& other) {
    if (this != &other) {
        shutdown();
        if ((u8)(other.m_flags & FLAG_SETUP) == 1) {
            if (setup(other.m_index, other.m_wave, other.m_voice) == TRUE) {
                m_flags = other.m_flags;
                m_queuedWave = other.m_queuedWave;
            } else {
                RimTrace("CAudioManPlayState::operator=():  Failed to setup this PlayState!\n");
            }
        }
    }
    return *this;
}

// TRUE when both set-up bits are equal (MSVC's code for comparing one-bit
// fields: ~other ^ this, bit 0).
// PON_TEST: conv=thiscall args=ptr ret=int poke=0x4F000104:{0|1|2|3|0xFF} poke=0x40000104:{0|1|0xFE|0xFF}
PON_FUNC(0x000E3304) BOOL CAudioManPlayState::operator==(const CAudioManPlayState& other) {
    return (~other.m_flags ^ m_flags) & 1;
}

// Once: the handles, no queued wave, flags = set up.
// PON_TEST: conv=thiscall args=int,int,int ret=int poke=0x4F000104:{0|1|2|3}
PON_FUNC(0x000E331C) BOOL CAudioManPlayState::setup(s32 index, s32 wave, s32 voice) {
    if ((u8)(m_flags & FLAG_SETUP) != 1) {
        m_queuedWave = -1;
        m_index = index;
        m_wave = wave;
        m_voice = voice;
        m_flags = FLAG_SETUP;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000E3347) BOOL CAudioManPlayState::shutdown() {
    m_flags &= ~(u32)(FLAG_SETUP | FLAG_STOP);
    m_index = -1;
    m_wave = -1;
    m_queuedWave = -1;
    m_voice = -1;
    return TRUE;
}

// Calls its own shutdown() directly (a virtual call in a destructor binds to
// the class's own method), then ~CHeapBase.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000E335E) CAudioManPlayState::~CAudioManPlayState() {
    shutdown();
}
