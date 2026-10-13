// xapi.h - the subset of XAPI (statically linked XDK library) used by reconstructed code.
// Addresses of the library functions are listed in config/symbols.tsv.
#pragma once
#include <xbox/xboxkrnl.h>

extern "C" {

DWORD __stdcall GetCurrentThreadId(void);
void* __stdcall XPhysicalAlloc(unsigned int size, unsigned int physicalAddress, unsigned int alignment,
                               DWORD protect);

#define PAGE_READWRITE 0x04

}  // extern "C"
