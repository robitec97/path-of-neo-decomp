// NP3Instance.cpp - CNP3Instance, the base of NoisePilot3's playing sounds
// (see NP3Instance.h), 0x000D1B61-0x000D223B. One translation unit by its
// .rdata: the constant 1e9 (0x0028E7FC, the default maximum distance), the
// CNP3Instance vftable (0x0028E804) and its two messages, between
// NP3Group.cpp's messages and NP3MiscMan.cpp's vftables. File name after the
// class (a hypothesis).
#include "NoisePilot3/unknown/NP3Instance.h"

#include "unknown/RimTrace.h"

// ---- other translation units -------------------------------------------------------------
// CAudioManVector's constructor / destructor: config/symbols.d/NP3.tsv. The
// origin vector (.data 0x002D551C, its vptr set by a dynamic initializer).
extern CAudioManVector g_np3Origin_002D551C;
PON_REF(0x002D551C, &g_np3Origin_002D551C);

// Clamp limits (.rdata constants of other units, here as literals).
#define NP3_MIN_GAIN 0.0001f
#define NP3_MAX_DISTANCE 1e9f

// The position is assigned through its vptr (MSVC did not devirtualize the
// member's operator=): the pointer keeps clang from resolving it statically.
static inline CAudioManVector* np3Position(CNP3Instance* self) {
    return &self->m_position;
}

// The defaults every reset writes (inlined by MSVC in each of them).
static inline __attribute__((always_inline)) void np3InstanceDefaults(CNP3Instance* self) {
    self->m_maxDistance = NP3_MAX_DISTANCE;
    self->m_distanceMultiplier = 1.0f;
    self->m_minDistance = 1.0f;
    self->m_dopplerFactor = 0.0f;
    for (s32 i = 0; i < 6; i++)
        self->m_channelGains[i] = 1.0f;
}

// "instance": a set-up instance at `this` (flags {0|1|...}) whose position
// carries the real CAudioManVector vftable.
// PON_FIXTURE instance: poke=0x4F000104:{0|1|3|0x100} poke=0x4F00011C:0x0028A95C

// The position's operator= is called through the vptr its (stubbed) constructor
// would store: the real CAudioManVector vftable, so the call pops its argument.
// PON_TEST: conv=thiscall ret=ptr poke=0x4F00011C:0x0028A95C
PON_FUNC(0x000D1B61) CNP3Instance::CNP3Instance() {
    m_index = -1;
    m_soundId = 0xFFFF;
    m_gain = 1.0f;
    m_pitch = 1.0f;
    m_flags = 0;
    m_callback = NULL;
    m_user1 = 0;
    m_user2 = 0;
    m_pauseCount = 0;
    m_reverbWetness = 0.0f;
    *np3Position(this) = g_np3Origin_002D551C;
    m_maxDistance = NP3_MAX_DISTANCE;
    m_distanceMultiplier = 1.0f;
    m_minDistance = 1.0f;
    m_dopplerFactor = 0.0f;
    for (s32 i = 0; i < 6; i++)
        m_channelGains[i] = 1.0f;
}

// vftable slot 1: shuts this instance down and, when the other one is set up,
// sets it up the same way and copies its state.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr use=instance poke=0x40000100:0x0028E804
// PON_TEST: poke=0x40000104:{0|1|3} poke=0x4000010C:{0x22|0x10022} poke=0x4F000100:0x0028E804
// PON_TEST: stub=0x000D1D9B:{1} stub=0x000D1CE6:{0|1|1}
PON_FUNC(0x000D1C28) CNP3Instance& CNP3Instance::operator=(const CNP3Instance& other) {
    if (this != &other) {
        shutdown();
        if ((u8)(other.m_flags & 1) == 1) {
            if (setup(other.m_index, other.m_soundId, other.m_callback, other.m_user1, other.m_user2) == TRUE) {
                m_flags = other.m_flags;
                m_pauseCount = other.m_pauseCount;
                m_gain = other.m_gain;
                m_pitch = other.m_pitch;
                m_reverbWetness = other.m_reverbWetness;
                *np3Position(this) = other.m_position;
                m_distanceMultiplier = other.m_distanceMultiplier;
                m_minDistance = other.m_minDistance;
                m_maxDistance = other.m_maxDistance;
                m_dopplerFactor = other.m_dopplerFactor;
                for (s32 i = 0; i < 6; i++)
                    m_channelGains[i] = other.m_channelGains[i];
            } else {
                RimTrace("CNP3Instance::operator=():  Failed to setup this instance!\n");
            }
        }
    }
    return *this;
}

