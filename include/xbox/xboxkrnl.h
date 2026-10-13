// xboxkrnl.h - the subset of the Xbox kernel API used by reconstructed code.
// Declarations follow the kernel's NT-style API; linkage goes through the
// original kernel thunk table (see config/kernel_signatures.tsv).
#pragma once
#include <pon/pon.h>

extern "C" {

typedef long NTSTATUS;
typedef void* HANDLE;
typedef unsigned long ULONG;
typedef long LONG;
typedef unsigned char BOOLEAN;

struct LIST_ENTRY {
    LIST_ENTRY* Flink;
    LIST_ENTRY* Blink;
};

struct DISPATCHER_HEADER {
    u8 Type;
    u8 Absolute;
    u8 Size;
    u8 Inserted;
    LONG SignalState;
    LIST_ENTRY WaitListHead;
};
PON_SIZE(DISPATCHER_HEADER, 0x10);

struct RTL_CRITICAL_SECTION {
    DISPATCHER_HEADER Synchronization;
    LONG LockCount;
    LONG RecursionCount;
    HANDLE OwningThread;
};
PON_SIZE(RTL_CRITICAL_SECTION, 0x1C);

__declspec(dllimport) void __stdcall RtlInitializeCriticalSection(RTL_CRITICAL_SECTION* CriticalSection);
__declspec(dllimport) void __stdcall RtlEnterCriticalSection(RTL_CRITICAL_SECTION* CriticalSection);
__declspec(dllimport) void __stdcall RtlLeaveCriticalSection(RTL_CRITICAL_SECTION* CriticalSection);

}  // extern "C"
