// AudioManVoiceFront.cpp - CAudioManVoiceFront and the vector operators emitted
// with it (0x000EBFC6-0x000ED3FB, between CAudioManPlayStateFront's file and
// CAudioManWaveFront's). See AudioManVoiceFront.h. Bank commands sent to the
// back end (type 1), each with the voice's handle: 6 gain, 7 pitch (cents),
// 8 pan (two halfwords), 9 reverb, 10 position, 11 min/max distance,
// 12 velocity, 13 channel gains; gains in hundredths of a decibel.
#include "NoisePilot3/unknown/AudioManVoiceFront.h"

#include "NoisePilot3/unknown/AudioManFront.h"
#include "NoisePilot3/unknown/AudioManMatrix.h"
#include "NoisePilot3/unknown/AudioManPerformanceFront.h"
#include "NoisePilot3/unknown/Utility.h"
#include "unknown/RimTrace.h"

// ---- other translation units -------------------------------------------------------------
PON_REF(0x000E3DD5, &CAudioManVoice::operator=);
PON_REF(0x000E3E1F, &CAudioManVoice::operator==);
PON_REF(0x000E3E48, &CAudioManVoice::setup);
PON_REF(0x000E3E6F, &CAudioManVoice::shutdown);
PON_REF(0x000CB5B9, &CSingleton<CAudioManFront>::create);
PON_REF(0x0030ACA8, &CSingleton<CAudioManFront>::s_instance);
PON_REF(0x000E58ED, &CSingleton<CAudioManPerformanceFront>::create);
PON_REF(0x0030ACDC, &CSingleton<CAudioManPerformanceFront>::s_instance);
PON_REF(0x000EA7AB, &CAudioManPerformanceFront::getListenerTransform);
PON_REF(0x000EAB4F, &CAudioManPerformanceFront::getListenerSpaceGain);
PON_REF(0x000E34C2, &CAudioManMatrix::transformPoint);
PON_REF(0x000E3B72, &CAudioManVector::scale);
PON_REF(0x000E3BE5, &CAudioManVector::getLength);
PON_REF(0x000E3C82, &CAudioManVector::normalize);
PON_REF(0x000F080D, &NP3_RadToDeg);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);

// The audio manager's conversions (AudioManUtility.cpp): results in ST0, unrounded.
x87 NP3_ScalarToSemitones_000E380C(f32 ratio);
PON_REF(0x000E380C, &NP3_ScalarToSemitones_000E380C);
x87 NP3_ScalarToDb_000E38D6(f32 scalar);
PON_REF(0x000E38D6, &NP3_ScalarToDb_000E38D6);
// The CRT atan through its thunk: result in ST0.
x87 Crt_atan_001FA81C(double x);
PON_REF(0x001FA81C, &Crt_atan_001FA81C);

// The origin (.data, CAudioManVector (0, 0, 0)).
extern CAudioManVector g_np3Origin_002D551C;
PON_REF(0x002D551C, &g_np3Origin_002D551C);

// CAudioManVector's constructor and destructor, passed to the eh vector
// iterators by address.
extern "C" void AudioManVoiceFront_VectorCtor_000E3B24();
PON_REF(0x000E3B24, &AudioManVoiceFront_VectorCtor_000E3B24);
extern "C" void AudioManVoiceFront_VectorDtor_000E3B6B();
PON_REF(0x000E3B6B, &AudioManVoiceFront_VectorDtor_000E3B6B);

#define AUDIOMAN_MIN_GAIN 0.0001f
#define AUDIOMAN_MIN_PITCH 0.25f
#define AUDIOMAN_MAX_PITCH 4.0f
#define AUDIOMAN_MIN_DISTANCE 0.01f
#define AUDIOMAN_MAX_DISTANCE 1000000000.0f
#define AUDIOMAN_MAX_DOPPLER 10.0f
#define AUDIOMAN_MIN_DB (-8000)
#define AUDIOMAN_PI 3.14159274f
#define AUDIOMAN_HALF_PI 1.57079637f
#define AUDIOMAN_EPSILON 0.0001f

// MSVC's float-to-integer conversion (__ftol2): a 64-bit truncation whose low
// half is used (NaN and out-of-range values give 0x8000000000000000, low half 0).
static inline __attribute__((always_inline)) s32 VoiceFront_Ftol(x87 value) {
    return (s32)(s64)value;
}

// Hundredths of a decibel (the x87 expression MSVC computed on the
// conversion's ST0 result).
static inline __attribute__((always_inline)) s32 VoiceFront_Millibels(f32 scalar) {
    return VoiceFront_Ftol(NP3_ScalarToDb_000E38D6(scalar) * (x87)100.0f + (x87)0.5f);
}

