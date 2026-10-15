// AudioManVoiceBack.h - CAudioManVoiceBack, a voice as the audio manager's back
// end plays it: a voice buffer (CAudioManVoiceBuffer, by the voice's handle)
// streamed through two frames, its 3D / mix settings, and the play / stop /
// queue state the play states drive.
//
// Class name and base from RTTI (.?AVCAudioManVoiceBack@@, base
// CAudioManVoice, vftable 0x0029597C, 8 slots: the base's slots 0-4 with setup
// and shutdown overridden, then operator=, operator== and update). Code:
// AudioManVoiceBack.cpp (0x000E0504-0x000E199F). Method names from the
// messages (operator=, enqueue, dequeue, setGain, setPitch, setPosition,
// setMinMaxDistance, setVelocity, setChannelGains, playInternal, stopInternal,
// getPlayCursor, setupBuffer, setup, play, getIsPlaybackDone, pauseInternal,
// resumeInternal, pause, resume, stateStopping, handleStarvation,
// statePlaying, update) or descriptive.
#pragma once
#include "NoisePilot3/unknown/AudioManVoice.h"
#include "NoisePilot3/unknown/AudioManVoiceFrame.h"
#include "NoisePilot3/unknown/NP3Instance.h"

class CAudioManVoiceBack : public CAudioManVoice {
public:
    // m_flags, the back end's bits.
    enum {
        FLAG_BACK_SETUP = 0x100,
        FLAG_BUFFER_SETUP = 0x200,   // setupBuffer() done for the current wave
        FLAG_STARVING = 0x400,       // paused by handleStarvation()
    };
    // m_commands: requests triggerVoices (CAudioManBankBack) carries out.
    enum {
        COMMAND_PLAY = 0x1,
        COMMAND_STOP = 0x2,
        COMMAND_STOPPED = 0x4,       // the frames were told to stop
    };
    // m_state (update()).
    enum {
        STATE_NONE = 0,
        STATE_READY = 1,
        STATE_PLAYING = 2,
        STATE_STOPPING = 3,          // stopped: wait until playback is done
        STATE_DONE = 4,              // stop the frames
        STATE_FRAMES_STOPPING = 5,
        STATE_FINISHING = 6,         // drain the frames, then report
        STATE_FINISHED = 7,
        STATE_PURGE = 8,
    };

    CAudioManVoiceBack();                                                   // 0x000E0556
    virtual ~CAudioManVoiceBack();                                          // 0x000E090A (slot 0: 0x000E0976)
    virtual BOOL setup(s32 index, s32 wave, s32 type);                      // slot 3, 0x000E1300
    virtual BOOL shutdown();                                                // slot 4, 0x000E0851
    virtual CAudioManVoiceBack& operator=(const CAudioManVoiceBack& other); // slot 5, 0x000E0633
    virtual BOOL operator==(const CAudioManVoiceBack& other);               // slot 6, 0x000E0711
    virtual BOOL update();                                                  // slot 7, 0x000E18E0

    BOOL stop();                                 // 0x000E0755: cancel a pending play / request a stop
    BOOL setPan(s32 pan);                        // 0x000E0788: no effect, TRUE when set up
    BOOL setReverbWetness(s32 wetness);          // 0x000E0794
    BOOL startPlaying();                         // 0x000E07AB: state playing
    BOOL clearPlayCommand();                     // 0x000E07BC
    BOOL startStopping();                        // 0x000E07CA: state stopping
    BOOL clearStopCommand();                     // 0x000E07DB
    BOOL startFinishing();                       // 0x000E07E9: state finishing
    BOOL stateDone();                            // 0x000E07FE
    BOOL shutdownFrames();                       // 0x000E082B
    BOOL enqueue(s32 wave);                      // 0x000E0992
    BOOL dequeue();                              // 0x000E0AAE
    BOOL setGain(s32 gain);                      // 0x000E0B2D (mB)
    BOOL setPitch(s32 pitch);                    // 0x000E0B95 (cents)
    BOOL setPosition(const CAudioManVector* position);                     // 0x000E0C45
    BOOL setMinMaxDistance(f32 minDistance, f32 maxDistance);              // 0x000E0CE3
    BOOL setVelocity(const CAudioManVector* velocity);                     // 0x000E0DB0
    BOOL setChannelGains(s32 frontLeft, s32 frontRight, s32 center, s32 lfe, s32 backLeft,
                         s32 backRight);                                   // 0x000E0E4E
    BOOL stateFinishing();                       // 0x000E0EFD
    BOOL reset();                                // 0x000E0F75: default settings
    BOOL playInternal();                         // 0x000E0FD3
    BOOL stopInternal();                         // 0x000E102A
    BOOL getPlayCursor(u32* cursor);             // 0x000E10A0
    BOOL setupBuffer();                          // 0x000E1167
    BOOL play(s32 wave, s32 playState);          // 0x000E13F5
    BOOL startBuffer();                          // 0x000E1480: playInternal when set up
    BOOL stopBuffer();                           // 0x000E148E: stopInternal when set up
    BOOL getIsPlaybackDone(BOOL* done);          // 0x000E149C
    BOOL pauseInternal();                        // 0x000E156E
    BOOL resumeInternal();                       // 0x000E1589
    BOOL pause();                                // 0x000E15A4
    BOOL resume();                               // 0x000E15D9
    BOOL stateStopping();                        // 0x000E160D
    BOOL handleStarvation();                     // 0x000E1646
    BOOL statePlaying();                         // 0x000E171C
    // (m_flags >> 8) & 1; the kept copy of this body is the front end's.
    BOOL getIsBackSetup();                       // 0x000EC337

    s32 m_state;                  // 0x14 STATE_*
    s32 m_wave;                   // 0x18 the playing wave (-1)
    s32 m_queuedWave;             // 0x1C (-1)
    s32 m_playState;              // 0x20 the play state it plays for (-1)
    u32 m_commands;               // 0x24 COMMAND_*
    u32 m_lastCursor;             // 0x28 play cursor of the last statePlaying()
    s32 m_gain;                   // 0x2C mB
    s32 m_pitch;                  // 0x30 cents
    CAudioManVector m_position;   // 0x34
    f32 m_minDistance;            // 0x44
    f32 m_maxDistance;            // 0x48
    CAudioManVector m_velocity;   // 0x4C
    s32 m_channelGains[6];        // 0x5C front left, front right, center, LFE, back left, back right
    u32 m_pauseCount;             // 0x74
    s32 m_reverbWetness;          // 0x78 mB
    u32 m_wavePosition;           // 0x7C next byte of the wave to load
    // The two frames (CAudioManVoiceFrame[2]). MSVC builds and destroys the
    // array through its eh vector iterators, with the frame's constructor and
    // destructor by address; raw storage lets the reconstruction make the
    // same calls (clang would inline loops).
    u8 m_frameStorage[2 * 0x38];  // 0x80
    CAudioManVoiceFrame* getFrames() { return (CAudioManVoiceFrame*)m_frameStorage; }
};
PON_SIZE(CAudioManVoiceBack, 0xF0);
PON_OFFSET(CAudioManVoiceBack, m_frameStorage, 0x80);
