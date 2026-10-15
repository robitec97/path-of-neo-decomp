// AudioManPlayStateBack.cpp - CAudioManPlayStateBack (see
// AudioManPlayStateBack.h), 0x000DFEEA-0x000E0503. One translation unit by its
// .rdata: the vftable (0x00295338) and its messages (0x00295360-0x00295977),
// between CAudioManPerformanceBack's messages and CAudioManVoiceBack's vftable.
// File name after the class (a hypothesis).
#include "NoisePilot3/unknown/AudioManPlayStateBack.h"

#include "NoisePilot3/unknown/AudioManBackViews.h"
#include "NoisePilot3/unknown/AudioManBankBack.h"
#include "NoisePilot3/unknown/Sleeper.h"
#include "unknown/RimTrace.h"

// ---- other translation units -------------------------------------------------------------
PON_REF(0x0002BEFB, &CSingleton<CSleeper>::create);
PON_REF(0x002EB6A4, &CSingleton<CSleeper>::s_instance);
PON_REF(0x000F0405, &CSleeper::sleep);
PON_REF(0x000EB946, &CAudioManPlayStateBack::requestStop);
PON_REF(0x000DD683, &CAudioManBankBack::getIsWaveLoaded);
PON_REF(0x000DDA67, &CAudioManBankBack::getVoice);
PON_REF(0x000E15A4, &CAudioManVoiceBack::pause);
PON_REF(0x000E15D9, &CAudioManVoiceBack::resume);
PON_REF(0x000E0992, &CAudioManVoiceBack::enqueue);
PON_REF(0x000E0AAE, &CAudioManVoiceBack::dequeue);
PON_REF(0x000E13F5, &CAudioManVoiceBack::play);
PON_REF(0x000E0755, &CAudioManVoiceBack::stop);

static inline CCourier* playStateCourier() {
    return &CSingleton<CAudioManBack>::getInstance()->m_courier;
}

// ---- test fixtures ---------------------------------------------------------------------------
// "ps": a back-end play state at `this` with the real vftable: index 2, wave
// 5, voice 3, front handle 9, set up or not; the bank at 0x40800100, the back
// end at 0x40900100 (its courier at +0x10), getVoice stubbed with the voice
// 0x40500100.
// PON_FIXTURE ps: poke=0x4F000100:0x00295338 poke=0x4F000104:{0x101|0x103|0x1|0x100}
// PON_FIXTURE ps: poke=0x4F000108:2 poke=0x4F00010C:5 poke=0x4F000110:3 poke=0x4F000118:9
// PON_FIXTURE ps: poke=0x0030ACC4:0x40800100 poke=0x0030ACD0:0x40900100 poke=0x002EB6A4:0x40700100
// PON_FIXTURE voice: stub=0x000DDA67:{0|1|1|1} out=0x000DDA67:1:{0x40500100}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000104:{0|0xFFFFFFFF}
PON_FUNC(0x000DFEEA) CAudioManPlayStateBack::CAudioManPlayStateBack() {
    m_flags &= ~(u32)FLAG_BACK_SETUP;
    m_frontHandle = -1;
    m_state = STATE_NONE;
}

// The base part, then shut down and, when the other play state is set up on
// the back end, set up the same way and copy its state.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr use=ps poke=0x40000104:{0|0x100|0x101}
// PON_TEST: stub=0x000DFFA0:{0|1|2}
PON_FUNC(0x000DFF08) CAudioManPlayStateBack& CAudioManPlayStateBack::operator=(const CAudioManPlayStateBack& other) {
    if (this != &other) {
        CAudioManPlayState::operator=(other);
        shutdown();
        if (other.m_flags & FLAG_BACK_SETUP) {
            if (setup(other.m_index, other.m_wave, other.m_voice, other.m_frontHandle) == TRUE)
                m_state = other.m_state;
            else
                RimTrace("CAudioManPlayStateBack::operator=():  Failed to setup this PlayState!\n");
        }
    }
    return *this;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100|0x100} poke=0x4F00011C:{0|0|2}