// ---- test fixtures -----------------------------------------------------------------------
// "voice": a CAudioManVoiceFront at `this` (front set up or not, 3D or 2D),
// handle 3, wave 5, with settings (some equal to the values the tests pass),
// dirty bits, and CAudioManVectors with their real vftable.
// PON_FIXTURE voice: poke=0x4F000100:0x0029A4E0 poke=0x4F000104:{0x01|0x101|0x301|0x100} poke=0x4F000108:3
// PON_FIXTURE voice: poke=0x4F00010C:5 poke=0x4F000110:{0|1|0|3} poke=0x4F000114:{0|0x01|0x10|0x20|0xFF}
// PON_FIXTURE voice: poke=0x4F000118:{0x3F800000|0x3F000000|0x3F8020C5|0x40000000} poke=0x4F00011C:{0x3F800000|0x3E800000}
// PON_FIXTURE voice: poke=0x4F000120:{0x3F800000|0x3F400000} poke=0x4F000124:{0x3F800000|0x40000000}
// PON_FIXTURE voice: poke=0x4F000128:0x0028A95C poke=0x4F00012C:{0x40A00000|0x3F800000} poke=0x4F000130:0x3F800000 poke=0x4F000134:{0xC1200000|0x00000000}
// PON_FIXTURE voice: poke=0x4F000138:{0x3F800000|0x40A00000} poke=0x4F00013C:{0x42C80000|0x4E6E6B28}
// PON_FIXTURE voice: poke=0x4F000140:0x0028A95C poke=0x4F000144:0x40800000 poke=0x4F000148:0x3F800000 poke=0x4F00014C:0xC1100000
// PON_FIXTURE voice: poke=0x4F000150:0x0028A95C poke=0x4F000154:0x3F800000 poke=0x4F000160:0x0028A95C poke=0x4F000168:0x3F000000
// PON_FIXTURE voice: poke=0x4F000170:0x0028A95C poke=0x4F00017C:0xBF800000 poke=0x4F000180:0x0028A95C poke=0x4F000184:0x40000000
// PON_FIXTURE voice: poke=0x4F000190:0x0028A95C poke=0x4F000198:0x3E800000
// PON_FIXTURE voice: poke=0x4F0001A0:{0x3F800000|0x3F000000|0x3F8020C5|0x40000000} poke=0x4F0001A4:0x3F800000 poke=0x4F0001A8:{0x3F800000|0x3F000000}
// PON_FIXTURE voice: poke=0x4F0001AC:0x3F800000 poke=0x4F0001B0:0x3F800000 poke=0x4F0001B4:{0x3F800000|0x38D1B717} poke=0x4F0001B8:0x3F800000
// PON_FIXTURE voice: poke=0x4F0001BC:{0|0x3F000000} poke=0x4F0001C0:{0|0x40000000} poke=0x4F0001C4:{0|7}
// "front": the audio manager front end's instance (its courier at 0x40810110,
// frame rate 30, frame count) and the performance's (listener changed or not).
// PON_FIXTURE front: poke=0x0030ACA8:0x40810100 poke=0x40810180:0x41F00000 poke=0x4081010C:{0|1|2|3|7}
// PON_FIXTURE front: poke=0x0030ACDC:0x40840100 poke=0x4084010C:{0|1|0}
// "vec": CAudioManVector's members run for real.
// PON_FIXTURE vec: execute=0x000E3B24,0x000E3B6B,0x000E3B3F,0x000F062B,0x000C9CAA,0x000E3B72,0x001F93BA,0x001F92F8

// PON_TEST: conv=thiscall ret=ptr use=vec poke=0x4F000104:{0|0x100|0x3FF|0xFFFF}
PON_FUNC(0x000EBFC6) CAudioManVoiceFront::CAudioManVoiceFront() {
    eh_vector_constructor_iterator_001F93BA(m_steps, sizeof(CAudioManVector), 5,
                                            (void*)&AudioManVoiceFront_VectorCtor_000E3B24,
                                            (void*)&AudioManVoiceFront_VectorDtor_000E3B6B);
    m_flags &= ~FLAG_FRONT_SETUP;
    m_dirty = 0;
    m_priority = 0;
    m_gain = 1.0f;
    m_pitch = 1.0f;
    m_panLeft = 1.0f;
    m_panRight = 1.0f;
    m_reverbWetness = 0.0f;
    m_position = g_np3Origin_002D551C;
    m_minDistance = 1.0f;
    m_maxDistance = AUDIOMAN_MAX_DISTANCE;
    m_dopplerFactor = 0.0f;
    m_lastPosition = g_np3Origin_002D551C;
    CAudioManVector* step = getSteps();
    for (u32 i = 5; i != 0; i--, step++)
        *step = g_np3Origin_002D551C;
    m_gain3D = 1.0f;
    for (u32 i = 0; i < 6; i++)
        m_channelGains[i] = 1.0f;
}

