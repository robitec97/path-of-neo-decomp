// AudioManWaveFront.cpp - CAudioManWaveFrontCallback's copy and comparison and
// CAudioManWaveFront (0x000ED3FC-0x000ED8A7, between CAudioManVoiceFront's file
// and Courier.cpp). See AudioManWaveFront.h.
#include "NoisePilot3/unknown/AudioManWaveFront.h"

#include "NoisePilot3/unknown/AudioManBankFront.h"
#include "NoisePilot3/unknown/AudioManFront.h"
#include "NoisePilot3/unknown/Sleeper.h"
#include "unknown/RimTrace.h"

// ---- other translation units -------------------------------------------------------------
// (The base class's members called here are defined in AudioManWave.cpp; taking the
// address of a virtual member would bind a vcall thunk, not the member.)
PON_REF(0x000CB5B9, &CSingleton<CAudioManFront>::create);
PON_REF(0x0030ACA8, &CSingleton<CAudioManFront>::s_instance);
PON_REF(0x000E9AC8, &CSingleton<CAudioManBankFront>::create);
PON_REF(0x0030ACE0, &CSingleton<CAudioManBankFront>::s_instance);
PON_REF(0x000E5B6E, &CAudioManBankFront::notifyWaveCallbacks);

// One frame at 60 Hz, in microseconds (shutdown() polls update() at this rate).
#define AUDIOMAN_POLL_US 16666

// ---- test fixtures -----------------------------------------------------------------------
// "wave": a CAudioManWaveFront at `this` (front set up or not, base flags with
// some attributes), file 3 / sample 7, handle 5, offset 0x800, in some state,
// with or without users and load attempts.
// PON_FIXTURE wave: poke=0x4F000100:0x0029A9A0 poke=0x4F000104:{0x01|0x101|0x10F|0x1F3|0x301}
// PON_FIXTURE wave: poke=0x4F000108:0x00070003 poke=0x4F00010C:5 poke=0x4F000110:0x800
// PON_FIXTURE wave: poke=0x4F000118:{0xFFFFFFFF|0x1234|0x56789ABC} poke=0x4F00011C:{0|0x10000|0x20001|0xFFFF|0x2}
// PON_FIXTURE wave: poke=0x4F000120:{0|0x1234}
// "states": every state value, and a few invalid ones.
// PON_FIXTURE states: poke=0x4F000114:{0|1|2|3|4|5|6|7|8|0xFFFFFFFF}
// "front": the audio manager front end's instance (its courier at 0x40810110)
// and the bank's.
// PON_FIXTURE front: poke=0x0030ACA8:0x40810100 poke=0x0030ACE0:0x40820100

// PON_TEST: conv=thiscall args={0x4F000100|0x40100100} ret=ptr
// PON_TEST: poke=0x40100100:0x11223344 poke=0x40100104:0x00402000 poke=0x40100108:7 poke=0x4010010C:0x99
PON_FUNC(0x000ED3FC) CAudioManWaveFrontCallback& CAudioManWaveFrontCallback::operator=(const CAudioManWaveFrontCallback& other) {
    if (this != &other) {
        m_waveId = other.m_waveId;
        m_callback = other.m_callback;
        m_user1 = other.m_user1;
        m_user2 = other.m_user2;
    }
    return *this;
}

