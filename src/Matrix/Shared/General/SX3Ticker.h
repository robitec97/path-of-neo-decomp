// SX3Ticker.h - CSX3Ticker, a millisecond stopwatch over the kernel tick count
// (functions 0x000495C8-0x0004968D).
//
// Class name from RTTI (.?AVCSX3Ticker@@, vftable 0x00284AD0) and the messages
// "CSX3Ticker::beginTracking()" / "CSX3Ticker::endTracking()". The file name
// follows Shiny's convention (CSX3Player in SX3Player.cpp); its directory
// follows the link order: the code lies between SX3Player.cpp and SXCamera.cpp,
// both in Z:\M3\Code\Matrix\Shared\General, which are linked alphabetically
// (hypothesis for both). Other method names are descriptive.
//
// NoisePilot3's CTicker (vftable 0x0029B9F8) has the same layout and code: the
// linker folded identical functions, so CTicker calls CSX3Ticker::update()
// (0x000495C8) and both vftables share slot 1 (0x000F062B, in CTicker's file).
#pragma once
#include <pon/pon.h>

class CSX3Ticker {
public:
    CSX3Ticker();                                           // 0x00049654
    virtual ~CSX3Ticker();                                  // inline; slot 0: 0x00049671 (deleting)
    // Slot 1 (0x000F062B, shared with CTicker): copies +4/+8/+C unless the
    // argument is `this`, returns `this`. Hypothesis: a virtual operator=.
    virtual CSX3Ticker& operator=(const CSX3Ticker& other);

    BOOL update();                                          // 0x000495C8
    BOOL reset();                                           // 0x000495E8
    BOOL beginTracking();                                   // 0x000495F9
    BOOL endTracking();                                     // 0x00049621
    u32 getTrackedTime();                                   // 0x00049647

    u32 m_lastTick;     // 0x04: GetTickCount() at the last update()
    u32 m_tracked;      // 0x08: milliseconds accumulated while tracking
    BOOL m_tracking;    // 0x0C: compared with 1
};
PON_SIZE(CSX3Ticker, 0x10);
