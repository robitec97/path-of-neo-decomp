// AudioManVoiceBuffer.cpp - CAudioManVoiceBuffer (see AudioManVoiceBuffer.h),
// 0x000E19A0-0x000E2072. One translation unit by its .rdata: the vftable
// (0x00296B10) and its messages (0x00296B14-0x00297007), between
// CAudioManVoiceBack's messages and CAudioManVoiceFrame's vftable. File name
// after the class (a hypothesis).
#include "NoisePilot3/unknown/AudioManVoiceBuffer.h"

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Chain.h"
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Heap.h"
#include "NoisePilot3/unknown/AudioManBackViews.h"
#include "NoisePilot3/unknown/AudioManBankBack.h"
#include "NoisePilot3/unknown/NP3DirectSound.h"
#include "unknown/RimTrace.h"

extern "C" void* memset(void* dst, int value, unsigned int size);   // CRT 0x001F9DF0 (transparent)

// ---- other translation units -------------------------------------------------------------
PON_REF(0x000EF426, &CHeap::getIsAllocationPossible);
PON_REF(0x000DD536, &CAudioManBankBack::setupFormatMono);
PON_REF(0x000DD585, &CAudioManBankBack::setupFormatStereo);
PON_REF(0x000DD5D4, &CAudioManBankBack::setupFormatSurround);
// NP3New<u8> 0x000C7D32 / NP3Delete<u8> 0x000E3A19: config/symbols.d/NP3.tsv.

// DSMIXBIN_* (dsound.h) and the lowest volume the buffers use (mB).
enum {
    MIXBIN_FRONT_LEFT = 0,
    MIXBIN_FRONT_RIGHT = 1,
    MIXBIN_FRONT_CENTER = 2,
    MIXBIN_LOW_FREQUENCY = 3,
    MIXBIN_BACK_LEFT = 4,
    MIXBIN_BACK_RIGHT = 5,
    MIXBIN_3D_FRONT_LEFT = 6,
    MIXBIN_3D_FRONT_RIGHT = 7,
    MIXBIN_3D_BACK_LEFT = 8,
    MIXBIN_3D_BACK_RIGHT = 9,
    MIXBIN_I3DL2 = 10,
};
#define VOLUME_MIN (-8000)

// The mix bin lists are built in the frame as MSVC laid them out: the pairs
// 0x40 bytes before the DSMIXBINS header (setGainSurround, setMixBins), or
// right after it (setGainLFE, setGainReverb); the tests compare them there.
struct MixBinsBefore {
    NP3MixBinVolumePair pairs[8];
    NP3MixBins bins;
};
struct MixBinsAfter {
    NP3MixBins bins;
    NP3MixBinVolumePair pair;
};

// "buffer": a set-up buffer at `this` (type 0-3 or invalid), its DirectSound
// buffer 0x40510000, data 0x40400100 (0x200 bytes), rate 44100.
// PON_FIXTURE buffer: poke=0x4F000104:{1|1|1|1|0} poke=0x4F000108:{0|1|2|3|4|0|1|2|3|7}
// PON_FIXTURE buffer: poke=0x4F00010C:0x40510000 poke=0x4F000110:0x40400100 poke=0x4F000114:0x200
// PON_FIXTURE buffer: poke=0x4F000118:44100

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000E19A0) CAudioManVoiceBuffer::CAudioManVoiceBuffer() {
    m_isSetup = 0;
    m_buffer = NULL;
    m_data = NULL;
    m_size = 0;
    m_sampleRate = 0;
    m_type = CAudioManVoice::TYPE_2D_MONO;
}