// vftable slot 3.
// PON_TEST: conv=thiscall args=int,{0x22|0x10022},ptr,int,int ret=int use=instance
PON_FUNC(0x000D1CE6) BOOL CNP3Instance::setup(s32 index, u16 soundId, NP3InstanceCallback callback, u32 user1, u32 user2) {
    if ((u8)(m_flags & 1) == 1)
        return TRUE;
    m_flags = 0;
    m_pauseCount = 0;
    m_index = index;
    m_soundId = soundId;
    m_callback = callback;
    m_user1 = user1;
    m_user2 = user2;
    m_gain = 1.0f;
    m_pitch = 1.0f;
    m_reverbWetness = 0.0f;
    *np3Position(this) = g_np3Origin_002D551C;
    m_flags |= 1;
    np3InstanceDefaults(this);
    return TRUE;
}

// vftable slot 4 (also called directly by the destructor).
// PON_TEST: conv=thiscall ret=int use=instance
PON_FUNC(0x000D1D9B) BOOL CNP3Instance::shutdown() {
    m_index = -1;
    m_soundId = 0xFFFF;
    m_pauseCount = 0;
    m_gain = 1.0f;
    m_pitch = 1.0f;
    m_reverbWetness = 0.0f;
    *np3Position(this) = g_np3Origin_002D551C;
    m_flags &= ~1;
    np3InstanceDefaults(this);
    return TRUE;
}

// vftable slot 5: pauses nest.
// PON_TEST: conv=thiscall ret=int use=instance poke=0x4F00010E:{0|1|0xFFFF}
PON_FUNC(0x000D1E22) BOOL CNP3Instance::pause() {
    if (!(m_flags & 1))
        return FALSE;
    m_pauseCount++;
    return TRUE;
}

// vftable slot 6.
// PON_TEST: conv=thiscall args={0|1|2} ret=int use=instance poke=0x4F00010E:{0|1|5}
PON_FUNC(0x000D1E32) BOOL CNP3Instance::resume(BOOL all) {
    if (!(m_flags & 1))
        return FALSE;
    if (all == TRUE)
        m_pauseCount = 0;
    else
        m_pauseCount--;
    return TRUE;
}

// vftable slot 7.
// PON_TEST: conv=thiscall args=ptr,int,int ret=int use=instance
PON_FUNC(0x000D1E52) BOOL CNP3Instance::setCallback(NP3InstanceCallback callback, u32 user1, u32 user2) {
    if (!(m_flags & 1))
        return FALSE;
    m_callback = callback;
    m_user1 = user1;
    m_user2 = user2;
    return TRUE;
}

// vftable slot 9.
// PON_TEST: conv=thiscall args=ptr ret=int use=instance
PON_FUNC(0x000D1E76) BOOL CNP3Instance::getGain(f32* out) {
    if (!(m_flags & 1))
        return FALSE;
    *out = m_gain;
    return TRUE;
}

// vftable slot 11.
// PON_TEST: conv=thiscall args=ptr ret=int use=instance
PON_FUNC(0x000D1E8E) BOOL CNP3Instance::getPitch(f32* out) {
    if (!(m_flags & 1))
        return FALSE;
    *out = m_pitch;
    return TRUE;
}

// vftable slot 13.
// PON_TEST: conv=thiscall args=ptr ret=int use=instance
PON_FUNC(0x000D1EA6) BOOL CNP3Instance::getReverbWetness(f32* out) {
    if (!(m_flags & 1))
        return FALSE;
    *out = m_reverbWetness;
    return TRUE;
}

// vftable slot 14.
// PON_TEST: conv=thiscall args=ptr ret=int use=instance
PON_FUNC(0x000D1EBE) BOOL CNP3Instance::setPosition(const CAudioManVector* position) {
    if (!(m_flags & 1))
        return FALSE;
    *np3Position(this) = *position;
    return TRUE;
}

