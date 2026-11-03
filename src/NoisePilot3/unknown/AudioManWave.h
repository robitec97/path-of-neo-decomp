// AudioManWave.h - CAudioManWave, the audio manager's wave: one sample of a
// source (sample WAD) file, with its attributes. CAudioManWaveBack (the back
// end, which loads it) and CAudioManWaveFront (the game thread's mirror)
// derive from it.
//
// Class name from RTTI (.?AVCAudioManWave@@, base CHeapBase, vftable
// 0x00297914, 5 slots) and the message "CAudioManWave::operator=():  Failed to
// setup this Wave!". Code: AudioManWave.cpp (0x000E3EBC-0x000E4076; file name
// after the class, a hypothesis); slot 2 (0x000E28B9) is emitted in
// CAudioManWaveBack's range. Member and flag names are descriptive, from how
// the back end uses them (see AudioManWaveBack.h, AudioManVoiceBack.h and
// docs/findings/AudioManBack.md).
#pragma once
#include "NoisePilot3/unknown/HeapBase.h"

class CAudioManWave : public CHeapBase {
public:
    // m_flags. Bits 1-7 are the attributes setup() takes; bits 8 and up
    // belong to the derived classes.
    enum {
        FLAG_SETUP = 0x1,
        FLAG_STREAMING = 0x2,     // "static/streaming Waves": only the first frames are kept in memory
        FLAG_LOOPING = 0x4,       // playback wraps to the start
        FLAG_QUEUEABLE = 0x8,     // "non-queueable Wave": read from the disc frame by frame, no body in memory
        FLAG_BUDGETED = 0x10,     // its body counts in the bank's memory total
        FLAG_PRIORITY_9 = 0x20,   // disc request priority 9 (else 7)
        FLAG_PRIORITY_10 = 0x40,  // disc request priority 10
        FLAG_PRIORITY_UP = 0x80,  // priority + 1, cache type 2
        FLAG_ATTRIBUTES = 0xFE,
    };

    CAudioManWave();                                                 // 0x000E3EFE
    virtual ~CAudioManWave();                                        // 0x000E4044 (slot 0: 0x000E405B)
    virtual CAudioManWave& operator=(const CAudioManWave& other);    // slot 1, 0x000E3F23
    // Slot 2: same file and sample, same flags except bits 4-6.
    virtual BOOL operator==(const CAudioManWave& other);             // slot 2, 0x000E28B9
    virtual BOOL setup(s32 handle, u16 sample, u16 file, u32 offset, BOOL streaming, BOOL looping,
                       BOOL queueable, BOOL budgeted, BOOL priority9, BOOL priority10,
                       BOOL priorityUp);                             // slot 3, 0x000E3FB2
    virtual BOOL shutdown();                                         // slot 4, 0x000E4034

    // Attribute setters (set the bit when the argument is 1, else clear it).
    // The linker kept one body per bit for every class with such a setter:
    // three of the copies are here, the others in earlier files.
    void setIsStreaming(BOOL on);    // 0x000C99F1
    BOOL setIsLooping(BOOL on);      // 0x000E3EBC: returns TRUE (EAX stays 1)
    void setIsQueueable(BOOL on);    // 0x000D3454
    void setIsBudgeted(BOOL on);     // 0x000E3ED2
    void setIsPriority9(BOOL on);    // 0x000E3EE8
    void setIsPriority10(BOOL on);   // 0x000D346A
    void setIsPriorityUp(BOOL on);   // 0x000D3480

    u32 m_flags;      // 0x04 FLAG_*
    u16 m_file;       // 0x08 source file (bank file slot)
    u16 m_sample;     // 0x0A sample index in that file (0xFFFF = none)
    s32 m_handle;     // 0x0C its handle (the back end: its index in the bank's wave list; -1 = none)
    u32 m_offset;     // 0x10 file offset of the wave's header (-1 = none)
};
PON_SIZE(CAudioManWave, 0x14);
