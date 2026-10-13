// DiskManRequest.h - CDiskManRequest, one read request of NoisePilot3's disk
// manager, the part the front end (game thread) and the back end (disk thread)
// share (functions 0x000F42FB-0x000F43C9; its field setters 0x000F0818-0x000F08B8
// were emitted with the back end's code).
//
// Class name and base from RTTI (.?AVCDiskManRequest@@, base CHeapBase, vftable
// 0x0029D308: scalar deleting destructor 0x000F43AE, operator= 0x000F4359,
// operator== 0x000F439C); derived classes CDiskManRequestBack (0x0029D01C) and
// CDiskManRequestFront (0x0029DEA4). No strings: method and member names are
// descriptive, from how CDiskManBack/CDiskManFront fill and read the fields
// ("requestRead(priority, file, offset, memoryType, buffer, size, cacheType,
// callback, context, userData, ...)", "Invalid memory type!", "Invalid cache
// type!"). File name after the class; directory unknown.
#pragma once
#include "NoisePilot3/unknown/HeapBase.h"

// The four bytes at +0x0C. They travel as one u32 in the courier packets between
// the front and the back end, and the setters rewrite the whole word.
struct SDiskManRequestInfo {
    u8 m_cacheType;    // 0x00: 0 sequential, 1 random, 2 super (CDiskManCache)
    u8 m_memoryType;   // 0x01: the front end accepts only 0
    u8 m_priority;     // 0x02: the request list is sorted by it, highest first
    u8 m_file;         // 0x03: back-end file slot, 0xFF = none (read as -1)
};

class CDiskManRequest : public CHeapBase {
public:
    // Called when a read completes (cdecl): bytes read, then the caller's two words.
    typedef void (*Callback)(u32 bytesRead, void* context, u32 userData);

    enum {
        FLAG_CANCELLED = 1,   // set by a cancel command; the request then ends
        FLAG_BLOCKING = 2,    // the requester waits for the result (no callback)
    };

    CDiskManRequest();                                                // 0x000F42FB
    virtual ~CDiskManRequest();                                       // 0x000F434E
    virtual CDiskManRequest& operator=(const CDiskManRequest& other); // 0x000F4359 (slot 1)
    virtual BOOL operator==(const CDiskManRequest& other);            // 0x000F439C (slot 2): same id

    // Out-of-line setters (emitted with CDiskManBack's code, 0x000F0818..).
    BOOL setFile(s32 file);          // 0x000F0818: -1 is stored as 0xFF
    BOOL setPriority(u8 priority);   // 0x000F0846
    BOOL setMemoryType(u8 type);     // 0x000F086B
    BOOL setCacheType(u8 type);      // 0x000F0892

    s32 getFile() const { return m_info.m_file == 0xFF ? -1 : m_info.m_file; }

    u32 m_flags;                // 0x04 FLAG_*
    s32 m_id;                   // 0x08 -1 until added to a request list
    SDiskManRequestInfo m_info; // 0x0C
    u32 m_offset;               // 0x10 file position to read from
    void* m_buffer;             // 0x14 destination
    u32 m_size;                 // 0x18 bytes wanted
    Callback m_callback;        // 0x1C NULL = blocking request
    void* m_context;            // 0x20 callback argument
    u32 m_userData;             // 0x24 callback argument
};
PON_SIZE(SDiskManRequestInfo, 4);
PON_SIZE(CDiskManRequest, 0x28);
