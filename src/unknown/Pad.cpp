// Pad.cpp - the game's controller layer (0x0003A584-0x0003AF8D); see Pad.h.
//
// Bounds (observed): the 128-bit flag set (Flags128.cpp) ends at 0x0003A583;
// this file starts with CRIMovie's destructors (COMDATs: CRIMovie's vftable
// 0x00282928 opens this file's .rdata and its type descriptor this file's
// .data, so the movie class was first used here in link order) and ends with
// Pad::Axis (0x0003AF61-0x0003AF8D). The font loader at 0x0003AF8E is a file
// of its own (Font.cpp). This file's .data is the header-level static string
// 0x002CDC1C (its dynamic initializer is 0x00218D68) and 0x002CDC38; its .bss
// runs from 0x002EB738 to the end of the pads (0x002EC59C).
//
// Original quirks kept: Pad::Record clamps the values but records the actor
// words even for frames that hold fewer than 25 buttons; Pads_Init resets only
// the four port pads (the combined pad gets type 9 only); rumble on pad 2 also
// stops its motors right after setting them up.
#include "Pad.h"

#include <pon/crt.h>

#include "unknown/GamePointers.h"

// ---- externals -------------------------------------------------------------------------
// Platform interface callbacks (struct at 0x002EEC88): the pad hardware set-up
// (+0xE9C) and SXAlloc's realloc (+0xE80; it reads the first two arguments).
extern void (*g_pfnPadInit_002EFB24)();
PON_REF(0x002EFB24, &g_pfnPadInit_002EFB24);
extern void* (*g_pfnRealloc_002EFB08)(void* p, u32 size, const char* name, u32 oldSize);
PON_REF(0x002EFB08, &g_pfnRealloc_002EFB08);

// The level's frame counter (SX2Game.cpp), the game's pause byte, the game
// flags (bit 0: rumble off unless 0x0030B941 is set).
extern s32 g_levelFrame_002EEC8C;
PON_REF(0x002EEC8C, &g_levelFrame_002EEC8C);
extern u8 g_rimPaused_002EEC95;
PON_REF(0x002EEC95, &g_rimPaused_002EEC95);
extern u8 g_padGameFlags_002EED30;
PON_REF(0x002EED30, &g_padGameFlags_002EED30);
extern u8 g_padRumbleOverride_0030B941;
PON_REF(0x0030B941, &g_padRumbleOverride_0030B941);

// A port number the pads compare with (Xbox pad code); a pad on it reads as
// nothing pressed.
s32 Pad_ExcludedPort_00156106();
PON_REF(0x00156106, &Pad_ExcludedPort_00156106);
PON_REF(0x00155F87, &Pad::SetMotor_00155F87);

PON_REF(0x00310188, &g_pad1_00310188);
PON_REF(0x0031018C, &g_pad2_0031018C);

// The player's actor words copied into each recorded frame.
struct PadRecordActor {
    u8 m_00[0xA0];
    s32 m_A0;
    u8 m_A4[0xAC - 0xA4];
    s32 m_AC;
};

// ---- data --------------------------------------------------------------------------------
PON_DATA(0x002CDC38) u8 g_padFlag_002CDC38 = 1;
PON_DATA(0x002EB738) s32 g_padThreshold[PAD_BUTTONS];
PON_DATA(0x002EB7A0) s32 g_padTable_002EB7A0[PAD_BUTTONS];
PON_DATA(0x002EB808) s32 g_padMax[PAD_BUTTONS];
PON_DATA(0x002EB86C) s32 g_padIdleFrames;
PON_DATA(0x002EB870) Pad g_pads[5];

// ==== CRIMovie ================================================================================
// Implicit in the original (sets the vftable, then ~Movie2). The empty
// statement makes clang store the vftable as MSVC does.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0003A584) CRIMovie::~CRIMovie() {
    ;
}

// The deleting destructor (0x0003A58F) is compiler-generated
// (config/generated_functions.d/Pad.tsv).

