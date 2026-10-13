// Ticker.h - CTicker, NoisePilot3's millisecond stopwatch over the kernel tick
// count (functions 0x000F0620-0x000F0696).
//
// Class name and base from RTTI (.?AVCTicker@@, base CHeapBase, vftable
// 0x0029B9F8: scalar deleting destructor 0x000F067B, virtual operator=
// 0x000F062B). Same layout and code as the game's CSX3Ticker
// (src/Matrix/Shared/General/SX3Ticker.h): the linker folded identical
// functions, so CTicker's update() is CSX3Ticker::update (0x000495C8) and the
// two vftables share slot 1, which lies in this file. getTime() is a
// descriptive name. File name after the class; directory unknown.
#pragma once
#include "NoisePilot3/unknown/HeapBase.h"

class CTicker : public CHeapBase {
public:
    CTicker();                                           // 0x000F0657
    virtual ~CTicker();                                  // 0x000F0620
    virtual CTicker& operator=(const CTicker& other);    // 0x000F062B (slot 1)

    BOOL update();     // folded with CSX3Ticker::update (0x000495C8)
    u32 getTime();     // 0x000F064A: update(), then the last tick count

    u32 m_lastTick;    // 0x04: GetTickCount() at the last update()
    u32 m_tracked;     // 0x08: milliseconds accumulated while tracking
    BOOL m_tracking;   // 0x0C: compared with 1
};
PON_SIZE(CTicker, 0x10);

// NoisePilot3's clock, read by the disk manager and the audio code through
// getTime(). Never constructed (zero-initialised .bss; no code stores its
// vptr), which works because getTime() only touches the data members.
// Name descriptive.
extern CTicker g_np3Ticker_0030ACE4;
