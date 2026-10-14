// NP3Group.h - NoisePilot3's sound data records: the WAD index entry, preset
// data (layers), sequence data and groups (CNP3Group). Code: NP3Group.cpp
// (0x000D1290-0x000D1B60; one translation unit by its .rdata: the
// CNP3PresetData / CNP3SequenceData messages, then the CNP3Group vftable
// 0x0028E750 and messages, 0x0028E678-0x0028E7FB). The file name follows the
// only RTTI class of the unit (a hypothesis).
//
// Class names: CNP3Group (RTTI), CNP3PresetData and CNP3SequenceData (messages
// "CNP3PresetData::setup()", "CNP3SequenceData::set()"). The record structs'
// and fields' names are descriptive. The *Record arguments are the records of
// the WAD files ("common\Sound\NP" presets, "NQ" sequences, "NG" groups) as
// read from disc.
#pragma once
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Chain.h"
#include "NoisePilot3/unknown/HeapBase.h"

// One entry of a WAD index (4 bytes; -1 = none). Arrays of them are created by
// the index objects of CNP3 / CIMS (code emitted in CIMS's range).
class CNP3IndexEntry {
public:
    CNP3IndexEntry();                              // 0x000D1290
    ~CNP3IndexEntry();                             // empty, out of line (folded: 0x00023ECD)
    BOOL set(const u32* record);                   // 0x000D1296

    // `delete[]` of an entry array (compiler-generated, emitted in CIMS's range).
    void* vectorDeletingDestructor(u32 flags);     // 0x000C7E45

    NP3_CLASS_OPERATORS

    u32 m_value;   // 0x00
};
PON_SIZE(CNP3IndexEntry, 4);

// A WAD index: the entry count and the entries (0x000D1801 is its destructor).
class CNP3Index {
public:
    ~CNP3Index();                                  // 0x000D1801

    NP3_CLASS_OPERATORS

    u32 m_count;                  // 0x00
    CNP3IndexEntry* m_entries;    // 0x04
};
PON_SIZE(CNP3Index, 8);

// ---- presets -----------------------------------------------------------------------------

// The preset data's header (12 bytes).
class CNP3PresetHeader {
public:
    CNP3PresetHeader();                                         // 0x000D12A4
    CNP3PresetHeader& operator=(const CNP3PresetHeader& other); // 0x000D12C6
    BOOL set(const u8* record);                                 // 0x000D12FB

    // The constructor's body (inlined into CNP3PresetData::clear()).
    void reset() {
        m_id = 0xFFFF;
        m_06 = 0xFFFF;
        m_02 = 0;
        m_numLayers = 0;
        m_05 = 0;
        m_08 = 0.0f;
    }

    u16 m_id;          // 0x00 -1 = none
    u16 m_02;          // 0x02
    u8 m_numLayers;    // 0x04
    u8 m_05;           // 0x05
    u16 m_06;          // 0x06 -1
    f32 m_08;          // 0x08
};
PON_SIZE(CNP3PresetHeader, 0xC);

// One layer of a preset (0x20 bytes of halfwords).
class CNP3PresetLayer {
public:
    CNP3PresetLayer();                                          // 0x000D132D
    ~CNP3PresetLayer() {}                                       // empty (0x00023ECD)
    CNP3PresetLayer& operator=(const CNP3PresetLayer& other);   // 0x000D1373
    BOOL set(const u16* record);                                // 0x000D13FE

    // `delete[]` of a layer array (compiler-generated, written out).
    void* vectorDeletingDestructor(u32 flags);                  // 0x000D1618

    NP3_CLASS_OPERATORS

    u16 m_sampleId;    // 0x00 -1 = none
    u16 m_02[15];      // 0x02
};
PON_SIZE(CNP3PresetLayer, 0x20);

