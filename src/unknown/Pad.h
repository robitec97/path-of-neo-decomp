// Pad.h - the game's controller layer: four pads plus a combined one
// (0x002EB870, 0x2A4 bytes each) holding 25 analog button values, edge
// detection against per-button thresholds, button repeat / combo tracking,
// rumble and input recording ("recordinput"); functions 0x0003A5AB-0x0003AF8D.
// The Xbox code that reads the hardware and fills the pads is elsewhere
// (0x00155A97-0x001563xx, it calls most of these functions).
//
// File name unknown (no __FILE__, no RTTI of its own): descriptive. Its .rdata
// holds an unreferenced table of PlayStation-style controller type names
// ("None", "Digital", "DShock1", "DShock2", "Joystick", "NeGcon", "Gun",
// "Hand Wheel"; 13 slots of 12 bytes at 0x00282930), hinting at code shared
// with a PlayStation 2 version (hypothesis). Names are descriptive.
#pragma once
#include <pon/pon.h>

#include "Matrix/Shared/General/MoviePlayer.h"

enum { PAD_BUTTONS = 25 };

// One rumble request of motor 5 (0x10 bytes).
struct PadRumble {
    u32 fade;                   // 0x0: the strength fades out with the frames left
    s32 frames;                 // 0x4: length; 0 = no request
    s32 framesLeft;             // 0x8
    f32 strength;               // 0xC
};
PON_SIZE(PadRumble, 0x10);

// Input recording: one 0x24-byte frame per update (the buttons of `mask` as
// bytes, then two words of the player's actor at +0x1C / +0x20).
struct PadRecord {
    u8 m_00[4];
    u32 mask;                   // 0x04: buttons recorded
    u8 m_08[0x10 - 0x08];
    s32 count;                  // 0x10: frames recorded
    s32 capacity;               // 0x14: grows by 1000 frames ("recordinput")
    u8* frames;                 // 0x18
};
PON_OFFSET(PadRecord, frames, 0x18);

class Pad {
public:
    void Reset();                               // 0x0003A5AB
    bool IsDown(s32 button);                    // 0x0003A7E9: value above the threshold
    bool IsConnected();                         // 0x0003A843
    u8 IsPressed(s32 button);                   // 0x0003A84C: went above the threshold this update
    u8 IsReleased(s32 button);                  // 0x0003A8C2: went below it this update
    x87 Analog(s32 button);                     // 0x0003A92E: 0..1 between threshold and maximum
    void Record();                              // 0x0003AAFC
    void ClearButtons();                        // 0x0003ABDE
    void Force(s32 button);                     // 0x0003AC0D: full value now and before
    x87 Axis(s32 positive, s32 negative);       // 0x0003AF61: Analog(positive), else -Analog(negative)
    // Drives a rumble motor (4: small, on/off; 5: large, strength) through
    // XInputSetState (Xbox pad code, another file).
    void SetMotor_00155F87(s32 motor, f32 value);
    // Stops both motors and stores `on` in `enabled` (Xbox pad code, XBInput.cpp).
    void SetRumbleEnabled(u8 on);               // 0x001562C8

    u8 m_00[4];
    s32 port;                   // 0x04: Pads_Find key; the port 0x00156106 returns reads nothing
    s32 slot;                   // 0x08: Pads_Find key
    s32 type;                   // 0x0C: 0 = not connected, 9 = the combined pad
    s32 enabled;                // 0x10: 1 after Reset; no rumble without it
    s32 m_14;
    s32 buttons[PAD_BUTTONS];   // 0x018: values 0-255
    s32 next[PAD_BUTTONS];      // 0x07C: written by the Xbox pad code, moved to buttons by Pad_Update
    s32 prev[PAD_BUTTONS];      // 0x0E0: the previous update's values
    s32 m_144;
    u8 m_148[0x150 - 0x148];
    s32 m_150;
    u8 m_154[0x158 - 0x154];
    s32 m_158;                  // 0x158: set to 1 for the four ports by XBInput_InitPads (0x001562F3)
    s32 repeat[PAD_BUTTONS];    // 0x15C: updates the analog value kept rising; -1 / -2 after
    f32 peak[PAD_BUTTONS];      // 0x1C0: highest analog value while held
    s32 combo[5][3];            // 0x224: buttons pressed in the last presses (-1 = none)
    s32 comboTime;              // 0x260: level frame of the last press
    s32 comboCount;             // 0x264: entries of combo used
    s32 rumbleSmall;            // 0x268: updates motor 4 stays on
    PadRumble rumble[3];        // 0x26C: motor 5, the first active one wins
    f32 m_29C;
    PadRecord* record;          // 0x2A0
};
PON_SIZE(Pad, 0x2A4);
PON_OFFSET(Pad, buttons, 0x18);
PON_OFFSET(Pad, repeat, 0x15C);
PON_OFFSET(Pad, combo, 0x224);
PON_OFFSET(Pad, rumble, 0x26C);
PON_OFFSET(Pad, record, 0x2A0);

// Per-button tables (.bss, set up by Reset).
extern s32 g_padThreshold[PAD_BUTTONS];         // 0x002EB738: pressed above this value
extern s32 g_padTable_002EB7A0[PAD_BUTTONS];    // 0x002EB7A0: -1 after Reset (also set by the Xbox pad code)
extern s32 g_padMax[PAD_BUTTONS];               // 0x002EB808: 255; Analog() is 1 from here
extern s32 g_padIdleFrames;                     // 0x002EB86C: updates without a button on pad 1
extern Pad g_pads[5];                           // 0x002EB870: four ports + the combined pad (type 9)
extern u8 g_padFlag_002CDC38;                   // 0x002CDC38 (.data, 1): written only

// The pads players use (another file sets them).
extern Pad* g_pad1_00310188;
extern Pad* g_pad2_0031018C;

bool Pads_Init();                                   // 0x0003A629
void Pad_SetFlag_002CDC38(u8 value);                // 0x0003A65F
void Pad_SavePrev(Pad* pad);                        // 0x0003A669
void Pad1_Rumble(s32 motor, f32 strength, s32 frames, u8 fade, s32 slot);  // 0x0003A682
void Pad2_Rumble(s32 motor, f32 strength, s32 frames, u8 fade, s32 slot);  // 0x0003A725
Pad* Pads_Find(s32 port, s32 slot);                 // 0x0003A99D: port -1: the combined pad
void Pad_FillMinusOne(s32* values);                 // 0x0003A9DA: 25 words of -1
void Pad_UpdateRepeat(Pad* pad);                    // 0x0003A9E9
Pad* Pads_FindDown(s32 button);                     // 0x0003AC28
void Pads_SavePrevAll();                            // 0x0003AC64
void Pads_StopRumble();                             // 0x0003AC87
void Pad_UpdateRumble(Pad* pad);                    // 0x0003AD24
void Pad_Update(Pad* pad);                          // 0x0003AEEE

// "CRIMovie" (RTTI; SG\SG_MoviePlayer.cpp's movie, constructor 0x0016529C):
// its destructor and deleting destructor are emitted here.
class CRIMovie : public Movie2 {
public:
    CRIMovie(s32 a1, u8 counted, s32 a3, s32 a4);   // 0x0016529C (another file)
    virtual ~CRIMovie();                            // 0x0003A584 (deleting 0x0003A58F)
    u8 m_34[4];
    s32 m_38;                   // 0x38: cleared by the constructor
};
PON_OFFSET(CRIMovie, m_38, 0x38);
