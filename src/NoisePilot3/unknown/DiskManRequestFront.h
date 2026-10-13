// DiskManRequestFront.h - CDiskManRequestFront, a read request as the disk
// manager's front end (game thread) keeps it: a CDiskManRequest plus its state,
// a copy of the file name and the byte count the back end reported.
//
// DECLARATIONS ONLY: the class's code (0x000F57EF-..., the translation unit
// after CDiskManFront's) belongs to the address range starting at 0x000F57EF
// and is not reconstructed yet; its members are bound to their original
// addresses with PON_REF in DiskManFront.cpp and config/symbols.d/DiskManFront.tsv.
// That file's owner may take this header over.
//
// Class name and base from RTTI (.?AVCDiskManRequestFront@@, base CDiskManRequest,
// vftable 0x0029DEA4: scalar deleting destructor 0x000F590D, the base's operator=
// and operator==, its own operator= 0x000F5929 and operator== 0x000F5810);
// setFilename from its message ("CDiskManRequestFront::setFilename():  Filename
// %s is too long!"). getFilename, the states and the members are descriptive.
#pragma once
#include "NoisePilot3/unknown/DiskManRequest.h"

class CDiskManRequestFront : public CDiskManRequest {
public:
    // m_state, as CDiskManFront::update (0x000F4ECB) dispatches it.
    enum {
        STATE_NONE = 0,     // finished: removed from the list
        STATE_READY = 1,    // new: capture the file, send the request to the back end
        STATE_SENT = 2,     // waiting for the back end's answer
        STATE_DONE = 3,     // read completely (or cancelled)
        STATE_FAILED = 4,   // read short
    };

    CDiskManRequestFront();            // 0x000F57EF
    virtual ~CDiskManRequestFront();   // 0x000F584F: frees m_filename
    virtual CDiskManRequestFront& operator=(const CDiskManRequestFront& other);   // 0x000F5929 (slot 3)
    virtual BOOL operator==(const CDiskManRequestFront& other);                   // 0x000F5810 (slot 4)

    // 0x000F584B: returns m_filename (identical code folded with
    // sgVertexBuffer_Xbox's vftable slot 2; called out of line).
    const char* getFilename();
    // 0x000F588F: a heap copy of `name` (NULL frees it); fails when the name
    // needs more than 0x60 bytes or the NoisePilot3 heap is full.
    BOOL setFilename(const char* name);

    u32 m_state;        // 0x28 STATE_*
    char* m_filename;   // 0x2C
    u32 m_bytesRead;    // 0x30 reported by the back end
};
PON_SIZE(CDiskManRequestFront, 0x34);
