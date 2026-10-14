// NP3Group.cpp - NoisePilot3's sound data records: WAD index entries, preset
// data (header + layers), sequence data and groups (CNP3Group), 0x000D1290-
// 0x000D1B60 (see NP3Group.h for the names and the bounds). The file name
// follows the only RTTI class of the unit (a hypothesis).
#include "NoisePilot3/unknown/NP3Group.h"

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Heap.h"
#include "unknown/RimTrace.h"

extern "C" void* memcpy(void* dst, const void* src, unsigned int size);   // CRT 0x001F9AB0 (transparent)

// ---- other translation units -------------------------------------------------------------
PON_REF(0x000E6242, &NP3_ClassNew_000E6242);
PON_REF(0x000E449A, &NP3_ClassDelete_000E449A);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);
PON_REF(0x000EF5A1, &NP3_HeapNew);

// The empty out-of-line destructors went to the folded empty function.
void NP3_EmptyFunction_00023ECD();
PON_REF(0x00023ECD, &NP3_EmptyFunction_00023ECD);

// NP3Delete<u16> (an array of ids; plain arrays share one body, in the audio
// manager's range) and NP3Delete<CNP3IndexEntry> (NP3.cpp).
PON_REF(0x000E3A19, &NP3Delete<u16>);
PON_REF(0x000CB581, &NP3Delete<CNP3IndexEntry>);

// The record constructors by address (the array forms pass them).
extern "C" void CNP3PresetLayer_Ctor_000D132D();
PON_REF(0x000D132D, &CNP3PresetLayer_Ctor_000D132D);

// ==== WAD index entries ===========================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000D1290) CNP3IndexEntry::CNP3IndexEntry() {
    m_value = 0xFFFFFFFF;
}

// PON_TEST: conv=thiscall args=ptr ret=int
PON_FUNC(0x000D1296) BOOL CNP3IndexEntry::set(const u32* record) {
    m_value = *record;
    return TRUE;
}

// ==== presets ===================================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000D12A4) CNP3PresetHeader::CNP3PresetHeader() {
    reset();
}

// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr
PON_FUNC(0x000D12C6) CNP3PresetHeader& CNP3PresetHeader::operator=(const CNP3PresetHeader& other) {
    if (this != &other) {
        m_id = other.m_id;
        m_02 = other.m_02;
        m_numLayers = other.m_numLayers;
        m_05 = other.m_05;
        m_06 = other.m_06;
        m_08 = other.m_08;
    }
    return *this;
}

// The record: id, a halfword, 0x20 bytes, the layer count and a byte, the group
// id, a float.
// PON_TEST: conv=thiscall args=ptr ret=int
PON_FUNC(0x000D12FB) BOOL CNP3PresetHeader::set(const u8* record) {
    m_id = *(const u16*)(record + 0x00);
    m_02 = *(const u16*)(record + 0x02);
    m_numLayers = record[0x24];
    m_05 = record[0x25];
    m_06 = *(const u16*)(record + 0x26);
    m_08 = *(const f32*)(record + 0x28);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000D132D) CNP3PresetLayer::CNP3PresetLayer() {
    m_sampleId = 0xFFFF;
    for (s32 i = 0; i < 15; i++)
        m_02[i] = 0;
}

// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr
PON_FUNC(0x000D1373) CNP3PresetLayer& CNP3PresetLayer::operator=(const CNP3PresetLayer& other) {
    if (this != &other) {
        m_sampleId = other.m_sampleId;
        for (s32 i = 0; i < 15; i++)
            m_02[i] = other.m_02[i];
    }
    return *this;
}

// PON_TEST: conv=thiscall args=ptr ret=int
PON_FUNC(0x000D13FE) BOOL CNP3PresetLayer::set(const u16* record) {
    m_sampleId = record[0];
    for (s32 i = 0; i < 15; i++)
        m_02[i] = record[1 + i];
    return TRUE;
}

// (The constructor keeps `this` in EDX across the header's constructor, which
// preserves it: that callee runs for real.)
// PON_TEST: conv=thiscall ret=ptr execute=0x000D12A4
PON_FUNC(0x000D1486) CNP3PresetData::CNP3PresetData() {
    m_layers = NULL;
}

// ==== sequences / groups (records) ==================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000D1494) CNP3SequenceData::CNP3SequenceData() {
    m_id = 0xFFFF;
    m_02 = 0;
    m_04 = 0;
    m_06 = 0;
    m_numPresets = 0;
    m_0A = 0;
    m_presets = NULL;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000D14B5) CNP3GroupData::CNP3GroupData() {
    m_id = 0xFFFF;
    m_02 = 0;
    m_maxPlaying = 0;
    m_08 = 0.0f;
    m_0C = 0.0f;
    m_10 = 0.0f;
    m_06 = 0;
}

// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr
PON_FUNC(0x000D14DD) CNP3GroupData& CNP3GroupData::operator=(const CNP3GroupData& other) {
    if (this != &other) {
        m_id = other.m_id;
        m_02 = other.m_02;
        m_maxPlaying = other.m_maxPlaying;
        m_08 = other.m_08;
        m_0C = other.m_0C;
        m_10 = other.m_10;
        m_06 = other.m_06;
    }
    return *this;
}

// PON_TEST: conv=thiscall args=ptr ret=int
PON_FUNC(0x000D151A) BOOL CNP3GroupData::set(const u8* record) {
    m_id = *(const u16*)(record + 0x00);
    m_02 = *(const u16*)(record + 0x02);
    m_maxPlaying = *(const u16*)(record + 0x24);
    m_06 = *(const u16*)(record + 0x26);
    m_08 = *(const f32*)(record + 0x28);
    m_0C = *(const f32*)(record + 0x2C);
    m_10 = *(const f32*)(record + 0x30);
    return TRUE;
}

// ==== allocation helpers ==========================================================================

// `p = count ? new CNP3PresetLayer[count] : new CNP3PresetLayer` (see ChainImpl.h).
// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100} argmask=0x000E6242:1:0
template <> PON_FUNC(0x000D1554) void NP3New<CNP3PresetLayer>(CNP3PresetLayer*& p, u32 count) {
    u32 bytes = count ? count * sizeof(CNP3PresetLayer) : sizeof(CNP3PresetLayer);
    if (count == 0) {
        p = new CNP3PresetLayer;
    } else {
        u32* block = (u32*)CNP3PresetLayer::operator new[](count * sizeof(CNP3PresetLayer) + 4);
        CNP3PresetLayer* array = NULL;
        if (block) {
            *block = count;
            array = (CNP3PresetLayer*)(block + 1);
            eh_vector_constructor_iterator_001F93BA(array, sizeof(CNP3PresetLayer), count,
                                                    (void*)&CNP3PresetLayer_Ctor_000D132D, (void*)&NP3_EmptyFunction_00023ECD);
        }
        p = array;
    }
    CHeap::trackAlloc(p, bytes);
}

// A plain id array from the heap (no constructors: one allocation call either way).
// PON_TEST: args=ptr,{0|1|7} ret=void stub=0x000EF5A1:{0|0x40800100}
template <> PON_FUNC(0x000D15E9) void NP3New<u16>(u16*& p, u32 count) {
    u32 bytes = count ? count * 2 : 2;
    p = (u16*)NP3_HeapNew(bytes, 0, 0, 0, 0);
    CHeap::trackAlloc(p, bytes);
}

// `delete[]` of a layer array (flags & 2) or `delete` of one layer.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
PON_FUNC(0x000D1618) void* CNP3PresetLayer::vectorDeletingDestructor(u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)this - 1;
        eh_vector_destructor_iterator_001F92F8(this, sizeof(*this), *cookie, (void*)&NP3_EmptyFunction_00023ECD);
        if (flags & 1)
            CNP3PresetLayer::operator delete[](cookie);
        return cookie;
    }
    if (flags & 1)
        CNP3PresetLayer::operator delete(this);
    return this;
}

// PON_TEST: conv=thiscall args={0|1|0x20|0x21} ret=int poke=0x4F00010C:{0|0|0|0x40000000}
// PON_TEST: stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
PON_FUNC(0x000D165C) BOOL CNP3PresetData::setup(u32 numLayers) {
    BOOL result = FALSE;
    if (m_layers != NULL)
        return TRUE;
    if (numLayers > 0x20) {
        RimTrace("CNP3PresetData::setup():  Invalid number of layers (%i)!\n", numLayers);
        return FALSE;
    }
    BOOL possible = FALSE;
    CHeap::getIsAllocationPossible(numLayers * sizeof(CNP3PresetLayer) + 4, &possible);
    if (possible) {
        NP3New(m_layers, numLayers);
        result = TRUE;
    }
    return result;
}

