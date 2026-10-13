// DiskManFile.h - CDiskManFile, the disk manager's file: a name and an XAPI file
// handle; every operation retries until it succeeds, reporting the first
// failure (and the recovery) to the disc-error callback (functions
// 0x000F3D53-0x000F42FA).
//
// Class name and base from RTTI (.?AVCDiskManFile@@, base CHeapBase, vftable
// 0x0029D034: scalar deleting destructor 0x000F3E6B, operator= 0x000F4199);
// method names from its messages (setup, open, seek, getSize,
// getCurrentPosition, operator=, read). close, shutdown, notifyError and wait
// are descriptive, as are the members. File name after the class; directory
// unknown. Its .rdata (vftable, strings) follows CDiskManRequestBack's vftable.
#pragma once
#include "NoisePilot3/unknown/HeapBase.h"
#include "NoisePilot3/unknown/NP3Xapi.h"

#define DISKMAN_MAX_FILENAME 0x60

class CDiskManFile : public CHeapBase {
public:
    // Disc callbacks (cdecl), installed by CDiskManBack::setup(): ejected /
    // returned, and error / recovered.
    typedef void (*Notify)(BOOL flag);

    enum {
        FLAG_SETUP = 1,    // named (setup() succeeded)
        FLAG_READ = 2,     // opened for reading (else writing)
        FLAG_CREATE = 4,   // opened with create (CREATE_*), else OPEN_*
        FLAG_ALWAYS = 8,   // CREATE_ALWAYS / OPEN_ALWAYS, else CREATE_NEW / OPEN_EXISTING
    };

    CDiskManFile();                                             // 0x000F3D53
    virtual ~CDiskManFile();                                    // 0x000F3DC6
    virtual CDiskManFile& operator=(const CDiskManFile& other); // 0x000F4199 (slot 1)

    BOOL close();                                               // 0x000F3D74
    BOOL notifyError(BOOL recovered);                           // 0x000F3D9B
    BOOL shutdown();                                            // 0x000F3DB1
    BOOL setup(const char* name);                               // 0x000F3DDC
    static BOOL wait(u32 microseconds);                         // 0x000F3E53
    BOOL open(BOOL read, BOOL create, BOOL always);             // 0x000F3E87
    BOOL seek(s32 offset, s32 offsetHigh, u32 origin);          // 0x000F3FD1: 0 begin, 1 current, 2 end
    BOOL getSize(u32* size);                                    // 0x000F408D
    BOOL getCurrentPosition(u32* position);                     // 0x000F410C
    BOOL read(u32 size, void* buffer, BOOL exact, u32* total);  // 0x000F4215

    // Flag setters (the linker folded them with identical code elsewhere).
    void setRead(BOOL value);     // 0x000C99F1
    void setCreate(BOOL value);   // 0x000E3EBC
    void setAlways(BOOL value);   // 0x000D3454

    u32 m_flags;                         // 0x04 FLAG_*; 0xC after construction
    HANDLE m_handle;                     // 0x08 INVALID_HANDLE_VALUE when closed
    char m_name[DISKMAN_MAX_FILENAME];   // 0x0C '/' converted to '\'

    static Notify s_onDiscEject;   // 0x0030B6C4
    static Notify s_onDiscError;   // 0x0030B6C8
};
PON_SIZE(CDiskManFile, 0x6C);
