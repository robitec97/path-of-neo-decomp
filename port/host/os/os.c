// os.c - platform differences (os/os.h) and, on Windows, the POSIX functions mingw-w64
// lacks (declared by the shims in os/win32/, force-included by tools/build_port_cross.py).
#include "os.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#include <io.h>
#endif

const char* pon_os_name(void) {
#if defined(__APPLE__)
    return "macOS";
#elif defined(_WIN32)
    return "Windows";
#elif defined(__linux__)
    return "Linux";
#else
    return "unknown OS";
#endif
}

const char* pon_os_arch(void) {
#if defined(__aarch64__) || defined(_M_ARM64)
    return "arm64";
#elif defined(__x86_64__) || defined(_M_X64)
    return "x86_64";
#else
    return "unknown CPU";
#endif
}

static const char* home_dir(void) {
    const char* h = getenv("HOME");
#ifdef _WIN32
    if (!h || !*h) h = getenv("USERPROFILE");
#endif
    return h && *h ? h : ".";
}

void pon_os_default_data_dir(char* out, size_t n) {
#if defined(__APPLE__)
    snprintf(out, n, "%s/Library/Application Support/PathOfNeo", home_dir());
#elif defined(_WIN32)
    const char* appdata = getenv("APPDATA");
    if (appdata && *appdata) snprintf(out, n, "%s\\PathOfNeo", appdata);
    else snprintf(out, n, "%s\\AppData\\Roaming\\PathOfNeo", home_dir());
#else
    const char* xdg = getenv("XDG_DATA_HOME");   // XDG Base Directory: absolute paths only
    if (xdg && xdg[0] == '/') snprintf(out, n, "%s/PathOfNeo", xdg);
    else snprintf(out, n, "%s/.local/share/PathOfNeo", home_dir());
#endif
}

void pon_os_default_iso(const char* data_dir, char* out, size_t n) {
#if defined(__APPLE__)
    (void)data_dir;
    snprintf(out, n, "%s/tools/pon-xbox/pon.iso", home_dir());
#else
    snprintf(out, n, "%s/pon.iso", data_dir);
#endif
}

static int mkdir_one(const char* path) {
#ifdef _WIN32
    return _mkdir(path);
#else
    return mkdir(path, 0755);
#endif
}

