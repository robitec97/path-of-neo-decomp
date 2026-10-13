// SXAlloc.h - the engine's memory manager.
//
// File name and location are hypotheses: "SXAlloc" comes from the RTTI class
// SXAlloc_CriticalSection, defined next to these functions (0x0004648D-...).
// Function names are descriptive (the originals are unknown) unless noted.
#pragma once
#include <pon/pon.h>

#include "SX3Heap.h"

// The five global heaps (array at 0x002F2DC8, stride 0x48).
extern CSX3Heap g_heaps[5];

// RAII lock around the allocator's critical section. The destructor is
// inline: callers leave the critical section themselves.
class SXAlloc_CriticalSection {
public:
    SXAlloc_CriticalSection();                            // 0x0004650E
    virtual ~SXAlloc_CriticalSection();                   // inline, vftable 0x00283FD0
};

// Entry on the deferred-free queue (only the links are known).
struct SXPendingFree {
    u8 m_00[0x0C];
    SXPendingFree* prev;   // 0x0C
    SXPendingFree* next;   // 0x10
};
PON_OFFSET(SXPendingFree, prev, 0x0C);
PON_OFFSET(SXPendingFree, next, 0x10);

void* SXAlloc_Alloc(u32 size, const char* name, int a3, const char* file, int line);  // 0x00046AC8
void SXAlloc_Free(void* p, int a2);                                                    // 0x000468FE
void SXAlloc_46A1A(int heap);                                                          // 0x00046A1A
void* SXAlloc_HeapAlloc(u32 size);                                                     // 0x000466E9
void SXAlloc_InitHeap(int heap, int size, int count, int align);                       // 0x0004669F
int SXAlloc_ThreadSlot();
void SXAlloc_SetThreadHeap(int heap, u8 flag);                                         // 0x0004655D
s32 SXAlloc_GetThreadHeap();                                                           // 0x000465CF

// Set by CSX3Heap::setup() around the pool allocation: system allocations then
// use XPhysicalAlloc (contiguous memory) instead of malloc.
extern bool g_sxUsePhysicalAlloc;                                                      // 0x002F2D94

// Allocator callbacks in the platform interface (struct at 0x002EEC88, filled by
// 0x000A7D58 with SXAlloc_AllocNamed, SXAlloc_MemAlign, SXAlloc_Realloc and
// SXAlloc_FreeCallback). Owned by another module.
extern void* (*g_pfnAlloc)(u32 size, const char* name);
PON_REF(0x002EFB00, &g_pfnAlloc);
extern void* (*g_pfnMemAlign)(u32 align, u32 size, const char* name);
PON_REF(0x002EFB04, &g_pfnMemAlign);
extern void (*g_pfnFree)(void* p);
PON_REF(0x002EFB0C, &g_pfnFree);
void SXAlloc_FreeOnePending();
