// SF_MemoryCard_Xbox.cpp - Z:\M3\Code\SF_FileSystem\Xbox\SF_MemoryCard_Xbox.cpp
// (0x00155272-0x00155A93): sfMemoryCard_HardDisk. See SF_MemoryCard_Xbox.h.
//
// Placement (observed): the __FILE__ string is used by the last function
// (sfInitialiseMemoryCard_HardDisk, 0x00155A2A). The unit's .rdata runs from
// "U:\" (0x002ABE60) through the FindSaveGame_Internal messages, the vftable
// (0x002ABFAC), the remaining messages and the __FILE__ string; its .data is
// 0x002D891C-0x002D8928, the header std::string 0x002D892C and the type
// descriptor 0x002D8948; its BSS 0x0030FF5C/0x0030FF60. The first function,
// 0x00155272, reads 0x0030FF60. 0x00155A94 (rdtsc) belongs to the next unit,
// whose data starts with the 1/733 MHz double 0x002D8970.
#include "SF_FileSystem/Xbox/SF_MemoryCard_Xbox.h"

#include <pon/crt.h>

#include "SF_FileSystem/SF_File_SXSystem.h"
#include "unknown/RimTrace.h"

#define SF_MEMORYCARD_XBOX_FILE "Z:\\M3\\Code\\SF_FileSystem\\Xbox\\SF_MemoryCard_Xbox.cpp"   // __FILE__

extern "C" {
int sprintf(char* buffer, const char* format, ...);   // 0x001FA2C8
char* strcpy(char* dst, const char* src);             // 0x001FA1D0
int memcmp(const void* a, const void* b, unsigned int size);   // 0x001FB050
unsigned int wcslen(const u16* s);                    // 0x001FC5C7 (config/symbols.d)
// XAPI (config/symbols.d).
void* __stdcall XFindFirstSaveGame(const char* root, XGameFindData* data);
int __stdcall XFindNextSaveGame(void* find, XGameFindData* data);
int __stdcall XFindClose(void* find);
int __stdcall GetDiskFreeSpaceExA(const char* root, s64* freeAvailable, s64* total, s64* totalFree);
DWORD __stdcall XCreateSaveGame(const char* root, const u16* name, DWORD disposition, DWORD flags,
                                char* path, u32 pathSize);
DWORD __stdcall XDeleteSaveGame(const char* root, const u16* name);
void* __stdcall FindFirstFileA(const char* name, void* findData);
int __stdcall CloseHandle(void* handle);
DWORD __stdcall GetLastError(void);
void* __stdcall XCalculateSignatureBegin(DWORD flags);
DWORD __stdcall XCalculateSignatureUpdate(void* context, const void* data, u32 size);
DWORD __stdcall XCalculateSignatureEnd(void* context, void* signature);
DWORD __stdcall XLaunchNewImageA(const char* image, void* launchData);
}

#define INVALID_HANDLE_VALUE ((void*)-1)
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define SIGNATURE_SIZE 0x14
#define SAVE_BLOCK_SIZE 0x4000

void* operator new(unsigned int size, const char* file, int line) throw();   // 0x00046D5B (SXAlloc.cpp)
void operator delete(void* p);                                                // 0x0004697B (SXAlloc.cpp)

s32 SX3Heap_AlignUp(s32 value, s32 align);   // 0x00047495 (SX3Heap.cpp)

// The open modes of SF_Serialiser.cpp's group: read 5, write 6.
extern const int g_sfOpenModeWrite_002A0B34;
PON_REF(0x002A0B34, &g_sfOpenModeWrite_002A0B34);
PON_REF(0x002A0B30, &g_sfOpenModeRead_002A0B30);

extern CMemoryCard* g_memoryCard_002EFB50;   // the memory card (LoadSaveManager.cpp's name)
PON_REF(0x002EFB50, &g_memoryCard_002EFB50);

extern const void* const sfMemoryCard_HardDisk_vftable_002ABFAC[];
PON_REF(0x002ABFAC, &sfMemoryCard_HardDisk_vftable_002ABFAC);

