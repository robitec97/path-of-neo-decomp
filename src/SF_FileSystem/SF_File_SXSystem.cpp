// SF_File_SXSystem.cpp - Z:\M3\Code\SF_FileSystem\SF_File_SXSystem.cpp
// (0x00154D07-0x0015523F): sfFile_SXSystem and sfFile_Xbox. See SF_File_SXSystem.h.
//
// Placement (observed): the __FILE__ string is used by the first function
// (0x00154D07), right after MeshMender's Mend. The unit's .rdata is one run:
// the sfFile_SXSystem vftable (0x002ABC74), the __FILE__ string,
// "sfFile_SXSystem::Read", the sfFile_Xbox messages, "D:\" and the sfFile_Xbox
// vftable (0x002ABE1C). Its .data: the sfFile_SXSystem type descriptor, the
// retry count 10 (0x002D88C4), the header std::string of every unit
// (0x002D88C8) and the sfFile_Xbox type descriptor. The code ends with the
// sfFile_Xbox deleting destructor; the two streaming-hold helpers that follow
// (0x00155240, 0x00155259) have their own header string (0x002D8900) and BSS
// flag, so they are taken as a separate unit (hypothesis; see
// docs/findings/SF_File_SXSystem.md).
#include "SF_FileSystem/SF_File_SXSystem.h"

#include <pon/crt.h>

#include "unknown/RimTrace.h"
#include "unknown/StreamingHold.h"
#include "unknown/XBFile.h"

#define SF_FILE_SXSYSTEM_FILE "Z:\\M3\\Code\\SF_FileSystem\\SF_File_SXSystem.cpp"   // __FILE__

extern "C" {
char* strstr(const char* s, const char* sub);    // 0x001FA490
char* strcpy(char* dst, const char* src);         // 0x001FA1D0
// XAPI (config/symbols.d).
void* __stdcall CreateFileA(const char* name, DWORD access, DWORD share, void* security, DWORD disposition,
                            DWORD flags, void* templateFile);
int __stdcall CloseHandle(void* handle);
int __stdcall ReadFile(void* handle, void* buffer, DWORD size, DWORD* read, void* overlapped);
int __stdcall WriteFile(void* handle, const void* buffer, DWORD size, DWORD* written, void* overlapped);
DWORD __stdcall SetFilePointer(void* handle, s32 distance, s32* distanceHigh, DWORD method);
DWORD __stdcall GetFileSize(void* handle, DWORD* sizeHigh);
int __stdcall SetEndOfFile(void* handle);
DWORD __stdcall GetLastError(void);
}

#define INVALID_HANDLE_VALUE ((void*)-1)
#define GENERIC_READ 0x80000000
#define GENERIC_WRITE 0x40000000
#define FILE_SHARE_READ 1
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define FILE_FLAG_RANDOM_ACCESS 0x10000000
#define FILE_FLAG_SEQUENTIAL_SCAN 0x08000000
#define FILE_BEGIN 0
#define FILE_CURRENT 1
#define FILE_END 2

void* operator new(unsigned int size, const char* file, int line) throw();   // 0x00046D5B (SXAlloc.cpp)
void operator delete(void* p);                                                // 0x0004697B (SXAlloc.cpp)

PON_REF(0x002A0B30, &g_sfOpenModeRead_002A0B30);
PON_REF(0x001570A5, &XBFile_Open);
PON_REF(0x0015715A, &XBFile_Read);
PON_REF(0x0015723C, &XBFile_Seek);
PON_REF(0x00157266, &XBFile_Close);
PON_REF(0x001572E0, &XBFile_GetSize);

// The folded `return 0` function (0x000187A3), called where the write branch of
// Open would create a file (writing is not supported on this layer).
void* SXFile_CreateForWrite_000187A3(const char* name);
PON_REF(0x000187A3, &SXFile_CreateForWrite_000187A3);
// The folded empty function (0x00023ECD): the write hook of sfFile_SXSystem.
void SXFile_WriteHook_00023ECD(void* file, const void* data, int size);
PON_REF(0x00023ECD, &SXFile_WriteHook_00023ECD);

