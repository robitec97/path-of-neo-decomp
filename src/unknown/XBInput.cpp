// XBInput.cpp - the Xbox controller code, 0x00155A94-0x001563F7 (file name unknown;
// see XBInput.h).
//
// Placement (observed): starts after SF_MemoryCard_Xbox.cpp's last function. Its
// .data: the 1/733.3 MHz double 0x002D8970 (XBRender's timer scales the rdtsc
// value of 0x00155A94 with it), the controller state words 0x002D897C-0x002D8990,
// the per-unit header std::string 0x002D8994 (atexit thunk 0x0021B653), then
// 0x002D89B0/0x002D89B4; its BSS 0x0030FF68-0x0031019C. The next unit (main /
// Initialize, XBMain.cpp) has the header string 0x002D89B8.
//
// Original quirks: SetMotor drives the motors of the player's port whatever pad
// it is called on; the thumb-stick values reach the pads through x87 code
// (int -> float conversions), the rest is integer code.
#include "unknown/XBInput.h"

#include <pon/crt.h>

#include "unknown/RimTrace.h"

extern "C" {
// XAPI (config/symbols.d/SF_File_SXSystem.tsv).
struct XppDeviceType;
extern XppDeviceType g_DeviceType_Gamepad;   // XDEVICE_TYPE_GAMEPAD
extern XppDeviceType g_DeviceType_MU;        // XDEVICE_TYPE_MEMORY_UNIT
struct XDevicePrealloc {
    XppDeviceType* type;
    DWORD count;
};
void __stdcall XInitDevices(DWORD count, XDevicePrealloc* types);
DWORD __stdcall XGetDevices(XppDeviceType* type);
int __stdcall XGetDeviceChanges(XppDeviceType* type, DWORD* insertions, DWORD* removals);
void* __stdcall XInputOpen(XppDeviceType* type, DWORD port, DWORD slot, void* parameters);
void __stdcall XInputClose(void* handle);
DWORD __stdcall XInputGetCapabilities(void* handle, void* caps);
DWORD __stdcall XInputGetState(void* handle, XInputState* state);
DWORD __stdcall XInputSetState(void* handle, void* feedback);
}

#define ERROR_IO_PENDING 0x3E5

// ---- the UI manager as seen from here (LouieManager.h / Overlays.h) ---------------------
class XBInputChoicePrompt {   // CChoicePromptOverlay
public:
    void SendEventC();                        // 0x000F8756
    void ShowDefault(const s32* extra);       // 0x000F9B59
};
class XBInputPauseMenu {      // CPauseMenuOverlay
public:
    void Toggle();                            // 0x000F8664
};
class XBInputLouie {          // LouieManager (*0x002EFB4C)
public:
    void UsePlayerPad();                      // 0x001446C0

    XBInputChoicePrompt* m_00;   // 0x00: the active overlay (a choice prompt)
    u8 m_04[0x0C - 0x04];
    XBInputPauseMenu* m_0C;      // 0x0C: the pause menu
    u8 m_10[0x25 - 0x10];
    u8 m_25;                     // 0x25: flag 4 = "controller removed" prompt shown
    u8 m_26[0x630 - 0x26];
    u8 m_630;                    // 0x630: bit 0 tested before the prompt is closed
};
PON_OFFSET(XBInputLouie, m_25, 0x25);
PON_OFFSET(XBInputLouie, m_630, 0x630);
PON_REF(0x000F8756, &XBInputChoicePrompt::SendEventC);
PON_REF(0x000F9B59, &XBInputChoicePrompt::ShowDefault);
PON_REF(0x000F8664, &XBInputPauseMenu::Toggle);
PON_REF(0x001446C0, &XBInputLouie::UsePlayerPad);

extern XBInputLouie* g_xbLouie_002EFB4C;
PON_REF(0x002EFB4C, &g_xbLouie_002EFB4C);