// ---- data -----------------------------------------------------------------------------
PON_DATA(0x002D891C) const char* g_sfMemoryCardRoot = "U:\\";   // the save-game drive
PON_DATA(0x002D8920) s32 g_sfHardDiskPort = 8;                    // CMemoryCard port of the hard disk
PON_DATA(0x002D8924) s32 g_sfMemoryCardResult = 1;                // GetFunctionResult(8)
PON_DATA(0x002D8928) s32 g_sfMemoryCard_2D8928 = 1;               // set to -1 by WriteFile, never read
PON_DATA(0x0030FF5C) s32 g_sfMemoryCardBlocksShort;               // blocks missing at the last HasFreeSpace
PON_DATA(0x0030FF60) s32 g_sfMemoryCardBlocksRequired;            // blocks the saves need (the constructor)

// /GL conventions (config/custom_conventions.d): the find data in EBX, the source in ESI.
s32 FindSaveGame_Internal(XGameFindData* data, const char* dir, const char* name);   // 0x0015529B
void SaveGame_AsciiToWide(const char* src, u16* dst);                               // 0x00155278
bool sfMemoryCard_CheckFreeBlocks(s32 blocks, s32* missing);                        // 0x0015536C
s32 FileExists_SanityCheck(const char* path);                                       // 0x001554AF
s32 sfMemoryCard_BlocksForFile(s32 size);                                           // 0x001559A5

// PON_TEST: conv=cdecl ret=int poke=0x0030FF60:{0|7|-1}
PON_FUNC(0x00155272) s32 sfMemoryCard_GetBlocksRequired() {
    return g_sfMemoryCardBlocksRequired;
}

// Widens a name character by character (sign-extended), terminator included.
// PON_TEST: conv=cdecl args=str:Matrix_PON_Game_1|,ptr ret=void poke=0x40100100:0x41FF80
// PON_TEST: args=0x40100100,ptr
PON_FUNC(0x00155278) void SaveGame_AsciiToWide(const char* src, u16* dst) {
    int count = strlen(src) + 1;
    for (int i = 0; i < count; i++) dst[i] = (u16)(s16)(s8)src[i];
}

// Looks for the save game whose (narrowed) name is `name`; 1 when found.
// The find data is read as the save game's name (+0x244), written by the stubs.
// PON_FIXTURE find: out=0x0017D707:1@0x244:0x4D0041 out=0x0017D707:1@0x248:0x7200074
// PON_FIXTURE find: out=0x0017D811:1@0x244:{0x4D0041|0x41|0x5800} out=0x0017D811:1@0x248:{0x7200074|0}
// PON_TEST: conv=cdecl args=ptr,str:PON,str:Mat|A|Max ret=int use=find
// PON_TEST: stub=0x0017D707:{-1|5} stub=0x0017D811:{0|1|1} stub=0x0017D858:{0|1}
PON_FUNC(0x0015529B) s32 FindSaveGame_Internal(XGameFindData* data, const char* dir, const char* name) {
    char narrow[0x400];
    void* find = XFindFirstSaveGame(g_sfMemoryCardRoot, data);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            const u16* wide = data->saveGameName;
            int count = wcslen(wide) + 1;
            for (int i = 0; i < count; i++) narrow[i] = (char)wide[i];
            if (strcmp(narrow, name) == 0) {
                RimTrace("FindSaveGame_Internal() - Found save game %s\n", name);
                if (!XFindClose(find))
                    RimTrace("FindSaveGame_Internal() - ... but failed to close XFindFirstSaveGame handle.  "
                             "Last error was %d\n",
                             GetLastError());
                return 1;
            }
        } while (XFindNextSaveGame(find, data));
    }
    RimTrace("FindSaveGame_Internal() - failed to find %s\\%s.  Last error was %d\n", dir, name, GetLastError());
    if (find != INVALID_HANDLE_VALUE && !XFindClose(find))
        RimTrace("FindSaveGame_Internal() - failed to close XFindFirstSaveGame handle.  Last error was %d\n",
                 GetLastError());
    return 0;
}

