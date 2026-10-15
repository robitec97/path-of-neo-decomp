// AudioManWaveFront.h - CAudioManWaveFront, the game thread's mirror of a wave:
// it asks the back end to load the wave while it has users and to unload it
// when it has none, and keeps the back end's handle; and
// CAudioManWaveFrontCallback, a load notification the bank keeps per wave.
//
// Class names from RTTI (.?AVCAudioManWaveFront@@, base CAudioManWave,
// vftable 0x0029A9A0, 7 slots; CChain<CAudioManWaveFrontCallback> names the
// callback type, which has no vftable) and the messages
// "CAudioManWaveFront::operator=()", "::setup()", "::unload()", "::update()".
// Code: AudioManWaveFront.cpp (0x000ED3FC-0x000ED8A7; file name after the
// class, a hypothesis). The other method names, the states and the members are
// descriptive (see docs/findings/AudioManWaveFront.md).
#pragma once
#include "NoisePilot3/unknown/AudioManWave.h"

// A callback for the loads of one wave: called (failed, wave handle, user1,
// user2) when the wave has loaded or failed to load. 16 bytes, no vftable;
// operator= / operator== are out of line (the chain's code calls them).
class CAudioManWaveFrontCallback {
public:
    typedef void (*Callback)(BOOL failed, s32 wave, u32 user1, u32 user2);

    // 0x000E694E: all zero (out of line; one body with every CTrainLink<T>'s
    // constructor; defined in AudioManBankFront.cpp, whose range holds it).
    CAudioManWaveFrontCallback();
    // Empty, out of line: the folded empty function 0x00023ECD.
    ~CAudioManWaveFrontCallback();
    CAudioManWaveFrontCallback& operator=(const CAudioManWaveFrontCallback& other);   // 0x000ED3FC
    BOOL operator==(const CAudioManWaveFrontCallback& other);                         // 0x000ED41F

    u32 m_waveId;          // 0x00 the wave's file (low half) and sample (high half)
    Callback m_callback;   // 0x04
    u32 m_user1;           // 0x08
    u32 m_user2;           // 0x0C
};
PON_SIZE(CAudioManWaveFrontCallback, 0x10);

class CAudioManWaveFront : public CAudioManWave {
public:
    enum {
        FLAG_FRONT_SETUP = 0x100,
    };
    // m_state (update() runs one handler per state until the state settles).
    enum {
        STATE_NONE = 0,         // not loaded (6/7 return here; shutdown() waits for it)
        STATE_LOAD = 1,         // send the load request
        STATE_LOADING = 2,      // waiting for the back end
        STATE_LOADED = 3,
        STATE_UNLOAD = 4,       // send the unload request
        STATE_UNLOADING = 5,    // reload if it has users again, else done
        STATE_DONE = 6,
        STATE_FAILED = 7,       // update() failed once; a second failure purges the wave
    };

    CAudioManWaveFront();                                            // 0x000ED44B
    virtual ~CAudioManWaveFront();                                   // 0x000ED786 (slot 0: 0x000ED88C)
    virtual BOOL setup(s32 handle, u16 sample, u16 file, u32 offset, BOOL streaming, BOOL looping,
                       BOOL queueable, BOOL budgeted, BOOL priority9, BOOL priority10,
                       BOOL priorityUp);                             // slot 3, 0x000ED530
    virtual BOOL shutdown();                                         // slot 4, 0x000ED61D
    virtual CAudioManWaveFront& operator=(const CAudioManWaveFront& other);   // slot 5, 0x000ED476
    virtual BOOL update();                                           // slot 6, 0x000ED7BE

    // Another load attempt: restarts the load unless the wave is loaded.
    BOOL retryLoad();                                                // 0x000ED5B4
    // A loaded wave goes to STATE_UNLOAD.
    BOOL unload();                                                   // 0x000ED5D6
    // The back end's notifications (through the bank).
    BOOL onLoadFailed();                                             // 0x000ED66F
    BOOL onLoaded(s32 backHandle, u16 channels);                     // 0x000ED6A1
    // State handlers.
    BOOL stateLoad();                                                // 0x000ED6EC
    BOOL stateUnload();                                              // 0x000ED74B
    BOOL stateUnloading();                                           // 0x000ED607

    u32 getId() const { return *(const u32*)&m_file; }   // file | sample << 16 (one dword read)

    // Inline helpers of the original (out-of-line copies in the bank's range).
    BOOL addUser();      // 0x000E40B6: users + 1 unless 0xFFFF
    BOOL removeUser();   // 0x000E40CC: users - 1 unless 0

    u32 m_state;          // 0x14 STATE_*
    s32 m_backHandle;     // 0x18 the back end's handle of the loaded wave (-1 = none)
    u16 m_users;          // 0x1C captures not released ("aged" waves have none)
    u16 m_loadAttempts;   // 0x1E
    u16 m_channels;       // 0x20 the loaded wave's channel count (1 mono, 2 stereo, 6 surround)
};
PON_SIZE(CAudioManWaveFront, 0x24);
