// Sleeper.h - CSleeper, NoisePilot3's sleep service (a CSingleton), and the
// CSingleton<CSleeper> members of its file (functions 0x000F03BA-0x000F0429).
//
// Class names and bases from RTTI (CSleeper: base CSingleton<CSleeper>, vftable
// 0x0029B944, whose only slot is the vector deleting destructor 0x0002BE96 in the
// game file that first allocates the singleton; CSingleton<CSleeper>: vftable
// 0x0029B93C). sleep() is a descriptive name: it sleeps max(us / 1000, 1)
// milliseconds unless `us` is 0. CSleeper has no destructor of its own (its
// vector deleting destructor passes ~CSingleton<CSleeper> 0x000F03FA to the
// runtime iterator). File name after the class; no strings of its own, so its
// boundary with CThread's file is inferred from the class order in .rdata.
#pragma once
#include "NoisePilot3/unknown/Singleton.h"

class CSleeper : public CSingleton<CSleeper> {
public:
    CSleeper();                     // 0x000F03E8
    BOOL sleep(u32 microseconds);   // 0x000F0405
};
PON_SIZE(CSleeper, 4);

// CSingleton<CSleeper>: constructor 0x000F03BA, destructor 0x000F03FA, scalar
// deleting destructor 0x000F03CC (this file); create() 0x0002BEFB and the
// instance pointer 0x002EB6A4 are mapped in Sleeper.cpp.
