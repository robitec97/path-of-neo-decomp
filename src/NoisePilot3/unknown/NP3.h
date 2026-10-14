// NP3.h - CNP3, NoisePilot3's sound engine object (the game's interface to the
// audio engine: WAD loading, presets, sample / preset / sequence instances,
// groups, listener), a singleton (CSingleton<CNP3>::s_instance 0x002EA6D8).
//
// Class name and base from RTTI (.?AVCNP3@@, base CSingleton<CNP3> /
// CHeapBase, vftable 0x0028D528 with one slot, the vector deleting destructor
// emitted in CharacterScripts.cpp). Method names come from the
// "CNP3::<name>()" messages where a method has one; other names are
// descriptive (marked). Code: NP3.cpp (0x000C9C01-0x000D128F; see the file
// comment for the bounds). The file name follows the class (hypothesis).
#pragma once
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Train.h"
#include "NoisePilot3/unknown/NP3Group.h"
#include "NoisePilot3/unknown/NP3Instance.h"
#include "NoisePilot3/unknown/Singleton.h"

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
    BOOL getIsGroupMuted(u32 group, BOOL* out);                      // 0x000C9C01
    BOOL getIsGroupPaused(u32 group, BOOL* out);                     // 0x000C9C22
    BOOL getIsCategoryPaused(u32 category, BOOL* out);               // 0x000C9C43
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
    BOOL setPresetsChanged();                                        // 0x000CA0F5 (name descriptive)
    BOOL setPresetInstancesChanged();                                // 0x000CA104 (name descriptive)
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

    BOOL getIsPresetTrainFull();                                     // 0x000CB494 (name descriptive)
    BOOL getIsGraveyardFull();                                       // 0x000CB4BB (name descriptive)
    s32 getSampleInstanceSampleId(s32 index);                        // 0x000CB4FD (name descriptive)

    u32 m_isSetup;                                      // 0x004
    u32 m_008;                                          // 0x008
    u32 m_00C;                                          // 0x00C
    u32 m_010;                                          // 0x010 local WAD handle (-1)
    f32 m_014;                                          // 0x014 distance scale (setup argument)
    CNP3Index* m_index018;                              // 0x018
    CNP3Index* m_index01C;                              // 0x01C
    u32* m_presetIndex;                                 // 0x020 first word: number of presets
    u32 m_024;                                          // 0x024
    u32 m_028;                                          // 0x028
    u32 m_numSequences;                                 // 0x02C
    CNP3Sequence* m_sequences;                          // 0x030
    u32 m_numGroups;                                    // 0x034
    CNP3Group* m_groups;                                // 0x038
    u8* m_presetLoaded;                                 // 0x03C one bit per preset id
    u8* m_presetListed;                                 // 0x040 one bit per preset id
    CTrain<CNP3Preset> m_presets;                       // 0x044 keyed by id
    CTrain<CNP3PresetData> m_graveyard;                 // 0x090 data of released presets, keyed by id
    u32 m_0DC;                                          // 0x0DC
    u32 m_presetsChanged;                               // 0x0E0
    CChain<CNP3SampleInstance> m_sampleInstances;       // 0x0E4
    s32 m_118[0x65];                                    // 0x118
    u32 m_presetInstancesChanged;                       // 0x2AC
    CChain<CNP3PresetInstance> m_presetInstances;       // 0x2B0
    CChain<CNP3SequenceInstance> m_sequenceInstances;   // 0x2E4
    f32 m_groupGain[NP3_NUM_GLOBAL_GROUPS];             // 0x318
    u32 m_groupMuteCount[NP3_NUM_GLOBAL_GROUPS];        // 0x334
    u32 m_groupPauseCount[NP3_NUM_GLOBAL_GROUPS];       // 0x350
    u32 m_36C;                                          // 0x36C
    u32 m_370;                                          // 0x370
    u32 m_globalWadVersion;                             // 0x374
    u32 m_languageWadVersion[NP3_LANGUAGE_GLOBAL];      // 0x378
    u32 m_language;                                     // 0x3A4 11 = not set yet
    char m_3A8[0x60];                                   // 0x3A8
    u32 m_408;                                          // 0x408
    s32 m_40C[4];                                       // 0x40C
    u32 m_41C;                                          // 0x41C
    u32 m_420[4];                                       // 0x420
};
PON_SIZE(CNP3, 0x430);
PON_OFFSET(CNP3, m_presets, 0x44);
PON_OFFSET(CNP3, m_graveyard, 0x90);
PON_OFFSET(CNP3, m_sampleInstances, 0xE4);
PON_OFFSET(CNP3, m_presetInstances, 0x2B0);
PON_OFFSET(CNP3, m_groupGain, 0x318);
PON_OFFSET(CNP3, m_language, 0x3A4);
