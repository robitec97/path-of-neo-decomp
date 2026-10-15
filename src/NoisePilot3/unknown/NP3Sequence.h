// NP3Sequence.h - CNP3Sequence, a sequence of presets (the "NQ" WAD records):
// its data (CNP3SequenceData: flags, timing, the preset ids) and the index of
// the layer played last. CNP3 keeps an array of them. Code: NP3Sequence.cpp
// (0x000D75CB-0x000D775F; the vector deleting destructor 0x000CA7DE is emitted
// in NP3.cpp's range).
//
// Class name and base from RTTI (.?AVCNP3Sequence@@, base CHeapBase, vftable
// 0x00291980: vector deleting destructor 0x000CA7DE, operator= 0x000D7713,
// operator== 0x000D760B). setIndexLayerLast and operator= have messages; the
// other names are descriptive. NoisePilot3 packs its classes to 2 bytes: the
// class is 0x1A bytes.
#pragma once
#include "NoisePilot3/unknown/NP3Group.h"

#pragma pack(push, 2)
class CNP3Sequence : public CHeapBase {
public:
    CNP3Sequence();                                                 // 0x000D75CB
    virtual ~CNP3Sequence();                                        // slot 0 (0x000CA7DE); 0x000D7676
    virtual CNP3Sequence& operator=(const CNP3Sequence& other);     // slot 1, 0x000D7713
    virtual BOOL operator==(const CNP3Sequence& other);             // slot 2, 0x000D760B

    // The compiler's vector deleting destructor (slot 0), emitted in NP3.cpp's range.
    void* vectorDeletingDestructor(u32 flags);                      // 0x000CA7DE

    BOOL shutdown();                                                // 0x000D762B
    BOOL setIndexLayerLast(s16 index);                              // 0x000D7644
    BOOL setup(const CNP3SequenceData& data);                       // 0x000D76BD
    BOOL set(const u8* record);                                     // 0x000D76EA

    u32 m_flags;               // 0x04 bit 0 set up
    CNP3SequenceData m_data;   // 0x08 (m_02 bit 0: random order, bit 1: one layer at a time)
    u16 m_lastLayer;           // 0x18 index of the preset played last, 0xFFFF = none
};
#pragma pack(pop)
PON_SIZE(CNP3Sequence, 0x1A);
PON_OFFSET(CNP3Sequence, m_data, 0x08);
PON_OFFSET(CNP3Sequence, m_lastLayer, 0x18);
