// DiskManRequestBack.h - CDiskManRequestBack, a read request as the disk
// manager's back end (disk thread) processes it: a CDiskManRequest plus the
// state machine run by CDiskManBack::update (functions 0x000F3CB5-0x000F3D52).
//
// Class name and base from RTTI (.?AVCDiskManRequestBack@@, base
// CDiskManRequest, vftable 0x0029D01C: scalar deleting destructor 0x000F3D37,
// the base's operator= and operator==, then its own operator= 0x000F3CE8 and
// operator== 0x000F3D25). No strings: member and state names are descriptive
// (CDiskManBack's messages name requestStateReady and requestStateProcessing).
// File name after the class; directory unknown. Its .rdata is the vftable only,
// between CDiskManCache's strings and CDiskManFile's vftable.
#pragma once
#include "NoisePilot3/unknown/DiskManRequest.h"

class CDiskManRequestBack : public CDiskManRequest {
public:
    // m_state, as CDiskManBack::updateRequest (0x000F20ED) dispatches it.
    enum {
        STATE_NONE = 0,         // finished: removed from the list
        STATE_READY = 1,        // new: check the file
        STATE_PROCESSING = 2,   // fetch the next piece into a cache slot
        STATE_FETCHED = 3,      // a cache slot holds it
        STATE_COPYING = 4,      // copy it to the caller's buffer
        STATE_COPIED = 5,       // advance; done or back to processing
        STATE_DONE = 6,         // report success (or cancellation)
        STATE_FAILED = 7,       // report failure
    };

    CDiskManRequestBack();            // 0x000F3CB5
    virtual ~CDiskManRequestBack();   // 0x000F3CDD
    virtual CDiskManRequestBack& operator=(const CDiskManRequestBack& other);   // 0x000F3CE8 (slot 3)
    virtual BOOL operator==(const CDiskManRequestBack& other);                  // 0x000F3D25 (slot 4)

    u32 m_state;      // 0x28 STATE_*
    u32 m_done;       // 0x2C bytes copied so far
    s32 m_frontId;    // 0x30 the front end's request id, -1 for the back end's own requests
    s32 m_slot;       // 0x34 cache slot locked for this request, -1 = none
    void* m_data;     // 0x38 the fetched piece inside that slot
    u32 m_dataSize;   // 0x3C its size
};
PON_SIZE(CDiskManRequestBack, 0x40);
