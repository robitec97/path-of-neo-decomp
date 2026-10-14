// XBFile.cpp - the Xbox file layer, 0x00156E91-0x00157863 (file name unknown; see XBFile.h).
//
// Placement (observed): starts after XBResource.cpp's destructor (0x00156E8C). Its
// .rdata runs from the float triple 0x002AC7CC through "File does not exist in
// wad: %s", the read/seek/size messages, "MATRIX_ASYNC_LOAD", the memory-load
// message and the two Incbin messages (to 0x002AC94B); MG_Display.cpp's
// vftables follow. BSS: the debug console 0x00311618-0x00311E2A, the disc file
// record 0x00311E2C, the async queue 0x003103A8-0x00311400 and its state
// 0x00311E44-0x00311E58, the path buffers 0x00311E60/0x00312260 and the Incbin
// state 0x00312660-0x0031266C.
#include "unknown/XBFile.h"

#include <pon/crt.h>
#include <xbox/xboxkrnl.h>

#include "unknown/RimTrace.h"
#include "unknown/StreamingHold.h"

extern "C" {
char* strcpy(char* dst, const char* src);                                  // 0x001FA1D0
int vsprintf(char* buffer, const char* format, __builtin_va_list args);    // 0x001FACF6
// XAPI (config/symbols.d).
void* __stdcall CreateFileA(const char* name, DWORD access, DWORD share, void* security, DWORD disposition,
                            DWORD flags, void* templateFile);
int __stdcall CloseHandle(void* handle);
int __stdcall ReadFile(void* handle, void* buffer, DWORD size, DWORD* read, void* overlapped);
DWORD __stdcall SetFilePointer(void* handle, s32 distance, s32* distanceHigh, DWORD method);
DWORD __stdcall GetFileSize(void* handle, DWORD* sizeHigh);
DWORD __stdcall GetLastError(void);
void __stdcall Sleep(DWORD ms);
void* __stdcall CreateEventA(void* security, int manualReset, int initialState, const char* name);
void* __stdcall CreateThread(void* security, u32 stackSize, u32(__stdcall* start)(void*), void* parameter,
                             DWORD flags, DWORD* threadId);
struct XMemoryStatus {
    DWORD length;
    DWORD memoryLoad;       // 0x04
    DWORD totalPhys;        // 0x08
    DWORD availPhys;        // 0x0C
    DWORD totalPageFile;    // 0x10
    DWORD availPageFile;    // 0x14
    DWORD totalVirtual;     // 0x18
    DWORD availVirtual;     // 0x1C
};
void __stdcall GlobalMemoryStatus(XMemoryStatus* status);
}

#define INVALID_HANDLE_VALUE ((void*)-1)
#define GENERIC_READ 0x80000000
#define FILE_SHARE_READ 1
#define OPEN_EXISTING 3
#define FILE_FLAG_SEQUENTIAL_SCAN 0x08000000
#define FILE_BEGIN 0
#define FILE_CURRENT 1
#define ERROR_ALREADY_EXISTS 0xB7
#define ASYNC_CHUNK 0x40000
#define WAD_HANDLE(p) (((u32)(p) & 0xFFFF0000) == 0x7FEE0000)

// ---- externals -------------------------------------------------------------------------
// The wad (WadFile.cpp) and the NoisePilot3 batch directory it is indexed by.
void* XBF_WadOpen_000F59C4(void* entry);
PON_REF(0x000F59C4, &XBF_WadOpen_000F59C4);
void XBF_WadClose_000F5A0F(void* handle);
PON_REF(0x000F5A0F, &XBF_WadClose_000F5A0F);
u32 XBF_WadLoadBlock_000F5BE9(void* handle, void** buffer, u32 size);
PON_REF(0x000F5BE9, &XBF_WadLoadBlock_000F5BE9);
u32 XBF_NP3Hash_000C9ABF(const char* name);
PON_REF(0x000C9ABF, &XBF_NP3Hash_000C9ABF);
// A wad directory entry: its uncompressed size is at +0xC.
struct XBFWadEntry {
    u32 hash;
    u32 storedSize;
    u32 offset;
    u32 size;
};
XBFWadEntry* XBF_NP3Find_000C9B2E(u32 hash);
PON_REF(0x000C9B2E, &XBF_NP3Find_000C9B2E);
extern void* g_xbfWadDirectory_0030B860;
PON_REF(0x0030B860, &g_xbfWadDirectory_0030B860);