PON_FUNC(0x000DFF59) BOOL CAudioManPlayStateBack::play() {
    if (m_flags & FLAG_BACK_SETUP) {
        if (m_state == STATE_NONE) {
            m_state = STATE_READY;
            return TRUE;
        }
        RimTrace("CAudioManPlayStateBack::play():  PlayState is not in none state!\n");
    }
    return FALSE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100}
PON_FUNC(0x000DFF7A) BOOL CAudioManPlayStateBack::onStopped() {
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    m_state = STATE_STOPPED;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0x100|0x102}
PON_FUNC(0x000DFF8B) BOOL CAudioManPlayStateBack::statePlaying() {
    if ((u8)(m_flags & FLAG_STOP) == FLAG_STOP)
        m_state = STATE_PRE_STOPPING;
    return TRUE;
}

// Once, for a loaded wave: the base, then the front end's handle.
// PON_TEST: conv=thiscall args=int,int,int,int ret=int use=ps stub=0x000DD683:{0|1|1|1}
// PON_TEST: out=0x000DD683:1:{0|1|1} stub=0x000E331C:{0|1|1}
PON_FUNC(0x000DFFA0) BOOL CAudioManPlayStateBack::setup(s32 index, s32 wave, s32 voice, s32 frontHandle) {
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    BOOL loaded = FALSE;
    BOOL ok = FALSE;
    if (m_flags & FLAG_BACK_SETUP)
        return TRUE;
    const char* failure;
    if (!bank->getIsWaveLoaded(wave, &loaded)) {
        failure = "CAudioManPlayStateBack::setup():  Failed to determine if target Wave is loaded!\n";
    } else if (!loaded) {
        failure = "CAudioManPlayStateBack::setup():  Target Wave is not loaded!\n";
    } else {
        if (!CAudioManPlayState::setup(index, wave, voice)) {
            RimTrace("CAudioManPlayStateBack::setup():  Failed to setup base!\n");
            shutdown();
        } else {
            m_state = STATE_NONE;
            m_flags |= FLAG_BACK_SETUP;
            m_frontHandle = frontHandle;
            ok = TRUE;
        }
        return ok;
    }
    RimTrace(failure);
    return FALSE;
}

