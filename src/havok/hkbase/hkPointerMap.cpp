// hkPointerMap.cpp - Havok library (hkbase): the pointer hash map
// (0x00184E00-0x00185124). See hkbase.h for the layout. Users: the
// serializable-object name registry (hkSerializable.cpp). Names are hypotheses.
#include "havok/hkbase/hkbase.h"

// ---- test fixtures --------------------------------------------------------------
// "mem": the memory manager is the pool allocator (real vftable).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "map4": `this` holds a map of capacity 4 at 0x4D000000 (keys, then values).
// PON_FIXTURE map4: poke=0x4F000100:0x4D000000 poke=0x4F000104:{0|1|2|3} poke=0x4F000108:3
// PON_FIXTURE map4: poke=0x4D000000:{0|0x40000100|0x40000110} poke=0x4D000004:{0|0x40000100|0x40000130}
// PON_FIXTURE map4: poke=0x4D000008:{0|0x40000120|0x40000100} poke=0x4D00000C:{0|0x40000130|0x40000140}
// PON_FIXTURE map4: poke=0x4D000010:0x11 poke=0x4D000014:0x22 poke=0x4D000018:0x33 poke=0x4D00001C:0x44
// "map8": capacity 8; keys whose hashes collide (0x40000100 and 0x40000110 hash
// to slots 6 / 7 of 8, 0x40000120 to 0, ...).
// PON_FIXTURE map8: poke=0x4F000100:0x4D000000 poke=0x4F000104:{0|3|5|6} poke=0x4F000108:7
// PON_FIXTURE map8: poke=0x4D000000:{0|0x40000100|0x40000120} poke=0x4D000004:{0|0x40000110|0x40000140}
// PON_FIXTURE map8: poke=0x4D000008:{0|0x40000100|0x40000160} poke=0x4D00000C:{0|0x40000130}
// PON_FIXTURE map8: poke=0x4D000010:{0|0x40000170|0x40000100} poke=0x4D000014:{0|0x40000180}
// PON_FIXTURE map8: poke=0x4D000018:{0|0x40000100|0x40000110} poke=0x4D00001C:{0|0x40000110|0x40000120}
// PON_FIXTURE map8: poke=0x4D000020:0x11 poke=0x4D000024:0x22 poke=0x4D000028:0x33 poke=0x4D00002C:0x44
// PON_FIXTURE map8: poke=0x4D000030:0x55 poke=0x4D000034:0x66 poke=0x4D000038:0x77 poke=0x4D00003C:0x88

