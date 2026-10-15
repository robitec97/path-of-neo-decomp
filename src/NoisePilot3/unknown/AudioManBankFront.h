// AudioManBankFront.h - CAudioManBankFront, the audio manager front end's bank:
// the waves the game captured (a CTrain ordered by wave id, each a
// CAudioManWaveFront mirroring the back end's wave), the voices in four lists
// (3D, 2D mono, 2D stereo, 2D surround) and the waves' load callbacks. A
// CSingleton (instance 0x0030ACE0).
//
// Class name and bases from RTTI (.?AVCAudioManBankFront@@, base
// CSingleton<CAudioManBankFront>, vftable 0x00298754: vector deleting
// destructor 0x000E999C, setup, shutdown, update; 0x15C bytes,
// NP3New<CAudioManBankFront> 0x000E98EE) and the messages
// "CAudioManBankFront::getWave()", "::removeWaveCallback()", "::onWaveLoaded()",
// "::removeWave()", "::removeVoice()", "::getVoice()",
// "::getIsEnoughVoicesFree()", "::setVoice*()", "::addWave()", "::addVoice()",
// "::captureVoice()", "::releaseVoice()", "::updateWaves()", "::updateVoices()",
// "::update()", "::unloadAgedWaves()", "::onWaveLoadingFailed()", "::setup()",
// "::captureWave()" (and "CAudioManBankBack::addWaveCallbackInternal()" in
// this class's addWaveCallback). Code: AudioManBankFront.cpp
// (0x000E4077-0x000E9736; file name after the class, a hypothesis), with the
// front end's chain instances (AudioManFrontChains.h). Other names descriptive.
#pragma once
#include "NoisePilot3/unknown/AudioManFrontChains.h"
#include "NoisePilot3/unknown/Singleton.h"

class CAudioManBankFront : public CSingleton<CAudioManBankFront> {
public:
    enum {
        NUM_VOICE_TYPES = 4,   // CAudioManVoice::TYPE_*
    };

    CAudioManBankFront();                                            // 0x000E84DB
    virtual ~CAudioManBankFront();                                   // 0x000E8540 (slot 0: 0x000E999C)
    virtual BOOL setup(u32 numWaves, u32 num3D, u32 num2DMono, u32 num2DStereo,
                       u32 num2DSurround);                           // slot 1, 0x000E85B8
    virtual BOOL shutdown();                                         // slot 2, 0x000E7C3F
    virtual BOOL update(BOOL ageWaves);                              // slot 3, 0x000E7CDB

    // Waves (handles are indices in m_waves).
    BOOL captureWave(u32 id, u32 file, u32 offset, u32 a4, u32 a5, u32 a6, u32 a7, u32 a8, u32 a9, u32 a10,
                     u32 a11, u32 a12, u32 a13, u32 a14, u32 a15);   // 0x000E8FEC
    BOOL releaseWave(s32 wave, BOOL stopPlayStates);                 // 0x000E63DD
    BOOL getWave(s32 wave, CAudioManWaveFront** out);                // 0x000E40F8
    BOOL getIsWaveLoaded(s32 wave, BOOL* out);                       // 0x000E412E
    BOOL addWave(const CAudioManWaveFront* wave, s32* outIndex);     // 0x000E49AA
    BOOL removeWave(s32 wave);                                       // 0x000E424B
    BOOL updateWaves(BOOL ageWaves);                                 // 0x000E66CF
    BOOL unloadAgedWaves();                                          // 0x000E7D22
    BOOL sendBankCommand2();                                         // 0x000E641F
    BOOL sendBankCommand3();                                         // 0x000E6453
    // The back end's notifications (through CAudioManFront::receivePackets).
    BOOL onWaveLoaded(s32 wave, s32 backHandle, u32 a3);             // 0x000E4198
    BOOL onWaveLoadingFailed(s32 wave);                              // 0x000E7DB8

    // Load callbacks.
    BOOL addWaveCallback(u32 waveId, CAudioManWaveFrontCallback::Callback callback, u32 user1, u32 user2,
                         s32* outIndex);                             // 0x000E41D2
    BOOL removeWaveCallback(s32 wave, s32 callback);                 // 0x000E415E
    BOOL removeCallback(s32 callback);                               // 0x000E40E1
    BOOL notifyWaveCallbacks(u32 waveId, s32 wave, BOOL failed);     // 0x000E5B6E
    BOOL removeWaveCallbacks(u32 waveId);                            // 0x000E5BCD

    // Voices (handles count over the four lists, in type order).
    BOOL getVoice(s32 voice, CAudioManVoiceFront** out);             // 0x000E45E2
    BOOL getIsEnoughVoicesFree(s32 wave, s32 type, BOOL* out);       // 0x000E4656
    BOOL captureVoice(s32 wave, s32 type, s32* outVoice);            // 0x000E6487
    BOOL releaseVoice(s32 voice);                                    // 0x000E664C
    BOOL addVoice(const CAudioManVoiceFront* voice, s32 type, s32* outIndex);   // 0x000E4A0E
    BOOL removeVoice(s32 index, s32 type);                           // 0x000E4288
    BOOL removeVoiceByHandle(s32 voice);                             // 0x000E4A67
    BOOL updateVoices();                                             // 0x000E6756
    BOOL setVoicePriority(s32 voice, u32 priority);                  // 0x000E4715
    BOOL setVoiceGain(s32 voice, f32 gain);                          // 0x000E475F
    BOOL setVoicePitch(s32 voice, f32 pitch);                        // 0x000E47AD
    BOOL setVoiceReverbWetness(s32 voice, f32 wetness);              // 0x000E47FB
    BOOL setVoicePosition(s32 voice, const CAudioManVector* position);   // 0x000E4849
    BOOL setVoiceMinMaxDistance(s32 voice, f32 minDistance, f32 maxDistance);   // 0x000E4893
    BOOL setVoiceDopplerFactor(s32 voice, f32 factor);               // 0x000E48E9
    BOOL setVoiceChannelGains(s32 voice, f32 g0, f32 g1, f32 g2, f32 g3, f32 g4, f32 g5);   // 0x000E4937

    // The compiler's vector deleting destructor (slot 0), written out.
    void* vectorDeletingDestructor(u32 flags);                       // 0x000E999C

    // The voice lists are kept as raw storage so that the constructor and
    // destructor can run MSVC's eh vector iterators over them, as the original does.
    CChain<CAudioManVoiceFront>* getVoiceList(u32 type) {
        return (CChain<CAudioManVoiceFront>*)m_voiceLists + type;
    }

    u32 m_isSetup;                                                   // 0x04
    u32 m_wavesAged;                                                 // 0x08 set by unloadAgedWaves, cleared by update
    CTrain<CAudioManWaveFront> m_waves;                              // 0x0C
    u32 m_voiceLists[NUM_VOICE_TYPES * 0x34 / 4];                    // 0x58 CChain<CAudioManVoiceFront>[4]
    CChain<CAudioManWaveFrontCallback> m_callbacks;                  // 0x128
};
PON_SIZE(CAudioManBankFront, 0x15C);

// The wave tree's key comparators (cdecl; the wave id at +8).
BOOL AudioManBankFront_WaveIdLess(const CAudioManWaveFront* a, const CAudioManWaveFront* b);      // 0x000E4090
BOOL AudioManBankFront_WaveIdGreater(const CAudioManWaveFront* a, const CAudioManWaveFront* b);   // 0x000E40A3
