// HeapBase.cpp - CHeapBase (0x000F0243-0x000F030E, between Heap.cpp and
// CCriticalSection's file). See HeapBase.h.
#include "NoisePilot3/unknown/HeapBase.h"

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Heap.h"
#include "unknown/RimTrace.h"

// ---- test fixtures -------------------------------------------------------------------
// "heap": CHeap::s_heap is 0 or a heap object at 0x4F800100 that is set up or
// not (execute "getinst" to get it back through CHeap::getInstance()).
// PON_FIXTURE heap: poke=0x0030ACF4:{0|0x4F800100|0x4F800100|0x4F800100} poke=0x4F800104:{0|1|1}
// PON_FIXTURE getinst: execute=0x000EED20,0x000EE4AE

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F0243) CHeapBase::CHeapBase() {}

// Out of line for the derived classes' destructors (config/symbols.d/HeapBase.tsv
// maps it for them); inlined into the scalar deleting destructor 0x000F02F2, as
// the original does. Both are compiler output validated through
// config/generated_functions.d/HeapBase.tsv. The empty statement keeps clang from
// skipping the vptr store MSVC makes.
inline __attribute__((used)) CHeapBase::~CHeapBase() {
    ;
}

// Memory from CHeap when NoisePilot3's heap exists and is set up, else from the
// global operator new.
// PON_TEST: args={0|1|0x40} ret=ptr use=heap use=getinst
// PON_TEST: stub=0x000EF31B:{0|1|1} out=0x000EF31B:1
PON_FUNC(0x000F0253) void* CHeapBase::operator new(unsigned int size) noexcept {
    void* p = NULL;
    CHeap* heap;
    if (!CHeap::s_heap || !(heap = CHeap::getInstance())->m_isSetup)
        return ::operator new(size);
    if (size == 0)
        size = 1;
    if (!heap->capture(size, &p)) {
        RimTrace("CHeapBase::operator new():  Out of memory in Heap!\n");
        return NULL;
    }
    return p;
}

// PON_TEST: args={0|1|0x40} ret=ptr
PON_FUNC(0x000F02AD) void* CHeapBase::operator new[](unsigned int size) noexcept {
    return operator new(size);
}

// PON_TEST: args={0|0x40000100} ret=void use=heap use=getinst stub=0x000EF117:{0|1}
PON_FUNC(0x000F02B2) void CHeapBase::operator delete(void* p) {
    CHeap* heap;
    if (!CHeap::s_heap || !(heap = CHeap::getInstance())->m_isSetup) {
        ::operator delete(p);
        return;
    }
    if (p && !heap->release(p))
        RimTrace("CHeapBase::operator delete():  Heap is corrupted!\n");
}

// PON_TEST: args={0|0x40000100} ret=void
PON_FUNC(0x000F02ED) void CHeapBase::operator delete[](void* p) {
    operator delete(p);
}