// The first used slot (m_hashMod + 1 when the map is empty).
// PON_TEST: conv=thiscall ret=int use=map8
// PON_TEST: poke=0x4F000108:{7|-1|0}
PON_FUNC(0x00184E00) int hkPointerMap::getIterator() const {
    int i;
    for (i = 0; i <= m_hashMod; i++) {
        if (m_elem[i] != 0)
            break;
    }
    return i;
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=int use=map4
PON_FUNC(0x00184E20) u32 hkPointerMap::getValue(int it) const {
    return m_elem[m_hashMod + 1 + it];
}

// PON_TEST: conv=thiscall args={0|1|2|3},int ret=void use=map4
PON_FUNC(0x00184E40) void hkPointerMap::setValue(int it, u32 value) {
    m_elem[m_hashMod + 1 + it] = value;
}

// The next used slot after `it`.
// PON_TEST: conv=thiscall args={-1|0|1|2|3|6|7|8} ret=int use=map8
PON_FUNC(0x00184E60) int hkPointerMap::getNext(int it) const {
    int i;
    for (i = it + 1; i <= m_hashMod; i++) {
        if (m_elem[i] != 0)
            break;
    }
    return i;
}

// PON_TEST: conv=thiscall args=ptr,{-1|0|7|8|9|0x7FFFFFFF} ret=ptr poke=0x4F000108:{7|-1|0x7FFFFFFF}
PON_FUNC(0x00184E90) hkBool hkPointerMap::isValid(int it) const {
    return it <= m_hashMod;
}

// Inserts or replaces; doubles the table first when it is half full.
// PON_TEST: conv=thiscall args={0x40000100|0x40000110|0x40000120|0x40000170|0x50000000},int ret=void use=map8
// PON_TEST: poke=0x4F000104:{0|3|4|5|6}
PON_FUNC(0x00184EB0) void hkPointerMap::insert(u32 key, u32 value) {
    if (m_numElems * 2 > m_hashMod)
        resizeTable(m_hashMod * 2 + 2);
    u32 i = hkPointerMap_hash(key, m_hashMod);
    while (m_elem[i] != 0) {
        if (m_elem[i] == key)
            break;
        i = (i + 1) & m_hashMod;
    }
    m_numElems += m_elem[i] != key;
    m_elem[i] = key;
    m_elem[m_hashMod + 1 + i] = value;
}

// The slot of `key`, m_hashMod + 1 if absent.
// PON_TEST: conv=thiscall args={0x40000100|0x40000110|0x40000120|0x40000170|0x50000000} ret=int use=map8
PON_FUNC(0x00184F30) int hkPointerMap::findKey(u32 key) const {
    u32 i = hkPointerMap_hash(key, m_hashMod);
    for (u32 k = m_elem[i]; k != 0; k = m_elem[i]) {
        if (k == key)
            return i;
        i = (i + 1) & m_hashMod;
    }
    return m_hashMod + 1;
}

// Frees the slot and moves the following entries of its cluster that hash
// before it back into the hole (deletion without tombstones).
// PON_TEST: conv=thiscall args={0|1|2|3|4|5|6|7} ret=void use=map8 seeds=256
PON_FUNC(0x00184F70) void hkPointerMap::remove(int it) {
    m_numElems--;
    m_elem[it] = 0;
    u32 hole = it;
    u32 lo = (m_hashMod + it) & m_hashMod;
    while (m_elem[lo] != 0)
        lo = (lo + m_hashMod) & m_hashMod;
    lo = (lo + 1) & m_hashMod;
    for (u32 i = (hole + 1) & m_hashMod; m_elem[i] != 0; i = (i + 1) & m_hashMod) {
        u32 key = m_elem[i];
        u32 h = hkPointerMap_hash(key, m_hashMod);
        if (i >= lo && h > hole)
            continue;
        if (i < hole && (h > hole || h <= i))
            continue;
        if (h > hole && h < lo)
            continue;
        m_elem[hole] = key;
        m_elem[m_hashMod + 1 + hole] = m_elem[m_hashMod + 1 + i];
        m_elem[i] = 0;
        hole = i;
    }
}

// An empty map of capacity 16.
// PON_TEST: conv=thiscall ret=ptr use=mem stub=0x00182EE0:ptr
PON_FUNC(0x00185030) hkPointerMap::hkPointerMap() {
    m_elem = (u32*)g_hkMemory_0037B1A0->allocateChunk(0x80, HK_MEMCLASS_ARRAY);
    hkString::memSet(m_elem, 0, 0x80);
    m_numElems = 0;
    m_hashMod = 15;
}

// PON_TEST: conv=thiscall ret=void use=mem poke=0x4F000108:{15|7|0x7FFFFFFF}
PON_FUNC(0x00185070) hkPointerMap::~hkPointerMap() {
    g_hkMemory_0037B1A0->deallocateChunk(m_elem, m_hashMod * 8 + 8, HK_MEMCLASS_ARRAY);
}

// Moves every entry into a new table of `capacity` slots (a power of two; the
// caller doubles the table, so the re-insertions never resize it again).
// PON_TEST: conv=thiscall args={16|32} ret=void use=map8 use=mem
// PON_TEST: stub=0x00182EE0:{0x4C000000} execute=0x00185280 execute=0x00184EB0
PON_FUNC(0x00185090) void hkPointerMap::resizeTable(int capacity) {
    int oldCapacity = m_hashMod + 1;
    u32* oldElem = m_elem;
    m_elem = (u32*)g_hkMemory_0037B1A0->allocateChunk(capacity * 8, HK_MEMCLASS_ARRAY);
    hkString::memSet(m_elem, 0, capacity * 4);
    m_hashMod = capacity - 1;
    m_numElems = 0;
    for (int i = 0; i < oldCapacity; i++) {
        if (oldElem[i] != 0)
            insert(oldElem[i], oldElem[oldCapacity + i]);
    }
    g_hkMemory_0037B1A0->deallocateChunk(oldElem, oldCapacity * 8, HK_MEMCLASS_ARRAY);
}
