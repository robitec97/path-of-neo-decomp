// hkFoldedStubs.cpp - the two Havok bodies whose only copies lie in CRI
// Sofdec's code (0x001D66A0, 0x001E65B0).
//
// The linker folded identical functions (/OPT:ICF): one body serves several
// libraries, and for these two the copy it kept sits between CRI's movie
// modules (MWSFD and MPV, docs/findings/havok3_scope.md). The rest of
// 0x001D2000-0x001F9113 is CRI Sofdec, which the port replaces; Havok still
// needs these two at their original addresses (a vftable slot and a function
// table hold them), so they are reconstructed here as library code. The CRI
// identities are listed with each function (docs/findings/hkFoldedStubs.md).
#include "Matrix/Shared/havok/SX2BaseSystem.h"

// An empty function (`ret`). Its uses (no argument is read, so the
// conventions do not matter; descriptive name):
//   - slot 1 of the Havok vftable 0x002B0554 (an 8-byte hkReferencedObject
//     singleton, instance 0x0037B1B0, created by 0x001838E0);
//   - the default entry of three 32x32 function tables that 0x001975B0 fills
//     (a collision-dispatcher-like table: hypothesis);
//   - direct calls from Havok 0x001A8E30 (at 0x001A93EA, ECX = a local object)
//     and 0x001AA5F0 (at 0x001AA690);
//   - CRI: many direct calls and the CRI table at 0x002E4C6C.
// PON_TEST: conv=cdecl ret=void seeds=8
PON_FUNC(0x001D66A0) void hkEmptyFunction_001D66A0() {}

// hkStreamWriter's default tell(): no position (-1). Slot 6 of
// hkDebugConsoleStreamWriter's RTTI vftable (0x0029EB68), which does not
// override it; hkStdioStreamWriter's slot 6 is its ftell (0x000FAD6F), and the
// neighbouring defaults are seekTellSupported = false (0x0019CD00) and
// seek = failure (0x00184590). CRI's MPV calls the same body directly (from
// 0x001E1AD0 and 0x001E2810).
// PON_TEST: conv=thiscall this=ptr ret=int seeds=8
PON_FUNC(0x001E65B0) int hkStreamWriter::tell() const {
    return -1;
}
