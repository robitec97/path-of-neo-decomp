// DiskManRequestFront.cpp - CDiskManRequestFront (0x000F57EF-0x000F5966, between
// CDiskManFront's file and the WAD loader's, src/unknown/WadFile.cpp). See
// DiskManRequestFront.h.
//
// Bounds: CDiskManFront's .rdata ends with its vftable (up to 0x0029DE40); this
// file's .rdata is the CDiskManRequestFront vftable (0x0029DEA4) and its two
// messages (0x0029DEB8, 0x0029DEF8); WadFile.cpp's .rdata ("wad1_b.dfu", ...)
// follows. The code runs from the constructor (0x000F57EF, right after
// CDiskManFront::setup) to operator= (ends 0x000F5966); 0x000F5967 is the WAD
// file's first function.
#include "NoisePilot3/unknown/DiskManRequestFront.h"

#include <pon/crt.h>

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Heap.h"
#include "unknown/RimTrace.h"

extern "C" char* strcpy(char* dst, const char* src);   // CRT 0x001FA1D0 (config/symbols.d/DiskManFile.tsv)

// NoisePilot3 block helpers (cdecl, in the engine's code; names as in DiskManCache.cpp):
// allocate `size` bytes into *p; free *p (when set) and clear it.
void NP3_AllocBlock_000C7D32(void** p, u32 size);
PON_REF(0x000C7D32, &NP3_AllocBlock_000C7D32);
void NP3_FreeBlock_000E3A19(void** p, BOOL flag);
PON_REF(0x000E3A19, &NP3_FreeBlock_000E3A19);

// The longest file name, terminator included (CDiskManFrontFile and the courier
// packets keep names in 0x60-byte buffers).
#define DISKMAN_FILENAME_SIZE 0x60

// ---- test fixtures -----------------------------------------------------------------------
// A file name at 0x40000100 (the first pointer argument): "aaaa...", 8 characters
// (0x40000108 = 0), 0x5F characters (the longest that fits: strlen + 1 = 0x60) or
// 0x60 characters (too long).
// PON_FIXTURE name: poke=0x40000100:0x61616161 poke=0x40000104:0x61616161
// PON_FIXTURE name: poke=0x40000108:{0|0x61616161|0x61616161} poke=0x4000010C:0x61616161
// PON_FIXTURE name: poke=0x40000110:0x61616161 poke=0x40000114:0x61616161 poke=0x40000118:0x61616161
// PON_FIXTURE name: poke=0x4000011C:0x61616161 poke=0x40000120:0x61616161 poke=0x40000124:0x61616161
// PON_FIXTURE name: poke=0x40000128:0x61616161 poke=0x4000012C:0x61616161 poke=0x40000130:0x61616161
// PON_FIXTURE name: poke=0x40000134:0x61616161 poke=0x40000138:0x61616161 poke=0x4000013C:0x61616161
// PON_FIXTURE name: poke=0x40000140:0x61616161 poke=0x40000144:0x61616161 poke=0x40000148:0x61616161
// PON_FIXTURE name: poke=0x4000014C:0x61616161 poke=0x40000150:0x61616161 poke=0x40000154:0x61616161
// PON_FIXTURE name: poke=0x40000158:0x61616161 poke=0x4000015C:{0x00616161|0x61616161} poke=0x40000160:0

// CDiskManRequest's constructor, then flag bit 8 cleared (no other code here
// touches it) and the front-end fields zeroed.
// PON_TEST: conv=thiscall ret=ptr poke=0x4F000104:{0|0xFFFFFFFF|0x00000100}
PON_FUNC(0x000F57EF) CDiskManRequestFront::CDiskManRequestFront() {
    m_flags &= ~0x100u;
    m_state = STATE_NONE;
    m_filename = NULL;
    m_bytesRead = 0;
}

// The same request (CDiskManRequest::operator==, i.e. the same id) in the same
// state with the same byte count. The names are not compared: only "this one has
// none, the other one has one" makes the requests differ.
// PON_TEST: conv=thiscall args={0x40000100|0x4F000100} ret=int seeds=128 stub=0x000F439C:{1|1|1|0|2}
// PON_TEST: poke=0x4F000128:{1|2} poke=0x40000128:{1|1|2} poke=0x4F000130:{5|6} poke=0x40000130:{5|5|6}
// PON_TEST: poke=0x4F00012C:{0|0|0x40300000} poke=0x4000012C:{0|0x40300000}
PON_FUNC(0x000F5810) BOOL CDiskManRequestFront::operator==(const CDiskManRequestFront& other) {
    if (CDiskManRequest::operator==(other) == TRUE && m_state == other.m_state &&
        m_bytesRead == other.m_bytesRead && (m_filename != NULL || other.m_filename == NULL))
        return TRUE;
    return FALSE;
}

// Called out of line by CDiskManFront. The linker folded the identical
// sgVertexBuffer_Xbox vftable slot 2 into this body.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F584B) const char* CDiskManRequestFront::getFilename() {
    return m_filename;
}

// Frees the name, then CDiskManRequest's destructor (an EH frame guards it in the
// original).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F584F) CDiskManRequestFront::~CDiskManRequestFront() {
    NP3_FreeBlock_000E3A19((void**)&m_filename, TRUE);
}

// A heap copy of `name`; NULL only frees the old copy. A name of 0x60 bytes or more
// (terminator included) is refused with a message before the old copy is freed;
// when the NoisePilot3 heap cannot take the copy the old one is gone anyway.
// PON_TEST: conv=thiscall args={0|0x40000100|0x40000100|0x40000100} ret=int seeds=128 use=name
// PON_TEST: stub=0x000EF426:0 out=0x000EF426:1:{0|1|1} execute=0x001FA1D0
// PON_TEST: out=0x000C7D32:0:0x40300100
PON_FUNC(0x000F588F) BOOL CDiskManRequestFront::setFilename(const char* name) {
    if (name == NULL) {
        NP3_FreeBlock_000E3A19((void**)&m_filename, TRUE);
        return TRUE;
    }
    BOOL possible = FALSE;
    u32 size = strlen(name) + 1;
    if (size > DISKMAN_FILENAME_SIZE) {
        RimTrace("CDiskManRequestFront::setFilename():  Filename %s is too long!\n", name);
        return FALSE;
    }
    NP3_FreeBlock_000E3A19((void**)&m_filename, TRUE);
    CHeap::getIsAllocationPossible(size, &possible);
    if (!possible)
        return FALSE;
    NP3_AllocBlock_000C7D32((void**)&m_filename, size);
    strcpy(m_filename, name);
    return TRUE;
}

// The base part, the state, a fresh copy of the name (a failure is only
// reported), the byte count.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr stub=0x000F588F:{0|1}
PON_FUNC(0x000F5929) CDiskManRequestFront& CDiskManRequestFront::operator=(const CDiskManRequestFront& other) {
    if (this != &other) {
        CDiskManRequest::operator=(other);
        m_state = other.m_state;
        if (!setFilename(other.m_filename))
            RimTrace("CDiskManRequestFront::operator=():  Failed to copy filename!\n");
        m_bytesRead = other.m_bytesRead;
    }
    return *this;
}
