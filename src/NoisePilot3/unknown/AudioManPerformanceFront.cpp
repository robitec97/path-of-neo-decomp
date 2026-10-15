// AudioManPerformanceFront.cpp - CAudioManPlayStateThief,
// CSingleton<CAudioManPerformanceFront> and CAudioManPerformanceFront
// (0x000EA6D9-0x000EB7AA, between CAudioManFront's file and
// CAudioManPlayStateFront's); the file starts with the out-of-line copy of
// CAudioManPlayStateFront::getIsPlaying(). See AudioManPerformanceFront.h.
// Performance commands sent to the back end (type 2): 7 deactivate reverb, 8
// activate reverb, 9 reverb type, 10 reverb wetness (the back end's messages),
// 11 listener, 12 headphones.
#include "NoisePilot3/unknown/AudioManPerformanceFront.h"

#include "NoisePilot3/unknown/AudioManBankFront.h"
#include "NoisePilot3/unknown/AudioManFront.h"
#include "unknown/RimTrace.h"

// ---- other translation units -------------------------------------------------------------
PON_REF(0x000CB5B9, &CSingleton<CAudioManFront>::create);
PON_REF(0x0030ACA8, &CSingleton<CAudioManFront>::s_instance);
PON_REF(0x000E9AC8, &CSingleton<CAudioManBankFront>::create);
PON_REF(0x0030ACE0, &CSingleton<CAudioManBankFront>::s_instance);
PON_REF(0x0030ACDC, &CSingleton<CAudioManPerformanceFront>::s_instance);
PON_REF(0x000E40F8, &CAudioManBankFront::getWave);
PON_REF(0x000E412E, &CAudioManBankFront::getIsWaveLoaded);
PON_REF(0x000E45E2, &CAudioManBankFront::getVoice);
PON_REF(0x000E7D22, &CAudioManBankFront::unloadAgedWaves);
// The lists' members (AudioManBankFront.cpp, or folded with other instances';
// the constructors and the virtual members are in config/symbols.d/AudioManBankFront.tsv).
PON_REF(0x000E716F, &CChain<CAudioManPlayStateFront>::getNext);
PON_REF(0x000E8130, &CChain<CAudioManPlayStateFront>::setup);
PON_REF(0x000E6359, &CChain<CAudioManPlayStateFront>::shutdown);
PON_REF(0x000E789F, &CChain<CAudioManPlayStateThief>::getNext);
PON_REF(0x000E8267, &CChain<CAudioManPlayStateThief>::setup);
PON_REF(0x000E639B, &CChain<CAudioManPlayStateThief>::shutdown);
PON_REF(0x000E3CEA, &CAudioManVector::cross);
PON_REF(0x000E359B, &CAudioManMatrix::setRows);
PON_REF(0x000E3677, &CAudioManMatrix::transpose);
PON_REF(0x000E3607, &CAudioManMatrix::setInverseTranslation);
PON_REF(0x000E3729, &CAudioManMatrix::multiply);

// TRUE when value is a multiple of align (SX3Heap.cpp).
BOOL SX3Heap_IsAligned(u32 value, u32 align);
PON_REF(0x000474AD, &SX3Heap_IsAligned);
// The audio manager's gain conversion (AudioManUtility.cpp): result in ST0, unrounded.
x87 NP3_ScalarToDb_000E38D6(f32 scalar);
PON_REF(0x000E38D6, &NP3_ScalarToDb_000E38D6);

// The listener's default orientation (.data CAudioManVectors (0, 0, 0),
// (0, 1, 0), (0, 0, 1); names descriptive).
extern CAudioManVector g_np3Origin_002D551C;
PON_REF(0x002D551C, &g_np3Origin_002D551C);
extern CAudioManVector g_np3UnitY_002D552C;
PON_REF(0x002D552C, &g_np3UnitY_002D552C);
extern CAudioManVector g_np3UnitZ_002D553C;
PON_REF(0x002D553C, &g_np3UnitZ_002D553C);

// The out-of-line destructors the scalar deleting destructors call by address.
void __thiscall CAudioManPlayStateThief_Dtor_000EA710(void* self);
PON_REF(0x000EA710, &CAudioManPlayStateThief_Dtor_000EA710);
void __thiscall CSingleton_AudioManPerformanceFront_Dtor_000EAB0C(void* self);
PON_REF(0x000EAB0C, &CSingleton_AudioManPerformanceFront_Dtor_000EAB0C);

#define AUDIOMAN_MIN_DB (-8000)
#define AUDIOMAN_DEGREES 360

// MSVC's float-to-integer conversion (__ftol2): a 64-bit truncation whose low
// half is used.
static inline __attribute__((always_inline)) s32 PerformanceFront_Ftol(x87 value) {
    return (s32)(s64)value;
}

