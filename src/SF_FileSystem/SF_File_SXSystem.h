// SF_File_SXSystem.h - the platform files of Z:\M3\Code\SF_FileSystem\SF_File_SXSystem.cpp
// (0x00154D07-0x0015523F): sfFile_SXSystem (declared in SF_Serialiser.h) and
// sfFile_Xbox.
//
// Class names are original (RTTI); member names are descriptive (hypotheses),
// except Open/Read/Write, which RIMTRACE messages name ("sfFile_Xbox::Open()",
// "sfFile_SXSystem::Read", ...).
//
//   * sfFile_SXSystem (vftable 0x002ABC74, 8 bytes) reads game files through the
//     XB file layer (wad entries or disc files, XBFile.h); it keeps its state in a
//     0x14-byte record allocated by the constructor.
//   * sfFile_Xbox (vftable 0x002ABE1C, 0x2C bytes) is a plain XAPI file
//     (CreateFileA / ReadFile / WriteFile); names without a drive get "D:\".
//     The memory card (SF_MemoryCard_Xbox.cpp) and the shader loader use it.
#pragma once
#include <pon/pon.h>

#include "SF_FileSystem/SF_Serialiser.h"
#include "SU/DkString.h"

// ---- sfFile_SXSystem's record (0x14 bytes; m_handle of sfFile_SXSystem) ------------
struct sfFile_SXSystemHandle {
    void* file;             // 0x00: XB file handle (XBFile_Open), NULL when closed
    u8 open;                // 0x04: bool
    s32 mode;               // 0x08: open mode (SF_MODE_*)
    const char* name;       // 0x0C: the name passed to Open (not copied)
    s32 size;               // 0x10: length, read when opened for reading (never initialised)

    // Inline constructor (in the original's sfFile_SXSystem constructor).
    sfFile_SXSystemHandle();
};
PON_SIZE(sfFile_SXSystemHandle, 0x14);

// The read mode constant 5 (read | binary) of SF_Serialiser.cpp's group (0x002A0B30).
extern const int g_sfOpenModeRead_002A0B30;

inline sfFile_SXSystemHandle::sfFile_SXSystemHandle() {
    file = NULL;
    open = 0;
    mode = g_sfOpenModeRead_002A0B30;
    name = NULL;
}

// ---- sfFile_Xbox (vftable 0x002ABE1C, 0x2C bytes) -----------------------------------
// Mode bits beyond SF_Serialiser.h's: 0x10 = sequential access (else random
// access), 0x20 = the file must exist (as for reading).
class sfFile_Xbox : public sfFileBase {
public:
    sfFile_Xbox();                                        // 0x001551B9
    virtual ~sfFile_Xbox();                               // 0: 0x001551E2 (deleting 0x00155224)
    virtual bool Open(const char* name, int mode);        // 1: 0x00154EF4
    virtual bool Close();                                 // 2: 0x00155031
    virtual bool IsOpen();                                // 3: 0x0015505C
    virtual int Read(void* data, int size);               // 4: 0x001550E3
    virtual int Write(const void* data, int size);        // 5: 0x00155150
    virtual int Seek(int offset, int origin);             // 7: 0x00155066
    virtual int GetLength();                              // 8: 0x00155092
    virtual bool IsEOF();                                 // 9: 0x0015509D
    virtual void vf10();                                  // 10: 0x001550C1 (SetEndOfFile: truncates at the position)
    virtual int Tell();                                   // 11: 0x001550CA
    virtual void vf12(int type);                          // 12: 0x001550D9 (sets the file type)
    virtual int GetFileType();                            // 13: 0x001551DA
    virtual int GetMode();                                // 14: 0x001551DE

    void* m_handle;        // 0x04: HANDLE, INVALID_HANDLE_VALUE (-1) when closed
    DkString m_name;       // 0x08: never assigned in this file (the error messages print it)
    s32 m_mode;            // 0x24: open mode, 0 when closed
    s32 m_type;            // 0x28: file type (slots 12/13)
};
PON_SIZE(sfFile_Xbox, 0x2C);
PON_OFFSET(sfFile_Xbox, m_name, 0x08);
PON_OFFSET(sfFile_Xbox, m_mode, 0x24);