// PON_TEST: conv=thiscall args={0|1|0x20|0x21|0x10003} ret=int poke=0x4F00010C:{0|0|0|0x40000000}
// PON_TEST: stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
PON_FUNC(0x000D16C3) BOOL CNP3SequenceData::setup(u16 numPresets) {
    BOOL result = FALSE;
    if (m_presets != NULL)
        return TRUE;
    if (numPresets > 0x20) {
        RimTrace("CNP3SequenceData::setup():  Invalid number of Presets (%i)!\n", (u32)numPresets);
        return FALSE;
    }
    u32 count = numPresets;
    BOOL possible = FALSE;
    CHeap::getIsAllocationPossible(count * 2, &possible);
    if (possible) {
        NP3New(m_presets, count);
        m_numPresets = numPresets;
        result = TRUE;
    } else {
        RimTrace("CNP3SequenceData::setup():  Out of memory!\n");
    }
    return result;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000D1742) BOOL CNP3SequenceData::clear() {
    NP3Delete(m_presets, TRUE);
    return TRUE;
}

// The record: id, three halfwords (at 2, 0x24, 0x26), the preset count, a
// halfword and the preset ids.
// PON_TEST: conv=thiscall args=0x40000100 ret=int seeds=128 stub=0x000D16C3:{0|1|1} poke=0x4F000108:{0|1|3}
// PON_TEST: poke=0x4F00010C:0x40100100 poke=0x40000128:{0|3|0x21}
PON_FUNC(0x000D1753) BOOL CNP3SequenceData::set(const u8* record) {
    m_id = *(const u16*)(record + 0x00);
    m_02 = *(const u16*)(record + 0x02);
    m_04 = *(const u16*)(record + 0x24);
    m_06 = *(const u16*)(record + 0x26);
    if (!setup(*(const u16*)(record + 0x28))) {
        RimTrace("CNP3SequenceData::set():  Failed to setup!\n");
        return FALSE;
    }
    m_0A = *(const u16*)(record + 0x2A);
    const u8* id = record + 0x2C;
    for (u32 i = 0; i < m_numPresets; i++, id += 2)
        memcpy(&m_presets[i], id, 2);
    return TRUE;
}

// PON_TEST: args=ptr,{0|1} ret=void poke=0x40000100:{0|0x40800100}
template <> PON_FUNC(0x000D17D2) void NP3Delete<CNP3PresetLayer>(CNP3PresetLayer*& p, BOOL array) {
    if (p) {
        if (!array)
            delete p;
        else
            p->vectorDeletingDestructor(3);
        CHeap::trackFree(p);
        p = NULL;
    }
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000D1801) CNP3Index::~CNP3Index() {
    NP3Delete(m_entries, TRUE);
}

// PON_TEST: conv=thiscall ret=int poke=0x4F00010C:{0|0x40000100}
PON_FUNC(0x000D180F) BOOL CNP3PresetData::clear() {
    reset();
    NP3Delete(m_layers, TRUE);
    return TRUE;
}

// (`jmp clear`.)
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000D183F) CNP3SequenceData::~CNP3SequenceData() {
    clear();
}

// Copies a set-up record: its count is set up anew, then all 32 id slots are
// copied whatever the count (an original slip: it reads and writes past
// shorter arrays).
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr seeds=128 stub=0x000D1742:{1}
// PON_TEST: poke=0x4000010C:{0|0x40100000|0x40100000} stub=0x000D16C3:{0|1|1} poke=0x4F00010C:0x40200000
PON_FUNC(0x000D1844) CNP3SequenceData& CNP3SequenceData::operator=(const CNP3SequenceData& other) {
    if (this != &other) {
        clear();
        if (other.m_presets != NULL && setup(other.m_numPresets) == TRUE) {
            m_id = other.m_id;
            m_02 = other.m_02;
            m_04 = other.m_04;
            m_06 = other.m_06;
            m_0A = other.m_0A;
            for (u32 i = 0; i < 0x20; i++)
                m_presets[(u16)i] = other.m_presets[(u16)i];
        }
    }
    return *this;
}

// (`jmp clear`.)
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000D18B8) CNP3PresetData::~CNP3PresetData() {
    clear();
}

// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr seeds=128 stub=0x000D180F:{1}
// PON_TEST: poke=0x4000010C:{0|0x40100000|0x40100000} poke=0x40000104:{0|1|3} stub=0x000D165C:{0|1|1}
// PON_TEST: poke=0x4F00010C:0x40200000 execute=0x000D12C6,0x000D1373 poke=0x4F000104:{0|1|3}
PON_FUNC(0x000D18BD) CNP3PresetData& CNP3PresetData::operator=(const CNP3PresetData& other) {
    if (this != &other) {
        clear();
        if (other.m_layers != NULL && setup(other.m_numLayers) == TRUE) {
            CNP3PresetHeader::operator=(other);
            for (u16 i = 0; i < m_numLayers; i++)
                m_layers[i] = other.m_layers[i];
        }
    }
    return *this;
}

