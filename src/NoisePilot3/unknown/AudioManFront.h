// AudioManFront.h - CAudioManFront, the audio manager's front end (game thread):
// a CSingleton that owns the courier to the back end (CAudioManBack, worker
// thread) and the update thread, and forwards the game's requests to the bank
// (waves, voices: CAudioManBankFront) and the performance (play states:
// CAudioManPerformanceFront); and CAudioManConfig, its set-up parameters.
//
// Class names and bases from RTTI (CAudioManFront: base CSingleton<CAudioManFront>,
// vftable 0x00298C00, 0x208 bytes (NP3New<CAudioManFront> 0x000CA88E);
// CAudioManConfig: base CHeapBase, vftable 0x00298BE8). Method names from the
// messages ("CAudioManFront::setFilenameSource()", "::play()",
// "::receivePackets()", "::procThreadUpdate()", "::updateCourier()",
// "::update()", "::setup()"); the forwarding methods are named after the bank
// and performance methods they call, the rest is descriptive. Code:
// AudioManFront.cpp (0x000E9737-0x000EA6D8; file name after the class, a
// hypothesis).
#pragma once
#include "NoisePilot3/unknown/Courier.h"
#include "NoisePilot3/unknown/Singleton.h"
#include "NoisePilot3/unknown/Thread.h"

class CAudioManVector;
// CAudioManPlayStateFront::Callback (AudioManPlayStateFront.h).
typedef void (*CAudioManPlayStateFront_Callback)(s32 event, s32 playState, u32 user1, u32 user2);
class CAudioManBankFront;
class CAudioManPerformanceFront;

// Packet command types and ids between the front and back couriers
// (descriptive; the back end's handlers are in the AudioManBack files).
enum {
    AUDIOMAN_CMD_SYSTEM = 0,        // front -> back: 0 frame done, 1 source file name
    AUDIOMAN_CMD_BANK = 1,          // front -> back: 0 load wave, 1 unload wave, 2 / 3 batch begin / end, 4-13 voices
    AUDIOMAN_CMD_PERFORMANCE = 2,   // front -> back: 0-6 play states, 7 / 8 reverb off / on, 9 reverb type,
                                    // 10 reverb wetness, 11 listener, 12 headphones
    AUDIOMAN_CMD_NOTIFY = 3,        // back -> front: ids 0-10 (receivePackets)
};

// The audio manager's set-up parameters (CNP3::setup builds one on its stack).
class CAudioManConfig : public CHeapBase {
public:
    CAudioManConfig();                                               // 0x000E9737
    virtual ~CAudioManConfig();                                      // 0x000E9785 (slot 0: 0x000E99EA)
    virtual CAudioManConfig& operator=(const CAudioManConfig& other);   // slot 1, 0x000E9790
    virtual BOOL operator==(const CAudioManConfig& other);             // slot 2, 0x000E9808
    // Name setters (emitted in CIMS's range): refused when 0x60 chars or longer.
    BOOL setDspImageName(const char* name);                          // 0x000C9996
    BOOL setSampleWadName(const char* name);                         // 0x000C99C2

    char m_dspImage[0x60];      // 0x04 DSP image file (passed to the back end)
    u32 m_courierSize;          // 0x64 courier ring size; also the back end's first parameter
    u32 m_numWaves;             // 0x68 the bank's wave list (CAudioManBankFront::setup)
    u32 m_num3DVoices;          // 0x6C
    u32 m_num2DMonoVoices;      // 0x70
    u32 m_num2DStereoVoices;    // 0x74
    u32 m_num2DSurroundVoices;  // 0x78
    u32 m_numPlayStates;        // 0x7C the performance's play state list
    char m_sampleWad[0x60];     // 0x80 primary source file (sample WAD)
    f32 m_E0;                   // 0xE0 30 (copied to CAudioManFront::m_80; not read in this file)
    f32* m_spaceGains;          // 0xE4 listener space gains (CAudioManPerformanceFront::setup)
    u32 m_numSpaceGains;        // 0xE8
};
PON_SIZE(CAudioManConfig, 0xEC);

// The source file names (index 0: the sample WAD).
#define AUDIOMAN_MAX_SOURCES 4
#define AUDIOMAN_MAX_FILENAME 0x60

class CAudioManFront : public CSingleton<CAudioManFront> {
public:
    CAudioManFront();                                                // 0x000E9A06
    virtual ~CAudioManFront();                                       // 0x000EA45F

    // The compiler's vector deleting destructor (slot 0), emitted in NP3.cpp's range.
    void* vectorDeletingDestructor(u32 flags);                       // 0x000CAA85