// Free 16 KB blocks against `blocks`: false (and the shortfall) when too few;
// true when enough, or when the free space cannot be read.
// PON_TEST: conv=cdecl args={0|3|20},ptr ret=bool stub=0x0017D8AE:{0|1}
// PON_TEST: out=0x0017D8AE:1:{0|0x4000|0x14000|0x7FFFF} out=0x0017D8AE:1@4:{0|0|1}
PON_FUNC(0x0015536C) bool sfMemoryCard_CheckFreeBlocks(s32 blocks, s32* missing) {
    s64 freeAvailable, total;
    if (!GetDiskFreeSpaceExA(g_sfMemoryCardRoot, &freeAvailable, &total, NULL)) {
        GetLastError();
        return true;
    }
    s32 freeBlocks = (s32)(freeAvailable / SAVE_BLOCK_SIZE);
    if (freeBlocks < blocks) {
        g_sfMemoryCardBlocksRequired = blocks;
        *missing = blocks - freeBlocks;
        return false;
    }
    *missing = 0;
    return true;
}

// The dashboard's memory screen (reason 2, drive 'U', blocks needed).
// PON_TEST: conv=cdecl ret=void poke=0x0030FF60:{0|7}
// PON_TEST: deref=0x0017DCF2:1:4 deref=0x0017DCF2:1@4:12
PON_FUNC(0x001553C6) void sfMemoryCard_LaunchDashboard() {
    struct {
        DWORD reason;      // 2: XLD_LAUNCH_DASHBOARD_MEMORY
        DWORD context;
        DWORD parameter1;  // drive letter
        DWORD parameter2;  // blocks needed
        u8 rest[0xC00 - 16];
    } launch;
    launch.context = 0;
    launch.parameter2 = g_sfMemoryCardBlocksRequired;
    launch.reason = 2;
    launch.parameter1 = 'U';
    XLaunchNewImageA(NULL, &launch);
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00155405) void __thiscall sfMemoryCard_HardDisk_Destruct(sfMemoryCard_HardDisk* self) {
    *(const void* const**)self = sfMemoryCard_HardDisk_vftable_002ABFAC;
    CMemoryCard_Destruct(self);
}

// Slots 18 and 19 (folded).
// PON_TEST: conv=thiscall args=int,int,ptr ret=int
PON_FUNC(0x00155410) s32 sfMemoryCard_HardDisk::DeleteDir(s32 port, s32 slot, const char* dir) {
    return 1;
}

// PON_TEST: conv=thiscall args={8|0|1},int,{0|3|20} ret=int stub=0x0015536C:{0|1}
// PON_TEST: out=0x0015536C:1:{0|5} poke=0x0030FF5C:9
PON_FUNC(0x00155416) s32 sfMemoryCard_HardDisk::HasFreeSpace(s32 port, s32 slot, s32 size) {
    if (port != g_sfHardDiskPort) return 0;
    s32 missing = 0;
    if (!sfMemoryCard_CheckFreeBlocks(size, &missing)) {
        g_sfMemoryCardBlocksShort = missing;
        return 0;
    }
    g_sfMemoryCardBlocksShort = 0;
    return 1;
}

// PON_TEST: conv=thiscall args=int ret=int
PON_FUNC(0x00155454) s32 sfMemoryCard_HardDisk::GetBlocks(s32 size) {
    return 0;
}

// Slots 7 and 12 (folded).
// PON_TEST: conv=thiscall args={8|0|9},int,ptr ret=int
PON_FUNC(0x00155459) s32 sfMemoryCard_HardDisk::CreateDir(s32 port, s32 slot, const char* dir) {
    return port == g_sfHardDiskPort;
}

// PON_TEST: conv=thiscall args={8|0|9},int,ptr,{0|0x40400100} ret=int
PON_FUNC(0x0015546B) s32 sfMemoryCard_HardDisk::FindDir(s32 port, s32 slot, const char* dir, s32* found) {
    if (found) *found = 1;
    return port == g_sfHardDiskPort;
}

// Slots 9 and 10 (folded).
// PON_TEST: conv=thiscall args={8|0|9},int,int,int ret=int
PON_FUNC(0x0015548B) s32 sfMemoryCard_HardDisk::vf09(s32 a, s32 b, s32 c, s32 d) {
    return a == g_sfHardDiskPort;
}

