// AudioManVoice.h - CAudioManVoice, the audio manager's voice: one hardware
// (DirectSound) buffer that plays waves. CAudioManVoiceBack (the back end) and
// CAudioManVoiceFront (the game thread's mirror) derive from it.
//
// Class name from RTTI (.?AVCAudioManVoice@@, base CHeapBase, vftable
// 0x002978C0, 5 slots) and the message "CAudioManVoice::operator=():  Failed
// to setup this Voice!". Code: AudioManVoice.cpp (0x000E3DB0-0x000E3EBB; file
// name after the class, a hypothesis). Member names are descriptive: the voice
// types (m_type) are those of CAudioManBankBack::setup's messages ("3D",
// "2DMono", "2DStereo", "2DSurround" Voice lists) and of CAudioManVoiceBack's
// "Voice is not 3D!" test (type 0).
#pragma once
#include "NoisePilot3/unknown/HeapBase.h"

class CAudioManVoice : public CHeapBase {
public:
    enum {
        FLAG_SETUP = 0x1,
    };
    // m_type (also the index of the bank's voice lists).
    enum {
        TYPE_3D = 0,
        TYPE_2D_MONO = 1,
        TYPE_2D_STEREO = 2,
        TYPE_2D_SURROUND = 3,
    };

    CAudioManVoice();                                                // 0x000E3DB0
    virtual ~CAudioManVoice();                                       // 0x000E3E82 (slot 0: 0x000E3EA0)
    virtual CAudioManVoice& operator=(const CAudioManVoice& other);  // slot 1, 0x000E3DD5
    virtual BOOL operator==(const CAudioManVoice& other);            // slot 2, 0x000E3E1F
    virtual BOOL setup(s32 index, s32 wave, s32 type);               // slot 3, 0x000E3E48
    virtual BOOL shutdown();                                         // slot 4, 0x000E3E6F

    u32 m_flags;     // 0x04 FLAG_SETUP; the derived classes use bits 8 and up
    s32 m_index;     // 0x08 the voice's handle over all voice lists (-1 = none)
    s32 m_wave;      // 0x0C the wave it was captured for
    s32 m_type;      // 0x10 TYPE_* (1 when not set up)
};
PON_SIZE(CAudioManVoice, 0x14);