// sfFileBase's destructor is inline here (the original stores the base vftable
// in place; elsewhere an out-of-line copy, 0x000A8DAC, is called).
inline sfFileBase::~sfFileBase() {
    ;   // keeps the base vptr store (clang skips it in an empty body)
}

// How many failed attempts pass before streaming is held (0x002D88C4, 10).
PON_DATA(0x002D88C4) s32 g_sfFileXboxRetries = 10;

// =====================================================================================
// sfFile_SXSystem
// =====================================================================================
// PON_TEST: conv=thiscall ret=ptr stub=0x00046D5B:{0|0x4E000000}
PON_FUNC(0x00154D07) sfFile_SXSystem::sfFile_SXSystem() {
    m_handle = new (SF_FILE_SXSYSTEM_FILE, 0x1F) sfFile_SXSystemHandle;
}

// Reading opens through the XB file layer and caches the size; writing has no
// implementation (the create call returns NULL), so it fails.
// PON_TEST: conv=thiscall args=ptr,{0|1|2|3|5|6} ret=bool poke=0x4F000104:0x4E000000
// PON_TEST: stub=0x001570A5:{0|0x7FEE0004} stub=0x000187A3:{0|1}
PON_FUNC(0x00154D61) bool sfFile_SXSystem::Open(const char* name, int mode) {
    sfFile_SXSystemHandle* h = (sfFile_SXSystemHandle*)m_handle;
    if (mode & SF_MODE_READ) {
        h->size = XBFile_GetSize(name, true);
        ((sfFile_SXSystemHandle*)m_handle)->file = XBFile_Open(name, true, 1, false);
    } else if (mode & SF_MODE_WRITE) {
        h->file = SXFile_CreateForWrite_000187A3(name);
        ((sfFile_SXSystemHandle*)m_handle)->size = 0;
    }
    h = (sfFile_SXSystemHandle*)m_handle;
    if (h->file == NULL) {
        h->open = 0;
        return false;
    }
    h->open = 1;
    ((sfFile_SXSystemHandle*)m_handle)->name = name;
    ((sfFile_SXSystemHandle*)m_handle)->mode = mode;
    return true;
}

// PON_TEST: conv=thiscall ret=bool poke=0x4F000104:0x4E000000 poke=0x4E000004:{0|1|0x100}
PON_FUNC(0x00154DDF) bool sfFile_SXSystem::Close() {
    sfFile_SXSystemHandle* h = (sfFile_SXSystemHandle*)m_handle;
    if (!h->open) return false;
    XBFile_Close(h->file);
    ((sfFile_SXSystemHandle*)m_handle)->file = NULL;
    ((sfFile_SXSystemHandle*)m_handle)->open = 0;
    return true;
}

// Returns the requested size whatever was read.
// PON_TEST: conv=thiscall args=ptr,{0|1|100} ret=int poke=0x4F000104:0x4E000000 poke=0x4E000004:{0|1|0x100}
PON_FUNC(0x00154E08) int sfFile_SXSystem::Read(void* data, int size) {
    sfFile_SXSystemHandle* h;
    if (size == 0 || !(h = (sfFile_SXSystemHandle*)m_handle)->open) return 0;
    XBFile_Read(h->file, data, size, "sfFile_SXSystem::Read", 0);
    return size;
}

// Writing only calls an empty hook and reports everything written.
// PON_TEST: conv=thiscall args=ptr,int ret=int poke=0x4F000104:0x4E000000
PON_FUNC(0x00154E3B) int sfFile_SXSystem::Write(const void* data, int size) {
    SXFile_WriteHook_00023ECD(((sfFile_SXSystemHandle*)m_handle)->file, data, size);
    return size;
}

// The origin is ignored (always from the start); returns the offset.
// PON_TEST: conv=thiscall args=int,{0|1|2} ret=int poke=0x4F000104:0x4E000000
PON_FUNC(0x00154E57) int sfFile_SXSystem::Seek(int offset, int origin) {
    XBFile_Seek(((sfFile_SXSystemHandle*)m_handle)->file, offset);
    return offset;
}