// ==== pads ====================================================================================
// "pad": `this` (0x4F000100) is a pad; "pads": the four port pads and the
// combined pad hold values around the thresholds of buttons 0-3.
// PON_FIXTURE pads: poke=0x002EB738:{0|10|100|-5} poke=0x002EB73C:{0|50} poke=0x002EB740:{20|0}
// PON_FIXTURE pads: poke=0x002EB808:{255|200|40} poke=0x002EB80C:{255|128}
// PON_FIXTURE pads: poke=0x002EB888:{0|5|50|255} poke=0x002EB950:{0|20|200|-10} poke=0x002EB88C:{0|60|255}
// PON_FIXTURE pads: poke=0x002EBB2C:{0|10|101|-3} poke=0x002EBBF4:{0|100|5} poke=0x002EBB30:{0|49|51}
// PON_FIXTURE pads: poke=0x002EBDD0:{0|255|7} poke=0x002EBE98:{0|0|255} poke=0x002EC074:{0|30|300} poke=0x002EC13C:{50|0|11}
// PON_FIXTURE pad: poke=0x4F000118:{0|5|50|255|-1} poke=0x4F0001E0:{0|20|200|10|-10} poke=0x4F00011C:{0|60|255}
// PON_FIXTURE pad: poke=0x4F0001E4:{0|50|51} poke=0x4F000104:{0|1|2}
// The excluded port comes from a stub (0x00156106 returns 0, 1 or others).
// PON_TEST: conv=thiscall ret=void poke=0x002EEC8C:int
PON_FUNC(0x0003A5AB) void Pad::Reset() {
    enabled = 1;
    m_150 = 0;
    m_14 = 0;
    m_144 = 0;
    type = 0;
    comboTime = g_levelFrame_002EEC8C;
    comboCount = 0;
    memset(combo, -1, sizeof(combo));
    for (s32 i = 0; i < PAD_BUTTONS; i++) {
        g_padThreshold[i] = 0;
        g_padMax[i] = 0xFF;
        prev[i] = 0;
        buttons[i] = 0;
        next[i] = 0;
        g_padTable_002EB7A0[i] = -1;
        repeat[i] = 0;
    }
}

// Resets the four port pads (Reset runs for real) and makes pad 4 the
// combined one; the platform callback is a stub.
// PON_TEST: ret=bool poke=0x002EFB24:0x7C100000 poke=0x002EB86C:int execute=0x0003A5AB
PON_FUNC(0x0003A629) bool Pads_Init() {
    g_pfnPadInit_002EFB24();
    g_padIdleFrames = 0;
    for (Pad* pad = g_pads; pad < &g_pads[4]; pad++)
        pad->Reset();
    g_pads[4].type = 9;
    return true;
}

// PON_TEST: args={0|1|0x100|0xFF} ret=void
PON_FUNC(0x0003A65F) void Pad_SetFlag_002CDC38(u8 value) {
    g_padFlag_002CDC38 = value;
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x0003A669) void Pad_SavePrev(Pad* pad) {
    memcpy(pad->prev, pad->buttons, sizeof(pad->buttons));
}

// Rumble on pad 1: motor 5 gets request `slot` (0, 1, else 2), other motors
// switch the small motor on for `frames` updates.
// PON_TEST: args={5|5|4|0},float,int,{0|1|0x101|2},{0|1|2|7} ret=void
// PON_TEST: poke=0x002EEC95:{0|0|0|1} poke=0x00310188:0x40100000 poke=0x40100010:{1|1|0}
PON_FUNC(0x0003A682) void Pad1_Rumble(s32 motor, f32 strength, s32 frames, u8 fade, s32 slot) {
    if (g_rimPaused_002EEC95 != 0)
        return;
    Pad* pad = g_pad1_00310188;
    if (pad->enabled == 0)
        return;
    if (motor == 5) {
        PadRumble* r;
        if (slot == 0)
            r = &pad->rumble[0];
        else if (slot == 1)
            r = &pad->rumble[1];
        else
            r = &pad->rumble[2];
        r->frames = frames;
        r->framesLeft = frames;
        r->fade = fade;
        r->strength = strength;
        return;
    }
    pad->rumbleSmall = frames;
}

