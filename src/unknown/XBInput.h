// XBInput.h - the Xbox controller code (0x00155A94-0x001563F7; file name unknown,
// names descriptive except Controller_SetState and siLockPlayerController_Xbox,
// which its messages name). It reads the four gamepads through XInput and fills
// the game's pads (Pad.h): digital buttons become 255, analog buttons and
// thumb-stick directions add their values, through a 25-entry button map.
#pragma once
#include <pon/pon.h>

#include "unknown/Pad.h"

// XAPI's XINPUT_STATE.
struct XInputState {
    u32 packetNumber;       // 0x00
    u16 buttons;            // 0x04: digital buttons (1 up, 2 down, 4 left, 8 right, 0x10 start, 0x20 back, 0x40/0x80 thumbs)
    u8 analog[8];           // 0x06: A, B, X, Y, black, white, left trigger, right trigger
    s16 thumbLX;            // 0x0E
    s16 thumbLY;            // 0x10
    s16 thumbRX;            // 0x12
    s16 thumbRY;            // 0x14
};
PON_SIZE(XInputState, 0x18);   // 0x16 bytes of data, 4-byte aligned

// One gamepad port (0x68 bytes, four at 0x0030FF68).
#pragma pack(push, 1)
struct XBController {
    u8 caps[0x19];          // 0x00: XINPUT_CAPABILITIES (XInputGetCapabilities)
    u32 feedbackStatus;     // 0x19: XINPUT_FEEDBACK (packed): header status (ERROR_IO_PENDING while busy)
    u8 feedbackHeader[0x3E];   // 0x1D: rest of the header
    u16 rumbleLeft;         // 0x5B: motor 5
    u16 rumbleRight;        // 0x5D: motor 4
    u8 m_5F;
    void* handle;           // 0x60: XInputOpen handle, NULL when no pad
    u8 connected;           // 0x64: set when the pad was inserted this update
    u8 m_65[3];
};
#pragma pack(pop)
PON_SIZE(XBController, 0x68);
PON_OFFSET(XBController, feedbackStatus, 0x19);
PON_OFFSET(XBController, rumbleLeft, 0x5B);
PON_OFFSET(XBController, handle, 0x60);

extern XBController g_xbControllers[4];   // 0x0030FF68
extern s32 g_xbButtonMap[PAD_BUTTONS];    // 0x00310108: pad button of each source button (identity)
extern Pad* g_xbPads[4];                  // 0x00310188: [0] the player's pad, [1] the debug pad
extern s32 g_xbPlayerPort;                // 0x002D8984: -1 until locked
extern s32 g_xbDebugPort;                 // 0x002D8988: -1 until locked

u64 XB_ReadTimeStamp();                                   // 0x00155A94: rdtsc
void Controller_SetState(s32 state);                      // 0x00155A97
bool XBInput_Init();                                      // 0x00155AF1
void XBInput_ApplyDeadZone(XInputState* state);           // 0x00155BB1
s32 XBInput_ThumbValue(s16 value);                        // 0x00155C34
void XBInput_MapState(XInputState* state, s32 padIndex);  // 0x00155C8D (/GL: ECX, EAX)
void XBInput_PollSecondPad();                             // 0x00155E35
s32 XBInput_PollControllers(s32 unused);                  // 0x00155E8F
s32 XBInput_FindActivePort();                             // 0x0015600F
void siLockPlayerController_Xbox();                       // 0x0015602C
void siUnlockPlayerController_Xbox();                     // 0x001560CE
s32 XBInput_GetDebugPort();                               // 0x00156106
void XBInput_Update();                                    // 0x0015610C
void XBInput_InitPads();                                  // 0x001562F3
