// NP3Instance.h - CNP3Instance, the base class of NoisePilot3's playing sounds
// (CNP3SampleInstance, CNP3PresetInstance, CNP3SequenceInstance), and
// CAudioManVector, the audio manager's 3D vector, which it holds.
//
// Class names and the CNP3Instance base from RTTI (vftable 0x0028E804, 25
// slots, slot 24 _purecall; derived vftables 0x00290C2C / 0x0028F194 /
// 0x00291A0C). Code: NP3Instance.cpp (0x000D1B61-0x000D223B; file name after
// the class, a hypothesis). Method names come from the messages
// "CNP3Instance::operator=()" and "CNP3Instance::setMinMaxDistance()" and from
// the CNP3 methods that call each slot ("CNP3::setGain()" -> slot 8, ...);
// slots 12 / 19 (setReverbWetness / setDopplerFactor) from the messages of
// CNP3SampleInstance's overrides ("CNP3SampleInstance::setReverbWetness():
// Failed to set base!", "...::setDopplerFactor():  Failed to set base!"), the
// getters (slots 13 / 20) after them; the others are descriptive.
#pragma once
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Chain.h"
#include "NoisePilot3/unknown/HeapBase.h"

// The audio manager's vector: vptr + x, y, z (RTTI .?AVCAudioManVector@@, no
// base class, vftable 0x0028A95C: scalar deleting destructor, operator=,
// operator==). It has NoisePilot3's class-level operators but no CHeapBase.
// Constructor / destructor / scale are emitted with the audio manager's code
// (another file); slots 0 and 2 are emitted in NP3.cpp's range.
class CAudioManVector {
public:
    CAudioManVector();                                                   // 0x000E3B24: (0, 0, 0)
    CAudioManVector(const CAudioManVector& other) : x(other.x), y(other.y), z(other.z) {}
    virtual ~CAudioManVector();                                          // 0x000E3B6B (out of line)
    virtual CAudioManVector& operator=(const CAudioManVector& other);    // slot 1, 0x000F062B (folded)
    virtual BOOL operator==(const CAudioManVector& other);               // slot 2, 0x000C9CAA
    // *out = *this * s (TRUE). Name descriptive.
    BOOL scale(f32 s, CAudioManVector* out);                             // 0x000E3B72
    // Added for AudioManVector.cpp (0x000E3B24-0x000E3DAF; names descriptive
    // except normalize(), which has a message):
    CAudioManVector(f32 x, f32 y, f32 z);                                // 0x000E3B3F
    BOOL negate();                                                       // 0x000E3BD4: scale(-1, this)
    BOOL getLength(f32* out);                                            // 0x000E3BE5
    BOOL getDistanceSquared(const CAudioManVector* other, f32* out);     // 0x000E3C35
    BOOL normalize();                                                    // 0x000E3C82
    BOOL cross(const CAudioManVector* other, CAudioManVector* out);      // 0x000E3CEA: *out = this x other
    BOOL getDistance(const CAudioManVector* other, f32* out);            // 0x000E3D79

    // `delete` of a vector (vftable slot 0; compiler-generated, NP3.cpp's range).
    void* scalarDeletingDestructor(u32 flags);                           // 0x000C9CE5

    NP3_CLASS_OPERATORS

    f32 x;   // 0x04
    f32 y;   // 0x08
    f32 z;   // 0x0C
};
PON_SIZE(CAudioManVector, 0x10);

// A sound's state callback: (event, sound type (slot 24), instance index,
// user word 1, user word 2). Names descriptive.
typedef void (*NP3InstanceCallback)(s32 event, s32 type, s32 index, u32 user1, u32 user2);

class CNP3Instance : public CHeapBase {
public:
    CNP3Instance();                                                          // 0x000D1B61
    virtual ~CNP3Instance();                                                 // slot 0 (0x000D2220); 0x000D1FA4
    // Slot 0, the compiler's scalar deleting destructor, written out: clang
    // emits a trap for an abstract class's own.
    void* scalarDeletingDestructor(u32 flags);                               // 0x000D2220
    virtual CNP3Instance& operator=(const CNP3Instance& other);              // slot 1, 0x000D1C28
    virtual BOOL equalsFlags(const CNP3Instance& other);                     // slot 2, 0x000E3304 (folded)
    virtual BOOL setup(s32 index, u16 soundId, NP3InstanceCallback callback, u32 user1, u32 user2);  // slot 3
    virtual BOOL shutdown();                                                 // slot 4
    virtual BOOL pause();                                                    // slot 5
    virtual BOOL resume(BOOL all);                                           // slot 6
    virtual BOOL setCallback(NP3InstanceCallback callback, u32 user1, u32 user2);  // slot 7
    virtual BOOL setGain(f32 gain);                                          // slot 8
    virtual BOOL getGain(f32* out);                                          // slot 9
    virtual BOOL setPitch(f32 pitch);                                        // slot 10
    virtual BOOL getPitch(f32* out);                                         // slot 11
    virtual BOOL setReverbWetness(f32 wetness);                                      // slot 12 [0, 1]
    virtual BOOL getReverbWetness(f32* out);                                         // slot 13
    virtual BOOL setPosition(const CAudioManVector* position);               // slot 14
    virtual BOOL getPosition(CAudioManVector* out);                          // slot 15
    virtual BOOL setMinMaxDistanceMultiplier(f32 multiplier);                // slot 16
    virtual BOOL setMinMaxDistance(f32 minDistance, f32 maxDistance);        // slot 17
    virtual BOOL getMinMaxDistance(f32* minDistance, f32* maxDistance);      // slot 18
    virtual BOOL setDopplerFactor(f32 factor);                                       // slot 19 [0, 10]
    virtual BOOL getDopplerFactor(f32* out);                                         // slot 20
    virtual BOOL setChannelGains(f32 g0, f32 g1, f32 g2, f32 g3, f32 g4, f32 g5);       // slot 21
    virtual BOOL getChannelGains(f32* g0, f32* g1, f32* g2, f32* g3, f32* g4, f32* g5);  // slot 22
    virtual BOOL notify(s32 event);                                          // slot 23: calls the callback
    virtual s32 getType() = 0;                                               // slot 24 (0 sample, 1 preset, 2 sequence)

    // Resets every field but the flags (shutdown()'s body is also used by the
    // destructor, which calls it non-virtually).

    u32 m_flags;                      // 0x04 bit 0 set up
    s32 m_index;                      // 0x08 index in CNP3's instance chain
    u16 m_soundId;                    // 0x0C
    u16 m_pauseCount;                 // 0x0E
    f32 m_gain;                       // 0x10 [0x00283BC8 value, 1]
    f32 m_pitch;                      // 0x14
    f32 m_reverbWetness;              // 0x18 [0, 1]
    CAudioManVector m_position;       // 0x1C
    f32 m_distanceMultiplier;         // 0x2C
    f32 m_minDistance;                // 0x30
    f32 m_maxDistance;                // 0x34 1e9
    f32 m_dopplerFactor;              // 0x38 [0, 10]
    f32 m_channelGains[6];            // 0x3C
    NP3InstanceCallback m_callback;   // 0x54
    u32 m_user1;                      // 0x58
    u32 m_user2;                      // 0x5C
};
PON_SIZE(CNP3Instance, 0x60);
