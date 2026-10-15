// AudioManBankBack.h - CAudioManBankBack, the audio manager's back-end bank (a
// CSingleton, instance 0x0030ACC4): the source (sample WAD) files and their
// preloaded wave headers, the waves (CChain<CAudioManWaveBack>), the voices of
// the four types (CChain<CAudioManVoiceBack>[4]) and their voice buffers, the
// buffer formats, the batch-load state and the memory the wave bodies use.
//
// Class name and base from RTTI (.?AVCAudioManBankBack@@, base
// CSingleton<CAudioManBankBack>, vftable 0x00294210: the vector deleting
// destructor 0x000D9151 (CAudioManBack's range), setup, shutdown, update).
// Code: AudioManBankBack.cpp (0x000DD4B5-0x000DED4E). Method names from the
// messages (getWave, getVoiceBuffer, unloadWave, getIsWaveLoaded,
// batchWaveLoadBegin / End, removeWave, removeVoice, updateVoiceBuffers,
// getVoice, setVoice*, setupVoiceBuffers, addWave, addVoice, captureVoice,
// releaseVoice, updateVoiceReverb, updateVoices, verifySource, updateWaves,
// update, setFilenameSource, setup, loadWave) or descriptive.
#pragma once
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Chain.h"
#include "NoisePilot3/unknown/AudioManVoiceBack.h"
#include "NoisePilot3/unknown/AudioManVoiceBuffer.h"
#include "NoisePilot3/unknown/AudioManWaveBack.h"
#include "NoisePilot3/unknown/Singleton.h"

// WAVEFORMATEX / WAVEFORMATEXTENSIBLE (XDK mmreg.h layouts, 2-byte packed).
#pragma pack(push, 2)
struct NP3WaveFormat {
    u16 wFormatTag;
    u16 nChannels;
    u32 nSamplesPerSec;
    u32 nAvgBytesPerSec;
    u16 nBlockAlign;
    u16 wBitsPerSample;
    u16 cbSize;
    u16 wSamplesPerBlock;   // the Xbox ADPCM format's extra word
};
struct NP3WaveFormatExtensible {
    u16 wFormatTag;
    u16 nChannels;
    u32 nSamplesPerSec;
    u32 nAvgBytesPerSec;
    u16 nBlockAlign;
    u16 wBitsPerSample;
    u16 cbSize;
    u16 wValidBitsPerSample;
    u32 dwChannelMask;
    u8 SubFormat[16];
};
#pragma pack(pop)

// The CChain members CAudioManBack.cpp (an earlier file) holds; declared
// here, bound by address.
template <> CChain<CAudioManWaveBack>::CChain();                                              // 0x000DC9A6
template <> BOOL CChain<CAudioManWaveBack>::shutdown();                                       // 0x000D954E
template <> BOOL CChain<CAudioManWaveBack>::setup(u32 count, u32 growBy, Compare less, Compare greater);   // 0x000DC1ED
template <> BOOL CChain<CAudioManWaveBack>::grow();                                           // 0x000DC811
template <> u32 CChain<CAudioManWaveBack>::getCapacity() const;                               // 0x000DA88B
template <> s32 CChain<CAudioManWaveBack>::getNext(s32 index) const;                          // 0x000DA8A4
template <> s32 CChain<CAudioManWaveBack>::getFirst() const;                                  // 0x00013833 (folded)
template <> BOOL CChain<CAudioManWaveBack>::isFull() const;                                   // 0x000DDF6A (here)
template <> CChain<CAudioManVoiceBack>::CChain();                                             // 0x000DCC8E
template <> BOOL CChain<CAudioManVoiceBack>::shutdown();                                      // 0x000D9590
template <> BOOL CChain<CAudioManVoiceBack>::setup(u32 count, u32 growBy, Compare less, Compare greater);  // 0x000DC324
template <> u32 CChain<CAudioManVoiceBack>::getCapacity() const;                              // 0x000DAFC1
template <> s32 CChain<CAudioManVoiceBack>::getNext(s32 index) const;                         // 0x000DAFDA
template <> s32 CChain<CAudioManVoiceBack>::getFirst() const;                                 // 0x00013833 (folded)