// PON_TEST: conv=thiscall args={8|0|9},int,int,int,int,int ret=int
PON_FUNC(0x0015549D) s32 sfMemoryCard_HardDisk::vf11(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f) {
    return a == g_sfHardDiskPort;
}

// 1 when FindFirstFileA finds `path`.
// PON_TEST: conv=cdecl args=str:U:\\PON\\a ret=int stub=0x0017DEC8:{-1|7}
PON_FUNC(0x001554AF) s32 FileExists_SanityCheck(const char* path) {
    u8 findData[0x140];
    void* find = FindFirstFileA(path, findData);
    if (find == INVALID_HANDLE_VALUE) {
        RimTrace("FileExists_SanityCheck() - failed to find %s\n", path);
        return 0;
    }
    CloseHandle(find);
    return 1;
}

// The size of a save file's data (the file minus its 0x14-byte signature, or the
// whole file when shorter); -1 when it is not found. Always returns 1.
// PON_TEST: conv=thiscall args={8|0},int,str:PON,str:Matrix_PON_Game_1,{0|0x40400100} ret=int
// PON_TEST: stub=0x0015529B:{0|1|1} stub=0x0017D3D4:{0|0|5} stub=0x001554AF:{0|1|1}
// PON_TEST: stub=0x00155092:{0|0x13|0x14|0x2584} out=0x0017D3D4:4:0x505C3A55 out=0x0017D3D4:4@4:0x5C4E4F
// PON_TEST: deref=0x001554AF:0:16
PON_FUNC(0x001554EA) s32 sfMemoryCard_HardDisk::GetFileSize(s32 port, s32 slot, const char* dir, const char* file,
                                                          s32* size) {
    g_sfMemoryCardResult = 1;
    if (size) *size = -1;
    if (port != g_sfHardDiskPort) return 1;
    XGameFindData findData;
    if (FindSaveGame_Internal(&findData, dir, file) != 1) return 1;
    if (size) {
        u16 wideName[0x400];
        char path[0x1C4];
        SaveGame_AsciiToWide(file, wideName);
        if (XCreateSaveGame(g_sfMemoryCardRoot, wideName, OPEN_EXISTING, 0, path, sizeof(path)) != 0) return 1;
        strcpy(path + strlen(path), file);
        if (!FileExists_SanityCheck(path)) {
            *size = 0;
            return 1;
        }
        sfFile_Xbox f;
        f.Open(path, g_sfOpenModeRead_002A0B30);
        s32 length = f.GetLength() - SIGNATURE_SIZE;
        if (length < 0) length = f.GetLength();
        *size = length;
    }
    g_sfMemoryCardResult = 1;
    return 1;
}

// "DeleteFile": deletes the save game when it exists (1), 0 when that fails.
// PON_TEST: conv=thiscall args={8|0},int,str:PON,str:Matrix_PON_Game_2 ret=int
// PON_TEST: stub=0x0015529B:{0|1|1} stub=0x0017D637:{0|0|5}
PON_FUNC(0x00155612) s32 sfMemoryCard_HardDisk::vf14(s32 port, s32 slot, s32 dir, s32 file) {
    if (port != g_sfHardDiskPort) return 0;
    XGameFindData findData;
    if (FindSaveGame_Internal(&findData, (const char*)dir, (const char*)file) == 1) {
        u16 wideName[0x400];
        SaveGame_AsciiToWide((const char*)file, wideName);
        if (XDeleteSaveGame(g_sfMemoryCardRoot, wideName) != 0) {
            RimTrace("sfMemoryCard_HardDisk::DeleteFile() - Failed to delete save game file %s\n", (const char*)file);
            return 0;
        }
        RimTrace("sfMemoryCard_HardDisk::DeleteFile() - Deleted save game file %s\n", (const char*)file);
    }
    return 1;
}

