// AudioManPerformanceBack.cpp - CAudioManPerformanceBack (see
// AudioManPerformanceBack.h), 0x000DED4F-0x000DFEE9, with the singleton
// members of CSingleton<CAudioManPerformanceBack> and those of CAudioManBack
// this unit emitted (NP3New<CAudioManBack>, its vector deleting destructor,
// CSingleton<CAudioManBack>::create). One translation unit by its .rdata: its
// messages (0x002945D8-0x00295329) with the CSingleton vftable (0x00294A74)
// and its own (0x002950A8) among them, between CAudioManBankBack's messages
// and CAudioManPlayStateBack's vftable. File name after the class (a
// hypothesis).
#include "NoisePilot3/unknown/AudioManPerformanceBack.h"

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/ChainImpl.h"
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Heap.h"
#include "NoisePilot3/unknown/AudioManBackViews.h"
#include "NoisePilot3/unknown/AudioManBankBack.h"
#include "NoisePilot3/unknown/NP3DirectSound.h"
#include "unknown/RimTrace.h"

// ---- other translation units -------------------------------------------------------------
PON_REF(0x000EB946, &CAudioManPlayStateBack::requestStop);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);

// CAudioManBack's constructor / destructor by address (the array forms pass
// them to the runtime iterators).
extern "C" void CAudioManBack_Ctor_000D923B();
PON_REF(0x000D923B, &CAudioManBack_Ctor_000D923B);
extern "C" void CAudioManBack_Dtor_000D9656();
PON_REF(0x000D9656, &CAudioManBack_Dtor_000D9656);

// The listener stance's defaults (.data CAudioManVector globals; names as
// AudioManBack.cpp's): (0, 0, 0), (0, 1, 0), (0, 0, 1).
extern CAudioManVector g_np3Origin_002D551C;
PON_REF(0x002D551C, &g_np3Origin_002D551C);
extern CAudioManVector g_np3UnitY_002D552C;
PON_REF(0x002D552C, &g_np3UnitY_002D552C);
extern CAudioManVector g_np3UnitZ_002D553C;
PON_REF(0x002D553C, &g_np3UnitZ_002D553C);

#define NP3_VOLUME_MIN (-8000)

// Hides an object's type from clang, so that a virtual call on it goes
// through its vptr (MSVC did not devirtualize these calls).
template <class T>
static inline __attribute__((always_inline)) T* opaque(T* p) {
    __asm__("" : "+r"(p));
    return p;
}

static inline IDirectSound* perfDirectSound() {
    return CSingleton<CAudioManBack>::getInstance()->m_directSound;
}

static inline CCourier* perfCourier() {
    return &CSingleton<CAudioManBack>::getInstance()->m_courier;
}

// The listener's defaults (setup and shutdown, through the vectors' vptrs).
static inline __attribute__((always_inline)) void perfListenerDefaults(CAudioManPerformanceBack* self) {
    *opaque(&self->m_listenerPosition) = g_np3Origin_002D551C;
    *opaque(&self->m_listenerTop) = g_np3UnitY_002D552C;
    *opaque(&self->m_listenerFront) = g_np3UnitZ_002D553C;
}

// The DirectSound C++ wrappers (the XDK header's inline functions for the 3D
// calls, emitted out of line here): float arguments forwarded.
HRESULT __stdcall NP3_DSSetOrientation_000DED4F(IDirectSound* ds, f32 xFront, f32 yFront, f32 zFront, f32 xTop,
                                                f32 yTop, f32 zTop, u32 apply);
HRESULT __stdcall NP3_DSSetPosition_000DED8D(IDirectSound* ds, f32 x, f32 y, f32 z, u32 apply);

// ---- test fixtures ---------------------------------------------------------------------------
// "perf": a set-up (or not) performance at `this` whose play state chain has
// the real vftable (get / operator[] / append / remove are stubbed through
// it) and whose vectors have the real CAudioManVector vftable; play states
// come back as 0x40500100 (the real CAudioManPlayStateBack vftable, front
// handle 9); the back end at 0x40900100 (its DirectSound object 0x40910000).
// PON_FIXTURE perf: poke=0x4F000104:{1|1|1|0} poke=0x4F000108:0x00292C94 poke=0x4F000150:0x0028A95C
// PON_FIXTURE perf: poke=0x4F000160:0x0028A95C poke=0x4F000170:0x0028A95C poke=0x40500100:0x00295338
// PON_FIXTURE perf: poke=0x40500118:9 poke=0x0030ACD0:0x40900100 poke=0x40900154:0x40910000
// PON_FIXTURE perf: poke=0x0030ACC4:0x40800100
// PON_FIXTURE get: stub=0x000DB151:{0|1|1|1} out=0x000DB151:1:{0x40500100}

