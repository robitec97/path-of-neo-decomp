// execinfo.h for Windows (port/host/os/win32/compat.h): backtraces through
// RtlCaptureStackBackTrace and DbgHelp (port/host/os/os.c).
#pragma once
int backtrace(void** frames, int n);
char** backtrace_symbols(void* const* frames, int n);   // one malloc'd block: free() the array