// Requests the stop and runs the back end (one 60 Hz frame apart) until the
// play state is back in the none state.
// PON_TEST: conv=thiscall ret=int use=ps poke=0x4F00011C:{0|0|3} stub=0x000DC658:{1} out=0x000DC658:*0x4F00011C:{0}
PON_FUNC(0x000E003C) BOOL CAudioManPlayStateBack::shutdown() {
    requestStop();
    while (m_state != STATE_NONE) {
        CSingleton<CSleeper>::getInstance()->sleep(16666);
        CSingleton<CAudioManBack>::getInstance()->update();
    }
    CAudioManPlayState::shutdown();
    m_frontHandle = -1;
    m_state = STATE_NONE;
    m_flags &= ~(u32)FLAG_BACK_SETUP;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=ps
PON_FUNC(0x000E0089) BOOL CAudioManPlayStateBack::onLooped() {
    CCourier* courier = playStateCourier();
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    courier->enqueuePacketBegin(CCourier::TYPE_NOTIFY, NP3_NOTIFY_PLAYSTATE_LOOPED);
    courier->enqueuePacketDataU32(m_frontHandle);
    courier->enqueuePacketEnd();
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=ps use=voice stub=0x000E15A4:{0|1}
PON_FUNC(0x000E00C7) BOOL CAudioManPlayStateBack::pause() {
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    CAudioManVoiceBack* voice = NULL;
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    if (!bank->getVoice(m_voice, &voice)) {
        RimTrace("CAudioManPlayStateBack::pause():  Could not retrieve PlayState's Voice!\n");
        return FALSE;
    }
    if (!voice->pause()) {
        RimTrace("CAudioManPlayStateBack::pause():  Failed to pause Voice!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=ps use=voice stub=0x000E15D9:{0|1}
PON_FUNC(0x000E011B) BOOL CAudioManPlayStateBack::resume() {
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    CAudioManVoiceBack* voice = NULL;
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    if (!bank->getVoice(m_voice, &voice)) {
        RimTrace("CAudioManPlayStateBack::resume():  Could not retrieve PlayState's Voice!\n");
        return FALSE;
    }
    if (!voice->resume()) {
        RimTrace("CAudioManPlayStateBack::resume():  Failed to resume Voice!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=ps use=voice poke=0x4F000114:{-1|-1|4} stub=0x000E0992:{0|1}
PON_FUNC(0x000E016F) BOOL CAudioManPlayStateBack::enqueue(s32 wave) {
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    CAudioManVoiceBack* voice = NULL;
    const char* failure;
    if (!(m_flags & FLAG_BACK_SETUP)) {
        failure = "CAudioManPlayStateBack::enqueue():  PlayState is not set up!\n";
    } else if (m_queuedWave != -1) {
        failure = "CAudioManPlayStateBack::enqueue():  Cannot enqueue more than one Wave at a time!\n";
    } else if (!bank->getVoice(m_voice, &voice)) {
        failure = "CAudioManPlayStateBack::enqueue():  Could not retrieve PlayState's Voice!\n";
    } else {
        if (!voice->enqueue(wave)) {
            RimTrace("CAudioManPlayStateBack::enqueue():  Could not enqueue Wave on Voice!\n");
            return FALSE;
        }
        m_queuedWave = wave;
        return TRUE;
    }
    RimTrace(failure);
    return FALSE;
}

// PON_TEST: conv=thiscall ret=int use=ps use=voice poke=0x4F000114:{4|4|-1} stub=0x000E0AAE:{0|1}
PON_FUNC(0x000E01EA) BOOL CAudioManPlayStateBack::dequeue() {
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    CAudioManVoiceBack* voice = NULL;
    const char* failure;
    if (!(m_flags & FLAG_BACK_SETUP)) {
        failure = "CAudioManPlayStateBack::dequeue():  Not set up!\n";
    } else if (m_queuedWave == -1) {
        failure = "CAudioManPlayStateBack::dequeue():  No Wave queued -- dequeue request ignored!\n";
    } else if (!bank->getVoice(m_voice, &voice)) {
        failure = "CAudioManPlayStateBack::dequeue():  Could not retrieve PlayState's Voice!\n";
    } else {
        if (!voice->dequeue())
            return FALSE;
        m_queuedWave = -1;
        return TRUE;
    }
    RimTrace(failure);
    return FALSE;
}

// PON_TEST: conv=thiscall ret=int use=ps
PON_FUNC(0x000E0251) BOOL CAudioManPlayStateBack::onPlayingQueued() {
    CCourier* courier = playStateCourier();
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    m_queuedWave = -1;
    courier->enqueuePacketBegin(CCourier::TYPE_NOTIFY, NP3_NOTIFY_PLAYING_QUEUED);
    courier->enqueuePacketDataU32(m_frontHandle);
    courier->enqueuePacketEnd();
    return TRUE;
}

// Starts the wave on the voice and tells the front end: playing (with the
// index) or failed (the play state forgets its front end and finishes).
// PON_TEST: conv=thiscall ret=int use=ps use=voice stub=0x000E13F5:{0|1}
PON_FUNC(0x000E0293) BOOL CAudioManPlayStateBack::stateReady() {
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    CAudioManVoiceBack* voice = NULL;
    CCourier* courier = playStateCourier();
    if (!bank->getVoice(m_voice, &voice)) {
        RimTrace("CAudioManPlayStateBack::stateReady():  Could not retrieve PlayState's Voice!\n");
        return FALSE;
    }
    if (!voice->play(m_wave, m_index)) {
        courier->enqueuePacketBegin(CCourier::TYPE_NOTIFY, NP3_NOTIFY_PLAYSTATE_FAILED);
        courier->enqueuePacketDataU32(m_frontHandle);
        courier->enqueuePacketEnd();
        m_frontHandle = -1;
        m_state = STATE_DONE;
    } else {
        courier->enqueuePacketBegin(CCourier::TYPE_NOTIFY, NP3_NOTIFY_PLAYSTATE_PLAYING);
        courier->enqueuePacketDataU32s(2, m_frontHandle, m_index);
        courier->enqueuePacketEnd();
        m_state = STATE_PLAYING;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=ps use=voice stub=0x000E0755:{0|1}
PON_FUNC(0x000E0343) BOOL CAudioManPlayStateBack::statePreStopping() {
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    CAudioManVoiceBack* voice = NULL;
    if (!bank->getVoice(m_voice, &voice)) {
        RimTrace("CAudioManPlayStateBack::statePreStopping():  Could not retrieve PlayState's Voice!\n");
        return FALSE;
    }
    if (!voice->stop()) {
        RimTrace("CAudioManPlayStateBack::statePreStopping():  Failed to stop Voice!\n");
        return FALSE;
    }
    m_state = STATE_STOPPING;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=ps
PON_FUNC(0x000E0398) BOOL CAudioManPlayStateBack::stateStopped() {
    CCourier* courier = playStateCourier();
    courier->enqueuePacketBegin(CCourier::TYPE_NOTIFY, NP3_NOTIFY_PLAYSTATE_STOPPED);
    courier->enqueuePacketDataU32(m_frontHandle);
    courier->enqueuePacketEnd();
    m_state = STATE_DONE;
    return TRUE;
}

// Shuts down (its own shutdown(), directly), then the base.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000E03D3) CAudioManPlayStateBack::~CAudioManPlayStateBack() {
    shutdown();
}

// Runs the state handlers until the state stops changing or one fails; a
// failure moves the play state to purge (or, when it already was there, to
// none). A play state in the none state without a front end shuts down.
// PON_TEST: conv=thiscall ret=int seeds=256 use=ps poke=0x4F00011C:{0|1|2|3|4|5|6|7|8|-1}
// PON_TEST: poke=0x4F000118:{9|-1} stub=0x000E0293:{0|1} stub=0x000DFF8B:{0|1} stub=0x000E0343:{0|1}
// PON_TEST: stub=0x000E0398:{0|1} out=0x000E0293:ecx@0x1C:{2|1|7} out=0x000DFF8B:ecx@0x1C:{3|2}
// PON_TEST: out=0x000E0343:ecx@0x1C:{4|3} out=0x000E0398:ecx@0x1C:{6|5}
PON_FUNC(0x000E040B) BOOL CAudioManPlayStateBack::update() {
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    BOOL done = FALSE;
    BOOL ok;
    do {
        s32 state = m_state;
        switch (state) {
        case STATE_NONE:
        case STATE_STOPPING:
            ok = TRUE;
            break;
        case STATE_READY:
            ok = stateReady();
            break;
        case STATE_PLAYING:
            ok = statePlaying();
            break;
        case STATE_PRE_STOPPING:
            ok = statePreStopping();
            break;
        case STATE_STOPPED:
            ok = stateStopped();
            break;
        case STATE_DONE:
        case STATE_PURGE:
            m_state = STATE_NONE;
            ok = TRUE;
            break;
        default:
            RimTrace("CAudioManPlayStateBack::update():  Invalid state %i!\n", state);
            ok = FALSE;
            break;
        }
        if (!ok || state == m_state)
            done = TRUE;
    } while (!done);
    if (!ok) {
        RimTrace("CAudioManPlayStateBack::update():  Failed to update state!\n");
        if (m_state != STATE_PURGE) {
            m_state = STATE_PURGE;
        } else {
            RimTrace("CAudioManPlayStateBack::update():  PlayState will be purged!\n");
            m_state = STATE_NONE;
        }
    }
    if (m_state == STATE_NONE && m_frontHandle == -1)
        shutdown();
    return TRUE;
}
