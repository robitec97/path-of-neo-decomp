// input.c - the Xbox controllers (XDK XInput/XPP) on SDL3 gamepads, plus the keyboard.
//
// Port 0 is always connected: it merges the keyboard with the first gamepad, so
// the game can be played (and its "controller removed" prompt avoided) with
// either. Further gamepads take ports 1-3 in the order they are connected.
//
// A modern Xbox controller maps onto the original one as xemu maps it:
// A B X Y and the triggers are analog buttons (0-255), LB = White, RB = Black,
// Menu = START, View = BACK, stick clicks = thumb buttons, the d-pad = DPAD.
// Thumb Y axes point up on the Xbox (SDL: down). Rumble: XInputSetState's
// left/right motor speeds (0-65535) -> SDL_RumbleGamepad.
//
// Keyboard (port 0): W A S D left stick, I J K L right stick, arrows d-pad,
// Space/Enter A, Backspace B, E X, R Y, F Black, C White, Left Shift right trigger,
// Left Ctrl left trigger, Escape START, Tab BACK, Q left stick click, V right stick click.
// With mouse_look (settings.ini) the mouse turns the camera and its buttons are X, Y and
// the right stick click.
#include <pthread.h>

#include "platform.h"
#include "settings.h"

#define PORTS 4
// The XPP device-type descriptors the game passes (in the XBE's XPP section).
#define DEVICE_TYPE_GAMEPAD 0x00276D14u
#define DEVICE_TYPE_MU 0x00276C98u
#define HANDLE_BASE 0x7A0D0000u   // XInputOpen's handles: HANDLE_BASE + port

#define ERROR_SUCCESS 0u
#define ERROR_DEVICE_NOT_CONNECTED 1167u

static SDL_Gamepad* g_pads[PORTS];     // port -> gamepad (port 0 may have none: keyboard only)
static u32 g_reported;                  // device mask as last reported to the game
static u32 g_packet[PORTS];
static u8 g_last_state[PORTS][0x16];
static u16 g_rumble[PORTS][2];
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

static u32 connected_mask(void) {
    u32 m = 1;   // port 0: keyboard (+ gamepad)
    for (int p = 1; p < PORTS; p++)
        if (g_pads[p]) m |= 1u << p;
    return m;
}

static void attach(SDL_JoystickID id) {
    for (int p = 0; p < PORTS; p++)
        if (g_pads[p] && SDL_GetGamepadID(g_pads[p]) == id) return;
    SDL_Gamepad* gp = SDL_OpenGamepad(id);
    if (!gp) {
        pon_log("input", "cannot open gamepad %u: %s", (unsigned)id, SDL_GetError());
        return;
    }
    for (int p = 0; p < PORTS; p++)
        if (!g_pads[p]) {
            g_pads[p] = gp;
            pon_log("input", "gamepad \"%s\" on port %d", SDL_GetGamepadName(gp), p + 1);
            return;
        }
    pon_log("input", "gamepad \"%s\" ignored: four ports in use", SDL_GetGamepadName(gp));
    SDL_CloseGamepad(gp);
}

static void detach(SDL_JoystickID id) {
    for (int p = 0; p < PORTS; p++)
        if (g_pads[p] && SDL_GetGamepadID(g_pads[p]) == id) {
            pon_log("input", "gamepad on port %d removed", p + 1);
            SDL_CloseGamepad(g_pads[p]);
            g_pads[p] = NULL;
        }
}

void pon_input_on_event(const SDL_Event* e) {
    pthread_mutex_lock(&g_lock);
    if (e->type == SDL_EVENT_GAMEPAD_ADDED) attach(e->gdevice.which);
    else if (e->type == SDL_EVENT_GAMEPAD_REMOVED) detach(e->gdevice.which);
    pthread_mutex_unlock(&g_lock);
}

// Gamepads connected before the first event pump.
static void scan(void) {
    static bool done;
    if (done) return;
    done = true;
    int n = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&n);
    for (int i = 0; i < n; i++) attach(ids[i]);
    SDL_free(ids);
    if (!n) pon_log("input", "no gamepad found: port 1 is the keyboard (connect an Xbox controller any time)");
}

