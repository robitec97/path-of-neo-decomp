// SF_MemoryCard_Xbox.h - the hard-disk "memory card" of
// Z:\M3\Code\SF_FileSystem\Xbox\SF_MemoryCard_Xbox.cpp (0x00155272-0x00155A93).
//
// sfMemoryCard_HardDisk (RTTI; vftable 0x002ABFAC, 26 slots) implements the
// CMemoryCard interface of LoadSaveManager.h on the Xbox hard disk: save games
// are XAPI save-game directories on "U:\" (XCreateSaveGame / XFindFirstSaveGame /
// XDeleteSaveGame), each holding one file that starts with a 0x14-byte XAPI
// content signature of the data. Port 8 (g_sfHardDiskPort) is the hard disk;
// every other port fails. Slot names follow LoadSaveManager.h (descriptive);
// DeleteFile, LoadFile, GetFunctionResult and sfInitialiseMemoryCard_HardDisk
// are named by messages.
#pragma once
#include <pon/pon.h>

#include "unknown/LoadSaveManager.h"

// XAPI's XGAME_FIND_DATA (0x344 bytes): WIN32_FIND_DATA, the directory, then the
// save game's display name (wide) at +0x244.
struct XGameFindData {
    u8 findData[0x244];        // 0x000: WIN32_FIND_DATA + szSaveGameDirectory (not read here)
    u16 saveGameName[0x80];    // 0x244: szSaveGameName (WCHAR)
};
PON_SIZE(XGameFindData, 0x344);

class sfMemoryCard_HardDisk : public CMemoryCard {
public:
    sfMemoryCard_HardDisk();                                         // 0x001559D9
    // Slot 0 (0x00155A0E) and the destructor 0x00155405 are free functions below:
    // the destructor jumps to the out-of-line ~CMemoryCard (0x0003B6E8), which a
    // C++ destructor would inline.
    virtual s32 Format(s32 port, s32 slot) override;                          // 2: 0x00155926
    virtual s32 GetState(s32 port, s32 slot) override;                        // 3: 0x00155938
    virtual s32 HasFreeSpace(s32 port, s32 slot, s32 size) override;          // 4: 0x00155416
    virtual s32 GetBlocks(s32 size) override;                                 // 6: 0x00155454 (0)
    virtual s32 CreateDir(s32 port, s32 slot, const char* dir) override;      // 7: 0x00155459 (also slot 12)
    virtual s32 FindDir(s32 port, s32 slot, const char* dir, s32* found) override;   // 8: 0x0015546B
    virtual s32 vf09(s32 a, s32 b, s32 c, s32 d) override;                    // 9: 0x0015548B (also slot 10)
    virtual s32 vf11(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f) override;      // 11: 0x0015549D
    virtual s32 GetFileSize(s32 port, s32 slot, const char* dir, const char* file, s32* size) override;   // 13: 0x001554EA
    // DeleteFile(port, slot, dir, file): the interface declares four words.
    virtual s32 vf14(s32 port, s32 slot, s32 dir, s32 file) override;         // 14: 0x00155612 (DeleteFile)
    virtual s32 ReadFile(s32 port, s32 slot, const char* dir, const char* file, void* buf, s32 size) override;    // 15: 0x0015568E (LoadFile)
    virtual s32 WriteFile(s32 port, s32 slot, const char* dir, const char* file, void* buf, s32 size) override;   // 16: 0x001557E9
    virtual void GetSettingsName(char* buf) override;                         // 17: 0x00155974
    virtual s32 DeleteDir(s32 port, s32 slot, const char* dir) override;      // 18: 0x00155410 (1; also slot 19)
    virtual s32 StartWait(s32 op) override;                                   // 24: 0x00155950 (GetFunctionResult)
    virtual void GetSaveName(char* buf, s32 index) override;                  // 25: 0x0015598D
    // Slots 1, 5, 20-23 are shared code of other files (0x000D4240, 0x00146173,
    // 0x000187A3, 0x00160494).
};
PON_SIZE(sfMemoryCard_HardDisk, 0x10);

void __thiscall sfMemoryCard_HardDisk_Destruct(sfMemoryCard_HardDisk* self);                    // 0x00155405
void* __thiscall sfMemoryCard_HardDisk_DeletingDestructor(sfMemoryCard_HardDisk* self, u32 flags);   // 0x00155A0E

// Creates the card (g_memoryCard 0x002EFB50) and initialises it until it succeeds.
void sfInitialiseMemoryCard_HardDisk();                              // 0x00155A2A
// The blocks the game's saves need (settings + four games), for the dashboard.
s32 sfMemoryCard_GetBlocksRequired();                                // 0x00155272
// Boots the dashboard's memory screen asking for that many blocks.
void sfMemoryCard_LaunchDashboard();                                 // 0x001553C6
