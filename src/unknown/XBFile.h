// XBFile.h - the game's file layer on the Xbox (file name unknown; 0x00156E91-0x00157863,
// after XBResource.cpp): files are either entries of the loaded wad (handles
// 0x7FEExxxx, WadFile.cpp) or one disc file at a time (a static record at
// 0x00311E2C); paths without a drive get "D:\" and '/' becomes '\'. The unit
// also holds a debug text console (compiled-out drawing), the second memory
// report, "Incbin" (load a whole file) and the "MATRIX_ASYNC_LOAD" reader thread.
//
// Names are descriptive (hypotheses); "Incbin" and "SeekFile" come from messages.
#pragma once
#include <pon/pon.h>

// The disc file record (0x00311E2C).
struct XBDiscFile {
    void* handle;           // 0x00: CreateFileA handle, 0 after closing
    u8 flag;                // 0x04: the open's last argument (not read here)
};

// One queued asynchronous read (0x20 bytes, 0x80 of them at 0x003103A8).
struct XBAsyncRequest {
    void* handle;           // 0x00: file, -1 = free / done
    u32 position;           // 0x04: file position after the last chunk
    u32 end;                // 0x08: end offset of the read
    u32 m_0C;
    u32 m_10;
    u8* buffer;             // 0x14: destination, advanced by each chunk
    u32 remaining;          // 0x18: bytes still to read
    XBAsyncRequest* next;   // 0x1C: queue link
};
PON_SIZE(XBAsyncRequest, 0x20);

void XBDebug_Home();                                                       // 0x00156E91
void XBDebug_PrintLine(const char* text);                                  // 0x00156EB1
void XBDebug_Printf(const char* format, ...);                              // 0x00156F2E
void XBDebug_Flush();                                                      // 0x00156F6F
char* XBFile_FullPath(const char* name, char* out);                        // 0x00156F9D
char* XBFile_FullPathStatic(const char* name);                             // 0x00156FFD (0x00311E60)
char* XBFile_FullPathStatic2(const char* name);                            // 0x0015700E (jmp to it)
char* XBFile_FullPathNP3(const char* name);                                // 0x00157013 (0x00312260)
// Opens a disc file; retries for ever unless `mayFail` (then NULL). `mode` is not read.
void* XBFile_OpenDisc(const char* name, const char* mode, u8 mayFail);     // 0x00157024
// Opens `name` (from the wad first when `inWad` and a wad is loaded). Returns
// the handle, or NULL. `unused` is never read; `flag` is stored in the record.
void* XBFile_Open(const char* name, u32 inWad, int unused, u8 flag);       // 0x001570A5
// Reads `size` bytes into `buffer` (a new block named `allocName` when buffer is
// NULL); returns the buffer. `allocArg` is not read.
void* XBFile_Read(void* file, void* buffer, u32 size, const char* allocName, int allocArg);   // 0x0015715A
int XBFile_Seek(void* file, int offset);                                   // 0x0015723C
void XBFile_Close(void* file);                                             // 0x00157266
bool XBFile_Exists(const char* name, u8 inWad);                            // 0x00157291
// The size of a file (0 and a message when it does not exist).
u32 XBFile_GetSize(const char* name, u32 inWad);                           // 0x001572E0
u32 __stdcall XBFile_AsyncThread(void* parameter);                         // 0x00157372
bool XBFile_StartAsyncLoad();                                              // 0x00157536
void XBFile_PrintMemoryStatus();                                           // 0x001575B6
void* XBFile_Incbin(const char* name, u32 inWad, u8 split);                // 0x001576CD
