// NP3SampleInstance.cpp - CNP3SampleInstance (see NP3SampleInstance.h),
// 0x000D6678-0x000D75CA.
//
// Bounds (no __FILE__ string): the .rdata of this unit is the
// CNP3SampleInstance vftable (0x00290C2C, right after the resource manager's
// last message) and the "CNP3SampleInstance::..." messages (to 0x0029197B);
// the CNP3Sequence vftable (0x00291980) starts the next unit. The code starts
// with the constructor (0x000D6678; the resource manager request's code ends
// at 0x000D6677) and ends with update() (0x000D7494); CNP3Sequence's
// constructor starts the next unit at 0x000D75CB. File name after the class (a
// hypothesis).
#include "NoisePilot3/unknown/NP3SampleInstance.h"

#include "NoisePilot3/unknown/NP3.h"
#include "NoisePilot3/unknown/Sleeper.h"
#include "unknown/RimTrace.h"

// ---- other translation units -------------------------------------------------------------
PON_REF(0x002EA6D8, &CSingleton<CNP3>::s_instance);
PON_REF(0x00022E10, &CSingleton<CNP3>::create);
PON_REF(0x0002BEFB, &CSingleton<CSleeper>::create);
PON_REF(0x002EB6A4, &CSingleton<CSleeper>::s_instance);
PON_REF(0x000F0405, &CSleeper::sleep);

// The audio manager's front end (its own files): only what is called here, as
// free __thiscall functions (names descriptive, after the messages of the
// callers).
class CAudioManFront;
PON_REF(0x000CB5B9, &CSingleton<CAudioManFront>::create);
PON_REF(0x0030ACA8, &CSingleton<CAudioManFront>::s_instance);
BOOL __thiscall CAudioManFront_SetVoicePriority_000E9C51(CAudioManFront* self, s32 voice, s32 priority);
PON_REF(0x000E9C51, &CAudioManFront_SetVoicePriority_000E9C51);
BOOL __thiscall CAudioManFront_SetVoiceGain_000E9C6C(CAudioManFront* self, s32 voice, f32 gain);
PON_REF(0x000E9C6C, &CAudioManFront_SetVoiceGain_000E9C6C);
BOOL __thiscall CAudioManFront_SetVoicePitch_000E9C95(CAudioManFront* self, s32 voice, f32 pitch);
PON_REF(0x000E9C95, &CAudioManFront_SetVoicePitch_000E9C95);
BOOL __thiscall CAudioManFront_SetVoiceReverbWetness_000E9CBE(CAudioManFront* self, s32 voice, f32 wetness);
PON_REF(0x000E9CBE, &CAudioManFront_SetVoiceReverbWetness_000E9CBE);
BOOL __thiscall CAudioManFront_SetVoicePosition_000E9CE7(CAudioManFront* self, s32 voice,
                                                         const CAudioManVector* position);
PON_REF(0x000E9CE7, &CAudioManFront_SetVoicePosition_000E9CE7);
BOOL __thiscall CAudioManFront_SetVoiceMinMaxDistance_000E9D02(CAudioManFront* self, s32 voice, f32 minDistance,
                                                               f32 maxDistance);
PON_REF(0x000E9D02, &CAudioManFront_SetVoiceMinMaxDistance_000E9D02);
BOOL __thiscall CAudioManFront_SetVoiceDopplerFactor_000E9D34(CAudioManFront* self, s32 voice, f32 doppler);
PON_REF(0x000E9D34, &CAudioManFront_SetVoiceDopplerFactor_000E9D34);
BOOL __thiscall CAudioManFront_SetVoiceChannelGains_000E9D5D(CAudioManFront* self, s32 voice, f32 g0, f32 g1, f32 g2,
                                                             f32 g3, f32 g4, f32 g5);
PON_REF(0x000E9D5D, &CAudioManFront_SetVoiceChannelGains_000E9D5D);
BOOL __thiscall CAudioManFront_PausePlayState_000E9ED9(CAudioManFront* self, s32 playState);
PON_REF(0x000E9ED9, &CAudioManFront_PausePlayState_000E9ED9);
BOOL __thiscall CAudioManFront_ResumePlayState_000E9EF4(CAudioManFront* self, s32 playState, BOOL all);
PON_REF(0x000E9EF4, &CAudioManFront_ResumePlayState_000E9EF4);
BOOL __thiscall CAudioManFront_EnqueueSample_000E9F2F(CAudioManFront* self, s32 playState, u32 sample);
PON_REF(0x000E9F2F, &CAudioManFront_EnqueueSample_000E9F2F);
BOOL __thiscall CAudioManFront_DequeueSample_000E9F4A(CAudioManFront* self, s32 playState);
PON_REF(0x000E9F4A, &CAudioManFront_DequeueSample_000E9F4A);
BOOL __thiscall CAudioManFront_GetSampleQueued_000E9F65(CAudioManFront* self, s32 playState, u32* out);
PON_REF(0x000E9F65, &CAudioManFront_GetSampleQueued_000E9F65);

#define NP3_MIN_GAIN 0.0001f
#define NP3_MIN_PITCH 0.25f
#define NP3_MAX_PITCH 4.0f

