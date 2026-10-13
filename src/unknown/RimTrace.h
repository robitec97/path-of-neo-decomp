// RimTrace.h - the RIMTRACE debug print (0x00117227). Its source file is not
// identified yet; its own NULL-format message names the RIMTRACE macro.
#pragma once
#include <pon/pon.h>

void RimTrace(const char* format, ...);
PON_REF(0x00117227, &RimTrace);

// 0x000187A3: returns 0; a debug hook compiled out of this build (hypothesis).
int Stub_000187A3(int a);
PON_REF(0x000187A3, &Stub_000187A3);
