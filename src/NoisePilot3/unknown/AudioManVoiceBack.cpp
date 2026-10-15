// AudioManVoiceBack.cpp - CAudioManVoiceBack (see AudioManVoiceBack.h),
// 0x000E0504-0x000E199F. One translation unit by its .rdata: the vftable
// (0x0029597C) and its messages (0x0029599C-0x00296B0B), between
// CAudioManPlayStateBack's messages and CAudioManVoiceBuffer's vftable. File
// name after the class (a hypothesis).
#include "NoisePilot3/unknown/AudioManVoiceBack.h"

#include "NoisePilot3/unknown/AudioManBankBack.h"
#include "NoisePilot3/unknown/AudioManPerformanceBack.h"
#include "NoisePilot3/unknown/NP3DirectSound.h"
#include "NoisePilot3/unknown/Sleeper.h"
#include "unknown/RimTrace.h"

// ---- other translation units -------------------------------------------------------------
x87 NP3_SemitonesToScalar_000E3853(f32 semitones);   // AudioManUtility.cpp
PON_REF(0x0002BEFB, &CSingleton<CSleeper>::create);
PON_REF(0x002EB6A4, &CSingleton<CSleeper>::s_instance);
PON_REF(0x000F0405, &CSleeper::sleep);
PON_REF(0x000DD4C8, &CAudioManBankBack::getWave);
PON_REF(0x000DD4FE, &CAudioManBankBack::getVoiceBuffer);
PON_REF(0x000DEF40, &CAudioManPerformanceBack::onPlayStateStopped);
PON_REF(0x000DEF8A, &CAudioManPerformanceBack::onPlayStateLooped);
PON_REF(0x000DEFD4, &CAudioManPerformanceBack::onPlayStatePlayingQueued);
PON_REF(0x000E1FB5, &CAudioManVoiceBuffer::setSampleRate);
PON_REF(0x000E1A66, &CAudioManVoiceBuffer::setGainSurround);
PON_REF(0x000E1B58, &CAudioManVoiceBuffer::setGainLFE);
PON_REF(0x000E3853, &NP3_SemitonesToScalar_000E3853);
PON_REF(0x000EC337, &CAudioManVoiceBack::getIsBackSetup);
PON_REF(0x000D353E, &CAudioManVoiceFrame::stop);
PON_REF(0x000E21E3, &CAudioManVoiceFrame::shutdown);
PON_REF(0x000E20B3, &CAudioManVoiceFrame::fill);
PON_REF(0x000E2748, &CAudioManVoiceFrame::update);
PON_REF(0x000E25AC, &CAudioManVoiceFrame::setup);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);

// The frames' constructor / destructor by address (the eh vector iterators).
extern "C" void CAudioManVoiceFrame_Ctor_000E2073();
PON_REF(0x000E2073, &CAudioManVoiceFrame_Ctor_000E2073);
extern "C" void CAudioManVoiceFrame_Dtor_000E2574();
PON_REF(0x000E2574, &CAudioManVoiceFrame_Dtor_000E2574);

// The audio manager's fixed vectors (.data, vptrs set statically): the origin
// and zero velocity.
extern CAudioManVector g_np3Origin_002D551C;
PON_REF(0x002D551C, &g_np3Origin_002D551C);
extern CAudioManVector g_np3Zero_002D554C;
PON_REF(0x002D554C, &g_np3Zero_002D554C);

#define NP3_MAX_DISTANCE 1e9f
#define NP3_VOLUME_MIN (-8000)

// Hides an object's type from clang, so that a virtual call on it goes
// through its vptr (MSVC did not devirtualize these calls).
template <class T>
static inline __attribute__((always_inline)) T* opaque(T* p) {
    __asm__("" : "+r"(p));
    return p;
}

// TRUE when the buffer position `pos` was passed between the last play
// cursor and this one (the cursor runs round the buffer).
static inline __attribute__((always_inline)) BOOL voicePassed(u32 last, u32 pos, u32 cursor) {
    if (last <= pos && pos < cursor)
        return TRUE;
    if (cursor < last && last <= pos)
        return TRUE;
    return pos < cursor && cursor < last;
}

// The defaults setup() and shutdown() write (inlined in both, and in the
// constructor).
static inline __attribute__((always_inline)) void voiceDefaults(CAudioManVoiceBack* self) {
    self->m_wave = -1;
    self->m_queuedWave = -1;
    self->m_playState = -1;
    self->m_commands = 0;
    self->m_pauseCount = 0;
    self->m_lastCursor = 0;
    self->m_wavePosition = 0;
    self->m_gain = 0;
    self->m_pitch = 0;
    self->m_reverbWetness = NP3_VOLUME_MIN;
    *opaque(&self->m_position) = g_np3Origin_002D551C;
    self->m_minDistance = 1.0f;
    self->m_maxDistance = NP3_MAX_DISTANCE;
    *opaque(&self->m_velocity) = g_np3Zero_002D554C;
}

static inline __attribute__((always_inline)) void voiceClearGains(CAudioManVoiceBack* self) {
    for (s32 i = 0; i < 6; i++)
        self->m_channelGains[i] = 0;
}

// The DirectSound C++ wrappers (the XDK header's inline functions for the 3D
// calls, emitted out of line here): float arguments forwarded.
HRESULT __stdcall NP3_DSBufferSetPosition_000E0504(IDirectSoundBuffer* buffer, f32 x, f32 y, f32 z, u32 apply);
HRESULT __stdcall NP3_DSBufferSetVelocity_000E052D(IDirectSoundBuffer* buffer, f32 x, f32 y, f32 z, u32 apply);

// ---- test fixtures ---------------------------------------------------------------------------
// "voice": a back-end voice at `this` with the real vftables (its own and its
// vectors'), voice handle 3, set up or not, 3D or 2D; frames at +0x80/+0xB8.
// PON_FIXTURE voice: poke=0x4F000100:0x0029597C poke=0x4F000104:{0x101|0x301|0x501|0x1|0x701}
// PON_FIXTURE voice: poke=0x4F000108:3 poke=0x4F000110:{0|1|0|2} poke=0x4F000134:0x0028A95C poke=0x4F00014C:0x0028A95C
// "bank": the bank at 0x40800100 (getVoiceBuffer / getWave stubbed: the buffer
// 0x40500100 (DirectSound buffer 0x40510000, data 0x40400100, 0x200 bytes,
// rate 22050), the wave 0x40600100 (header 0x40610000)); the performance
// 0x40A00100.
// PON_FIXTURE bank: poke=0x0030ACC4:0x40800100 poke=0x0030ACC8:0x40A00100 poke=0x002EB6A4:0x40700100
// PON_FIXTURE bank: poke=0x4050010C:0x40510000 poke=0x40500110:0x40400100 poke=0x40500114:0x200 poke=0x40500118:22050
// PON_FIXTURE bank: poke=0x4060011C:0x40610000 poke=0x40610000:0x800 poke=0x40610004:{1|2}
// PON_FIXTURE buf: stub=0x000DD4FE:{0|1|1|1} out=0x000DD4FE:1:{0x40500100}
// PON_FIXTURE wav: stub=0x000DD4C8:{0|1|1|1} out=0x000DD4C8:1:{0x40600100}

