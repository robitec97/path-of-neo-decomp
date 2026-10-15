// NP3.h - CNP3, NoisePilot3's sound engine object (the game's interface to the
// audio engine: WAD loading, presets, sample / preset / sequence instances,
// groups, listener), a singleton (CSingleton<CNP3>::s_instance 0x002EA6D8).
//
// Class name and base from RTTI (.?AVCNP3@@, base CSingleton<CNP3> /
// CHeapBase, vftable 0x0028D528 with one slot, the vector deleting destructor
// emitted in CharacterScripts.cpp). Method names come from the
// "CNP3::<name>()" messages where a method has one; other names are
// descriptive (marked). Code: NP3.cpp (0x000C9CAA-0x000D128F; see the file
// comment for the bounds). The file name follows the class (hypothesis).
#pragma once
#include "NoisePilot3/unknown/NP3Chains.h"
#include "NoisePilot3/unknown/NP3Group.h"
#include "NoisePilot3/unknown/NP3Instance.h"
#include "NoisePilot3/unknown/Singleton.h"
#include "NoisePilot3/unknown/DiskManRequest.h"

class CNP3Preset;
class CNP3SampleInstance;
class CNP3PresetInstance;
class CNP3SequenceInstance;
class CNP3Sequence;

// Sound types (the `type` arguments of play / stop / pause / ...).
enum {
    NP3_TYPE_SAMPLE = 0,
    NP3_TYPE_PRESET = 1,
    NP3_TYPE_SEQUENCE = 2,
};

// Number of global groups (gain, mute and pause counts per group).
#define NP3_NUM_GLOBAL_GROUPS 7
// Sample instance priorities 0..100.
#define NP3_MAX_PRIORITY 100
// Languages 0..10; 11 = none / the global WAD.
#define NP3_LANGUAGE_GLOBAL 11

class CNP3 : public CSingleton<CNP3> {
public:
    CNP3();                                                         // 0x000CEEDE
    virtual ~CNP3();                                                // 0x000D0264
    void* vectorDeletingDestructor(u32 flags);                      // 0x00022CDF (CharacterScripts.cpp)

    // ---- groups ----
    BOOL getGroupGain(u32 group, f32* out);                          // 0x000C9B93 (previous range)
    BOOL muteGroup(u32 group);                                       // 0x000C9BB4 (previous range)
    BOOL unmuteGroup(u32 group, BOOL all);                           // 0x000C9BD1 (previous range)
    BOOL getIsGroupMuted(u32 group, BOOL* out);                      // 0x000C9C01 (CIMS's file)
    BOOL getIsGroupPaused(u32 group, BOOL* out);                     // 0x000C9C22 (CIMS's file)
    BOOL getIsCategoryPaused(u32 category, BOOL* out);               // 0x000C9C43 (CIMS's file)
    BOOL setGroupGain(u32 group, f32 gain);                          // 0x000CABB9

    // ---- lookups ----
    BOOL getIsPresetLoaded(u16 id, BOOL* out);                       // 0x000C9D01
    BOOL setIsPresetLoaded(u16 id, BOOL loaded);                     // 0x000CA026
    BOOL setIsPresetListed(u16 id, BOOL listed);                     // 0x000CA113 (name descriptive)
    BOOL getIsPresetListed(u16 id, BOOL* out);                       // 0x000CA146 (name descriptive)
    const char* figureFilename(const char* name, const char* ext, s32 kind, u32 language);  // 0x000C9D63
    BOOL getSampleInstance(s32 index, CNP3SampleInstance** out);     // 0x000C9EC4
    BOOL getPreset(s32 index, CNP3Preset** out);                     // 0x000C9EF8
    BOOL getPresetInstance(s32 index, CNP3PresetInstance** out);     // 0x000C9F2E
    BOOL getSequence(u16 id, CNP3Sequence** out);                    // 0x000C9F62
    BOOL getSequenceInstance(s32 index, CNP3SequenceInstance** out); // 0x000C9FAA
    BOOL getGroup(u16 id, CNP3Group** out);                          // 0x000C9FDE

    // ---- presets ----
    BOOL releasePreset(s32 index);                                   // 0x000C9DE7
    BOOL releasePresetByID(u16 id);                                  // 0x000C9E19
    BOOL digPresetData(CNP3PresetData* data);                        // 0x000CA063
    BOOL setPresetsLoadingFailed();                                  // 0x000CA0F5 (name descriptive)
    BOOL setSampleInstancesPlayingFailed();                          // 0x000CA104 (name descriptive)
    BOOL removePreset(s32 index);                                    // 0x000CB43F