// ---- XPP device enumeration ---------------------------------------------------------
void w2c_pon_XInitDevices(struct w2c_pon* ctx, u32 count, u32 types) {
    (void)ctx;
    (void)count;
    (void)types;
    pthread_mutex_lock(&g_lock);
    scan();
    pthread_mutex_unlock(&g_lock);
}

u32 w2c_pon_XGetDevices(struct w2c_pon* ctx, u32 type) {
    (void)ctx;
    if (type != DEVICE_TYPE_GAMEPAD) return 0;   // no memory units: saves go to the Mac
    pthread_mutex_lock(&g_lock);
    scan();
    g_reported = connected_mask();
    u32 m = g_reported;
    pthread_mutex_unlock(&g_lock);
    return m;
}

u32 w2c_pon_XGetDeviceChanges(struct w2c_pon* ctx, u32 type, u32 ins_out, u32 rem_out) {
    (void)ctx;
    pon_pump_events();   // the game polls this once per update (main thread)
    u32 ins = 0, rem = 0;
    if (type == DEVICE_TYPE_GAMEPAD) {
        pthread_mutex_lock(&g_lock);
        u32 now = connected_mask();
        ins = now & ~g_reported;
        rem = g_reported & ~now;
        g_reported = now;
        pthread_mutex_unlock(&g_lock);
    }
    if (ins_out) wr32(ins_out, ins);
    if (rem_out) wr32(rem_out, rem);
    return (ins | rem) != 0;
}

u32 w2c_pon_XInputOpen(struct w2c_pon* ctx, u32 type, u32 port, u32 slot, u32 params) {
    (void)ctx;
    (void)slot;
    (void)params;
    if (type != DEVICE_TYPE_GAMEPAD || port >= PORTS) return 0;
    return HANDLE_BASE + port;
}

void w2c_pon_XInputClose(struct w2c_pon* ctx, u32 h) {
    (void)ctx;
    (void)h;
}

static int port_of(u32 h) {
    return h >= HANDLE_BASE && h < HANDLE_BASE + PORTS ? (int)(h - HANDLE_BASE) : -1;
}

// XINPUT_CAPABILITIES (packed): SubType, Reserved, In.Gamepad (XINPUT_GAMEPAD), Out.Rumble.
u32 w2c_pon_XInputGetCapabilities(struct w2c_pon* ctx, u32 h, u32 caps) {
    (void)ctx;
    if (port_of(h) < 0) return ERROR_DEVICE_NOT_CONNECTED;
    u8* c = gptr(caps);
    memset(c, 0, 0x19);
    c[0] = 1;                                    // XINPUT_DEVSUBTYPE_GC_GAMEPAD
    c[3] = 0xFF;                                 // wButtons: all present
    memset(c + 5, 0xFF, 8);                      // bAnalogButtons
    memset(c + 13, 0xFF, 8);                     // thumb axes
    memset(c + 21, 0xFF, 4);                     // rumble motors
    return ERROR_SUCCESS;
}

// ---- state ---------------------------------------------------------------------------------
static s16 axis(SDL_Gamepad* gp, SDL_GamepadAxis a, bool invert) {
    if (!gp) return 0;
    int v = SDL_GetGamepadAxis(gp, a);
    if (invert) v = -v - 1;   // -32768..32767 -> 32767..-32768
    return (s16)(v < -32768 ? -32768 : v > 32767 ? 32767 : v);
}

static u8 trigger(SDL_Gamepad* gp, SDL_GamepadAxis a) {
    if (!gp) return 0;
    int v = SDL_GetGamepadAxis(gp, a);
    return (u8)(v <= 0 ? 0 : v * 255 / 32767);
}

static bool btn(SDL_Gamepad* gp, SDL_GamepadButton b) { return gp && SDL_GetGamepadButton(gp, b); }

static s16 keys_axis(const bool* k, SDL_Scancode neg, SDL_Scancode pos) {
    return (s16)((k[pos] ? 32767 : 0) - (k[neg] ? 32767 : 0));
}

static s16 merge_axis(s16 a, s16 b) {
    int v = a + b;
    return (s16)(v < -32768 ? -32768 : v > 32767 ? 32767 : v);
}

