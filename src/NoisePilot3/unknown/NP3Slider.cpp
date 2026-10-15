// NP3Slider.cpp - CNP3Slider, NoisePilot3's fader (see NP3Slider.h),
// 0x000D821D-0x000D8512.
//
// Bounds (no strings): the .rdata of this unit is the CNP3Slider vftable
// (0x00292290, right after CNP3SequenceInstance's last message); the CReverbMan
// vftable (0x00292298) follows directly, then the audio manager back end's
// (CSingleton<CAudioManBack> 0x002922A0). The code runs from the constructor
// (0x000D821D, after CNP3SequenceInstance's update) to the scalar deleting
// destructor (0x000D84F7); CReverbMan's constructor follows (0x000D8513). The
// slider and the reverb manager may share one file (nothing separates them);
// one class per file is the convention of the neighbouring units (hypothesis).
// The file name follows the class.
#include "NoisePilot3/unknown/NP3Slider.h"

// CRT sqrt (0x001F91A8, config/symbols.d/VectorMath.tsv): the result in ST0.
extern "C" double sqrt(double x);

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000D821D) CNP3Slider::CNP3Slider() {
    m_isSetup = 0;
    m_mode = MODE_LINEAR;
    m_value = 0.0f;
    m_end = 0.0f;
    m_rate = 0.0f;
    m_time = 0.0f;
    m_duration = 0.0f;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000D8253) BOOL CNP3Slider::shutdown() {
    m_mode = MODE_LINEAR;
    m_isSetup = 0;
    m_duration = 0.0f;
    m_time = 0.0f;
    return TRUE;
}

// Advances a fade by dt; at its end the value is the end value.
// PON_TEST: conv=thiscall args={0x3F800000|0x7FC00000|0x40000000|0x3DCCCCCD|0x40C00000} ret=int seeds=256 poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F00010C:{0x3F000000|0xBF800000} poke=0x4F000110:{0x3F800000|0}
// PON_TEST: poke=0x4F000114:{0x3DCCCCCD|0xBE000000} poke=0x4F000118:{0|0x40000000|0x41200000|0x7FC00000}
// PON_TEST: poke=0x4F00011C:{0x40A00000|0|0x41200000|0x7FC00000}
PON_FUNC(0x000D826C) BOOL CNP3Slider::update(f32 dt) {
    if (!m_isSetup)
        return FALSE;
    if (m_duration > m_time) {
        f32 time = dt + m_time;
        m_value = m_rate * dt + m_value;
        m_time = time;
        if (time >= m_duration)
            m_value = m_end;
    }
    return TRUE;
}

// The value in linear space (0 when not set up or in an unknown mode).
// PON_TEST: conv=thiscall ret=double poke=0x4F000104:{0|1|1|1|1} poke=0x4F000108:{0|1|2|3}
// PON_TEST: poke=0x4F00010C:{0x3F000000|0x3F3504F3|0x40400000|0xBF19999A|0x7F7FFFFF}
PON_FUNC(0x000D82B6) x87 CNP3Slider::getValue() {
    f32 value = 0.0f;
    if (!m_isSetup)
        return 0.0f;
    if (m_mode == MODE_LINEAR) {
        value = m_value;
    } else if (m_mode == MODE_SQUARE) {
        f32 v = m_value;
        value = v * v;
    } else if (m_mode == MODE_FOURTH) {
        f32 v = m_value;
        value = v * v * v * v;
    }
    return value;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000D8319) CNP3Slider::~CNP3Slider() {
    m_mode = MODE_LINEAR;
    m_isSetup = 0;
    m_duration = 0.0f;
    m_time = 0.0f;
}

// Sets the value (in the mode's space) unless set up already.
// PON_TEST: conv=thiscall args=float,{0|1|2|3} ret=int poke=0x4F000104:{0|0|0|1|2}
// PON_TEST: stub=0x001F91A8:f{0.70710678118654757|2|1.4142135623730951}
PON_FUNC(0x000D8339) BOOL CNP3Slider::setup(f32 value, s32 mode) {
    if (m_isSetup == 1)
        return TRUE;
    m_mode = mode;
    if (mode == MODE_LINEAR) {
        m_value = value;
        m_end = value;
    } else if (mode == MODE_SQUARE) {
        f32 v = (f32)sqrt(value);
        m_value = v;
        m_end = v;
    } else if (mode == MODE_FOURTH) {
        f32 v = (f32)sqrt(sqrt(value));
        m_value = v;
        m_end = v;
    }
    m_rate = 0.0f;
    m_time = 0.0f;
    m_duration = 0.0f;
    m_isSetup = 1;
    return TRUE;
}

// Fades from `from` to `to` over `time`; with no time, or less than 0.0001
// between the two, the value jumps to `to`.
// PON_TEST: conv=thiscall ret=int seeds=512 args={0x3F000000|0|0x3F800000|0x3E800000|0xBF000000},{0x3F800000|0x3851B717|0|0x3E800000|0x3F19999A|0x7FC00000},{0|0x41200000|0x3F000000|0x41F00000|0xBF800000|0x7FC00000},{0|1|2|3}
// PON_TEST: poke=0x4F000104:{0|1|1|1|1|1}
// PON_TEST: stub=0x001F91A8:f{0.70710678118654757|0.3|1.4142135623730951|0.84089641525371461}
PON_FUNC(0x000D83B0) BOOL CNP3Slider::start(f32 from, f32 to, f32 time, s32 mode) {
    if (!m_isSetup)
        return FALSE;
    m_time = 0.0f;
    m_mode = mode;
    if (time != 0.0f) {
        f32 d = from - to;
        f32 distance = d >= 0.0f ? d : 0.0f - d;
        if (!(0.0001f > distance)) {
            m_duration = time;
            if (mode == MODE_LINEAR) {
                m_rate = (to - from) / time;
                m_value = from;
                m_end = to;
            } else if (mode == MODE_SQUARE || mode == MODE_FOURTH) {
                f32 start;
                double end;
                if (mode == MODE_SQUARE) {
                    start = (f32)sqrt(from);
                    end = sqrt(to);
                } else {
                    start = (f32)sqrt(sqrt(from));
                    end = sqrt(sqrt(to));
                }
                m_rate = (f32)((end - (double)start) / (double)time);
                m_value = start;
                m_end = (f32)end;
            }
            return TRUE;
        }
    }
    m_rate = 0.0f;
    m_duration = 0.0f;
    if (mode == MODE_LINEAR)
        m_value = to;
    else if (mode == MODE_SQUARE)
        m_value = (f32)sqrt(to);
    else if (mode == MODE_FOURTH)
        m_value = (f32)sqrt(sqrt(to));
    m_end = m_value;
    return TRUE;
}