static inline CNP3* np3() {
    return CSingleton<CNP3>::getInstance();
}
static inline CAudioManFront* audioMan() {
    return CSingleton<CAudioManFront>::getInstance();
}

// "si": a sample instance at `this` with the real vftable (its virtual calls
// reach the original slots), set up or not, with or without a voice / play
// state; the audio manager's front end at 0x40900100.
// PON_FIXTURE si: poke=0x4F000100:0x00290C2C poke=0x4F000104:{0x100|0x2100|0x500|0x2500|0|0x2700|0x100}
// PON_FIXTURE si: poke=0x4F00016C:{3|-1|7} poke=0x4F000170:{5|-1|-1|9} poke=0x0030ACA8:0x40900100

// ==== construction =====================================================================================

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000104:{0|0xFFFFFFFF|0x1F00}
PON_FUNC(0x000D6678) CNP3SampleInstance::CNP3SampleInstance() {
    m_flags &= ~(FLAG_SETUP | FLAG_STOP | FLAG_PLAYING);
    m_sample = -1;
    m_voice = -1;
    m_playVoice = -1;
    m_playState = -1;
    m_offset = -1;
    m_state = STATE_NONE;
    m_priority = 0;
    m_kind = 0;
    m_retries = 0;
    m_nativeGain = 1.0f;
    m_auxGain = 1.0f;
    m_nativePitch = 1.0f;
    m_auxPitch = 1.0f;
    m_delay = 0;
}

// vftable slot 25: the base's copy, then (when the other one is set up) a
// fresh set-up and this class's state.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr seeds=128 use=si poke=0x40000104:{0|0x100|0x1FF}
// PON_TEST: poke=0x4000010C:{0x22|0x10022} stub=0x000D67AE:{1|1|0}
PON_FUNC(0x000D66DE) CNP3SampleInstance& CNP3SampleInstance::operator=(const CNP3SampleInstance& other) {
    if (this != &other) {
        CNP3Instance::operator=(other);
        shutdown();
        if (other.m_flags & FLAG_SETUP) {
            if (setup(other.m_index, other.m_soundId, other.m_callback, other.m_user1, other.m_user2) == TRUE) {
                m_state = other.m_state;
                m_sample = other.m_sample;
                m_voice = other.m_voice;
                m_playVoice = other.m_playVoice;
                m_playState = other.m_playState;
                m_priority = other.m_priority;
                m_offset = other.m_offset;
                m_kind = other.m_kind;
                m_retries = other.m_retries;
                m_nativeGain = other.m_nativeGain;
                m_auxGain = other.m_auxGain;
                m_nativePitch = other.m_nativePitch;
                m_auxPitch = other.m_auxPitch;
                m_delay = other.m_delay;
            } else {
                RimTrace("CNP3SampleInstance::operator=():  Failed to setup this Sample instance!\n");
            }
        }
    }
    return *this;
}

// vftable slot 3: the base's set-up, then this class's state.
// PON_TEST: conv=thiscall args=int,{0x22|0x10022},ptr,int,int ret=int poke=0x4F000100:0x00290C2C
// PON_TEST: poke=0x4F000104:{0|0|0x100|0xFFFFFEFF} stub=0x000D1CE6:{0|1|1}
PON_FUNC(0x000D67AE) BOOL CNP3SampleInstance::setup(s32 index, u16 soundId, NP3InstanceCallback callback, u32 user1,
                                                    u32 user2) {
    BOOL ok = FALSE;
    if (m_flags & FLAG_SETUP)
        return TRUE;
    if (CNP3Instance::setup(index, soundId, callback, user1, user2)) {
        m_sample = -1;
        m_voice = -1;
        m_playVoice = -1;
        m_playState = -1;
        m_offset = -1;
        u32 flags = m_flags;
        m_state = STATE_NONE;
        m_priority = 0;
        m_kind = 0;
        m_retries = 0;
        m_nativeGain = 1.0f;
        m_auxGain = 1.0f;
        m_nativePitch = 1.0f;
        m_auxPitch = 1.0f;
        m_delay = 0;
        m_flags = (flags & ~(FLAG_STOP | FLAG_PLAYING)) | FLAG_SETUP;
        ok = TRUE;
    } else {
        RimTrace("CNP3SampleInstance::setup():  Failed to setup base!\n");
        shutdown();
    }
    return ok;
}

// vftable slot 28: starts the capture (again after a failed load; from the
// voice capture after a failed start).
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100|0x100|0x100|0x100} poke=0x4F000160:{0|4|9|3|8}
// PON_TEST: poke=0x4F00017E:{0|1|0xFFFF}
PON_FUNC(0x000D6868) BOOL CNP3SampleInstance::play() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    s32 state = m_state;
    if (state == STATE_NONE || state == STATE_LOAD_FAILED) {
        m_state = STATE_READY;
    } else if (state == STATE_START_FAILED) {
        m_state = STATE_LOADED;
    } else {
        RimTrace("CNP3SampleInstance::play():  Sample instance is not in the none/loading failed state!\n");
        return FALSE;
    }
    m_retries++;
    return TRUE;
}

