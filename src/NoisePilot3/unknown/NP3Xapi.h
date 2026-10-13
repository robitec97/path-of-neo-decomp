// NP3Xapi.h - the XAPI functions (statically linked XDK library, external) that
// NoisePilot3's thread, sleep and disk-file classes call. Declared locally;
// their addresses are in config/symbols.d (Sleeper.tsv, Thread.tsv,
// DiskManFile.tsv; Sleep in SX2Game.tsv). Signatures are the documented Win32
// ones; the argument counts match each body's `ret N`.
#pragma once
#include <xbox/xapi.h>

extern "C" {

typedef DWORD(__stdcall* LPTHREAD_START_ROUTINE)(void* parameter);

void __stdcall Sleep(DWORD milliseconds);                                          // 0x0017C0DD
HANDLE __stdcall CreateEventA(void* attributes, BOOL manualReset, BOOL initialState,
                              const char* name);                                   // 0x0017BFB4
BOOL __stdcall SetEvent(HANDLE event);                                             // 0x0017C015
BOOL __stdcall CloseHandle(HANDLE handle);                                         // 0x0017C83D
DWORD __stdcall WaitForSingleObject(HANDLE handle, DWORD milliseconds);            // 0x0017C0CB
HANDLE __stdcall CreateThread(void* attributes, DWORD stackSize, LPTHREAD_START_ROUTINE start,
                              void* parameter, DWORD flags, DWORD* threadId);      // 0x0017BF39
BOOL __stdcall SetThreadPriority(HANDLE thread, int priority);                     // 0x0017BC57
void __stdcall ExitThread(DWORD exitCode);                                         // 0x0017BDF8
DWORD __stdcall GetLastError(void);                                                // 0x0017C85B
HANDLE __stdcall CreateFileA(const char* name, DWORD access, DWORD shareMode, void* attributes,
                             DWORD creation, DWORD flags, HANDLE templateFile);    // 0x0017C92D
DWORD __stdcall SetFilePointer(HANDLE file, LONG distance, LONG* distanceHigh, DWORD method);  // 0x0017CCFF
DWORD __stdcall GetFileSize(HANDLE file, DWORD* sizeHigh);                         // 0x0017CF26
BOOL __stdcall ReadFile(HANDLE file, void* buffer, DWORD bytes, DWORD* bytesRead,
                        void* overlapped);                                         // 0x0017CAB8

}  // extern "C"

#define INVALID_HANDLE_VALUE ((HANDLE)-1)