BOOL LoadSave_IsEnabled();          // 0x0003B68E (LoadSaveManager.cpp)
PON_REF(0x0003B68E, &LoadSave_IsEnabled);
bool SX2Game_PausePressed();        // 0x00041DE0 (SX2Game.cpp)
PON_REF(0x00041DE0, &SX2Game_PausePressed);

// Pad.cpp's functions and data.
PON_REF(0x0003A629, &Pads_Init);
PON_REF(0x0003A65F, &Pad_SetFlag_002CDC38);
PON_REF(0x0003A99D, &Pads_Find);
PON_REF(0x0003A9DA, &Pad_FillMinusOne);
PON_REF(0x0003A9E9, &Pad_UpdateRepeat);
PON_REF(0x0003AC28, &Pads_FindDown);
PON_REF(0x0003AEEE, &Pad_Update);
PON_REF(0x0003A843, &Pad::IsConnected);
PON_REF(0x0003A84C, &Pad::IsPressed);
PON_REF(0x0003ABDE, &Pad::ClearButtons);
PON_REF(0x0003AC0D, &Pad::Force);
PON_REF(0x002EB870, &g_pads);
PON_REF(0x002EB738, &g_padThreshold);
PON_REF(0x002EB7A0, &g_padTable_002EB7A0);

extern u8 g_rumbleOption_002EF5B4;   // the vibration option (LoadSaveManager.h: settings +0x78)
PON_REF(0x002EF5B4, &g_rumbleOption_002EF5B4);
extern s32 g_xb_002EED34;            // pause blocked while set (SX2Game's)
PON_REF(0x002EED34, &g_xb_002EED34);

// ---- data -----------------------------------------------------------------------------
// Seconds per CPU clock (1 / 733.3 MHz), read by XBRender's timer.
PON_DATA(0x002D8970) double g_xbSecondsPerTick = 0x1.76d560e0afd44p-30;
PON_DATA(0x002D897C) s32 g_xbControllerState = -1;
PON_DATA(0x002D8980) s32 g_xbControllerPrevState = -1;
PON_DATA(0x002D8984) s32 g_xbPlayerPort = -1;
PON_DATA(0x002D8988) s32 g_xbDebugPort = -1;
PON_DATA(0x002D898C) f32 g_xbThumbDeadZone = 0.48f;    // fraction of full deflection
PON_DATA(0x002D8990) f32 g_xbThumbScale = 1.0f;
PON_DATA(0x002D89B0) s32 g_xbThumbButtonDeadZone = 100;
PON_DATA(0x002D89B4) u32 g_xbThumbRange = 128;          // thumb value per button step

PON_DATA(0x0030FF68) XBController g_xbControllers[4];
PON_DATA(0x00310108) s32 g_xbButtonMap[PAD_BUTTONS];
PON_DATA(0x00310170) u32 g_xbSecondPadDelay;            // updates before the second pad is polled
PON_DATA(0x0031017C) u8 g_xbSecondPadMirror;             // the second pad also drives pad 1
PON_DATA(0x0031017D) u8 g_xbClosingPrompt;
PON_DATA(0x0031017E) u8 g_xbPadRemovedPrompt;            // the "controller removed" prompt is up
PON_DATA(0x00310184) u8 g_xbDevicesInitialised;
PON_DATA(0x00310188) Pad* g_xbPads[4];
PON_DATA(0x0031019C) u8 g_xbInputDisabled;

// =====================================================================================
// Not validated: the emulated rdtsc reads the host clock, so the two runs return
// different counters (no PON_TEST; see docs/findings/XBInput.md).
PON_FUNC(0x00155A94) u64 XB_ReadTimeStamp() {
    return __builtin_ia32_rdtsc();
}