// vftable slot 29: a failed load / start is given up (event 1 / 3).
// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x00290C2C poke=0x4F000104:{0|0x100|0x100|0x100}
// PON_TEST: poke=0x4F000160:{4|4|9|8}
PON_FUNC(0x000D68A1) BOOL CNP3SampleInstance::playAbort() {
    u32 flags = m_flags;
    if (!(flags & FLAG_SETUP))
        return FALSE;
    s32 state = m_state;
    s32 event;
    if (state == STATE_LOAD_FAILED) {
        event = 1;
    } else if (state == STATE_START_FAILED) {
        event = 3;
    } else {
        RimTrace("CNP3SampleInstance::playAbort():  Abort attempted on Sample instance in state %i!\n", state);
        return FALSE;
    }
    m_flags = flags | FLAG_STOP;
    notify(event);
    return TRUE;
}

// ==== the audio manager's events =====================================================================

// Event 2: the voice started.
// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x00290C2C poke=0x4F000104:{0|0x100|0x500}
PON_FUNC(0x000D68DD) BOOL CNP3SampleInstance::onAudioMan2() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    m_retries = 1;
    m_state = STATE_PLAYING;
    notify(2);
    m_flags |= FLAG_PLAYING;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x00290C2C poke=0x4F000104:{0|0x100}
PON_FUNC(0x000D6909) BOOL CNP3SampleInstance::onAudioMan4() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    notify(4);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x00290C2C poke=0x4F000104:{0|0x100}
PON_FUNC(0x000D691D) BOOL CNP3SampleInstance::onAudioMan5() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    notify(5);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x00290C2C poke=0x4F000104:{0|0x100}
PON_FUNC(0x000D6931) BOOL CNP3SampleInstance::onAudioMan6() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    notify(6);
    return TRUE;
}

// Event 7: the voice stopped (event 7 after playing).
// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x00290C2C poke=0x4F000104:{0|0x100|0x500|0xFFFFFFFF}
PON_FUNC(0x000D6945) BOOL CNP3SampleInstance::onAudioMan7() {
    u32 flags = m_flags;
    if (!(flags & FLAG_SETUP))
        return FALSE;
    m_playState = -1;
    m_playVoice = -1;
    m_state = STATE_STOPPED;
    if (flags & FLAG_PLAYING)
        notify(7);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x00290C2C poke=0x4F000104:{0|0x100}
PON_FUNC(0x000D696F) BOOL CNP3SampleInstance::onAudioMan8() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    notify(8);
    return TRUE;
}

// Event 9: a voice is free again.
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000D6983) BOOL CNP3SampleInstance::onAudioMan9() {
    m_state = STATE_VOICE_FREE;
    return TRUE;
}

// ==== states (1/2) =======================================================================================

// STATE_LOAD_FAILED: waits for the stop request.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x200|0x100|0xFFFFFDFF}
PON_FUNC(0x000D698E) BOOL CNP3SampleInstance::stateLoadFailed() {
    if (m_flags & FLAG_STOP)
        m_state = STATE_UNLOADED;
    return TRUE;
}

// STATE_PLAYING: waits for the stop request.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x200|0x100|0xFFFFFDFF}
PON_FUNC(0x000D699F) BOOL CNP3SampleInstance::statePlaying() {
    if (m_flags & FLAG_STOP)
        m_state = STATE_PRE_STOPPING;
    return TRUE;
}

// STATE_START_FAILED: waits for the stop request.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x200|0x100|0xFFFFFDFF}
PON_FUNC(0x000D69B0) BOOL CNP3SampleInstance::stateStartFailed() {
    if (m_flags & FLAG_STOP)
        m_state = STATE_UNLOADING;
    return TRUE;
}

// The last state of all three instance classes (one folded body): done
// (event 9).
// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x00290C2C
PON_FUNC(0x000D69C1) BOOL CNP3SampleInstance::stateDone() {
    m_state = STATE_NONE;
    notify(9);
    return TRUE;
}

// ==== gains / pitches ======================================================================================

// PON_TEST: conv=thiscall args=float ret=int seeds=128 poke=0x4F000104:{0|0x100|0x100|0x100}
PON_FUNC(0x000D69D0) BOOL CNP3SampleInstance::setNativeGain(f32 gain) {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (gain < NP3_MIN_GAIN)
        gain = NP3_MIN_GAIN;
    else if (gain > 1.0f)
        gain = 1.0f;
    m_nativeGain = gain;
    return TRUE;
}

// PON_TEST: conv=thiscall args=float ret=int seeds=128 poke=0x4F000104:{0|0x100|0x100|0x100}
PON_FUNC(0x000D6A0B) BOOL CNP3SampleInstance::setAuxGain(f32 gain) {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (gain < NP3_MIN_GAIN)
        gain = NP3_MIN_GAIN;
    else if (gain > 1.0f)
        gain = 1.0f;
    m_auxGain = gain;
    return TRUE;
}

// PON_TEST: conv=thiscall args=float ret=int seeds=128 poke=0x4F000104:{0|0x100|0x100|0x100}
PON_FUNC(0x000D6A46) BOOL CNP3SampleInstance::setNativePitch(f32 pitch) {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (pitch < NP3_MIN_PITCH)
        pitch = NP3_MIN_PITCH;
    else if (pitch > NP3_MAX_PITCH)
        pitch = NP3_MAX_PITCH;
    m_nativePitch = pitch;
    return TRUE;
}

