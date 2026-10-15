// ReverbMan.cpp - CReverbMan, NoisePilot3's reverb manager (see ReverbMan.h),
// 0x000D8513-0x000D8EB3.
//
// Bounds (no strings): the CReverbMan vftable (0x00292298) follows
// CNP3Slider's (0x00292290) and precedes CSingleton<CAudioManBack>'s
// (0x002922A0). The code runs from the constructor (0x000D8513, after the
// slider's scalar deleting destructor) to getInstance (0x000D8EA9); the audio
// manager back end's file starts with CSingleton<CAudioManBack>() at
// 0x000D8EB4. File name after the class (a hypothesis).
#include "NoisePilot3/unknown/ReverbMan.h"

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/ChainImpl.h"
#include "NoisePilot3/unknown/Singleton.h"

// ---- other translation units -------------------------------------------------------------
PON_REF(0x0030ACC0, &CReverbMan::s_instance);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);
u32 AlignUpU32(u32 value, u32 align);
PON_REF(0x00170432, &AlignUpU32);

// The engine (only its instance pointer is read).
class CNP3;
PON_REF(0x002EA6D8, &CSingleton<CNP3>::s_instance);

// The audio manager's front end (its own files; create() is in NP3.cpp's range).
// Its reverb calls forward to the performance object; names descriptive.
class CAudioManFront;
PON_REF(0x0030ACA8, &CSingleton<CAudioManFront>::s_instance);
BOOL __thiscall NP3Front_EnableReverb_000E9F80(CAudioManFront* self);
PON_REF(0x000E9F80, &NP3Front_EnableReverb_000E9F80);
BOOL __thiscall NP3Front_DisableReverb_000E9F99(CAudioManFront* self);
PON_REF(0x000E9F99, &NP3Front_DisableReverb_000E9F99);
BOOL __thiscall NP3Front_SetReverbType_000E9FB2(CAudioManFront* self, s32 type);
PON_REF(0x000E9FB2, &NP3Front_SetReverbType_000E9FB2);
BOOL __thiscall NP3Front_SetReverbLevel_000E9FCD(CAudioManFront* self, f32 level);
PON_REF(0x000E9FCD, &NP3Front_SetReverbLevel_000E9FCD);

// The constructor / destructor by address (the array form of NP3New passes them).
extern "C" void CReverbMan_Ctor_000D8513();
PON_REF(0x000D8513, &CReverbMan_Ctor_000D8513);
extern "C" void CReverbMan_Dtor_000D8CB6();
PON_REF(0x000D8CB6, &CReverbMan_Dtor_000D8CB6);

static inline CAudioManFront* np3Front() {
    return CSingleton<CAudioManFront>::getInstance();
}

// The reverb level sent to the audio manager: wetness times the level fader
// (the level is read first and rounded to float).
static inline f32 reverbLevel(CReverbMan* self) {
    f32 level = (f32)self->m_level.getValue();
    return (f32)(self->m_wetness.getValue() * level);
}

// A type change may start once the level has faded out (no fade under way
// and below 0.001).
static inline BOOL levelIsDown(CReverbMan* self) {
    return !self->m_level.getIsFading() && 0.001f > self->m_level.getValue();
}

// "reverb": a set-up manager at `this` (slots at 0x4F000110, sliders at
// 0x4F000194 / 0x4F0001B4) and the front end at 0x40800100.
// PON_FIXTURE reverb: poke=0x0030ACA8:0x40800100 poke=0x4F000104:{0|1|1|1|1|1}
// PON_FIXTURE reverb: poke=0x4F000110:{0|1} poke=0x4F000114:{0|3|-1} poke=0x4F000118:{0|0x3F000000|0x7FC00000}
// PON_FIXTURE reverb: poke=0x4F00011C:{15|0|30} poke=0x4F000120:{0|1} poke=0x4F000124:{3|0|5}
// PON_FIXTURE reverb: poke=0x4F000128:{0x3F000000|0x3E800000} poke=0x4F00012C:{0|20}
// PON_FIXTURE reverb: poke=0x4F000150:{0|1} poke=0x4F000154:{3|0} poke=0x4F000158:{0x3F800000|0}

// ==== construction ===================================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000D8513) CReverbMan::CReverbMan() {
    m_isSetup = 0;
    m_state = STATE_DISABLED;
    m_enableCount = 0;
    for (s32 i = 0; i < NP3_REVERB_SLOTS; i++) {
        m_slots[i].m_type = -1;
        m_slots[i].m_free = 1;
        m_slots[i].m_wetness = 0.0f;
        m_slots[i].m_time = 15;
    }
    m_current = -1;
}

