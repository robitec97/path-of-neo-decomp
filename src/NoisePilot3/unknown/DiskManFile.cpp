// DiskManFile.cpp - CDiskManFile (0x000F3D53-0x000F42FA, between
// CDiskManRequestBack's file and CDiskManRequest's). See DiskManFile.h.
#include "NoisePilot3/unknown/DiskManFile.h"

#include <pon/crt.h>

#include "NoisePilot3/unknown/Sleeper.h"
#include "unknown/RimTrace.h"

extern "C" char* strcpy(char* dst, const char* src);   // CRT 0x001FA1D0

PON_REF(0x000C99F1, &CDiskManFile::setRead);
PON_REF(0x000E3EBC, &CDiskManFile::setCreate);
PON_REF(0x000D3454, &CDiskManFile::setAlways);

PON_DATA(0x0030B6C4) CDiskManFile::Notify CDiskManFile::s_onDiscEject;
PON_DATA(0x0030B6C8) CDiskManFile::Notify CDiskManFile::s_onDiscError;
// When set, read() skips one ReadFile call and takes its failure path (a debug
// switch, hypothesis; nothing in this file sets it).
PON_DATA(0x0030B6CC) u8 g_diskManFailNextRead_0030B6CC;

#define DISKMAN_RETRY_US 100

// Win32 values.
#define GENERIC_READ 0x80000000u
#define GENERIC_WRITE 0x40000000u
#define FILE_SHARE_READ 1
#define CREATE_NEW 1
#define CREATE_ALWAYS 2
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define FILE_ATTRIBUTE_NORMAL 0x80
#define FILE_BEGIN 0
#define FILE_CURRENT 1
#define FILE_END 2

// ---- test fixtures -------------------------------------------------------------------
// "file": a CDiskManFile at `this` named "dat\file.bin" (flags and handle vary).
// PON_FIXTURE file: poke=0x4F000100:0x0029D034 poke=0x4F000104:{0|1|3|0xF|1|3}
// PON_FIXTURE file: poke=0x4F000108:{0xFFFFFFFF|0x1234|0x1234} poke=0x4F00010C:0x5C746164
// PON_FIXTURE file: poke=0x4F000110:0x656C6966 poke=0x4F000114:0x6E69622E poke=0x4F000118:0
// "retry": Win32 failures, some of them transient (21 not ready, 23 CRC), so the
// retry loops run a few times before a stub succeeds.
// PON_FIXTURE retry: stub=0x0017C85B:{0|21|23|21}
// "notify": the disc-error callback is installed or not.
// PON_FIXTURE notify: poke=0x0030B6C8:{0|0x000F2B48|0x000F2B48}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F3D53) CDiskManFile::CDiskManFile() {
    m_handle = INVALID_HANDLE_VALUE;
    m_flags = FLAG_CREATE | FLAG_ALWAYS;
    m_name[0] = 0;
}

// PON_TEST: conv=thiscall ret=int use=file
PON_FUNC(0x000F3D74) BOOL CDiskManFile::close() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (m_handle != INVALID_HANDLE_VALUE) {
        CloseHandle(m_handle);
        m_handle = INVALID_HANDLE_VALUE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1} ret=int use=notify
