// NP3Slider.h - CNP3Slider, NoisePilot3's fader: a value that moves linearly
// from a start to an end value over a time, in a linear, square-root or
// fourth-root space (getValue() maps it back: v, v^2 or v^4). Sound modes,
// the mix manager (one per bus) and the reverb manager (two) use it. Code:
// NP3Slider.cpp (0x000D821D-0x000D8512).
//
// Class name and base from RTTI (.?AVCNP3Slider@@, base CHeapBase, vftable
// 0x00292290 with one slot, the scalar deleting destructor 0x000D84F7). No
// strings: member names are descriptive (NP3MiscMan.h has a minimal view of
// this class; the member signatures here match it, so the names bound in
// NP3MixMan.cpp are the same symbols).
#pragma once
#include "NoisePilot3/unknown/HeapBase.h"

class CNP3Slider : public CHeapBase {
public:
    // m_mode: the space the value moves in.
    enum {
        MODE_LINEAR = 0,
        MODE_SQUARE = 1,   // moves sqrt(v); getValue() squares it
        MODE_FOURTH = 2,   // moves v^(1/4); getValue() raises it to the 4th power
    };

    CNP3Slider();                                         // 0x000D821D
    virtual ~CNP3Slider();                                // 0x000D8319 (slot 0: 0x000D84F7)
    BOOL shutdown();                                      // 0x000D8253
    BOOL update(f32 dt);                                  // 0x000D826C
    x87 getValue();                                       // 0x000D82B6 (ST0, an exact float)
    BOOL setup(f32 value, s32 mode);                      // 0x000D8339
    BOOL start(f32 from, f32 to, f32 time, s32 mode);     // 0x000D83B0

    // A fade is under way (inline: the reverb manager reads the fields).
    BOOL getIsFading() const { return m_duration > m_time; }

    u32 m_isSetup;     // 0x04
    s32 m_mode;        // 0x08 MODE_*
    f32 m_value;       // 0x0C current value (in the mode's space)
    f32 m_end;         // 0x10 end value
    f32 m_rate;        // 0x14 change per time unit
    f32 m_time;        // 0x18 time faded so far
    f32 m_duration;    // 0x1C fade time (0 = none)
};
PON_SIZE(CNP3Slider, 0x20);