// PON_TEST: ret=int poke=0x0030ACC0:{0|0x40500100} poke=0x40500100:0x00292298
// PON_TEST: stub=0x000D8E34:{0x40500100}
PON_FUNC(0x000D8594) BOOL CReverbMan::destroy() {
    if (s_instance) {
        delete s_instance;
        s_instance = NULL;
    }
    return TRUE;
}

// ==== the reverb ====================================================================================

// Advances the fades of the slot driving the reverb and sends the level; when
// the level has faded out the new type goes out and the level fades back in.
// PON_TEST: conv=thiscall ret=int seeds=256 use=reverb poke=0x4F000190:{-1|0|1|1}
// PON_TEST: poke=0x4F0001AC:{0|0x40000000} poke=0x4F0001B0:{0x40A00000|0} poke=0x4F0001CC:{0|0x41200000}
// PON_TEST: poke=0x4F0001D0:{0x41200000|0|0x41700000}
// PON_TEST: stub=0x000D82B6:f{0.5|0.0005|1|0.33333333333333331|0.000999|0.0010000000474974513|0.77777777777777779|0.002}
PON_FUNC(0x000D85AF) BOOL CReverbMan::update() {
    if (!m_isSetup)
        return FALSE;
    if (m_current != -1) {
        SReverbManSlot* slot = &m_slots[m_current];
        if (m_wetness.getIsFading() || m_level.getIsFading()) {
            m_wetness.update(1.0f);
            m_level.update(1.0f);
            f32 level = reverbLevel(this);
            if (levelIsDown(this)) {
                NP3Front_SetReverbType_000E9FB2(np3Front(), slot->m_type);
                NP3Front_SetReverbLevel_000E9FCD(np3Front(), level);
                m_level.start((f32)m_level.getValue(), 1.0f, m_level.m_duration, CNP3Slider::MODE_FOURTH);
            } else {
                NP3Front_SetReverbLevel_000E9FCD(np3Front(), level);
            }
        }
    }
    return TRUE;
}

// Starts slot `priority` (type 0..6, wetness clamped to [0, 1], fade time).
// While enabled, a slot at or above the current one takes over: the same type
// only fades the wetness; another type fades the level out and back in (at
// once with no time, else the type follows when the level is down, in update()).
// (dead: the unsigned fix-up `fadd 2^32` after converting AlignUpU32(time, 2)
// >> 1 cannot run: the shift leaves the sign bit clear, so `jge` always skips it.)
// PON_TEST: dead=0x000D891B-0x000D8920
// PON_TEST: conv=thiscall args={0|1|3|-1|-2},{0|3|6|7|-1},{0x3F000000|0xBF800000|0x40000000|0x7FC00000|0x3E800000},{0|30|-30|15}
// PON_TEST: ret=int seeds=1024 use=reverb poke=0x4F000108:{1|1|1|0|2} poke=0x4F000190:{-1|0|1|3|0}
// PON_TEST: poke=0x4F0001CC:{0|0x41200000} poke=0x4F0001D0:{0x41200000|0|0x41700000}
// PON_TEST: stub=0x000D82B6:f{0.5|0.0005|1|0.33333333333333331|0.000999|0.0010000000474974513|0.77777777777777779|0.002} stub=0x00170432:{32|16|0}
PON_FUNC(0x000D86CF) BOOL CReverbMan::start(s32 priority, s32 type, f32 wetness, s32 time) {
    if (!m_isSetup)
        return FALSE;
    if (priority == -1 || type == -1 || type < 0 || type > 6)
        return FALSE;
    if (0.0f > wetness)
        wetness = 0.0f;
    else if (wetness > 1.0f)
        wetness = 1.0f;
    SReverbManSlot* slot = &m_slots[priority];
    if (m_state == STATE_ENABLED && priority >= m_current) {
        s32 current = m_current;
        if (current != -1 && m_slots[current].m_type == type) {
            if (wetness != m_slots[current].m_wetness) {
                m_wetness.start((f32)m_wetness.getValue(), wetness, (f32)(u32)time, CNP3Slider::MODE_FOURTH);
                f32 level = reverbLevel(this);
                NP3Front_SetReverbLevel_000E9FCD(np3Front(), level);
            }
        } else if (time == 0) {
            m_level.start((f32)m_level.getValue(), 1.0f, 0.0f, CNP3Slider::MODE_FOURTH);
            m_wetness.start((f32)m_wetness.getValue(), wetness, 0.0f, CNP3Slider::MODE_FOURTH);
            f32 level = reverbLevel(this);
            NP3Front_SetReverbType_000E9FB2(np3Front(), type);
            NP3Front_SetReverbLevel_000E9FCD(np3Front(), level);
        } else {
            f32 fadeTime = (f32)(u32)time;
            m_wetness.start((f32)m_wetness.getValue(), wetness, fadeTime, CNP3Slider::MODE_FOURTH);
            if (levelIsDown(this)) {
                m_level.start((f32)m_level.getValue(), 1.0f, fadeTime, CNP3Slider::MODE_FOURTH);
                f32 level = reverbLevel(this);
                NP3Front_SetReverbType_000E9FB2(np3Front(), type);
                NP3Front_SetReverbLevel_000E9FCD(np3Front(), level);
            } else {
                m_level.start((f32)m_level.getValue(), 0.0f, (f32)(u32)(AlignUpU32(time, 2) >> 1),
                              CNP3Slider::MODE_FOURTH);
                f32 level = reverbLevel(this);
                NP3Front_SetReverbLevel_000E9FCD(np3Front(), level);
            }
        }
        m_current = priority;
    }
    slot->m_free = 0;
    slot->m_type = type;
    slot->m_time = time;
    slot->m_wetness = wetness;
    return TRUE;
}

