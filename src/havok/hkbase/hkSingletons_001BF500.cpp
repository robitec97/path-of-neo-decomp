// hkSingletons_001BF500.cpp - Havok library: two singletons of the list
// that lie between hkdynamics' last object and CRI (0x001BF500-0x001BF6F3).
//
// Library code reconstructed from the binary (no RTTI, no strings). Both are
// created by hkBaseSystem::initSingletons from the list nodes 0x002E4810 /
// 0x002E481C (instances 0x0037B888 / 0x0037B88C) and destroyed by
// quitSingletons; no other code refers to the instances. What they hold is
// unknown beyond the layout, so the names are descriptive (address suffix):
// - vftable 0x002B36D4: 0x14 bytes, memory class 0x0C, an array of 4-byte entries;
// - vftable 0x002B36D8: 0x18 bytes, memory class 0x13, a word and an array of
//   12-byte entries that start with a reference-counted string.
#include "havok/hkbase/hkbase.h"

// The shared representation of a reference-counted string (hkString.cpp):
// the characters follow a 12-byte header (length +4, count +8); the owner
// frees it when the count drops below zero.
struct hkStringRepHeader_001852F0 {
    u32 m_00;
    s32 m_length;     // 0x04
    s32 m_refCount;   // 0x08
    void destroy();   // 0x001852F0
};
PON_REF(0x001852F0, &hkStringRepHeader_001852F0::destroy);

// An entry of the second singleton's array: a string (pointer to its
// characters) and two words.
struct hkSingletonNamedEntry_0037B88C {
    char* m_name;   // 0x00
    u32 m_04;
    u32 m_08;
    // The string's inline destructor: one reference less.
    void releaseName() {
        hkStringRepHeader_001852F0* rep = (hkStringRepHeader_001852F0*)(m_name - sizeof(hkStringRepHeader_001852F0));
        if (--rep->m_refCount < 0)
            rep->destroy();
    }
};
PON_SIZE(hkSingletonNamedEntry_0037B88C, 0xC);

class hkSingletonArray_0037B888 : public hkReferencedObject {
public:
    HK_DECLARE_ALLOCATOR(0x0C)
    hkSingletonArray_0037B888() {
        m_entries.m_data = 0;
        m_entries.m_size = 0;
        m_entries.m_capacityAndFlags = (s32)0x80000000;
    }
    ~hkSingletonArray_0037B888();   // 0x001BF500; the deleting destructor 0x001BF5B0
    static hkReferencedObject* create();

    hkArray<u32> m_entries;   // 0x08
};
PON_SIZE(hkSingletonArray_0037B888, 0x14);

class hkSingletonNameTable_0037B88C : public hkReferencedObject {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_SYSTEM)
    hkSingletonNameTable_0037B88C() {
        m_08 = 0;
        m_entries.m_data = 0;
        m_entries.m_size = 0;
        m_entries.m_capacityAndFlags = (s32)0x80000000;
    }
    ~hkSingletonNameTable_0037B88C();   // 0x001BF650; the deleting destructor 0x001BF620
    static hkReferencedObject* create();

    u32 m_08;                                              // 0x08
    hkArray<hkSingletonNamedEntry_0037B88C> m_entries;     // 0x0C
};
PON_SIZE(hkSingletonNameTable_0037B88C, 0x18);

// hkArray storage release (the inline ~hkArray): only owned storage.
template <typename T>
static inline void hkSingletons_freeArray(hkArray<T>& a) {
    if (a.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(a.m_data, (a.m_capacityAndFlags & 0x7FFFFFFF) * sizeof(T),
                                             HK_MEMCLASS_ARRAY);
}

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C

// PON_TEST: conv=thiscall ret=void use=mem poke=0x4F000108:0x4C000000 poke=0x4F000110:{4|0x80000004|0}
PON_FUNC(0x001BF500) hkSingletonArray_0037B888::~hkSingletonArray_0037B888() {
    hkSingletons_freeArray(m_entries);
}

// The creation function of list node 0x002E4810.
// PON_TEST: ret=ptr use=mem stub=0x00182EE0:0x4C100000
PON_FUNC(0x001BF570) hkReferencedObject* hkSingletonArray_0037B888::create() {
    return new hkSingletonArray_0037B888;
}

// The creation function of list node 0x002E481C.
// PON_TEST: ret=ptr use=mem stub=0x00182EE0:0x4C100000
PON_FUNC(0x001BF5E0) hkReferencedObject* hkSingletonNameTable_0037B88C::create() {
    return new hkSingletonNameTable_0037B88C;
}

// Releases each entry's string (strings whose count drops below zero are
// freed through 0x001852F0), then the array's storage.
// "entries": three entries at 0x4D000000 whose strings (0x4C00000C,
// 0x4C00010C, 0x4C00020C) have counts that drop below zero or not.
// PON_TEST: conv=thiscall ret=void use=mem poke=0x4F00010C:0x4D000000 poke=0x4F000110:{0|1|3|3}
// PON_TEST: poke=0x4F000114:{3|0x80000003} poke=0x4D000000:0x4C00000C poke=0x4D00000C:0x4C00010C
// PON_TEST: poke=0x4D000018:0x4C00020C poke=0x4C000008:{0|1} poke=0x4C000108:{0|5} poke=0x4C000208:{1|0}
PON_FUNC(0x001BF650) hkSingletonNameTable_0037B88C::~hkSingletonNameTable_0037B88C() {
    for (int i = 0; i < m_entries.m_size; i++)
        m_entries.m_data[i].releaseName();
    hkSingletons_freeArray(m_entries);
}