// A preset's data: its header and its layers. No vftable; records are kept by
// value in CNP3's CTrain<CNP3PresetData> ("graveyard"), keyed by m_id.
class CNP3PresetData : public CNP3PresetHeader {
public:
    CNP3PresetData();                                            // 0x000D1486
    ~CNP3PresetData();                                           // 0x000D18B8 (jmp clear)
    CNP3PresetData& operator=(const CNP3PresetData& other);      // 0x000D18BD
    BOOL operator==(const CNP3PresetData& other) const { return m_id == other.m_id; }

    BOOL setup(u32 numLayers);                                   // 0x000D165C
    BOOL clear();                                                // 0x000D180F

    CNP3PresetLayer* m_layers;    // 0x0C
};
PON_SIZE(CNP3PresetData, 0x10);

// ---- sequences ---------------------------------------------------------------------------

class CNP3SequenceData {
public:
    CNP3SequenceData();                                             // 0x000D1494
    ~CNP3SequenceData();                                            // 0x000D183F (jmp clear)
    CNP3SequenceData& operator=(const CNP3SequenceData& other);     // 0x000D1844
    BOOL setup(u16 numPresets);                                     // 0x000D16C3
    BOOL set(const u8* record);                                     // 0x000D1753
    BOOL clear();                                                   // 0x000D1742

    u16 m_id;            // 0x00
    u16 m_02;            // 0x02
    u16 m_04;            // 0x04
    u16 m_06;            // 0x06
    u16 m_numPresets;    // 0x08
    u16 m_0A;            // 0x0A
    u16* m_presets;      // 0x0C
};
PON_SIZE(CNP3SequenceData, 0x10);

// ---- groups ------------------------------------------------------------------------------

#pragma pack(push, 2)
// A group's data (0x14 bytes).
class CNP3GroupData {
public:
    CNP3GroupData();                                            // 0x000D14B5
    ~CNP3GroupData();                                           // empty, out of line (folded: 0x00023ECD)
    CNP3GroupData& operator=(const CNP3GroupData& other);       // 0x000D14DD
    BOOL set(const u8* record);                                 // 0x000D151A

    u16 m_id;                  // 0x00 (the group's category, see CNP3::getGlobalGroup)
    u16 m_02;                  // 0x02
    u16 m_maxPlaying;          // 0x04
    u16 m_06;                  // 0x06
    f32 m_08;                  // 0x08
    f32 m_0C;                  // 0x0C
    f32 m_10;                  // 0x10
};

// A group of sounds (0x22 bytes: the class is packed to 2 bytes, its gain is
// at the unaligned offset 0x0A). CNP3 keeps an array of them.
class CNP3Group : public CHeapBase {
public:
    CNP3Group();                                                // 0x000D191D
    virtual ~CNP3Group();                                       // slot 0 (0x000CA829, vector deleting); 0x000D1A3E
    virtual CNP3Group& operator=(const CNP3Group& other);       // slot 1, 0x000D1AFF
    virtual BOOL operator==(const CNP3Group& other);            // slot 2, 0x000D196A

    // The compiler's vector deleting destructor (slot 0), emitted in NP3.cpp's range.
    void* vectorDeletingDestructor(u32 flags);                  // 0x000CA829

    BOOL shutdown();                                            // 0x000D198A
    BOOL addNumSampleInstancesPlaying(u16 count);               // 0x000D19A4
    BOOL subtractNumSampleInstancesPlaying(u16 count);          // 0x000D19D9
    BOOL getGain(f32* out);                                     // 0x000D1A0F
    BOOL getIsFull();                                           // 0x000D1A27
    BOOL setup(const CNP3GroupData& data);                      // 0x000D1A8F
    BOOL set(const u8* record);                                 // 0x000D1AC9

    u32 m_flags;            // 0x04 bit 0 set up
    u16 m_numPlaying;       // 0x08
    f32 m_gain;             // 0x0A
    CNP3GroupData m_data;   // 0x0E
};
#pragma pack(pop)
PON_SIZE(CNP3GroupData, 0x14);
PON_SIZE(CNP3Group, 0x22);
PON_OFFSET(CNP3Group, m_gain, 0x0A);
PON_OFFSET(CNP3Group, m_data, 0x0E);
