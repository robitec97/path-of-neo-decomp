// XBFile.h - the game's file layer on the Xbox (file name unknown; the code follows
// XBResource.cpp, 0x00156E91-0x00157863): files are either entries of the
// loaded wad (handles 0x7FEExxxx, WadFile.cpp) or one disc file at a time
// (a static record at 0x00311E2C).
//
// Names are descriptive (hypotheses); "Incbin" comes from its messages.
#pragma once
#include <pon/pon.h>

// Opens `name` (from the wad first when `inWad` and a wad is loaded). Returns
// the handle, or NULL. `unused` is never read.
void* XBFile_Open(const char* name, bool inWad, int unused, bool flag);              // 0x001570A5
// Reads `size` bytes into `buffer` (a new block named `allocName` when buffer is
// NULL); returns the buffer.
void* XBFile_Read(void* file, void* buffer, u32 size, const char* allocName, int allocArg);   // 0x0015715A
int XBFile_Seek(void* file, int offset);                                              // 0x0015723C
void XBFile_Close(void* file);                                                        // 0x00157266
// The size of a file (0 and a message when it does not exist).
u32 XBFile_GetSize(const char* name, bool inWad);                                     // 0x001572E0