// vftable slot 15 (assigned through the target's vptr).
// PON_TEST: conv=thiscall args=0x40000100 ret=int use=instance poke=0x40000100:0x0028A95C
PON_FUNC(0x000D1EDD) BOOL CNP3Instance::getPosition(CAudioManVector* out) {
    if (!(m_flags & 1))
        return FALSE;
    *out = m_position;
    return TRUE;
}

// vftable slot 18.
// PON_TEST: conv=thiscall args=ptr,ptr ret=int use=instance
PON_FUNC(0x000D1EFF) BOOL CNP3Instance::getMinMaxDistance(f32* minDistance, f32* maxDistance) {
    if (!(m_flags & 1))
        return FALSE;
    *minDistance = m_minDistance;
    *maxDistance = m_maxDistance;
    return TRUE;
}

// vftable slot 20.
// PON_TEST: conv=thiscall args=ptr ret=int use=instance
PON_FUNC(0x000D1F20) BOOL CNP3Instance::getDopplerFactor(f32* out) {
    if (!(m_flags & 1))
        return FALSE;
    *out = m_dopplerFactor;
    return TRUE;
}

// vftable slot 22.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,ptr,ptr ret=int use=instance
PON_FUNC(0x000D1F38) BOOL CNP3Instance::getChannelGains(f32* g0, f32* g1, f32* g2, f32* g3, f32* g4, f32* g5) {
    if (!(m_flags & 1))
        return FALSE;
    *g0 = m_channelGains[0];
    *g1 = m_channelGains[1];
    *g2 = m_channelGains[2];
    *g3 = m_channelGains[3];
    *g4 = m_channelGains[4];
    *g5 = m_channelGains[5];
    return TRUE;
}

