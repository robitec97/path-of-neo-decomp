// AudioManVoice.cpp - CAudioManVoice (see AudioManVoice.h), 0x000E3DB0-
// 0x000E3EBB. One translation unit by its .rdata: the vftable (0x002978C0) and
// its one message (0x002978D4), between the "CAudioManVector::normalize()"
// message and CAudioManWave's vftable. File name after the class (a
// hypothesis).
#include "NoisePilot3/unknown/AudioManVoice.h"

#include "unknown/RimTrace.h"

// "voice": a voice at `this` with the real vftable, set up or not; the other
// one at 0x40000100.
// PON_FIXTURE voice: poke=0x4F000100:0x002978C0 poke=0x4F000104:{0|1|3|0x101}
// PON_FIXTURE voice: poke=0x40000104:{0|1|3|0x100}

// The reset shutdown() does; MSVC inlined it (an inline method) into the
// destructor.
static inline __attribute__((always_inline)) void voiceReset(CAudioManVoice* self) {
    self->m_index = -1;
    self->m_wave = -1;
    self->m_flags &= ~(u32)CAudioManVoice::FLAG_SETUP;
    self->m_type = CAudioManVoice::TYPE_2D_MONO;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000E3DB0) CAudioManVoice::CAudioManVoice() {
    m_flags = 0;
    m_index = -1;
    m_wave = -1;
    m_type = TYPE_2D_MONO;
}

// Shuts this voice down and, when the other one is set up, sets it up the same
// way and copies its flags.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr use=voice
// PON_TEST: stub=0x000E3E48:{0|1|2}
PON_FUNC(0x000E3DD5) CAudioManVoice& CAudioManVoice::operator=(const CAudioManVoice& other) {
    if (this != &other) {
        shutdown();
        if ((u8)(other.m_flags & FLAG_SETUP) == 1) {
            if (setup(other.m_index, other.m_wave, other.m_type) == TRUE)
                m_flags = other.m_flags;
            else
                RimTrace("CAudioManVoice::operator=():  Failed to setup this Voice!\n");
        }
    }
    return *this;
}

// Same set-up bit, type and wave.
// PON_TEST: conv=thiscall args=ptr ret=int poke=0x4F000104:{0|1|2|3} poke=0x40000104:{0|1|0x101}
// PON_TEST: poke=0x4F000110:{0|1} poke=0x40000110:{0|1} poke=0x4F00010C:{5|6} poke=0x4000010C:{5|6}
PON_FUNC(0x000E3E1F) BOOL CAudioManVoice::operator==(const CAudioManVoice& other) {
    if ((m_flags ^ other.m_flags) & FLAG_SETUP)
        return FALSE;
    if (m_type != other.m_type)
        return FALSE;
    return m_wave == other.m_wave;
}

// Once: the handles and the type, flags = set up.
// PON_TEST: conv=thiscall args=int,int,int ret=int poke=0x4F000104:{0|1|2|3}
PON_FUNC(0x000E3E48) BOOL CAudioManVoice::setup(s32 index, s32 wave, s32 type) {
    if ((u8)(m_flags & FLAG_SETUP) != 1) {
        m_index = index;
        m_wave = wave;
        m_type = type;
        m_flags = FLAG_SETUP;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000E3E6F) BOOL CAudioManVoice::shutdown() {
    voiceReset(this);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000E3E82) CAudioManVoice::~CAudioManVoice() {
    voiceReset(this);
}