void SX2Game_SuspendForMenu(s32 leave);                    // 0x000440FC (SX2Game.cpp)
PON_REF(0x000440FC, &SX2Game_SuspendForMenu);
// The platform allocator (platform interface +0xE78, SXAlloc_AllocNamed).
extern void* (*g_xbfPlatformAlloc_002EFB00)(u32 size, const char* name);
PON_REF(0x002EFB00, &g_xbfPlatformAlloc_002EFB00);
struct XBFDebugSettings {
    u8 m_000[0x32C];
    s32 m_32C;              // debug text on
    u8 m_330[4];
    s32 m_334;              // debug text off
};
extern XBFDebugSettings* g_xbfDebugSettings_002EF594;
PON_REF(0x002EF594, &g_xbfDebugSettings_002EF594);
// Drawing of the console's characters, compiled out (the folded empty function).
void XBDebug_DrawChar_00023ECD(const char* c, s32 x, s32 y);
PON_REF(0x00023ECD, &XBDebug_DrawChar_00023ECD);

// ---- data -------------------------------------------------------------------------------
PON_DATA(0x00311618) s16 g_xbDebugWidth;
PON_DATA(0x0031161A) s16 g_xbDebugHeight;
PON_DATA(0x0031161C) s16 g_xbDebugX;
PON_DATA(0x0031161E) s16 g_xbDebugY;
PON_DATA(0x00311620) u32 g_xbDebugLineCount;
PON_DATA(0x00311624) char g_xbDebugLines[0x20][0x40];
PON_DATA(0x00311E28) s16 g_xbDebugHomeX;
PON_DATA(0x00311E2A) s16 g_xbDebugHomeY;
PON_DATA(0x00311E2C) XBDiscFile g_xbDiscFile;
PON_DATA(0x00311E38) s32 g_xbDiscOpenAttempts;
PON_DATA(0x003103A8) XBAsyncRequest g_xbAsyncRequests[0x80];
PON_DATA(0x003113AC) RTL_CRITICAL_SECTION g_xbAsyncLock;
PON_DATA(0x00311400) s32 g_xbAsync_311400;
PON_DATA(0x00311E44) XBAsyncRequest* g_xbAsyncHead;
PON_DATA(0x00311E48) XBAsyncRequest* g_xbAsyncTail;
PON_DATA(0x00311E4C) void* g_xbAsyncEvent;
PON_DATA(0x00311E50) void* g_xbAsyncThread;
PON_DATA(0x00311E54) DWORD g_xbAsyncThreadId;
PON_DATA(0x00311E58) u8 g_xbAsyncStop;
PON_DATA(0x00311E60) char g_xbPath[0x400];
PON_DATA(0x00312260) char g_xbPathNP3[0x400];
PON_DATA(0x00312660) u8 g_xbReadCheck;          // report every read's position
PON_DATA(0x00312661) u8 g_xbReadFail;           // fail the next 20 reads (a test hook)
PON_DATA(0x00312664) u32 g_xbIncbinSize;
PON_DATA(0x00312668) s32 g_xbIncbinState;
PON_DATA(0x0031266C) void* g_xbIncbinFile;

// =====================================================================================
// Debug console (drawing compiled out)
// =====================================================================================
// PON_TEST: conv=cdecl ret=void poke=0x00311E28:{0x00030002|0xFFFF0000}
PON_FUNC(0x00156E91) void XBDebug_Home() {
    g_xbDebugLineCount = 0;
    g_xbDebugX = g_xbDebugHomeX;
    g_xbDebugY = g_xbDebugHomeY;
}