// ==== CNP3Group ===================================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000D191D) CNP3Group::CNP3Group() {
    m_flags = 0;
    m_numPlaying = 0;
    m_gain = 1.0f;
}

// vftable slot 2: same group id and the same set-up state.
// PON_TEST: conv=thiscall args=ptr ret=int seeds=128 poke=0x4F00010E:{3|4} poke=0x4000010E:{3|0x10003}
// PON_TEST: poke=0x4F000104:{0|1|3} poke=0x40000104:{0|1|2}
PON_FUNC(0x000D196A) BOOL CNP3Group::operator==(const CNP3Group& other) {
    return m_data.m_id == other.m_data.m_id && !((other.m_flags ^ m_flags) & 1);
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000D198A) BOOL CNP3Group::shutdown() {
    m_numPlaying = 0;
    m_flags &= ~1;
    m_gain = 1.0f;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|3|0x10002} ret=int seeds=128 poke=0x4F000104:{0|1|1}
// PON_TEST: poke=0x4F000108:{0|2|5|0xFFFF} poke=0x4F000112:{0|3|5|0xFFFF}
PON_FUNC(0x000D19A4) BOOL CNP3Group::addNumSampleInstancesPlaying(u16 count) {
    if (!(m_flags & 1) || (s32)m_numPlaying > (s32)m_data.m_maxPlaying - (s32)count)
        return FALSE;
    m_numPlaying += count;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|3|0x10002} ret=int seeds=128 poke=0x4F000104:{0|1|1}
// PON_TEST: poke=0x4F000108:{0|2|5|0xFFFF}
PON_FUNC(0x000D19D9) BOOL CNP3Group::subtractNumSampleInstancesPlaying(u16 count) {
    if (!(m_flags & 1))
        return FALSE;
    if (m_numPlaying < count) {
        RimTrace("CNP3Group::subtractNumSampleInstancesPlaying():  Group does not have %i playing Sample instances!\n", (u32)count);
        return FALSE;
    }
    m_numPlaying -= count;
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr ret=int poke=0x4F000104:{0|1|3}
PON_FUNC(0x000D1A0F) BOOL CNP3Group::getGain(f32* out) {
    if (!(m_flags & 1))
        return FALSE;
    *out = m_gain;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x4F000104:{0|1|1} poke=0x4F000108:{0|2|5|0xFFFF}
// PON_TEST: poke=0x4F000112:{0|3|5|0xFFFF}
PON_FUNC(0x000D1A27) BOOL CNP3Group::getIsFull() {
    if (!(m_flags & 1))
        return FALSE;
    return m_numPlaying >= m_data.m_maxPlaying;
}

// (shutdown()'s body inline, then the group data's empty destructor.)
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000D1A3E) CNP3Group::~CNP3Group() {
    m_numPlaying = 0;
    m_flags &= ~1;
    m_gain = 1.0f;
}

// PON_TEST: conv=thiscall args={0x40000100|0x4F00010E} ret=int poke=0x4F000104:{0|1|2|3} stub=0x000D14DD:this
PON_FUNC(0x000D1A8F) BOOL CNP3Group::setup(const CNP3GroupData& data) {
    if ((u8)(m_flags & 1) == 1)
        return TRUE;
    m_flags = 0;
    m_data = data;
    m_numPlaying = 0;
    m_flags |= 1;
    m_gain = 1.0f;
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr ret=int poke=0x4F000104:{0|1|2|3} stub=0x000D151A:{1}
PON_FUNC(0x000D1AC9) BOOL CNP3Group::set(const u8* record) {
    if ((u8)(m_flags & 1) == 1)
        return TRUE;
    m_data.set(record);
    m_numPlaying = 0;
    m_flags |= 1;
    m_gain = 1.0f;
    return TRUE;
}

// vftable slot 1.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr poke=0x40000104:{0|1|3} stub=0x000D1A8F:{0|1|1}
PON_FUNC(0x000D1AFF) CNP3Group& CNP3Group::operator=(const CNP3Group& other) {
    if (this != &other) {
        m_numPlaying = 0;
        m_flags &= ~1;
        m_gain = 1.0f;
        if ((u8)(other.m_flags & 1) == 1) {
            if (setup(other.m_data) == TRUE) {
                m_flags = other.m_flags;
                m_numPlaying = other.m_numPlaying;
                m_gain = other.m_gain;
            } else {
                RimTrace("CNP3Group::operator=():  Failed to setup this Group!\n");
            }
        }
    }
    return *this;
}
