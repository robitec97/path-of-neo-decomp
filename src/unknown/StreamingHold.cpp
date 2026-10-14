// StreamingHold.cpp - 0x00155240-0x00155271 (file name unknown).
//
// Placement (hypothesis, see docs/findings/SF_File_SXSystem.md): the static
// std::string atexit thunks (0x0021B626 ...) show three units between
// MeshMender and the controller code: their header strings 0x002D88C8,
// 0x002D8900 and 0x002D892C lie between the sfFile_SXSystem / sfFile_Xbox type
// descriptors and the memory card's data. These two functions use their own
// BSS flag (0x0030FF58, before the memory card's 0x0030FF5C) and are called by
// sfFile_Xbox and by the XB file layer (XBFile.cpp), so they are taken as the
// unit of the middle string.
#include "unknown/StreamingHold.h"

void SX2Game_HoldStreaming(s32 hold);   // 0x00043246 (SX2Game.cpp)
PON_REF(0x00043246, &SX2Game_HoldStreaming);

// Whether this file holds the streaming.
PON_DATA(0x0030FF58) u8 g_streamingHeld;

// PON_TEST: conv=cdecl poke=0x0030FF58:{0|1|0x100}
PON_FUNC(0x00155240) void StreamingHold_On() {
    if (!g_streamingHeld) {
        SX2Game_HoldStreaming(1);
        g_streamingHeld = 1;
    }
}

// PON_TEST: conv=cdecl poke=0x0030FF58:{0|1|0x100}
PON_FUNC(0x00155259) void StreamingHold_Off() {
    if (g_streamingHeld) {
        SX2Game_HoldStreaming(0);
        g_streamingHeld = 0;
    }
}