// ==== the DirectSound wrappers ====================================================================

// PON_TEST: args=0x40910000,float,float,float,float,float,float,{0|1} ret=int conv=stdcall
PON_FUNC(0x000DED4F) HRESULT __stdcall NP3_DSSetOrientation_000DED4F(IDirectSound* ds, f32 xFront, f32 yFront,
                                                                    f32 zFront, f32 xTop, f32 yTop, f32 zTop,
                                                                    u32 apply) {
    return IDirectSound_SetOrientation(ds, xFront, yFront, zFront, xTop, yTop, zTop, apply);
}

// PON_TEST: args=0x40910000,float,float,float,{0|1} ret=int conv=stdcall
PON_FUNC(0x000DED8D) HRESULT __stdcall NP3_DSSetPosition_000DED8D(IDirectSound* ds, f32 x, f32 y, f32 z, u32 apply) {
    return IDirectSound_SetPosition(ds, x, y, z, apply);
}

// ==== CAudioManPerformanceBack (1/2) ==============================================================

// Requests the stop of a play state.
// PON_TEST: conv=thiscall args=int ret=int use=perf use=get stub=0x000EB946:{0|1}
PON_FUNC(0x000DEDB6) BOOL CAudioManPerformanceBack::stop(s32 playState) {
    CAudioManPlayStateBack* ps = NULL;
    if (!m_isSetup)
        return FALSE;
    if (!opaque(&m_playStates)->get(playState, &ps)) {
        RimTrace("CAudioManPerformanceBack::stop():  Failed to get target PlayState!\n");
        return FALSE;
    }
    if (!ps->requestStop()) {
        RimTrace("CAudioManPerformanceBack::stop():  Failed to stop PlayState (FrontHandle %u)!\n", ps->m_frontHandle);
        return FALSE;
    }
    return TRUE;
}

