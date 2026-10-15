// AudioManVoiceFrame.h - CAudioManVoiceFrame, one half of a voice's buffer:
// while the voice plays the other half, the frame is filled with the next
// bytes of the playing wave (copied from memory or read from the disc),
// wrapping for looping waves and continuing with a queued wave.
//
// Class name from RTTI (.?AVCAudioManVoiceFrame@@, base CHeapBase, vftable
// 0x0029700C: one slot, the scalar deleting destructor 0x000E272C). Code:
// AudioManVoiceFrame.cpp (0x000E2073-0x000E288B). Method names from the
// messages (fill, callbackLoaded, load, lock, unlock, setup, stateEmpty,
// statePreProcessing, stateLoadingFailed, update) or descriptive.
#pragma once
#include "NoisePilot3/unknown/HeapBase.h"

class CAudioManVoiceFrame : public CHeapBase {
public:
    enum {
        FLAG_SETUP = 0x1,
        FLAG_STOP = 0x2,          // stop requested: the frame winds down
        FLAG_STARVING = 0x4,      // the play cursor reached it before it was ready
        FLAG_ENDED = 0x8,         // the wave ended in this frame (the rest is silence)
        FLAG_LOCKED = 0x10,       // its part of the buffer is locked
    };
    // m_state (update()).
    enum {
        STATE_NONE = 0,
        STATE_EMPTY = 1,           // lock and load
        STATE_LOADING = 2,         // wait for the disc reads
        STATE_PRE_PROCESSING = 3,  // unlock
        STATE_PROCESSING = 4,
        STATE_READY = 5,           // wait for the play cursor
        STATE_LOADING_FAILED = 6,  // unlock once the reads are back
        STATE_FAILED = 7,
        STATE_PLAYING = 8,         // the cursor is inside: refill when it leaves
        STATE_REFILL = 9,          // back to empty
        STATE_STOPPED = 10,
        STATE_PURGE = 11,
    };

    CAudioManVoiceFrame();             // 0x000E2073
    virtual ~CAudioManVoiceFrame();    // 0x000E2574 (slot 0: 0x000E272C)

    BOOL fill();                                            // 0x000E20B3: none -> empty
    // Requests the stop when set up (one body with CNP3Preset::unload).
    BOOL stop();                                            // 0x000D353E
    BOOL getIsCursorInside(u32 cursor, BOOL* inside);       // 0x000E20D3
    BOOL stateLoading(BOOL inside);                         // 0x000E20F6
    BOOL stateProcessing(BOOL inside);                      // 0x000E2125
    BOOL stateReady(BOOL inside);                           // 0x000E2154
    BOOL stateFailed();                                     // 0x000E217F
    BOOL statePlaying(BOOL inside);                         // 0x000E2194
    // CDiskManBack completion callback (context: the expected size).
    static void callbackLoaded(u32 bytesRead, u32 expected, CAudioManVoiceFrame* frame);   // 0x000E21B2
    BOOL shutdown();                                        // 0x000E21E3
    // Fills the frame from *position (the voice's byte position in the wave).
    BOOL load(u32* position);                               // 0x000E2254
    BOOL lock();                                            // 0x000E2488
    BOOL unlock();                                          // 0x000E2509
    BOOL setup(CAudioManVoiceFrame* other, s32 voice, u32 index, s32 wave);   // 0x000E25AC
    BOOL stateEmpty(u32* position);                         // 0x000E265F
    BOOL statePreProcessing();                              // 0x000E26AE
    BOOL stateLoadingFailed();                              // 0x000E26FB
    BOOL update(u32 cursor, u32* position);                 // 0x000E2748

    u32 m_flags;                   // 0x04 FLAG_*
    CAudioManVoiceFrame* m_other;  // 0x08 the voice's other frame
    s32 m_voice;                   // 0x0C the voice (and voice buffer) handle
    u32 m_index;                   // 0x10 0 or 1: which half of the buffer
    s32 m_state;                   // 0x14 STATE_*
    u8* m_data;                    // 0x18 its half of the buffer's data
    u32 m_size;                    // 0x1C half the buffer
    s32 m_wave;                    // 0x20 the wave it reads
    s32 m_queuedWave;              // 0x24 the wave to continue with (-1 = none)
    u16 m_loadsDone;               // 0x28
    u16 m_loadsRequested;          // 0x2A
    s32 m_loopOffset;              // 0x2C where the wave wrapped (-1 = not in this frame)
    s32 m_queueOffset;             // 0x30 where the queued wave starts (-1)
    s32 m_endOffset;               // 0x34 where the wave ended (-1)
};
PON_SIZE(CAudioManVoiceFrame, 0x38);
