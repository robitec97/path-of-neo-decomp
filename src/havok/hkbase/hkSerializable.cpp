// hkSerializable.cpp - Havok library (hkbase): the slots of hkSerializable that
// the library implements and the registry of object names behind them
// (0x001828B0-0x00182BBB).
//
// hkSerializable (RTTI vftable 0x0029EF2C) slots 1-3. Bit 15 of
// m_memSizeAndFlags marks an object with a name in the registry. The registry
// is a singleton (instance pointer 0x0037B174, created through the singleton
// list node 0x002E46F8) holding a hash map from objects to their names
// (strings of hkString::strDup, freed through the memory manager's slot 1).
// Names of the registry and its methods are hypotheses; the singleton's name
// string at 0x002B042C is "hkSerializable".
#include "havok/hkbase/hkbase.h"

// The serializable-object name registry (vftable 0x002B043C: the deleting
// destructor only).
class hkSerializableRegistry : public hkReferencedObject {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_SYSTEM)
    hkSerializableRegistry();
    ~hkSerializableRegistry();
    int getName(const hkSerializable* object, char* buf, int bufSize);
    void setName(const hkSerializable* object, const char* name);
    static hkReferencedObject* create();

    hkPointerMap m_names;   // 0x08: object -> name
};
PON_SIZE(hkSerializableRegistry, 0x14);

extern hkSerializableRegistry* g_hkSerializableRegistry_0037B174;
PON_REF(0x0037B174, &g_hkSerializableRegistry_0037B174);

// hkSerializable's class description (an hkClass built by the library's
// static initializers).
extern hkClass g_hkSerializableClass_0037B178;
PON_REF(0x0037B178, &g_hkSerializableClass_0037B178);

// ---- test fixtures --------------------------------------------------------------
// "mem": the memory manager is the pool allocator (real vftable, so the
// allocation slots are calls into the original).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "map": the registry at 0x4F000100 holds a map with capacity 4 at 0x4D000000
// (keys 0x4D000000..0C, values 0x4D000010..1C).
// PON_FIXTURE map: poke=0x4F000108:0x4D000000 poke=0x4F00010C:{0|1|2} poke=0x4F000110:3
// PON_FIXTURE map: poke=0x4D000000:{0|0x40000100} poke=0x4D000004:{0|0x4F000100|0x50000000}
// PON_FIXTURE map: poke=0x4D000008:{0|0x40000100|0x60000000} poke=0x4D00000C:{0|0x70000000}
// PON_FIXTURE map: poke=0x4D000010:0x4C000000 poke=0x4D000014:0x4C000100
// PON_FIXTURE map: poke=0x4D000018:0x4C000200 poke=0x4D00001C:0x4C000300

// ---- hkSerializable ----------------------------------------------------------------------
// Slot 3: the class description.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001828B0) const hkClass* hkSerializable::getClassType() {
    return &g_hkSerializableClass_0037B178;
}

// The name of `object` copied into buf (at most bufSize bytes); its length, 0
// when the object has none.
// PON_TEST: conv=thiscall args=ptr,ptr,int ret=int use=map
// PON_TEST: execute=0x00184F30 execute=0x00184E90 execute=0x00184E20
PON_FUNC(0x001828F0) int hkSerializableRegistry::getName(const hkSerializable* object, char* buf, int bufSize) {
    int it = m_names.findKey((u32)object);
    if (!m_names.isValid(it))
        return 0;
    const char* name = (const char*)m_names.getValue(it);
    hkString::strNcpy(buf, name, bufSize);
    return hkString::strLen(name);
}

// Replaces the name of `object` (the old string is freed); NULL removes it.
// PON_TEST: conv=thiscall args=ptr,{0|0x40100100} ret=void use=map use=mem
// PON_TEST: execute=0x00184F30 execute=0x00184E90 execute=0x00184E20
PON_FUNC(0x00182950) void hkSerializableRegistry::setName(const hkSerializable* object, const char* name) {
    int it = m_names.findKey((u32)object);
    if (m_names.isValid(it)) {
        g_hkMemory_0037B1A0->deallocate((void*)m_names.getValue(it));
        if (name)
            m_names.setValue(it, (u32)hkString::strDup(name));
        else
            m_names.remove(it);
    } else if (name) {
        m_names.insert((u32)object, (u32)hkString::strDup(name));
    }
}

// Slot 1: the registered name (objects with bit 15 of the size word only).
// PON_TEST: conv=thiscall args=ptr,int ret=int poke=0x0037B174:0x4E000000
// PON_TEST: poke=0x4F000104:{0x10|0x8010|0x0080|0xFFFF}
PON_FUNC(0x001829E0) int hkSerializable::getName(char* buf, int bufSize) {
    if (!(m_memSizeAndFlags & 0x8000))
        return 0;
    return g_hkSerializableRegistry_0037B174->getName(this, buf, bufSize);
}

// Slot 2: sets (non-NULL) or removes the name and the flag bit.
// PON_TEST: conv=thiscall args={0|0x40000100} ret=void poke=0x0037B174:0x4E000000
// PON_TEST: poke=0x4F000104:{0x10|0x8010|0x0080|0xFFFF}
PON_FUNC(0x00182A10) void hkSerializable::vf02(int name) {
    g_hkSerializableRegistry_0037B174->setName(this, (const char*)name);
    if (name)
        m_memSizeAndFlags |= 0x8000;
    else
        m_memSizeAndFlags &= 0x7FFF;
}

// ---- the registry ---------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00182A40) hkSerializableRegistry::hkSerializableRegistry() {}

// Frees every name, then the map.
// PON_TEST: conv=thiscall ret=void use=map use=mem
// PON_TEST: execute=0x00184E00 execute=0x00184E90 execute=0x00184E20 execute=0x00184E60
PON_FUNC(0x00182AC0) hkSerializableRegistry::~hkSerializableRegistry() {
    for (int it = m_names.getIterator(); m_names.isValid(it); it = m_names.getNext(it))
        g_hkMemory_0037B1A0->deallocate((void*)m_names.getValue(it));
}
// 0x00182A90 is the deleting destructor (memory class 0x13):
// config/generated_functions.d/hkSerializable.tsv.

// The singleton's creation function (the list node 0x002E46F8).
// PON_TEST: ret=ptr use=mem stub=0x00182A40:this
PON_FUNC(0x00182B70) hkReferencedObject* hkSerializableRegistry::create() {
    return new hkSerializableRegistry();
}
