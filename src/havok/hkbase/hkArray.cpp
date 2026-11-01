// hkArray.cpp - Havok library (hkbase): hkArray's storage reallocation
// (0x00184D20-0x00184DFC), out of line for every element type (cdecl, the
// element size as an argument). The game calls 0x00184D90 as
// hkArray_reserveMore_00184D90 (HavokLib.h). Names are hypotheses.
#include "havok/hkbase/hkbase.h"

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "array": the array at 0x40000100 holds data at 0x4D000000; bit 31 of the
// capacity marks storage the array does not own.
// PON_FIXTURE array: poke=0x40000100:0x4D000000 poke=0x40000104:{0|1|3|4}
// PON_FIXTURE array: poke=0x40000108:{4|8|0x80000004|0x80000000}

// Exactly `capacity` elements: new storage (memory class 0x12), the elements
// copied, the old storage freed when owned.
// PON_TEST: args=ptr,{4|8|16},{1|4|0x10|0x30} ret=void use=mem use=array stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x00184D20) void hkArrayUtil::reserve(void* array, int capacity, int elementSize) {
    hkArray<u8>* a = (hkArray<u8>*)array;
    u8* p = (u8*)g_hkMemory_0037B1A0->allocateChunk(capacity * elementSize, HK_MEMCLASS_ARRAY);
    hkString::memCpy(p, a->m_data, a->m_size * elementSize);
    if (a->m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(a->m_data, (a->m_capacityAndFlags & 0x7FFFFFFF) * elementSize,
                                             HK_MEMCLASS_ARRAY);
    a->m_data = p;
    a->m_capacityAndFlags = capacity;
}

// Room for one more: twice the size, at least one element.
// PON_TEST: args=ptr,{1|4|0x10|0x30} ret=void use=mem use=array stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x00184D90) void hkArrayUtil::reserveMore(void* array, int elementSize) {
    hkArray<u8>* a = (hkArray<u8>*)array;
    int capacity = a->m_size ? a->m_size * 2 : 1;
    u8* p = (u8*)g_hkMemory_0037B1A0->allocateChunk(capacity * elementSize, HK_MEMCLASS_ARRAY);
    hkString::memCpy(p, a->m_data, a->m_size * elementSize);
    if (a->m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(a->m_data, (a->m_capacityAndFlags & 0x7FFFFFFF) * elementSize,
                                             HK_MEMCLASS_ARRAY);
    a->m_data = p;
    a->m_capacityAndFlags = capacity;
}