// vftable slot 23: reports an event to the callback (event, type, index, user words).
// PON_TEST: conv=thiscall args=int ret=int poke=0x4F000154:{0|0x40000100} poke=0x4F000100:0x00290C2C
PON_FUNC(0x000D1F7B) BOOL CNP3Instance::notify(s32 event) {
    if (m_callback)
        m_callback(event, getType(), m_index, m_user1, m_user2);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void stub=0x000D1D9B:{1}
PON_FUNC(0x000D1FA4) CNP3Instance::~CNP3Instance() {
    shutdown();
}

// vftable slot 8: clamped to [1e-4, 1].
// PON_TEST: conv=thiscall ret=int seeds=128 use=instance
// PON_TEST: args={0|0x3F800000|0x3F800001|0xBF800000|0x38D1B717|0x38D1B716|0x7FC00000|0x3F000000}
PON_FUNC(0x000D1FEB) BOOL CNP3Instance::setGain(f32 gain) {
    if (!(m_flags & 1))
        return FALSE;
    f32 g = gain;
    if (NP3_MIN_GAIN > g)
        g = NP3_MIN_GAIN;
    else if (g > 1.0f)
        g = 1.0f;
    m_gain = g;
    return TRUE;
}

// vftable slot 10: clamped to [0.25, 4].
// PON_TEST: conv=thiscall ret=int seeds=128 use=instance
// PON_TEST: args={0|0x3E800000|0x3E7FFFFF|0x40800000|0x40800001|0x7FC00000|0x3F000000}
PON_FUNC(0x000D2022) BOOL CNP3Instance::setPitch(f32 pitch) {
    if (!(m_flags & 1))
        return FALSE;
    f32 p = pitch;
    if (0.25f > p)
        p = 0.25f;
    else if (p > 4.0f)
        p = 4.0f;
    m_pitch = p;
    return TRUE;
}

// vftable slot 12 ("setReverbWetness", see NP3Instance.h): clamped to [0, 1].
// PON_TEST: conv=thiscall ret=int seeds=128 use=instance
// PON_TEST: args={0|0x80000000|0xBF800000|0x3F800000|0x3F800001|0x7FC00000|0x3F000000}
PON_FUNC(0x000D2059) BOOL CNP3Instance::setReverbWetness(f32 wetness) {
    if (!(m_flags & 1))
        return FALSE;
    f32 p = wetness;
    if (0.0f > p)
        p = 0.0f;
    else if (p > 1.0f)
        p = 1.0f;
    m_reverbWetness = p;
    return TRUE;
}

// vftable slot 16: clamped to [0.1, 10].
// PON_TEST: conv=thiscall ret=int seeds=128 use=instance
// PON_TEST: args={0|0x3DCCCCCD|0x3DCCCCCC|0x41200000|0x41200001|0x7FC00000|0x3F000000}
PON_FUNC(0x000D208B) BOOL CNP3Instance::setMinMaxDistanceMultiplier(f32 multiplier) {
    if (!(m_flags & 1))
        return FALSE;
    f32 m = multiplier;
    if (0.1f > m)
        m = 0.1f;
    else if (m > 10.0f)
        m = 10.0f;
    m_distanceMultiplier = m;
    return TRUE;
}

// vftable slot 17. The minimum ends up as given (it is raised to 0.01 and then
// lowered to the given value again); the maximum is capped at 1e9.
// PON_TEST: conv=thiscall ret=int seeds=256 use=instance
// PON_TEST: args={0|0x3C23D70A|0x3C23D709|0x3F800000|0x4E6E6B28|0x7FC00000},{0|0x3F800000|0x4E6E6B28|0x4E6E6B29|0x7FC00000}
PON_FUNC(0x000D20C2) BOOL CNP3Instance::setMinMaxDistance(f32 minDistance, f32 maxDistance) {
    if (!(m_flags & 1))
        return FALSE;
    if (minDistance > maxDistance) {
        RimTrace("CNP3Instance::setMinMaxDistance():  Min distance is greater than max distance!\n");
        return FALSE;
    }
    f32 m = 0.01f > minDistance ? 0.01f : minDistance;
    if (m > minDistance)
        m = minDistance;
    m_minDistance = m;
    m_maxDistance = maxDistance > NP3_MAX_DISTANCE ? NP3_MAX_DISTANCE : maxDistance;
    return TRUE;
}

// vftable slot 19 ("setDopplerFactor", see NP3Instance.h): clamped to [0, 10].
// PON_TEST: conv=thiscall ret=int seeds=128 use=instance
// PON_TEST: args={0|0x80000000|0xBF800000|0x41200000|0x41200001|0x7FC00000|0x3F000000}
PON_FUNC(0x000D2122) BOOL CNP3Instance::setDopplerFactor(f32 factor) {
    if (!(m_flags & 1))
        return FALSE;
    f32 m = factor;
    if (0.0f > m)
        m = 0.0f;
    else if (m > 10.0f)
        m = 10.0f;
    m_dopplerFactor = m;
    return TRUE;
}

// vftable slot 21: each clamped to [1e-4, 1].
// PON_TEST: conv=thiscall ret=int seeds=256 use=instance
// PON_TEST: args={0|0x3F800001|0x38D1B717|0x7FC00000|0x3F000000},{0|0x3F800001|0x7FC00000|0x3F000000},{0|0x3F800001|0x3F000000},{0|0x3F800001|0x3F000000|0x7FC00000},{0|0x3F800001|0x3F000000|0x7FC00000},{0|0x3F800001|0x38D1B716|0x7FC00000|0x3F800000}
PON_FUNC(0x000D2154) BOOL CNP3Instance::setChannelGains(f32 g0, f32 g1, f32 g2, f32 g3, f32 g4, f32 g5) {
    if (!(m_flags & 1))
        return FALSE;
    f32 g[6] = {g0, g1, g2, g3, g4, g5};
    for (s32 i = 0; i < 6; i++) {
        f32 v = g[i];
        if (NP3_MIN_GAIN > v)
            v = NP3_MIN_GAIN;
        else if (v > 1.0f)
            v = 1.0f;
        m_channelGains[i] = v;
    }
    return TRUE;
}

// Slot 0: the compiler's scalar deleting destructor (written out: clang emits
// a trap for an abstract class's own).
// PON_TEST: conv=thiscall args={0|1} ret=ptr stub=0x000D1D9B:{1}
PON_FUNC(0x000D2220) void* CNP3Instance::scalarDeletingDestructor(u32 flags) {
    this->CNP3Instance::~CNP3Instance();
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}
