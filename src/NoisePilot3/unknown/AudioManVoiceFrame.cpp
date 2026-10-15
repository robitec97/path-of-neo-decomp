// AudioManVoiceFrame.cpp - CAudioManVoiceFrame (see AudioManVoiceFrame.h),
// 0x000E2073-0x000E288B. One translation unit by its .rdata: the vftable
// (0x0029700C) and its messages (0x00297010-0x0029744B), between
// CAudioManVoiceBuffer's messages and CAudioManWaveBack's vftable. File name
// after the class (a hypothesis).
#include "NoisePilot3/unknown/AudioManVoiceFrame.h"

#include "NoisePilot3/unknown/AudioManBankBack.h"
#include "NoisePilot3/unknown/DiskManBack.h"
#include "NoisePilot3/unknown/NP3DirectSound.h"
#include "NoisePilot3/unknown/Sleeper.h"
#include "NoisePilot3/unknown/Utility.h"
#include "unknown/RimTrace.h"

extern "C" void* memset(void* dst, int value, unsigned int size);   // CRT 0x001F9DF0 (transparent)

// ---- other translation units -------------------------------------------------------------
PON_REF(0x000D353E, &CAudioManVoiceFrame::stop);
PON_REF(0x0002BEFB, &CSingleton<CSleeper>::create);
PON_REF(0x002EB6A4, &CSingleton<CSleeper>::s_instance);
PON_REF(0x000F0405, &CSleeper::sleep);
PON_REF(0x000F2686, &CDiskManBack::requestRead);
PON_REF(0x000DD4C8, &CAudioManBankBack::getWave);
PON_REF(0x000DD4FE, &CAudioManBankBack::getVoiceBuffer);
PON_REF(0x000E2A67, &CAudioManWaveBack::getBodyOffset);
PON_REF(0x000F07F4, &NP3_MemCopy);

// ---- test fixtures ---------------------------------------------------------------------------
// "frame": a set-up frame at `this` (flags: stop / starving / locked bits) whose
// half of a 0x200-byte buffer starts at 0x40400100, its other frame at
// 0x40300100; voice 2, wave 5, queued wave -1 or 6.
// PON_FIXTURE frame: poke=0x4F000108:0x40300100 poke=0x4F00010C:2 poke=0x4F000110:{0|1}
// PON_FIXTURE frame: poke=0x4F000118:0x40400100 poke=0x4F00011C:0x100 poke=0x4F000120:5
// PON_FIXTURE frame: poke=0x4F000124:{-1|6}
// "bank": the bank at 0x40800100, the disk manager at 0x40A00100; a voice
// buffer at 0x40500100 (its buffer object 0x40510000, data 0x40400100), a
// wave at 0x40600100 (header 0x40610000: 0x300 bytes; body 0x40620000).
// PON_FIXTURE bank: poke=0x0030ACC4:0x40800100 poke=0x0030ACCC:0x40A00100
// PON_FIXTURE bank: poke=0x4050010C:0x40510000 poke=0x40500110:0x40400100 poke=0x40500114:0x200
// PON_FIXTURE bank: poke=0x4060011C:0x40610000 poke=0x40610000:{0x300|0x80|0x1F0} poke=0x40600124:0x40620000

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000E2073) CAudioManVoiceFrame::CAudioManVoiceFrame() {
    m_index = 0;
    m_state = STATE_NONE;
    m_data = NULL;
    m_size = 0;
    m_loadsDone = 0;
    m_loadsRequested = 0;
    m_flags = 0;
    m_voice = -1;
    m_wave = -1;
    m_queuedWave = -1;
    m_loopOffset = -1;
    m_queueOffset = -1;
    m_endOffset = -1;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1|3} poke=0x4F000114:{0|0|2}
PON_FUNC(0x000E20B3) BOOL CAudioManVoiceFrame::fill() {
    if (m_flags & FLAG_SETUP) {
        if (m_state == STATE_NONE) {
            m_state = STATE_EMPTY;
            return TRUE;
        }
        RimTrace("CAudioManVoiceFrame::fill():  Frame is not in none state!\n");
    }
    return FALSE;
}