// PON_TEST: conv=thiscall ret=int use=buffer stub=0x00258944:{0|0x80000000|1} stub=0x00257AE1:{0|0x80000005}
// PON_TEST: out=0x00258944:3:{0x40600000} out=0x00258944:4:{0x100}
PON_FUNC(0x000E19CA) BOOL CAudioManVoiceBuffer::clear() {
    void* ptr1 = NULL;
    u32 bytes1 = 0;
    if (!m_isSetup)
        return FALSE;
    if (IDirectSoundBuffer_Lock(m_buffer, 0, m_size, &ptr1, &bytes1, NULL, NULL, 2) < 0) {
        RimTrace("CAudioManVoiceBuffer::clear():  Failed to lock Buffer!\n");
        return FALSE;
    }
    memset(m_data, 0, m_size);
    if (IDirectSoundBuffer_Unlock(m_buffer, ptr1, bytes1, NULL, 0) < 0) {
        RimTrace("CAudioManVoiceBuffer::clear():  Failed to unlock Buffer!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=buffer stub=0x00258928:{0|0x80000000|1}
PON_FUNC(0x000E1A3F) BOOL CAudioManVoiceBuffer::rewind() {
    if (!m_isSetup)
        return FALSE;
    if (IDirectSoundBuffer_SetCurrentPosition(m_buffer, 0) < 0) {
        RimTrace("CAudioManVoiceBuffer::rewind():  Failed to rewind!\n");
        return FALSE;
    }
    return TRUE;
}

// 2D voices: front left / right, center, back left / right. 3D voices send
// the same five values to the 3D bins in another order (an original slip:
// the second value goes to the 3D back left, the third to the 3D front right,
// the fifth to the center).
// PON_TEST: conv=thiscall args=int,int,int,int,int ret=int use=buffer stub=0x00258870:{0|0x80000000|1}
// PON_TEST: deref=0x00258870:1:4 deref=0x00258870:1@-0x40:0x28
PON_FUNC(0x000E1A66) BOOL CAudioManVoiceBuffer::setGainSurround(s32 frontLeft, s32 frontRight, s32 center,
                                                              s32 backLeft, s32 backRight) {
    MixBinsBefore mix;
    if (!m_isSetup)
        return FALSE;
    s32 type = m_type;
    if (type == CAudioManVoice::TYPE_3D) {
        mix.bins.lpMixBinVolumePairs = mix.pairs;
        mix.pairs[0].lVolume = frontLeft;
        mix.pairs[1].lVolume = frontRight;
        mix.pairs[2].lVolume = center;
        mix.pairs[3].lVolume = backLeft;
        mix.bins.dwMixBinCount = 5;
        mix.pairs[0].dwMixBin = MIXBIN_3D_FRONT_LEFT;
        mix.pairs[1].dwMixBin = MIXBIN_3D_BACK_LEFT;
        mix.pairs[2].dwMixBin = MIXBIN_3D_FRONT_RIGHT;
        mix.pairs[3].dwMixBin = MIXBIN_3D_BACK_RIGHT;
        mix.pairs[4].dwMixBin = MIXBIN_FRONT_CENTER;
    } else if (type == CAudioManVoice::TYPE_2D_MONO || type == CAudioManVoice::TYPE_2D_STEREO ||
               type == CAudioManVoice::TYPE_2D_SURROUND) {
        mix.bins.lpMixBinVolumePairs = mix.pairs;
        mix.pairs[0].lVolume = frontLeft;
        mix.pairs[1].lVolume = frontRight;
        mix.pairs[2].lVolume = center;
        mix.bins.dwMixBinCount = 5;
        mix.pairs[0].dwMixBin = MIXBIN_FRONT_LEFT;
        mix.pairs[1].dwMixBin = MIXBIN_FRONT_RIGHT;
        mix.pairs[2].dwMixBin = MIXBIN_FRONT_CENTER;
        mix.pairs[3].dwMixBin = MIXBIN_BACK_LEFT;
        mix.pairs[3].lVolume = backLeft;
        mix.pairs[4].dwMixBin = MIXBIN_BACK_RIGHT;
    } else {
        RimTrace("CAudioManVoiceBuffer::setGainSurround():  Invalid type %u!\n", type);
        return FALSE;
    }
    mix.pairs[4].lVolume = backRight;
    if (IDirectSoundBuffer_SetMixBinVolumes_8(m_buffer, &mix.bins) < 0) {
        RimTrace("CAudioManVoiceBuffer::setGainSurround():  Failed to set surround gain!\n");
        return FALSE;
    }
    return TRUE;
}

// Not for 2D mono / stereo voices (no LFE bin).
// PON_TEST: conv=thiscall args=int ret=int use=buffer stub=0x00258870:{0|0x80000000|1}
// PON_TEST: deref=0x00258870:1:4 deref=0x00258870:1@8:8
PON_FUNC(0x000E1B58) BOOL CAudioManVoiceBuffer::setGainLFE(s32 gain) {
    MixBinsAfter mix;
    if (!m_isSetup)
        return FALSE;
    if (m_type == CAudioManVoice::TYPE_2D_MONO || m_type == CAudioManVoice::TYPE_2D_STEREO)
        return TRUE;
    mix.bins.lpMixBinVolumePairs = &mix.pair;
    mix.pair.lVolume = gain;
    mix.bins.dwMixBinCount = 1;
    mix.pair.dwMixBin = MIXBIN_LOW_FREQUENCY;
    if (IDirectSoundBuffer_SetMixBinVolumes_8(m_buffer, &mix.bins) < 0) {
        RimTrace("CAudioManVoiceBuffer::setGainLFE():  Failed to set LFE gain!\n");
        return FALSE;
    }
    return TRUE;
}

// Not for 2D surround voices (no reverb send).
// PON_TEST: conv=thiscall args=int ret=int use=buffer stub=0x00258870:{0|0x80000000|1}
// PON_TEST: deref=0x00258870:1:4 deref=0x00258870:1@8:8
PON_FUNC(0x000E1BB5) BOOL CAudioManVoiceBuffer::setGainReverb(s32 gain) {
    MixBinsAfter mix;
    if (!m_isSetup)
        return FALSE;
    if (m_type != CAudioManVoice::TYPE_2D_SURROUND) {
        mix.bins.lpMixBinVolumePairs = &mix.pair;
        mix.pair.lVolume = gain;
        mix.bins.dwMixBinCount = 1;
        mix.pair.dwMixBin = MIXBIN_I3DL2;
        if (IDirectSoundBuffer_SetMixBinVolumes_8(m_buffer, &mix.bins) < 0) {
            RimTrace("CAudioManVoiceBuffer::setGainReverb():  Failed to set reverb gain!\n");
            return FALSE;
        }
    }
    return TRUE;
}

// The type's mix bins, all at the lowest volume: 3D voices the four 3D bins,
// center, reverb and LFE; mono the five speakers' bins and reverb; stereo
// left / right twice for center and back, reverb twice; surround the six
// speaker bins.
// PON_TEST: conv=thiscall ret=int use=buffer stub=0x00259006:{0|0x80000000|1}
// PON_TEST: deref=0x00259006:1:4 deref=0x00259006:1@-0x40:0x30
PON_FUNC(0x000E1C08) BOOL CAudioManVoiceBuffer::setMixBins() {
    MixBinsBefore mix;
    memset(&mix.bins, 0, sizeof(mix.bins));
    mix.bins.lpMixBinVolumePairs = mix.pairs;
    s32 type = m_type;
    if (type == CAudioManVoice::TYPE_3D) {
        mix.bins.dwMixBinCount = 7;
        mix.pairs[0].dwMixBin = MIXBIN_3D_FRONT_LEFT;
        mix.pairs[1].dwMixBin = MIXBIN_3D_BACK_LEFT;
        mix.pairs[2].dwMixBin = MIXBIN_3D_FRONT_RIGHT;
        mix.pairs[3].dwMixBin = MIXBIN_3D_BACK_RIGHT;
        mix.pairs[4].dwMixBin = MIXBIN_FRONT_CENTER;
        mix.pairs[5].dwMixBin = MIXBIN_I3DL2;
        mix.pairs[6].dwMixBin = MIXBIN_LOW_FREQUENCY;
        mix.pairs[6].lVolume = VOLUME_MIN;
    } else if (type == CAudioManVoice::TYPE_2D_MONO) {
        mix.bins.dwMixBinCount = 6;
        mix.pairs[0].dwMixBin = MIXBIN_FRONT_LEFT;
        mix.pairs[1].dwMixBin = MIXBIN_FRONT_RIGHT;
        mix.pairs[2].dwMixBin = MIXBIN_FRONT_CENTER;
        mix.pairs[3].dwMixBin = MIXBIN_BACK_LEFT;
        mix.pairs[4].dwMixBin = MIXBIN_BACK_RIGHT;
        mix.pairs[5].dwMixBin = MIXBIN_I3DL2;
    } else if (type == CAudioManVoice::TYPE_2D_STEREO) {
        mix.bins.dwMixBinCount = 8;
        mix.pairs[0].dwMixBin = MIXBIN_FRONT_LEFT;
        mix.pairs[1].dwMixBin = MIXBIN_FRONT_RIGHT;
        mix.pairs[2].dwMixBin = MIXBIN_FRONT_CENTER;
        mix.pairs[3].dwMixBin = MIXBIN_FRONT_CENTER;
        mix.pairs[4].dwMixBin = MIXBIN_BACK_LEFT;
        mix.pairs[5].dwMixBin = MIXBIN_BACK_RIGHT;
        mix.pairs[6].dwMixBin = MIXBIN_I3DL2;
        mix.pairs[7].dwMixBin = MIXBIN_I3DL2;
        mix.pairs[7].lVolume = VOLUME_MIN;
        mix.pairs[6].lVolume = VOLUME_MIN;
    } else if (type == CAudioManVoice::TYPE_2D_SURROUND) {
        mix.bins.dwMixBinCount = 6;
        mix.pairs[0].dwMixBin = MIXBIN_FRONT_LEFT;
        mix.pairs[1].dwMixBin = MIXBIN_FRONT_RIGHT;
        mix.pairs[2].dwMixBin = MIXBIN_FRONT_CENTER;
        mix.pairs[3].dwMixBin = MIXBIN_LOW_FREQUENCY;
        mix.pairs[4].dwMixBin = MIXBIN_BACK_LEFT;
        mix.pairs[5].dwMixBin = MIXBIN_BACK_RIGHT;
    } else {
        RimTrace("CAudioManVoiceBuffer::setMixBins():  Invalid Voice type %u!\n", type);
        return FALSE;
    }
    for (s32 i = 0; i < 6; i++)
        mix.pairs[i].lVolume = VOLUME_MIN;
    if (IDirectSoundBuffer_SetMixBins(m_buffer, &mix.bins) < 0) {
        RimTrace("CAudioManVoiceBuffer::setMixBins():  Failed to set mixbins on buffer!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=buffer poke=0x4F00010C:{0|0x40510000}
PON_FUNC(0x000E1D62) BOOL CAudioManVoiceBuffer::shutdown() {
    if (m_buffer) {
        IDirectSoundBuffer_Release(m_buffer);
        m_buffer = NULL;
    }
    NP3Delete<u8>(m_data, TRUE);
    m_size = 0;
    m_sampleRate = 0;
    m_isSetup = 0;
    m_type = CAudioManVoice::TYPE_2D_MONO;
    return TRUE;
}

// Silence, optionally the play position back to 0, every gain at the lowest.
// PON_TEST: conv=thiscall args={0|1|2} ret=int use=buffer stub=0x000E19CA:{0|1|1} stub=0x000E1A3F:{0|1}
PON_FUNC(0x000E1D9B) BOOL CAudioManVoiceBuffer::reset(BOOL rewindToo) {
    if (!m_isSetup)
        return FALSE;
    if (!clear()) {
        RimTrace("CAudioManVoiceBuffer::reset():  Failed to clear!\n");
        return FALSE;
    }
    if (rewindToo == TRUE && !rewind()) {
        RimTrace("CAudioManVoiceBuffer::reset():  Failed to rewind Buffer!\n");
        return FALSE;
    }
    setGainSurround(VOLUME_MIN, VOLUME_MIN, VOLUME_MIN, VOLUME_MIN, VOLUME_MIN);
    setGainReverb(VOLUME_MIN);
    setGainLFE(VOLUME_MIN);
    return TRUE;
}

// Shuts down (its own shutdown()), then ~CHeapBase.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000E1DFF) CAudioManVoiceBuffer::~CAudioManVoiceBuffer() {
    shutdown();
}

// Once: two frames of the type's size (one channel of 0x1FEC bytes for 3D and
// mono voices, two of 0x7FB0 for stereo, six of 0xE300 for surround), a
// DirectSound buffer bound to them (3D voices with the 3D flags), its mix bins
// and headroom (600 for 2D voices), then a reset.
// PON_TEST: conv=thiscall args={0|1|2|3|4},0x40700100 ret=int seeds=128 poke=0x4F000104:{0|0|0|1}
// PON_TEST: out=0x000EF426:1:{0|1|1|1|1|1} out=0x000C7D32:0:{0x40C00000} poke=0x0030ACD0:0x40900100
// PON_TEST: stub=0x00259E7F:{0|0x80000000|1|1|1} stub=0x00259698:{0|0x80000000|1|1}
// PON_TEST: stub=0x000E1C08:{0|1|1|1} stub=0x00258854:{0|0x80000000|1} deref=0x00259E7F:1:0x18
PON_FUNC(0x000E1E37) BOOL CAudioManVoiceBuffer::setup(s32 type, const void* format) {
    BOOL ok = FALSE;
    BOOL possible = FALSE;
    if (m_isSetup == 1)
        return TRUE;
    m_type = type;
    u32 flags;
    u32 channels;
    u32 frameBytes;
    const char* failure;
    switch (type) {
    case CAudioManVoice::TYPE_3D:
        flags = 0x20010;
        channels = 1;
        frameBytes = 0x1FEC;
        break;
    case CAudioManVoice::TYPE_2D_MONO:
        flags = 0;
        channels = 1;
        frameBytes = 0x1FEC;
        break;
    case CAudioManVoice::TYPE_2D_STEREO:
        flags = 0;
        channels = 2;
        frameBytes = 0x7FB0;
        break;
    case CAudioManVoice::TYPE_2D_SURROUND:
        flags = 0;
        channels = 6;
        frameBytes = 0xE300;
        break;
    default:
        RimTrace("CAudioManVoiceBuffer::setup():  Invalid Voice type %u!\n", type);
        goto failed;
    }
    {
        u32 size = frameBytes * channels * 2;
        CHeap::getIsAllocationPossible(size, &possible);
        if (!possible) {
            failure = "CAudioManVoiceBuffer::setup():  Not enough memory for data buffer!\n";
            goto report;
        }
        NP3New<u8>(m_data, size);
        memset(m_data, 0, size);
        NP3BufferDesc desc;
        memset(&desc, 0, sizeof(desc));
        desc.lpwfxFormat = (void*)format;
        desc.dwSize = sizeof(desc);
        desc.dwFlags = flags;
        desc.dwBufferBytes = 0;
        desc.lpMixBins = NULL;
        desc.dwInputMixBin = 0;
        if (IDirectSound_CreateSoundBuffer(CSingleton<CAudioManBack>::getInstance()->m_directSound, &desc, &m_buffer,
                                           NULL) < 0) {
            failure = "CAudioManVoiceBuffer::setup():  Failed to create buffer!\n";
            goto report;
        }
        if (IDirectSoundBuffer_SetBufferData(m_buffer, m_data, size) < 0) {
            failure = "CAudioManVoiceBuffer::setup():  Failed to bind to data buffer!\n";
            goto report;
        }
        if (!setMixBins()) {
            failure = "CAudioManVoiceBuffer::setup():  Failed to set mixbins!\n";
            goto report;
        }
        if (IDirectSoundBuffer_SetHeadroom(m_buffer, m_type == CAudioManVoice::TYPE_3D ? 0 : 600) < 0) {
            failure = "CAudioManVoiceBuffer::setup():  Failed to set buffer headroom!\n";
            goto report;
        }
        m_size = size;
        m_sampleRate = ((const NP3WaveFormat*)format)->nSamplesPerSec;
        m_isSetup = 1;
        ok = TRUE;
        reset(TRUE);
        return ok;
    }
report:
    RimTrace(failure);
failed:
    shutdown();
    return ok;
}

// A new format at another rate (the bank's format of the buffer's type),
// with the mix bins bound again.
// PON_TEST: conv=thiscall args={44100|22050|0x5622} ret=int seeds=128 use=buffer use=fmt
// PON_TEST: stub=0x0025967C:{0|0x80000000|1|1} stub=0x000E1C08:{0|1|1} deref=0x0025967C:1:0x14
// PON_FIXTURE fmt: poke=0x0030ACC4:0x40800100 execute=0x000DD536,0x000DD585,0x000DD5D4
PON_FUNC(0x000E1FB5) BOOL CAudioManVoiceBuffer::setSampleRate(u32 rate) {
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    NP3WaveFormatExtensible surround;
    NP3WaveFormat format;
    if (!m_isSetup)
        return FALSE;
    if (m_sampleRate == rate)
        return TRUE;
    s32 type = m_type;
    const void* chosen;
    if (type == CAudioManVoice::TYPE_3D) {
        bank->setupFormatMono(rate, &format);
        chosen = &format;
    } else if (type == CAudioManVoice::TYPE_2D_MONO) {
        bank->setupFormatMono(rate, &format);
        chosen = &format;
    } else if (type == CAudioManVoice::TYPE_2D_STEREO) {
        bank->setupFormatStereo(rate, &format);
        chosen = &format;
    } else if (type == CAudioManVoice::TYPE_2D_SURROUND) {
        bank->setupFormatSurround(rate, &surround);
        chosen = &surround;
    } else {
        RimTrace("CAudioManVoiceBuffer::setSampleRate():  Unknown voice type %u!\n", type);
        return FALSE;
    }
    if (IDirectSoundBuffer_SetFormat(m_buffer, chosen) < 0) {
        RimTrace("CAudioManVoiceBuffer::setSampleRate():  Failed to set format!\n");
        return FALSE;
    }
    if (!setMixBins()) {
        RimTrace("CAudioManVoiceBuffer::setSampleRate():  Failed to rebind mixbins!\n");
        return FALSE;
    }
    m_sampleRate = rate;
    return TRUE;
}