PON_FUNC(0x000F3D9B) BOOL CDiskManFile::notifyError(BOOL recovered) {
    if (s_onDiscError)
        s_onDiscError(recovered);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=file execute=0x000F3D74
PON_FUNC(0x000F3DB1) BOOL CDiskManFile::shutdown() {
    close();
    m_flags &= ~FLAG_SETUP;
    m_name[0] = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void use=file execute=0x000F3DB1,0x000F3D74
PON_FUNC(0x000F3DC6) CDiskManFile::~CDiskManFile() {
    shutdown();
}

// Copies the name (converting '/' to '\') unless already set up.
// PON_TEST: conv=thiscall ret=int seeds=128 use=file poke=0x4F000104:{0|0|0|1|3} execute=0x001FA1D0
// PON_TEST: args=str:d:/sound/bank.wad|/a/b/c|plain.bin||dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd|ddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd/
PON_FUNC(0x000F3DDC) BOOL CDiskManFile::setup(const char* name) {
    if ((m_flags & FLAG_SETUP) == FLAG_SETUP)
        return TRUE;
    if (strlen(name) >= DISKMAN_MAX_FILENAME) {
        RimTrace("CDiskManFile::setup():  Filename %s is too long!\n", name);
        return FALSE;
    }
    m_flags = 0;
    strcpy(m_name, name);
    for (u32 i = 0; i <= strlen(m_name); i++) {
        if (m_name[i] == '/')
            m_name[i] = '\\';
    }
    m_flags |= FLAG_SETUP;
    return TRUE;
}

// Sleeps through the CSleeper singleton.
// PON_TEST: args={0|100|16666} ret=int execute=0x0002BEFB poke=0x002EB6A4:0x40600100
PON_FUNC(0x000F3E53) BOOL CDiskManFile::wait(u32 microseconds) {
    CSleeper::getInstance()->sleep(microseconds);
    return TRUE;
}

// Opens the named file for reading (read == TRUE) or writing, retrying while
// the error is transient; a missing file or bad name fails at once.
// PON_TEST: conv=thiscall args={1|0|2|1},{0|1|0|0},{0|1|1|0} ret=int seeds=256 use=file use=retry
// PON_TEST: stub=0x000F3D74:{0|1|1} stub=0x0017C92D:{0xFFFFFFFF|0xFFFFFFFF|0x5678} stub=0x0017C85B:{0|2|3|15|27|110|123|161|21|23|21|21}
// PON_TEST: execute=0x000C99F1,0x000E3EBC,0x000D3454
PON_FUNC(0x000F3E87) BOOL CDiskManFile::open(BOOL read, BOOL create, BOOL always) {
    BOOL done = FALSE;
    BOOL reported = FALSE;
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (m_handle != INVALID_HANDLE_VALUE && !close())
        return FALSE;
    DWORD access = read != 1 ? GENERIC_WRITE : GENERIC_READ;
    DWORD creation;
    if (create == 1)
        creation = always == 1 ? CREATE_ALWAYS : CREATE_NEW;
    else
        creation = always != 1 ? OPEN_EXISTING : OPEN_ALWAYS;
    do {
        HANDLE handle = CreateFileA(m_name, access, FILE_SHARE_READ, NULL, creation, FILE_ATTRIBUTE_NORMAL, NULL);
        if (handle == INVALID_HANDLE_VALUE) {
            DWORD error = GetLastError();
            // none, file/path not found, invalid drive, sector not found, open
            // failed, invalid name, bad path name
            if (error == 0 || error == 2 || error == 3 || error == 15 || error == 27 || error == 110 ||
                error == 123 || error == 161) {
                RimTrace("CDiskManFile::open():  Failed to open file %s!  Check filename and permissions!\n", m_name);
                return FALSE;
            }
            if (!reported) {
                RimTrace("CDiskManFile::open():  Failed to open file %s!  Error code %u!\n", m_name, error);
                notifyError(FALSE);
                reported = TRUE;
            }
            wait(DISKMAN_RETRY_US);
        } else {
            m_handle = handle;
            setRead(read);
            setCreate(create);
            setAlways(always);
            done = TRUE;
        }
    } while (!done);
    if (reported == TRUE)
        notifyError(TRUE);
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|0x800|0xFFFFFFFF},{0|1},{0|1|2|3} ret=int seeds=128 use=file use=retry
// PON_TEST: stub=0x0017CCFF:{0xFFFFFFFF|0xFFFFFFFF|0|0x800}
PON_FUNC(0x000F3FD1) BOOL CDiskManFile::seek(s32 offset, s32 offsetHigh, u32 origin) {
    DWORD method = FILE_BEGIN;
    BOOL done = FALSE;
    BOOL reported = FALSE;
    if (!(m_flags & FLAG_SETUP) || m_handle == INVALID_HANDLE_VALUE)
        return FALSE;
    if (origin == 0)
        method = FILE_BEGIN;
    else if (origin == 1)
        method = FILE_CURRENT;
    else if (origin == 2)
        method = FILE_END;
    do {
        LONG high = offsetHigh;
        if (SetFilePointer(m_handle, offset, &high, method) == 0xFFFFFFFF) {
            DWORD error = GetLastError();
            if (error != 0) {
                if (!reported) {
                    RimTrace("CDiskManFile::seek():  Seek failed in file %s -- error code %u!\n", m_name, error);
                    notifyError(FALSE);
                    reported = TRUE;
                }
                wait(DISKMAN_RETRY_US);
                continue;
            }
        }
        done = TRUE;
    } while (!done);
    if (reported == TRUE)
        notifyError(TRUE);
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr ret=int seeds=128 use=file
// PON_TEST: stub=0x0017CF26:{0xFFFFFFFF|0xFFFFFFFF|0|0x12345}
PON_FUNC(0x000F408D) BOOL CDiskManFile::getSize(u32* size) {
    BOOL done = FALSE;
    BOOL reported = FALSE;
    u32 result;
    if (!(m_flags & FLAG_SETUP) || m_handle == INVALID_HANDLE_VALUE)
        return FALSE;
    do {
        result = GetFileSize(m_handle, NULL);
        if (result == 0xFFFFFFFF) {
            if (!reported) {
                RimTrace("CDiskManFile::getSize():  Failed to get size of file %s!\n", m_name);
                notifyError(FALSE);
                reported = TRUE;
            }
            wait(DISKMAN_RETRY_US);
        } else {
            done = TRUE;
        }
    } while (!done);
    *size = result;
    if (reported == TRUE)
        notifyError(TRUE);
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr ret=int seeds=128 use=file use=retry
// PON_TEST: stub=0x0017CCFF:{0xFFFFFFFF|0xFFFFFFFF|0|0x800}
PON_FUNC(0x000F410C) BOOL CDiskManFile::getCurrentPosition(u32* position) {
    BOOL done = FALSE;
    BOOL reported = FALSE;
    u32 result;
    if (!(m_flags & FLAG_SETUP) || m_handle == INVALID_HANDLE_VALUE)
        return FALSE;
    do {
        result = SetFilePointer(m_handle, 0, NULL, FILE_CURRENT);
        if (result == 0xFFFFFFFF) {
            DWORD error = GetLastError();
            if (error != 0) {
                if (!reported) {
                    RimTrace("CDiskManFile::getCurrentPosition():  Seek failed in file %s -- error code %u!\n", m_name,
                             error);
                    notifyError(FALSE);
                    reported = TRUE;
                }
                wait(DISKMAN_RETRY_US);
                continue;
            }
        }
        done = TRUE;
    } while (!done);
    *position = result;
    if (reported == TRUE)
        notifyError(TRUE);
    return TRUE;
}

// Copies the name and reopens the file in the other's mode; the flags are
// copied in any case once the name is set up.
// PON_TEST: conv=thiscall args={0x40000100|0x4F000100} ret=ptr seeds=128 use=file
// PON_TEST: poke=0x40000100:0x0029D034 poke=0x40000104:{0|1|3|0xF|0xB|5} poke=0x40000108:{0xFFFFFFFF|0x9ABC}
// PON_TEST: poke=0x4000010C:0x00636261 stub=0x000F3DDC:{0|1|1} stub=0x000F3E87:{0|1}
PON_FUNC(0x000F4199) CDiskManFile& CDiskManFile::operator=(const CDiskManFile& other) {
    if (this != &other) {
        shutdown();
        if ((other.m_flags & FLAG_SETUP) == FLAG_SETUP) {
            if (setup(other.m_name) == TRUE) {
                if (other.m_handle != INVALID_HANDLE_VALUE &&
                    !open((other.m_flags >> 1) & 1, (other.m_flags >> 2) & 1, (other.m_flags >> 3) & 1))
                    RimTrace("CDiskManFile::operator=():  Failed to open this file!\n");
                m_flags = other.m_flags;
            } else {
                RimTrace("CDiskManFile::operator=():  Failed to setup this file!\n");
            }
        }
    }
    return *this;
}

// Reads `size` bytes at the current position, retrying until ReadFile
// succeeds; with `exact`, a short read rewinds to where it started and fails.
// PON_TEST: conv=thiscall args={0x800|0x40},ptr,{0|1|1},{0|0x40200100} ret=int seeds=256 use=file
// PON_TEST: poke=0x4F000104:{0|1|3|3|7|3} poke=0x0030B6CC:{0|1|0|0} poke=0x40200100:{0|0x100}
// PON_TEST: stub=0x000F410C:{0|1|1|1} out=0x000F410C:0:{0|0x800|0x12000} stub=0x0017CAB8:{0|1|1}
// PON_TEST: out=0x0017CAB8:3:{0x800|0x40|0x800|0|0x40} stub=0x0017C85B:{0|21|23}
PON_FUNC(0x000F4215) BOOL CDiskManFile::read(u32 size, void* buffer, BOOL exact, u32* total) {
    u32 position = 0;
    DWORD bytesRead = 0;
    BOOL reported = FALSE;
    if (!(m_flags & FLAG_SETUP) || m_handle == INVALID_HANDLE_VALUE || !(m_flags & FLAG_READ))
        return FALSE;
    if (!getCurrentPosition(&position)) {
        RimTrace("CDiskManFile::read():  Failed to get current position!\n");
        return FALSE;
    }
    for (;;) {
        if (g_diskManFailNextRead_0030B6CC == 0 && ReadFile(m_handle, buffer, size, &bytesRead, NULL))
            break;
        g_diskManFailNextRead_0030B6CC = 0;
        DWORD error = GetLastError();
        if (!reported) {
            RimTrace("CDiskManFile::read():  Failed to read file %s -- error code %u!\n", m_name, error);
            notifyError(FALSE);
            reported = TRUE;
        }
        wait(DISKMAN_RETRY_US);
    }
    if (reported == TRUE)
        notifyError(TRUE);
    if (exact == TRUE && bytesRead != size) {
        seek(position, 0, 0);
        RimTrace("CDiskManFile::read():  Failed to read target number of bytes!\n");
        return FALSE;
    }
    if (total)
        *total += bytesRead;
    return TRUE;
}