// PON_TEST: conv=thiscall args={0x400000FF|0x40400100|0x40400180|0x404001FF|0x40400200|0x40400300|0},ptr ret=int
// PON_TEST: poke=0x4F000118:0x40400100 poke=0x4F00011C:{0x100|0}
PON_FUNC(0x000E20D3) BOOL CAudioManVoiceFrame::getIsCursorInside(u32 cursor, BOOL* inside) {
    BOOL in = FALSE;
    if (cursor >= (u32)m_data && cursor < (u32)m_data + m_size)
        in = TRUE;
    *inside = in;
    return TRUE;
}

// While the reads run, a cursor already inside marks the frame starving.
// PON_TEST: conv=thiscall args={0|1|2} ret=int poke=0x4F000104:{1|3|5|7} poke=0x4F000128:{0x00020002|0x00020001}
PON_FUNC(0x000E20F6) BOOL CAudioManVoiceFrame::stateLoading(BOOL inside) {
    u32 f = m_flags;
    if (!(f & FLAG_STOP) && inside == TRUE && !(f & FLAG_STARVING))
        m_flags = f | FLAG_STARVING;
    if (m_loadsRequested == m_loadsDone)
        m_state = STATE_PRE_PROCESSING;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|2} ret=int poke=0x4F000104:{1|3|5|7} poke=0x4F000128:{0x00020002|0x00020001}
PON_FUNC(0x000E2125) BOOL CAudioManVoiceFrame::stateProcessing(BOOL inside) {
    u32 f = m_flags;
    if (!(f & FLAG_STOP) && inside == TRUE && !(f & FLAG_STARVING))
        m_flags = f | FLAG_STARVING;
    if (m_loadsRequested == m_loadsDone)
        m_state = STATE_READY;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|2} ret=int poke=0x4F000104:{1|3|5|7}