// PON_TEST: conv=thiscall args={0x40100100|0x4F000100} ret=ptr seeds=128 use=voice use=vec
// PON_TEST: poke=0x40100100:0x0029A4E0 poke=0x40100104:{0|0x101|0x301} poke=0x40100108:2 poke=0x4010010C:4
// PON_TEST: poke=0x40100110:1 poke=0x40100114:0x24 poke=0x40100118:0x3F000000 poke=0x40100128:0x0028A95C
// PON_TEST: poke=0x4010012C:0x40000000 poke=0x40100140:0x0028A95C poke=0x40100150:0x0028A95C poke=0x40100160:0x0028A95C
// PON_TEST: poke=0x40100170:0x0028A95C poke=0x40100180:0x0028A95C poke=0x40100190:0x0028A95C poke=0x401001A4:0x3E000000
// PON_TEST: poke=0x401001C4:9 stub=0x000EC9AB:{0|1|1|2}
PON_FUNC(0x000EC0FB) CAudioManVoiceFront& CAudioManVoiceFront::operator=(const CAudioManVoiceFront& other) {
    if (this != &other) {
        CAudioManVoice::operator=(other);
        shutdown();
        if (other.m_flags & FLAG_FRONT_SETUP) {
            if (setup(other.m_index, other.m_wave, other.m_type) == 1) {
                m_dirty = other.m_dirty;
                m_priority = other.m_priority;
                m_gain = other.m_gain;
                m_pitch = other.m_pitch;
                m_panLeft = other.m_panLeft;
                m_panRight = other.m_panRight;
                m_reverbWetness = other.m_reverbWetness;
                m_position = other.m_position;
                m_minDistance = other.m_minDistance;
                m_maxDistance = other.m_maxDistance;
                m_dopplerFactor = other.m_dopplerFactor;
                m_lastPosition = other.m_lastPosition;
                CAudioManVector* step = getSteps();
                const CAudioManVector* source = (const CAudioManVector*)other.m_steps;
                for (u32 i = 5; i != 0; i--, step++, source++)
                    *step = *source;
                m_gain3D = other.m_gain3D;
                for (u32 i = 0; i < 6; i++)
                    m_channelGains[i] = other.m_channelGains[i];
            } else {
                RimTrace("CAudioManVoiceFront::operator=():  Failed to setup this Voice!\n");
            }
        }
    }
    return *this;
}

// PON_TEST: conv=thiscall args=0x40100100 ret=int stub=0x000E3E1F:{0|1|1|2}
// PON_TEST: poke=0x4F000104:{0|0x100|0x1FF} poke=0x40100104:{0|0x100|0x3FE}
PON_FUNC(0x000EC234) BOOL CAudioManVoiceFront::operator==(const CAudioManVoiceFront& other) {
    if (CAudioManVoice::operator==(other) == 1 && !((other.m_flags ^ m_flags) & FLAG_FRONT_SETUP))
        return TRUE;
    return FALSE;
}

// PON_TEST: conv=thiscall ret=int use=voice use=vec
PON_FUNC(0x000EC25E) BOOL CAudioManVoiceFront::shutdown() {
    CAudioManVoice::shutdown();
    m_dirty = 0;
    m_priority = 0;
    m_gain = 1.0f;
    m_pitch = 1.0f;
    m_panLeft = 1.0f;
    m_panRight = 1.0f;
    m_reverbWetness = 0.0f;
    m_position = g_np3Origin_002D551C;
    m_minDistance = 1.0f;
    m_maxDistance = AUDIOMAN_MAX_DISTANCE;
    m_dopplerFactor = 0.0f;
    m_lastPosition = g_np3Origin_002D551C;
    CAudioManVector* step = getSteps();
    for (u32 i = 5; i != 0; i--, step++)
        *step = g_np3Origin_002D551C;
    m_flags &= ~(FLAG_FRONT_SETUP | FLAG_FORCE_3D);
    m_gain3D = 1.0f;
    for (u32 i = 0; i < 6; i++)
        m_channelGains[i] = 1.0f;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100|0x1FF|0xFFFFFEFF}
PON_FUNC(0x000EC337) BOOL CAudioManVoiceFront::getIsFrontSetup() {
    return (m_flags >> 8) & 1;
}

// PON_TEST: conv=thiscall args=int ret=int use=voice
PON_FUNC(0x000EC341) BOOL CAudioManVoiceFront::setPriority(u32 priority) {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    m_priority = priority;
    return TRUE;
}

// PON_TEST: conv=thiscall args=0x40100100 ret=int use=voice use=vec poke=0x40100100:0x0028A95C
// PON_TEST: poke=0x40100104:{0x40A00000|0} poke=0x40100108:0x3F800000 poke=0x4010010C:{0xC1200000|0}
PON_FUNC(0x000EC35B) BOOL CAudioManVoiceFront::setPosition(const CAudioManVector* position) {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    if (m_type != TYPE_3D) {
        RimTrace("CAudioManVoiceFront::setPosition():  Voice is not 3D!\n");
        return FALSE;
    }
    if (!(m_position == *position)) {
        m_position = *position;
        m_dirty |= DIRTY_POSITION;
    }
    return TRUE;
}