// PON_TEST: conv=thiscall args=0x40100100 ret=int seeds=256
// PON_TEST: poke=0x4F000100:{0x11223344|0x11223344|0x11223344|0x11223344|5} poke=0x4F000104:{0x00402000|0x00402000|0x00402000|9}
// PON_TEST: poke=0x4F000108:{7|7|7|8} poke=0x4F00010C:{0x99|0x99|0x98}
// PON_TEST: poke=0x40100100:0x11223344 poke=0x40100104:0x00402000 poke=0x40100108:7 poke=0x4010010C:0x99
PON_FUNC(0x000ED41F) BOOL CAudioManWaveFrontCallback::operator==(const CAudioManWaveFrontCallback& other) {
    return m_waveId == other.m_waveId && m_callback == other.m_callback && m_user1 == other.m_user1 &&
           m_user2 == other.m_user2;
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000104:{0|0x100|0x1FF|0xFFFF}
PON_FUNC(0x000ED44B) CAudioManWaveFront::CAudioManWaveFront() {
    m_flags &= ~FLAG_FRONT_SETUP;
    m_backHandle = -1;
    m_state = STATE_NONE;
    m_users = 0;
    m_loadAttempts = 0;
    m_channels = 0;
}

// Copies the base, shuts this wave down and, if the other is set up, sets
// this one up from it (the attributes from its flag bits) and copies the
// front end's state.
// PON_TEST: conv=thiscall args={0x40100100|0x4F000100} ret=ptr use=wave use=states
// PON_TEST: poke=0x40100100:0x0029A9A0 poke=0x40100104:{0x0|0x1FF|0x155|0x1AB} poke=0x40100108:0x00090002
// PON_TEST: poke=0x4010010C:{3|0xFFFFFFFF} poke=0x40100110:0x1000 poke=0x40100114:3 poke=0x40100118:0x77
// PON_TEST: poke=0x4010011C:0x00020005 poke=0x40100120:0x00000042
// PON_TEST: stub=0x000ED530:{0|1|1|2}
PON_FUNC(0x000ED476) CAudioManWaveFront& CAudioManWaveFront::operator=(const CAudioManWaveFront& other) {
    if (this != &other) {
        CAudioManWave::operator=(other);
        shutdown();
        if (other.m_flags & FLAG_FRONT_SETUP) {
            u32 f = other.m_flags;
            if (setup(other.m_handle, other.m_sample, other.m_file, other.m_offset, (f >> 1) & 1, (f >> 2) & 1,
                      (f >> 3) & 1, (f >> 4) & 1, (f >> 5) & 1, (f >> 6) & 1, (f >> 7) & 1) == 1) {
                m_state = other.m_state;
                m_backHandle = other.m_backHandle;
                m_users = other.m_users;
                m_loadAttempts = other.m_loadAttempts;
                m_channels = other.m_channels;
            } else {
                RimTrace("CAudioManWaveFront::operator=():  Failed to setup this Wave!\n");
            }
        }
    }
    return *this;
}

// (argmask: the sample and file halfwords are passed on in the caller's
// argument words; CAudioManWave::setup reads their low halves.)
// PON_TEST: conv=thiscall args=int,int,int,int,bool,bool,bool,bool,bool,bool,bool ret=int use=wave
// PON_TEST: stub=0x000E3FB2:{0|1|1} argmask=0x000E3FB2:1:0xFFFF argmask=0x000E3FB2:2:0xFFFF
PON_FUNC(0x000ED530) BOOL CAudioManWaveFront::setup(s32 handle, u16 sample, u16 file, u32 offset, BOOL streaming,
                                                    BOOL looping, BOOL queueable, BOOL budgeted, BOOL priority9,
                                                    BOOL priority10, BOOL priorityUp) {
    BOOL result = FALSE;
    if (m_flags & FLAG_FRONT_SETUP)
        return TRUE;
    if (CAudioManWave::setup(handle, sample, file, offset, streaming, looping, queueable, budgeted, priority9,
                             priority10, priorityUp)) {
        m_backHandle = -1;
        m_flags |= FLAG_FRONT_SETUP;
        m_state = STATE_NONE;
        m_users = 0;
        m_loadAttempts = 0;
        m_channels = 0;
        result = TRUE;
    } else {
        RimTrace("CAudioManWaveFront::setup():  Failed to setup base!\n");
        shutdown();
    }
    return result;
}

// PON_TEST: conv=thiscall ret=int use=wave use=states
PON_FUNC(0x000ED5B4) BOOL CAudioManWaveFront::retryLoad() {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    if (m_state == STATE_LOADED)
        return TRUE;
    if (m_state == STATE_NONE || m_state == STATE_LOADING)
        m_state = STATE_LOAD;
    m_loadAttempts++;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=wave use=states
PON_FUNC(0x000ED5D6) BOOL CAudioManWaveFront::unload() {
    if (!(m_flags & FLAG_FRONT_SETUP) || m_state != STATE_LOADED)
        return FALSE;
    if (m_users != 0)
        RimTrace("CAudioManWaveFront::unload():  Unloading non-aged Wave!\n");
    m_state = STATE_UNLOAD;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=wave use=states
PON_FUNC(0x000ED607) BOOL CAudioManWaveFront::stateUnloading() {
    m_state = m_users != 0 ? STATE_LOAD : STATE_DONE;
    return TRUE;
}

// Unloads the wave and runs update() until it is back in STATE_NONE. The
// update stub ends the wait by clearing the state.
// PON_TEST: conv=thiscall ret=int use=wave use=states stub=0x000ED5D6:{0|1}
// PON_TEST: out=0x000ED7BE:ecx@0x14:0 poke=0x002EB6A4:0x40830100
PON_FUNC(0x000ED61D) BOOL CAudioManWaveFront::shutdown() {
    unload();
    while (m_state != STATE_NONE) {
        CSleeper::getInstance()->sleep(AUDIOMAN_POLL_US);
        update();
    }
    CAudioManWave::shutdown();
    m_backHandle = -1;
    m_flags &= ~FLAG_FRONT_SETUP;
    m_state = STATE_NONE;
    m_users = 0;
    m_loadAttempts = 0;
    m_channels = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=wave use=states use=front
PON_FUNC(0x000ED66F) BOOL CAudioManWaveFront::onLoadFailed() {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    s32 handle = m_handle;
    u32 id = getId();
    m_state = STATE_DONE;
    CAudioManBankFront::getInstance()->notifyWaveCallbacks(id, handle, TRUE);
    return TRUE;
}

// (argmask: the halfword argument arrives in a full argument word.)
// PON_TEST: conv=thiscall args=int,int ret=int use=wave use=states use=front
PON_FUNC(0x000ED6A1) BOOL CAudioManWaveFront::onLoaded(s32 backHandle, u16 channels) {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    s32 handle = m_handle;
    m_backHandle = backHandle;
    u32 id = getId();
    m_channels = channels;
    m_loadAttempts = 1;
    m_state = STATE_LOADED;
    CAudioManBankFront::getInstance()->notifyWaveCallbacks(id, handle, FALSE);
    return TRUE;
}

// Asks the back end to load the wave (bank command 0: handle, sample, file,
// offset, flags), unless nobody uses it any more.
// PON_TEST: conv=thiscall ret=int use=wave use=states use=front
PON_FUNC(0x000ED6EC) BOOL CAudioManWaveFront::stateLoad() {
    if (m_users == 0) {
        m_state = STATE_UNLOADING;
        return TRUE;
    }
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    courier->enqueuePacketBegin(AUDIOMAN_CMD_BANK, 0);
    courier->enqueuePacketDataU32s(5, m_handle, (u32)m_sample, (u32)m_file, m_offset, m_flags);
    courier->enqueuePacketEnd();
    m_state = STATE_LOADING;
    return TRUE;
}

// Asks the back end to unload the wave (bank command 1: its back-end handle).
// PON_TEST: conv=thiscall ret=int use=wave use=states use=front
PON_FUNC(0x000ED74B) BOOL CAudioManWaveFront::stateUnload() {
    CCourier* courier = &CAudioManFront::getInstance()->m_courier;
    courier->enqueuePacketBegin(AUDIOMAN_CMD_BANK, 1);
    courier->enqueuePacketDataU32(m_backHandle);
    courier->enqueuePacketEnd();
    m_state = STATE_UNLOADING;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void use=wave
PON_FUNC(0x000ED786) CAudioManWaveFront::~CAudioManWaveFront() {
    shutdown();
}

// Runs the state handlers until the state settles; a failure moves the wave to
// STATE_FAILED, a second one purges it. A wave back in STATE_NONE is shut down.
// The handlers are stubbed: the state-setting ones write their next state.
// PON_TEST: conv=thiscall ret=int seeds=256 use=wave use=states
// PON_TEST: stub=0x000ED6EC:{0|1|1} out=0x000ED6EC:ecx@0x14:{2|2|5|7} stub=0x000ED74B:{0|1|1} out=0x000ED74B:ecx@0x14:{5|5|4}
// PON_TEST: stub=0x000ED607:{0|1|1} out=0x000ED607:ecx@0x14:{1|6|6}
PON_FUNC(0x000ED7BE) BOOL CAudioManWaveFront::update() {
    if (!(m_flags & FLAG_FRONT_SETUP))
        return FALSE;
    BOOL done = FALSE;
    BOOL result;
    do {
        u32 state = m_state;
        switch (state) {
        case STATE_LOAD:
            result = stateLoad();
            break;
        case STATE_UNLOAD:
            result = stateUnload();
            break;
        case STATE_UNLOADING:
            result = stateUnloading();
            break;
        case STATE_DONE:
        case STATE_FAILED:
            m_state = STATE_NONE;
            result = TRUE;
            break;
        case STATE_NONE:
        case STATE_LOADING:
        case STATE_LOADED:
            result = TRUE;
            break;
        default:
            RimTrace("CAudioManWaveFront::update():  Invalid state %i!\n", state);
            result = FALSE;
            break;
        }
        if (!result || state == m_state)
            done = TRUE;
    } while (!done);
    if (!result) {
        RimTrace("CAudioManWaveFront::update():  Failed to update state!\n");
        if (m_state != STATE_FAILED) {
            m_state = STATE_FAILED;
        } else {
            RimTrace("CAudioManWaveFront::update():  Wave will be purged!\n");
            m_state = STATE_NONE;
        }
    }
    if (m_state == STATE_NONE)
        shutdown();
    return TRUE;
}
