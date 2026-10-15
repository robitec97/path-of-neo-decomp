// AudioManVoiceBuffer.h - CAudioManVoiceBuffer, one DirectSound buffer of the
// audio manager's back end: two frames of PCM data (bound with SetBufferData)
// that a voice streams its waves through, its mix bins and their volumes.
//
// Class name from RTTI (.?AVCAudioManVoiceBuffer@@, base CHeapBase, vftable
// 0x00296B10: one slot, the vector deleting destructor 0x000DDA1C, emitted in
// CAudioManBankBack's range, which creates the buffers as one array). Code:
// AudioManVoiceBuffer.cpp (0x000E19A0-0x000E2072). Method names from the
// messages (clear, rewind, setGainSurround, setGainLFE, setGainReverb,
// setMixBins, reset, setup, setSampleRate) or descriptive.
#pragma once
#include "NoisePilot3/unknown/AudioManVoice.h"

struct IDirectSoundBuffer;

class CAudioManVoiceBuffer : public CHeapBase {
public:
    CAudioManVoiceBuffer();               // 0x000E19A0
    virtual ~CAudioManVoiceBuffer();      // 0x000E1DFF (slot 0: 0x000DDA1C)

    // The compiler's vector deleting destructor (slot 0).
    void* vectorDeletingDestructor(u32 flags);                    // 0x000DDA1C

    BOOL clear();                                                 // 0x000E19CA: zero the data
    BOOL rewind();                                                // 0x000E1A3F: play position 0
    // Front left/right, center, back left/right (mB); 3D voices use the 3D
    // mix bins. The LFE and reverb gains have their own setters.
    BOOL setGainSurround(s32 frontLeft, s32 frontRight, s32 center, s32 backLeft, s32 backRight);   // 0x000E1A66
    BOOL setGainLFE(s32 gain);                                    // 0x000E1B58
    BOOL setGainReverb(s32 gain);                                 // 0x000E1BB5
    BOOL setMixBins();                                            // 0x000E1C08
    BOOL shutdown();                                              // 0x000E1D62
    BOOL reset(BOOL rewindToo);                                   // 0x000E1D9B
    BOOL setup(s32 type, const void* format);                     // 0x000E1E37
    BOOL setSampleRate(u32 rate);                                 // 0x000E1FB5
    // m_isSetup != 0 (one body with sfFileDataBlock::IsOpen).
    BOOL update();                                                // 0x00117B6A

    u32 m_isSetup;                // 0x04
    s32 m_type;                   // 0x08 CAudioManVoice::TYPE_* (1 when not set up)
    IDirectSoundBuffer* m_buffer; // 0x0C
    u8* m_data;                   // 0x10 two frames, bound to the buffer
    u32 m_size;                   // 0x14 bytes of m_data
    u32 m_sampleRate;             // 0x18 the format's rate
};
PON_SIZE(CAudioManVoiceBuffer, 0x1C);