// Shuts a play state down at once.
// PON_TEST: conv=thiscall args=int ret=int use=perf use=get
PON_FUNC(0x000DEE0C) BOOL CAudioManPerformanceBack::release(s32 playState) {
    CAudioManPlayStateBack* ps = NULL;
    if (!m_isSetup)
        return FALSE;
    if (!opaque(&m_playStates)->get(playState, &ps)) {
        RimTrace("CAudioManPerformanceBack::release():  Failed to get target PlayState!\n");
        return FALSE;
    }
    ps->shutdown();
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=perf use=get stub=0x000E00C7:{0|1}
PON_FUNC(0x000DEE4B) BOOL CAudioManPerformanceBack::pause(s32 playState) {
    CAudioManPlayStateBack* ps = NULL;
    if (!m_isSetup)
        return FALSE;
    if (!opaque(&m_playStates)->get(playState, &ps)) {
        RimTrace("CAudioManPerformanceBack::pause():  Failed to get target PlayState!\n");
        return FALSE;
    }
    if (!ps->pause()) {
        RimTrace("CAudioManPerformanceBack::pause():  Failed to pause PlayState!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=perf use=get stub=0x000E011B:{0|1}
PON_FUNC(0x000DEE95) BOOL CAudioManPerformanceBack::resume(s32 playState) {
    CAudioManPlayStateBack* ps = NULL;
    if (!m_isSetup)
        return FALSE;
    if (!opaque(&m_playStates)->get(playState, &ps)) {
        RimTrace("CAudioManPerformanceBack::resume():  Failed to get target PlayState!\n");
        return FALSE;
    }
    if (!ps->resume()) {
        RimTrace("CAudioManPerformanceBack::resume():  Failed to resume PlayState!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1} poke=0x4F00013C:{0|1|2}
PON_FUNC(0x000DEEDF) BOOL CAudioManPerformanceBack::activateReverb() {
    if (!m_isSetup)
        return FALSE;
    if (m_reverbActive != 1) {
        m_reverbActive = 1;
        m_reverbTypeDirty = 1;
        m_reverbWetnessDirty = 1;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int poke=0x4F000104:{0|1}
PON_FUNC(0x000DEEF6) BOOL CAudioManPerformanceBack::setReverbType(u32 type) {
    if (!m_isSetup)
        return FALSE;
    m_reverbType = type;
    m_reverbTypeDirty = 1;
    return TRUE;
}

// -8000..0 mB.
// PON_TEST: conv=thiscall args={0|-1|-8000|-8001|1|-100|0x80000000} ret=int poke=0x4F000104:{0|1|1}
PON_FUNC(0x000DEF10) BOOL CAudioManPerformanceBack::setReverbWetness(s32 wetness) {
    if (!m_isSetup)
        return FALSE;
    if (wetness < NP3_VOLUME_MIN || wetness > 0) {
        RimTrace("CAudioManPerformanceBack::setReverbWetness():  Invalid wetness!\n");
        return FALSE;
    }
    m_reverbWetness = wetness;
    m_reverbWetnessDirty = 1;
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=perf use=get stub=0x000DFF7A:{0|1}
PON_FUNC(0x000DEF40) BOOL CAudioManPerformanceBack::onPlayStateStopped(s32 playState) {
    CAudioManPlayStateBack* ps = NULL;
    if (!m_isSetup)
        return FALSE;
    if (!opaque(&m_playStates)->get(playState, &ps)) {
        RimTrace("CAudioManPerformanceBack::onPlayStateStopped():  Failed to get target PlayState!\n");
        return FALSE;
    }
    if (!ps->onStopped()) {
        RimTrace("CAudioManPerformanceBack::onPlayStateStopped():  Failed to notify PlayState!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=perf use=get stub=0x000E0089:{0|1}
PON_FUNC(0x000DEF8A) BOOL CAudioManPerformanceBack::onPlayStateLooped(s32 playState) {
    CAudioManPlayStateBack* ps = NULL;
    if (!m_isSetup)
        return FALSE;
    if (!opaque(&m_playStates)->get(playState, &ps)) {
        RimTrace("CAudioManPerformanceBack::onPlayStateLooped():  Failed to get target PlayState!\n");
        return FALSE;
    }
    if (!ps->onLooped()) {
        RimTrace("CAudioManPerformanceBack::onPlayStateLooped():  Failed to notify PlayState!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=perf use=get stub=0x000E0251:{0|1}
PON_FUNC(0x000DEFD4) BOOL CAudioManPerformanceBack::onPlayStatePlayingQueued(s32 playState) {
    CAudioManPlayStateBack* ps = NULL;
    if (!m_isSetup)
        return FALSE;
    if (!opaque(&m_playStates)->get(playState, &ps)) {
        RimTrace("CAudioManPerformanceBack::onPlayStatePlayingQueued():  Failed to get target PlayState!\n");
        return FALSE;
    }
    if (!ps->onPlayingQueued()) {
        RimTrace("CAudioManPerformanceBack::onPlayStatePlayingQueued():  Failed to notify PlayState!\n");
        return FALSE;
    }
    return TRUE;
}

// Shuts the play state down and removes it from the list.
// PON_TEST: conv=thiscall args=int ret=int use=perf stub=0x00014878:{0x40500100} stub=0x000DB1EF:{0|1}
PON_FUNC(0x000DF01E) BOOL CAudioManPerformanceBack::removePlayState(s32 index) {
    CChain<CAudioManPlayStateBack>* list = opaque(&m_playStates);
    (*list)[index]->shutdown();
    if (!list->remove(index, NULL)) {
        RimTrace("CAudioManPerformanceBack::removePlayState():  Failed to remove PlayState from list!\n");
        return FALSE;
    }
    return TRUE;
}

// ==== CSingleton<CAudioManPerformanceBack> =======================================================

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000DF05B) CSingleton<CAudioManPerformanceBack>::CSingleton() {}

// 0x000DF06D: inline, so that ~CAudioManPerformanceBack inlines it as MSVC
// did; its out-of-line copy is a generated function. The empty statement
// keeps clang from skipping the vptr store.
template <> inline __attribute__((used)) CSingleton<CAudioManPerformanceBack>::~CSingleton() {
    ;
}

void __thiscall CSingleton_PerformanceBack_Dtor_000DF06D(void* self);
PON_REF(0x000DF06D, &CSingleton_PerformanceBack_Dtor_000DF06D);

// Slot 0 of the CSingleton<CAudioManPerformanceBack> vftable (compiler-generated).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
template <> PON_FUNC(0x000DF078) void* CSingleton<CAudioManPerformanceBack>::scalarDeletingDestructor(u32 flags) {
    CSingleton_PerformanceBack_Dtor_000DF06D(this);
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}

// ==== CAudioManBack's members emitted here =======================================================

// `p = count ? new CAudioManBack[count] : new CAudioManBack` (see ChainImpl.h).
// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x000DF094) void NP3New<CAudioManBack>(CAudioManBack*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CAudioManBack_Ctor_000D923B, (void*)&CAudioManBack_Dtor_000D9656);
}

// Slot 0 of the CAudioManBack vftable: `delete[]` (flags & 2) or `delete` of a
// back end, the destructor called out of line.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
PON_FUNC(0x000DF133) void* CAudioManBack::vectorDeletingDestructor(u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)this - 1;
        eh_vector_destructor_iterator_001F92F8(this, sizeof(*this), *cookie, (void*)&CAudioManBack_Dtor_000D9656);
        if (flags & 1)
            CAudioManBack::operator delete[](cookie);
        return cookie;
    }
    this->CAudioManBack::~CAudioManBack();
    if (flags & 1)
        CAudioManBack::operator delete(this);
    return this;
}

// ==== CAudioManPerformanceBack (2/2) ==============================================================

// Appends a copy of the play state; a failed append is undone.
// PON_TEST: conv=thiscall args=ptr,ptr ret=int use=perf stub=0x000F18C8:{0|0|1} out=0x000F18C8:1:{-1|3}
// PON_TEST: stub=0x000DF01E:{1}
PON_FUNC(0x000DF17E) BOOL CAudioManPerformanceBack::addPlayState(const CAudioManPlayStateBack* playState, s32* index) {
    s32 added = -1;
    BOOL ok = FALSE;
    if (!opaque(&m_playStates)->append(playState, &added)) {
        RimTrace("CAudioManPerformanceBack::addPlayState():  Failed to add PlayState to list!\n");
        if (added != -1)
            removePlayState(added);
    } else {
        *index = added;
        ok = TRUE;
    }
    return ok;
}

// The back end singleton (created on first use).
// PON_TEST: ret=int poke=0x0030ACD0:{0|0x40500100}
template <> PON_FUNC(0x000DF1CD) BOOL CSingleton<CAudioManBack>::create() {
    if (!s_instance)
        NP3New(s_instance, 0);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=perf stub=0x00013833:{-1|2} stub=0x000DB71C:{5|-1} stub=0x00014878:{0x40500100}
PON_FUNC(0x000DF1E8) BOOL CAudioManPerformanceBack::pauseAll() {
    if (!m_isSetup)
        return FALSE;
    for (s32 i = m_playStates.getFirst(); i != -1; i = m_playStates.getNext(i))
        (*opaque(&m_playStates))[i]->pause();
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=perf stub=0x00013833:{-1|2} stub=0x000DB71C:{5|-1} stub=0x00014878:{0x40500100}
PON_FUNC(0x000DF223) BOOL CAudioManPerformanceBack::resumeAll() {
    if (!m_isSetup)
        return FALSE;
    for (s32 i = m_playStates.getFirst(); i != -1; i = m_playStates.getNext(i))
        (*opaque(&m_playStates))[i]->resume();
    return TRUE;
}

// Runs every play state; those no longer set up afterwards are removed.
// PON_TEST: conv=thiscall ret=int use=perf stub=0x00013833:{-1|2} stub=0x000DB71C:{5|-1} stub=0x00014878:{0x40500100}
// PON_TEST: poke=0x40500104:{0x100|0|0x101|1} stub=0x000E040B:{0|1}
PON_FUNC(0x000DF25E) BOOL CAudioManPerformanceBack::updatePlayStates() {
    for (s32 i = m_playStates.getFirst(); i != -1;) {
        CAudioManPlayStateBack* ps = (*opaque(&m_playStates))[i];
        ps->update();
        s32 next = m_playStates.getNext(i);
        if (!(ps->m_flags & CAudioManPlayStateBack::FLAG_BACK_SETUP))
            removePlayState(i);
        i = next;
    }
    return TRUE;
}

// A new play state (a default one appended, then set up and started; paused
// at once when asked). On failure the front end is told and the entry goes.
// PON_TEST: conv=thiscall args=int,int,int,{0|1|2} ret=int seeds=128 use=perf stub=0x000DF17E:{0|1|1|1|1}
// PON_TEST: out=0x000DF17E:1:{3} stub=0x000DB151:{0|1|1|1} out=0x000DB151:1:{0x40500100}
// PON_TEST: stub=0x000DFFA0:{0|1|1} stub=0x000DFF59:{0|1} stub=0x000DEE4B:{1} execute=0x000DFEEA,0x000E328F
PON_FUNC(0x000DF2B3) BOOL CAudioManPerformanceBack::play(s32 frontHandle, s32 wave, s32 voice, BOOL paused) {
    CAudioManPlayStateBack tmp;
    s32 index = -1;
    CAudioManPlayStateBack* ps = NULL;
    BOOL result = FALSE;
    if (!m_isSetup)
        return FALSE;
    if (!addPlayState(&tmp, &index)) {
        RimTrace("CAudioManPerformanceFront::play():  Failed to add PlayState!\n");
        return FALSE;
    }
    const char* failure;
    if (!opaque(&m_playStates)->get(index, &ps)) {
        failure = "CAudioManPerformanceBack::play():  Failed to grab new PlayState!\n";
    } else if (!ps->setup(index, wave, voice, frontHandle)) {
        failure = "CAudioManPerformanceBack::play():  Failed to setup PlayState!\n";
    } else if (!ps->play()) {
        failure = "CAudioManPerformanceBack::play():  Failed to play PlayState!\n";
    } else {
        if (paused == TRUE)
            pause(index);
        result = TRUE;
        return result;
    }
    RimTrace(failure);
    CCourier* courier = perfCourier();
    courier->enqueuePacketBegin(CCourier::TYPE_NOTIFY, NP3_NOTIFY_PLAYSTATE_FAILED);
    courier->enqueuePacketDataU32(frontHandle);
    courier->enqueuePacketEnd();
    if (ps)
        ps->shutdown();
    opaque(&m_playStates)->remove(index, NULL);
    return result;
}

// On failure the front end hears that the enqueue failed (with the front
// handle of the play state it found - none when the lookup failed).
// PON_TEST: conv=thiscall args=int,int ret=int use=perf stub=0x000DB151:{0|1|1|1} out=0x000DB151:1:{0x40500100}
// PON_TEST: stub=0x000E016F:{0|1}
PON_FUNC(0x000DF3D4) BOOL CAudioManPerformanceBack::enqueue(s32 playState, s32 wave) {
    CAudioManPlayStateBack* ps = NULL;
    if (!m_isSetup)
        return FALSE;
    const char* failure;
    if (!opaque(&m_playStates)->get(playState, &ps)) {
        failure = "CAudioManPerformanceBack::enqueue():  Failed to get target PlayState!\n";
    } else if (!ps->enqueue(wave)) {
        failure = "CAudioManPerformanceBack::enqueue():  Failed to enqueue Wave on PlayState!\n";
    } else {
        return TRUE;
    }
    RimTrace(failure);
    CCourier* courier = perfCourier();
    courier->enqueuePacketBegin(CCourier::TYPE_NOTIFY, NP3_NOTIFY_ENQUEUE_FAILED);
    courier->enqueuePacketDataU32(ps->m_frontHandle);
    courier->enqueuePacketEnd();
    return FALSE;
}

// PON_TEST: conv=thiscall args=int ret=int use=perf use=get stub=0x000E01EA:{0|1|2}
PON_FUNC(0x000DF456) BOOL CAudioManPerformanceBack::dequeue(s32 playState) {
    CCourier* courier = perfCourier();
    CAudioManPlayStateBack* ps = NULL;
    if (!m_isSetup)
        return FALSE;
    if (!opaque(&m_playStates)->get(playState, &ps)) {
        RimTrace("CAudioManPerformanceBack::dequeue():  Failed to get target PlayState!\n");
        return FALSE;
    }
    if (ps->dequeue() == TRUE) {
        courier->enqueuePacketBegin(CCourier::TYPE_NOTIFY, NP3_NOTIFY_DEQUEUED);
        courier->enqueuePacketDataU32(ps->m_frontHandle);
        courier->enqueuePacketEnd();
    }
    return TRUE;
}

// The listener: position and orientation (DirectSound's z axis points the
// other way), kept in the performance.
// PON_TEST: conv=thiscall args=0x40100100,0x40200100,0x40300100 ret=int use=perf
// PON_TEST: poke=0x40100104:float poke=0x40100108:float poke=0x4010010C:{0x3F800000|0|0x80000000}
// PON_TEST: poke=0x40200104:float poke=0x40200108:float poke=0x4020010C:{0x3F800000|0x80000000}
// PON_TEST: poke=0x40300104:float poke=0x40300108:float poke=0x4030010C:{0|0x40000000}
// PON_TEST: stub=0x000DED8D:{0|0x80000000|1} stub=0x000DED4F:{0|0x80000000|1} deref=0x000F062B:0:16
PON_FUNC(0x000DF4CD) BOOL CAudioManPerformanceBack::setListenerStance(const CAudioManVector* position,
                                                                    const CAudioManVector* top,
                                                                    const CAudioManVector* front) {
    if (!m_isSetup)
        return FALSE;
    if (NP3_DSSetPosition_000DED8D(perfDirectSound(), position->x, position->y, 0.0f - position->z, 1) < 0) {
        RimTrace("CAudioManPerformanceBack::setListenerStance():  Failed to set Listener's position!\n");
        return FALSE;
    }
    if (NP3_DSSetOrientation_000DED4F(perfDirectSound(), front->x, front->y, 0.0f - front->z, top->x, top->y,
                                      0.0f - top->z, 1) < 0) {
        RimTrace("CAudioManPerformanceBack::setListenerStance():  Failed to set Listener's orientation!\n");
        return FALSE;
    }
    *opaque(&m_listenerPosition) = *position;
    *opaque(&m_listenerTop) = *top;
    *opaque(&m_listenerFront) = *front;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1} ret=int use=perf stub=0x002587FC:{0|0x80000000|1}
PON_FUNC(0x000DF5B6) BOOL CAudioManPerformanceBack::setIsUsingHeadphones(BOOL on) {
    if (!m_isSetup)
        return FALSE;
    if (IDirectSound_EnableHeadphones(perfDirectSound(), on) < 0) {
        RimTrace("CAudioManPerformanceBack::setIsUsingHeadphones():  Failed to enable/disable headphones!\n");
        return FALSE;
    }
    m_isUsingHeadphones = on;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=perf stub=0x000DE1FB:{0|1}
PON_FUNC(0x000DF5FD) BOOL CAudioManPerformanceBack::updateVoiceReverb() {
    CSingleton<CAudioManBankBack>::create();
    if (!CSingleton<CAudioManBankBack>::s_instance->updateVoiceReverb(m_reverbWetness)) {
        RimTrace("CAudioManPerformanceBack::updateVoiceReverb():  Failed to update Voice reverb settings!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=perf stub=0x000DE2AA:{0|1}
PON_FUNC(0x000DF62A) BOOL CAudioManPerformanceBack::triggerVoices() {
    if (!CSingleton<CAudioManBankBack>::getInstance()->triggerVoices()) {
        RimTrace("CAudioManPerformanceBack::triggerVoices():  Failed to trigger Voices!\n");
        return FALSE;
    }
    return TRUE;
}

// While the reverb is active: a new type goes to DirectSound, the wetness to
// the voices.
// PON_TEST: conv=thiscall ret=int use=perf poke=0x4F00013C:{0|1|1|1} poke=0x4F000140:{0|1|2}
// PON_TEST: poke=0x4F000144:{0|1|2} poke=0x4F000148:{0|3|6} stub=0x00259F8E:{0|0x80000000|1} stub=0x000DF5FD:{0|1}
PON_FUNC(0x000DF650) BOOL CAudioManPerformanceBack::updateReverb() {
    if (m_reverbActive) {
        if (m_reverbTypeDirty == 1) {
            if (IDirectSound_SetI3DL2Listener(perfDirectSound(), &m_reverbPresets[m_reverbType], 1) < 0) {
                RimTrace("CAudioManPerformanceBack::updateReverb():  Failed to set reverb type!\n");
                return FALSE;
            }
            m_reverbTypeDirty = 0;
        }
        if (m_reverbWetnessDirty == 1)
            m_reverbWetnessDirty = 0;
        if (!updateVoiceReverb()) {
            RimTrace("CAudioManPerformanceBack::updateReverb():  Failed to update Voice reverb settings!\n");
            return FALSE;
        }
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=perf stub=0x00259A8B:{0|0x80000000|1}
PON_FUNC(0x000DF6BD) BOOL CAudioManPerformanceBack::commit() {
    if (IDirectSound_CommitDeferredSettings(perfDirectSound()) < 0) {
        RimTrace("CAudioManPerformanceBack::commit():  Failed to commit deferred settings!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=perf stub=0x000DF25E:{0|1|1|1|1} stub=0x000DF650:{0|1|1|1}
// PON_TEST: stub=0x000DF62A:{0|1|1} stub=0x000DF6BD:{0|1}
PON_FUNC(0x000DF6E5) BOOL CAudioManPerformanceBack::update() {
    if (!m_isSetup)
        return FALSE;
    const char* failure;
    if (!updatePlayStates())
        failure = "CAudioManPerformanceBack::update():  Failed to update PlayStates!\n";
    else if (!updateReverb())
        failure = "CAudioManPerformanceBack::update():  Failed to update reverb!\n";
    else if (!triggerVoices())
        failure = "CAudioManPerformanceBack::update():  Failed to trigger Voices!\n";
    else if (!commit())
        failure = "CAudioManPerformanceBack::commit():  Failed to commit!\n";
    else
        return TRUE;
    RimTrace(failure);
    return FALSE;
}

// Silences an active reverb (no type, lowest wetness) and keeps the settings.
// PON_TEST: conv=thiscall ret=int use=perf poke=0x4F00013C:{0|1|1} execute=0x000DEEF6,0x000DEF10 stub=0x000DF650:{1}
PON_FUNC(0x000DF741) BOOL CAudioManPerformanceBack::deactivateReverb() {
    if (!m_isSetup)
        return FALSE;
    if (m_reverbActive) {
        s32 wetness = m_reverbWetness;
        u32 type = m_reverbType;
        setReverbType(0);
        setReverbWetness(NP3_VOLUME_MIN);
        updateReverb();
        m_reverbActive = 0;
        m_reverbType = type;
        m_reverbWetness = wetness;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int stub=0x000DF741:{0|1}
PON_FUNC(0x000DF787) BOOL CAudioManPerformanceBack::shutdownReverb() {
    if (!deactivateReverb()) {
        RimTrace("CAudioManPerformanceBack::shutdownReverb():  Failed to deactivate reverb!\n");
        return FALSE;
    }
    m_reverbTypeDirty = 0;
    m_reverbWetnessDirty = 0;
    m_reverbType = 0;
    m_reverbWetness = NP3_VOLUME_MIN;
    return TRUE;
}

// (The vectors' constructor runs for real: the assignments go through the
// vptrs it stores.)
// PON_TEST: conv=thiscall ret=ptr execute=0x000E3B24
PON_FUNC(0x000DF7B7) CAudioManPerformanceBack::CAudioManPerformanceBack() {
    m_isSetup = 0;
    m_reverbType = 0;
    m_reverbActive = 0;
    m_reverbTypeDirty = 0;
    m_reverbWetnessDirty = 0;
    m_reverbWetness = NP3_VOLUME_MIN;
    perfListenerDefaults(this);
    m_isUsingHeadphones = 0;
}

// The reverb, every play state, the list; the listener back to its defaults.
// PON_TEST: conv=thiscall ret=int use=perf stub=0x00013833:{-1|2} stub=0x000DB71C:{5|-1}
PON_FUNC(0x000DF862) BOOL CAudioManPerformanceBack::shutdown() {
    shutdownReverb();
    for (s32 i = m_playStates.getFirst(); i != -1;) {
        s32 next = m_playStates.getNext(i);
        removePlayState(i);
        i = next;
    }
    m_playStates.shutdown();
    perfListenerDefaults(this);
    m_isUsingHeadphones = 0;
    m_isSetup = 0;
    return TRUE;
}

// The seven I3DL2 reverb presets (DSI3DL2LISTENER words; floats as bit
// patterns), the reverb off.
static inline __attribute__((always_inline)) void perfPreset(NP3I3DL2Listener* preset, s32 room, s32 roomHF,
                                                            u32 rolloff, u32 decayTime, u32 decayHFRatio,
                                                            s32 reflections, u32 reflectionsDelay, s32 reverb,
                                                            u32 reverbDelay, u32 diffusion, u32 density,
                                                            u32 hfReference) {
    u32* w = (u32*)preset;
    w[0] = room;
    w[1] = roomHF;
    w[2] = rolloff;
    w[3] = decayTime;
    w[4] = decayHFRatio;
    w[5] = reflections;
    w[6] = reflectionsDelay;
    w[7] = reverb;
    w[8] = reverbDelay;
    w[9] = diffusion;
    w[10] = density;
    w[11] = hfReference;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000DF8D8) BOOL CAudioManPerformanceBack::setupReverb() {
    NP3I3DL2Listener* p = m_reverbPresets;
    perfPreset(&p[0], -10000, -10000, 0, 0x3F800000, 0x3F800000, -10000, 0, -10000, 0, 0, 0, 0x459C4000);
    perfPreset(&p[1], -1000, -100, 0, 0x3FBEB852, 0x3F547AE1, -2602, 0x3BE56042, 200, 0x3C343958, 0x42C80000,
               0x42C80000, 0x459C4000);
    perfPreset(&p[2], -1000, -500, 0, 0x3F99999A, 0x3F23D70A, -711, 0x3D4CCCCD, 83, 0x3C8B4396, 0x42C80000,
               0x42C80000, 0x459C4000);
    perfPreset(&p[3], -1000, -270, 0, 0x3FBEB852, 0x3F5C28F6, -1204, 0x3BE56042, -4, 0x3C343958, 0x42C80000,
               0x42C80000, 0x459C4000);
    perfPreset(&p[4], -1000, -437, 0, 0x3FC00000, 0x3F800000, -1200, 0x3DCCCCCD, -400, 0x3CA3D70A, 0x42C80000,
               0x42C80000, 0x459C4000);
    perfPreset(&p[5], -1000, 0, 0, 0x403A3D71, 0x3FA66666, -602, 0x3C75C28F, -302, 0x3CB43958, 0x42C80000,
               0x42C80000, 0x459C4000);
    perfPreset(&p[6], -1000, -1000, 0, 0x4033D70A, 0x3E0F5C29, 429, 0x3C656042, 648, 0x3CAC0831, 0x42A00000,
               0x42700000, 0x459C4000);
    m_reverbActive = 0;
    m_reverbTypeDirty = 0;
    m_reverbWetnessDirty = 0;
    m_reverbType = 0;
    m_reverbWetness = NP3_VOLUME_MIN;
    return TRUE;
}

// Shuts down (its own shutdown(), directly); the vectors, the list (its
// inline destructor) and the singleton base follow.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000DFC6E) CAudioManPerformanceBack::~CAudioManPerformanceBack() {
    shutdown();
}

// Once: DirectSound's mix bin headrooms and global 3D factors, the play state
// list, the reverb presets, the listener defaults; headphones off (a failure
// there is only reported). Any other failure shuts down again.
// PON_TEST: conv=thiscall args={0|4|32} ret=int seeds=256 use=perf poke=0x4F000104:{0|0|1|0}
// PON_TEST: stub=0x00258818:{1|1|1|1|1|1|1|1|1|1|0x80000000} stub=0x00259EA3:{1|1|1|1|0x80000000}
// PON_TEST: stub=0x00259F6A:{1|1|1|1|0x80000000} stub=0x00259EC7:{1|1|1|1|0x80000000} stub=0x000DC464:{0|1|1|1|1}
// PON_TEST: stub=0x000DF8D8:{0|1} stub=0x000DF5B6:{0|1} stub=0x000DF862:{1}
PON_FUNC(0x000DFCE5) BOOL CAudioManPerformanceBack::setup(u32 numPlayStates) {
    BOOL ok = FALSE;
    if (m_isSetup == 1)
        return TRUE;
    if (!numPlayStates) {
        RimTrace("CAudioManPerformanceBack::setup():  Invalid number of PlayStates!\n");
        return FALSE;
    }
    const char* failure;
    if (IDirectSound_SetMixBinHeadroom(perfDirectSound(), 0, 1) < 0 ||
        IDirectSound_SetMixBinHeadroom(perfDirectSound(), 1, 1) < 0 ||
        IDirectSound_SetMixBinHeadroom(perfDirectSound(), 2, 1) < 0 ||
        IDirectSound_SetMixBinHeadroom(perfDirectSound(), 3, 2) < 0 ||
        IDirectSound_SetMixBinHeadroom(perfDirectSound(), 4, 1) < 0 ||
        IDirectSound_SetMixBinHeadroom(perfDirectSound(), 5, 1) < 0 ||
        IDirectSound_SetMixBinHeadroom(perfDirectSound(), 10, 1) < 0) {
        failure = "CAudioManPerformanceBack::setup():  Failed to set mixbin headroom!\n";
    } else if (IDirectSound_SetDistanceFactor(perfDirectSound(), 1.0f, 0) < 0) {
        failure = "CAudioManPerformanceBack::setup():  Failed to set global distance factor!\n";
    } else if (IDirectSound_SetRolloffFactor(perfDirectSound(), 1.0f, 0) < 0) {
        failure = "CAudioManPerformanceBack::setup():  Failed to set global rolloff factor!\n";
    } else if (IDirectSound_SetDopplerFactor(perfDirectSound(), 1.0f, 0) < 0) {
        failure = "CAudioManPerformanceBack::setup():  Failed to set global Doppler factor!\n";
    } else if (!m_playStates.setup(numPlayStates, 0, NULL, NULL)) {
        failure = "CAudioManPerformanceBack::setup():  Failed to setup PlayState list!\n";
    } else if (!setupReverb()) {
        failure = "CAudioManPerformanceBack::setup():  Failed to setup reverb!\n";
    } else {
        perfListenerDefaults(this);
        m_isSetup = 1;
        ok = TRUE;
        if (!setIsUsingHeadphones(FALSE))
            RimTrace("CAudioManPerformanceBack::setup():  Failed to initialize headphones!\n");
        return ok;
    }
    RimTrace(failure);
    shutdown();
    return ok;
}