    // ---- instances ----
    BOOL addSampleInstance(u16 soundId, NP3InstanceCallback callback, u32 user1, u32 user2, s32* outIndex);    // 0x000CA186
    BOOL stopSampleInstance(s32 index);                              // 0x000CA263
    BOOL pauseSampleInstance(s32 index);                             // 0x000CA292
    BOOL resumeSampleInstance(s32 index, BOOL all);                  // 0x000CA2C1
    BOOL addPresetInstance(u16 soundId, NP3InstanceCallback callback, u32 user1, u32 user2, s32* outIndex);    // 0x000CA2F4
    BOOL stopPresetInstance(s32 index);                              // 0x000CA3D1
    BOOL pausePresetInstance(s32 index);                             // 0x000CA400
    BOOL resumePresetInstance(s32 index, BOOL all);                  // 0x000CA42F
    BOOL removePresetInstance(s32 index);                            // 0x000CA462
    BOOL addSequenceInstance(u16 soundId, NP3InstanceCallback callback, u32 user1, u32 user2, s32* outIndex);  // 0x000CA4A2
    BOOL stopSequenceInstance(s32 index);                            // 0x000CA57F
    BOOL pauseSequenceInstance(s32 index);                           // 0x000CA5AE
    BOOL resumeSequenceInstance(s32 index, BOOL all);                // 0x000CA5DD
    BOOL removeSequenceInstance(s32 index);                          // 0x000CA610