// "LoadFile": reads the signature and `size` bytes of data, and checks the
// signature; 1 only when it matches.
// PON_TEST: conv=thiscall args={8|0},int,str:PON,str:PON_Settings,ptr,{0|0x400} ret=int
// PON_TEST: stub=0x0015529B:{0|1|1|1} stub=0x0017D3D4:{0|0|0|5} stub=0x001554AF:{0|1|1|1}
// PON_TEST: stub=0x0017E311:{-1|7|7} out=0x0017D3D4:4:0x505C3A55 out=0x0017D3D4:4@4:0x5C4E4F
// PON_TEST: deref=0x001554AF:0:16 out=0x001550E3:0:7 out=0x001550E3:0@4:1 out=0x001550E3:0@8:2
// PON_TEST: out=0x001550E3:0@12:3 out=0x001550E3:0@16:4 out=0x0017E373:1:{7|7|8} out=0x0017E373:1@4:1
// PON_TEST: out=0x0017E373:1@8:2 out=0x0017E373:1@12:3 out=0x0017E373:1@16:{4|4|5}
PON_FUNC(0x0015568E) s32 sfMemoryCard_HardDisk::ReadFile(s32 port, s32 slot, const char* dir, const char* file,
                                                       void* buf, s32 size) {
    if (port != g_sfHardDiskPort) return 0;
    XGameFindData findData;
    if (!FindSaveGame_Internal(&findData, dir, file)) {
        RimTrace("sfMemoryCard_HardDisk::LoadFile() - Could not find file %s\n", file);
        return 0;
    }
    u16 wideName[0x400];
    char path[0x1C4];
    SaveGame_AsciiToWide(file, wideName);
    if (XCreateSaveGame(g_sfMemoryCardRoot, wideName, OPEN_EXISTING, 0, path, sizeof(path)) != 0) return 0;
    strcpy(path + strlen(path), file);
    if (!FileExists_SanityCheck(path)) return 0;
    s32 ok = 0;
    sfFile_Xbox f;
    f.Open(path, g_sfOpenModeRead_002A0B30);
    u8 stored[SIGNATURE_SIZE];
    f.Read(stored, SIGNATURE_SIZE);
    f.Read(buf, size);
    void* context = XCalculateSignatureBegin(0);
    if (context != INVALID_HANDLE_VALUE) {
        u8 signature[SIGNATURE_SIZE];
        XCalculateSignatureUpdate(context, buf, size);
        XCalculateSignatureEnd(context, signature);
        if (memcmp(stored, signature, SIGNATURE_SIZE) != 0)
            RimTrace("sfMemoryCard_HardDisk::LoadFile() - Data signature doesn't match header signature for %s", file);
        else
            ok = 1;
    }
    return ok;
}

// Creates (or opens) the save game, writes the signature and the data and
// truncates the file there; the save game is deleted when the file cannot be
// written. Returns 1 whatever happens (0 for another port).
// PON_TEST: conv=thiscall args={8|0},int,str:PON,str:Matrix_PON_Game_3,ptr,{0|0x2570} ret=int
// PON_TEST: stub=0x0017D3D4:{0|0|0|5} stub=0x0015505C:{0|1|1} stub=0x0017E311:{-1|7|7}
// PON_TEST: out=0x0017D3D4:4:0x505C3A55 out=0x0017D3D4:4@4:0x5C4E4F deref=0x00154EF4:0:16
PON_FUNC(0x001557E9) s32 sfMemoryCard_HardDisk::WriteFile(s32 port, s32 slot, const char* dir, const char* file,
                                                        void* buf, s32 size) {
    if (port != g_sfHardDiskPort) return 0;
    g_sfMemoryCard_2D8928 = -1;
    u16 wideName[0x400];
    char path[0x400];
    SaveGame_AsciiToWide(file, wideName);
    if (XCreateSaveGame(g_sfMemoryCardRoot, wideName, OPEN_ALWAYS, 0, path, sizeof(path)) != 0) {
        XDeleteSaveGame(g_sfMemoryCardRoot, wideName);
        return 1;
    }
    strcpy(path + strlen(path), file);
    sfFile_Xbox f;
    f.Open(path, g_sfOpenModeWrite_002A0B34);
    void* context;
    if (!f.IsOpen() || (context = XCalculateSignatureBegin(0)) == INVALID_HANDLE_VALUE) {
        XDeleteSaveGame(g_sfMemoryCardRoot, wideName);
    } else {
        u8 signature[SIGNATURE_SIZE];
        XCalculateSignatureUpdate(context, buf, size);
        XCalculateSignatureEnd(context, signature);
        f.Write(signature, SIGNATURE_SIZE);
        f.Write(buf, size);
        f.vf10();
    }
    return 1;
}