// Advances the cursor over the text (wrapping at the width, back home at the height).
// PON_TEST: conv=cdecl args=str:ab\ncdefg|x|\n\n\nabc|abcdefghij ret=void
// PON_TEST: poke=0x00311618:{0x00030004|0x00020003|0x00640050} poke=0x0031161C:{0x00010002|0|0x00020001}
// PON_TEST: poke=0x00311E28:{0x00010001|0} execute=0x00156E91
PON_FUNC(0x00156EB1) void XBDebug_PrintLine(const char* text) {
    s32 width = g_xbDebugWidth;
    s32 height = g_xbDebugHeight;
    s32 y = g_xbDebugY;
    s32 x = g_xbDebugX;
    char c;
    while ((c = *text) != 0) {
        text++;
        if (c != '\n') {
            XBDebug_DrawChar_00023ECD(&c, x, y);
            x++;
            if (x != width) continue;
        }
        x = g_xbDebugHomeX;
        y++;
        if (y == height) {
            y = g_xbDebugHomeY;
            XBDebug_Home();
        }
    }
    g_xbDebugX = (s16)x;
    g_xbDebugY = (s16)y;
}

// Formats into a local buffer and drops it (the line queue is compiled out).
// PON_TEST: conv=cdecl args=str:%d,int ret=void poke=0x00311620:{0|0x1F|0x20} poke=0x002EF594:0x40000000
// PON_TEST: poke=0x4000032C:{0|1|1} poke=0x40000334:{0|0|1}
PON_FUNC(0x00156F2E) void XBDebug_Printf(const char* format, ...) {
    char buffer[0x100];
    if (g_xbDebugLineCount < 0x20 && g_xbfDebugSettings_002EF594->m_32C != 0 &&
        g_xbfDebugSettings_002EF594->m_334 == 0) {
        __builtin_va_list args;
        __builtin_va_start(args, format);
        vsprintf(buffer, format, args);
    }
}

// PON_TEST: conv=cdecl ret=void poke=0x00311620:{0|1|3}
PON_FUNC(0x00156F6F) void XBDebug_Flush() {
    for (u32 i = 0; i < g_xbDebugLineCount; i++) XBDebug_PrintLine(g_xbDebugLines[i]);
    g_xbDebugLineCount = 0;
}

// =====================================================================================
// Paths and files
// =====================================================================================
// Names with a drive are copied; others get "D:\" with '/' turned into '\'
// (a doubled '/' gives one).
// PON_TEST: conv=cdecl args=str:a/b//c.txt|C:\\x|levels/x/|/a|,ptr ret=ptr
PON_FUNC(0x00156F9D) char* XBFile_FullPath(const char* name, char* out) {
    if (name[1] == ':') {
        strcpy(out, name);
        return out;
    }
    strcpy(out, "D:\\");
    char* d = out + 3;
    const char* s = name;
    if (*s != 0) {
        do {
            char c = *s;
            if (c == '/') {
                *d = '\\';
                if (s[1] == '/') s++;
            } else {
                *d = c;
            }
            d++;
            s++;
        } while (*s != 0);
    }
    *d = 0;
    return out;
}

// PON_TEST: conv=cdecl args=ptr ret=ptr
PON_FUNC(0x00156FFD) char* XBFile_FullPathStatic(const char* name) {
    return XBFile_FullPath(name, g_xbPath);
}

// PON_TEST: conv=cdecl args=ptr ret=ptr
PON_FUNC(0x0015700E) char* XBFile_FullPathStatic2(const char* name) {
    return XBFile_FullPathStatic(name);
}

// PON_TEST: conv=cdecl args=ptr ret=ptr
PON_FUNC(0x00157013) char* XBFile_FullPathNP3(const char* name) {
    return XBFile_FullPath(name, g_xbPathNP3);
}

// PON_TEST: conv=cdecl args=ptr,ptr,{0|1|0x100|0} ret=ptr stub=0x0017C92D:{-1|-1|-1|-1|-1|-1|-1|-1|-1|-1|7}
// PON_TEST: poke=0x00311E2C:{0|5}
PON_FUNC(0x00157024) void* XBFile_OpenDisc(const char* name, const char* mode, u8 mayFail) {
    char path[0x400];
    XBFile_FullPath(name, path);
    g_xbDiscOpenAttempts = 0;
    void* handle;
    while ((handle = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN,
                                 NULL)) == INVALID_HANDLE_VALUE) {
        if (mayFail) return NULL;
        if (g_xbDiscOpenAttempts++ > 10) StreamingHold_On();
    }
    StreamingHold_Off();
    g_xbDiscFile.handle = handle;
    g_xbDiscFile.flag = 0;
    return &g_xbDiscFile;
}

