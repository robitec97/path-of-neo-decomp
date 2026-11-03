// compat.h - POSIX on mingw-w64 for the host (Windows builds only).
//
// tools/build_port_cross.py force-includes this file (-include) into every host file
// built for Windows and puts this directory on the include path, so <execinfo.h>,
// <dlfcn.h> and <sys/statvfs.h> resolve to the shims next to it. Implementations:
// port/host/os/os.c. Build flags that go with it: -D_FILE_OFFSET_BITS=64 (64-bit
// off_t: the disc image is 5.7 GB) and -D_POSIX_THREAD_SAFE_FUNCTIONS (localtime_r).
#pragma once
#ifdef _WIN32

// wasm-rt.h (through game.h) includes <windows.h>: keep it small. Some Win32 macros
// (ERROR_SUCCESS, WAIT_OBJECT_0, MEM_COMMIT, S_OK, ...) are defined again by host files
// that mirror the Xbox's values (the same numbers): -Wno-macro-redefined.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN 1
#endif
#ifndef NOMINMAX
#define NOMINMAX 1
#endif
#include <windows.h>

#include <direct.h>
#include <fcntl.h>
#include <io.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

// mkdir takes no mode; there are no symbolic links.
#define mkdir(path, mode) _mkdir(path)
#define lstat stat

#ifndef EDQUOT
#define EDQUOT 10069   // (WSAEDQUOT; the CRT has no disk quota errno)
#endif

// Not inherited by child processes (the port starts none).
#ifndef O_CLOEXEC
#define O_CLOEXEC _O_NOINHERIT
#endif

// Positional reads and writes through the file's HANDLE (os.c). Every file is opened
// in binary mode (os.c sets the CRT's default mode at startup).
ssize_t pon_win_pread(int fd, void* buf, size_t n, long long off);
ssize_t pon_win_pwrite(int fd, const void* buf, size_t n, long long off);
#define pread pon_win_pread
#define pwrite pon_win_pwrite

// rename() replaces an existing file, as POSIX's does (the CRT's fails instead).
int pon_win_rename(const char* from, const char* to);
#define rename pon_win_rename

static inline int setenv(const char* name, const char* value, int overwrite) {
    if (!overwrite && getenv(name)) return 0;
    return _putenv_s(name, value) == 0 ? 0 : -1;
}
static inline int unsetenv(const char* name) { return _putenv_s(name, "") == 0 ? 0 : -1; }

#endif
