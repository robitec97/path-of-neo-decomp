// StripperAlloc.h - how the SG\Stripper library allocates and frees memory.
//
// observed: every allocation of the library goes to the game's tracked
// operator new(size, file, line) (SXAlloc.cpp, 0x00046D5B) with the path of
// the library's source file and a line number; arrays of plain data have no
// element-count prefix (size = count * element size, no overflow check).
// observed: every free tests the pointer, calls operator delete (0x0004697B)
// and clears the pointer ("delete and clear"); where the compiler knew the
// pointer was set the test is gone.
#pragma once
#include <pon/pon.h>

// Declared non-throwing on purpose: MSVC 7.1 tests the result of `new` for
// NULL before it runs a constructor, and clang does that only for a
// non-throwing allocation function. (SXAlloc.cpp defines it; the MSVC mangled
// name does not include the exception specification.)
void* operator new(unsigned int size, const char* file, int line) throw();

// `new T[count]` of the original, for plain data. The original's __FILE__ is
// passed explicitly (string literals are compared by content).
template <class T>
inline T* StripperNewArray(u32 count, const char* file, int line) {
    return (T*)operator new(count * sizeof(T), file, line);
}

// Frees a block (or object) when the pointer is set, then clears the pointer.
template <class T>
inline void StripperDelete(T*& p) {
    if (p)
        delete p;
    p = NULL;
}