// The attempt counter is set to 0 just before the only CreateFileA call and
// read right after it, so the hold call is dead: dead=0x00157135-0x0015713A.
// PON_TEST: conv=cdecl args=ptr,{0|1|0x100},int,{0|1|0x101} ret=ptr stub=0x0017C92D:{-1|7}
// PON_TEST: poke=0x0030B860:{0|0x40000000} stub=0x000C9B2E:{0|0x40100000} dead=0x00157135-0x0015713A
PON_FUNC(0x001570A5) void* XBFile_Open(const char* name, u32 inWad, int unused, u8 flag) {
    char path[0x400];
    if ((u8)inWad && g_xbfWadDirectory_0030B860 != NULL) {
        XBFWadEntry* entry = XBF_NP3Find_000C9B2E(XBF_NP3Hash_000C9ABF(name));
        if (entry != NULL) return XBF_WadOpen_000F59C4(entry);
        RimTrace("File does not exist in wad: %s\n", name);
    }
    XBFile_FullPath(name, path);
    g_xbDiscOpenAttempts = 0;
    void* handle =
        CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (handle == INVALID_HANDLE_VALUE) return NULL;
    if (g_xbDiscOpenAttempts++ > 10) StreamingHold_On();
    StreamingHold_Off();
    g_xbDiscFile.flag = flag;
    g_xbDiscFile.handle = handle;
    return &g_xbDiscFile;
}

// Wad handles load the block; disc reads retry (holding the game in the menu
// state from the 10th try; the test hook 0x00312661 fails 20 tries) and report
// a short read or, with 0x00312660, every read.
// PON_TEST: conv=cdecl args={0x7FEE0003|0x40000100|0x40000100},{0|0x40200100},{0|0x40|0x100},ptr,int ret=ptr
// PON_TEST: stub=0x000F5BE9:{0|0x40|0x100} poke=0x40000100:5 stub=0x0017CAB8:{0|1|1|1|1}
// PON_TEST: out=0x0017CAB8:3:{0x40|0x40|0x100|0} poke=0x00312660:{0|0x100|1|0x101|0}
PON_FUNC(0x0015715A) void* XBFile_Read(void* file, void* buffer, u32 size, const char* allocName, int allocArg) {
    if (WAD_HANDLE(file)) {
        if (XBF_WadLoadBlock_000F5BE9(file, &buffer, size) != size) RimTrace("Read size different from specified\n");
        return buffer;
    }
    if (buffer == NULL) buffer = g_xbfPlatformAlloc_002EFB00(size, allocName);
    DWORD read;
    int tries = 0;
    int ok;
    do {
        tries++;
        if (tries == 10) SX2Game_SuspendForMenu(0);
        ok = ReadFile(*(void**)file, buffer, size, &read, NULL);
        if (g_xbReadFail) {
            ok = 0;
            if (tries <= 20) continue;
            g_xbReadFail = 0;
        }
    } while (!ok);
    if (tries >= 10) SX2Game_SuspendForMenu(1);
    if (g_xbReadCheck || read != size) {
        DWORD position = SetFilePointer(*(void**)file, 0, NULL, FILE_CURRENT);
        DWORD high = 0;
        RimTrace("Read size different from specified. FileCursor: %d, FileSize: %d\n", position,
                 GetFileSize(*(void**)file, &high));
    }
    return buffer;
}

// From the start; also for wad handles (dereferenced like a disc record).
// PON_TEST: conv=cdecl args=ptr,int ret=int stub=0x0017CCFF:{-1|0|0x40}
PON_FUNC(0x0015723C) int XBFile_Seek(void* file, int offset) {
    int position = SetFilePointer(*(void**)file, offset, NULL, FILE_BEGIN);
    if (position == -1) RimTrace("SeekFile: Illegal seek\n");
    return position;
}

// PON_TEST: conv=cdecl args={0x7FEE0002|0x40000100} ret=void poke=0x00311E2C:5
PON_FUNC(0x00157266) void XBFile_Close(void* file) {
    if (WAD_HANDLE(file)) {
        XBF_WadClose_000F5A0F(file);
        return;
    }
    CloseHandle(*(void**)file);
    g_xbDiscFile.handle = NULL;
}