// Stops slot `priority`. When it drove the reverb, the highest started slot
// below it takes over; with none, slot 0 becomes a dry reverb (type 0,
// wetness 0, faded over 15; a type change fades the level out over 8 first).
// PON_TEST: conv=thiscall args={0|1|3|-1} ret=int seeds=1024 use=reverb poke=0x4F000108:{1|1|0|1}
// PON_TEST: poke=0x4F000190:{1|3|0|-1|1} stub=0x000D86CF:{0|0|0|1} out=0x000D86CF:ecx@0x90:{-1|0|0|2}
// PON_TEST: poke=0x4F000130:{0|1} poke=0x4F000140:{1|0} poke=0x4F0001CC:{0|0x41200000} poke=0x4F0001D0:{0x41200000|0}
// PON_TEST: stub=0x000D82B6:f{0.5|0.0005|1|0.33333333333333331|0.000999|0.0010000000474974513|0.77777777777777779|0.002}
PON_FUNC(0x000D899E) BOOL CReverbMan::stop(s32 priority) {
    if (!m_isSetup || priority == -1)
        return FALSE;
    SReverbManSlot* slot = &m_slots[priority];
    if (priority == m_current) {
        m_current = -1;
        for (s32 i = priority - 1; i >= 0; i--) {
            SReverbManSlot* below = &m_slots[i];
            if (below->m_free == 0 && start(i, below->m_type, below->m_wetness, below->m_time) == TRUE) {
                slot->m_free = 1;
                return TRUE;
            }
        }
        if (m_isSetup) {
            if (m_state == STATE_ENABLED && m_current <= 0) {
                s32 current = m_current;
                s32 type = 0;
                f32 wetness = 0.0f;
                if (current != -1) {
                    type = m_slots[current].m_type;
                    wetness = m_slots[current].m_wetness;
                }
                if (current != -1 && type == 0) {
                    if (wetness != 0.0f) {
                        m_wetness.start((f32)m_wetness.getValue(), 0.0f, 15.0f, CNP3Slider::MODE_FOURTH);
                        f32 level = reverbLevel(this);
                        NP3Front_SetReverbLevel_000E9FCD(np3Front(), level);
                    }
                } else {
                    m_wetness.start((f32)m_wetness.getValue(), 0.0f, 15.0f, CNP3Slider::MODE_FOURTH);
                    if (levelIsDown(this)) {
                        m_level.start((f32)m_level.getValue(), 1.0f, 15.0f, CNP3Slider::MODE_FOURTH);
                        f32 level = reverbLevel(this);
                        NP3Front_SetReverbType_000E9FB2(np3Front(), 0);
                        NP3Front_SetReverbLevel_000E9FCD(np3Front(), level);
                    } else {
                        m_level.start((f32)m_level.getValue(), 0.0f, 8.0f, CNP3Slider::MODE_FOURTH);
                        f32 level = reverbLevel(this);
                        NP3Front_SetReverbLevel_000E9FCD(np3Front(), level);
                    }
                }
                m_current = 0;
            }
            m_slots[0].m_type = 0;
            m_slots[0].m_free = 0;
            m_slots[0].m_wetness = 0.0f;
            m_slots[0].m_time = 15;
        }
    }
    slot->m_free = 1;
    return TRUE;
}