    BOOL setup(const CAudioManConfig* config);                       // 0x000EA4B8
    BOOL shutdown();                                                 // 0x000EA349
    BOOL update(BOOL updateVoices, BOOL send);                       // 0x000EA3C2
    BOOL updateCourier(BOOL send);                                   // 0x000EA2FC
    BOOL receivePackets();                                           // 0x000EA00D
    static void procThreadUpdate(void* context, s32 mode);           // 0x000EA2CE
    BOOL setFilenameSource(u32 index, const char* name, u32 flags);  // 0x000E9AE3

    // Bank (waves and voices).
    // The bank's captureWave (the callback type is CAudioManWaveFrontCallback::Callback).
    BOOL captureWave(u32 sample, u32 file, u32 offset, BOOL streaming, BOOL looping, BOOL queueable,
                     BOOL budgeted, BOOL priority9, BOOL priority10, BOOL priorityUp, void* callback, u32 user1,
                     u32 user2, s32* outWave, s32* outCallback);     // 0x000E9BB0
    BOOL releaseWave(s32 wave, BOOL stopPlayStates);                 // 0x000E9BD0
    BOOL unloadAgedWaves();                                          // 0x000E9BEB
    BOOL batchWaveLoadBegin();                                       // 0x000E9C04
    BOOL batchWaveLoadEnd();                                         // 0x000E9C1D
    BOOL removeWaveCallback(s32 wave, s32 callback);                 // 0x000E9C36
    BOOL setVoicePriority(s32 voice, u32 priority);                  // 0x000E9C51
    BOOL setVoiceGain(s32 voice, f32 gain);                          // 0x000E9C6C
    BOOL setVoicePitch(s32 voice, f32 pitch);                        // 0x000E9C95
    BOOL setVoiceReverbWetness(s32 voice, f32 wetness);              // 0x000E9CBE
    BOOL setVoicePosition(s32 voice, const CAudioManVector* position);   // 0x000E9CE7
    BOOL setVoiceMinMaxDistance(s32 voice, f32 minDistance, f32 maxDistance);   // 0x000E9D02
    BOOL setVoiceDopplerFactor(s32 voice, f32 factor);               // 0x000E9D34
    BOOL setVoiceChannelGains(s32 voice, f32 g0, f32 g1, f32 g2, f32 g3, f32 g4, f32 g5);   // 0x000E9D5D
    BOOL getIsEnoughVoicesFree(s32 wave, s32 type, BOOL* out);       // 0x000E9DE3

    // Performance (play states, listener).
    BOOL getListener(CAudioManVector** position, CAudioManVector** up, CAudioManVector** front);   // 0x000E9DAD
    BOOL setListener(const CAudioManVector* position, const CAudioManVector* up,
                     const CAudioManVector* front);                  // 0x000E9DC8
    BOOL play(s32 wave, s32 type, CAudioManPlayStateFront_Callback callback, u32 user1, u32 user2,
              s32* outVoice, s32* outPlayState);                     // 0x000E9DFE
    BOOL stop(s32 playState);                                        // 0x000E9EBE
    BOOL pause(s32 playState);                                       // 0x000E9ED9
    BOOL resume(s32 playState, BOOL a2);                             // 0x000E9EF4
    BOOL rob(s32 wave, BOOL is3D, u32 maxPriority, CAudioManPlayStateFront_Callback callback, u32 user1,
             u32 user2);                                             // 0x000E9F0F
    BOOL enqueue(s32 playState, s32 wave);                           // 0x000E9F2F
    BOOL dequeue(s32 playState);                                     // 0x000E9F4A
    BOOL getQueuedWave(s32 playState, s32* out);                     // 0x000E9F65
    BOOL activateReverb();                                           // 0x000E9F80
    BOOL deactivateReverb();                                         // 0x000E9F99
    BOOL setReverbType(u32 type);                                    // 0x000E9FB2
    BOOL setReverbWetness(f32 wetness);                              // 0x000E9FCD
    BOOL setIsUsingHeadphones(BOOL on);                              // 0x000E9FF2

    u32 m_isSetup;             // 0x04
    u32 m_backEndReady;        // 0x08 set by the back end's notification 0 (setup waits for it)
    u32 m_frame;               // 0x0C update() count
    CCourier m_courier;        // 0x10
    CThread m_thread;          // 0x54 runs procThreadUpdate
    f32 m_80;                  // 0x80 the configuration's m_E0
    u32 m_memoryUsed;          // 0x84 the back end's notification 10
    char m_filenames[AUDIOMAN_MAX_SOURCES][AUDIOMAN_MAX_FILENAME];   // 0x88 source files
};
PON_SIZE(CAudioManFront, 0x208);
