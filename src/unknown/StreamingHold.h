// StreamingHold.h - two helpers between SF_File_SXSystem.cpp and
// SF_MemoryCard_Xbox.cpp (0x00155240-0x00155271) that hold the game's streaming
// while a file operation keeps failing (file name unknown; names descriptive).
#pragma once
#include <pon/pon.h>

void StreamingHold_On();    // 0x00155240: holds streaming once (SX2Game_HoldStreaming(1))
void StreamingHold_Off();   // 0x00155259: releases a hold set by StreamingHold_On