// Enables / disables the reverb (counted; `reset` restarts the count). The
// first enable turns the audio manager's reverb on and restarts the current
// slot; the last disable turns it off.
// PON_TEST: conv=thiscall args={0|1|1|2},{0|1|0} ret=int seeds=256 use=reverb poke=0x4F000108:{0|1|2|1}
// PON_TEST: poke=0x4F00010C:{0|1|2|-1} poke=0x4F000190:{-1|1|0}
PON_FUNC(0x000D8BD5) BOOL CReverbMan::setIsEnabled(BOOL enabled, BOOL reset) {
    if (!m_isSetup || m_state == STATE_LOCKED)
        return FALSE;
    if (enabled == TRUE) {
        if (reset == TRUE)
            m_enableCount = 0;
        if (m_enableCount != -1)
            m_enableCount++;
        if (m_enableCount == 1) {
            NP3Front_EnableReverb_000E9F80(np3Front());
            m_state = STATE_ENABLED;
            if (m_current != -1) {
                s32 current = m_current;
                m_current = -1;
                SReverbManSlot* slot = &m_slots[current];
                start(current, slot->m_type, slot->m_wetness, slot->m_time);
            }
        }
    } else {
        if (reset == TRUE)
            m_enableCount = 1;
        if (m_enableCount != 0)
            m_enableCount--;
        if (m_enableCount == 0) {
            NP3Front_DisableReverb_000E9F99(np3Front());
            m_state = STATE_DISABLED;
        }
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000D8C87) BOOL CReverbMan::shutdown() {
    setIsEnabled(TRUE, TRUE);
    m_wetness.shutdown();
    m_level.shutdown();
    m_state = STATE_DISABLED;
    m_isSetup = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000D8CB6) CReverbMan::~CReverbMan() {
    shutdown();
}

// Needs the engine (CNP3) to exist.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0|1|2} poke=0x002EA6D8:{0|0x40500100|0x40500100}
PON_FUNC(0x000D8D0F) BOOL CReverbMan::setup() {
    if (m_isSetup == 1)
        return TRUE;
    if (!CSingleton<CNP3>::s_instance)
        return FALSE;
    m_wetness.setup(0.0f, CNP3Slider::MODE_FOURTH);
    m_level.setup(0.0f, CNP3Slider::MODE_FOURTH);
    m_state = STATE_DISABLED;
    m_enableCount = 0;
    for (s32 i = 0; i < NP3_REVERB_SLOTS; i++) {
        m_slots[i].m_type = -1;
        m_slots[i].m_free = 1;
        m_slots[i].m_wetness = 0.0f;
        m_slots[i].m_time = 15;
    }
    m_current = -1;
    m_isSetup = 1;
    return TRUE;
}

// ==== allocation ====================================================================================

// `p = count ? new CReverbMan[count] : new CReverbMan` (see ChainImpl.h).
// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x000D8D86) void NP3New<CReverbMan>(CReverbMan*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CReverbMan_Ctor_000D8513, (void*)&CReverbMan_Dtor_000D8CB6);
}

// vftable slot 0.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
PON_FUNC(0x000D8E34) void* CReverbMan::vectorDeletingDestructor(u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)this - 1;
        eh_vector_destructor_iterator_001F92F8(this, sizeof(*this), *cookie, (void*)&CReverbMan_Dtor_000D8CB6);
        if (flags & 1)
            CReverbMan::operator delete[](cookie);
        return cookie;
    }
    this->CReverbMan::~CReverbMan();
    if (flags & 1)
        CReverbMan::operator delete(this);
    return this;
}

// PON_TEST: ret=int poke=0x0030ACC0:{0|0x40500100} stub=0x000D8D86:{0} out=0x000D8D86:0:{0|0x40600100}
PON_FUNC(0x000D8E82) BOOL CReverbMan::create() {
    if (!s_instance) {
        NP3New(s_instance, 0);
        if (!s_instance)
            return FALSE;
    }
    return TRUE;
}

// PON_TEST: ret=ptr poke=0x0030ACC0:{0|0x40500100}
PON_FUNC(0x000D8EA9) CReverbMan* CReverbMan::getInstance() {
    create();
    return s_instance;
}