// PON_TEST: conv=cdecl args=ptr,{0|1|0x100} ret=bool poke=0x0030B860:{0|0x40000000}
// PON_TEST: stub=0x000C9B2E:{0|0x40100000} stub=0x00157024:{0|0x7FEE0001|0x40200100}
PON_FUNC(0x00157291) bool XBFile_Exists(const char* name, u8 inWad) {
    if (inWad && g_xbfWadDirectory_0030B860 != NULL && XBF_NP3Find_000C9B2E(XBF_NP3Hash_000C9ABF(name)) != NULL)
        return true;
    void* file = XBFile_OpenDisc(XBFile_FullPathStatic(name), "rb", 1);
    if (file != NULL) {
        XBFile_Close(file);
        return true;
    }
    return false;
}

// PON_TEST: conv=cdecl args=ptr,{0|1|0x100} ret=int poke=0x0030B860:{0|0x40000000}
// PON_TEST: stub=0x000C9B2E:{0|0x40100000} poke=0x4010000C:0x1234 stub=0x00157024:{0|0x40200100}
PON_FUNC(0x001572E0) u32 XBFile_GetSize(const char* name, u32 inWad) {
    char path[0x400];
    if ((u8)inWad && g_xbfWadDirectory_0030B860 != NULL) {
        XBFWadEntry* entry = XBF_NP3Find_000C9B2E(XBF_NP3Hash_000C9ABF(name));
        if (entry != NULL) return entry->size;
        RimTrace("GetFileSize Error: file not found in wad: %s\n", name);
    }
    XBFile_FullPath(name, path);
    void* file = XBFile_OpenDisc(path, "rb", 0);
    if (file == NULL) {
        RimTrace("The file does not exist: %s\n", name);
        return 0;
    }
    u32 size = GetFileSize(*(void**)file, NULL);
    XBFile_Close(file);
    return size;
}