// XINPUT_STATE: dwPacketNumber, then XINPUT_GAMEPAD (wButtons, bAnalogButtons[8], sThumbLX/LY/RX/RY).
u32 w2c_pon_XInputGetState(struct w2c_pon* ctx, u32 h, u32 out) {
    (void)ctx;
    int p = port_of(h);
    if (p < 0) return ERROR_DEVICE_NOT_CONNECTED;
    pthread_mutex_lock(&g_lock);
    SDL_Gamepad* gp = g_pads[p];
    if (!gp && p != 0) {
        pthread_mutex_unlock(&g_lock);
        return ERROR_DEVICE_NOT_CONNECTED;
    }
    u16 buttons = 0;
    u8 analog[8] = {0};
    s16 lx = axis(gp, SDL_GAMEPAD_AXIS_LEFTX, false), ly = axis(gp, SDL_GAMEPAD_AXIS_LEFTY, true);
    s16 rx = axis(gp, SDL_GAMEPAD_AXIS_RIGHTX, false), ry = axis(gp, SDL_GAMEPAD_AXIS_RIGHTY, true);
    if (btn(gp, SDL_GAMEPAD_BUTTON_DPAD_UP)) buttons |= 0x01;
    if (btn(gp, SDL_GAMEPAD_BUTTON_DPAD_DOWN)) buttons |= 0x02;
    if (btn(gp, SDL_GAMEPAD_BUTTON_DPAD_LEFT)) buttons |= 0x04;
    if (btn(gp, SDL_GAMEPAD_BUTTON_DPAD_RIGHT)) buttons |= 0x08;
    if (btn(gp, SDL_GAMEPAD_BUTTON_START)) buttons |= 0x10;
    if (btn(gp, SDL_GAMEPAD_BUTTON_BACK)) buttons |= 0x20;
    if (btn(gp, SDL_GAMEPAD_BUTTON_LEFT_STICK)) buttons |= 0x40;
    if (btn(gp, SDL_GAMEPAD_BUTTON_RIGHT_STICK)) buttons |= 0x80;
    if (btn(gp, SDL_GAMEPAD_BUTTON_SOUTH)) analog[0] = 255;            // A
    if (btn(gp, SDL_GAMEPAD_BUTTON_EAST)) analog[1] = 255;             // B
    if (btn(gp, SDL_GAMEPAD_BUTTON_WEST)) analog[2] = 255;             // X
    if (btn(gp, SDL_GAMEPAD_BUTTON_NORTH)) analog[3] = 255;            // Y
    if (btn(gp, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)) analog[4] = 255;   // Black
    if (btn(gp, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)) analog[5] = 255;    // White
    analog[6] = trigger(gp, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
    analog[7] = trigger(gp, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);

    if (p == 0 && !(SDL_GetModState() & SDL_KMOD_GUI)) {   // Cmd+key belongs to the Mac (Cmd+Tab, Cmd+F, ...)
        const bool* k = SDL_GetKeyboardState(NULL);
        if (k[SDL_SCANCODE_UP]) buttons |= 0x01;
        if (k[SDL_SCANCODE_DOWN]) buttons |= 0x02;
        if (k[SDL_SCANCODE_LEFT]) buttons |= 0x04;
        if (k[SDL_SCANCODE_RIGHT]) buttons |= 0x08;
        if (k[SDL_SCANCODE_ESCAPE]) buttons |= 0x10;
        if (k[SDL_SCANCODE_TAB]) buttons |= 0x20;
        if (k[SDL_SCANCODE_Q]) buttons |= 0x40;
        if (k[SDL_SCANCODE_V]) buttons |= 0x80;
        if (k[SDL_SCANCODE_SPACE] || k[SDL_SCANCODE_RETURN]) analog[0] = 255;
        if (k[SDL_SCANCODE_BACKSPACE]) analog[1] = 255;
        if (k[SDL_SCANCODE_E]) analog[2] = 255;
        if (k[SDL_SCANCODE_R]) analog[3] = 255;
        if (k[SDL_SCANCODE_F]) analog[4] = 255;
        if (k[SDL_SCANCODE_C]) analog[5] = 255;
        if (k[SDL_SCANCODE_LCTRL]) analog[6] = 255;
        if (k[SDL_SCANCODE_LSHIFT]) analog[7] = 255;
        lx = merge_axis(lx, keys_axis(k, SDL_SCANCODE_A, SDL_SCANCODE_D));
        ly = merge_axis(ly, keys_axis(k, SDL_SCANCODE_S, SDL_SCANCODE_W));
        rx = merge_axis(rx, keys_axis(k, SDL_SCANCODE_J, SDL_SCANCODE_L));
        ry = merge_axis(ry, keys_axis(k, SDL_SCANCODE_K, SDL_SCANCODE_I));
        if (pon_settings.mouse_look && pon_is_main_thread()) {
            // Mouse look: motion since the last poll as right-stick deflection (about
            // 12 points per poll at sensitivity 1 is a full push), buttons as pad buttons.
            bool focused = (SDL_GetWindowFlags(pon_window) & SDL_WINDOW_INPUT_FOCUS) != 0;
            if (SDL_GetWindowRelativeMouseMode(pon_window) != focused) SDL_SetWindowRelativeMouseMode(pon_window, focused);
            float mx = 0, my = 0;
            SDL_MouseButtonFlags mb = SDL_GetRelativeMouseState(&mx, &my);
            if (focused) {
                float k = 32767.0f / 12.0f * pon_settings.mouse_sensitivity;
                int vx = (int)(mx * k), vy = (int)(-my * k);
                rx = merge_axis(rx, (s16)(vx < -32768 ? -32768 : vx > 32767 ? 32767 : vx));
                ry = merge_axis(ry, (s16)(vy < -32768 ? -32768 : vy > 32767 ? 32767 : vy));
                if (mb & SDL_BUTTON_LMASK) analog[2] = 255;   // X
                if (mb & SDL_BUTTON_RMASK) analog[3] = 255;   // Y
                if (mb & SDL_BUTTON_MMASK) buttons |= 0x80;   // right stick click
            }
        }
        s16 axes[4] = {lx, ly, rx, ry};
        pon_script_merge(&buttons, analog, axes);
        lx = axes[0], ly = axes[1], rx = axes[2], ry = axes[3];
    }
    pthread_mutex_unlock(&g_lock);

    u8 st[0x16];
    memcpy(st + 4, &buttons, 2);
    memcpy(st + 6, analog, 8);
    memcpy(st + 14, &lx, 2);
    memcpy(st + 16, &ly, 2);
    memcpy(st + 18, &rx, 2);
    memcpy(st + 20, &ry, 2);
    if (memcmp(st + 4, g_last_state[p] + 4, 0x12)) {
        g_packet[p]++;
        memcpy(g_last_state[p], st, sizeof st);
    }
    memcpy(st, &g_packet[p], 4);
    memcpy(gptr(out), st, sizeof st);
    return ERROR_SUCCESS;
}

// XINPUT_FEEDBACK: header (dwStatus, hEvent, 58 reserved bytes), then Rumble
// (wLeftMotorSpeed, wRightMotorSpeed). The XDK completes it asynchronously
// (dwStatus = ERROR_IO_PENDING meanwhile); here it completes at once.
u32 w2c_pon_XInputSetState(struct w2c_pon* ctx, u32 h, u32 fb) {
    (void)ctx;
    int p = port_of(h);
    if (p < 0) return ERROR_DEVICE_NOT_CONNECTED;
    u16 left = rd16(fb + 0x42), right = rd16(fb + 0x44);
    pthread_mutex_lock(&g_lock);
    SDL_Gamepad* gp = g_pads[p];
    if (gp && (left != g_rumble[p][0] || right != g_rumble[p][1])) {
        // Held until the game changes it (it sends only changes); SDL caps the duration.
        SDL_RumbleGamepad(gp, left, right, (left || right) ? 0xFFFF : 0);
        g_rumble[p][0] = left;
        g_rumble[p][1] = right;
    }
    pthread_mutex_unlock(&g_lock);
    wr32(fb, ERROR_SUCCESS);
    return ERROR_SUCCESS;
}