// State 9 toggles: a second 9 restores the state before it.
// PON_TEST: conv=cdecl args={0|3|9} ret=void poke=0x002D897C:{-1|9|2} poke=0x002D8980:{-1|4}
PON_FUNC(0x00155A97) void Controller_SetState(s32 state) {
    RimTrace("Controller_SetState: %d \n", state);
    Pad_SetFlag_002CDC38(1);
    s32 old = g_xbControllerState;
    if (state == 9 && old == 9) {
        g_xbControllerState = g_xbControllerPrevState;
    } else {
        g_xbControllerState = state;
        g_xbControllerPrevState = old;
    }
    for (s32 i = 0; i < PAD_BUTTONS; i++) g_xbButtonMap[i] = i;
}

// Opens the gamepads present (XInitDevices only once).
// PON_TEST: conv=cdecl ret=bool poke=0x00310184:{0|1} stub=0x00277EDD:{0|5|15}
// PON_TEST: deref=0x00277ED8:1:16
PON_FUNC(0x00155AF1) bool XBInput_Init() {
    for (s32 i = 0; i < PAD_BUTTONS; i++) g_xbButtonMap[i] = i;
    XDevicePrealloc types[2];
    types[0].type = &g_DeviceType_Gamepad;
    types[0].count = 4;
    types[1].type = &g_DeviceType_MU;
    types[1].count = 8;
    if (!g_xbDevicesInitialised) {
        XInitDevices(2, types);
        g_xbDevicesInitialised = 1;
    }
    DWORD devices = XGetDevices(&g_DeviceType_Gamepad);
    XBController* c = g_xbControllers;
    for (s32 i = 0; i < 4; i++, c++) {
        g_pads[i].slot = 0;
        g_pads[i].port = i;
        memset(c, 0, sizeof(XBController));
        if (devices & (1 << i)) {
            c->handle = XInputOpen(&g_DeviceType_Gamepad, i, 0, NULL);
            XInputGetCapabilities(c->handle, c->caps);
        }
    }
    return true;
}

// Thumb values within the dead zone (a fraction of 32767) become 0.
// PON_TEST: conv=cdecl args=ptr ret=void poke=0x002D898C:{0x3EF5C28F|0|0x3F000000}
// PON_TEST: poke=0x40000100:0 poke=0x4000010C:0x3BBF0000 poke=0x40000110:0xC4413BBF poke=0x40000114:{0x7FFF8001|5|0xC440}
PON_FUNC(0x00155BB1) void XBInput_ApplyDeadZone(XInputState* state) {
    s16 zone = (s16)(s32)(g_xbThumbDeadZone * 32767.0f);
    if (state->thumbLX <= zone && state->thumbLX >= -zone) state->thumbLX = 0;
    if (state->thumbLY <= zone && state->thumbLY >= -zone) state->thumbLY = 0;
    if (state->thumbRX <= zone && state->thumbRX >= -zone) state->thumbRX = 0;
    if (state->thumbRY <= zone && state->thumbRY >= -zone) state->thumbRY = 0;
}

// A thumb deflection as a button value 0..255 beyond the button dead zone.
// PON_TEST: conv=cdecl args={0|1|-1|12900|-12900|20000|32767|-32768} ret=int
// PON_TEST: poke=0x002D89B4:{128|0x80000000|1} poke=0x002D89B0:{100|0} poke=0x002D8990:{0x3F800000|0x3FC00000}
PON_FUNC(0x00155C34) s32 XBInput_ThumbValue(s16 value) {
    s32 v = (s32)((x87)value * (x87)g_xbThumbScale / (x87)g_xbThumbRange);
    if (value < 0) v = -v;
    v -= g_xbThumbButtonDeadZone;
    if (v < 0) v = 0;
    return v * 255 / (255 - g_xbThumbButtonDeadZone);
}