    // ---- the game's interface ----
    BOOL stop(s32 handle, s32 type);                                 // 0x000CABF9
    BOOL enqueueSample(s32 handle, u32 sample);                      // 0x000CAC68
    BOOL dequeueSample(s32 handle);                                  // 0x000CACB2
    BOOL pause(s32 handle, s32 type);                                // 0x000CACF9
    BOOL resume(s32 handle, s32 type, BOOL all);                     // 0x000CAD68
    BOOL setGain(s32 handle, s32 type, f32 gain);                    // 0x000CADE2
    BOOL setPitch(s32 handle, s32 type, f32 pitch);                  // 0x000CAE9F
    BOOL setPosition(s32 handle, s32 type, f32 x, f32 y, f32 z);     // 0x000CAF7C
    BOOL setMinMaxDistanceMultiplier(s32 handle, s32 type, f32 multiplier);  // 0x000CB0B7
    BOOL setIsFastLoaded(s32 handle, s32 type, BOOL fast);           // 0x000CB165
    BOOL setIsFasterLoaded(s32 handle, s32 type, BOOL faster);       // 0x000CB20F
    BOOL setCallback(s32 handle, s32 type, NP3InstanceCallback callback, u32 user1, u32 user2);  // 0x000CB2B9
    BOOL playInternal(u16 soundId, s32 type, NP3InstanceCallback callback, u32 user1, u32 user2, s32* outHandle);  // 0x000CB369
    BOOL play(u16 soundId, s32 type, NP3InstanceCallback callback, u32 user1, u32 user2, s32* outHandle);  // 0x000CB7B3
    BOOL stopGlobal(u32 group);                                      // 0x000CB82A
    BOOL pauseGlobal(u32 group);                                     // 0x000CB998
    BOOL resumeGlobal(u32 group, BOOL all);                          // 0x000CBB4A
    BOOL pauseAll();                                                 // 0x000CBD16 (name descriptive)
    BOOL resumeAll();                                                // 0x000CBD77 (name descriptive)
    BOOL buryPresetData(CNP3PresetData* data);                       // 0x000CBDFD
    BOOL onSampleInstanceChangedPriority(s32 index);                 // 0x000CBE88
    BOOL unloadWADPresets();                                         // 0x000CBF83
    BOOL unloadWADSequences();                                       // 0x000CBF9F
    BOOL unloadWADGroups();                                          // 0x000CBFF7
    BOOL updatePresetInstances(f32 dt, f32 a2);                      // 0x000CC04F
    BOOL updateSequenceInstances(f32 dt);                            // 0x000CC0CA
    BOOL addPreset(const CNP3Preset* preset, s32* outIndex);         // 0x000CC13D
    BOOL removeSampleInstance(s32 index);                            // 0x000CC1BA
    BOOL loadWADLocal(const char* name, u32 a2, u32 a3, u32 a4, s32* outHandle);   // 0x000CC2C6
    BOOL unloadWADLocal(s32 handle);                                 // 0x000CC316
    BOOL setWADLocalCallback(u32 a1, u32 a2, u32 a3, u32 a4);        // 0x000CC357
    BOOL setIsUsingHeadphones(BOOL on);                              // 0x000CC396
    BOOL startGameMix();                                             // 0x000CC3C9 (name descriptive)
    BOOL startFrontEndMix();                                         // 0x000CC42C (name descriptive)
    BOOL unmuteAndResume(BOOL group5, BOOL group1);                  // 0x000CC494 (name descriptive)
    BOOL activateSoundMode(u32 id);                                  // 0x000CC55C
    BOOL deactivateSoundMode(u32 id, BOOL all);                      // 0x000CC577
    BOOL loadLipsyncData(s32 handle, u8 priority, void* buffer, u32 size, CDiskManRequest::Callback callback,
                         void* context, u32 userData);               // 0x000CC592
    BOOL figureFilenameWADSampleGlobal();                            // 0x000CC65A
    BOOL loadIndex(CNP3Index** index, const char* name, u32* outUsed);   // 0x000CC739
    BOOL loadIndexSamples(const char* name, u32* outUsed);           // 0x000CC833
    BOOL loadIndexLipsync(const char* name, u32* outUsed);           // 0x000CC916
    BOOL releaseSample(u32 sample);                                  // 0x000CC9F9
    BOOL removeSampleCallback(u32 a1, u32 a2);                       // 0x000CCA2E
    BOOL releasePlayState(u32 playState);                            // 0x000CCA65
    BOOL getIsMemoryLow(BOOL* out);                                  // 0x000CCA98 (name descriptive)
    BOOL setFilenameSource(u32 index, const char* name, s32 kind);   // 0x000CCB52
    BOOL unloadWAD();                                                // 0x000CCC06 (name descriptive)
    BOOL loadWADSamples();                                           // 0x000CCC21
    BOOL loadWADPresets();                                           // 0x000CCC8A
    BOOL loadWADSequences();                                         // 0x000CCDC4
    BOOL loadWADGroups();                                            // 0x000CCF1D
    BOOL updateListener();                                           // 0x000CD03E
    BOOL updateSampleInstances();                                    // 0x000CD177
    BOOL updatePresets(BOOL all);                                    // 0x000CD1E2
    BOOL unloadAgedPresets(BOOL all);                                // 0x000CE707
    BOOL captureSample(u32 sampleId, s32 kind, u32 offset, u32 a4, u32 a5, u32 a6, u32 a7, u32 a8, u32 a9, u32 a10,
                       u32 a11, u32 a12, u32 a13, u32 a14, u32 a15);  // 0x000CE7EF
    BOOL loadWAD(BOOL samples);                                      // 0x000CE948
    BOOL handleSampleInstancesPlayingFailed();                       // 0x000CE9A7
    BOOL handlePresetsLoadingFailed();                               // 0x000CEA52
    BOOL update(f32 dt, f32 a2);                                     // 0x000CEFF0
    BOOL stopAllAndUnload();                                         // 0x000CF1EC (name descriptive)
    BOOL muteAndPause(BOOL group5, BOOL group1);                     // 0x000CF2E7 (name descriptive)
    BOOL setLanguageInternal(u32 language);                          // 0x000CF3B3
    BOOL shutdown();                                                 // 0x000CFD90
    BOOL setLanguage(u32 language);                                  // 0x000D00BE (name descriptive)
    BOOL capturePreset(u16 id, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6, BOOL flag10, BOOL flag20);   // 0x000D00CE
    BOOL setup(f32 distanceScale, u32 language);                     // 0x000D02FF
    static void callbackPreset(s32 event, s32 presetIndex, u32 soundId);             // 0x000D0820
    static void callbackPresetAutoRelease(s32 event, s32 presetIndex, u32 soundId);  // 0x000D08F4
    static void callbackNP3(s32 event, s32 type, s32 index, u32 user1, u32 user2);   // 0x000D095D
    static void callbackAudioMan(s32 event, u32 a2, s32 index);                      // 0x000D0C07
    BOOL captureAndReleasePreset(u16 id, u32 a2, u32 a3);            // 0x000D0D51
    BOOL captureSampleForSampleInstance(s32 index, u32 sampleId, s32 kind, u32 offset, u32 a5, u32 a6, u32 a7,
                                        u32 a8, u32 a9, u32 a10, u32 a11, u32 a12, u32 a13);   // 0x000D0E37
    BOOL capturePlayState(s32 index, u32 a2, u32 a3, u32 a4, s32* outHandle1, s32* outHandle2);   // 0x000D0F98
    BOOL capturePresetForPresetInstance(s32 instanceIndex, u16 id, u32 a3, u32 a4, u32 a5, s32* outIndex);  // 0x000D10D6
    static BOOL setupHeap(u32 size, u32 count, u32 align);           // 0x000D1278 (name descriptive)
    BOOL onGamePaused();                                             // 0x000CBDE0 (name descriptive)
    BOOL onGameResumed();                                            // 0x000CBDE5 (name descriptive)
    BOOL unloadIndex(CNP3Index*& index);                             // 0x000CBDEA (name descriptive)