static bool is_dir(const char* path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

int pon_os_mkdirs(const char* path) {
    char buf[1024];
    size_t len = strlen(path);
    if (!len || len >= sizeof buf) return -1;
    memcpy(buf, path, len + 1);
    for (size_t i = 1; i <= len; i++) {
        bool sep = buf[i] == '/' || buf[i] == 0;
#ifdef _WIN32
        sep = sep || buf[i] == '\\';
        if (i == 2 && buf[1] == ':') continue;   // "C:\"
#endif
        if (!sep) continue;
        char c = buf[i];
        buf[i] = 0;
        if (!is_dir(buf) && mkdir_one(buf) != 0 && errno != EEXIST) return -1;
        buf[i] = c;
    }
    return is_dir(path) ? 0 : -1;
}

// ---- Windows: POSIX functions mingw-w64 does not have ---------------------------------------
#ifdef _WIN32
#include "runtime.h"
#include "win32/dlfcn.h"
#include "win32/execinfo.h"
#include "win32/sys/statvfs.h"

// Every file the CRT opens is binary, as on POSIX (no CRLF translation, no ^Z end):
// open() and fopen() without 'b' included.
__attribute__((constructor)) static void binary_mode(void) { _set_fmode(_O_BINARY); }

// Guest memory faults become wasm traps (pon_trap_handler, core.c), as the signal handler
// does on macOS and Linux. wasm2c's own Windows handler (built out with
// WASM_RT_SKIP_SIGNAL_RECOVERY) traps on every access violation in the process, also
// those a driver or Windows handles itself; this one only on addresses in the guest
// memory reservation (4 GB + the 4 GB guard region).
static LONG CALLBACK guest_fault(PEXCEPTION_POINTERS info) {
    const EXCEPTION_RECORD* r = info->ExceptionRecord;
    if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters >= 2 && pon_mem) {
        uintptr_t a = (uintptr_t)r->ExceptionInformation[1], lo = (uintptr_t)pon_mem;
        if (a >= lo && a - lo < 0x200000000ull) wasm_rt_trap(WASM_RT_TRAP_OOB);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
__attribute__((constructor)) static void guest_fault_init(void) { AddVectoredExceptionHandler(1, guest_fault); }

static ssize_t rw_at(int fd, void* buf, size_t n, long long off, bool write) {
    HANDLE h = (HANDLE)_get_osfhandle(fd);
    if (h == INVALID_HANDLE_VALUE) {
        errno = EBADF;
        return -1;
    }
    if (off < 0) {
        errno = EINVAL;
        return -1;
    }
    // Positional I/O on a synchronous handle: the offset in the OVERLAPPED structure.
    OVERLAPPED ov;
    memset(&ov, 0, sizeof ov);
    ov.Offset = (DWORD)(unsigned long long)off;
    ov.OffsetHigh = (DWORD)((unsigned long long)off >> 32);
    DWORD done = 0, want = n > 0x40000000u ? 0x40000000u : (DWORD)n;
    BOOL ok = write ? WriteFile(h, buf, want, &done, &ov) : ReadFile(h, buf, want, &done, &ov);
    if (!ok) {
        DWORD e = GetLastError();
        if (!write && e == ERROR_HANDLE_EOF) return 0;
        errno = e == ERROR_DISK_FULL ? ENOSPC : e == ERROR_ACCESS_DENIED ? EACCES : EIO;
        return -1;
    }
    return (ssize_t)done;
}

ssize_t pon_win_pread(int fd, void* buf, size_t n, long long off) { return rw_at(fd, buf, n, off, false); }
ssize_t pon_win_pwrite(int fd, const void* buf, size_t n, long long off) {
    return rw_at(fd, (void*)buf, n, off, true);
}

#undef rename
int pon_win_rename(const char* from, const char* to) {
    if (MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return 0;
    errno = GetLastError() == ERROR_ACCESS_DENIED ? EACCES : ENOENT;
    return -1;
}

int statvfs(const char* path, struct statvfs* out) {
    ULARGE_INTEGER avail, total, free_all;
    if (!GetDiskFreeSpaceExA(path, &avail, &total, &free_all)) {
        errno = ENOENT;
        return -1;
    }
    memset(out, 0, sizeof *out);
    out->f_bsize = out->f_frsize = 4096;
    out->f_blocks = total.QuadPart / 4096;
    out->f_bfree = free_all.QuadPart / 4096;
    out->f_bavail = avail.QuadPart / 4096;
    return 0;
}

// dlopen & co. on LoadLibrary (a POSIX library path simply fails to load).
static char g_dlerror[128];
void* dlopen(const char* name, int flags) {
    (void)flags;
    HMODULE m = name ? LoadLibraryA(name) : GetModuleHandleA(NULL);
    if (!m) snprintf(g_dlerror, sizeof g_dlerror, "cannot load %s (error %lu)", name, GetLastError());
    return (void*)m;
}
void* dlsym(void* handle, const char* name) {
    FARPROC p = GetProcAddress((HMODULE)handle, name);
    if (!p) snprintf(g_dlerror, sizeof g_dlerror, "%s not found", name);
    return (void*)p;
}
int dlclose(void* handle) { return FreeLibrary((HMODULE)handle) ? 0 : -1; }
char* dlerror(void) {
    if (!g_dlerror[0]) return NULL;
    static char last[128];
    memcpy(last, g_dlerror, sizeof last);
    g_dlerror[0] = 0;
    return last;
}

// backtrace(): RtlCaptureStackBackTrace (x64 unwind tables). backtrace_symbols():
// "module+0xOFFSET name+0xDISP" with names from the PDB next to the executable through
// DbgHelp when it is there (loaded at run time), else module and offset only.
int backtrace(void** frames, int n) { return n > 0 ? (int)RtlCaptureStackBackTrace(1, (DWORD)n, frames, NULL) : 0; }

typedef struct {
    ULONG SizeOfStruct, TypeIndex;
    ULONG64 Reserved[2];
    ULONG Index, Size;
    ULONG64 ModBase;
    ULONG Flags;
    ULONG64 Value, Address;
    ULONG Register, Scope, Tag, NameLen, MaxNameLen;
    CHAR Name[1];
} PonSymbolInfo;   // DbgHelp's SYMBOL_INFO
static BOOL(WINAPI* p_SymFromAddr)(HANDLE, DWORD64, DWORD64*, PonSymbolInfo*);

static void dbghelp_init(void) {
    static int done;
    if (done) return;
    done = 1;
    HMODULE dh = LoadLibraryA("dbghelp.dll");
    if (!dh) return;
    BOOL(WINAPI * init)(HANDLE, PCSTR, BOOL) = (void*)GetProcAddress(dh, "SymInitialize");
    DWORD(WINAPI * opts)(DWORD) = (void*)GetProcAddress(dh, "SymSetOptions");
    p_SymFromAddr = (void*)GetProcAddress(dh, "SymFromAddr");
    if (opts) opts(0x2 /* SYMOPT_UNDNAME */ | 0x4 /* SYMOPT_DEFERRED_LOADS */);
    if (!init || !init(GetCurrentProcess(), NULL, TRUE)) p_SymFromAddr = NULL;
}

char** backtrace_symbols(void* const* frames, int n) {
    if (n <= 0) return NULL;
    dbghelp_init();
    enum { LINE = 320 };
    char** out = malloc((size_t)n * (sizeof(char*) + LINE));
    if (!out) return NULL;
    char* text = (char*)(out + n);
    union {
        PonSymbolInfo s;
        char space[sizeof(PonSymbolInfo) + 256];
    } sym;
    for (int i = 0; i < n; i++) {
        char* line = text + (size_t)i * LINE;
        out[i] = line;
        HMODULE m = NULL;
        char mod[MAX_PATH] = "?";
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               (LPCSTR)frames[i], &m) &&
            GetModuleFileNameA(m, mod, sizeof mod)) {
            char* base = strrchr(mod, '\\');
            if (base) memmove(mod, base + 1, strlen(base));
        }
        int k = snprintf(line, LINE, "%s+0x%llx", mod,
                         (unsigned long long)((const char*)frames[i] - (const char*)m));
        DWORD64 disp = 0;
        memset(&sym.s, 0, sizeof sym.s);
        sym.s.SizeOfStruct = 88;   // sizeof(SYMBOL_INFO)
        sym.s.MaxNameLen = 255;
        if (p_SymFromAddr && k > 0 && k < LINE && p_SymFromAddr(GetCurrentProcess(), (DWORD64)frames[i], &disp, &sym.s))
            snprintf(line + k, LINE - (size_t)k, " %s+0x%llx", sym.s.Name, (unsigned long long)disp);
    }
    return out;
}
#endif