// ---- test fixtures -----------------------------------------------------------------------
// "perf": a CAudioManPerformanceFront at `this` (set up or not, paused or not,
// listener changed or not) with its lists' real vftables (play states and
// thieves as fixtures "states" / "thieves" set them up), the listener vectors
// and matrix, and space gains or none.
// PON_FIXTURE perf: poke=0x4F000100:0x00299F60 poke=0x4F000104:{0|1|1|1} poke=0x4F000108:{0|1|2}
// PON_FIXTURE perf: poke=0x4F00010C:{0|1|2} poke=0x4F000110:0x00298524 poke=0x4F000144:0x00298564
// PON_FIXTURE perf: poke=0x4F000178:0x0028A95C poke=0x4F00017C:0x40000000 poke=0x4F000180:0x3F800000 poke=0x4F000184:0xC1200000
// PON_FIXTURE perf: poke=0x4F000188:0x0028A95C poke=0x4F000190:0x3F800000 poke=0x4F000198:0x0028A95C poke=0x4F0001A4:0x3F800000
// PON_FIXTURE perf: poke=0x4F0001A8:0x00297830
// "gains": four listener space gains at 0x40400100 (1, 0.5, 0.25, 0.75) or none.
// PON_FIXTURE gains: poke=0x4F0001EC:{0x40400100|0x40400100|0} poke=0x4F0001F0:{4|4|0}
// PON_FIXTURE gains: poke=0x40400100:{0x3F800000|0x3DCCCCCD} poke=0x40400104:{0x3F000000|0x3E99999A} poke=0x40400108:{0x3E800000|0x3F333333}
// PON_FIXTURE gains: poke=0x4040010C:{0x3F400000|0x3F666666}
// "ps": the play state the list's getElement / operator[] stubs return
// (0x40500100: flags with stop requested or not, wave 6, voice 7, queued wave 9
// or none, play attempts).
// PON_FIXTURE ps: stub=0x000E6C10:{0x40500100} stub=0x00014878:{0x40500100}
// PON_FIXTURE ps: poke=0x40500100:0x0029A108 poke=0x40500104:{0x101|0x103|0x001} poke=0x40500108:4
// PON_FIXTURE ps: poke=0x4050010C:{6|8} poke=0x40500110:7 poke=0x40500114:{0xFFFFFFFF|9|6} poke=0x40500124:{0|1|2|3}
// "front": the front end's and the bank's instances.
// PON_FIXTURE front: poke=0x0030ACA8:0x40810100 poke=0x0030ACE0:0x40820100

// ==== CAudioManPlayStateFront (its inline getIsPlaying) =========================================

// PON_TEST: conv=thiscall ret=int poke=0x4F000118:{0|1|2|3|4|3} poke=0x4F000104:{0|2|0x102|0x100|0xFFFFFFFD}
PON_FUNC(0x000EA6D9) BOOL CAudioManPlayStateFront::getIsPlaying() {
    if (m_state == STATE_PLAYING && !(m_flags & FLAG_STOP))
        return TRUE;
    return FALSE;
}

// ==== CAudioManPlayStateThief ===================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000EA6EF) CAudioManPlayStateThief::CAudioManPlayStateThief() {
    m_champ = -1;
    m_callback = NULL;
    m_user1 = 0;
    m_user2 = 0;
}

// 0x000EA710: inline, so that rob() inlines it as MSVC did; its out-of-line
// copy is a generated function (config/generated_functions.d). The empty
// statement keeps clang from skipping the vptr store MSVC makes.
inline __attribute__((used)) CAudioManPlayStateThief::~CAudioManPlayStateThief() {
    ;
}

// PON_TEST: conv=thiscall args={0x40100100|0x4F000100} ret=ptr
// PON_TEST: poke=0x40100104:0x00402000 poke=0x40100108:7 poke=0x4010010C:8 poke=0x40100110:3
PON_FUNC(0x000EA71B) CAudioManPlayStateThief& CAudioManPlayStateThief::operator=(const CAudioManPlayStateThief& other) {
    if (this != &other) {
        m_callback = other.m_callback;
        m_user1 = other.m_user1;
        m_user2 = other.m_user2;
        m_champ = other.m_champ;
    }
    return *this;
}

// PON_TEST: conv=thiscall args=0x40100100 ret=int seeds=256
// PON_TEST: poke=0x4F000104:{0x00402000|0x00402000|0x00402000|0x00402000|5} poke=0x4F000108:{7|7|7|6}
// PON_TEST: poke=0x4F00010C:{8|8|8|9} poke=0x4F000110:{3|3|4}
// PON_TEST: poke=0x40100104:0x00402000 poke=0x40100108:7 poke=0x4010010C:8 poke=0x40100110:3
PON_FUNC(0x000EA740) BOOL CAudioManPlayStateThief::operator==(const CAudioManPlayStateThief& other) {
    return m_callback == other.m_callback && m_user1 == other.m_user1 && m_user2 == other.m_user2 &&
           m_champ == other.m_champ;
}

// Slot 0 of the CAudioManPlayStateThief vftable.
// PON_TEST: conv=thiscall args={0|1} ret=ptr poke=0x0030ACF4:0
PON_FUNC(0x000EAB33) void* CAudioManPlayStateThief::scalarDeletingDestructor(u32 flags) {
    CAudioManPlayStateThief_Dtor_000EA710(this);
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}

// ==== CSingleton<CAudioManPerformanceFront> =====================================================

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000EAAFA) CSingleton<CAudioManPerformanceFront>::CSingleton() {}

// 0x000EAB0C: inline, so that ~CAudioManPerformanceFront inlines it as MSVC
// did; its out-of-line copy is a generated function.
template <> inline __attribute__((used)) CSingleton<CAudioManPerformanceFront>::~CSingleton() {
    ;
}

