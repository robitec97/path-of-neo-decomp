// NP3Sequence.cpp - CNP3Sequence (see NP3Sequence.h), 0x000D75CB-0x000D775F.
//
// Bounds (no __FILE__ string): the .rdata of this unit is the CNP3Sequence
// vftable (0x00291980, right after NP3SampleInstance.cpp's last message) and
// its two messages (to 0x00291A03); the CNP3SequenceInstance vftable
// (0x00291A0C) starts the next unit. The code runs from the constructor
// (0x000D75CB) to operator= (0x000D7713); CNP3SequenceInstance's constructor
// follows at 0x000D7760. File name after the class (a hypothesis).
#include "NoisePilot3/unknown/NP3Sequence.h"

#include "unknown/RimTrace.h"

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000D75CB) CNP3Sequence::CNP3Sequence() {
    m_flags = 0;
    m_lastLayer = 0xFFFF;
}

// vftable slot 2: the same sequence id and set-up state.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=int poke=0x40000104:{0|1|3} poke=0x40000108:{0x22|0x23}
// PON_TEST: poke=0x4F000104:{0|1|2} poke=0x4F000108:{0x22|0x10022}
PON_FUNC(0x000D760B) BOOL CNP3Sequence::operator==(const CNP3Sequence& other) {
    return m_data.m_id == other.m_data.m_id && !((other.m_flags ^ m_flags) & 1);
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|0xFFFFFFFF}
PON_FUNC(0x000D762B) BOOL CNP3Sequence::shutdown() {
    m_data.clear();
    m_lastLayer = 0xFFFF;
    m_flags &= ~1;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3|-1|7|0x8000|0x10002} ret=int poke=0x4F000104:{0|1|1|1} poke=0x4F000110:{4|0|0x8001}
PON_FUNC(0x000D7644) BOOL CNP3Sequence::setIndexLayerLast(s16 index) {
    if (!(m_flags & 1))
        return FALSE;
    if (index < 0 || index >= (s16)m_data.m_numPresets) {
        RimTrace("CNP3Sequence::setIndexLayerLast():  Invalid layer index!\n");
        return FALSE;
    }
    m_lastLayer = index;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000D7676) CNP3Sequence::~CNP3Sequence() {
    shutdown();
}

// PON_TEST: conv=thiscall args=ptr ret=int poke=0x4F000104:{0|1|0xFFFFFFFE}
PON_FUNC(0x000D76BD) BOOL CNP3Sequence::setup(const CNP3SequenceData& data) {
    if ((u8)(m_flags & 1) == 1)
        return TRUE;
    m_flags = 0;
    m_data = data;
    m_lastLayer = 0xFFFF;
    m_flags |= 1;
    return TRUE;
}

// From a WAD record.
// PON_TEST: conv=thiscall args=ptr ret=int poke=0x4F000104:{0|1|0xFFFFFFFE}
PON_FUNC(0x000D76EA) BOOL CNP3Sequence::set(const u8* record) {
    if ((u8)(m_flags & 1) == 1)
        return TRUE;
    m_data.set(record);
    m_lastLayer = 0xFFFF;
    m_flags |= 1;
    return TRUE;
}

// vftable slot 1: shuts this sequence down and, when the other one is set up,
// sets it up from its data.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr poke=0x40000104:{0|1|0xFF} stub=0x000D76BD:{1|1|0}
PON_FUNC(0x000D7713) CNP3Sequence& CNP3Sequence::operator=(const CNP3Sequence& other) {
    if (this != &other) {
        shutdown();
        if ((u8)(other.m_flags & 1) == 1) {
            if (setup(other.m_data) == TRUE) {
                m_flags = other.m_flags;
                m_lastLayer = other.m_lastLayer;
            } else {
                RimTrace("CNP3Sequence::operator=():  Failed to setup this Sequence!\n");
            }
        }
    }
    return *this;
}
