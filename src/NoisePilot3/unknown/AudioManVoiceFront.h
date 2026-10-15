// AudioManVoiceFront.h - CAudioManVoiceFront, the game thread's mirror of a
// voice: it keeps the voice's gain, pitch, pan, reverb wetness, 3D position,
// distances, Doppler factor and channel gains, marks what changed, and sends
// the changes to the back end once per update (commit()).
//
// Class name from RTTI (.?AVCAudioManVoiceFront@@, base CAudioManVoice,
// vftable 0x0029A4E0, 8 slots) and the messages
// "CAudioManVoiceFront::operator=()", "::setPosition()", "::setMinMaxDistance()",
// "::setDopplerFactor()", "::setup()", "::commit3D()", "::commit()",
// "::update()". Code: AudioManVoiceFront.cpp (0x000EBFC6-0x000ED3FB; file
// name after the class, a hypothesis). The other names and the members are
// descriptive (see docs/findings/AudioManVoiceFront.md).
#pragma once
#include "NoisePilot3/unknown/AudioManVoice.h"
#include "NoisePilot3/unknown/NP3Instance.h"

class CAudioManVoiceFront : public CAudioManVoice {
public:
    enum {
        FLAG_FRONT_SETUP = 0x100,
        FLAG_FORCE_3D = 0x200,   // set by setup(): commit() recomputes the 3D settings at once
    };
    // m_dirty: what commit() still has to send.
    enum {
        DIRTY_GAIN = 0x01,
        DIRTY_PITCH = 0x02,
        DIRTY_PAN = 0x04,
        DIRTY_REVERB = 0x08,
        DIRTY_POSITION = 0x10,
        DIRTY_DISTANCE = 0x20,
        DIRTY_DOPPLER = 0x40,
        DIRTY_CHANNEL_GAINS = 0x80,
    };

    CAudioManVoiceFront();                                           // 0x000EBFC6
    virtual ~CAudioManVoiceFront();                                  // 0x000EC43D (slot 0: 0x000EC98F)
    virtual BOOL setup(s32 index, s32 wave, s32 type);               // slot 3, 0x000EC9AB
    virtual BOOL shutdown();                                         // slot 4, 0x000EC25E
    virtual CAudioManVoiceFront& operator=(const CAudioManVoiceFront& other);   // slot 5, 0x000EC0FB
    // Slot 6: the base's test, then the front set-up bits are equal.
    virtual BOOL operator==(const CAudioManVoiceFront& other);      // slot 6, 0x000EC234
    virtual BOOL update(BOOL a1);                                    // slot 7, 0x000ED3D4

    BOOL getIsFrontSetup();                                          // 0x000EC337
    BOOL setPriority(u32 priority);                                  // 0x000EC341
    BOOL setPosition(const CAudioManVector* position);               // 0x000EC35B
    BOOL setGain(f32 gain);                                          // 0x000EC4A6: 0.0001..1
    BOOL setPitch(f32 pitch);                                        // 0x000EC4F4: 0.25..4
    BOOL setPan(f32 left, f32 right);                                // 0x000EC53E: 0.0001..1 each
    BOOL setReverbWetness(f32 wetness);                              // 0x000EC5B9: 0..1
    BOOL setMinMaxDistance(f32 minDistance, f32 maxDistance);        // 0x000EC602
    BOOL setDopplerFactor(f32 factor);                               // 0x000EC6A7: 0..10
    BOOL setChannelGains(f32 g0, f32 g1, f32 g2, f32 g3, f32 g4, f32 g5);   // 0x000EC701: 0.0001..1
    // Every setting back to its default, marked to be sent.
    BOOL setDefaults();                                              // 0x000EC855
    BOOL commit(BOOL a1);                                            // 0x000ED2E3
    BOOL commit3D(BOOL a1);                                          // 0x000ECACC
    BOOL commitGain(BOOL a1);                                        // 0x000ECFE4
    BOOL commitPitch(BOOL a1);                                       // 0x000ED065
    BOOL commitPan(BOOL a1);                                         // 0x000ED0C9
    BOOL commitReverbWetness(BOOL a1);                               // 0x000ED156
    BOOL commitChannelGains(BOOL a1);                                // 0x000ED1BD

    CAudioManVector* getSteps() { return (CAudioManVector*)m_steps; }

    u32 m_dirty;                    // 0x14 DIRTY_*
    f32 m_gain;                     // 0x18
    f32 m_panLeft;                  // 0x1C
    f32 m_panRight;                 // 0x20
    f32 m_pitch;                    // 0x24
    CAudioManVector m_position;     // 0x28
    f32 m_minDistance;              // 0x38
    f32 m_maxDistance;              // 0x3C
    CAudioManVector m_lastPosition; // 0x40 the position at the last commit3D()
    // 0x50 CAudioManVector[5]: the last five position steps (the velocity is
    // their mean with the newest one). Raw storage, so that the constructor
    // and destructor can run MSVC's eh vector iterators over it, as the original does.
    u32 m_steps[5 * 4];
    f32 m_gain3D;                   // 0xA0 the gain with distance and direction applied (3D voices)
    f32 m_channelGains[6];          // 0xA4
    f32 m_reverbWetness;            // 0xBC
    f32 m_dopplerFactor;            // 0xC0
    u32 m_priority;                 // 0xC4
};
PON_SIZE(CAudioManVoiceFront, 0xC8);

// The audio manager's vector arithmetic (cdecl, the result through the hidden
// first argument; emitted in this file's range).
CAudioManVector operator+(const CAudioManVector& a, const CAudioManVector& b);   // 0x000EC3A3
CAudioManVector operator-(const CAudioManVector& a, const CAudioManVector& b);   // 0x000EC3F0