// Slot 0 of the CSingleton<CAudioManPerformanceFront> vftable.
// PON_TEST: conv=thiscall args={0|1} ret=ptr poke=0x0030ACF4:0
template <> PON_FUNC(0x000EAB17) void* CSingleton<CAudioManPerformanceFront>::scalarDeletingDestructor(u32 flags) {
    CSingleton_AudioManPerformanceFront_Dtor_000EAB0C(this);
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}

// ==== CAudioManPerformanceFront =================================================================

// PON_TEST: conv=thiscall args={0|0x40100100},{0|0x40200100},{0|0x40300100} ret=int use=perf
PON_FUNC(0x000EA76E) BOOL CAudioManPerformanceFront::getListener(CAudioManVector** position, CAudioManVector** up,
                                                                 CAudioManVector** front) {
    if (!m_isSetup)
        return FALSE;
    if (position)
        *position = &m_listenerPosition;
    if (up)
        *up = &m_listenerUp;
    if (front)
        *front = &m_listenerFront;
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr ret=int use=perf
PON_FUNC(0x000EA7AB) BOOL CAudioManPerformanceFront::getListenerTransform(CAudioManMatrix** out) {
    if (!m_isSetup)
        return FALSE;
    *out = &m_listenerTransform;
    return TRUE;
}

// Stores the listener's vectors and builds the world-to-listener matrix: the
// inverse translation times the transposed rotation whose rows are
// (up x front, up, front).
// PON_TEST: conv=thiscall args=0x40100100,0x40200100,0x40300100 ret=int use=perf
// PON_TEST: execute=0x000E3B24,0x000E3B6B,0x000F062B,0x000E3669,0x000E338A
// PON_TEST: poke=0x40100100:0x0028A95C poke=0x40100104:0x40400000 poke=0x40100108:0x3F800000 poke=0x4010010C:0xC0A00000
// PON_TEST: poke=0x40200100:0x0028A95C poke=0x40200108:0x3F800000 poke=0x40300100:0x0028A95C poke=0x4030010C:0x3F800000
PON_FUNC(0x000EA7C7) BOOL CAudioManPerformanceFront::setListener(const CAudioManVector* position,
                                                                 const CAudioManVector* up,
                                                                 const CAudioManVector* front) {
    CAudioManVector right;
    CAudioManMatrix rotation;
    CAudioManMatrix translation;
    BOOL result;
    if (!m_isSetup) {
        result = FALSE;
    } else {
        m_listenerPosition = *position;
        m_listenerUp = *up;
        m_listenerFront = *front;
        m_listenerUp.cross(&m_listenerFront, &right);
        rotation.setRows(&right, &m_listenerUp, &m_listenerFront, &g_np3Origin_002D551C);
        rotation.transpose();
        translation.setInverseTranslation(&m_listenerPosition);
        translation.multiply(&rotation, &m_listenerTransform);
        result = TRUE;
        m_listenerDirty = 1;
    }
    return result;
}

// PON_TEST: conv=thiscall args=int ret=int use=perf use=ps stub=0x000EB946:{0|1}
PON_FUNC(0x000EA8C9) BOOL CAudioManPerformanceFront::stop(s32 playState) {
    if (!m_isSetup)
        return FALSE;
    if (!m_playStates.getElement(playState)->stop()) {
        RimTrace("CAudioManPerformanceFront::stop():  Failed to stop target PlayState!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=perf use=ps stub=0x000EBB0E:{0|1}
PON_FUNC(0x000EA8FB) BOOL CAudioManPerformanceFront::pause(s32 playState) {
    if (!m_isSetup)
        return FALSE;
    if (!m_playStates.getElement(playState)->pause()) {
        RimTrace("CAudioManPerformanceFront::pause():  Failed to pause target PlayState!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int,{0|1} ret=int use=perf use=ps stub=0x000EBB79:{0|1}
PON_FUNC(0x000EA92D) BOOL CAudioManPerformanceFront::resume(s32 playState, BOOL all) {
    if (!m_isSetup)
        return FALSE;
    if (!m_playStates.getElement(playState)->resume(all)) {
        RimTrace("CAudioManPerformanceFront::resume():  Failed to resume target PlayState!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int,ptr ret=int use=perf use=ps
PON_FUNC(0x000EA963) BOOL CAudioManPerformanceFront::getQueuedWave(s32 playState, s32* out) {
    if (!m_isSetup)
        return FALSE;
    *out = m_playStates.getElement(playState)->m_queuedWave;
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=perf use=ps stub=0x000EBC9E:{0|1}
PON_FUNC(0x000EA988) BOOL CAudioManPerformanceFront::dequeue(s32 playState) {
    if (!m_isSetup)
        return FALSE;
    if (!m_playStates.getElement(playState)->dequeue()) {
        RimTrace("CAudioManPerformanceFront::dequeue():  Failed to dequeue Wave on PlayState!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int poke=0x4F000104:{0|1|2|0x80000000}
PON_FUNC(0x000EA9BA) BOOL CAudioManPerformanceFront::getIsSourceChangeAllowed(u32 source) {
    return m_isSetup != 0;
}

// PON_TEST: conv=thiscall args=int,int ret=int use=perf use=ps stub=0x000EBCFA:{0|1}
PON_FUNC(0x000EA9C5) BOOL CAudioManPerformanceFront::onPlaying(s32 playState, s32 backHandle) {
    if (!m_isSetup)
        return FALSE;
    if (!m_playStates.getElement(playState)->onPlaying(backHandle)) {
        RimTrace("CAudioManPerformanceFront::onPlaying():  Failed to notify PlayState!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=perf use=ps stub=0x000EB9B4:{0|1}
PON_FUNC(0x000EA9FB) BOOL CAudioManPerformanceFront::onStopped(s32 playState) {
    if (!m_isSetup)
        return FALSE;
    if (!m_playStates.getElement(playState)->onStopped()) {
        RimTrace("CAudioManPerformanceFront::onStopped():  Failed to notify PlayState!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=perf use=ps stub=0x000EB9CF:{0|1}
PON_FUNC(0x000EAA2D) BOOL CAudioManPerformanceFront::onLooped(s32 playState) {
    if (!m_isSetup)
        return FALSE;
    if (!m_playStates.getElement(playState)->onLooped()) {
        RimTrace("CAudioManPerformanceFront::onLooped():  Failed to notify PlayState!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=perf use=ps stub=0x000EB9E6:{0|1}
PON_FUNC(0x000EAA5F) BOOL CAudioManPerformanceFront::onEnqueueFailed(s32 playState) {
    if (!m_isSetup)
        return FALSE;
    if (!m_playStates.getElement(playState)->onEnqueueFailed()) {
        RimTrace("CAudioManPerformanceFront::onEnqueueFailed():  Failed to notify PlayState!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=perf use=ps stub=0x000EBA18:{0|1}
PON_FUNC(0x000EAA91) BOOL CAudioManPerformanceFront::onPlayingQueued(s32 playState) {
    if (!m_isSetup)
        return FALSE;
    if (!m_playStates.getElement(playState)->onPlayingQueued()) {
        RimTrace("CAudioManPerformanceFront::onPlayingQueued():  Failed to notify PlayState!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=perf use=ps stub=0x000EBA30:{0|1}
PON_FUNC(0x000EAAC3) BOOL CAudioManPerformanceFront::onDequeued(s32 playState) {
    if (!m_isSetup)
        return FALSE;
    if (!m_playStates.getElement(playState)->onDequeued()) {
        RimTrace("CAudioManPerformanceFront::onDequeued():  Failed to notify PlayState (handle %u)!\n", playState);
        return FALSE;
    }
    return TRUE;
}

// The gain for a direction: the space gain of its sector, or linearly
// interpolated between the gains at the sector's two edges (x87).
// dead: 0x000EABE9 and 0x000EABFB add 2^32 to the sector size / offset when
// they convert as negative numbers; the sector is at most 360 and the offset
// smaller, so they never do.
// PON_TEST: dead=0x000EABE9-0x000EABEE dead=0x000EABFB-0x000EAC00
// (gains[0] 0x3F2DAAD1, gains[1] 0x3DDB6434 at 51 degrees of 60-degree sectors
// round differently if the division and multiplication are swapped.)
// PON_TEST: conv=thiscall args={0|45|90|100|180|315|359|360|0xFFFFFFFF|7|13|29|61|77|133|251|299|51|51},ptr ret=int
// PON_TEST: seeds=512 use=perf use=gains poke=0x4F0001F0:{4|4|6|6|0} poke=0x40400110:0x3E99999A poke=0x40400114:0x3F333333
// PON_TEST: poke=0x40400100:{0x3F2DAAD1|0x3F800000} poke=0x40400104:{0x3DDB6434|0x3F000000}
// PON_TEST: execute=0x000474AD
PON_FUNC(0x000EAB4F) BOOL CAudioManPerformanceFront::getListenerSpaceGain(u32 angle, f32* out) {
    if (!m_isSetup)
        return FALSE;
    if (angle >= AUDIOMAN_DEGREES) {
        RimTrace("CAudioManPerformanceFront::getListenerSpaceGain():  Invalid angle %i!\n", angle);
        return FALSE;
    }
    f32* gains = m_spaceGains;
    if (!gains) {
        *out = 1.0f;
        return TRUE;
    }
    u32 count = m_numSpaceGains;
    u32 sector = AUDIOMAN_DEGREES / count;
    if (SX3Heap_IsAligned(angle, sector) == 1) {
        *out = gains[angle / sector];
    } else {
        u32 index = angle / sector;
        u32 offset = angle % sector;
        const f32* lo = &m_spaceGains[index];
        x87 hi = gains[(index + 1) % count];
        *out = (f32)((hi - *lo) / (x87)sector * (x87)offset + *lo);
    }
    return TRUE;
}

// Stops every play state that plays or has queued the wave.
// PON_TEST: conv=thiscall args={6|9|3} ret=int seeds=128 use=perf use=ps stub=0x00013833:{0xFFFFFFFF|0|0}
// PON_TEST: stub=0x000E716F:{1|2|0xFFFFFFFF} stub=0x000EA8C9:{0|1|1|1}
PON_FUNC(0x000EAC14) BOOL CAudioManPerformanceFront::stopAll(s32 wave) {
    if (!m_isSetup)
        return FALSE;
    for (s32 i = m_playStates.getFirst(); i != -1; i = m_playStates.getNext(i)) {
        CAudioManPlayStateFront* playState = m_playStates[i];
        if (playState->m_wave == wave || playState->m_queuedWave == wave) {
            if (!stop(i)) {
                RimTrace("CAudioManPerformanceFront::stopAll():  Failed to stop PlayState!\n");
                return FALSE;
            }
        }
    }
    return TRUE;
}

// Shuts the play state down and removes it; the first thief that robbed its
// voice is told (event 9) and removed.
// PON_TEST: conv=thiscall args={3|4} ret=int seeds=128 use=perf use=ps stub=0x000E6C42:{0|1|1}
// PON_TEST: stub=0x00013833:{0xFFFFFFFF|0|0} stub=0x000E789F:{1|2|0xFFFFFFFF} stub=0x000E7372:{0|1}
// PON_TEST: stub=0x00014878:{0x40600100} poke=0x40600100:0x00299468 poke=0x40600104:{0|0x00402000}
// PON_TEST: poke=0x40600108:0x11 poke=0x4060010C:0x22 poke=0x40600110:{3|4|5}
PON_FUNC(0x000EAC83) BOOL CAudioManPerformanceFront::removePlayState(s32 playState) {
    m_playStates[playState]->shutdown();
    if (!m_playStates.remove(playState, NULL)) {
        RimTrace("CAudioManPerformanceFront::removePlayState():  Failed to remove PlayState from list!\n");
        return FALSE;
    }
    s32 i = m_thieves.getFirst();
    while (i != -1) {
        CAudioManPlayStateThief* thief = m_thieves[i];
        s32 next = m_thieves.getNext(i);
        if (playState == thief->m_champ) {
            thief->m_callback(9, playState, thief->m_user1, thief->m_user2);
            m_thieves.remove(i, NULL);
            break;
        }
        i = next;
    }
    return TRUE;
}

// Updates every play state and removes those that shut down.
// PON_TEST: conv=thiscall ret=int seeds=128 use=perf use=ps stub=0x00013833:{0xFFFFFFFF|0|0}
// PON_TEST: stub=0x000E716F:{1|2|0xFFFFFFFF} stub=0x000EBECF:{0|1|1|1}
PON_FUNC(0x000EAD10) BOOL CAudioManPerformanceFront::updatePlayStates() {
    for (s32 i = m_playStates.getFirst(); i != -1;) {
        CAudioManPlayStateFront* playState = m_playStates[i];
        if (!playState->update()) {
            RimTrace("CAudioManPerformanceFront::updatePlayStates():  Failed to update PlayState!\n");
            return FALSE;
        }
        s32 next = m_playStates.getNext(i);
        if (!(playState->m_flags & CAudioManPlayStateFront::FLAG_FRONT_SETUP))
            removePlayState(i);
        i = next;
    }
    return TRUE;
}

// Takes a voice for a non-queueable wave from another play state: among the
// play states not being stopped whose wave has the same channel count and whose
// voice is of the wanted kind (3D or not), the one with the lowest voice
// priority below maxPriority is stopped and remembered with the callback (a
// thief), which is told when the robbed play state is removed.
// PON_TEST: conv=thiscall args=int,{0|1},{0|5|100|100},ptr,int,int ret=int seeds=1024 use=perf use=ps use=front
// PON_TEST: stub=0x000E412E:{0|1|1|1|1|1|1|1} out=0x000E412E:1:{0|1|1|1|1|1} stub=0x000E40F8:{0|1|1|1|1|1|1|1|1|1}
// PON_TEST: out=0x000E40F8:1:0x40700100 poke=0x40700104:{0x101|0x101|0x109} poke=0x40700120:{0x0003|0x0004}
// PON_TEST: stub=0x000E45E2:{0|1|1|1|1|1|1|1|1|1} out=0x000E45E2:1:0x40710100 poke=0x40710110:{0|1}
// PON_TEST: poke=0x407101C4:{1|50|200} stub=0x00013833:{0xFFFFFFFF|0|0} stub=0x000E716F:{1|2|0xFFFFFFFF}
// PON_TEST: stub=0x000EA8C9:{0|1|1|1} stub=0x000F18C8:{0|1|1}
PON_FUNC(0x000EAD78) BOOL CAudioManPerformanceFront::rob(s32 wave, BOOL is3D, u32 maxPriority,
                                                         CAudioManPlayStateFront::Callback callback, u32 user1,
                                                         u32 user2) {
    CAudioManBankFront* bank = CAudioManBankFront::getInstance();
    s32 champ = -1;
    BOOL loaded = FALSE;
    CAudioManWaveFront* target = NULL;
    CAudioManWaveFront* current = NULL;
    CAudioManVoiceFront* voice = NULL;
    CAudioManPlayStateThief thief;
    BOOL result = FALSE;
    if (!m_isSetup || maxPriority == 0)
        return result;
    if (!bank->getIsWaveLoaded(wave, &loaded)) {
        RimTrace("CAudioManPerfromanceFront::rob():  Failed to determine if Wave is loaded!\n");
        return result;
    }
    if (!loaded) {
        RimTrace("CAudioManPerfromanceFront::rob():  Wave is not loaded!\n");
        return result;
    }
    if (!bank->getWave(wave, &target)) {
        RimTrace("CAudioManPerformanceFront::rob():  Failed to get target Wave!\n");
        return result;
    }
    if ((target->m_flags & CAudioManWave::FLAG_QUEUEABLE) == CAudioManWave::FLAG_QUEUEABLE) {
        RimTrace("CAudioManPerformanceFront::rob():  Target Wave is queueable!  Robbery unnecessary!\n");
        return result;
    }
    u32 channels = target->m_channels;
    u32 best = maxPriority;
    for (s32 i = m_playStates.getFirst(); i != -1; i = m_playStates.getNext(i)) {
        CAudioManPlayStateFront* playState = m_playStates[i];
        if ((playState->m_flags & CAudioManPlayState::FLAG_STOP) == CAudioManPlayState::FLAG_STOP)
            continue;
        if (!bank->getWave(playState->m_wave, &current)) {
            RimTrace("CAudioManPerformanceFront::rob():  Failed to get Wave for current PlayState!\n");
            return result;
        }
        if (current->m_channels != channels)
            continue;
        if (!bank->getVoice(playState->m_voice, &voice)) {
            RimTrace("CAudioManPerformanceFront::rob():  Failed to get Voice for current PlayState!\n");
            return result;
        }
        if ((BOOL)(voice->m_type == CAudioManVoice::TYPE_3D) != is3D)
            continue;
        if (voice->m_priority >= best)
            continue;
        best = voice->m_priority;
        champ = i;
    }
    if (champ == -1)
        return result;
    if (!stop(champ)) {
        RimTrace("CAudioManPerformanceFront::rob():  Failed to stop champ PlayState!\n");
        return result;
    }
    thief.m_callback = callback;
    thief.m_user1 = user1;
    thief.m_user2 = user2;
    thief.m_champ = champ;
    if (!m_thieves.append(&thief, NULL)) {
        RimTrace("CAudioManPerformanceFront::rob():  Failed to add new Thief to list!\n");
        return result;
    }
    result = TRUE;
    return result;
}

// PON_TEST: conv=thiscall args=int,int ret=int use=perf use=ps use=front
// PON_TEST: stub=0x000E412E:{0|1|1|1|1} out=0x000E412E:1:{0|1|1|1} stub=0x000E40F8:{0|1|1|1|1}
// PON_TEST: out=0x000E40F8:1:0x40700100 poke=0x40700104:{0x101|0x109} stub=0x000EBBFC:{0|1}
PON_FUNC(0x000EAF4B) BOOL CAudioManPerformanceFront::enqueue(s32 playState, s32 wave) {
    BOOL loaded = FALSE;
    CAudioManWaveFront* target = NULL;
    if (!m_isSetup)
        return FALSE;
    if (!CAudioManBankFront::getInstance()->getIsWaveLoaded(wave, &loaded)) {
        RimTrace("CAudioManPerfromanceFront::enqueue():  Failed to determine if Wave is loaded!\n");
        return FALSE;
    }
    if (!loaded) {
        RimTrace("CAudioManPerfromanceFront::enqueue():  Wave is not loaded!\n");
        return FALSE;
    }
    if (!CAudioManBankFront::getInstance()->getWave(wave, &target)) {
        RimTrace("CAudioManPerformanceFront::enqueue():  Failed to get target Wave!\n");
        return FALSE;
    }
    if (!(target->m_flags & CAudioManWave::FLAG_QUEUEABLE)) {
        RimTrace("CAudioManPerformanceFront::enqueue():  Target Wave is not queueable!\n");
        return FALSE;
    }
    if (!m_playStates.getElement(playState)->enqueue(wave)) {
        RimTrace("CAudioManPerformanceFront::enqueue():  Failed to enqueue Wave on PlayState!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=perf use=front
PON_FUNC(0x000EAFF9) BOOL CAudioManPerformanceFront::activateReverb() {
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    if (!m_isSetup)
        return FALSE;
    if (m_reverbActive != 1) {
        courier->enqueuePacketBegin(AUDIOMAN_CMD_PERFORMANCE, 8);
        courier->enqueuePacketEnd();
        m_reverbActive = 1;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=perf use=front
PON_FUNC(0x000EB039) BOOL CAudioManPerformanceFront::deactivateReverb() {
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    if (!m_isSetup)
        return FALSE;
    if (m_reverbActive) {
        courier->enqueuePacketBegin(AUDIOMAN_CMD_PERFORMANCE, 7);
        courier->enqueuePacketEnd();
        m_reverbActive = 0;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=perf use=front
PON_FUNC(0x000EB077) BOOL CAudioManPerformanceFront::setReverbType(u32 type) {
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    if (!m_isSetup)
        return FALSE;
    courier->enqueuePacketBegin(AUDIOMAN_CMD_PERFORMANCE, 9);
    courier->enqueuePacketDataU32(type);
    courier->enqueuePacketEnd();
    return TRUE;
}

// The reverb wetness in hundredths of a decibel, -8000..0.
// PON_TEST: conv=thiscall args=float ret=int seeds=128 use=perf use=front
// PON_TEST: stub=0x000E38D6:f{0|0.00868|-1|25|-79.995|-80.005|-100|nan|3e7}
PON_FUNC(0x000EB0B8) BOOL CAudioManPerformanceFront::setReverbWetness(f32 wetness) {
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    if (!m_isSetup)
        return FALSE;
    s32 value = PerformanceFront_Ftol(NP3_ScalarToDb_000E38D6(wetness) * (x87)100.0f + (x87)0.5f);
    s32 millibels = AUDIOMAN_MIN_DB;
    if (value >= AUDIOMAN_MIN_DB) {
        millibels = value;
        if (value > 0)
            millibels = 0;
    }
    courier->enqueuePacketBegin(AUDIOMAN_CMD_PERFORMANCE, 10);
    courier->enqueuePacketDataU32(millibels);
    courier->enqueuePacketEnd();
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=perf use=front
PON_FUNC(0x000EB126) BOOL CAudioManPerformanceFront::setIsUsingHeadphones(BOOL on) {
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    if (!m_isSetup)
        return FALSE;
    courier->enqueuePacketBegin(AUDIOMAN_CMD_PERFORMANCE, 12);
    courier->enqueuePacketDataU32(on);
    courier->enqueuePacketEnd();
    return TRUE;
}

// A play request failed: retried once after unloading the aged waves.
// PON_TEST: conv=thiscall args=int ret=int use=perf use=ps use=front
PON_FUNC(0x000EB167) BOOL CAudioManPerformanceFront::onPlayingFailed(s32 playState) {
    if (!m_isSetup)
        return FALSE;
    CAudioManPlayStateFront* target = m_playStates.getElement(playState);
    if (target->m_playAttempts >= 2) {
        RimTrace("CAudioManPerformanceFront::onPlayingFailed():  PlayState could not be played, even after max retries\n");
        target->onFailed();
    } else {
        CAudioManBankFront::getInstance()->unloadAgedWaves();
        target->play();
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=perf use=front
PON_FUNC(0x000EB1B8) BOOL CAudioManPerformanceFront::commitListener() {
    if (m_listenerDirty == 1) {
        CCourier* courier = &CAudioManFront::getInstance()->m_courier;
        courier->enqueuePacketBegin(AUDIOMAN_CMD_PERFORMANCE, 11);
        courier->enqueuePacketDataF32(m_listenerPosition.x);
        courier->enqueuePacketDataF32(m_listenerPosition.y);
        courier->enqueuePacketDataF32(m_listenerPosition.z);
        courier->enqueuePacketDataF32(m_listenerUp.x);
        courier->enqueuePacketDataF32(m_listenerUp.y);
        courier->enqueuePacketDataF32(m_listenerUp.z);
        courier->enqueuePacketDataF32(m_listenerFront.x);
        courier->enqueuePacketDataF32(m_listenerFront.y);
        courier->enqueuePacketDataF32(m_listenerFront.z);
        courier->enqueuePacketEnd();
        m_listenerDirty = 0;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int use=perf stub=0x000F18C8:{0|1|1} out=0x000F18C8:1:{0xFFFFFFFF|3}
// PON_TEST: stub=0x000EAC83:{0|1}
PON_FUNC(0x000EB286) BOOL CAudioManPerformanceFront::addPlayState(const CAudioManPlayStateFront* playState,
                                                                  s32* outIndex) {
    s32 index = -1;
    BOOL result = FALSE;
    if (m_playStates.append(playState, &index)) {
        *outIndex = index;
        result = TRUE;
    } else {
        RimTrace("CAudioManPerformanceFront::addPlayState():  Failed to add PlayState to list!\n");
        if (index != -1)
            removePlayState(index);
    }
    return result;
}

// PON_TEST: conv=thiscall ret=int use=perf use=gains stub=0x00013833:{0xFFFFFFFF|0|0}
// PON_TEST: stub=0x000E716F:{1|2|0xFFFFFFFF} execute=0x000F062B
PON_FUNC(0x000EB2D5) BOOL CAudioManPerformanceFront::shutdown() {
    for (s32 i = m_playStates.getFirst(); i != -1;) {
        s32 next = m_playStates.getNext(i);
        removePlayState(i);
        i = next;
    }
    NP3Delete(m_spaceGains, TRUE);
    m_numSpaceGains = 0;
    m_playStates.shutdown();
    m_thieves.shutdown();
    m_reverbActive = 0;
    m_listenerPosition = g_np3Origin_002D551C;
    m_listenerUp = g_np3UnitY_002D552C;
    m_listenerFront = g_np3UnitZ_002D553C;
    m_isSetup = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=perf stub=0x000EAD10:{0|1|1} stub=0x000EB1B8:{0|1|1}
PON_FUNC(0x000EB367) BOOL CAudioManPerformanceFront::update() {
    if (!m_isSetup)
        return FALSE;
    if (!updatePlayStates()) {
        RimTrace("CAudioManPerformanceFront::update():  Failed to update PlayStates!\n");
        return FALSE;
    }
    if (!commitListener()) {
        RimTrace("CAudioManPerformanceFront::update():  Failed to commit Listener!\n");
        return FALSE;
    }
    return TRUE;
}

// Adds a play state for a non-queueable loaded wave, sets it up and starts it.
// PON_TEST: conv=thiscall args=int,int,ptr,int,int,0x40100100 ret=int seeds=128 use=perf use=ps use=front
// PON_TEST: stub=0x000E412E:{0|1|1|1|1} out=0x000E412E:1:{0|1|1|1} stub=0x000E40F8:{0|1|1|1|1}
// PON_TEST: out=0x000E40F8:1:0x40700100 poke=0x40700104:{0x101|0x109} stub=0x000EB286:{0|1|1|1}
// PON_TEST: poke=0x40100100:{3|4} stub=0x000EB89C:{0|1|1} stub=0x000EB921:{0|1|1}
PON_FUNC(0x000EB39F) BOOL CAudioManPerformanceFront::play(s32 wave, s32 voice,
                                                          CAudioManPlayStateFront::Callback callback, u32 user1,
                                                          u32 user2, s32* outPlayState) {
    BOOL loaded = FALSE;
    CAudioManPlayStateFront playState;
    BOOL result = FALSE;
    CAudioManWaveFront* target = NULL;
    if (!m_isSetup)
        return FALSE;
    if (!CAudioManBankFront::getInstance()->getIsWaveLoaded(wave, &loaded)) {
        RimTrace("CAudioManPerfromanceFront::play():  Failed to determine if Wave is loaded!\n");
        return FALSE;
    }
    if (!loaded) {
        RimTrace("CAudioManPerfromanceFront::play():  Wave is not loaded!\n");
        return FALSE;
    }
    if (!CAudioManBankFront::getInstance()->getWave(wave, &target)) {
        RimTrace("CAudioManPerformanceFront::play():  Failed to get target Wave!\n");
        return FALSE;
    }
    if ((target->m_flags & CAudioManWave::FLAG_QUEUEABLE) == CAudioManWave::FLAG_QUEUEABLE) {
        RimTrace("CAudioManPerformanceFront::play():  Target Wave is queueable!  Use enqueue() instead!\n");
        return FALSE;
    }
    if (!addPlayState(&playState, outPlayState)) {
        RimTrace("CAudioManPerformanceFront::play():  Failed to add PlayState!\n");
        return FALSE;
    }
    CAudioManPlayStateFront* added = m_playStates.getElement(*outPlayState);
    if (!added->setup(*outPlayState, wave, voice, callback, user1, user2)) {
        RimTrace("CAudioManPerformanceFront::play():  Failed to setup PlayState!\n");
    } else if (!added->play()) {
        RimTrace("CAudioManPerformanceFront::play():  Failed to play PlayState!\n");
    } else {
        result = TRUE;
        return result;
    }
    added->shutdown();
    m_playStates.remove(*outPlayState, NULL);
    return result;
}

// PON_TEST: conv=thiscall ret=ptr execute=0x000F062B,0x000E3B24,0x000E3669
PON_FUNC(0x000EB4E3) CAudioManPerformanceFront::CAudioManPerformanceFront() {
    m_isSetup = 0;
    m_reverbActive = 0;
    m_listenerDirty = 0;
    m_listenerPosition = g_np3Origin_002D551C;
    m_listenerUp = g_np3UnitY_002D552C;
    m_listenerFront = g_np3UnitZ_002D553C;
    m_spaceGains = NULL;
    m_numSpaceGains = 0;
}

// PON_TEST: conv=thiscall ret=void use=perf
PON_FUNC(0x000EB5A8) CAudioManPerformanceFront::~CAudioManPerformanceFront() {
    shutdown();
}

// Sets up the lists and copies the listener space gains (their count must
// divide 360; a gain outside 0.0001..1 is reported but kept).
// PON_TEST: conv=thiscall args={0|4|8|8},{0|0x40400100|0x40400100},{0|4|4|7|1} ret=int seeds=1024 use=perf
// PON_TEST: poke=0x40400100:0x3F800000 poke=0x40400104:{0x3F000000|0x3F800001|0x7FC00000} poke=0x40400108:{0x3E800000|0}
// PON_TEST: poke=0x4040010C:0x3F400000 stub=0x000E8130:{0|1|1|1} stub=0x000E8267:{0|1|1|1}
// PON_TEST: out=0x000E39E8:0:0x40410100 execute=0x000F062B
PON_FUNC(0x000EB646) BOOL CAudioManPerformanceFront::setup(u32 numPlayStates, const f32* spaceGains, u32 numSpaceGains) {
    BOOL result = FALSE;
    if (m_isSetup == 1)
        return TRUE;
    if (numPlayStates == 0) {
        RimTrace("CAudioManPerformanceFront::setup():  Invalid number of PlayStates!\n");
        return FALSE;
    }
    if (!m_playStates.setup(numPlayStates, 0, NULL, NULL)) {
        RimTrace("CAudioManPerformanceFront::setup():  Failed to setup PlayState list!\n");
    } else if (!m_thieves.setup(numPlayStates, 0, NULL, NULL)) {
        RimTrace("CAudioManPerformanceFront::setup():  Failed to setup PlaySTate Thief list!\n");
    } else if (spaceGains && numSpaceGains && AUDIOMAN_DEGREES % numSpaceGains != 0) {
        RimTrace("CAudioManPerformanceFront::setup():  Number of Listener space gains (%i) does not divide evenly into 360!\n",
                 numSpaceGains);
    } else {
        if (spaceGains && numSpaceGains) {
            for (u32 i = 0; i < numSpaceGains; i++) {
                if (0.0001f > spaceGains[i] || spaceGains[i] > 1.0f) {
                    RimTrace("CAudioManPerformanceFront::setup():  Listener space gain %i (%f) is invalid!\n", i,
                             (double)spaceGains[i]);
                    break;
                }
            }
            NP3New(m_spaceGains, numSpaceGains);
            for (u32 i = 0; i < numSpaceGains; i++)
                m_spaceGains[i] = spaceGains[i];
            m_numSpaceGains = numSpaceGains;
        }
        m_reverbActive = 0;
        m_listenerPosition = g_np3Origin_002D551C;
        m_listenerUp = g_np3UnitY_002D552C;
        m_listenerFront = g_np3UnitZ_002D553C;
        m_isSetup = 1;
        result = TRUE;
        return result;
    }
    shutdown();
    return result;
}