class CAudioManBankBack;
template <> CSingleton<CAudioManBankBack>::CSingleton();                                      // 0x000DD85B

class CAudioManBankBack : public CSingleton<CAudioManBankBack> {
public:
    enum {
        NUM_SOURCES = 4,          // source files (slot 0: the global sample WAD)
        NUM_VOICE_TYPES = 4,      // CAudioManVoice::TYPE_*
        SOURCE_NAME_SIZE = 0x60,
    };
    // m_batchState: batched wave loads read their headers, then their bodies,
    // with the disk manager suspended while each pass is requested.
    enum {
        BATCH_NONE = 0,
        BATCH_COLLECTING = 1,     // batchWaveLoadBegin(): new waves wait
        BATCH_HEADERS = 2,        // batchWaveLoadEnd(): request the headers
        BATCH_HEADERS_LOADING = 3,
        BATCH_BODIES = 4,         // all headers loaded: request the bodies
        BATCH_BODIES_LOADING = 5,
    };

    CAudioManBankBack();                    // 0x000DE914
    virtual ~CAudioManBankBack();           // 0x000DE9A6
    virtual BOOL setup(const char* source, u32 numWaves, u32 num3D, u32 numMono, u32 numStereo,
                       u32 numSurround);    // slot 1, 0x000DEA15
    virtual BOOL shutdown();                // slot 2, 0x000DE729
    virtual BOOL update();                  // slot 3, 0x000DE83D

    BOOL getWave(s32 handle, CAudioManWaveBack** out);                // 0x000DD4C8
    BOOL getVoiceBuffer(u32 voice, CAudioManVoiceBuffer** out);       // 0x000DD4FE
    static BOOL setupFormatMono(u32 rate, NP3WaveFormat* format);     // 0x000DD536
    static BOOL setupFormatStereo(u32 rate, NP3WaveFormat* format);   // 0x000DD585
    static BOOL setupFormatSurround(u32 rate, NP3WaveFormatExtensible* format);   // 0x000DD5D4
    BOOL unloadWave(s32 handle);                                      // 0x000DD636
    BOOL getIsWaveLoaded(s32 handle, BOOL* loaded);                   // 0x000DD683
    BOOL batchWaveLoadBegin();                                        // 0x000DD6CA
    BOOL batchWaveLoadEnd();                                          // 0x000DD6F3
    BOOL setupFormats();                                              // 0x000DD728
    // The preloaded header of a sample of a source file (NULL when there is
    // none or it is empty).
    CAudioManWaveHeader* getHeader(u32 source, u32 sample);           // 0x000DD765
    BOOL removeWave(s32 handle);                                      // 0x000DD792
    BOOL removeVoice(s32 index, u32 type);                            // 0x000DD7D2
    BOOL updateVoiceBuffers();                                        // 0x000DD81A
    BOOL getVoice(u32 voice, CAudioManVoiceBack** out);               // 0x000DDA67
    BOOL setVoiceGain(u32 voice, s32 gain);                           // 0x000DDADB
    BOOL setVoicePitch(u32 voice, s32 pitch);                         // 0x000DDB25
    BOOL setVoicePan(u32 voice, s32 pan);                             // 0x000DDB6F
    BOOL setVoiceReverbWetness(u32 voice, s32 wetness);               // 0x000DDBB9
    BOOL setVoicePosition(u32 voice, const CAudioManVector* position);        // 0x000DDC03
    BOOL setVoiceMinMaxDistance(u32 voice, f32 minDistance, f32 maxDistance); // 0x000DDC4D
    BOOL setVoiceVelocity(u32 voice, const CAudioManVector* velocity);        // 0x000DDCA3
    BOOL setVoiceChannelGains(u32 voice, s32 frontLeft, s32 frontRight, s32 center, s32 lfe, s32 backLeft,
                              s32 backRight);                         // 0x000DDCED
    BOOL setupVoiceBuffers(u32 num3D, u32 numMono, u32 numStereo, u32 numSurround);   // 0x000DDD46
    BOOL shutdownVoiceBuffers();                                      // 0x000DDE49
    BOOL addWave(const CAudioManWaveBack* wave, s32* handle);         // 0x000DDE84
    BOOL addVoice(const CAudioManVoiceBack* voice, u32 type, s32* index);   // 0x000DDED6
    // Removes a voice by its handle over all voice lists.
    BOOL removeVoiceByHandle(u32 voice);                              // 0x000DDF32
    BOOL captureVoice(s32 voice, s32 wave, BOOL is3D);                // 0x000DDFC9
    BOOL releaseVoice(u32 voice);                                     // 0x000DE17B
    BOOL updateVoiceReverb(s32 wetness);                              // 0x000DE1FB
    BOOL triggerVoices();                                             // 0x000DE2AA
    BOOL updateVoices();                                              // 0x000DE357
    BOOL verifySource(u32 source, const char* name, s32 sharee, BOOL* verified);   // 0x000DE3B2
    BOOL updateWaves();                                               // 0x000DE61F
    BOOL setFilenameSource(u32 source, const char* name, s32 sharee); // 0x000DE887
    BOOL loadWave(s32 frontHandle, u16 sample, u16 file, u32 offset, BOOL streaming, BOOL looping,
                  BOOL queueable, BOOL budgeted, BOOL priority9, BOOL priority10, BOOL priorityUp);   // 0x000DEC6E