// PON_TEST: conv=thiscall args=float ret=int seeds=128 poke=0x4F000104:{0|0x100|0x100|0x100}
PON_FUNC(0x000D6A81) BOOL CNP3SampleInstance::setAuxPitch(f32 pitch) {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (pitch < NP3_MIN_PITCH)
        pitch = NP3_MIN_PITCH;
    else if (pitch > NP3_MAX_PITCH)
        pitch = NP3_MAX_PITCH;
    m_auxPitch = pitch;
    return TRUE;
}

// vftable slot 4: stops, updates until done, then resets (not the priority).
// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x00290C2C poke=0x4F000104:{0xFFFFFFFF|0x100|0x700}
// PON_TEST: poke=0x4F000160:{0|0|8|8} poke=0x002EB6A4:0x40800100 stub=0x000D7494:{1} out=0x000D7494:ecx@0x60:{0|8|0}
PON_FUNC(0x000D6ABC) BOOL CNP3SampleInstance::shutdown() {
    stop();
    while (m_state != STATE_NONE) {
        CSleeper::getInstance()->sleep(16666);
        update();
    }
    CNP3Instance::shutdown();
    m_flags &= ~(FLAG_SETUP | FLAG_STOP | FLAG_PLAYING);
    m_sample = -1;
    m_voice = -1;
    m_playVoice = -1;
    m_playState = -1;
    m_offset = -1;
    m_state = STATE_NONE;
    m_kind = 0;
    m_retries = 0;
    m_delay = 0;
    m_nativeGain = 1.0f;
    m_auxGain = 1.0f;
    m_nativePitch = 1.0f;
    m_auxPitch = 1.0f;
    return TRUE;
}

// ==== queueing =========================================================================================