// The cached size when the file is open for reading only, else asked again.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:0x4E000000 poke=0x4E000008:{0|1|2|3|5}
PON_FUNC(0x00154E6E) int sfFile_SXSystem::GetLength() {
    sfFile_SXSystemHandle* h = (sfFile_SXSystemHandle*)m_handle;
    if ((h->mode & SF_MODE_READ) && !(h->mode & SF_MODE_WRITE)) return h->size;
    return XBFile_GetSize(h->name, true);
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:0x4E000000
PON_FUNC(0x00154E95) int sfFile_SXSystem::GetMode() {
    return ((sfFile_SXSystemHandle*)m_handle)->mode;
}

// PON_TEST: conv=thiscall poke=0x4F000100:0x002ABC74 poke=0x4F000104:0x4E000000 poke=0x4E000004:{0|1}
PON_FUNC(0x00154E9C) sfFile_SXSystem::~sfFile_SXSystem() {
    sfFile_SXSystem::Close();
    operator delete(m_handle);
}

// =====================================================================================
// sfFile_Xbox
// =====================================================================================
// Opens with CreateFileA, retrying for ever: after g_sfFileXboxRetries failed
// attempts streaming is held until the file opens. Already open: only the mode
// changes.
// PON_TEST: conv=thiscall args=str:game\\a.bin|D:\\x.wad,{0|1|2|3|0x11|0x22|0x30} ret=bool
// PON_TEST: poke=0x4F000104:{-1|-1|7} stub=0x0017C92D:{-1|-1|-1|9} poke=0x002D88C4:{0|1|2}
PON_FUNC(0x00154EF4) bool sfFile_Xbox::Open(const char* name, int mode) {
    char path[0x400];
    u8 write = (u8)((u32)mode >> 1) & 1;
    u8 read = (u8)mode & 1;
    DWORD access = (write ? GENERIC_WRITE : 0) | (read ? GENERIC_READ : 0);
    DWORD flags = (mode & 0x10) ? FILE_FLAG_SEQUENTIAL_SCAN : FILE_FLAG_RANDOM_ACCESS;
    if (strstr(name, ":\\") == NULL) {
        strcpy(path, "D:\\");
        strcpy(path + strlen(path), name);
    } else {
        strcpy(path, name);
    }
    DWORD disposition = OPEN_ALWAYS;
    if (read || (mode & 0x20)) disposition = OPEN_EXISTING;
    int attempt = 0;
    while (m_handle == INVALID_HANDLE_VALUE) {
        m_handle = CreateFileA(path, access, write == 0, NULL, disposition, flags, NULL);
        if (m_handle == INVALID_HANDLE_VALUE)
            RimTrace("sfFile_Xbox::Open() - Failed to open file %s with error code %d (read attempt#: %d) \n",
                     name, GetLastError(), attempt);
        if (m_handle == INVALID_HANDLE_VALUE) {
            if (attempt++ == g_sfFileXboxRetries) StreamingHold_On();
        } else {
            StreamingHold_Off();
        }
    }
    m_mode = mode;
    return true;
}

// PON_TEST: conv=thiscall ret=bool poke=0x4F000100:0x002ABE1C poke=0x4F000104:{-1|5}
// PON_TEST: execute=0x0015505C
PON_FUNC(0x00155031) bool sfFile_Xbox::Close() {
    if (!IsOpen()) return false;
    Flush();
    CloseHandle(m_handle);
    m_handle = INVALID_HANDLE_VALUE;
    m_mode = 0;
    return true;
}

// PON_TEST: conv=thiscall ret=bool poke=0x4F000104:{-1|0|5}
PON_FUNC(0x0015505C) bool sfFile_Xbox::IsOpen() {
    return m_handle != INVALID_HANDLE_VALUE;
}

// The access test is `(m_mode | 1) == 0`, never true, so the message is dead
// code: dead=0x001550F2-0x00155111 (the `or eax, 1; jne` at 0x001550ED always
// jumps). Retries for ever like Open.
// PON_TEST: conv=thiscall args=ptr,int ret=int stub=0x0017CAB8:{0|0|0|1}
// PON_TEST: poke=0x002D88C4:{0|1|2} out=0x0017CAB8:3 dead=0x001550F2-0x00155111
PON_FUNC(0x001550E3) int sfFile_Xbox::Read(void* data, int size) {
    if ((m_mode | SF_MODE_READ) == 0) {
        RimTrace("sfFile_Xbox::Read() - file %s does not have read access", m_name.c_str());
        return 0;
    }
    DWORD read = 0;
    int attempt = 0;
    while (!ReadFile(m_handle, data, size, &read, NULL)) {
        if (attempt++ == g_sfFileXboxRetries) StreamingHold_On();
    }
    StreamingHold_Off();
    return read;
}

// Same dead access test (`| 2`): dead=0x0015515C-0x0015517B.
// PON_TEST: conv=thiscall args=ptr,{0|5|100} ret=int out=0x0017CBA5:3:{0|5|100}
// PON_TEST: dead=0x0015515C-0x0015517B
PON_FUNC(0x00155150) int sfFile_Xbox::Write(const void* data, int size) {
    if ((m_mode | SF_MODE_WRITE) == 0) {
        RimTrace("sfFile_Xbox::Write() - file %s does not have write access", m_name.c_str());
        return 0;
    }
    DWORD written = 0;
    WriteFile(m_handle, data, size, &written, NULL);
    if (written != (DWORD)size)
        RimTrace("sfFile_Xbox::Write() - Only wrote %d of %d bytes. Error code: %d\n", written, size,
                 GetLastError());
    return written;
}

// Origin 0 (relative for the other files) and 2 seek from the start, 1 from the end.
// PON_TEST: conv=thiscall args=int,{0|1|2|3|-1} ret=int
PON_FUNC(0x00155066) int sfFile_Xbox::Seek(int offset, int origin) {
    DWORD method;
    switch (origin) {
    case 0: method = FILE_BEGIN; break;
    case 1: method = FILE_END; break;
    case 2: method = FILE_BEGIN; break;
    default: return 0;
    }
    return SetFilePointer(m_handle, offset, NULL, method);
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x00155092) int sfFile_Xbox::GetLength() {
    return GetFileSize(m_handle, NULL);
}

// At the end when the position is at least length - 1 (signed).
// PON_TEST: conv=thiscall ret=bool poke=0x4F000100:0x002ABE1C stub=0x0017CCFF:{0|4|5|6|-1}
// PON_TEST: stub=0x0017CF26:{0|5|6}
PON_FUNC(0x0015509D) bool sfFile_Xbox::IsEOF() {
    int pos = SetFilePointer(m_handle, 0, NULL, FILE_CURRENT);
    return pos >= GetLength() - 1;
}

// PON_TEST: conv=thiscall
PON_FUNC(0x001550C1) void sfFile_Xbox::vf10() {
    SetEndOfFile(m_handle);
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x001550CA) int sfFile_Xbox::Tell() {
    return SetFilePointer(m_handle, 0, NULL, FILE_CURRENT);
}

// PON_TEST: conv=thiscall args=int
PON_FUNC(0x001550D9) void sfFile_Xbox::vf12(int type) {
    m_type = type;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001551B9) sfFile_Xbox::sfFile_Xbox() {
    m_handle = INVALID_HANDLE_VALUE;
    m_mode = 0;
    m_type = 0;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x001551DA) int sfFile_Xbox::GetFileType() {
    return m_type;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x001551DE) int sfFile_Xbox::GetMode() {
    return m_mode;
}

// PON_TEST: conv=thiscall poke=0x4F000100:0x002ABE1C poke=0x4F000104:{-1|5} poke=0x4F000124:3
// PON_TEST: execute=0x0015505C
PON_FUNC(0x001551E2) sfFile_Xbox::~sfFile_Xbox() {
    sfFile_Xbox::Close();
}
