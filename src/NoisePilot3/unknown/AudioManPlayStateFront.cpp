// AudioManPlayStateFront.cpp - CAudioManPlayStateFront (0x000EB7AB-0x000EBFC5,
// between CAudioManPerformanceFront's file and CAudioManVoiceFront's). See
// AudioManPlayStateFront.h. Performance commands sent to the back end (type 2):
// 0 play (handle, wave, voice, paused), 1 stop, 2 release, 3 pause, 4 resume,
// 5 enqueue (handle, wave), 6 dequeue; each with the back end's handle.
#include "NoisePilot3/unknown/AudioManPlayStateFront.h"

#include "NoisePilot3/unknown/AudioManBankFront.h"
#include "NoisePilot3/unknown/AudioManFront.h"
#include "NoisePilot3/unknown/Sleeper.h"
#include "unknown/RimTrace.h"

// ---- other translation units -------------------------------------------------------------
PON_REF(0x000E32B4, &CAudioManPlayState::operator=);
PON_REF(0x000E3304, &CAudioManPlayState::operator==);
PON_REF(0x000E331C, &CAudioManPlayState::setup);
PON_REF(0x000E3347, &CAudioManPlayState::shutdown);
PON_REF(0x000CB5B9, &CSingleton<CAudioManFront>::create);
PON_REF(0x0030ACA8, &CSingleton<CAudioManFront>::s_instance);
PON_REF(0x000E9AC8, &CSingleton<CAudioManBankFront>::create);
PON_REF(0x0030ACE0, &CSingleton<CAudioManBankFront>::s_instance);
PON_REF(0x000E40F8, &CAudioManBankFront::getWave);
PON_REF(0x000E664C, &CAudioManBankFront::releaseVoice);
// The performance file's out-of-line copy of the inline getIsPlaying().
PON_REF(0x000EA6D9, &CAudioManPlayStateFront::getIsPlaying);

// One frame at 60 Hz, in microseconds (shutdown() polls update() at this rate).
#define AUDIOMAN_POLL_US 16666

// ---- test fixtures -----------------------------------------------------------------------
// "ps": a CAudioManPlayStateFront at `this` (front set up or not, stop / pause
// pending flags), handle 4, wave 6, voice 7 or none, a queued wave or none, in
// some state, with the back end's handle or none, paused or not, a callback or none.
// PON_FIXTURE ps: poke=0x4F000100:0x0029A108 poke=0x4F000104:{0x01|0x101|0x103|0x301|0x303|0x100}
// PON_FIXTURE ps: poke=0x4F000108:4 poke=0x4F00010C:6 poke=0x4F000110:{7|0xFFFFFFFF} poke=0x4F000114:{0xFFFFFFFF|9}
// PON_FIXTURE ps: poke=0x4F00011C:{0xFFFFFFFF|0x55} poke=0x4F000120:{0|1|2} poke=0x4F000124:{0|1|2}
// PON_FIXTURE ps: poke=0x4F000128:{0|3} poke=0x4F00012C:{0|0x00402000} poke=0x4F000130:0x111 poke=0x4F000134:0x222
// "states": every state value, and a few invalid ones.
// PON_FIXTURE states: poke=0x4F000118:{0|1|2|3|4|5|6|7|8|9|0xFFFFFFFF}
// "front": the audio manager front end's instance (its courier at 0x40810110)
// and the bank's; getWave() finds a wave at 0x40500100 (back-end handle 0x1234 or
// 0x7FFF0010) or fails.
// PON_FIXTURE front: poke=0x0030ACA8:0x40810100 poke=0x0030ACE0:0x40820100
// PON_FIXTURE front: stub=0x000E40F8:{0|1|1|1} out=0x000E40F8:1:0x40500100 poke=0x40500118:{0x1234|0x7FFF0010}