// The same for pad 2, which then stops both motors at once.
// PON_TEST: args={5|5|4|0},float,int,{0|1|0x101|2},{0|1|2|7} ret=void
// PON_TEST: poke=0x002EEC95:{0|0|0|1} poke=0x0031018C:0x40100000 poke=0x40100010:{1|1|0}
PON_FUNC(0x0003A725) void Pad2_Rumble(s32 motor, f32 strength, s32 frames, u8 fade, s32 slot) {
    if (g_rimPaused_002EEC95 != 0)
        return;
    Pad* pad = g_pad2_0031018C;
    if (pad->enabled != 0) {
        if (motor == 5) {
            PadRumble* r;
            if (slot == 0)
                r = &pad->rumble[0];
            else if (slot == 1)
                r = &pad->rumble[1];
            else
                r = &pad->rumble[2];
            r->frames = frames;
            r->framesLeft = frames;
            r->fade = fade;
            r->strength = strength;
        } else {
            pad->rumbleSmall = frames;
        }
    }
    pad->SetMotor_00155F87(4, 0.0f);
    pad->SetMotor_00155F87(5, 0.0f);
}

// The combined pad (type 9) asks the four port pads.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=bool seeds=256 use=pads,pad poke=0x4F00010C:{9|1|9}
// PON_TEST: stub=0x00156106:{0|1|5}
PON_FUNC(0x0003A7E9) bool Pad::IsDown(s32 button) {
    if (type == 9) {
        for (s32 i = 0; i < 4; i++) {
            if (g_pads[i].buttons[button] > g_padThreshold[button])
                return true;
        }
        return false;
    }
    if (port == Pad_ExcludedPort_00156106())
        return false;
    return buttons[button] > g_padThreshold[button];
}

// PON_TEST: conv=thiscall ret=bool poke=0x4F00010C:{0|1|9|-1}
PON_FUNC(0x0003A843) bool Pad::IsConnected() {
    return type != 0;
}