// =====================================================================================
// "MATRIX_ASYNC_LOAD": the reader thread
// =====================================================================================
// Takes queued requests in order and reads them in 256 KB chunks; a request is
// unlinked when it has nothing left to read or a chunk comes back short.
// The "previous request" link starts NULL ([ebp-8] at 0x001573B6) and is only
// ever set to NULL (0x001573F4, 0x001574E7) outside the two branches that need
// it non-NULL, so those branches are dead: requests are always taken from the
// head. (Had they run, they would set "previous" to the unlinked request.)
// dead=0x001573FB-0x00157406 dead=0x001574EC-0x001574F7
// PON_FIXTURE async: poke=0x00311E44:{0|0x4D000000|0x4D000000|0x4D000000} poke=0x4D000000:5
// PON_FIXTURE async: poke=0x4D000004:{0|0x40000} poke=0x4D000008:{0x100|0x80000|0x100000}
// PON_FIXTURE async: poke=0x4D000014:0x4C000000 poke=0x4D000018:{0|0x40000|0x80000|0x100}
// PON_FIXTURE async: poke=0x4D00001C:{0|0x4D000100} poke=0x4D000100:6 poke=0x4D000104:0
// PON_FIXTURE async: poke=0x4D000108:{0x40000|0x200} poke=0x4D000114:0x4C100000
// PON_FIXTURE async: poke=0x4D000118:{0|0x40000} poke=0x4D00011C:{0|0x4D000200} poke=0x4D000200:7
// PON_FIXTURE async: poke=0x4D000208:0x40000 poke=0x4D000218:{0x40000|0} poke=0x4D00021C:0
// PON_TEST: conv=stdcall args=ptr ret=int use=async poke=0x00311E58:{0|0|0|1}
// PON_TEST: out=0x0017C0DD:*0x00311E58:1 stub=0x0017CAB8:{0|0|0|0|0|0|0|0|0|0|1}
// PON_TEST: out=0x0017CAB8:3:{0x40000|0x40000|0x100|0x20} dead=0x001573FB-0x00157406 dead=0x001574EC-0x001574F7
PON_FUNC(0x00157372) u32 __stdcall XBFile_AsyncThread(void* parameter) {
    while (!g_xbAsyncStop) {
        RtlEnterCriticalSection(&g_xbAsyncLock);
        XBAsyncRequest* cur = g_xbAsyncHead;
        if (cur == NULL) {
            RtlLeaveCriticalSection(&g_xbAsyncLock);
            Sleep(30);
            continue;
        }
        XBAsyncRequest* next = cur->next;
        XBAsyncRequest* prev = NULL;
        XBAsyncRequest local = *cur;
        RtlLeaveCriticalSection(&g_xbAsyncLock);
        do {
            if (local.remaining == 0) {
                RtlEnterCriticalSection(&g_xbAsyncLock);
                cur->handle = INVALID_HANDLE_VALUE;
                if (prev == NULL) {
                    g_xbAsyncHead = next;
                    prev = NULL;
                } else {
                    XBAsyncRequest* p = prev;
                    prev = cur;
                    p->next = next;
                }
                cur = next;
                if (next != NULL) {
                    XBAsyncRequest* req = next;
                    next = req->next;
                    local = *req;
                }
            } else {
                SetFilePointer(local.handle, local.position, NULL, FILE_BEGIN);
                DWORD read;
                int tries = 0;
                if (local.position + ASYNC_CHUNK > local.end) {
                    u32 size = local.end - local.position;
                    do {
                        tries++;
                        if (tries == 10) SX2Game_SuspendForMenu(0);
                    } while (!ReadFile(local.handle, local.buffer, size, &read, NULL));
                } else {
                    do {
                        tries++;
                        if (tries == 10) SX2Game_SuspendForMenu(0);
                    } while (!ReadFile(local.handle, local.buffer, ASYNC_CHUNK, &read, NULL));
                }
                if (tries >= 10) SX2Game_SuspendForMenu(1);
                RtlEnterCriticalSection(&g_xbAsyncLock);
                u32 remaining = cur->remaining;
                if (remaining > 0) {
                    cur->buffer += read;
                    cur->remaining = remaining - read;
                    cur->position = SetFilePointer(local.handle, 0, NULL, FILE_CURRENT);
                }
                if (read < ASYNC_CHUNK) {
                    if (cur->remaining == 0) cur->handle = INVALID_HANDLE_VALUE;
                    if (prev == NULL) {
                        cur = next;
                        g_xbAsyncHead = cur;
                        prev = NULL;
                    } else {
                        XBAsyncRequest* p = prev;
                        prev = cur;
                        p->next = next;
                        cur = next;
                    }
                }
                if (cur != NULL) {
                    next = cur->next;
                    local = *cur;
                }
            }
            RtlLeaveCriticalSection(&g_xbAsyncLock);
        } while (cur != NULL);
    }
    return 0;
}

// Creates the event and the reader thread and clears the request table.
// PON_TEST: conv=cdecl ret=bool stub=0x0017BFB4:{0|7|7|7} stub=0x0017C85B:{0xB7|0|0} stub=0x0017BF39:{0|9|9}
PON_FUNC(0x00157536) bool XBFile_StartAsyncLoad() {
    RtlInitializeCriticalSection(&g_xbAsyncLock);
    g_xbAsyncEvent = CreateEventA(NULL, 0, 0, "MATRIX_ASYNC_LOAD");
    if (g_xbAsyncEvent == NULL || GetLastError() == ERROR_ALREADY_EXISTS) return false;
    g_xbAsyncThread = CreateThread(NULL, 0, XBFile_AsyncThread, NULL, 0, &g_xbAsyncThreadId);
    if (g_xbAsyncThread == NULL) return false;
    for (u32 i = 0; i < 0x80; i++) {
        g_xbAsyncRequests[i].handle = INVALID_HANDLE_VALUE;
        g_xbAsyncRequests[i].next = NULL;
    }
    g_xbAsync_311400 = -1;
    g_xbAsyncHead = NULL;
    g_xbAsyncTail = NULL;
    return true;
}

