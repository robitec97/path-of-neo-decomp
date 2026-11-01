// hkClass.cpp - Havok library (hkbase): hkClass, the reflection description of
// a serializable class (0x00185310-0x00185536, 0x00185660-0x00185720).
//
// Names from Havok's own reflection strings (.rdata 0x002B0750-0x002B0838:
// "hkClass", "name", "parent", "cinfoFunctions", "sizeCinfo",
// "declaredEnums", "numDeclaredEnums", "declaredMembers",
// "numDeclaredMembers", "CinfoFunctions", "createFunc", "initCinfoFunc",
// "destroyCinfoFunc", "getCinfoFunc", "updateFromCinfoFunc",
// "getOwnedFunc"); the method names are hypotheses. vftable 0x002B0624 (an
// hkSerializable: slot 1 getName overridden, slots 2 / 4 the empty
// 0x001B60D0, slot 3 returns hkClass's own description). The hkStackTracer
// object (0x00185570-0x00185655) lies between the two parts of this file.
#include "havok/hkbase/hkbase.h"

// One member description (16 bytes: type, offset and flags, name, class).
struct hkClassMember {
    u32 m_type;
    u32 m_offsetAndFlags;
    const char* m_name;
    const hkClass* m_class;
};

// The construction info of an hkClass (the serialized form).
struct hkClassCinfo {
    const char* m_name;                 // 0x00
    const void* m_cinfoFunctions;       // 0x04
    const hkClass* m_parent;            // 0x08
    int m_sizeCinfo;                    // 0x0C
    const void* const* m_declaredEnums; // 0x10
    int m_numDeclaredEnums;             // 0x14
    const hkClassMember* m_declaredMembers;   // 0x18
    int m_numDeclaredMembers;           // 0x1C
};
PON_SIZE(hkClassCinfo, 0x20);

class hkClass : public hkSerializable {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_CLASS)
    hkClass(const char* name, const hkClass* parent, const void* cinfoFunctions, int sizeCinfo,
            const void* const* declaredEnums, int numDeclaredEnums, const hkClassMember* declaredMembers,
            int numDeclaredMembers);           // 0x001854F0
    hkClass(const hkClassCinfo& cinfo);        // 0x00185460
    ~hkClass();                                // 0x001B3D10 (the library's ~hkSerializable copy)
    int getName(char* buf, int bufSize) override;        // 1: 0x00185340
    const hkClass* getClassType() override;              // 3: 0x001856A0
    virtual const char* getName();                       // 5: 0x00185370
    virtual const void* getEnum(int i);                  // 6: 0x00185380
    virtual int getNumEnums();                           // 7: 0x001853C0
    virtual const hkClassMember* getMember(int i);       // 8: 0x001853F0
    virtual int getNumMembers();                         // 9: 0x00185430
    void getCinfo(hkClassCinfo& cinfo) const;            // 0x00185310
    hkBool isTypeOf(hkSerializable* object);             // 0x001854B0

    const char* m_name;                       // 0x08
    const hkClass* m_parent;                  // 0x0C
    const void* m_cinfoFunctions;             // 0x10
    int m_sizeCinfo;                          // 0x14
    const void* const* m_declaredEnums;       // 0x18
    int m_numDeclaredEnums;                   // 0x1C
    const hkClassMember* m_declaredMembers;   // 0x20
    int m_numDeclaredMembers;                 // 0x24
};
PON_SIZE(hkClass, 0x28);

// hkClass's own description (constructed at start-up).
extern hkClass g_hkClassClass_0037B1F4;
PON_REF(0x0037B1F4, &g_hkClassClass_0037B1F4);

// The class's construction-info functions (the table 0x002B0738: create,
// initCinfo, destroyCinfo (empty), getCinfo, updateFromCinfo (empty)).
hkClass* hkClass_create(const hkClassCinfo& cinfo);       // 0x001856D0
void hkClass_initCinfo(hkClassCinfo* cinfo);              // 0x00185670
void hkClass_getCinfo(const hkClass* object, hkClassCinfo& cinfo);   // 0x00185660

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "parent": `this` has a parent class (0x4C000000, a stub vftable: slots 6-9) or none.
// PON_FIXTURE parent: poke=0x4F00010C:{0|0x4C000000} poke=0x4C000000:0x4A5C0000
// PON_FIXTURE parent: poke=0x4A5C0018:0x5A5C0018 poke=0x4A5C001C:0x5A5C001C poke=0x4A5C0020:0x5A5C0020
// PON_FIXTURE parent: poke=0x4A5C0024:0x5A5C0024 stub=0x5A5C001C:{0|2|5} stub=0x5A5C0024:{0|2|5}
// PON_FIXTURE parent: poke=0x4F000118:0x4D000000 poke=0x4F00011C:{0|3} poke=0x4F000120:0x4D100000
// PON_FIXTURE parent: poke=0x4F000124:{0|3}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00185310) void hkClass::getCinfo(hkClassCinfo& cinfo) const {
    cinfo.m_name = m_name;
    cinfo.m_parent = m_parent;
    cinfo.m_cinfoFunctions = m_cinfoFunctions;
    cinfo.m_sizeCinfo = m_sizeCinfo;
    cinfo.m_declaredMembers = m_declaredMembers;
    cinfo.m_numDeclaredMembers = m_numDeclaredMembers;
}