// PON_TEST: conv=thiscall args={0|0|1|2|3} ret=bool seeds=1024 use=pads,pad poke=0x4F00010C:{9|1|9}
// PON_TEST: stub=0x00156106:{0|1|5}
PON_FUNC(0x0003A84C) u8 Pad::IsPressed(s32 button) {
    if (type == 9) {
        for (Pad* pad = g_pads; pad < &g_pads[4]; pad++) {
            s32 value = pad->buttons[button];
            if (value != 0 && pad->prev[button] <= g_padThreshold[button] && value > g_padThreshold[button])
                return 1;
        }
        return 0;
    }
    if (port == Pad_ExcludedPort_00156106())
        return 0;
    s32 value = buttons[button];
    if (value != 0 && prev[button] <= g_padThreshold[button] && value > g_padThreshold[button])
        return 1;
    return 0;
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=bool seeds=256 use=pads,pad poke=0x4F00010C:{9|1|9}
// PON_TEST: stub=0x00156106:{0|1|5}
PON_FUNC(0x0003A8C2) u8 Pad::IsReleased(s32 button) {
    if (type == 9) {
        s32 threshold = g_padThreshold[button];
        for (Pad* pad = g_pads; pad < &g_pads[4]; pad++) {
            if (pad->prev[button] > threshold && pad->buttons[button] <= threshold)
                return 1;
        }
        return 0;
    }
    if (port == Pad_ExcludedPort_00156106())
        return 0;
    if (prev[button] > g_padThreshold[button] && buttons[button] <= g_padThreshold[button])
        return 1;
    return 0;
}

// The value (largest of the port pads for the combined pad) between the
// threshold (0) and the maximum (1), divided on the x87 stack.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=double seeds=256 use=pads,pad poke=0x4F00010C:{9|1|9}
PON_FUNC(0x0003A92E) x87 Pad::Analog(s32 button) {
    s32 value;
    if (type == 9) {
        value = 0;
        for (s32 i = 0; i < 4; i++) {
            if (g_pads[i].buttons[button] > value)
                value = g_pads[i].buttons[button];
        }
    } else {
        value = buttons[button];
    }
    if (value == 0)
        return 0.0f;
    s32 max = g_padMax[button];
    s32 threshold = g_padThreshold[button];
    if (value > max)
        value = max;
    s32 above = value < threshold ? 0 : value - threshold;
    return (x87)above / (x87)(max - threshold);
}

// PON_TEST: args={-1|0|1|3|7|2},{0|1|2} ret=ptr seeds=128 poke=0x002EB874:{0|1} poke=0x002EB878:{0|2}
// PON_TEST: poke=0x002EBB18:{1|7} poke=0x002EBB1C:{0|1} poke=0x002EBDBC:{2|3} poke=0x002EBDC0:{2|0}
// PON_TEST: poke=0x002EC060:{3|1} poke=0x002EC064:{0|1} poke=0x002EC304:{7|9} poke=0x002EC308:{0|2}
PON_FUNC(0x0003A99D) Pad* Pads_Find(s32 port, s32 slot) {
    if (port == -1)
        return &g_pads[4];
    for (s32 i = 0; i < 5; i++) {
        if (g_pads[i].port == port && g_pads[i].slot == slot)
            return &g_pads[i];
    }
    return NULL;
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x0003A9DA) void Pad_FillMinusOne(s32* values) {
    for (s32 i = 0; i < PAD_BUTTONS; i++)
        values[i] = -1;
}

// Per button held: count the updates its analog value keeps rising (then -1,
// -2); presses within 30 frames of each other are kept in `combo` (up to
// three per update, five updates). IsDown / IsPressed are stubs here; Analog
// runs for real.
// PON_FIXTURE rep: poke=0x002EEC8C:{100|100|5} poke=0x4F000360:{100|90|60|101|-1|69|70}
// PON_FIXTURE rep: poke=0x4F000364:{0|2|4|5} poke=0x4F00025C:{0|1|-1|-2|3} poke=0x4F000260:{0|1|-1|5}
// PON_FIXTURE rep: poke=0x4F000264:{0|-1|2} poke=0x4F0002C0:{0|0x3F000000|0x3F800000} poke=0x4F0002C4:{0|0x3E800000}
// PON_FIXTURE rep: poke=0x4F000268:{0|3} poke=0x4F0002C8:{0x3F000000|0}
// PON_TEST: args=0x4F000100 ret=void seeds=512 use=rep,pads,pad poke=0x4F00010C:{1|1|9}
// PON_TEST: stub=0x0003A7E9:{0|1|1|1|0|1} stub=0x0003A84C:{0|1|1|0|1} execute=0x0003A92E
PON_FUNC(0x0003A9E9) void Pad_UpdateRepeat(Pad* pad) {
    s32 now = g_levelFrame_002EEC8C;
    s32 elapsed = now - pad->comboTime;
    if (elapsed > 30 || elapsed < 0) {
        pad->comboCount = 0;
        memset(pad->combo, -1, sizeof(pad->combo));
    }
    s32 pressed = 0;
    u8 any = 0;
    for (s32 button = 0; button < PAD_BUTTONS; button++) {
        if (pressed >= 3)
            break;
        if (pad->IsDown(button)) {
            s32 held = pad->repeat[button];
            if (held < 0) {
                pad->repeat[button] = -2;
            } else {
                f32 value = (f32)pad->Analog(button);
                if (value > pad->peak[button]) {
                    pad->peak[button] = value;
                    pad->repeat[button] = held + 1;
                } else {
                    pad->repeat[button] = -1;
                }
            }
            if (pad->IsPressed(button)) {
                any = 1;
                s32 count = pad->comboCount;
                if (count < 5) {
                    pad->combo[count][pressed] = button;
                    pressed++;
                }
                pad->comboTime = now;
            }
        } else if (pad->repeat[button] > 0) {
            pad->repeat[button] = -1;
        } else {
            pad->repeat[button] = 0;
            pad->peak[button] = 0.0f;
        }
    }
    if (any)
        pad->comboCount++;
}

// Records this update's buttons of the record's mask, clamped to 0-255, and
// two words of the player's actor; the frame buffer grows by 1000 frames.
// PON_TEST: conv=thiscall ret=void use=pad poke=0x4F0003A0:{0|0x40100000|0x40100000}
// PON_TEST: poke=0x40100004:{0|0x1FFFFFF|0x5|0x1000001} poke=0x40100010:{0|3|1000} poke=0x40100014:{1000|10|0}
// PON_TEST: poke=0x40100018:0x40200000 poke=0x002EFB08:0x7C100000 stub=0x7C100000:{0x40300000}
// PON_TEST: poke=0x002EEC54:0x40400000 poke=0x40400144:0x40500000 poke=0x4F000120:{300|-7|128|255|256}
PON_FUNC(0x0003AAFC) void Pad::Record() {
    if (record == NULL)
        return;
    if (record->count >= record->capacity) {
        s32 old = record->capacity;
        record->capacity = old + 1000;
        record->frames = (u8*)g_pfnRealloc_002EFB08(record->frames, record->capacity * 0x24, "recordinput", old * 0x24);
    }
    PadRecord* rec = record;
    u8* frame = rec->frames + rec->count * 0x24;
    rec->count++;
    u8* out = frame;
    for (s32 b = 0; b < PAD_BUTTONS; b++) {
        if (record->mask & (1u << b)) {
            s32 value = buttons[b];
            if (value < 0)
                value = 0;
            else if (value > 0xFF)
                value = 0xFF;
            *out++ = (u8)value;
        }
    }
    PadRecordActor* player = (PadRecordActor*)g_gamePointers->playerActor;
    *(s32*)(frame + 0x1C) = player->m_A0;
    *(s32*)(frame + 0x20) = player->m_AC;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0003ABDE) void Pad::ClearButtons() {
    for (s32 i = 0; i < PAD_BUTTONS; i++) {
        prev[i] = buttons[i];
        buttons[i] = 0;
        next[i] = 0;
        repeat[i] = 0;
        peak[i] = 0.0f;
    }
}

// PON_TEST: conv=thiscall args={0|3|24} ret=void
PON_FUNC(0x0003AC0D) void Pad::Force(s32 button) {
    buttons[button] = 0xFF;
    prev[button] = 0xFF;
    next[button] = 0xFF;
}

// The first port pad holding `button` down (IsDown is a stub).
// PON_TEST: args={0|5} ret=ptr stub=0x0003A7E9:{0|0|1|0|0|0|0|1}
PON_FUNC(0x0003AC28) Pad* Pads_FindDown(s32 button) {
    for (Pad* pad = g_pads; pad < &g_pads[4]; pad++) {
        if (pad->IsDown(button))
            return pad;
    }
    return NULL;
}

// PON_TEST: ret=void poke=0x002EB86C:int stub=0x0003A99D:{0x40100000|0x40200000|0x40300000|0x40400000}
PON_FUNC(0x0003AC64) void Pads_SavePrevAll() {
    g_padIdleFrames = 0;
    for (s32 i = 0; i < 4; i++)
        Pad_SavePrev(Pads_Find(i, 0));
}

// PON_TEST: ret=void stub=0x0003A99D:{0x40100000|0x40200000|0x40300000|0x40400000}
PON_FUNC(0x0003AC87) void Pads_StopRumble() {
    for (s32 i = 0; i < 4; i++) {
        Pad* pad = Pads_Find(i, 0);
        pad->rumble[0].frames = 0;
        pad->rumble[0].framesLeft = 0;
        pad->rumble[0].fade = 0;
        pad->rumble[0].strength = 0.0f;
        pad->rumble[1].frames = 0;
        pad->rumble[1].framesLeft = 0;
        pad->rumble[1].fade = 0;
        pad->rumble[1].strength = 0.0f;
        pad->rumble[2].frames = 0;
        pad->rumble[2].framesLeft = 0;
        pad->rumble[2].fade = 0;
        pad->rumble[2].strength = 0.0f;
        pad->rumbleSmall = 0;
        pad->m_29C = 0.0f;
        pad->SetMotor_00155F87(4, 0.0f);
        pad->SetMotor_00155F87(5, 0.0f);
    }
}

// Counts the rumble requests down and drives the motors: motor 4 while
// rumbleSmall runs, motor 5 with the first request that has frames (faded
// by the frames left when asked to).
// PON_FIXTURE rumble: poke=0x002EEC95:{0|0|0|0|0|1|2} poke=0x40100010:{1|1|1|0} poke=0x002EED30:{0|0|1|1}
// PON_FIXTURE rumble: poke=0x0030B941:{0|1} poke=0x40100368:{0|1|3|-1}
// PON_FIXTURE rumble: poke=0x4010036C:{0|1} poke=0x40100370:{0|0|10|4} poke=0x40100374:{0|1|2|5} poke=0x40100378:float
// PON_FIXTURE rumble: poke=0x4010037C:{0|1} poke=0x40100380:{0|0|8|3} poke=0x40100384:{0|1|2|-1} poke=0x40100388:float
// PON_FIXTURE rumble: poke=0x4010038C:{0|1} poke=0x40100390:{0|0|6|0} poke=0x40100394:{0|1|3} poke=0x40100398:float
// PON_TEST: args=0x40100000 ret=void seeds=512 use=rumble stub=0x0003A99D:{0x40200000}
PON_FUNC(0x0003AD24) void Pad_UpdateRumble(Pad* pad) {
    if (g_rimPaused_002EEC95 == 1) {
        Pads_StopRumble();
        return;
    }
    if (pad->enabled == 0)
        return;
    if ((g_padGameFlags_002EED30 & 1) && g_padRumbleOverride_0030B941 == 0) {
        pad->SetMotor_00155F87(4, 0.0f);
        pad->SetMotor_00155F87(5, 0.0f);
        return;
    }
    if (pad->rumbleSmall > 0) {
        pad->SetMotor_00155F87(4, 1.0f);
        if (--pad->rumbleSmall == 0)
            pad->SetMotor_00155F87(4, 0.0f);
    }
    for (s32 i = 0; i < 3; i++) {
        PadRumble* r = &pad->rumble[i];
        if (r->framesLeft > 0 && --r->framesLeft == 0) {
            r->frames = 0;
            r->strength = 0.0f;
        }
    }
    if (pad->rumble[0].framesLeft == 0 && pad->rumble[1].framesLeft == 0 && pad->rumble[2].framesLeft == 0)
        pad->SetMotor_00155F87(5, 0.0f);
    f32 value;
    if (pad->rumble[0].frames > 0) {
        if (pad->rumble[0].fade != 0)
            value = (f32)pad->rumble[0].framesLeft / (f32)pad->rumble[0].frames * pad->rumble[0].strength;
        else
            value = pad->rumble[0].strength;
    } else if (pad->rumble[1].frames > 0) {
        if (pad->rumble[1].fade != 0)
            value = (f32)pad->rumble[1].framesLeft / (f32)pad->rumble[1].frames * pad->rumble[1].strength;
        else
            value = pad->rumble[1].strength;
    } else if (pad->rumble[2].frames > 0) {
        if (pad->rumble[2].fade != 0)
            value = (f32)pad->rumble[2].framesLeft / (f32)pad->rumble[2].frames * pad->rumble[2].strength;
        else
            value = pad->rumble[2].strength;
    } else {
        return;
    }
    pad->SetMotor_00155F87(5, value);
}

// One update: the new values become current, rumble is updated; pad 1 counts
// the updates without a button down (IsDown is a stub).
// PON_TEST: args=0x40100000 ret=void seeds=128 poke=0x4010000C:{0|1|9} poke=0x00310188:{0x40100000|0x40100000|0x40200000}
// PON_TEST: poke=0x002EB86C:int stub=0x0003A7E9:{0|0|0|0|0|0|1|0}
PON_FUNC(0x0003AEEE) void Pad_Update(Pad* pad) {
    memcpy(pad->prev, pad->buttons, sizeof(pad->buttons));
    memcpy(pad->buttons, pad->next, sizeof(pad->buttons));
    memset(pad->next, 0, sizeof(pad->next));
    if (pad->type != 0) {
        Pad_UpdateRumble(pad);
        if (pad == g_pad1_00310188) {
            s32 b;
            for (b = 0; b < PAD_BUTTONS; b++) {
                if (pad->IsDown(b)) {
                    g_padIdleFrames = 0;
                    break;
                }
            }
            if (b == PAD_BUTTONS)
                g_padIdleFrames++;
        }
    }
}

// A signed axis from two buttons; the comparison with 0 is on the unrounded
// x87 value (a NaN is returned as it is).
// PON_TEST: conv=thiscall args={0|1},{2|3} ret=double seeds=128 use=pads,pad poke=0x4F00010C:{1|9}
// PON_TEST: execute=0x0003A92E
PON_FUNC(0x0003AF61) x87 Pad::Axis(s32 positive, s32 negative) {
    x87 value = Analog(positive);
    if (value == 0)
        value = -Analog(negative);
    return value;
}