// PON_TEST: conv=thiscall args={8|0|9},int ret=int
PON_FUNC(0x00155926) s32 sfMemoryCard_HardDisk::Format(s32 port, s32 slot) {
    return port == g_sfHardDiskPort;
}

// PON_TEST: conv=thiscall args={8|0|9},int ret=int poke=0x4F000100:0x002ABFAC
PON_FUNC(0x00155938) s32 sfMemoryCard_HardDisk::GetState(s32 port, s32 slot) {
    if (port != g_sfHardDiskPort) return 0;
    return vf20();
}

// "GetFunctionResult": only state 8 is supported (the last GetFileSize result).
// PON_TEST: conv=thiscall args={8|0|3|-1} ret=int poke=0x002D8924:{0|1|5}
PON_FUNC(0x00155950) s32 sfMemoryCard_HardDisk::StartWait(s32 op) {
    if (op != 8) {
        RimTrace("sfMemoryCard_HardDisk::GetFunctionResult() - Unsupported state %d\n", op);
        return 1;
    }
    return g_sfMemoryCardResult;
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00155974) void sfMemoryCard_HardDisk::GetSettingsName(char* buf) {
    sprintf(buf, "%s", "PON Settings");
}

// PON_TEST: conv=thiscall args=ptr,{0|3|-1} ret=void
PON_FUNC(0x0015598D) void sfMemoryCard_HardDisk::GetSaveName(char* buf, s32 index) {
    sprintf(buf, "Empty Space %d", index);
}

// Blocks a save of `size` data bytes takes: the data and its signature rounded
// up to 16 KB blocks, one 4 KB-rounded block, and one more.
// PON_TEST: conv=cdecl args={0|0x400|0x2570|0x3FEC|0x3FED} ret=int execute=0x00047495
PON_FUNC(0x001559A5) s32 sfMemoryCard_BlocksForFile(s32 size) {
    s32 data = SX3Heap_AlignUp(size + SIGNATURE_SIZE, SAVE_BLOCK_SIZE) / SAVE_BLOCK_SIZE;
    return data + SX3Heap_AlignUp(0x1000, SAVE_BLOCK_SIZE) / SAVE_BLOCK_SIZE + 1;
}

// PON_TEST: conv=thiscall ret=ptr execute=0x001559A5,0x00047495
PON_FUNC(0x001559D9) sfMemoryCard_HardDisk::sfMemoryCard_HardDisk() {
    s32 settings = sfMemoryCard_BlocksForFile(0x400);
    g_sfMemoryCardBlocksRequired = settings + sfMemoryCard_BlocksForFile(0x2570) * 4;
}

// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x00155A0E) void* __thiscall sfMemoryCard_HardDisk_DeletingDestructor(sfMemoryCard_HardDisk* self,
                                                                               u32 flags) {
    sfMemoryCard_HardDisk_Destruct(self);
    if (flags & 1) operator delete(self);
    return self;
}

// PON_TEST: conv=cdecl ret=void stub=0x00046D5B:0x4E000000 poke=0x4E000000:0x002ABFAC
// PON_TEST: stub=0x000D4240:{0|0|1}
PON_FUNC(0x00155A2A) void sfInitialiseMemoryCard_HardDisk() {
    g_memoryCard_002EFB50 = new (SF_MEMORYCARD_XBOX_FILE, 0x35B) sfMemoryCard_HardDisk;
    while (!g_memoryCard_002EFB50->Initialise())
        RimTrace("sfInitialiseMemoryCard_HardDisk():  Failed to init hard-disk memcard!\n");
}