// Adds one XInput state to a pad's next values.
// PON_FIXTURE map: poke=0x00310108:24 poke=0x0031010C:23 poke=0x00310110:22 poke=0x00310114:21
// PON_FIXTURE map: poke=0x00310118:20 poke=0x0031011C:19 poke=0x00310120:18 poke=0x00310124:17
// PON_FIXTURE map: poke=0x00310128:16 poke=0x0031012C:15 poke=0x00310130:14 poke=0x00310134:13
// PON_FIXTURE map: poke=0x00310138:12 poke=0x0031013C:11 poke=0x00310140:10 poke=0x00310144:9
// PON_FIXTURE map: poke=0x00310148:8 poke=0x0031014C:7 poke=0x00310150:6 poke=0x00310154:5
// PON_FIXTURE map: poke=0x00310158:4 poke=0x0031015C:3 poke=0x00310160:2 poke=0x00310164:1
// PON_TEST: conv=cdecl args=0x40000100,{0|1|3} ret=void use=map
// PON_TEST: poke=0x40000104:{0x020100FF|0x0201FF00|0x02010000} poke=0x40000108:0x04030201 poke=0x4000010C:{0x80010605|0x7FFF0605|0x00000605}
// PON_TEST: poke=0x40000110:{0x7FFF8000|0|0x0001FFFF|0x80000001} poke=0x40000114:{0x8000|0x7FFF|0}
PON_FUNC(0x00155C8D) void XBInput_MapState(XInputState* state, s32 padIndex) {
    s32* next = g_pads[padIndex].next;
    if (state->buttons & 0x01) next[g_xbButtonMap[2]] = 255;
    if (state->buttons & 0x02) next[g_xbButtonMap[4]] = 255;
    if (state->buttons & 0x04) next[g_xbButtonMap[5]] = 255;
    if (state->buttons & 0x08) next[g_xbButtonMap[3]] = 255;
    if (state->buttons & 0x40) next[g_xbButtonMap[12]] = 255;
    if (state->buttons & 0x80) next[g_xbButtonMap[15]] = 255;
    next[g_xbButtonMap[10]] += state->analog[6];
    next[g_xbButtonMap[13]] += state->analog[7];
    next[g_xbButtonMap[11]] += state->analog[5];
    next[g_xbButtonMap[14]] += state->analog[4];
    next[g_xbButtonMap[6]] += state->analog[3];
    next[g_xbButtonMap[8]] += state->analog[0];
    next[g_xbButtonMap[7]] += state->analog[1];
    next[g_xbButtonMap[9]] += state->analog[2];
    if (state->buttons & 0x10) next[g_xbButtonMap[1]] = 255;
    if (state->buttons & 0x20) next[g_xbButtonMap[0]] = 255;
    if (state->thumbLX < 0)
        next[g_xbButtonMap[19]] += XBInput_ThumbValue(state->thumbLX);
    else if (state->thumbLX > 0)
        next[g_xbButtonMap[17]] += XBInput_ThumbValue(state->thumbLX);
    if (state->thumbLY < 0)
        next[g_xbButtonMap[18]] += XBInput_ThumbValue(state->thumbLY);
    else if (state->thumbLY > 0)
        next[g_xbButtonMap[16]] += XBInput_ThumbValue(state->thumbLY);
    if (state->thumbRX < 0)
        next[g_xbButtonMap[23]] += XBInput_ThumbValue(state->thumbRX);
    else if (state->thumbRX > 0)
        next[g_xbButtonMap[21]] += XBInput_ThumbValue(state->thumbRX);
    if (state->thumbRY < 0)
        next[g_xbButtonMap[22]] += XBInput_ThumbValue(state->thumbRY);
    else if (state->thumbRY > 0)
        next[g_xbButtonMap[20]] += XBInput_ThumbValue(state->thumbRY);
}

// The second port's pad: mapped into pad 1 once both triggers, the white button
// and the right thumb button were held together.
// PON_TEST: conv=cdecl ret=void poke=0x00310030:{0|7|7|7} poke=0x0031017C:{0|0|0|1}
// Outs of one call draw the same index from equally long lists: five combinations,
// each failing one condition at its boundary (or none).
// PON_TEST: out=0x00277E10:1@4:{0x40|0x40|0x40|0x40|0} out=0x00277E10:1@8:{0x810000|0x810000|0x810000|0x800000|0x810000}
// PON_TEST: out=0x00277E10:1@12:{0xC9C9|0xC8C9|0xC9C8|0xC9C9|0xC9C9}
PON_FUNC(0x00155E35) void XBInput_PollSecondPad() {
    void* handle = g_xbControllers[1].handle;
    if (handle == NULL) return;
    XInputState state;
    XInputGetState(handle, &state);
    XBInput_ApplyDeadZone(&state);
    if (g_xbSecondPadMirror) {
        XBInput_MapState(&state, 1);
        return;
    }
    if (state.analog[6] > 200 && state.analog[7] > 200 && state.analog[4] > 128 && (state.buttons & 0x40))
        g_xbSecondPadMirror = 1;
}

