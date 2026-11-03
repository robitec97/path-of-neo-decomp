// AudioManWave.cpp - CAudioManWave (see AudioManWave.h), 0x000E3EBC-
// 0x000E4076. One translation unit by its .rdata: the vftable (0x00297914) and
// its one message (0x00297928), between CAudioManVoice's message and
// CAudioManBankFront's first message (0x00297964). It starts with three
// attribute setters (kept copies of bodies the linker folded) and ends before
// the wave header record's constructor (0x000E4077, the next unit's). File name
// after the class (a hypothesis).
#include "NoisePilot3/unknown/AudioManWave.h"

#include "unknown/RimTrace.h"

// ---- other translation units -------------------------------------------------------------
// The setters whose kept copies lie in earlier files (one body per bit).
PON_REF(0x000C99F1, &CAudioManWave::setIsStreaming);
PON_REF(0x000D3454, &CAudioManWave::setIsQueueable);
PON_REF(0x000D346A, &CAudioManWave::setIsPriority10);
PON_REF(0x000D3480, &CAudioManWave::setIsPriorityUp);

// "wave": a wave at `this` with the real vftable, set up or not; the other one
// at 0x40000100 with attribute bits.
// PON_FIXTURE wave: poke=0x4F000100:0x00297914 poke=0x4F000104:{0|1|0xFF|0x1FF}
// PON_FIXTURE wave: poke=0x40000104:{0|1|0x55|0xAB|0xFF|0x1FF}

// The reset shutdown() does (inlined into the destructor): handle and offset
// gone, the set-up bit and the attributes cleared (one byte).
static inline __attribute__((always_inline)) void waveReset(CAudioManWave* self) {
    self->m_handle = -1;
    self->m_offset = 0xFFFFFFFF;
    self->m_flags &= ~0xFFu;
}

// PON_TEST: conv=thiscall args={0|1|2|-1} ret=int poke=0x4F000104:{0|4|0xFF|0xFFFFFFFF}
PON_FUNC(0x000E3EBC) BOOL CAudioManWave::setIsLooping(BOOL on) {
    if (on == TRUE)
        m_flags |= FLAG_LOOPING;
    else
        m_flags &= ~(u32)FLAG_LOOPING;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|2|-1} ret=void poke=0x4F000104:{0|0x10|0xFF|0xFFFFFFFF}
PON_FUNC(0x000E3ED2) void CAudioManWave::setIsBudgeted(BOOL on) {
    if (on == TRUE)
        m_flags |= FLAG_BUDGETED;
    else
        m_flags &= ~(u32)FLAG_BUDGETED;
}

// PON_TEST: conv=thiscall args={0|1|2|-1} ret=void poke=0x4F000104:{0|0x20|0xFF|0xFFFFFFFF}
PON_FUNC(0x000E3EE8) void CAudioManWave::setIsPriority9(BOOL on) {
    if (on == TRUE)
        m_flags |= FLAG_PRIORITY_9;
    else
        m_flags &= ~(u32)FLAG_PRIORITY_9;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000E3EFE) CAudioManWave::CAudioManWave() {
    m_handle = -1;
    m_offset = 0xFFFFFFFF;
    m_flags = 0;
    m_file = 0;
    m_sample = 0xFFFF;
}

// Shuts this wave down and, when the other one is set up, sets it up with the
// other's handle, ids, offset and attribute bits, then copies its flags.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr use=wave
// PON_TEST: stub=0x000E3FB2:{0|1|2}
PON_FUNC(0x000E3F23) CAudioManWave& CAudioManWave::operator=(const CAudioManWave& other) {
    if (this != &other) {
        shutdown();
        u32 f = other.m_flags;
        if ((u8)(f & FLAG_SETUP) == 1) {
            if (setup(other.m_handle, other.m_sample, other.m_file, other.m_offset, (f >> 1) & 1, (f >> 2) & 1,
                      (f >> 3) & 1, (f >> 4) & 1, (f >> 5) & 1, (f >> 6) & 1, (f >> 7) & 1) == TRUE)
                m_flags = other.m_flags;
            else
                RimTrace("CAudioManWave::operator=():  Failed to setup this Wave!\n");
        }
    }
    return *this;
}

// Once: clears the flags, takes the handle, ids and offset, sets the
// attributes one by one and then the set-up bit.
// PON_TEST: conv=thiscall args=int,int,int,int,{0|1|2},{0|1},{0|1|3},{0|1},{1|0},{0|1},{1|5}
// PON_TEST: ret=int poke=0x4F000104:{0|1|2|3|0x101}
// PON_TEST: execute=0x000C99F1,0x000E3EBC,0x000D3454,0x000E3ED2,0x000E3EE8,0x000D346A,0x000D3480
PON_FUNC(0x000E3FB2) BOOL CAudioManWave::setup(s32 handle, u16 sample, u16 file, u32 offset, BOOL streaming,
                                             BOOL looping, BOOL queueable, BOOL budgeted, BOOL priority9,
                                             BOOL priority10, BOOL priorityUp) {
    if ((u8)(m_flags & FLAG_SETUP) != 1) {
        m_flags = 0;
        m_handle = handle;
        m_file = file;
        m_sample = sample;
        m_offset = offset;
        setIsStreaming(streaming);
        setIsLooping(looping);
        setIsQueueable(queueable);
        setIsBudgeted(budgeted);
        setIsPriority9(priority9);
        setIsPriority10(priority10);
        setIsPriorityUp(priorityUp);
        m_flags |= FLAG_SETUP;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000E4034) BOOL CAudioManWave::shutdown() {
    waveReset(this);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000E4044) CAudioManWave::~CAudioManWave() {
    waveReset(this);
}