// Slot 1: the class name into a buffer; its length.
// PON_TEST: conv=thiscall args=ptr,int ret=int poke=0x4F000108:0x40200100
PON_FUNC(0x00185340) int hkClass::getName(char* buf, int bufSize) {
    hkString::strNcpy(buf, m_name, bufSize);
    return hkString::strLen(m_name);
}

// Slot 5.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00185370) const char* hkClass::getName() {
    return m_name;
}

// Slot 6: the enums of the parent classes come first.
// PON_TEST: conv=thiscall args={0|1|2|4} ret=ptr use=parent
PON_FUNC(0x00185380) const void* hkClass::getEnum(int i) {
    int inherited = m_parent ? ((hkClass*)m_parent)->getNumEnums() : 0;
    if (i < inherited)
        return ((hkClass*)m_parent)->getEnum(i);
    return m_declaredEnums[i - inherited];
}

// Slot 7.
// PON_TEST: conv=thiscall ret=int use=parent
PON_FUNC(0x001853C0) int hkClass::getNumEnums() {
    return (m_parent ? ((hkClass*)m_parent)->getNumEnums() : 0) + m_numDeclaredEnums;
}

// Slot 8: the members of the parent classes come first.
// PON_TEST: conv=thiscall args={0|1|2|4} ret=ptr use=parent
PON_FUNC(0x001853F0) const hkClassMember* hkClass::getMember(int i) {
    int inherited = m_parent ? ((hkClass*)m_parent)->getNumMembers() : 0;
    if (i < inherited)
        return ((hkClass*)m_parent)->getMember(i);
    return &m_declaredMembers[i - inherited];
}

// Slot 9.
// PON_TEST: conv=thiscall ret=int use=parent
PON_FUNC(0x00185430) int hkClass::getNumMembers() {
    return (m_parent ? ((hkClass*)m_parent)->getNumMembers() : 0) + m_numDeclaredMembers;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00185460) hkClass::hkClass(const hkClassCinfo& cinfo) {
    m_name = cinfo.m_name;
    m_parent = cinfo.m_parent;
    m_cinfoFunctions = cinfo.m_cinfoFunctions;
    m_sizeCinfo = cinfo.m_sizeCinfo;
    m_declaredEnums = cinfo.m_declaredEnums;
    m_numDeclaredEnums = cinfo.m_numDeclaredEnums;
    m_declaredMembers = cinfo.m_declaredMembers;
    m_numDeclaredMembers = cinfo.m_numDeclaredMembers;
}

// Whether the object's class is this class or derives from it.
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr poke=0x40100100:0x4A5D0000 poke=0x4A5D000C:0x5A5D000C
// PON_TEST: stub=0x5A5D000C:{0|0x4F000100|0x4C000000} poke=0x4C00000C:{0|0x4F000100|0x4C100000}
// PON_TEST: poke=0x4C10000C:0
PON_FUNC(0x001854B0) hkBool hkClass::isTypeOf(hkSerializable* object) {
    for (const hkClass* c = object->getClassType(); c; c = c->m_parent) {
        if (c == this)
            return true;
    }
    return false;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,int,ptr,int,ptr,int ret=ptr
PON_FUNC(0x001854F0) hkClass::hkClass(const char* name, const hkClass* parent, const void* cinfoFunctions,
                                      int sizeCinfo, const void* const* declaredEnums, int numDeclaredEnums,
                                      const hkClassMember* declaredMembers, int numDeclaredMembers) {
    m_name = name;
    m_parent = parent;
    m_cinfoFunctions = cinfoFunctions;
    m_sizeCinfo = sizeCinfo;
    m_declaredEnums = declaredEnums;
    m_numDeclaredEnums = numDeclaredEnums;
    m_declaredMembers = declaredMembers;
    m_numDeclaredMembers = numDeclaredMembers;
}
// 0x00185540 is the deleting destructor (memory class 0x19):
// config/generated_functions.d/hkClass.tsv.

// ---- construction-info functions (after hkStackTracer) ---------------------------------------
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x00185660) void hkClass_getCinfo(const hkClass* object, hkClassCinfo& cinfo) {
    object->getCinfo(cinfo);
}

// PON_TEST: args={0|0x40000100} ret=void
PON_FUNC(0x00185670) void hkClass_initCinfo(hkClassCinfo* cinfo) {
    if (cinfo) {
        cinfo->m_name = NULL;
        cinfo->m_cinfoFunctions = NULL;
        cinfo->m_parent = NULL;
        cinfo->m_sizeCinfo = 0;
        cinfo->m_declaredEnums = NULL;
        cinfo->m_numDeclaredEnums = 0;
        cinfo->m_declaredMembers = NULL;
        cinfo->m_numDeclaredMembers = 0;
    }
}

// Slot 3: hkClass's own description.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001856A0) const hkClass* hkClass::getClassType() {
    return &g_hkClassClass_0037B1F4;
}

// PON_TEST: args=ptr ret=ptr use=mem stub=0x00182EE0:0x4C000000 stub=0x00185460:this
PON_FUNC(0x001856D0) hkClass* hkClass_create(const hkClassCinfo& cinfo) {
    return new hkClass(cinfo);
}