// Handles insertions and removals, then reads every open pad and sends its
// pending rumble.
// PON_TEST: conv=cdecl args=int ret=int stub=0x00277EFF:1 out=0x00277EFF:1:{0|3|8|15} out=0x00277EFF:2:{0|5|2}
// PON_TEST: poke=0x0030FFC8:{0|9} poke=0x00310030:{0|9} poke=0x00310098:{9|0} poke=0x00310100:{0|9}
// PON_TEST: poke=0x0030FF81:{0x3E5|0} poke=0x0030FFE9:{0|0x3E5} poke=0x00310170:{0|2} poke=0x0031017C:{0|1}
// PON_TEST: stub=0x00277BD6:{0|7}
PON_FUNC(0x00155E8F) s32 XBInput_PollControllers(s32 unused) {
    DWORD insertions, removals;
    XGetDeviceChanges(&g_DeviceType_Gamepad, &insertions, &removals);
    XBController* c = g_xbControllers;
    for (s32 i = 0; i < 4; i++, c++) {
        DWORD bit = 1 << i;
        if (removals & bit) {
            XInputClose(c->handle);
            c->handle = NULL;
            g_pads[i].ClearButtons();
        }
        c->connected = 0;
        if (insertions & bit) {
            c->handle = XInputOpen(&g_DeviceType_Gamepad, i, 0, NULL);
            XInputGetCapabilities(c->handle, c->caps);
            c->connected = 1;
            c->rumbleLeft = 0;
            c->rumbleRight = 0;
        }
        if (c->handle) {
            XInputState state;
            XInputGetState(c->handle, &state);
            XBInput_ApplyDeadZone(&state);
            XBInput_MapState(&state, i);
            if (c->feedbackStatus != ERROR_IO_PENDING) XInputSetState(c->handle, &c->feedbackStatus);
        }
    }
    if (g_xbSecondPadDelay > 0)
        g_xbSecondPadDelay--;
    else if (g_xbSecondPadMirror)
        XBInput_PollSecondPad();
    return 0;
}

// Rumble: motor 4 (small) and 5 (large), 0..1 scaled to 0..65535; sent when it
// changed. Always the player's port, whatever pad this is.
// PON_TEST: conv=thiscall args={4|5|3},{0|0x3F000000|0x3F800000|0x3E800000} ret=void poke=0x4F000110:{0|1|1|1}
// PON_TEST: poke=0x002EF5B4:{0|1|1|1} poke=0x00310188:0x40000000 poke=0x40000004:{-1|0|1|4}
// PON_TEST: poke=0x0030FFC8:{0|5|5} poke=0x00310030:{0|5|5} poke=0x0030FFC3:{0|0x7FFF00|0xFFFF} poke=0x0030FFC5:{0|0x7FFF}
// PON_TEST: poke=0x0030FF81:{0|0x3E5} poke=0x0030FFE9:{0|0x3E5}
PON_FUNC(0x00155F87) void Pad::SetMotor_00155F87(s32 motor, f32 value) {
    if (!enabled) return;
    if (!g_rumbleOption_002EF5B4) return;
    s32 port = g_xbPads[0]->port;
    if (port < 0 || port >= 4) return;
    XBController* c = &g_xbControllers[port];
    if (c == NULL) return;
    void* handle = c->handle;
    if (handle == NULL) return;
    u16 strength = (u16)(s32)((x87)value * 65535.0f);
    u8 changed = 0;
    if (motor == 4) {
        if (strength != c->rumbleRight) changed++;
        c->rumbleRight = strength;
    }
    if (motor == 5) {
        if (strength != c->rumbleLeft) changed = 1;
        c->rumbleLeft = strength;
    }
    if (changed && c->feedbackStatus != ERROR_IO_PENDING) XInputSetState(handle, &c->feedbackStatus);
}

