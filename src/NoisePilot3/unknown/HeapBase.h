// HeapBase.h - CHeapBase, the base class of NoisePilot3's (the audio engine's)
// heap-allocated classes (functions 0x000F0243-0x000F030E).
//
// Class name from RTTI (.?AVCHeapBase@@, vftable 0x0029B84C, one slot: the
// scalar deleting destructor 0x000F02F2) and the messages
// "CHeapBase::operator new():  Out of memory in Heap!" / "CHeapBase::operator
// delete():  Heap is corrupted!". The file name follows the class (Shiny's
// convention; the directory is unknown, see docs/findings/NP3ThreadDiskMan.md): the
// .rdata of this object (vftable, then its two strings) directly follows
// Heap.cpp's.
//
// Its class-level operator new/delete take memory from NoisePilot3's CHeap
// when that heap exists and is set up, else from the global operators.
#pragma once
#include <pon/pon.h>

class CHeapBase {
public:
    CHeapBase();             // 0x000F0243
    // 0x000F024C. Out of line for the derived classes' destructors; its own
    // scalar deleting destructor (0x000F02F2) has it inlined (HeapBase.cpp).
    virtual ~CHeapBase();

    // `noexcept`: MSVC tests the result for NULL before running a constructor.
    static void* operator new(unsigned int size) noexcept;     // 0x000F0253
    static void* operator new[](unsigned int size) noexcept;   // 0x000F02AD (tail call)
    static void operator delete(void* p);                      // 0x000F02B2
    static void operator delete[](void* p);                    // 0x000F02ED (tail call)
};
PON_SIZE(CHeapBase, 4);