// PON_TEST: args=0x40510000,float,float,float,{0|1} ret=int conv=stdcall
PON_FUNC(0x000E0504) HRESULT __stdcall NP3_DSBufferSetPosition_000E0504(IDirectSoundBuffer* buffer, f32 x, f32 y, f32 z,
                                                                       u32 apply) {
    return IDirectSoundBuffer_SetPosition(buffer, x, y, z, apply);
}

// PON_TEST: args=0x40510000,float,float,float,{0|1} ret=int conv=stdcall
PON_FUNC(0x000E052D) HRESULT __stdcall NP3_DSBufferSetVelocity_000E052D(IDirectSoundBuffer* buffer, f32 x, f32 y, f32 z,
                                                                       u32 apply) {
    return IDirectSoundBuffer_SetVelocity(buffer, x, y, z, apply);
}

// (The vectors' constructor runs for real: the assignments go through the
// vptrs it stores.)
// PON_TEST: conv=thiscall ret=ptr poke=0x4F000104:{0|0xFFFFFFFF} execute=0x000E3B24
PON_FUNC(0x000E0556) CAudioManVoiceBack::CAudioManVoiceBack() {
    eh_vector_constructor_iterator_001F93BA(m_frameStorage, sizeof(CAudioManVoiceFrame), 2,
                                            (void*)&CAudioManVoiceFrame_Ctor_000E2073,
                                            (void*)&CAudioManVoiceFrame_Dtor_000E2574);
    m_flags &= ~(u32)(FLAG_BACK_SETUP | FLAG_BUFFER_SETUP | FLAG_STARVING);
    m_state = STATE_NONE;
    voiceDefaults(this);
    voiceClearGains(this);
}

// The base part, then shut down and, when the other voice is set up on the
// back end, set up again (with the other's handle, current wave and type) and
// copy its whole state.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr use=voice poke=0x40000104:{0|0x100|0x101}
// PON_TEST: poke=0x40000134:0x0028A95C poke=0x4000014C:0x0028A95C stub=0x000E1300:{0|1|2}
// PON_TEST: deref=0x000F062B:0:16
PON_FUNC(0x000E0633) CAudioManVoiceBack& CAudioManVoiceBack::operator=(const CAudioManVoiceBack& other) {
    if (this != &other) {
        CAudioManVoice::operator=(other);
        shutdown();
        if (other.m_flags & FLAG_BACK_SETUP) {
            if (setup(other.m_index, other.m_wave, other.m_type) == TRUE) {
                m_state = other.m_state;
                m_wave = other.m_wave;
                m_queuedWave = other.m_queuedWave;
                m_playState = other.m_playState;
                m_commands = other.m_commands;
                m_pauseCount = other.m_pauseCount;
                m_lastCursor = other.m_lastCursor;
                m_wavePosition = other.m_wavePosition;
                m_gain = other.m_gain;
                m_pitch = other.m_pitch;
                m_reverbWetness = other.m_reverbWetness;
                *opaque(&m_position) = other.m_position;
                m_minDistance = other.m_minDistance;
                m_maxDistance = other.m_maxDistance;
                *opaque(&m_velocity) = other.m_velocity;
                for (s32 i = 0; i < 6; i++)
                    m_channelGains[i] = other.m_channelGains[i];
            } else {
                RimTrace("CAudioManVoiceBack::operator=():  Failed to setup this Voice!\n");
            }
        }
    }
    return *this;
}

// The base's comparison, the back-end bits, wave and play state. The queued
// wave is assigned, not compared (an original slip): a voice without a queued
// wave never compares equal.
// PON_TEST: conv=thiscall args=ptr ret=int seeds=128 stub=0x000E3E1F:{0|1|1|1|1|2} poke=0x4F000104:{0x100|0x101}
// PON_TEST: poke=0x40000104:{0x100|0x100|0} poke=0x4F000118:{5|5|6} poke=0x40000118:5
// PON_TEST: poke=0x4000011C:{0|7|7} poke=0x4F000120:{8|8|9} poke=0x40000120:8
PON_FUNC(0x000E0711) BOOL CAudioManVoiceBack::operator==(const CAudioManVoiceBack& other) {
    if (CAudioManVoice::operator==(other) == TRUE && !((other.m_flags ^ m_flags) & FLAG_BACK_SETUP) &&
        m_wave == other.m_wave) {
        s32 queued = other.m_queuedWave;
        m_queuedWave = queued;
        if (queued != 0 && m_playState == other.m_playState)
            return TRUE;
    }
    return FALSE;
}