// PON_TEST: conv=thiscall args=int ret=int use=si stub=0x000E9F2F:{0|1}
PON_FUNC(0x000D6B46) BOOL CNP3SampleInstance::enqueue(u32 sample) {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (m_playState == -1) {
        RimTrace("CNP3SampleInstance::enqueue():  Sample instance isn't playing yet -- can't enqueue this early!\n");
        return FALSE;
    }
    if (!CAudioManFront_EnqueueSample_000E9F2F(audioMan(), m_playState, sample)) {
        RimTrace("CNP3SampleInstance::enqueue():  Failed to enqueue Sample!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=si stub=0x000E9F4A:{0|1}
PON_FUNC(0x000D6B8D) BOOL CNP3SampleInstance::dequeue() {
    if (!(m_flags & FLAG_SETUP)) {
        RimTrace("CNP3SampleInstance::dequeue():  Sample instance not set up!\n");
        return FALSE;
    }
    if (m_playState == -1) {
        RimTrace("CNP3SampleInstance::dequeue():  Sample instance isn't playing yet -- can't dequeue this early!\n");
        return FALSE;
    }
    if (!CAudioManFront_DequeueSample_000E9F4A(audioMan(), m_playState)) {
        RimTrace("CNP3SampleInstance::dequeue():  Failed to dequeue Sample!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr ret=int use=si stub=0x000E9F65:{0|1}
PON_FUNC(0x000D6BD5) BOOL CNP3SampleInstance::getSampleQueued(u32* out) {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (m_playState == -1) {
        RimTrace("CNP3SampleInstance::getSampleQueued():  Sample instance isn't yet -- can't enqueue/dequeue this "
                 "early!\n");
        return FALSE;
    }
    if (!CAudioManFront_GetSampleQueued_000E9F65(audioMan(), m_playState, out)) {
        RimTrace("CNP3SampleInstance::getSampleQueued():  Failed to get PlayState's currently-queued Sample!\n");
        return FALSE;
    }
    return TRUE;
}

// vftable slot 5: the first pause pauses the play state.
// PON_TEST: conv=thiscall ret=int seeds=128 use=si poke=0x4F00010E:{0|0|3} stub=0x000E9ED9:{0|1|1}
// PON_TEST: stub=0x000D1E22:{0|1|1}
PON_FUNC(0x000D6C1C) BOOL CNP3SampleInstance::pause() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (m_pauseCount == 0 && m_playState != -1) {
        if (!CAudioManFront_PausePlayState_000E9ED9(audioMan(), m_playState)) {
            RimTrace("CNP3SampleInstance::pause():  Failed to pause PlayState!\n");
            return FALSE;
        }
    }
    if (!CNP3Instance::pause()) {
        RimTrace("CNP3SampleInstance::pause():  Failed to pause base!\n");
        return FALSE;
    }
    return TRUE;
}

// vftable slot 6: the last resume resumes the play state.
// PON_TEST: conv=thiscall args={0|1} ret=int seeds=128 use=si poke=0x4F00010E:{0|1|1|2} stub=0x000D1E32:{0|1|1|1}
// PON_TEST: out=0x000D1E32:ecx@0xC:{0x00000022|0x00010022} stub=0x000E9EF4:{0|1|1}
PON_FUNC(0x000D6C6F) BOOL CNP3SampleInstance::resume(BOOL all) {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (m_pauseCount == 0)
        return TRUE;
    if (!CNP3Instance::resume(all)) {
        RimTrace("CNP3SampleInstance::resume():  Failed to resume base!\n");
        return FALSE;
    }
    if (m_pauseCount == 0 && m_playState != -1) {
        if (!CAudioManFront_ResumePlayState_000E9EF4(audioMan(), m_playState, all)) {
            RimTrace("CNP3SampleInstance::resume():  Failed to resume PlayState!\n");
            return FALSE;
        }
    }
    return TRUE;
}

// ==== voice settings =====================================================================================

// 0..100; a change re-sorts CNP3's sample instances.
// PON_TEST: conv=thiscall args={0|50|100|101|-1|7} ret=int seeds=128 use=si poke=0x4F000174:{0|50|7}
// PON_TEST: poke=0x002EA6D8:0x40800100 stub=0x000E9C51:{0|1|1}
PON_FUNC(0x000D6CD1) BOOL CNP3SampleInstance::setPriority(s32 priority) {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (priority < 0 || priority > 100) {
        RimTrace("CNP3SampleInstance::setPriority():  Invalid priority %i\n", priority);
        return FALSE;
    }
    if (m_playVoice != -1) {
        if (!CAudioManFront_SetVoicePriority_000E9C51(audioMan(), m_playVoice, priority)) {
            RimTrace("CNP3SampleInstance::setPriority():  Failed to set Voice priority!\n");
            return FALSE;
        }
    }
    if (m_priority != priority) {
        m_priority = priority;
        np3()->onSampleInstanceChangedPriority(m_index);
    }
    return TRUE;
}

// vftable slot 31 ("setGain"): the voice gets the gain times the native (or,
// with `aux`, the aux) gain.
// PON_TEST: conv=thiscall args=float,{0|1|2} ret=int seeds=128 use=si poke=0x4F000180:{0x3F800000|0x3F000000}
// PON_TEST: poke=0x4F000184:{0x3E800000|0x3F7FFFFF} stub=0x000E9C6C:{0|1|1} stub=0x000D1FEB:{0|1|1}
PON_FUNC(0x000D6D4A) BOOL CNP3SampleInstance::setSampleGain(f32 gain, BOOL aux) {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (m_playVoice != -1) {
        f32 scale = aux == TRUE ? m_auxGain : m_nativeGain;
        if (!CAudioManFront_SetVoiceGain_000E9C6C(audioMan(), m_playVoice, scale * gain)) {
            RimTrace("CNP3SampleInstance::setGain():  Failed to set Voice gain!\n");
            return FALSE;
        }
    }
    if (!CNP3Instance::setGain(gain)) {
        RimTrace("CNP3SampleInstance::setGain():  Failed to set base!\n");
        return FALSE;
    }
    return TRUE;
}

// vftable slot 32 ("setPitch"): as setSampleGain, with the pitches.
// PON_TEST: conv=thiscall args=float,{0|1|2} ret=int seeds=128 use=si poke=0x4F000188:{0x3F800000|0x40000000}
// PON_TEST: poke=0x4F00018C:{0x3E800000|0x3F7FFFFF} stub=0x000E9C95:{0|1|1} stub=0x000D2022:{0|1|1}
PON_FUNC(0x000D6DD0) BOOL CNP3SampleInstance::setSamplePitch(f32 pitch, BOOL aux) {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (m_playVoice != -1) {
        f32 scale = aux == TRUE ? m_auxPitch : m_nativePitch;
        if (!CAudioManFront_SetVoicePitch_000E9C95(audioMan(), m_playVoice, scale * pitch)) {
            RimTrace("CNP3SampleInstance::setPitch():  Failed to set Voice pitch!\n");
            return FALSE;
        }
    }
    if (!CNP3Instance::setPitch(pitch)) {
        RimTrace("CNP3SampleInstance::setPitch():  Failed to set base!\n");
        return FALSE;
    }
    return TRUE;
}

// vftable slot 12 ("setReverbWetness").
// PON_TEST: conv=thiscall args=float ret=int seeds=128 use=si stub=0x000E9CBE:{0|1|1} stub=0x000D2059:{0|1|1}
PON_FUNC(0x000D6E56) BOOL CNP3SampleInstance::setPan(f32 wetness) {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (m_playVoice != -1) {
        if (!CAudioManFront_SetVoiceReverbWetness_000E9CBE(audioMan(), m_playVoice, wetness)) {
            RimTrace("CNP3SampleInstance::setReverbWetness():  Failed to set Voice reverb wetness!\n");
            return FALSE;
        }
    }
    if (!CNP3Instance::setPan(wetness)) {
        RimTrace("CNP3SampleInstance::setReverbWetness():  Failed to set base!\n");
        return FALSE;
    }
    return TRUE;
}

// vftable slot 14: positional instances only.
// PON_TEST: conv=thiscall args=ptr ret=int seeds=128 use=si stub=0x000E9CE7:{0|1|1} stub=0x000D1EBE:{0|1|1}
PON_FUNC(0x000D6EB4) BOOL CNP3SampleInstance::setPosition(const CAudioManVector* position) {
    u32 flags = m_flags;
    if (!(flags & FLAG_SETUP))
        return FALSE;
    if (!(flags & FLAG_POSITIONAL))
        return TRUE;
    if (m_playVoice != -1) {
        if (!CAudioManFront_SetVoicePosition_000E9CE7(audioMan(), m_playVoice, position)) {
            RimTrace("CNP3SampleInstance::setPosition():  Failed to set Voice position!\n");
            return FALSE;
        }
    }
    if (!CNP3Instance::setPosition(position)) {
        RimTrace("CNP3SampleInstance::setPosition():  Failed to set base!\n");
        return FALSE;
    }
    return TRUE;
}

// vftable slot 17: positional instances only; the voice gets the distances
// times the multiplier.
// PON_TEST: conv=thiscall args=float,float ret=int seeds=128 use=si poke=0x4F00012C:{0x3F800000|0x40000000|0x3E99999A}
// PON_TEST: stub=0x000E9D02:{0|1|1} stub=0x000D20C2:{0|1|1}
PON_FUNC(0x000D6F11) BOOL CNP3SampleInstance::setMinMaxDistance(f32 minDistance, f32 maxDistance) {
    u32 flags = m_flags;
    if (!(flags & FLAG_SETUP))
        return FALSE;
    if (!(flags & FLAG_POSITIONAL))
        return TRUE;
    if (m_playVoice != -1) {
        if (!CAudioManFront_SetVoiceMinMaxDistance_000E9D02(audioMan(), m_playVoice, m_distanceMultiplier * minDistance,
                                                            m_distanceMultiplier * maxDistance)) {
            RimTrace("CNP3SampleInstance::setMinMaxDistance():  Failed to set Voice min/max distance!\n");
            return FALSE;
        }
    }
    if (!CNP3Instance::setMinMaxDistance(minDistance, maxDistance)) {
        RimTrace("CNP3SampleInstance::setMinMaxDistance():  Failed to set base!\n");
        return FALSE;
    }
    return TRUE;
}

// vftable slot 19 ("setDopplerFactor"): positional instances only.
// PON_TEST: conv=thiscall args=float ret=int seeds=128 use=si stub=0x000E9D34:{0|1|1} stub=0x000D2122:{0|1|1}
PON_FUNC(0x000D6F9A) BOOL CNP3SampleInstance::setReverbMix(f32 doppler) {
    u32 flags = m_flags;
    if (!(flags & FLAG_SETUP))
        return FALSE;
    if (!(flags & FLAG_POSITIONAL))
        return TRUE;
    if (m_playVoice != -1) {
        if (!CAudioManFront_SetVoiceDopplerFactor_000E9D34(audioMan(), m_playVoice, doppler)) {
            RimTrace("CNP3SampleInstance::setDopplerFactor():  Failed to set Voice Doppler factor!\n");
            return FALSE;
        }
    }
    if (!CNP3Instance::setReverbMix(doppler)) {
        RimTrace("CNP3SampleInstance::setDopplerFactor():  Failed to set base!\n");
        return FALSE;
    }
    return TRUE;
}

// vftable slot 21. The voice gets the instance's current gains (those before
// this call), the base the new ones.
// PON_TEST: conv=thiscall args=float,float,float,float,float,float ret=int seeds=128 use=si
// PON_TEST: stub=0x000E9D5D:{0|1|1} stub=0x000D2154:{0|1|1}
PON_FUNC(0x000D6FFF) BOOL CNP3SampleInstance::setChannelGains(f32 g0, f32 g1, f32 g2, f32 g3, f32 g4, f32 g5) {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (m_playVoice != -1) {
        if (!CAudioManFront_SetVoiceChannelGains_000E9D5D(audioMan(), m_playVoice, m_channelGains[0], m_channelGains[1],
                                                          m_channelGains[2], m_channelGains[3], m_channelGains[4],
                                                          m_channelGains[5])) {
            RimTrace("CNP3SampleInstance::setChannelGains():  Failed to set Voice channel gains!\n");
            return FALSE;
        }
    }
    if (!CNP3Instance::setChannelGains(g0, g1, g2, g3, g4, g5)) {
        RimTrace("CNP3SampleInstance::setChannelGains():  Failed to set base!\n");
        return FALSE;
    }
    return TRUE;
}

// ==== the audio manager's events (2/2) ================================================================

// Event 0: the sample is captured (its callback is removed; event 0).
// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x00290C2C poke=0x4F000104:{0|0x100} poke=0x002EA6D8:0x40800100
PON_FUNC(0x000D70AD) BOOL CNP3SampleInstance::onAudioMan0() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    m_retries = 1;
    np3()->removeSampleCallback(m_sample, m_voice);
    m_voice = -1;
    m_state = STATE_LOADED;
    notify(0);
    return TRUE;
}

// Event 1: the sample capture failed.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100} poke=0x002EA6D8:0x40800100
PON_FUNC(0x000D70EF) BOOL CNP3SampleInstance::onAudioMan1() {
    CNP3* engine = np3();
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    engine->removeSampleCallback(m_sample, m_voice);
    m_voice = -1;
    m_sample = -1;
    engine->setSampleInstancesPlayingFailed();
    m_state = STATE_LOAD_FAILED;
    return TRUE;
}

// Event 3: the voice could not start.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100} poke=0x002EA6D8:0x40800100
PON_FUNC(0x000D7131) BOOL CNP3SampleInstance::onAudioMan3() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    m_playState = -1;
    m_playVoice = -1;
    np3()->setSampleInstancesPlayingFailed();
    m_state = STATE_START_FAILED;
    return TRUE;
}

// ==== states (2/2) =====================================================================================

// STATE_READY: captures the sample (the capture's flags from this instance's).
// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x00290C2C poke=0x002EA6D8:0x40800100 stub=0x000D0E37:{0|1|1}
// PON_TEST: poke=0x4F000104:{0x100|0x300|0x1F906|0x10900|0x5100|0xA102} poke=0x4F00010C:{0x1234|0x10077}
// PON_TEST: poke=0x4F00017C:{0|2|0x30003}
PON_FUNC(0x000D7162) BOOL CNP3SampleInstance::stateReady() {
    if (m_flags & FLAG_STOP) {
        m_state = STATE_DONE;
        return TRUE;
    }
    m_state = STATE_LOADING;
    CNP3* engine = np3();
    u32 flags = m_flags;
    if (!engine->captureSampleForSampleInstance(m_index, m_soundId, m_kind, m_offset, (flags >> 11) & 1,
                                                (flags >> 12) & 1, (flags >> 14) & 1, (flags >> 15) & 1,
                                                (flags >> 1) & 1, (flags >> 2) & 1, (flags >> 16) & 1, (u32)&m_sample,
                                                (u32)&m_voice)) {
        m_state = STATE_UNLOADED;
        notify(1);
        RimTrace("CNP3SampleInstance::stateReady():  Failed to request load of master Sample!\n");
    }
    return TRUE;
}

// STATE_PRE_STOPPING: releases the play state (stopped at once, event 7 after
// playing, without one or when the release fails).
// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x00290C2C poke=0x4F000104:{0x100|0x500|0x500}
// PON_TEST: poke=0x4F000170:{-1|5|5} poke=0x002EA6D8:0x40800100 stub=0x000CCA65:{0|1|1}
PON_FUNC(0x000D7207) BOOL CNP3SampleInstance::statePreStopping() {
    if (m_playState == -1) {
        m_state = STATE_STOPPED;
        if (m_flags & FLAG_PLAYING)
            notify(7);
    }
    if (!np3()->releasePlayState(m_playState)) {
        RimTrace("CNP3SampleInstance::statePreStopping():  Failed to release PlayState!\n");
        m_state = STATE_STOPPED;
        if (m_flags & FLAG_PLAYING)
            notify(7);
    } else {
        m_state = STATE_STOPPING;
    }
    return TRUE;
}

// STATE_UNLOADING: releases the sample.
// PON_TEST: conv=thiscall ret=int poke=0x4F000164:{-1|3|7} poke=0x002EA6D8:0x40800100 stub=0x000CC9F9:{0|1}
PON_FUNC(0x000D726C) BOOL CNP3SampleInstance::stateUnloading() {
    if (m_sample != -1) {
        if (!np3()->releaseSample(m_sample))
            RimTrace("CNP3SampleInstance::stateUnloading():  Failed to release master Sample!\n");
        m_sample = -1;
    }
    m_state = STATE_UNLOADED;
    return TRUE;
}

// The voice gets the instance's settings (positional ones only when
// positional).
// PON_TEST: conv=thiscall ret=int seeds=256 poke=0x4F000100:0x00290C2C poke=0x4F000104:{0x100|0x2100|0x2100}
// PON_TEST: stub=0x000D6CD1:{1|1|1|1|1|1|1|1|1|0} stub=0x000D6D4A:{1|1|1|1|1|1|1|1|0} stub=0x000D6DD0:{1|1|1|1|1|1|1|0}
// PON_TEST: stub=0x000D6E56:{1|1|1|1|1|1|0} stub=0x000D6FFF:{1|1|1|1|1|0} stub=0x000D6EB4:{1|1|1|1|0}
// PON_TEST: stub=0x000D6F11:{1|1|1|0} stub=0x000D6F9A:{1|1|0}
PON_FUNC(0x000D72A7) BOOL CNP3SampleInstance::setInitialSettings() {
    if (!setPriority(m_priority)) {
        RimTrace("CNP3SampleInstance::setInitialSettings():  Failed to set initial priority!\n");
        return FALSE;
    }
    if (!setSampleGain(m_gain, FALSE)) {
        RimTrace("CNP3SampleInstance::setInitialSettings():  Failed to set initial gain!\n");
        return FALSE;
    }
    if (!setSamplePitch(m_pitch, FALSE)) {
        RimTrace("CNP3SampleInstance::setInitialSettings():  Failed to set initial pitch!\n");
        return FALSE;
    }
    if (!setPan(m_pan)) {
        RimTrace("CNP3SampleInstance::setInitialSettings():  Failed to set initial reverb wetness!\n");
        return FALSE;
    }
    if (!setChannelGains(m_channelGains[0], m_channelGains[1], m_channelGains[2], m_channelGains[3], m_channelGains[4],
                         m_channelGains[5])) {
        RimTrace("CNP3SampleInstance::setInitialSettings():  Failed to set initial channel gains!\n");
        return FALSE;
    }
    if (m_flags & FLAG_POSITIONAL) {
        if (!setPosition(&m_position)) {
            RimTrace("CNP3SampleInstance::setInitialSettings():  Failed to set initial position!\n");
            return FALSE;
        }
        if (!setMinMaxDistance(m_minDistance, m_maxDistance)) {
            RimTrace("CNP3SampleInstance::setInitialSettings():  Failed to set initial min/max distance!\n");
            return FALSE;
        }
        if (!setReverbMix(m_reverbMix)) {
            RimTrace("CNP3SampleInstance::setInitialSettings():  Failed to set initial Doppler factor!\n");
            return FALSE;
        }
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000D73BC) CNP3SampleInstance::~CNP3SampleInstance() {
    CNP3SampleInstance::shutdown();
}

// STATE_LOADED: unless paused, captures a play state (voice): with both
// handles the voice gets the settings and starts, else it waits for a voice.
// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x4F000100:0x00290C2C poke=0x4F000104:{0x100|0x300|0x2100}
// PON_TEST: poke=0x4F00010E:{0|0|0|1} poke=0x002EA6D8:0x40800100 stub=0x000D0F98:{0|1|1|1|1}
// PON_TEST: poke=0x4F00016C:{3|-1|3} poke=0x4F000170:{5|5|-1} stub=0x000D72A7:{0|1}
PON_FUNC(0x000D73F4) BOOL CNP3SampleInstance::stateLoaded() {
    if (m_flags & FLAG_STOP) {
        m_state = STATE_UNLOADING;
        return TRUE;
    }
    CNP3* engine = np3();
    if (m_pauseCount != 0)
        return TRUE;
    u32 flags = m_flags;
    if (!engine->capturePlayState(m_index, m_sample, (flags >> 13) & 1, m_priority, &m_playVoice, &m_playState)) {
        m_state = STATE_UNLOADING;
        notify(3);
    } else if (m_playVoice != -1 && m_playState != -1) {
        setInitialSettings();
        m_state = STATE_STARTING;
    } else {
        m_state = STATE_WAITING;
    }
    return TRUE;
}

// vftable slot 27: the state machine runs until a handler fails or leaves the
// state as it was; a failure moves to STATE_PURGE (from STATE_PURGE: purged).
// Back at STATE_NONE the instance shuts down.
// PON_TEST: conv=thiscall ret=int seeds=256 poke=0x4F000100:0x00290C2C poke=0x4F000104:{0|0x100|0x100|0x100}
// PON_TEST: poke=0x4F000160:{0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|-1|0|16|12}
// PON_TEST: stub=0x000D7162:{0|1|1} out=0x000D7162:ecx@0x60:{16|1|16|2} stub=0x000D73F4:{0|1|1} stub=0x000D698E:{0|1|1}
// PON_TEST: stub=0x000D699F:{0|1|1} stub=0x000D69B0:{0|1|1} stub=0x000D7207:{0|1|1} stub=0x000D726C:{0|1|1}
// PON_TEST: stub=0x000D69C1:{0|1|1} out=0x000D69C1:ecx@0x60:0
PON_FUNC(0x000D7494) BOOL CNP3SampleInstance::update() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    BOOL done = FALSE;
    BOOL ok;
    do {
        s32 state = m_state;
        switch (state) {
        case STATE_NONE:
        case STATE_LOADING:
        case STATE_WAITING:
        case STATE_STARTING:
        case STATE_STOPPING:
            ok = TRUE;
            break;
        case STATE_READY:
            ok = stateReady();
            break;
        case STATE_LOADED:
            ok = stateLoaded();
            break;
        case STATE_LOAD_FAILED:
            ok = stateLoadFailed();
            break;
        case STATE_VOICE_FREE:
            m_state = STATE_LOADED;
            ok = TRUE;
            break;
        case STATE_PLAYING:
            ok = statePlaying();
            break;
        case STATE_START_FAILED:
            ok = stateStartFailed();
            break;
        case STATE_PRE_STOPPING:
            ok = statePreStopping();
            break;
        case STATE_STOPPED:
            m_state = STATE_UNLOADING;
            ok = TRUE;
            break;
        case STATE_UNLOADING:
            ok = stateUnloading();
            break;
        case STATE_UNLOADED:
            m_state = STATE_DONE;
            ok = TRUE;
            break;
        case STATE_DONE:
        case STATE_PURGE:
            ok = stateDone();
            break;
        default:
            RimTrace("CNP3SampleInstance::update():  Invalid state %i!\n", state);
            ok = FALSE;
            break;
        }
        if (!ok || state == m_state)
            done = TRUE;
    } while (!done);
    if (!ok) {
        RimTrace("CNP3SampleInstance::update():  Failed to update state!\n");
        if (m_state != STATE_PURGE) {
            m_state = STATE_PURGE;
        } else {
            RimTrace("CNP3SampleInstance::update():  Sample instance will be purged!\n");
            m_state = STATE_NONE;
        }
    }
    if (m_state == STATE_NONE)
        shutdown();
    return TRUE;
}
