// AudioManPlayStateFront.h - CAudioManPlayStateFront, the game thread's mirror
// of a play state (a wave playing on a voice): it sends the back end the play,
// stop, pause, resume, enqueue and dequeue requests and reports the back end's
// notifications to the game's callback.
//
// Class name from RTTI (.?AVCAudioManPlayStateFront@@, base CAudioManPlayState,
// vftable 0x0029A108, 9 slots: setup() with the callback is a new virtual,
// slot 7) and the messages "CAudioManPlayStateFront::operator=()", "::setup()",
// "::onEnqueueFailed()", "::onDequeued()", "::enqueue()", "::dequeue()",
// "::onPlaying()", "::stateReady()", "::update()". Code:
// AudioManPlayStateFront.cpp (0x000EB7AB-0x000EBFC5; file name after the class,
// a hypothesis). The other names, the states and the events are descriptive.
#pragma once
#include "NoisePilot3/unknown/AudioManPlayState.h"

class CAudioManPlayStateFront : public CAudioManPlayState {
public:
    // The game's callback: (event, play state handle, user1, user2), cdecl.
    typedef void (*Callback)(s32 event, s32 playState, u32 user1, u32 user2);

    enum {
        FLAG_FRONT_SETUP = 0x100,
        FLAG_PAUSE_PENDING = 0x200,   // paused before the back end took the play request
    };
    // m_state.
    enum {
        STATE_NONE = 0,
        STATE_READY = 1,      // send the play request
        STATE_STARTING = 2,   // waiting for the back end
        STATE_PLAYING = 3,
        STATE_STOP = 4,       // send the stop request
        STATE_STOPPING = 5,
        STATE_STOPPED = 6,
        STATE_DONE = 7,
        STATE_FAILED = 8,     // update() failed once; a second failure purges the play state
    };
    // Callback events.
    enum {
        EVENT_PLAYING = 2,
        EVENT_FAILED = 3,
        EVENT_PLAYING_QUEUED = 4,
        EVENT_ENQUEUE_FAILED = 5,
        EVENT_DEQUEUED = 6,
        EVENT_STOPPED = 7,
        EVENT_LOOPED = 8,
    };

    CAudioManPlayStateFront();                                       // 0x000EB7C1
    virtual ~CAudioManPlayStateFront();                              // 0x000EBE97 (slot 0: 0x000EBFAA)
    virtual BOOL shutdown();                                         // slot 4, 0x000EBA5B
    virtual CAudioManPlayStateFront& operator=(const CAudioManPlayStateFront& other);   // slot 5, 0x000EB7F2
    // Slot 6: the base's test, then the front set-up bits are equal (one body
    // with the CNP3Instance-derived classes' slot 26).
    virtual BOOL operator==(const CAudioManPlayStateFront& other);  // slot 6, 0x000EB872
    virtual BOOL setup(s32 index, s32 wave, s32 voice, Callback callback, u32 user1,
                       u32 user2);                                   // slot 7, 0x000EB89C
    virtual BOOL update();                                           // slot 8, 0x000EBECF
    using CAudioManPlayState::setup;

    void setIsPausePending(BOOL on);                                 // 0x000EB7AB
    // Playing and no stop requested (inline; out-of-line copy 0x000EA6D9 in
    // the performance's range).
    BOOL getIsPlaying();                                             // 0x000EA6D9
    // Another play attempt (unless already playing): STATE_READY.
    BOOL play();                                                     // 0x000EB921
    BOOL stop();                                                     // 0x000EB946
    BOOL pause();                                                    // 0x000EBB0E
    BOOL resume(BOOL all);                                           // 0x000EBB79
    BOOL enqueue(s32 wave);                                          // 0x000EBBFC
    BOOL dequeue();                                                  // 0x000EBC9E
    BOOL notify(s32 event);                                          // 0x000EB970
    // The back end's notifications (through the performance).
    BOOL onPlaying(s32 backHandle);                                  // 0x000EBCFA
    BOOL onFailed();                                                 // 0x000EB98F
    BOOL onStopped();                                                // 0x000EB9B4
    BOOL onLooped();                                                 // 0x000EB9CF
    BOOL onEnqueueFailed();                                          // 0x000EB9E6
    BOOL onPlayingQueued();                                          // 0x000EBA18
    BOOL onDequeued();                                               // 0x000EBA30
    // State handlers.
    BOOL stateReady();                                               // 0x000EBDD6
    BOOL statePlaying();                                             // 0x000EB95B
    BOOL stateStop();                                                // 0x000EBE5C

    u32 m_state;          // 0x18 STATE_*
    s32 m_backHandle;     // 0x1C the back end's handle (-1 = none)
    u32 m_pauseCount;     // 0x20
    u32 m_playAttempts;   // 0x24
    u32 m_loopCount;      // 0x28
    Callback m_callback;  // 0x2C
    u32 m_user1;          // 0x30
    u32 m_user2;          // 0x34
};
PON_SIZE(CAudioManPlayStateFront, 0x38);

// A robbery: the performance takes over a voice from the play state
// `m_champ` for a new play request (rob()); when the robbed play state is
// removed, the thief's callback is told (event 9). Class name from RTTI
// (.?AVCAudioManPlayStateThief@@, base CHeapBase, vftable 0x00299468, 3 slots);
// members descriptive. Code in AudioManPerformanceFront.cpp.
class CAudioManPlayStateThief : public CHeapBase {
public:
    CAudioManPlayStateThief();                                                // 0x000EA6EF
    virtual ~CAudioManPlayStateThief();                                       // 0x000EA710 (slot 0: 0x000EAB33)
    virtual CAudioManPlayStateThief& operator=(const CAudioManPlayStateThief& other);   // slot 1, 0x000EA71B
    virtual BOOL operator==(const CAudioManPlayStateThief& other);            // slot 2, 0x000EA740
    // Slot 0, the compiler's scalar deleting destructor, written out: it calls
    // the out-of-line destructor, which rob() inlines.
    void* scalarDeletingDestructor(u32 flags);                                // 0x000EAB33

    CAudioManPlayStateFront::Callback m_callback;   // 0x04
    u32 m_user1;                                    // 0x08
    u32 m_user2;                                    // 0x0C
    s32 m_champ;                                    // 0x10 the robbed play state (-1 = none)
};
PON_SIZE(CAudioManPlayStateThief, 0x14);