// CAudioManVector + / - (the result through the hidden first argument).
// PON_TEST: args=ptr,0x40100100,0x40200100 ret=ptr execute=0x000E3B3F
// PON_TEST: poke=0x40100104:{0x3F800000|0x7F800000} poke=0x40100108:0x40000000 poke=0x4010010C:0xC0400000
// PON_TEST: poke=0x40200104:0x3F000000 poke=0x40200108:{0xC0000000|0x33800000} poke=0x4020010C:0x4CBEBC20
PON_FUNC(0x000EC3A3) CAudioManVector operator+(const CAudioManVector& a, const CAudioManVector& b) {
    return CAudioManVector(a.x + b.x, a.y + b.y, a.z + b.z);
}

// PON_TEST: args=ptr,0x40100100,0x40200100 ret=ptr execute=0x000E3B3F
// PON_TEST: poke=0x40100104:{0x3F800000|0x7F800000} poke=0x40100108:0x40000000 poke=0x4010010C:0xC0400000
// PON_TEST: poke=0x40200104:0x3F000000 poke=0x40200108:{0xC0000000|0x33800000} poke=0x4020010C:0x4CBEBC20
PON_FUNC(0x000EC3F0) CAudioManVector operator-(const CAudioManVector& a, const CAudioManVector& b) {
    return CAudioManVector(a.x - b.x, a.y - b.y, a.z - b.z);
}

// PON_TEST: conv=thiscall ret=void use=voice
PON_FUNC(0x000EC43D) CAudioManVoiceFront::~CAudioManVoiceFront() {
    shutdown();
    eh_vector_destructor_iterator_001F92F8(m_steps, sizeof(CAudioManVector), 5,
                                           (void*)&AudioManVoiceFront_VectorDtor_000E3B6B);
}