// The memory report again, with the memory load (percent) at the end.
// PON_TEST: conv=cdecl ret=void out=0x0017E422:0@4:{50|0x80000001} out=0x0017E422:0@8:{0x4000000|0x80000000}
// PON_TEST: out=0x0017E422:0@12:{0x123456|0x89876543} out=0x0017E422:0@16:{0|0x80000001}
// PON_TEST: out=0x0017E422:0@20:{7|0xFFF00000} out=0x0017E422:0@24:{0x8000000|0x80000000}
// PON_TEST: out=0x0017E422:0@28:{1|0x40000000|0xC0000000}
PON_FUNC(0x001575B6) void XBFile_PrintMemoryStatus() {
    XMemoryStatus status;
    GlobalMemoryStatus(&status);
    const f32 toMB = 1.0f / 1048576.0f;
    RimTrace("%2.3f total MB of virtual memory.\n", (double)((x87)status.totalVirtual * toMB));
    RimTrace("%2.3f  free MB of virtual memory.\n", (double)((x87)status.availVirtual * toMB));
    RimTrace("%2.3f total MB of physical memory.\n", (double)((x87)status.totalPhys * toMB));
    RimTrace("%2.3f  free MB of physical memory.\n", (double)((x87)status.availPhys * toMB));
    RimTrace("%2.3f total MB of paging file.\n", (double)((x87)status.totalPageFile * toMB));
    RimTrace("%2.3f  free MB of paging file.\n", (double)((x87)status.availPageFile * toMB));
    RimTrace("%2.3f  percent of memory is in use.\n", (double)(x87)status.memoryLoad);
}

// Loads a whole file into a new block named after the last 15 characters of its
// name. With `split`, a disc file is read in two calls (state 0x00312668). An
// unknown split state returns the uninitialised result, which shares the
// stack slot of `inWad`: the argument word is returned.
// PON_TEST: conv=cdecl args=str:levels\\b1.lvl_3|levels\\city\\b2.lvl_3|x.y,{0|1|0x101},{0|1} ret=ptr
// PON_TEST: deref=0x0015715A:3:4
// PON_TEST: poke=0x0030B860:{0|0x40000000} poke=0x00312668:{0|1|2} stub=0x001570A5:{0|0x7FEE0001|0x40200100}
// PON_TEST: stub=0x0015715A:{0|0x48000000} stub=0x001572E0:{0|0x100}
PON_FUNC(0x001576CD) void* XBFile_Incbin(const char* name, u32 inWad, u8 split) {
    char tag[16];
    int length = strlen(name);
    int count = 15;
    if (length < count) count = length;
    int i = 0;
    for (; i < count; i++) tag[i] = name[length - count + i];
    tag[i] = 0;
    if ((u8)inWad && g_xbfWadDirectory_0030B860 != NULL) {
        u32 size = XBFile_GetSize(name, inWad);
        g_xbIncbinFile = XBFile_Open(name, inWad, 1, 0);
        if (g_xbIncbinFile == NULL) {
            RimTrace("Incbin() from wadfile failed: %s\n", name);
            return NULL;
        }
        void* data = XBFile_Read(g_xbIncbinFile, NULL, size, tag, 0);
        XBFile_Close(g_xbIncbinFile);
        RimTrace("Incbin from wadfile: %s\n", name);
        return data;
    }
    char path[0x400];
    XBFile_FullPath(name, path);
    if (split) {
        switch (g_xbIncbinState) {
        case 0: {
            g_xbIncbinSize = XBFile_GetSize(name, inWad);
            g_xbIncbinFile = XBFile_Open(name, inWad, 1, 1);
            void* data = XBFile_Read(g_xbIncbinFile, NULL, g_xbIncbinSize, tag, 1);
            g_xbIncbinState = 1;
            return data;
        }
        case 1: {
            void* data = XBFile_Read(g_xbIncbinFile, NULL, g_xbIncbinSize, tag, 1);
            if (data != NULL) {
                XBFile_Close(g_xbIncbinFile);
                g_xbIncbinState = 0;
            }
            return data;
        }
        default:
            return (void*)inWad;
        }
    }
    u32 size = XBFile_GetSize(name, inWad);
    if (size == 0) return NULL;
    g_xbIncbinFile = XBFile_Open(name, inWad, 1, 0);
    void* data = XBFile_Read(g_xbIncbinFile, NULL, size, tag, 0);
    XBFile_Close(g_xbIncbinFile);
    return data;
}