    CChain<CAudioManVoiceBack>* getVoices(u32 type) {
        return (CChain<CAudioManVoiceBack>*)(m_voiceStorage + type * 0x34);
    }

    u32 m_isSetup;                                 // 0x04
    u32 m_batchState;                              // 0x08 BATCH_*
    u32 m_batchCount;                              // 0x0C nested batchWaveLoadBegin()s
    NP3WaveFormat m_format3D;                      // 0x10 the voice types' buffer formats
    NP3WaveFormat m_formatMono;                    // 0x24
    NP3WaveFormat m_formatStereo;                  // 0x38
    NP3WaveFormatExtensible m_formatSurround;      // 0x4C
    CAudioManVoiceBuffer* m_buffers;               // 0x74 one per voice (index = voice handle)
    char m_sources[NUM_SOURCES][SOURCE_NAME_SIZE]; // 0x78 file names ("" = none)
    u8* m_loadBuffer;                              // 0x1F8 verifySource()'s read buffer
    CAudioManWaveHeader* m_headers[NUM_SOURCES];   // 0x1FC preloaded headers per source
    u32 m_headerCounts[NUM_SOURCES];               // 0x20C
    CChain<CAudioManWaveBack> m_waves;             // 0x21C
    // The voice lists (CChain<CAudioManVoiceBack>[4]): raw storage, so that
    // the constructor and destructor can call MSVC's eh vector iterators as
    // the original does.
    u8 m_voiceStorage[NUM_VOICE_TYPES * 0x34];     // 0x250
    u32 m_numBuffers;                              // 0x320
    u32 m_memoryUsed;                              // 0x324 bytes of the wave bodies (budgeted ones)
};
PON_SIZE(CAudioManBankBack, 0x328);
PON_OFFSET(CAudioManBankBack, m_waves, 0x21C);
PON_OFFSET(CAudioManBankBack, m_voiceStorage, 0x250);

PON_REF(0x0030ACC4, &CSingleton<CAudioManBankBack>::s_instance);
PON_REF(0x000D92B7, &CSingleton<CAudioManBankBack>::create);