PON_FUNC(0x000E2154) BOOL CAudioManVoiceFrame::stateReady(BOOL inside) {
    m_flags &= ~(u32)FLAG_STARVING;
    if ((u8)(m_flags & FLAG_STOP) == FLAG_STOP)
        m_state = STATE_REFILL;
    else if (inside == TRUE)
        m_state = STATE_PLAYING;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{1|3}
PON_FUNC(0x000E217F) BOOL CAudioManVoiceFrame::stateFailed() {
    if ((u8)(m_flags & FLAG_STOP) == FLAG_STOP)
        m_state = STATE_REFILL;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|2} ret=int poke=0x4F000104:{1|3}
PON_FUNC(0x000E2194) BOOL CAudioManVoiceFrame::statePlaying(BOOL inside) {
    if ((u8)(m_flags & FLAG_STOP) == FLAG_STOP || inside == FALSE)
        m_state = STATE_REFILL;
    return TRUE;
}

// PON_TEST: args={0x100|0x80},{0x100|0x80},0x4F000100 ret=void
PON_FUNC(0x000E21B2) void CAudioManVoiceFrame::callbackLoaded(u32 bytesRead, u32 expected,
                                                            CAudioManVoiceFrame* frame) {
    if (bytesRead != expected) {
        RimTrace("CAudioManVoiceFrame::callbackLoaded():  Frame only loaded %i/%i bytes!\n", bytesRead, expected);
        frame->m_state = STATE_LOADING_FAILED;
        return;
    }
    frame->m_loadsDone++;
}

// Requests the stop and runs update() (one 60 Hz frame apart) until the frame
// is back in the none state, then clears it.
// PON_TEST: conv=thiscall ret=int poke=0x4F000114:{0|0|3} poke=0x002EB6A4:0x40600100
// PON_TEST: stub=0x000E2748:{1} out=0x000E2748:ecx@0x14:{0}
PON_FUNC(0x000E21E3) BOOL CAudioManVoiceFrame::shutdown() {
    stop();
    while (m_state != STATE_NONE) {
        CSingleton<CSleeper>::getInstance()->sleep(16666);
        u32 position = 0;
        update(0, &position);
    }
    m_flags &= ~0x1Fu;
    m_voice = -1;
    m_wave = -1;
    m_queuedWave = -1;
    m_loopOffset = -1;
    m_queueOffset = -1;
    m_endOffset = -1;
    m_data = NULL;
    m_other = NULL;
    m_index = 0;
    m_state = STATE_NONE;
    m_size = 0;
    m_loadsDone = 0;
    m_loadsRequested = 0;
    return TRUE;
}

// Fills the frame from the wave's byte *position: from the wave's body in
// memory (static waves; streaming waves while still inside their first
// frame) or with disc reads; at the end of the wave it wraps (looping), goes
// on with the queued wave (both frames take it over) or pads with silence.
// PON_TEST: conv=thiscall args=ptr ret=int seeds=256 use=frame use=bank
// PON_TEST: poke=0x40000100:{0|0x80|0x2F0|0x300|0x400|0x120} stub=0x000DD4C8:{0|1|1|1|1|1|1|0}
// PON_TEST: out=0x000DD4C8:1:{0x40600100} poke=0x40600104:{0x101|0x105|0x103|0x109|0x189|0x107|0x10F}
// PON_TEST: stub=0x000F2686:{0|1|1|1} execute=0x000E2A67 poke=0x40600110:0x1000
PON_FUNC(0x000E2254) BOOL CAudioManVoiceFrame::load(u32* position) {
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    CAudioManWaveBack* wave = NULL;
    m_loadsDone = 0;
    m_loadsRequested = 0;
    if (!bank->getWave(m_wave, &wave)) {
        RimTrace("CAudioManVoiceFrame::load():  Failed to grab source Wave!\n");
        return FALSE;
    }
    u32 priorityUp = (wave->m_flags >> 7) & 1;
    s32 priority = priorityUp ? 12 : 11;
    u8 cacheType = priorityUp == 1 ? 2 : 0;
    u32 size = wave->m_header->m_size;
    if (!(wave->m_flags & CAudioManWave::FLAG_LOOPING) && *position >= size)
        return FALSE;
    s32 remaining = m_size;
    while (remaining > 0) {
        s32 avail = size - *position;
        s32 chunk = avail < remaining ? avail : remaining;
        BOOL atEnd = chunk == avail;
        if (chunk > 0) {
            u32 streaming = (wave->m_flags >> 1) & 1;
            if ((streaming && *position >= m_size) ||
                (u8)(wave->m_flags & CAudioManWave::FLAG_QUEUEABLE) == CAudioManWave::FLAG_QUEUEABLE) {
                u16 file = wave->m_file;
                CDiskManBack* disk = CSingleton<CDiskManBack>::getInstance();
                u8* dest = m_data - remaining + m_size;
                if (!disk->requestRead((u8)priority, bank->m_sources[file], wave->getBodyOffset() + *position, 0, dest,
                                       chunk, cacheType, (CDiskManRequest::Callback)callbackLoaded, (void*)chunk,
                                       (u32)this, NULL)) {
                    RimTrace("CAudioManVoiceFrame::load():  Failed to request load of Wave data!\n");
                    return FALSE;
                }
                m_loadsRequested++;
            } else {
                if (streaming == 1) {
                    s32 first = m_size - *position;
                    chunk = first < remaining ? first : remaining;
                }
                NP3_MemCopy(m_data - remaining + m_size, wave->m_body + *position, chunk);
            }
            *position += chunk;
            remaining -= chunk;
        }
        if (atEnd == TRUE) {
            if ((u8)(wave->m_flags & CAudioManWave::FLAG_LOOPING) == CAudioManWave::FLAG_LOOPING) {
                m_loopOffset = m_size - remaining;
                *position = 0;
            } else if (m_queuedWave != -1) {
                m_queueOffset = m_size - remaining;
                if (!bank->getWave(m_queuedWave, &wave)) {
                    RimTrace("CAudioManVoiceFrame::load():  Failed to grab queued source Wave!\n");
                    return FALSE;
                }
                size = wave->m_header->m_size;
                *position = 0;
                m_wave = m_queuedWave;
                m_queuedWave = -1;
                m_other->m_wave = m_other->m_queuedWave;
                m_other->m_queuedWave = -1;
            } else {
                memset(m_data - remaining + m_size, 0, remaining);
                m_flags |= FLAG_ENDED;
                m_endOffset = m_size - remaining;
                return TRUE;
            }
        }
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=frame use=bank poke=0x4F000104:{1|0x11|1}
// PON_TEST: stub=0x000DD4FE:{0|1|1} out=0x000DD4FE:1:{0x40500100} stub=0x00258944:{0|0x80000000|1}
PON_FUNC(0x000E2488) BOOL CAudioManVoiceFrame::lock() {
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    CAudioManVoiceBuffer* buffer = NULL;
    u32 bytes1 = 0;
    void* ptr1 = NULL;
    if ((u8)(m_flags & FLAG_LOCKED) == FLAG_LOCKED)
        return TRUE;
    if (!bank->getVoiceBuffer(m_voice, &buffer)) {
        RimTrace("CAudioManVoiceFrame::lock():  Failed to grab Voice Buffer!\n");
        return FALSE;
    }
    if (IDirectSoundBuffer_Lock(buffer->m_buffer, m_data - buffer->m_data, m_size, &ptr1, &bytes1, NULL, NULL, 0) < 0) {
        RimTrace("CAudioManVoiceFrame::lock():  Failed to lock Buffer!\n");
        return FALSE;
    }
    m_flags |= FLAG_LOCKED;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=frame use=bank poke=0x4F000104:{0x11|1|0x11}
// PON_TEST: stub=0x000DD4FE:{0|1|1} out=0x000DD4FE:1:{0x40500100} stub=0x00257AE1:{0|0x80000000|1}
PON_FUNC(0x000E2509) BOOL CAudioManVoiceFrame::unlock() {
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    CAudioManVoiceBuffer* buffer = NULL;
    if (!(m_flags & FLAG_LOCKED))
        return TRUE;
    if (!bank->getVoiceBuffer(m_voice, &buffer)) {
        RimTrace("CAudioManVoiceFrame::unlock():  Failed to grab Voice Buffer!\n");
        return FALSE;
    }
    if (IDirectSoundBuffer_Unlock(buffer->m_buffer, m_data, m_size, NULL, 0) < 0) {
        RimTrace("CAudioManVoiceFrame::unlock():  Failed to unlock Buffer!\n");
        return FALSE;
    }
    m_flags &= ~(u32)FLAG_LOCKED;
    return TRUE;
}

// Shuts down (its own shutdown(), directly), then ~CHeapBase.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000E2574) CAudioManVoiceFrame::~CAudioManVoiceFrame() {
    shutdown();
}

// Once: takes the other frame, voice, half and wave; its data is its half of
// the voice buffer.
// PON_TEST: conv=thiscall args=0x40300100,{2|7},{0|1},5 ret=int use=bank poke=0x4F000104:{0|1|0x1E}
// PON_TEST: stub=0x000DD4FE:{0|1|1} out=0x000DD4FE:1:{0x40500100}
PON_FUNC(0x000E25AC) BOOL CAudioManVoiceFrame::setup(CAudioManVoiceFrame* other, s32 voice, u32 index, s32 wave) {
    BOOL ok = FALSE;
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    CAudioManVoiceBuffer* buffer = NULL;
    if ((u8)(m_flags & FLAG_SETUP) == 1)
        return TRUE;
    m_index = index;
    m_wave = wave;
    m_other = other;
    m_flags = 0;
    m_voice = voice;
    m_state = STATE_NONE;
    if (!bank->getVoiceBuffer(voice, &buffer)) {
        RimTrace("CAudioManVoiceFrame::setup():  Failed to get Voice Buffer!\n");
        shutdown();
    } else {
        u32 half = buffer->m_size >> 1;
        m_size = half;
        m_queuedWave = -1;
        m_loopOffset = -1;
        m_queueOffset = -1;
        m_endOffset = -1;
        m_data = buffer->m_data + m_index * half;
        m_loadsDone = 0;
        m_loadsRequested = 0;
        m_flags = (m_flags & ~0x1Eu) | FLAG_SETUP;
        ok = TRUE;
    }
    return ok;
}

// PON_TEST: conv=thiscall args=ptr ret=int poke=0x4F000104:{1|3|1} stub=0x000E2488:{0|1|1} stub=0x000E2254:{0|1}
PON_FUNC(0x000E265F) BOOL CAudioManVoiceFrame::stateEmpty(u32* position) {
    if ((u8)(m_flags & FLAG_STOP) == FLAG_STOP) {
        m_state = STATE_STOPPED;
        return TRUE;
    }
    if (!lock()) {
        RimTrace("CAudioManVoiceFrame::stateEmpty():  Failed to lock!\n");
        return FALSE;
    }
    m_state = load(position) ? STATE_LOADING : STATE_LOADING_FAILED;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{1|3|1|3} stub=0x000E2509:{0|1|1}
PON_FUNC(0x000E26AE) BOOL CAudioManVoiceFrame::statePreProcessing() {
    if ((u8)(m_flags & FLAG_STOP) == FLAG_STOP) {
        if (!unlock())
            goto failed;
        m_state = STATE_REFILL;
    } else {
        m_loadsDone = 0;
        m_loadsRequested = 0;
        if (!unlock()) {
        failed:
            RimTrace("CAudioManVoiceFrame::statePreProcessing():  Failed to unlock!\n");
            return FALSE;
        }
        m_state = STATE_PROCESSING;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000128:{0x00020002|0x00020001} stub=0x000E2509:{0|1|1}
PON_FUNC(0x000E26FB) BOOL CAudioManVoiceFrame::stateLoadingFailed() {
    if (m_loadsRequested == m_loadsDone) {
        if (!unlock()) {
            RimTrace("CAudioManVoiceFrame::stateLoadingFailed():  Failed to unlock!\n");
            return FALSE;
        }
        m_state = STATE_FAILED;
    }
    return TRUE;
}

// Runs the state handlers (with whether `cursor` is inside the frame) until
// the state stops changing or one fails; a failure moves the frame to purge
// (or, when it already was there, to none). Shuts it down in the none state.
// PON_TEST: conv=thiscall args={0x40400180|0x40000000},ptr ret=int seeds=256 use=frame poke=0x4F000104:{0|1|1|1|3}
// PON_TEST: poke=0x4F000114:{0|1|2|3|4|5|6|7|8|9|10|11|12|-1} stub=0x000E20D3:{1|1|1|1|1|1|0}
// PON_TEST: out=0x000E20D3:1:{0|1} stub=0x000E265F:{0|1} stub=0x000E20F6:{0|1} stub=0x000E26AE:{0|1}
// PON_TEST: stub=0x000E2125:{0|1} stub=0x000E2154:{0|1} stub=0x000E26FB:{0|1} stub=0x000E217F:{0|1}
// PON_TEST: stub=0x000E2194:{0|1} out=0x000E265F:ecx@0x14:{2|11|1} out=0x000E26AE:ecx@0x14:{4|3}
PON_FUNC(0x000E2748) BOOL CAudioManVoiceFrame::update(u32 cursor, u32* position) {
    BOOL inside = FALSE;
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (!getIsCursorInside(cursor, &inside)) {
        RimTrace("CAudioManVoiceFrame::update():  Failed to determine if play cursor is inside Frame buffer!\n");
        return FALSE;
    }
    BOOL done = FALSE;
    BOOL ok;
    do {
        s32 state = m_state;
        switch (state) {
        case STATE_NONE:
            ok = TRUE;
            break;
        case STATE_EMPTY:
            ok = stateEmpty(position);
            break;
        case STATE_LOADING:
            ok = stateLoading(inside);
            break;
        case STATE_PRE_PROCESSING:
            ok = statePreProcessing();
            break;
        case STATE_PROCESSING:
            ok = stateProcessing(inside);
            break;
        case STATE_READY:
            ok = stateReady(inside);
            break;
        case STATE_LOADING_FAILED:
            ok = stateLoadingFailed();
            break;
        case STATE_FAILED:
            ok = stateFailed();
            break;
        case STATE_PLAYING:
            ok = statePlaying(inside);
            break;
        case STATE_REFILL:
            m_state = STATE_EMPTY;
            ok = TRUE;
            break;
        case STATE_STOPPED:
        case STATE_PURGE:
            m_state = STATE_NONE;
            ok = TRUE;
            break;
        default:
            RimTrace("CAudioManVoiceFrame::update():  Invalid state %i!\n", state);
            ok = FALSE;
            break;
        }
        if (!ok || state == m_state)
            done = TRUE;
    } while (!done);
    if (!ok) {
        RimTrace("CAudioManVoiceFrame::update():  Failed to update state!\n");
        if (m_state != STATE_PURGE) {
            m_state = STATE_PURGE;
        } else {
            RimTrace("CAudioManVoiceFrame::update():  Frame will be purged!\n");
            m_state = STATE_NONE;
        }
    }
    if (m_state == STATE_NONE)
        shutdown();
    return TRUE;
}