// The port of a pad holding START (8) or button 1; 0 when none.
// PON_TEST: conv=cdecl ret=int stub=0x0003AC28:{0|0x40000000} poke=0x40000004:{3|1}
PON_FUNC(0x0015600F) s32 XBInput_FindActivePort() {
    Pad* pad = Pads_FindDown(8);
    if (pad == NULL) {
        pad = Pads_FindDown(1);
        if (pad == NULL) return 0;
    }
    return pad->port;
}

// The first pad pressing START becomes the player's; the first other connected
// pad the debug pad.
// PON_TEST: conv=cdecl ret=void poke=0x002D8984:{-1|-1|0} poke=0x002D8988:{-1|1} stub=0x0015600F:{0|1|2}
// PON_TEST: stub=0x0003A843:{0|1|1}
PON_FUNC(0x0015602C) void siLockPlayerController_Xbox() {
    if (g_xbPlayerPort >= 0) return;
    g_xbPlayerPort = XBInput_FindActivePort();
    g_xbPads[0] = Pads_Find(g_xbPlayerPort, 0);
    g_xbLouie_002EFB4C->UsePlayerPad();
    RimTrace("siLockPlayerController_Xbox - Locking player control to port %d\n", g_xbPlayerPort);
    if (g_xbDebugPort >= 0) return;
    s32 i = 0;
    for (Pad* pad = g_pads; pad < g_pads + 4; pad++, i++) {
        if (pad->IsConnected() && i != g_xbPlayerPort) {
            g_xbDebugPort = i;
            g_xbPads[1] = Pads_Find(i, 0);
            RimTrace("siLockPlayerController_Xbox - Locking debug control to port %d\n", g_xbDebugPort);
            return;
        }
    }
}

// PON_TEST: conv=cdecl ret=void
PON_FUNC(0x001560CE) void siUnlockPlayerController_Xbox() {
    g_xbPlayerPort = -1;
    g_xbDebugPort = -1;
    g_xbPads[0] = Pads_Find(-1, 0);
    g_xbPads[1] = Pads_Find(-1, 0);
    g_xbLouie_002EFB4C->UsePlayerPad();
}

// PON_TEST: conv=cdecl ret=int poke=0x002D8988:{-1|2}
PON_FUNC(0x00156106) s32 XBInput_GetDebugPort() {
    return g_xbDebugPort;
}

