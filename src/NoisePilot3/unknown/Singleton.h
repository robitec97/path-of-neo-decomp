// Singleton.h - CSingleton<T>, NoisePilot3's singleton base: one instance of T
// per program, created on first use.
//
// Class name and base from RTTI (".?AV?$CSingleton@VCSleeper@@@@" etc., base
// CHeapBase; one vftable slot, the scalar deleting destructor). The static
// members' names are descriptive: create() is `if (!s_instance) NP3New(s_instance,
// 0); return TRUE;` (e.g. 0x0002BEFB for CSleeper, 0x000F0F3F for CDiskManCache),
// destroy() deletes the instance, getInstance() is inline (callers call create()
// and then read s_instance).
//
// Members are explicit specializations per instance, defined in the file whose
// address range holds them (each instance's code has its own addresses).
#pragma once
#include "NoisePilot3/unknown/HeapBase.h"

template <class T>
class CSingleton : public CHeapBase {
public:
    CSingleton();
    virtual ~CSingleton();

    static BOOL create();
    static BOOL destroy();
    // The compiler's scalar deleting destructor, spelled out for instances
    // whose destructor MSVC inlined into the derived class's destructor but
    // called out of line here (clang would inline it in both places).
    void* scalarDeletingDestructor(u32 flags);
    static T* getInstance() {
        create();
        return s_instance;
    }

    static T* s_instance;
};