    u32 m_isSetup;                                      // 0x004
    u32 m_frame;                                        // 0x008 update() count
    s32 m_gameState;                                    // 0x00C the game's state word (GamePointers +0x6B0) as last seen
    s32 m_localWad;                                     // 0x010 handle of the local WAD ("Sound\NP3_PSTL_GameWide"), -1 = none
    f32 m_distanceScale;                                // 0x014 setup argument: positions are scaled by it
    CNP3Index* m_sampleIndex;                           // 0x018
    CNP3Index* m_lipsyncIndex;                          // 0x01C
    CNP3Index* m_presetIndex;                           // 0x020 (its count = number of preset ids)
    CNP3Index* m_sequenceIndex;                         // 0x024
    CNP3Index* m_groupIndex;                            // 0x028
    u32 m_numSequences;                                 // 0x02C
    CNP3Sequence* m_sequences;                          // 0x030
    u32 m_numGroups;                                    // 0x034
    CNP3Group* m_groups;                                // 0x038
    u8* m_presetLoaded;                                 // 0x03C one bit per preset id
    u8* m_presetListed;                                 // 0x040 one bit per preset id: in m_presets
    CTrain<CNP3Preset> m_presets;                       // 0x044 keyed by id
    CTrain<CNP3PresetData> m_graveyard;                 // 0x090 data of released presets, keyed by id
    u32 m_0DC;                                          // 0x0DC AlignUp(0x400, 0x40) + 0x40 after setup
    u32 m_presetsLoadingFailed;                         // 0x0E0
    CChain<CNP3SampleInstance> m_sampleInstances;       // 0x0E4 sorted by priority
    s32 m_priorityHead[NP3_MAX_PRIORITY + 1];           // 0x118 last-moved sample instance per priority, -1 = none
    u32 m_sampleInstancesPlayingFailed;                 // 0x2AC
    CChain<CNP3PresetInstance> m_presetInstances;       // 0x2B0
    CChain<CNP3SequenceInstance> m_sequenceInstances;   // 0x2E4
    f32 m_groupGain[NP3_NUM_GLOBAL_GROUPS];             // 0x318
    u32 m_groupMuteCount[NP3_NUM_GLOBAL_GROUPS];        // 0x334
    u32 m_groupPauseCount[NP3_NUM_GLOBAL_GROUPS];       // 0x350
    u32 m_playerFlag;                                   // 0x36C a flag of the player actor's (+0x178 -> +0x5D5 bit 0), per frame
    s32 m_checkpoint;                                   // 0x370 checkpoint when the front-end mix started
    u32 m_globalWadVersion;                             // 0x374
    u32 m_languageWadVersion[NP3_LANGUAGE_GLOBAL];      // 0x378
    u32 m_language;                                     // 0x3A4 11 = not set yet
    char m_sampleWadName[0x60];                         // 0x3A8 the global sample WAD's file name
    u32 m_memoryLow;                                    // 0x408 set once the audio manager used more than the budget
    s32 m_40C;                                          // 0x40C offset of the presets in a big sample WAD, -1 = own WAD
    s32 m_sampleFile;                                   // 0x410 batch handle of the global sample WAD
    s32 m_lipsyncFile;                                  // 0x414 batch handle of the dialog (lipsync) WAD
    s32 m_presetFile;                                   // 0x418 batch handle of the presets' WAD
    u32 m_agedUnloaded;                                 // 0x41C aged presets were unloaded this frame
    u32 m_sourceOffset[4];                              // 0x420 offset of each audio source in its batch file
};
PON_SIZE(CNP3, 0x430);

// The game's debug settings (a view of the game's global at 0x002EF594): the
// sound file source (0 = no sound; 2 = the second path conversion; 3 = no
// interactive music). NP3.cpp and IMS.cpp bind it.
struct NP3DebugSettings {
    u8 m_000[0x2E0];
    s32 m_fileSource;   // 0x2E0
};
extern NP3DebugSettings* g_np3DebugSettings_002EF594;
PON_OFFSET(CNP3, m_presets, 0x44);
PON_OFFSET(CNP3, m_graveyard, 0x90);
PON_OFFSET(CNP3, m_sampleInstances, 0xE4);
PON_OFFSET(CNP3, m_presetInstances, 0x2B0);
PON_OFFSET(CNP3, m_groupGain, 0x318);
PON_OFFSET(CNP3, m_language, 0x3A4);