// PON_TEST: conv=thiscall args={0|1|2|0x101} ret=void poke=0x4F000104:{0|0x200|0x2FF|0xFFFFFFFF}
PON_FUNC(0x000EB7AB) void CAudioManPlayStateFront::setIsPausePending(BOOL on) {
    if (on == 1)
        m_flags |= FLAG_PAUSE_PENDING;
    else
        m_flags &= ~FLAG_PAUSE_PENDING;
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000104:{0|0x100|0x3FF|0xFFFF}
PON_FUNC(0x000EB7C1) CAudioManPlayStateFront::CAudioManPlayStateFront() {
    m_flags &= ~(FLAG_FRONT_SETUP | FLAG_PAUSE_PENDING);
    m_backHandle = -1;
    m_callback = NULL;
    m_user1 = 0;
    m_user2 = 0;
    m_state = STATE_NONE;
    m_pauseCount = 0;
    m_playAttempts = 0;
    m_loopCount = 0;
}

// PON_TEST: conv=thiscall args={0x40100100|0x4F000100} ret=ptr use=ps use=states
// PON_TEST: poke=0x40100100:0x0029A108 poke=0x40100104:{0|0x101|0x301|0x100} poke=0x40100108:2
// PON_TEST: poke=0x4010010C:3 poke=0x40100110:5 poke=0x40100118:3 poke=0x4010011C:0x66 poke=0x40100120:1
// PON_TEST: poke=0x40100124:2 poke=0x40100128:3 poke=0x4010012C:0x00403000 poke=0x40100130:8 poke=0x40100134:9
// PON_TEST: stub=0x000EB89C:{0|1|1|2}
PON_FUNC(0x000EB7F2) CAudioManPlayStateFront& CAudioManPlayStateFront::operator=(const CAudioManPlayStateFront& other) {
    if (this != &other) {
        CAudioManPlayState::operator=(other);
        shutdown();
        if (other.m_flags & FLAG_FRONT_SETUP) {
            if (setup(other.m_index, other.m_wave, other.m_voice, other.m_callback, other.m_user1, other.m_user2) == 1) {
                setIsPausePending((other.m_flags >> 9) & 1);
                m_state = other.m_state;
                m_backHandle = other.m_backHandle;
                m_pauseCount = other.m_pauseCount;
                m_playAttempts = other.m_playAttempts;
                m_loopCount = other.m_loopCount;
            } else {
                RimTrace("CAudioManPlayStateFront::operator=():  Failed to setup this PlayState!\n");
            }
        }
    }
    return *this;
}

// PON_TEST: conv=thiscall args=0x40100100 ret=int stub=0x000E3304:{0|1|1|2}
// PON_TEST: poke=0x4F000104:{0|0x100|0x1FF} poke=0x40100104:{0|0x100|0x3FE}
PON_FUNC(0x000EB872) BOOL CAudioManPlayStateFront::operator==(const CAudioManPlayStateFront& other) {
    if (CAudioManPlayState::operator==(other) == 1 && !((other.m_flags ^ m_flags) & FLAG_FRONT_SETUP))
        return TRUE;
    return FALSE;
}

// PON_TEST: conv=thiscall args=int,int,int,ptr,int,int ret=int use=ps stub=0x000E331C:{0|1|1}
PON_FUNC(0x000EB89C) BOOL CAudioManPlayStateFront::setup(s32 index, s32 wave, s32 voice, Callback callback, u32 user1,
                                                         u32 user2) {
    BOOL result = FALSE;
    if (m_flags & FLAG_FRONT_SETUP)
        return TRUE;
    if (CAudioManPlayState::setup(index, wave, voice)) {
        m_backHandle = -1;
        m_callback = callback;
        m_user1 = user1;
        m_user2 = user2;
        m_flags = (m_flags & ~FLAG_PAUSE_PENDING) | FLAG_FRONT_SETUP;
        m_state = STATE_NONE;
        m_pauseCount = 0;
        m_playAttempts = 0;
        m_loopCount = 0;
        result = TRUE;
    } else {
        RimTrace("CAudioManPlayStateFront::setup():  Failed to setup base!\n");
        shutdown();
    }
    return result;
}

// PON_TEST: conv=thiscall ret=int use=ps use=states stub=0x000EA6D9:{0|1}
PON_FUNC(0x000EB921) BOOL CAudioManPlayStateFront::play() {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    if (!getIsPlaying()) {
        m_playAttempts++;
        m_state = STATE_READY;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=ps
PON_FUNC(0x000EB946) BOOL CAudioManPlayStateFront::stop() {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    m_flags |= FLAG_STOP;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=ps use=states
PON_FUNC(0x000EB95B) BOOL CAudioManPlayStateFront::statePlaying() {
    if ((m_flags & FLAG_STOP) == FLAG_STOP)
        m_state = STATE_STOP;
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=ps
PON_FUNC(0x000EB970) BOOL CAudioManPlayStateFront::notify(s32 event) {
    if (m_callback)
        m_callback(event, m_index, m_user1, m_user2);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=ps use=states
PON_FUNC(0x000EB98F) BOOL CAudioManPlayStateFront::onFailed() {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    m_flags &= ~FLAG_PAUSE_PENDING;
    m_state = STATE_DONE;
    notify(EVENT_FAILED);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=ps use=states
PON_FUNC(0x000EB9B4) BOOL CAudioManPlayStateFront::onStopped() {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    m_state = STATE_STOPPED;
    notify(EVENT_STOPPED);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=ps
PON_FUNC(0x000EB9CF) BOOL CAudioManPlayStateFront::onLooped() {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    m_loopCount++;
    notify(EVENT_LOOPED);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=ps
PON_FUNC(0x000EB9E6) BOOL CAudioManPlayStateFront::onEnqueueFailed() {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    RimTrace("CAudioManPlayStateFront::onEnqueueFailed():  Playstate %u failed to enqueue Wave %u!\n", m_index,
             m_queuedWave);
    m_queuedWave = -1;
    notify(EVENT_ENQUEUE_FAILED);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=ps
PON_FUNC(0x000EBA18) BOOL CAudioManPlayStateFront::onPlayingQueued() {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    m_queuedWave = -1;
    notify(EVENT_PLAYING_QUEUED);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=ps
PON_FUNC(0x000EBA30) BOOL CAudioManPlayStateFront::onDequeued() {
    if (!(m_flags & FLAG_FRONT_SETUP)) {
        RimTrace("CAudioManPlayStateFront::onDequeued():  Playstate %u dequeued Wave %u, but already shut down!\n",
                 m_index, m_queuedWave);
        return FALSE;
    }
    m_queuedWave = -1;
    notify(EVENT_DEQUEUED);
    return TRUE;
}

// Stops the play state, runs update() until it is back in STATE_NONE, tells
// the back end to release it and gives its voice back to the bank. The update
// stub ends the wait by clearing the state.
// PON_TEST: conv=thiscall ret=int use=ps use=states use=front
// PON_TEST: out=0x000EBECF:ecx@0x18:0 poke=0x002EB6A4:0x40830100
PON_FUNC(0x000EBA5B) BOOL CAudioManPlayStateFront::shutdown() {
    CAudioManBankFront* bank = CAudioManBankFront::getInstance();
    stop();
    while (m_state != STATE_NONE) {
        CSleeper::getInstance()->sleep(AUDIOMAN_POLL_US);
        update();
    }
    if (m_backHandle != -1) {
        CCourier* courier = &CAudioManFront::getInstance()->m_courier;
        courier->enqueuePacketBegin(AUDIOMAN_CMD_PERFORMANCE, 2);
        courier->enqueuePacketDataU32(m_backHandle);
        courier->enqueuePacketEnd();
        m_backHandle = -1;
    }
    if (m_voice != -1)
        bank->releaseVoice(m_voice);
    m_wave = -1;
    CAudioManPlayState::shutdown();
    m_flags &= ~(FLAG_FRONT_SETUP | FLAG_PAUSE_PENDING);
    m_callback = NULL;
    m_user1 = 0;
    m_user2 = 0;
    m_state = STATE_NONE;
    m_pauseCount = 0;
    m_playAttempts = 0;
    m_loopCount = 0;
    return TRUE;
}

// The first pause is sent to the back end if the play state is playing, or
// remembered if its play request is still on the way.
// PON_TEST: conv=thiscall ret=int seeds=256 use=ps use=states use=front stub=0x000EA6D9:{0|1|1|2}
PON_FUNC(0x000EBB0E) BOOL CAudioManPlayStateFront::pause() {
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    u32 flags = m_flags;
    if (!(flags & FLAG_FRONT_SETUP))
        return FALSE;
    if (m_pauseCount == 0) {
        if (getIsPlaying() == 1) {
            courier->enqueuePacketBegin(AUDIOMAN_CMD_PERFORMANCE, 3);
            courier->enqueuePacketDataU32(m_backHandle);
            courier->enqueuePacketEnd();
        } else if (m_state == STATE_STARTING) {
            m_flags = flags | FLAG_PAUSE_PENDING;
        }
    }
    m_pauseCount++;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|2} ret=int seeds=256 use=ps use=states use=front stub=0x000EA6D9:{0|1|1|2}
PON_FUNC(0x000EBB79) BOOL CAudioManPlayStateFront::resume(BOOL all) {
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    u32 flags = m_flags;
    if (!(flags & FLAG_FRONT_SETUP))
        return FALSE;
    if (m_pauseCount == 0)
        return TRUE;
    if (all == 1)
        m_pauseCount = 1;
    if (m_pauseCount == 1) {
        if (getIsPlaying() == 1) {
            courier->enqueuePacketBegin(AUDIOMAN_CMD_PERFORMANCE, 4);
            courier->enqueuePacketDataU32(m_backHandle);
            courier->enqueuePacketEnd();
        } else if (m_state == STATE_STARTING) {
            m_flags = flags & ~FLAG_PAUSE_PENDING;
        }
    }
    m_pauseCount--;
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=ps use=front stub=0x000EA6D9:{0|1|1|2}
PON_FUNC(0x000EBBFC) BOOL CAudioManPlayStateFront::enqueue(s32 wave) {
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    CAudioManWaveFront* target = NULL;
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    if (m_queuedWave != -1) {
        RimTrace("CAudioManPlayStateFront::enqueue():  Cannot enqueue more than one Wave at a time!\n");
        return FALSE;
    }
    if (!CAudioManBankFront::getInstance()->getWave(wave, &target)) {
        RimTrace("CAudioManPlayStateFront::enqueue():  Failed to get target Wave!\n");
        return FALSE;
    }
    m_queuedWave = wave;
    if (getIsPlaying() == 1) {
        courier->enqueuePacketBegin(AUDIOMAN_CMD_PERFORMANCE, 5);
        courier->enqueuePacketDataU32s(2, m_backHandle, (u32)(u16)target->m_backHandle);
        courier->enqueuePacketEnd();
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=ps use=front
PON_FUNC(0x000EBC9E) BOOL CAudioManPlayStateFront::dequeue() {
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    if (!(m_flags & FLAG_FRONT_SETUP)) {
        RimTrace("CAudioManPlayStateFront::dequeue():  Not set up!\n");
        return FALSE;
    }
    if (m_queuedWave == -1) {
        RimTrace("CAudioManPlayStateFront::dequeue():  No Wave queued -- dequeue request ignored!\n");
    } else {
        courier->enqueuePacketBegin(AUDIOMAN_CMD_PERFORMANCE, 6);
        courier->enqueuePacketDataU32(m_backHandle);
        courier->enqueuePacketEnd();
    }
    return TRUE;
}

// The back end started playing: sends the queued wave and a pause that came
// while the play request was on the way.
// PON_TEST: conv=thiscall args=int ret=int use=ps use=states use=front
PON_FUNC(0x000EBCFA) BOOL CAudioManPlayStateFront::onPlaying(s32 backHandle) {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    m_backHandle = backHandle;
    m_playAttempts = 1;
    m_state = STATE_PLAYING;
    notify(EVENT_PLAYING);
    if (m_queuedWave != -1) {
        CCourier* courier = &CAudioManFront::getInstance()->m_courier;
        CAudioManWaveFront* queued = NULL;
        if (!CAudioManBankFront::getInstance()->getWave(m_queuedWave, &queued)) {
            m_queuedWave = -1;
            RimTrace("CAudioManPlayStateFront::onPlaying():  Failed to get queued Wave!\n");
            return FALSE;
        }
        courier->enqueuePacketBegin(AUDIOMAN_CMD_PERFORMANCE, 5);
        courier->enqueuePacketDataU32s(2, m_backHandle, (u32)(u16)queued->m_backHandle);
        courier->enqueuePacketEnd();
    }
    if (m_flags & FLAG_PAUSE_PENDING) {
        CCourier* courier = &CAudioManFront::getInstance()->m_courier;
        courier->enqueuePacketBegin(AUDIOMAN_CMD_PERFORMANCE, 3);
        courier->enqueuePacketDataU32(m_backHandle);
        courier->enqueuePacketEnd();
        m_flags &= ~FLAG_PAUSE_PENDING;
    }
    return TRUE;
}

// Sends the play request: handle, the wave's back-end handle, voice, paused.
// PON_TEST: conv=thiscall ret=int use=ps use=states use=front
PON_FUNC(0x000EBDD6) BOOL CAudioManPlayStateFront::stateReady() {
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    CAudioManWaveFront* target = NULL;
    if (!CAudioManBankFront::getInstance()->getWave(m_wave, &target)) {
        RimTrace("CAudioManPlayStateFront::stateReady():  Failed to get target Wave!\n");
        return FALSE;
    }
    courier->enqueuePacketBegin(AUDIOMAN_CMD_PERFORMANCE, 0);
    courier->enqueuePacketDataU32s(4, m_index, (u32)(u16)target->m_backHandle, m_voice, (u32)(m_pauseCount != 0));
    courier->enqueuePacketEnd();
    m_state = STATE_STARTING;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=ps use=states use=front
PON_FUNC(0x000EBE5C) BOOL CAudioManPlayStateFront::stateStop() {
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    courier->enqueuePacketBegin(AUDIOMAN_CMD_PERFORMANCE, 1);
    courier->enqueuePacketDataU32(m_backHandle);
    courier->enqueuePacketEnd();
    m_state = STATE_STOPPING;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void use=ps
PON_FUNC(0x000EBE97) CAudioManPlayStateFront::~CAudioManPlayStateFront() {
    shutdown();
}

// Runs the state handlers until the state settles; a failure moves the play
// state to STATE_FAILED, a second one purges it. A play state back in
// STATE_NONE is shut down. The handlers are stubbed; the state-setting ones
// write their next state.
// PON_TEST: conv=thiscall ret=int seeds=256 use=ps use=states
// PON_TEST: stub=0x000EBDD6:{0|1|1} out=0x000EBDD6:ecx@0x18:{2|2|8} stub=0x000EB95B:{0|1|1} out=0x000EB95B:ecx@0x18:{3|4|3}
// PON_TEST: stub=0x000EBE5C:{0|1|1} out=0x000EBE5C:ecx@0x18:{5|5|4}
PON_FUNC(0x000EBECF) BOOL CAudioManPlayStateFront::update() {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    BOOL done = FALSE;
    BOOL result;
    do {
        u32 state = m_state;
        switch (state) {
        case STATE_READY:
            result = stateReady();
            break;
        case STATE_PLAYING:
            result = statePlaying();
            break;
        case STATE_STOP:
            result = stateStop();
            break;
        case STATE_STOPPED:
            m_state = STATE_DONE;
            result = TRUE;
            break;
        case STATE_DONE:
        case STATE_FAILED:
            m_state = STATE_NONE;
            result = TRUE;
            break;
        case STATE_NONE:
        case STATE_STARTING:
        case STATE_STOPPING:
            result = TRUE;
            break;
        default:
            RimTrace("CAudioManPlayStateFront::update():  Invalid state %i!\n", state);
            result = FALSE;
            break;
        }
        if (!result || state == m_state)
            done = TRUE;
    } while (!done);
    if (!result) {
        RimTrace("CAudioManPlayStateFront::update():  Failed to update state!\n");
        if (m_state != STATE_FAILED) {
            m_state = STATE_FAILED;
        } else {
            RimTrace("CAudioManPlayStateFront::update():  PlayState will be purged!\n");
            m_state = STATE_NONE;
        }
    }
    if (m_state == STATE_NONE)
        shutdown();
    return TRUE;
}