// A pending play is cancelled (wave and play state forgotten); a playing voice
// gets a stop request.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100|0x100|0x100} poke=0x4F000124:{0|1|3|4}
// PON_TEST: poke=0x4F000114:{2|0|2}
PON_FUNC(0x000E0755) BOOL CAudioManVoiceBack::stop() {
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    u32 commands = m_commands;
    if ((u8)(commands & COMMAND_PLAY) == COMMAND_PLAY) {
        m_wave = -1;
        commands &= ~(u32)COMMAND_PLAY;
        m_playState = -1;
    } else {
        if (m_state != STATE_PLAYING)
            return TRUE;
        commands |= COMMAND_STOP;
    }
    m_commands = commands;
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int poke=0x4F000104:{0|0x100|0xFF|0x1FF}
PON_FUNC(0x000E0788) BOOL CAudioManVoiceBack::setPan(s32 pan) {
    return (m_flags >> 8) & 1;
}

// PON_TEST: conv=thiscall args=int ret=int poke=0x4F000104:{0|0x100}
PON_FUNC(0x000E0794) BOOL CAudioManVoiceBack::setReverbWetness(s32 wetness) {
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    m_reverbWetness = wetness;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100}
PON_FUNC(0x000E07AB) BOOL CAudioManVoiceBack::startPlaying() {
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    m_state = STATE_PLAYING;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100}
PON_FUNC(0x000E07BC) BOOL CAudioManVoiceBack::clearPlayCommand() {
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    m_commands &= ~(u32)COMMAND_PLAY;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100}
PON_FUNC(0x000E07CA) BOOL CAudioManVoiceBack::startStopping() {
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    m_state = STATE_STOPPING;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100}
PON_FUNC(0x000E07DB) BOOL CAudioManVoiceBack::clearStopCommand() {
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    m_commands &= ~(u32)COMMAND_STOP;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100}
PON_FUNC(0x000E07E9) BOOL CAudioManVoiceBack::startFinishing() {
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    m_commands &= ~(u32)COMMAND_STOPPED;
    m_state = STATE_FINISHING;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000E07FE) BOOL CAudioManVoiceBack::stateDone() {
    for (s32 i = 0; i < 2; i++)
        getFrames()[i].stop();
    m_commands |= COMMAND_STOPPED;
    m_state = STATE_FRAMES_STOPPING;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000E082B) BOOL CAudioManVoiceBack::shutdownFrames() {
    for (s32 i = 0; i < 2; i++)
        getFrames()[i].shutdown();
    m_flags &= ~(u32)FLAG_BUFFER_SETUP;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=voice poke=0x4F000114:{0|1|2|3|7|8} poke=0x4F000108:{3|-1}
PON_FUNC(0x000E0851) BOOL CAudioManVoiceBack::shutdown() {
    s32 state = m_state;
    if (state != STATE_READY && state != STATE_FINISHED && state != STATE_PURGE && state != STATE_NONE &&
        m_index != -1)
        RimTrace("[%i] Shutting down Voice in state %i!\n", m_index, state);
    shutdownFrames();
    CAudioManVoice::shutdown();
    m_state = STATE_NONE;
    voiceDefaults(this);
    m_flags &= ~(u32)FLAG_BACK_SETUP;
    voiceClearGains(this);
    return TRUE;
}

// Shuts down (its own shutdown(), directly), the frames through the eh vector
// iterator, the vectors, then the base.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000E090A) CAudioManVoiceBack::~CAudioManVoiceBack() {
    shutdown();
    eh_vector_destructor_iterator_001F92F8(m_frameStorage, sizeof(CAudioManVoiceFrame), 2,
                                           (void*)&CAudioManVoiceFrame_Dtor_000E2574);
}

// Queues a wave to follow the playing one: both must stream from the disc the
// same way and have the same channel count, and neither frame may have hit
// the end yet.
// PON_TEST: conv=thiscall args=int ret=int seeds=128 use=voice use=bank poke=0x4F00011C:{-1|-1|-1|4}
// PON_TEST: poke=0x4F0001A4:{-1|-1|-1|5} poke=0x4F0001DC:{-1|-1|6} poke=0x4F000184:{1|9} poke=0x4F0001BC:{1|1|9}
// PON_TEST: stub=0x000DD4C8:{0|1|1|1|1|1} out=0x000DD4C8:1:{0x40600100|0x40620100}
// PON_TEST: poke=0x40600104:{0x109|0x10B|0x101} poke=0x40620104:{0x109|0x10B} poke=0x4062011C:0x40630000
// PON_TEST: poke=0x40630004:{1|2}
PON_FUNC(0x000E0992) BOOL CAudioManVoiceBack::enqueue(s32 wave) {
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    CAudioManWaveBack* target = NULL;
    CAudioManWaveBack* current = NULL;
    const char* failure;
    CAudioManVoiceFrame* frames = getFrames();
    if (!(m_flags & FLAG_BACK_SETUP))
        failure = "CAudioManVoiceBack::enqueue():  Voice is not set up!\n";
    else if (m_queuedWave != -1)
        failure = "CAudioManVoiceBack::enqueue():  Voice already has Wave queued -- cannot double-enqueue!\n";
    else if (frames[0].m_queuedWave != -1)
        failure = "CAudioManVoiceBack::enqueue():  Voice Frame 0 already has Wave queued -- cannot double-enqueue!\n";
    else if (frames[1].m_queuedWave != -1)
        failure = "CAudioManVoiceBack::enqueue():  Voice Frame 1 already has Wave queued -- cannot double-enqueue!\n";
    else if (!bank->getWave(wave, &target))
        failure = "CAudioManVoiceBack::enqueue():  Failed to get target Wave!\n";
    else if (!(target->m_flags & CAudioManWave::FLAG_QUEUEABLE))
        failure = "CAudioManVoiceBack::enqueue():  Cannot queue a non-queueable Wave!\n";
    else if (!bank->getWave(m_wave, &current))
        failure = "CAudioManVoiceBack::enqueue():  Failed to get current Wave!\n";
    else if ((current->m_flags ^ target->m_flags) & CAudioManWave::FLAG_STREAMING)
        failure = "CAudioManVoiceBack::enqueue():  Cannot queue static/streaming Waves together!\n";
    else if (current->m_header->m_channels != target->m_header->m_channels)
        failure = "CAudioManVoiceBack::enqueue():  Cannot queue Waves with differing channel counts together!\n";
    else if ((u8)(frames[0].m_flags & CAudioManVoiceFrame::FLAG_ENDED) == CAudioManVoiceFrame::FLAG_ENDED ||
             (u8)(frames[1].m_flags & CAudioManVoiceFrame::FLAG_ENDED) == CAudioManVoiceFrame::FLAG_ENDED)
        failure = "CAudioManVoiceBack::enqueue():  Exhausted Frame(s)!  Too late to enqueue Wave!\n";
    else {
        m_queuedWave = wave;
        frames[0].m_queuedWave = wave;
        frames[1].m_queuedWave = wave;
        return TRUE;
    }
    RimTrace(failure);
    return FALSE;
}

// Takes the queued wave back while the playing one has more than a frame
// left to load.
// PON_TEST: conv=thiscall ret=int use=voice use=bank use=wav poke=0x4F0001A4:{5|-1|5} poke=0x4F0001DC:{5|5|-1}
// PON_TEST: poke=0x4F00017C:{0|0x700|0x780} poke=0x4F00019C:0x100
PON_FUNC(0x000E0AAE) BOOL CAudioManVoiceBack::dequeue() {
    if (!(m_flags & FLAG_BACK_SETUP)) {
        RimTrace("CAudioManVoiceBack::dequeue():  Not set up!\n");
        return FALSE;
    }
    CAudioManVoiceFrame* frames = getFrames();
    if (frames[0].m_queuedWave == -1 || frames[1].m_queuedWave == -1)
        return FALSE;
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    CAudioManWaveBack* wave = NULL;
    if (!bank->getWave(m_wave, &wave)) {
        RimTrace("CAudioManVoiceBack::dequeue():: Failed to get playing Wave!\n");
        return FALSE;
    }
    if (wave->m_header->m_size - m_wavePosition <= frames[0].m_size)
        return FALSE;
    frames[0].m_queuedWave = -1;
    frames[1].m_queuedWave = -1;
    m_queuedWave = -1;
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=voice use=bank use=buf stub=0x00258838:{0|0x80000000|1}
PON_FUNC(0x000E0B2D) BOOL CAudioManVoiceBack::setGain(s32 gain) {
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    CAudioManVoiceBuffer* buffer = NULL;
    u32 voice = m_index;
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    if (!bank->getVoiceBuffer(voice, &buffer)) {
        RimTrace("CAudioManVoiceBack::setGain():  Failed to get Voice Buffer!\n");
        return FALSE;
    }
    if (IDirectSoundBuffer_SetVolume(buffer->m_buffer, gain) < 0) {
        RimTrace("CAudioManVoiceBack::setGain():  Failed to set Voice gain!\n");
        return FALSE;
    }
    m_gain = gain;
    return TRUE;
}

// The pitch (cents) as a frequency: rate * 2^(cents / 1200), rounded on the
// x87 stack (the ratio is the conversion's unrounded ST0).
// PON_TEST: conv=thiscall args={0|100|-1200|2400|-50|7} ret=int use=voice use=bank use=buf
// PON_TEST: poke=0x40500118:{22050|44100|0x80000000|0xFFFFFFFF} stub=0x000E3853:f{1|2|0.5|1.0594630943592953}
// PON_TEST: stub=0x00258FEA:{0|0x80000000|1}
PON_FUNC(0x000E0B95) BOOL CAudioManVoiceBack::setPitch(s32 pitch) {
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    CAudioManVoiceBuffer* buffer = NULL;
    u32 voice = m_index;
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    if (!bank->getVoiceBuffer(voice, &buffer)) {
        RimTrace("CAudioManVoiceBack::setPitch():  Failed to get Voice Buffer!\n");
        return FALSE;
    }
    u32 rate = buffer->m_sampleRate;
    x87 ratio = NP3_SemitonesToScalar_000E3853((f32)pitch * 0.00999999978f);
    u32 frequency = (u32)(s64)(ratio * (x87)rate + (x87)0.5f);
    if (IDirectSoundBuffer_SetFrequency(buffer->m_buffer, frequency) < 0) {
        RimTrace("CAudioManVoiceBack::setPitch():  Failed to set Voice pitch!\n");
        return FALSE;
    }
    m_pitch = pitch;
    return TRUE;
}

// 3D voices only; DirectSound's z axis points the other way.
// PON_TEST: conv=thiscall args=0x40100100 ret=int use=voice use=bank use=buf poke=0x40100100:0x0028A95C
// PON_TEST: poke=0x40100104:float poke=0x40100108:float poke=0x4010010C:{0x3F800000|0|0x80000000}
// PON_TEST: stub=0x000E0504:{0|0x80000000|1} deref=0x000F062B:0:16
PON_FUNC(0x000E0C45) BOOL CAudioManVoiceBack::setPosition(const CAudioManVector* position) {
    CAudioManVoiceBuffer* buffer = NULL;
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    if (m_type != TYPE_3D) {
        RimTrace("CAudioManVoiceBack::setPosition():  Voice is not 3D!\n");
        return FALSE;
    }
    u32 voice = m_index;
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    if (!bank->getVoiceBuffer(voice, &buffer)) {
        RimTrace("CAudioManVoiceBack::setPosition():  Failed to get Voice Buffer!\n");
        return FALSE;
    }
    if (NP3_DSBufferSetPosition_000E0504(buffer->m_buffer, position->x, position->y, 0.0f - position->z, 1) < 0) {
        RimTrace("CAudioManVoiceBack::setPosition():  Failed to set Voice position!\n");
        return FALSE;
    }
    *opaque(&m_position) = *position;
    return TRUE;
}

// 3D voices only. The buffer's maximum distance first goes to 1e9, then the
// minimum and the maximum distance are both set to the given maximum (an
// original slip); the voice keeps both values.
// PON_TEST: conv=thiscall args=float,float ret=int use=voice use=bank use=buf
// PON_TEST: stub=0x00259022:{0|0x80000000|1|1|1} stub=0x00259046:{0|0x80000000|1|1}
PON_FUNC(0x000E0CE3) BOOL CAudioManVoiceBack::setMinMaxDistance(f32 minDistance, f32 maxDistance) {
    CAudioManVoiceBuffer* buffer = NULL;
    const char* failure;
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    if (m_type != TYPE_3D) {
        RimTrace("CAudioManVoiceBack::setMinMaxDistance():  Voice is not 3D!\n");
        return FALSE;
    }
    u32 voice = m_index;
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    if (!bank->getVoiceBuffer(voice, &buffer)) {
        failure = "CAudioManVoiceBack::setMinMaxDistance():  Failed to get Voice Buffer!\n";
    } else if (IDirectSoundBuffer_SetMaxDistance(buffer->m_buffer, NP3_MAX_DISTANCE, 1) < 0) {
        failure = "CAudioManVoiceBack::setPosition():  Failed to set Voice max distance!\n";
    } else if (IDirectSoundBuffer_SetMinDistance(buffer->m_buffer, maxDistance, 1) < 0) {
        failure = "CAudioManVoiceBack::setPosition():  Failed to set Voice min distance!\n";
    } else if (IDirectSoundBuffer_SetMaxDistance(buffer->m_buffer, maxDistance, 1) < 0) {
        failure = "CAudioManVoiceBack::setPosition():  Failed to set Voice max distance!\n";
    } else {
        m_minDistance = minDistance;
        m_maxDistance = maxDistance;
        return TRUE;
    }
    RimTrace(failure);
    return FALSE;
}

// PON_TEST: conv=thiscall args=0x40100100 ret=int use=voice use=bank use=buf poke=0x40100100:0x0028A95C
// PON_TEST: poke=0x40100104:float poke=0x40100108:float poke=0x4010010C:{0x3F800000|0|0x80000000}
// PON_TEST: stub=0x000E052D:{0|0x80000000|1} deref=0x000F062B:0:16
PON_FUNC(0x000E0DB0) BOOL CAudioManVoiceBack::setVelocity(const CAudioManVector* velocity) {
    CAudioManVoiceBuffer* buffer = NULL;
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    if (m_type != TYPE_3D) {
        RimTrace("CAudioManVoiceBack::setVeloctiy():  Voice is not 3D!\n");
        return FALSE;
    }
    u32 voice = m_index;
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    if (!bank->getVoiceBuffer(voice, &buffer)) {
        RimTrace("CAudioManVoiceBack::setVelocity():  Failed to get Voice Buffer!\n");
        return FALSE;
    }
    if (NP3_DSBufferSetVelocity_000E052D(buffer->m_buffer, velocity->x, velocity->y, 0.0f - velocity->z, 1) < 0) {
        RimTrace("CAudioManVoiceBack::setPosition():  Failed to set Voice velocity!\n");
        return FALSE;
    }
    *opaque(&m_velocity) = *velocity;
    return TRUE;
}

// PON_TEST: conv=thiscall args=int,int,int,int,int,int ret=int use=voice use=bank use=buf
// PON_TEST: stub=0x000E1A66:{0|1|1} stub=0x000E1B58:{0|1}
PON_FUNC(0x000E0E4E) BOOL CAudioManVoiceBack::setChannelGains(s32 frontLeft, s32 frontRight, s32 center, s32 lfe,
                                                            s32 backLeft, s32 backRight) {
    CAudioManVoiceBuffer* buffer = NULL;
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    u32 voice = m_index;
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    if (!bank->getVoiceBuffer(voice, &buffer)) {
        RimTrace("CAudioManVoiceBack::setChannelGains():  Failed to get Voice Buffer!\n");
        return FALSE;
    }
    if (!buffer->setGainSurround(frontLeft, frontRight, center, backLeft, backRight)) {
        RimTrace("CAudioManVoiceBack::setChannelGains():  Failed to set Voice Buffer surround gain!\n");
        return FALSE;
    }
    if (!buffer->setGainLFE(lfe)) {
        RimTrace("CAudioManVoiceBack::setChannelGains():  Failed to set Voice Buffer LFE gain!\n");
        return FALSE;
    }
    m_channelGains[0] = frontLeft;
    m_channelGains[1] = frontRight;
    m_channelGains[2] = center;
    m_channelGains[3] = lfe;
    m_channelGains[4] = backLeft;
    m_channelGains[5] = backRight;
    return TRUE;
}

// Runs the frames until both are shut down, then reports the stop.
// PON_TEST: conv=thiscall ret=int use=voice use=bank poke=0x4F000184:{0|1|0|2} poke=0x4F0001BC:{0|0|1|3}
PON_FUNC(0x000E0EFD) BOOL CAudioManVoiceBack::stateFinishing() {
    u32 position = 0;
    CAudioManVoiceFrame* frames = getFrames();
    for (s32 i = 0; i < 2; i++)
        frames[i].update(0, &position);
    if ((u8)(frames[0].m_flags & CAudioManVoiceFrame::FLAG_SETUP) != 1 &&
        (u8)(frames[1].m_flags & CAudioManVoiceFrame::FLAG_SETUP) != 1) {
        CSingleton<CAudioManPerformanceBack>::getInstance()->onPlayStateStopped(m_playState);
        shutdownFrames();
        m_wave = -1;
        m_queuedWave = -1;
        m_playState = -1;
        m_state = STATE_FINISHED;
    }
    return TRUE;
}

// The default settings (3D voices also position, distances and velocity).
// PON_TEST: conv=thiscall ret=int use=voice
PON_FUNC(0x000E0F75) BOOL CAudioManVoiceBack::reset() {
    m_pauseCount = 0;
    setGain(NP3_VOLUME_MIN);
    setPitch(0);
    setReverbWetness(NP3_VOLUME_MIN);
    if (m_type == TYPE_3D) {
        setPosition(&g_np3Origin_002D551C);
        setMinMaxDistance(1.0f, NP3_MAX_DISTANCE);
        setVelocity(&g_np3Zero_002D554C);
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=voice use=bank use=buf stub=0x0025888C:{0|0x80000000|1}
PON_FUNC(0x000E0FD3) BOOL CAudioManVoiceBack::playInternal() {
    CAudioManVoiceBuffer* buffer = NULL;
    u32 voice = m_index;
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    if (!bank->getVoiceBuffer(voice, &buffer)) {
        RimTrace("CAudioManVoiceBack::playInternal():  Failed to get Voice Buffer!\n");
        return FALSE;
    }
    if (IDirectSoundBuffer_Play(buffer->m_buffer, 0, 0, 1) < 0) {
        RimTrace("CAudioManVoiceBack::playInternal():  Failed to play Voice Buffer!\n");
        return FALSE;
    }
    return TRUE;
}

// Stops the buffer and waits until its status no longer says playing.
// PON_TEST: conv=thiscall ret=int use=voice use=bank use=buf stub=0x002588C8:{0|0x80000000|1}
// PON_TEST: stub=0x002588EC:{0|0|0x80000000} out=0x002588EC:1:{1|0|1|2}
PON_FUNC(0x000E102A) BOOL CAudioManVoiceBack::stopInternal() {
    CAudioManVoiceBuffer* buffer = NULL;
    u32 voice = m_index;
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    if (!bank->getVoiceBuffer(voice, &buffer)) {
        RimTrace("CAudioManVoiceBack::stopInternal():  Failed to get Voice Buffer!\n");
        return FALSE;
    }
    if (IDirectSoundBuffer_StopEx(buffer->m_buffer, 0, 1) < 0) {
        RimTrace("CAudioManVoiceBack::stopInternal():  Failed to stop Voice Buffer!\n");
        return FALSE;
    }
    u32 status = 0;
    do {
        if (IDirectSoundBuffer_GetStatus(buffer->m_buffer, &status) < 0)
            break;
    } while (status & 1);
    return TRUE;
}

// The play cursor as an address in the buffer's data. A position past the
// buffer (seen briefly after a restart) is read again every millisecond, for
// at most one 60 Hz frame.
// PON_TEST: conv=thiscall args=ptr ret=int use=voice use=bank use=buf
// PON_TEST: stub=0x00258908:{0|0|0|0x80000000} out=0x00258908:1:{0x80|0x200|0x300|0x1FF|0x200}
PON_FUNC(0x000E10A0) BOOL CAudioManVoiceBack::getPlayCursor(u32* cursor) {
    CAudioManVoiceBuffer* buffer = NULL;
    u32 play = 0;
    u32 voice = m_index;
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    if (!bank->getVoiceBuffer(voice, &buffer)) {
        RimTrace("CAudioManVoiceBack::getPlayCursor():  Failed to get Voice Buffer!\n");
        return FALSE;
    }
    if (IDirectSoundBuffer_GetCurrentPosition(buffer->m_buffer, &play, NULL) < 0) {
        RimTrace("CAudioManVoiceBack::getPlayCursor():  Failed to get Voice Buffer play offset!\n");
        return FALSE;
    }
    for (u32 waited = 0; play >= buffer->m_size && waited < 16666; ) {
        CSingleton<CSleeper>::getInstance()->sleep(1000);
        waited += 1000;
        if (IDirectSoundBuffer_GetCurrentPosition(buffer->m_buffer, &play, NULL) < 0) {
            RimTrace("CAudioManVoiceBack::getPlayCursor():  Failed to get Voice Buffer play offset!\n");
            return FALSE;
        }
    }
    *cursor = (u32)buffer->m_data + play;
    return TRUE;
}

// Prepares the buffer for the wave: its rate, the voice's settings, both
// frames (filled, the first one loaded at once) and the play position 0.
// PON_TEST: conv=thiscall ret=int seeds=128 use=voice use=bank poke=0x4F000104:{0x101|0x301|0x101|0x101}
// PON_TEST: stub=0x000DD4C8:{0|1|1|1|1|1|1} out=0x000DD4C8:1:{0x40600100} stub=0x000DD4FE:{0|1|1|1|1|1}
// PON_TEST: out=0x000DD4FE:1:{0x40500100} stub=0x000E1FB5:{0|1|1|1|1} stub=0x000E25AC:{1|0|1|1|1|1|1|0|1}
// PON_TEST: stub=0x00258928:{0|0x80000000|1} poke=0x4F00019C:{0x100|0x1000}
PON_FUNC(0x000E1167) BOOL CAudioManVoiceBack::setupBuffer() {
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    CAudioManWaveBack* wave = NULL;
    if (m_flags & FLAG_BUFFER_SETUP)
        return TRUE;
    if (!bank->getWave(m_wave, &wave)) {
        RimTrace("CAudioManVoiceBack::setupBuffer():  Failed to get source Wave!\n");
        return FALSE;
    }
    u32 position = 0;
    CAudioManVoiceBuffer* buffer = NULL;
    if (!bank->getVoiceBuffer(m_index, &buffer)) {
        RimTrace("CAudioManVoiceBack::setupBuffer():  Failed to get Voice Buffer!\n");
        return FALSE;
    }
    if (!buffer->setSampleRate(wave->m_header->m_sampleRate)) {
        RimTrace("CAudioManVoiceBack::setupBuffer():  Failed to set Voice Buffer's sample rate!\n");
        return FALSE;
    }
    setGain(m_gain);
    setPitch(m_pitch);
    setReverbWetness(m_reverbWetness);
    setChannelGains(m_channelGains[0], m_channelGains[1], m_channelGains[2], m_channelGains[3], m_channelGains[4],
                    m_channelGains[5]);
    if (m_type == TYPE_3D) {
        setPosition(&m_position);
        setMinMaxDistance(m_minDistance, m_maxDistance);
        setVelocity(&m_velocity);
    }
    CAudioManVoiceFrame* frames = getFrames();
    if (!frames[0].setup(&frames[1], m_index, 0, m_wave)) {
        RimTrace("CAudioManVoiceBack::setupBuffer():  Voice %i failed to setup Frame 0!\n", m_index);
        return FALSE;
    }
    frames[0].fill();
    frames[0].update(0xFFFFFFFF, &position);
    if (!frames[1].setup(&frames[0], m_index, 1, m_wave)) {
        RimTrace("CAudioManVoiceBack::setupBuffer():  Voice %i failed to setup Frame 1!\n", m_index);
        return FALSE;
    }
    frames[1].fill();
    u32 size = wave->m_header->m_size;
    m_wavePosition = frames[0].m_size < size ? frames[0].m_size : size;
    if (IDirectSoundBuffer_SetCurrentPosition(buffer->m_buffer, 0) < 0) {
        RimTrace("CAudioManVoiceBack::setupBuffer():  Failed to set play cursor to start of Voice Buffer!\n");
        return FALSE;
    }
    m_flags |= FLAG_BUFFER_SETUP;
    return TRUE;
}

// Once: the base, then the back end's defaults and the default settings.
// PON_TEST: conv=thiscall args=int,int,{0|1} ret=int use=voice stub=0x000E3E48:{0|1|1} stub=0x000E0F75:{0|1}
// PON_TEST: execute=0x000F062B
PON_FUNC(0x000E1300) BOOL CAudioManVoiceBack::setup(s32 index, s32 wave, s32 type) {
    BOOL ok = FALSE;
    if (m_flags & FLAG_BACK_SETUP)
        return TRUE;
    if (!CAudioManVoice::setup(index, wave, type)) {
        RimTrace("CAudioManVoiceBack::setup():  Failed to setup base!\n");
        shutdown();
        return ok;
    }
    m_flags &= ~(u32)(FLAG_BUFFER_SETUP | FLAG_STARVING);
    m_state = STATE_READY;
    voiceDefaults(this);
    m_flags |= FLAG_BACK_SETUP;
    voiceClearGains(this);
    ok = TRUE;
    if (!reset()) {
        RimTrace("CAudioManVoiceBack::setup():  Failed to reset!\n");
        shutdown();
        return FALSE;
    }
    return ok;
}

// Starts the wave for a play state: a pending stop is cancelled, otherwise a
// play command is queued; asking again for what is already playing is
// reported (TRUE when it is the same wave and play state).
// PON_TEST: conv=thiscall args={5|6},{7|8} ret=int use=voice poke=0x4F000124:{0|1|2|3} poke=0x4F000114:{1|2}
// PON_TEST: poke=0x4F000118:{5|6} poke=0x4F000120:{7|8} stub=0x000E1167:{0|1|1}
PON_FUNC(0x000E13F5) BOOL CAudioManVoiceBack::play(s32 wave, s32 playState) {
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    u32 commands = m_commands;
    if ((u8)(commands & COMMAND_STOP) == COMMAND_STOP) {
        commands &= ~(u32)COMMAND_STOP;
    } else if (m_state != STATE_PLAYING && (u8)(commands & COMMAND_PLAY) != COMMAND_PLAY) {
        commands |= COMMAND_PLAY;
    } else {
        if (m_wave == wave && m_playState == playState) {
            RimTrace("CAudioManVoiceBack::play():  Duplicate play command!\n");
            return TRUE;
        }
        RimTrace("CAudioManVoiceBack::play():  Voice attempted to double-play!\n");
        return FALSE;
    }
    m_commands = commands;
    m_wave = wave;
    m_playState = playState;
    if (!setupBuffer()) {
        m_wave = -1;
        m_playState = -1;
        m_commands &= ~(u32)COMMAND_PLAY;
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100} stub=0x000E0FD3:{0|1}
PON_FUNC(0x000E1480) BOOL CAudioManVoiceBack::startBuffer() {
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    return playInternal();
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100} stub=0x000E102A:{0|1}
PON_FUNC(0x000E148E) BOOL CAudioManVoiceBack::stopBuffer() {
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    return stopInternal();
}

// Done when the play cursor passed the end of the wave in a frame (that
// frame's end mark is consumed); a voice that is not playing is done, a
// looping wave never.
// PON_TEST: conv=thiscall args=ptr ret=int seeds=256 use=voice use=bank poke=0x4F000114:{2|2|2|2|0}
// PON_TEST: stub=0x000DD4C8:{0|1|1|1|1|1} out=0x000DD4C8:1:{0x40600100} poke=0x40600104:{0x101|0x101|0x105}
// PON_TEST: stub=0x000E10A0:{0|1|1|1|1} out=0x000E10A0:0:{0x40400010|0x40400090|0x40400130|0x40400190}
// PON_TEST: poke=0x4F000128:{0x40400040|0x40400150|0x40400100} poke=0x4F000198:0x40400000 poke=0x4F0001D0:0x40400100
// PON_TEST: poke=0x4F0001B4:{-1|0x50|0x10} poke=0x4F0001EC:{-1|0x20|0x60} poke=0x4F000198:{0x40400000|0xFFFFFFFF}
PON_FUNC(0x000E149C) BOOL CAudioManVoiceBack::getIsPlaybackDone(BOOL* done) {
    BOOL result;
    if (m_state != STATE_PLAYING) {
        result = TRUE;
    } else {
        CAudioManWaveBack* wave = NULL;
        CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
        if (!bank->getWave(m_wave, &wave)) {
            RimTrace("CAudioManVoiceBack::getIsPlaybackDone():  Failed to get playing Wave!\n");
            return FALSE;
        }
        result = FALSE;
        if ((u8)(wave->m_flags & CAudioManWave::FLAG_LOOPING) != CAudioManWave::FLAG_LOOPING) {
            u32 cursor = 0xFFFFFFFF;
            if (!getPlayCursor(&cursor)) {
                RimTrace("CAudioManVoiceBack::getIsPlaybackDone():  Failed to get play cursor!\n");
                return FALSE;
            }
            CAudioManVoiceFrame* frames = getFrames();
            for (u32 i = 0; i < 2; i++) {
                s32 end = frames[i].m_endOffset;
                if (end != -1) {
                    u32 pos = (u32)frames[i].m_data + end;
                    if (pos != 0xFFFFFFFF && voicePassed(m_lastCursor, pos, cursor)) {
                        result = TRUE;
                        frames[i].m_endOffset = -1;
                    }
                    break;
                }
            }
        }
    }
    *done = result;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int stub=0x000E102A:{0|1}
PON_FUNC(0x000E156E) BOOL CAudioManVoiceBack::pauseInternal() {
    if (!stopInternal()) {
        RimTrace("CAudioManVoiceBack::pauseInternal():  Failed to stop Voice!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int stub=0x000E0FD3:{0|1}
PON_FUNC(0x000E1589) BOOL CAudioManVoiceBack::resumeInternal() {
    if (!playInternal()) {
        RimTrace("CAudioManVoiceBack::resumeInternal():  Failed to play Voice!\n");
        return FALSE;
    }
    return TRUE;
}

// Counted; only the first pause of a playing voice stops the buffer.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100|0x100|0x100} poke=0x4F000174:{0|0|3}
// PON_TEST: poke=0x4F000114:{2|1|2} stub=0x000E156E:{0|1}
PON_FUNC(0x000E15A4) BOOL CAudioManVoiceBack::pause() {
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    if (m_pauseCount == 0 && m_state == STATE_PLAYING && !pauseInternal()) {
        RimTrace("CAudioManVoiceBack::pause():  Failed to pause Voice!\n");
        return FALSE;
    }
    m_pauseCount++;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100|0x100|0x100} poke=0x4F000174:{0|1|1|3}
// PON_TEST: poke=0x4F000114:{2|1|2} stub=0x000E1589:{0|1}
PON_FUNC(0x000E15D9) BOOL CAudioManVoiceBack::resume() {
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    if (m_pauseCount != 0 && --m_pauseCount == 0 && m_state == STATE_PLAYING && !resumeInternal()) {
        RimTrace("CAudioManVoiceBack::resume():  Failed to resume Voice!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int stub=0x000E149C:{0|1|1} out=0x000E149C:0:{0|1|2}
PON_FUNC(0x000E160D) BOOL CAudioManVoiceBack::stateStopping() {
    BOOL done = FALSE;
    if (!getIsPlaybackDone(&done)) {
        RimTrace("CAudioManVoiceBack::stateStopping():  Failed to determine if playback is done!\n");
        return FALSE;
    }
    if (done == TRUE)
        m_state = STATE_DONE;
    return TRUE;
}

// A frame the cursor reached before it was filled pauses the voice until the
// frames caught up.
// PON_TEST: conv=thiscall ret=int use=voice use=bank use=wav poke=0x4F000184:{1|5|1|5} poke=0x4F0001BC:{1|1|5}
// PON_TEST: poke=0x4F000104:{0x101|0x501|0x101|0x501} poke=0x40600108:0x00070002
PON_FUNC(0x000E1646) BOOL CAudioManVoiceBack::handleStarvation() {
    CAudioManVoiceFrame* frames = getFrames();
    if ((u8)(frames[0].m_flags & CAudioManVoiceFrame::FLAG_STARVING) == CAudioManVoiceFrame::FLAG_STARVING ||
        (u8)(frames[1].m_flags & CAudioManVoiceFrame::FLAG_STARVING) == CAudioManVoiceFrame::FLAG_STARVING) {
        if (!(m_flags & FLAG_STARVING)) {
            CAudioManWaveBack* wave = NULL;
            if (!CSingleton<CAudioManBankBack>::getInstance()->getWave(m_wave, &wave))
                goto failed;
            RimTrace("CAudioManVoiceBack::handleStarvation():  Starving Frame detected (Wave %u:%u)!  Pausing Voice "
                     "and attempting recovery...\n",
                     (u32)wave->m_file, (u32)wave->m_sample);
            pause();
            m_flags |= FLAG_STARVING;
        }
    } else if (m_flags & FLAG_STARVING) {
        CAudioManWaveBack* wave = NULL;
        if (!CSingleton<CAudioManBankBack>::getInstance()->getWave(m_wave, &wave)) {
        failed:
            RimTrace("CAudioManVoiceBack::handleStarvation():  Failed to get source Wave!\n");
            return FALSE;
        }
        RimTrace("CAudioManVoiceBack::handleStarvation():  Starvation recovery complete (Wave %u:%u).\n",
                 (u32)wave->m_file, (u32)wave->m_sample);
        m_flags &= ~(u32)FLAG_STARVING;
        resume();
    }
    return TRUE;
}

// Stops when playback is done; otherwise runs the frames with the play
// cursor, handles starvation and, unless starving, reports a queued wave that
// started and a loop point that was passed.
// PON_TEST: conv=thiscall ret=int seeds=256 use=voice use=bank poke=0x4F000104:{0x101|0x101|0x501}
// PON_TEST: stub=0x000E149C:{1|1|1|1|0} out=0x000E149C:0:{0|0|0|1} stub=0x000E10A0:{1|1|1|0}
// PON_TEST: out=0x000E10A0:0:{0x40400010|0x40400090|0x40400130|0x40400190} stub=0x000DD4C8:{1|1|1|1|0}
// PON_TEST: out=0x000DD4C8:1:{0x40600100} poke=0x40600104:{0x105|0x101|0x105}
// PON_TEST: poke=0x4F000128:{0x40400040|0x40400150|0x40400100} poke=0x4F000198:0x40400000 poke=0x4F0001D0:0x40400100
// PON_TEST: poke=0x4F0001B0:{-1|0x50|0x10} poke=0x4F0001E8:{-1|0x20|0x60} poke=0x4F0001AC:{-1|0x30|0x10}
// PON_TEST: poke=0x4F0001E4:{-1|0x20|0x70}
PON_FUNC(0x000E171C) BOOL CAudioManVoiceBack::statePlaying() {
    BOOL done = FALSE;
    if (!getIsPlaybackDone(&done)) {
        RimTrace("CAudioManVoiceBack::statePlaying():  Failed to determine if playback is done!\n");
        return FALSE;
    }
    if (done == TRUE) {
        stopInternal();
        m_state = STATE_DONE;
        return TRUE;
    }
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    CAudioManWaveBack* wave = NULL;
    u32 cursor = 0xFFFFFFFF;
    if (!getPlayCursor(&cursor)) {
        RimTrace("CAudioManVoiceBack::statePlaying():  Failed to grab Voice's play cursor!\n");
        return FALSE;
    }
    if (!bank->getWave(m_wave, &wave)) {
        RimTrace("CAudioManVoiceBack::statePlaying():  Failed to grab target Wave!\n");
        return FALSE;
    }
    CAudioManVoiceFrame* frames = getFrames();
    for (s32 i = 0; i < 2; i++)
        frames[i].update(cursor, &m_wavePosition);
    handleStarvation();
    if (!(m_flags & FLAG_STARVING)) {
        for (u32 i = 0; i < 2; i++) {
            s32 offset = frames[i].m_queueOffset;
            if (offset != -1) {
                u32 pos = (u32)frames[i].m_data + offset;
                if (pos != 0xFFFFFFFF && voicePassed(m_lastCursor, pos, cursor)) {
                    CSingleton<CAudioManPerformanceBack>::getInstance()->onPlayStatePlayingQueued(m_playState);
                    m_wave = m_queuedWave;
                    m_queuedWave = -1;
                    frames[i].m_queueOffset = -1;
                }
                break;
            }
        }
    }
    if ((u8)(wave->m_flags & CAudioManWave::FLAG_LOOPING) == CAudioManWave::FLAG_LOOPING &&
        !(m_flags & FLAG_STARVING)) {
        for (u32 i = 0; i < 2; i++) {
            s32 offset = frames[i].m_loopOffset;
            if (offset != -1) {
                u32 pos = (u32)frames[i].m_data + offset;
                if (pos != 0xFFFFFFFF && voicePassed(m_lastCursor, pos, cursor)) {
                    CSingleton<CAudioManPerformanceBack>::getInstance()->onPlayStateLooped(m_playState);
                    frames[i].m_loopOffset = -1;
                }
                break;
            }
        }
    }
    if (!(m_flags & FLAG_STARVING))
        m_lastCursor = cursor;
    return TRUE;
}

// Runs the state handlers until the state stops changing or one fails; a
// failure moves the voice to purge (or, when it already was there, to none).
// PON_TEST: conv=thiscall ret=int seeds=256 poke=0x4F000104:{0x101|0x101|0x101|0x1}
// PON_TEST: poke=0x4F000114:{0|1|2|3|4|5|6|7|8|9|-1} stub=0x000E171C:{0|1} stub=0x000E160D:{0|1}
// PON_TEST: stub=0x000E07FE:{0|1} stub=0x000E0EFD:{0|1} out=0x000E171C:ecx@0x14:{4|2|8}
// PON_TEST: out=0x000E160D:ecx@0x14:{4|3} out=0x000E07FE:ecx@0x14:{5|8} out=0x000E0EFD:ecx@0x14:{7|6}
PON_FUNC(0x000E18E0) BOOL CAudioManVoiceBack::update() {
    if (!(m_flags & FLAG_BACK_SETUP))
        return FALSE;
    BOOL done = FALSE;
    BOOL ok;
    do {
        s32 state = m_state;
        switch (state) {
        case STATE_NONE:
        case STATE_READY:
        case STATE_FRAMES_STOPPING:
        case STATE_FINISHED:
        case STATE_PURGE:
            ok = TRUE;
            break;
        case STATE_PLAYING:
            ok = statePlaying();
            break;
        case STATE_STOPPING:
            ok = stateStopping();
            break;
        case STATE_DONE:
            ok = stateDone();
            break;
        case STATE_FINISHING:
            ok = stateFinishing();
            break;
        default:
            RimTrace("CAudioManVoiceBack::update():  Invalid state %i!\n", state);
            ok = FALSE;
            break;
        }
        if (!ok || state == m_state)
            done = TRUE;
    } while (!done);
    if (!ok) {
        RimTrace("CAudioManVoiceBack::update():  Failed to update state!\n");
        if (m_state != STATE_PURGE) {
            m_state = STATE_PURGE;
        } else {
            RimTrace("CAudioManVoiceBack::update():  Voice will be purged!\n");
            m_state = STATE_NONE;
        }
    }
    return TRUE;
}
