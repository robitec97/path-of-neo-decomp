// CriticalSection.h - CCriticalSection, NoisePilot3's wrapper of a kernel
// RTL_CRITICAL_SECTION (functions 0x000F030F-0x000F03B9).
//
// Class name and base from RTTI (.?AVCCriticalSection@@, base CHeapBase,
// vftable 0x0029B8BC: scalar deleting destructor 0x000F039E); method names
// enter/leave from its messages ("CCriticalSection::enter():  Critical section
// not set up!"); setup/shutdown are descriptive (they follow the setup/shutdown
// pattern of every NoisePilot3 class). File name after the class; directory
// unknown.
#pragma once
#include <xbox/xboxkrnl.h>

#include "NoisePilot3/unknown/HeapBase.h"

class CCriticalSection : public CHeapBase {
public:
    CCriticalSection();            // 0x000F030F
    virtual ~CCriticalSection();   // 0x000F0371: clears m_isSetup (no kernel call)
    BOOL shutdown();               // 0x000F0325: clears m_isSetup
    BOOL enter();                  // 0x000F032D
    BOOL leave();                  // 0x000F034F
    BOOL setup();                  // 0x000F0380: RtlInitializeCriticalSection once

    u32 m_isSetup;                    // 0x04
    RTL_CRITICAL_SECTION m_section;   // 0x08
};
PON_SIZE(CCriticalSection, 0x24);