// Per frame: reads the pads; once a player port is locked, re-points the player
// and debug pads and runs the "controller removed" prompt.
// PON_TEST: conv=cdecl ret=void poke=0x0031019C:{0|0|0|1} poke=0x002D8984:{-1|0|2|3} poke=0x002D8988:{-1|1}
// PON_TEST: poke=0x0030FFC8:{0|5} poke=0x00310030:{5|0} poke=0x0031017E:{0|1|1} stub=0x0003A843:{0|1|1|1}
// PON_TEST: stub=0x0003B68E:{0|1|1|1} poke=0x002EFB4C:0x40000000 poke=0x40000000:{0|0x40100000|0x40100000|0x40100000}
// PON_TEST: poke=0x40000630:{0|1|1|1} stub=0x0003A84C:{0|1|1|1} poke=0x4000000C:{0|0x40200000|0x40200000}
// PON_TEST: stub=0x00041DE0:{0|1|1} poke=0x002EED34:{0|0|1} deref=0x000F9B59:0:16
PON_FUNC(0x0015610C) void XBInput_Update() {
    if (g_xbInputDisabled) return;
    XBInput_PollControllers(0);
    for (Pad* pad = g_pads; pad < g_pads + 4; pad++) {
        Pad_Update(pad);
        Pad_UpdateRepeat(pad);
    }
    s32 port = g_xbPlayerPort;
    u8 locked = port >= 0;
    for (s32 i = 0; i < 4; i++) {
        g_pads[i].port = i;
        g_pads[i].type = g_xbControllers[i].handle ? 0xC : 0;
    }
    if (!locked) return;
    Pad* player = &g_pads[port];
    g_xbPads[0] = Pads_Find(port, 0);
    s32 debugPort = g_xbDebugPort;
    if (debugPort < 0) {
        debugPort = g_xbPlayerPort;
        if (debugPort < 3)
            debugPort++;
        else
            debugPort--;
    }
    g_xbPads[1] = Pads_Find(debugPort, 0);
    g_xbLouie_002EFB4C->UsePlayerPad();
    if (g_xbPadRemovedPrompt) {
        if (!player->IsConnected()) return;
        if (!LoadSave_IsEnabled()) return;
        if (g_xbLouie_002EFB4C->m_00 == NULL) return;
        if (!(g_xbLouie_002EFB4C->m_630 & 1)) return;
        if (!player->IsPressed(1)) return;
        player->ClearButtons();
        player->Force(1);
        g_xbPadRemovedPrompt = 0;
        g_xbLouie_002EFB4C->m_25 &= ~4;
        g_xbLouie_002EFB4C->m_00->SendEventC();
        g_xbClosingPrompt = 1;
        XBInputPauseMenu* pause = g_xbLouie_002EFB4C->m_0C;
        if (pause && SX2Game_PausePressed() && g_xb_002EED34 == 0) pause->Toggle();
        g_xbClosingPrompt = 0;
    } else {
        if (player->IsConnected()) return;
        g_xbPadRemovedPrompt = 1;
        g_xbLouie_002EFB4C->m_25 |= 4;
        s32 extra[4];
        extra[0] = g_xbPlayerPort + 1;
        extra[1] = 0;
        extra[2] = 0;
        extra[3] = 0;
        g_xbLouie_002EFB4C->m_00->ShowDefault(extra);
    }
}

// Stops both motors and enables or disables rumble on this pad.
// PON_TEST: conv=thiscall args={0|1|0x101} ret=void
PON_FUNC(0x001562C8) void Pad::SetRumbleEnabled(u8 on) {
    SetMotor_00155F87(4, 0.0f);
    SetMotor_00155F87(5, 0.0f);
    enabled = on;
}

// Sets up the pads: thresholds 0x33 for the eight thumb directions, the
// pad-table (button -> 0..10 or -1) and the player/debug pads (the combined pad).
// PON_TEST: conv=cdecl ret=void poke=0x0031019C:{0|0|1} stub=0x0003A99D:{0x40000000|0x40100000}
PON_FUNC(0x001562F3) void XBInput_InitPads() {
    if (g_xbInputDisabled) return;
    Pads_Init();
    s32 table[PAD_BUTTONS];
    Pad_FillMinusOne(table);
    table[2] = 0;
    table[3] = 3;
    table[4] = 1;
    table[5] = 2;
    table[6] = 7;
    table[7] = 8;
    table[8] = 10;
    table[9] = 9;
    table[10] = 6;
    table[11] = 4;
    table[14] = 5;
    table[16] = 0;
    table[17] = 3;
    table[18] = 1;
    table[19] = 2;
    for (s32 i = 0; i < 4; i++) {
        Pad* pad = Pads_Find(i, 0);
        g_xbPads[i] = pad;
        for (s32 b = 16; b < 24; b++) g_padThreshold[b] = 0x33;
        pad->m_158 = 1;
        g_xbPads[i]->m_14 = 1;
        memcpy(g_padTable_002EB7A0, table, sizeof(table));
    }
    g_xbPads[0] = Pads_Find(-1, 0);
    g_xbPads[1] = Pads_Find(-1, 0);
}
