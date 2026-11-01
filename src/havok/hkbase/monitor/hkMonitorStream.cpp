// hkMonitorStream.cpp - Havok library (hkbase): the timer stream singleton
// (0x00206430-0x0020650B).
//
// Library code reconstructed from the binary (no RTTI, no strings of its own).
// The library's timers (e.g. "TtConvexWelder" in 0x00188E30) append 12-byte
// records {name, rdtsc} at the stream's current pointer (0x003969DC) while it
// is below the end pointer (0x003969E0); the stream itself lives in four
// globals (0x003969D8-0x003969E4). This 8-byte singleton (list node
// 0x002EA3F4, instance 0x003969E8, vftable 0x002B9FDC) clears them when it is
// created and frees the buffer when it is destroyed. The class name is a
// hypothesis (the timers are Havok's monitor stream); field names describe use.
#include "havok/hkbase/hkbase.h"

// The memory class of the stream singleton (operator new / delete).
enum { HK_MEMCLASS_MONITOR = 0x16 };

// The stream (static data: start of the buffer, the write position, the end
// the timers test against, and a fourth pointer cleared with them).
extern char* g_hkMonitorStreamStart_003969D8;
extern char* g_hkMonitorStreamCurrent_003969DC;
extern char* g_hkMonitorStreamEnd_003969E0;
extern char* g_hkMonitorStreamCapacity_003969E4;
PON_REF(0x003969D8, &g_hkMonitorStreamStart_003969D8);
PON_REF(0x003969DC, &g_hkMonitorStreamCurrent_003969DC);
PON_REF(0x003969E0, &g_hkMonitorStreamEnd_003969E0);
PON_REF(0x003969E4, &g_hkMonitorStreamCapacity_003969E4);

class hkMonitorStream : public hkReferencedObject {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_MONITOR)
    hkMonitorStream() {
        g_hkMonitorStreamStart_003969D8 = 0;
        g_hkMonitorStreamCapacity_003969E4 = 0;
        g_hkMonitorStreamCurrent_003969DC = 0;
        g_hkMonitorStreamEnd_003969E0 = 0;
    }
    ~hkMonitorStream();   // vftable 0x002B9FDC slot 0: the deleting destructor 0x002064A0
    static hkReferencedObject* create();
};
PON_SIZE(hkMonitorStream, 8);

// ---- test fixtures --------------------------------------------------------------
// "mem": the memory singleton with the pool's real vftable (its slots run as calls).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "stream": a stream with all four pointers set.
// PON_FIXTURE stream: poke=0x003969D8:{0x4C000000|0} poke=0x003969DC:0x4C000040
// PON_FIXTURE stream: poke=0x003969E0:0x4C000FF0 poke=0x003969E4:0x4C001000

// Frees the buffer (hkMemory slot 1, also when it is NULL) and clears the
// stream.
// PON_TEST: conv=thiscall ret=void use=mem use=stream poke=0x4F000100:0x002B9FDC
PON_FUNC(0x00206430) hkMonitorStream::~hkMonitorStream() {
    g_hkMemory_0037B1A0->deallocate(g_hkMonitorStreamStart_003969D8);
    g_hkMonitorStreamStart_003969D8 = 0;
    g_hkMonitorStreamCapacity_003969E4 = 0;
    g_hkMonitorStreamCurrent_003969DC = 0;
    g_hkMonitorStreamEnd_003969E0 = 0;
}

// The singleton's creation function (list node 0x002EA3F4): a new empty stream.
// PON_TEST: ret=ptr use=mem use=stream stub=0x00182EE0:0x4C100000
PON_FUNC(0x002064D0) hkReferencedObject* hkMonitorStream::create() {
    return new hkMonitorStream;
}