// The setters clamp the value and mark it to be sent when it changed (NaN
// passes the clamps and always counts as a change).
// PON_TEST: conv=thiscall args=float ret=int use=voice
// PON_TEST: poke=0x40000100:{0x3F800000|0x3F000000|0x00000000|0x3F800001|0x7FC00000|0x38D1B717|0xBF800000}
PON_FUNC(0x000EC4A6) BOOL CAudioManVoiceFront::setGain(f32 gain) {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    if (AUDIOMAN_MIN_GAIN > gain)
        gain = AUDIOMAN_MIN_GAIN;
    else if (gain > 1.0f)
        gain = 1.0f;
    if (m_gain != gain) {
        m_dirty |= DIRTY_GAIN;
        m_gain = gain;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=float ret=int use=voice
PON_FUNC(0x000EC4F4) BOOL CAudioManVoiceFront::setPitch(f32 pitch) {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    if (AUDIOMAN_MIN_PITCH > pitch)
        pitch = AUDIOMAN_MIN_PITCH;
    else if (pitch > AUDIOMAN_MAX_PITCH)
        pitch = AUDIOMAN_MAX_PITCH;
    if (m_pitch != pitch) {
        m_dirty |= DIRTY_PITCH;
        m_pitch = pitch;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=float,float ret=int use=voice
PON_FUNC(0x000EC53E) BOOL CAudioManVoiceFront::setPan(f32 left, f32 right) {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    if (AUDIOMAN_MIN_GAIN > left)
        left = AUDIOMAN_MIN_GAIN;
    else if (left > 1.0f)
        left = 1.0f;
    if (AUDIOMAN_MIN_GAIN > right)
        right = AUDIOMAN_MIN_GAIN;
    else if (right > 1.0f)
        right = 1.0f;
    if (m_panLeft != left || m_panRight != right) {
        m_dirty |= DIRTY_PAN;
        m_panLeft = left;
        m_panRight = right;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=float ret=int use=voice
PON_FUNC(0x000EC5B9) BOOL CAudioManVoiceFront::setReverbWetness(f32 wetness) {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    if (0.0f > wetness)
        wetness = 0.0f;
    else if (wetness > 1.0f)
        wetness = 1.0f;
    if (m_reverbWetness != wetness) {
        m_dirty |= DIRTY_REVERB;
        m_reverbWetness = wetness;
    }
    return TRUE;
}

// The minimum is raised to 0.01 and then lowered back to the given value (the
// original's clamp has no effect); the maximum is limited to 1e9.
// PON_TEST: conv=thiscall args={0x3F800000|0x40A00000|0x41200000|0x3C23D70A|0},{0x42C80000|0x4E6E6B28|0x7F000000|0x3F800000}
// PON_TEST: ret=int seeds=128 use=voice
PON_FUNC(0x000EC602) BOOL CAudioManVoiceFront::setMinMaxDistance(f32 minDistance, f32 maxDistance) {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    if (m_type != TYPE_3D) {
        RimTrace("CAudioManVoiceFront::setMinMaxDistance():  Voice is not 3D!\n");
        return FALSE;
    }
    if (minDistance > maxDistance) {
        RimTrace("CAudioManVoiceFront::setMinMaxDistance():  Min distance %f is greater than max distance %f!\n",
                 (double)minDistance, (double)maxDistance);
        return FALSE;
    }
    f32 lo = AUDIOMAN_MIN_DISTANCE > minDistance ? AUDIOMAN_MIN_DISTANCE : minDistance;
    if (lo > minDistance)
        lo = minDistance;
    if (maxDistance > AUDIOMAN_MAX_DISTANCE)
        maxDistance = AUDIOMAN_MAX_DISTANCE;
    if (m_minDistance != lo || m_maxDistance != maxDistance) {
        m_dirty |= DIRTY_DISTANCE;
        m_minDistance = lo;
        m_maxDistance = maxDistance;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=float ret=int use=voice
PON_FUNC(0x000EC6A7) BOOL CAudioManVoiceFront::setDopplerFactor(f32 factor) {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    if (m_type != TYPE_3D) {
        RimTrace("CAudioManVoiceFront::setDopplerFactor():  Voice is not 3D!\n");
        return FALSE;
    }
    if (0.0f > factor)
        factor = 0.0f;
    else if (factor > AUDIOMAN_MAX_DOPPLER)
        factor = AUDIOMAN_MAX_DOPPLER;
    if (m_dopplerFactor != factor) {
        m_dirty |= DIRTY_DOPPLER;
        m_dopplerFactor = factor;
    }
    return TRUE;
}

static inline __attribute__((always_inline)) f32 VoiceFront_ClampGain(f32 g) {
    if (AUDIOMAN_MIN_GAIN > g)
        return AUDIOMAN_MIN_GAIN;
    if (g > 1.0f)
        return 1.0f;
    return g;
}

// PON_TEST: conv=thiscall args=float,float,float,float,float,float ret=int seeds=128 use=voice
PON_FUNC(0x000EC701) BOOL CAudioManVoiceFront::setChannelGains(f32 g0, f32 g1, f32 g2, f32 g3, f32 g4, f32 g5) {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    g0 = VoiceFront_ClampGain(g0);
    g1 = VoiceFront_ClampGain(g1);
    g2 = VoiceFront_ClampGain(g2);
    g3 = VoiceFront_ClampGain(g3);
    g4 = VoiceFront_ClampGain(g4);
    g5 = VoiceFront_ClampGain(g5);
    if (m_channelGains[0] != g0 || m_channelGains[1] != g1 || m_channelGains[2] != g2 || m_channelGains[3] != g3 ||
        m_channelGains[4] != g4 || m_channelGains[5] != g5) {
        m_dirty |= DIRTY_CHANNEL_GAINS;
        m_channelGains[0] = g0;
        m_channelGains[1] = g1;
        m_channelGains[2] = g2;
        m_channelGains[3] = g3;
        m_channelGains[4] = g4;
        m_channelGains[5] = g5;
    }
    return TRUE;
}

// Every setting to its default through its setter, after setting the stored
// value to something else so that the setter marks it to be sent.
// PON_TEST: conv=thiscall ret=int use=voice
PON_FUNC(0x000EC855) BOOL CAudioManVoiceFront::setDefaults() {
    m_gain = AUDIOMAN_MIN_GAIN;
    setGain(1.0f);
    m_pitch = AUDIOMAN_MAX_PITCH;
    setPitch(1.0f);
    m_panLeft = AUDIOMAN_MIN_GAIN;
    m_panRight = AUDIOMAN_MIN_GAIN;
    setPan(1.0f, 1.0f);
    m_reverbWetness = 1.0f;
    setReverbWetness(0.0f);
    if (m_type == TYPE_3D) {
        m_position.x = 1.0f;
        m_position.y = 1.0f;
        m_position.z = 1.0f;
        setPosition(&g_np3Origin_002D551C);
        m_minDistance = AUDIOMAN_MIN_DISTANCE;
        m_maxDistance = AUDIOMAN_MIN_DISTANCE;
        setMinMaxDistance(1.0f, AUDIOMAN_MAX_DISTANCE);
        m_dopplerFactor = AUDIOMAN_MAX_DOPPLER;
        setDopplerFactor(0.0f);
    }
    for (u32 i = 0; i < 6; i++)
        m_channelGains[i] = AUDIOMAN_MIN_GAIN;
    setChannelGains(1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
    return TRUE;
}

// PON_TEST: conv=thiscall args=int,int,int ret=int use=voice use=vec stub=0x000E3E48:{0|1|1}
PON_FUNC(0x000EC9AB) BOOL CAudioManVoiceFront::setup(s32 index, s32 wave, s32 type) {
    BOOL result = FALSE;
    if (m_flags & FLAG_FRONT_SETUP)
        return TRUE;
    if (CAudioManVoice::setup(index, wave, type)) {
        m_dirty = 0;
        m_priority = 0;
        m_gain = 1.0f;
        m_pitch = 1.0f;
        m_panLeft = 1.0f;
        m_panRight = 1.0f;
        m_reverbWetness = 0.0f;
        m_position = g_np3Origin_002D551C;
        m_minDistance = 1.0f;
        m_maxDistance = AUDIOMAN_MAX_DISTANCE;
        m_dopplerFactor = 0.0f;
        m_lastPosition = g_np3Origin_002D551C;
        CAudioManVector* step = getSteps();
        for (u32 i = 5; i != 0; i--, step++)
            *step = g_np3Origin_002D551C;
        m_flags |= FLAG_FRONT_SETUP | FLAG_FORCE_3D;
        m_gain3D = 1.0f;
        for (u32 i = 0; i < 6; i++)
            m_channelGains[i] = 1.0f;
        result = TRUE;
        setDefaults();
    } else {
        RimTrace("CAudioManVoiceFront::setup():  Failed to setup base!\n");
        shutdown();
    }
    return result;
}

// The 3D settings: when the listener, the gain, the position or the distances
// changed, the gain is attenuated by the distance to the listener (1 inside the
// minimum distance, 0.0001 beyond the maximum, else ((max - d) / (max - min))^4)
// and by the listener space gain of the voice's direction (its angle around the
// listener's up axis, in degrees), and the velocity (the mean of the last six
// position steps, per second, times the Doppler factor) is sent; then the
// position and the distances when they changed. The tests run the vector code
// and atan for real; the listener transform is a translation of the voice's
// position, and the length, normalization and space gain are stubbed.
// dead: 0x000ECC02 clamps the distance ratio t = (max - d) / (max - min) into
// [0, 1], but it is only computed for min <= d <= max, where rounding is
// monotonic, so t is in [0, 1] or NaN; 0x000ECD5C subtracts 360 from degrees
// >= 360, but the angle lies in (-3pi/2, 3pi/2) (atan, then +-pi) or is
// +-pi/2, so at most 270 degrees (NaN converts to 0).
// PON_TEST: dead=0x000ECC02-0x000ECC04 dead=0x000ECD5C-0x000ECD5D
// PON_TEST: conv=thiscall args={0|1} ret=int seeds=256 use=voice use=front use=vec
// PON_TEST: execute=0x000E34C2,0x001FA81C,0x000F080D,0x000EC3A3,0x000EC3F0
// PON_TEST: stub=0x000EA7AB:{0|1|1|1|1|1} out=0x000EA7AB:0:0x40600100
// PON_TEST: stub=0x000E3BE5:{0|1|1|1|1|1} out=0x000E3BE5:0:{0x00000000|0x3F800000|0x41200000|0x4E6E6B28|0x38000000|0x40A00000}
// PON_TEST: stub=0x000E3C82:{0|1|1|1|1|1} stub=0x000EAB4F:{0|1|1|1|1|1} out=0x000EAB4F:1:{0x3F800000|0x3F000000}
// PON_TEST: poke=0x40600100:0x00297830 poke=0x40600104:0x3F800000 poke=0x40600118:0x3F800000
// PON_TEST: poke=0x4060012C:0x3F800000 poke=0x40600140:0x3F800000 poke=0x40600134:{0|0xC0A00000|0x40400000|0xBF800000}
// PON_TEST: poke=0x40600138:{0|0xBF800000} poke=0x4060013C:{0|0x41200000|0x41A00000|0xC1F00000}
PON_FUNC(0x000ECACC) BOOL CAudioManVoiceFront::commit3D(BOOL a1) {
    CAudioManPerformanceFront* performance = CAudioManPerformanceFront::getInstance();
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    if (performance->m_listenerDirty == 1 || (m_dirty & DIRTY_GAIN) == DIRTY_GAIN ||
        (m_dirty & DIRTY_POSITION) == DIRTY_POSITION || (m_dirty & DIRTY_DISTANCE) == DIRTY_DISTANCE) {
        CAudioManMatrix* transform = NULL;
        CAudioManVector relative;
        f32 spaceGain = 1.0f;
        f32 distance = 0.0f;
        CAudioManVector step;
        CAudioManVector sum;
        CAudioManVector velocity;
        if (!performance->getListenerTransform(&transform)) {
            RimTrace("CAudioManVoiceFront::commit3D():  Failed to retrieve Listener transform!\n");
            return FALSE;
        }
        transform->transformPoint(&m_position, &relative);
        if (!relative.getLength(&distance)) {
            RimTrace("CAudioManVoiceFront::commit3D():  Failed to determine distance between Voice and Listener!\n");
            return FALSE;
        }
        f32 attenuation;
        if (m_minDistance > distance) {
            attenuation = 1.0f;
        } else if (distance > m_maxDistance) {
            attenuation = AUDIOMAN_EPSILON;
        } else {
            f32 t = (m_maxDistance - distance) / (m_maxDistance - m_minDistance);
            if (0.0f > t)
                t = 0.0f;
            else if (t > 1.0f)
                t = 1.0f;
            attenuation = t * t * t * t;
        }
        f32 gain = m_gain * attenuation;
        if (AUDIOMAN_EPSILON > distance)
            relative.y += AUDIOMAN_EPSILON;
        if (!relative.normalize()) {
            RimTrace("CAudioManVoiceFront::commit3D():  Failed to normalize Listener's position!\n");
            return FALSE;
        }
        f32 angle;
        f32 absZ = relative.z >= 0.0f ? relative.z : 0.0f - relative.z;
        if (AUDIOMAN_EPSILON > absZ) {
            f32 absX = relative.x >= 0.0f ? relative.x : 0.0f - relative.x;
            if (AUDIOMAN_EPSILON > absX)
                angle = 0.0f;
            else if (0.0f > relative.x)
                angle = AUDIOMAN_HALF_PI;
            else
                angle = -AUDIOMAN_HALF_PI;
        } else {
            angle = (f32)-Crt_atan_001FA81C((double)relative.x / (double)relative.z);
            if (0.0f > relative.z) {
                if (0.0f > relative.x)
                    angle += AUDIOMAN_PI;
                else
                    angle -= AUDIOMAN_PI;
            }
        }
        f32 absAngle = angle < 0.0f ? 0.0f - angle : angle;
        if (AUDIOMAN_EPSILON > absAngle)
            angle = 0.0f;
        s32 degrees = VoiceFront_Ftol(NP3_RadToDeg(angle) + (x87)0.5f);
        if (degrees >= 0) {
            if (degrees >= 360)
                degrees -= 360;
        } else {
            degrees += 360;
        }
        if (!performance->getListenerSpaceGain(degrees, &spaceGain)) {
            RimTrace("CAudioManVoiceFront::commit3D():  Failed to retrieve Listener space gain factor!\n");
            return FALSE;
        }
        m_dirty |= DIRTY_GAIN;
        m_gain3D = gain * spaceGain;
        step = m_position - m_lastPosition;
        sum = step;
        CAudioManVector* steps = getSteps();
        for (u32 i = 5; i != 0; i--)
            sum = sum + steps[5 - i];
        sum.scale(1.0f / 6.0f, &sum);
        for (u32 i = 0; i < 4; i++)
            steps[i] = steps[i + 1];
        steps[4] = step;
        m_lastPosition = m_position;
        sum.scale(CAudioManFront::getInstance()->m_80, &velocity);
        velocity.scale(m_dopplerFactor, &velocity);
        courier->enqueuePacketBegin(AUDIOMAN_CMD_BANK, 12);
        courier->enqueuePacketDataU32(m_index);
        courier->enqueuePacketDataF32(velocity.x);
        courier->enqueuePacketDataF32(velocity.y);
        courier->enqueuePacketDataF32(velocity.z);
        courier->enqueuePacketEnd();
    }
    if ((m_dirty & DIRTY_POSITION) == DIRTY_POSITION) {
        courier->enqueuePacketBegin(AUDIOMAN_CMD_BANK, 10);
        courier->enqueuePacketDataU32(m_index);
        courier->enqueuePacketDataF32(m_position.x);
        courier->enqueuePacketDataF32(m_position.y);
        courier->enqueuePacketDataF32(m_position.z);
        courier->enqueuePacketEnd();
    }
    if ((m_dirty & DIRTY_DISTANCE) == DIRTY_DISTANCE) {
        courier->enqueuePacketBegin(AUDIOMAN_CMD_BANK, 11);
        courier->enqueuePacketDataU32(m_index);
        courier->enqueuePacketDataF32(m_minDistance);
        courier->enqueuePacketDataF32(m_maxDistance);
        courier->enqueuePacketEnd();
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1} ret=int seeds=128 use=voice use=front
// PON_TEST: stub=0x000E38D6:f{0|0.00868|0.02|-1|25|-79.995|-80.005|-100|nan|3e7}
PON_FUNC(0x000ECFE4) BOOL CAudioManVoiceFront::commitGain(BOOL a1) {
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    s32 value = VoiceFront_Millibels(m_type == TYPE_3D ? m_gain3D : m_gain);
    s32 millibels = AUDIOMAN_MIN_DB;
    if (value >= AUDIOMAN_MIN_DB) {
        millibels = value;
        if (value > 0)
            millibels = 0;
    }
    if (a1 == 0) {
        courier->enqueuePacketBegin(AUDIOMAN_CMD_BANK, 6);
        courier->enqueuePacketDataU32s(2, m_index, millibels);
        courier->enqueuePacketEnd();
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1} ret=int seeds=128 use=voice use=front stub=0x000E380C:f{0|0.5|-12|7.0049|nan|3e7}
PON_FUNC(0x000ED065) BOOL CAudioManVoiceFront::commitPitch(BOOL a1) {
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    s32 cents = VoiceFront_Ftol(NP3_ScalarToSemitones_000E380C(m_pitch) * (x87)100.0f + (x87)0.5f);
    if (a1 == 0) {
        courier->enqueuePacketBegin(AUDIOMAN_CMD_BANK, 7);
        courier->enqueuePacketDataU32s(2, m_index, cents);
        courier->enqueuePacketEnd();
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1} ret=int seeds=128 use=voice use=front stub=0x000E38D6:f{0|0.00868|-1|25|-100|nan|3e7}
PON_FUNC(0x000ED0C9) BOOL CAudioManVoiceFront::commitPan(BOOL a1) {
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    s32 left = VoiceFront_Millibels(m_panLeft);
    s32 right = VoiceFront_Millibels(m_panRight);
    u32 packed = (u32)(u16)right | (u32)(u16)left << 16;
    if (a1 == 0) {
        courier->enqueuePacketBegin(AUDIOMAN_CMD_BANK, 8);
        courier->enqueuePacketDataU32s(2, m_index, packed);
        courier->enqueuePacketEnd();
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1} ret=int seeds=128 use=voice use=front stub=0x000E38D6:f{0|0.00868|-1|25|-100|nan|3e7}
PON_FUNC(0x000ED156) BOOL CAudioManVoiceFront::commitReverbWetness(BOOL a1) {
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    s32 value = VoiceFront_Millibels(m_reverbWetness);
    if (a1 == 0) {
        courier->enqueuePacketBegin(AUDIOMAN_CMD_BANK, 9);
        courier->enqueuePacketDataU32s(2, m_index, value);
        courier->enqueuePacketEnd();
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1} ret=int seeds=128 use=voice use=front stub=0x000E38D6:f{0|0.00868|-1|25|-100|nan|3e7}
PON_FUNC(0x000ED1BD) BOOL CAudioManVoiceFront::commitChannelGains(BOOL a1) {
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    s32 g0 = VoiceFront_Millibels(m_channelGains[0]);
    s32 g1 = VoiceFront_Millibels(m_channelGains[1]);
    s32 g2 = VoiceFront_Millibels(m_channelGains[2]);
    s32 g3 = VoiceFront_Millibels(m_channelGains[3]);
    s32 g4 = VoiceFront_Millibels(m_channelGains[4]);
    s32 g5 = VoiceFront_Millibels(m_channelGains[5]);
    if (a1 == 0) {
        courier->enqueuePacketBegin(AUDIOMAN_CMD_BANK, 13);
        courier->enqueuePacketDataU32s(7, m_index, g0, g1, g2, g3, g4, g5);
        courier->enqueuePacketEnd();
    }
    return TRUE;
}

// 3D voices recompute their 3D settings on every fourth frame (staggered by
// handle) or at once after setup(); then the changed settings are sent.
// PON_TEST: conv=thiscall args={0|1} ret=int seeds=128 use=voice use=front
// PON_TEST: stub=0x000ECACC:{0|1|1|1} stub=0x000ECFE4:{0|1|1|1} stub=0x000ED065:{0|1|1|1}
// PON_TEST: stub=0x000ED0C9:{0|1|1|1} stub=0x000ED156:{0|1|1|1} stub=0x000ED1BD:{0|1|1|1}
PON_FUNC(0x000ED2E3) BOOL CAudioManVoiceFront::commit(BOOL a1) {
    CAudioManFront* front = CAudioManFront::getInstance();
    if (m_type == TYPE_3D) {
        BOOL due;
        if (m_flags & FLAG_FORCE_3D) {
            m_flags &= ~FLAG_FORCE_3D;
            due = TRUE;
        } else {
            due = ((front->m_frame ^ (u32)m_index) & 3) == 0;
        }
        if (due && !commit3D(a1)) {
            RimTrace("CAudioManVoiceFront::commit():  Failed to commit 3D settings!\n");
            return FALSE;
        }
    }
    if ((m_dirty & DIRTY_GAIN) == DIRTY_GAIN && !commitGain(a1)) {
        RimTrace("CAudioManVoiceFront::commit():  Failed to commit gain!\n");
        return FALSE;
    }
    if ((m_dirty & DIRTY_PITCH) == DIRTY_PITCH && !commitPitch(a1)) {
        RimTrace("CAudioManVoiceFront::commit():  Failed to commit pitch!\n");
        return FALSE;
    }
    if ((m_dirty & DIRTY_PAN) == DIRTY_PAN && !commitPan(a1)) {
        RimTrace("CAudioManVoiceFront::commit():  Failed to commit pan!\n");
        return FALSE;
    }
    if ((m_dirty & DIRTY_REVERB) == DIRTY_REVERB && !commitReverbWetness(a1)) {
        RimTrace("CAudioManVoiceFront::commit():  Failed to commit reverb wetness!\n");
        return FALSE;
    }
    if ((m_dirty & DIRTY_CHANNEL_GAINS) == DIRTY_CHANNEL_GAINS && !commitChannelGains(a1)) {
        RimTrace("CAudioManVoiceFront::commit():  Failed to commit channel gains!\n");
        return FALSE;
    }
    m_dirty = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1} ret=int use=voice stub=0x000ED2E3:{0|1|1}
PON_FUNC(0x000ED3D4) BOOL CAudioManVoiceFront::update(BOOL a1) {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    if (!commit(a1)) {
        RimTrace("CAudioManVoiceFront::update():  Failed to commit Voice!\n");
        return FALSE;
    }
    return TRUE;
}
