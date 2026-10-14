// XBMain.h - main() and Initialize() on the Xbox (XBMain.cpp, 0x001563F8-0x0015672C).
#pragma once
#include <pon/pon.h>

bool Initialize();                                   // 0x001563F8
void XB_PrintMemoryStatus();                         // 0x0015646D
void XB_DebugPrintf(const char* format, ...);        // 0x00156564
void XB_InitDiskMan();                               // 0x001566C3
