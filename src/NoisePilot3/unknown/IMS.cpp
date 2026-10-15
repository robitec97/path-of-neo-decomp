// IMS.cpp - CIMS, NoisePilot3's interactive music system (see IMS.h),
// 0x000C78CC-0x000C9CA9, with the header helpers the compiler emitted in this
// file (the linker kept these copies of inline functions other files use too).
//
// Bounds (no __FILE__ string): the .rdata of this unit starts with the
// "CNP3MixMan::getGroupMixingGain()" messages (0x00289B50, after the level
// file's "HidePos" format), then the CIMS vftable (0x00289BCC) and the "CIMS::"
// messages up to "CIMS::update():  Invalid state %i!\n" (0x0028A934); NP3.cpp's
// CAudioManVector vftable (0x0028A95C) follows. The code starts with
// getIsPlaying (0x000C78CC; the level file ends before it) and ends with the
// CNP3 group queries (to 0x000C9CA9); NP3.cpp starts at 0x000C9CAA. The file
// name follows the class (a hypothesis).
#include "NoisePilot3/unknown/IMS.h"

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Heap.h"
#include "NoisePilot3/unknown/DiskManFront.h"
#include "NoisePilot3/unknown/NP3.h"
#include "NoisePilot3/unknown/NP3MixMan.h"
#include "NoisePilot3/unknown/NP3Preset.h"
#include "unknown/RimTrace.h"

extern "C" int sprintf(char* buffer, const char* format, ...);   // CRT 0x001FA2C8 (config/symbols.tsv)
extern "C" char* strcpy(char* dst, const char* src);             // CRT 0x001FA1D0 (config/symbols.d)
extern "C" char* strcat(char* dst, const char* src);             // CRT 0x001FA1E0 (config/symbols.d)
extern "C" char* strchr(const char* s, int c);                   // CRT 0x001FB120 (config/symbols.d)
extern "C" char* strrchr(const char* s, int c);                  // CRT 0x001FA320 (transparent)
extern "C" unsigned int strlen(const char* s);                   // CRT 0x001FA140 (transparent)
extern "C" void* memset(void* dst, int value, unsigned int size);   // CRT 0x001F9DF0 (transparent)

// ---- other translation units -------------------------------------------------------------
PON_REF(0x002EA6D8, &CSingleton<CNP3>::s_instance);
PON_REF(0x00022E10, &CSingleton<CNP3>::create);
PON_REF(0x002EA6DC, &CSingleton<CNP3MixMan>::s_instance);
PON_REF(0x00022E2B, &CSingleton<CNP3MixMan>::create);
PON_REF(0x000E6242, &NP3_ClassNew_000E6242);
PON_REF(0x000E449A, &NP3_ClassDelete_000E449A);
PON_REF(0x000EF5A1, &NP3_HeapNew);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);

// CNP3's members this file calls (NP3.cpp).
PON_REF(0x000C9D63, &CNP3::figureFilename);
PON_REF(0x000C9EC4, &CNP3::getSampleInstance);
PON_REF(0x000C9FDE, &CNP3::getGroup);
PON_REF(0x000CABF9, &CNP3::stop);
PON_REF(0x000CAC68, &CNP3::enqueueSample);
PON_REF(0x000CACB2, &CNP3::dequeueSample);
PON_REF(0x000CACF9, &CNP3::pause);
PON_REF(0x000CAD68, &CNP3::resume);
PON_REF(0x000CADE2, &CNP3::setGain);
PON_REF(0x000CB2B9, &CNP3::setCallback);
PON_REF(0x000CB7B3, &CNP3::play);
PON_REF(0x000CC9F9, &CNP3::releaseSample);
PON_REF(0x000CCA2E, &CNP3::removeSampleCallback);
PON_REF(0x000CCB52, &CNP3::setFilenameSource);
PON_REF(0x000CE707, &CNP3::unloadAgedPresets);
PON_REF(0x000CE7EF, &CNP3::captureSample);
PON_REF(0x000D1A0F, &CNP3Group::getGain);
PON_REF(0x000D1296, &CNP3IndexEntry::set);
PON_REF(0x000F5044, &CDiskManFront::requestRead);

// Heap.cpp's round-up helper.
u32 AlignUpU32(u32 value, u32 align);
PON_REF(0x00170432, &AlignUpU32);

// `operator new[]` of NoisePilot3's index classes: a jump to the class operator
// new (0x000E6242), the copy the linker kept for every such class; and the
// matching `operator delete[]` (ChainInstances.cpp).
void* NP3_ClassNewArray_000E408B(u32 size);
PON_REF(0x000E408B, &NP3_ClassNewArray_000E408B);
void NP3_ClassDeleteArray_00011724(void* p);
PON_REF(0x00011724, &NP3_ClassDeleteArray_00011724);

// CNP3Index's constructor (clears both fields) is a folded body of another
// class's (0x0002C194, ScriptSetup.cpp), its destructor NP3Group.cpp's; the
// eh vector iterators get them by address, as they get CNP3IndexEntry's
// constructor and its empty out-of-line destructor (the folded empty function).
CNP3Index* __thiscall CNP3Index_Ctor_0002C194(void* self);
PON_REF(0x0002C194, &CNP3Index_Ctor_0002C194);
extern "C" void CNP3Index_Dtor_000D1801();
PON_REF(0x000D1801, &CNP3Index_Dtor_000D1801);
extern "C" void CNP3IndexEntry_Ctor_000D1290();
PON_REF(0x000D1290, &CNP3IndexEntry_Ctor_000D1290);
extern "C" void NP3_EmptyFunction_00023ECD();
PON_REF(0x00023ECD, &NP3_EmptyFunction_00023ECD);

// CIMS's constructor and destructor by address (NP3New<CIMS> and the vector
// deleting destructor pass them to the eh vector iterators).
extern "C" void CIMS_Ctor_000C7928();
PON_REF(0x000C7928, &CIMS_Ctor_000C7928);
extern "C" void CIMS_Dtor_000C84E9();
PON_REF(0x000C84E9, &CIMS_Dtor_000C84E9);

// The audio manager's speaker check: TRUE for surround output with AC-3
// (Dolby Digital) enabled (XC_AUDIO_FLAGS: low word 2, bit 16; name descriptive).
BOOL NP3_IsSurroundAC3_000E39C8();
PON_REF(0x000E39C8, &NP3_IsSurroundAC3_000E39C8);

// The batch ("WAD") file's directory (WadFile.cpp's g_wadDirectory, a view):
// the entry count, the name hash's three parameters and the entries (16 bytes,
// sorted by hash; DiskManFront.cpp's view of an entry).
struct SNP3BatchEntry_000C9B2E {
    u32 m_hash;     // 0x00
    u32 m_04;       // 0x04
    u32 m_08;       // 0x08
    u32 m_size;     // 0x0C
};
struct NP3BatchDirectory {
    s32 m_count;                           // 0x00
    s32 m_hashA;                           // 0x04
    s32 m_hashB;                           // 0x08
    s32 m_hashC;                           // 0x0C
    u32 m_10;                              // 0x10
    u32 m_14;                              // 0x14
    SNP3BatchEntry_000C9B2E m_entries[1];  // 0x18
};
extern NP3BatchDirectory* g_np3BatchDirectory_0030B860;
PON_REF(0x0030B860, &g_np3BatchDirectory_0030B860);

// The game's debug settings: the sound file source (0 = no sound, 3 = none
// either for the music; see NP3.cpp).
struct IMSDebugSettings {
    u8 m_000[0x2E0];
    s32 m_fileSource;   // 0x2E0
};
extern IMSDebugSettings* g_imsDebugSettings_002EF594;
PON_REF(0x002EF594, &g_imsDebugSettings_002EF594);

// ---- views of classes of other files (only what the inline helpers emitted
// here and CIMS use; their own files have the full declarations) ----------------------

// RTTI CNP3SampleInstance (vftable 0x00290C2C, 0x94 bytes): a playing sample.
class CNP3SampleInstance : public CNP3Instance {
public:
    BOOL getIsFailed();                    // 0x000C9A07: state 4 or 9 (emitted here; name descriptive)
    BOOL getSampleQueued(s32* out);        // 0x000D6BD5 ("CNP3SampleInstance::getSampleQueued()")
    BOOL setPriority(s32 priority);        // 0x000D6CD1 ("CNP3SampleInstance::setPriority()")

    s32 m_state;          // 0x60
    u8 m_64[0x78 - 0x64];
    u32 m_offset;         // 0x78 the sample's offset in its source (descriptive)
    u16 m_source;         // 0x7C the auxiliary source it streams from (descriptive)
    u8 m_7E[0x94 - 0x7E];
};
PON_OFFSET(CNP3SampleInstance, m_offset, 0x78);
PON_REF(0x000D6BD5, &CNP3SampleInstance::getSampleQueued);
PON_REF(0x000D6CD1, &CNP3SampleInstance::setPriority);

// CNP3Instance flag 0x800 (preset instances get it when started during a
// pause; hypothesis: plays on while the game is paused) and 4 ("faster loaded",
// CNP3::setIsFasterLoaded).
#define NP3_INSTANCE_FLAG_FASTER 0x004
#define NP3_INSTANCE_FLAG_800 0x800

// RTTI CAudioManConfig (base CHeapBase, 0xEC bytes): the audio manager's
// configuration; its name setters are emitted here.
class CAudioManConfig : public CHeapBase {
public:
    BOOL setDspImageName(const char* name);    // 0x000C9996 (refused when 0x60 chars or longer)
    BOOL setSampleWadName(const char* name);   // 0x000C99C2

    char m_dspImage[0x60];      // 0x04
    u8 m_64[0x80 - 0x64];
    char m_sampleWad[0x60];     // 0x80
};

// The CNP3MixMan header helper emitted here (a free thiscall function rather
// than a declaration added to NP3MixMan.h).
BOOL __thiscall CNP3MixMan_getGroupMixingGain(CNP3MixMan* self, u32 group, f32* out);

// The folded "bit 1" flag setter (NP3.cpp declares the same).
BOOL __thiscall NP3_SetFlag2_000C99F1(CNP3Instance* self, BOOL on);

// ---- helpers ---------------------------------------------------------------------------------

// The x87 copy of a float (fld / fstp: a signalling NaN comes out quiet).
static inline f32 imsFld(f32 v) {
    x87 x = v;
    __asm__("" : "+t"(x));
    return (f32)x;
}

// The smallest gain (also CNP3's), 1e-4 (.rdata 0x00283BC8).
#define NP3_MIN_GAIN 0.0001f

// The global group (0..6) of a group category (CNP3GroupData::m_id); the same
// switch as NP3.cpp's np3GlobalGroup (inlined wherever it is used).
static inline u32 imsGlobalGroup(u32 category) {
    switch (category) {
    case 0: case 1: case 2:
    case 0x57:
        return 5;
    case 0xA: case 0xB: case 0xC: case 0xD:
        return 4;
    case 0x15:
    case 0x58:
        return 2;
    case 0x16:
        return 1;
    case 0x1B: case 0x1C:
        return 6;
    case 0x32:
        return 3;
    default:
        return 0;
    }
}

// The music group (category 0x16; global group 1).
#define IMS_MUSIC_GROUP 0x16
#define IMS_GLOBAL_MUSIC 1
// The CNP3 auxiliary source of the music WAD.
#define IMS_SOURCE 1

PON_DATA(0x0030AC38) CIMS* CIMS::s_instance;

// ---- test fixtures ---------------------------------------------------------------------------
// `this` is 0x4F000100: m_isSetup +0x104, m_isLoaded +0x108, m_index +0x298,
// m_buffer +0x29C, m_alignedBuffer +0x2A0, m_sampleHandle +0x2A4, m_capture
// +0x2A8, m_captureVoice +0x2AC, m_queuedSample +0x2B0, m_playingSample +0x2B4,
// m_data +0x2BC, m_state +0x2C0, m_ending +0x2C4, m_requestedStyle +0x2C8,
// m_currentSong +0x2CC, m_segmentType +0x2D0, m_segment +0x2D4, m_startSegment
// +0x2D8, m_volume +0x2DC, m_fadeFrames +0x2E4, m_fadeCounter +0x2E8,
// m_loopCount +0x2EC, m_maxLoops +0x39C, m_readsDone +0x44C.
// "np3": the CNP3 instance at 0x40800100; "ims": the CIMS instance is `this`.
// PON_FIXTURE np3: poke=0x002EA6D8:0x40800100
// PON_FIXTURE ims: poke=0x0030AC38:{0|0x4F000100|0x4F000100|0x4F000100} stub=0x000C87EE:0x4F000100
// "index": a CNP3Index at 0x40200000 (0x200 entries at 0x40210000).
// PON_FIXTURE index: poke=0x4F000298:0x40200000 poke=0x40200000:0x200 poke=0x40200004:0x40210000
// "music": the data at 0x40100000: two songs (0x40100100 style 3, 0x40100150
// style 5). Song 0: three segments at 0x40100200 (jumps at 0x40100700 /
// 0x40100720), transitions 0x40100400, beginnings 0x40100500, ends 0x40100600;
// song 1: two segments at 0x40100300, transitions 0x40100480, beginnings
// 0x40100580, ends 0x40100680.
// PON_FIXTURE music: poke=0x4F0002BC:0x40100000 poke=0x40100000:2 poke=0x40100004:0x40100100
// PON_FIXTURE music: poke=0x40100120:3 poke=0x40100124:{100|73|0x01000001|0x01234567|0x80000064} poke=0x40100128:{-1|1|0}
// PON_FIXTURE music: poke=0x4010012C:3 poke=0x40100130:0x40100200 poke=0x40100138:0x40100400
// PON_FIXTURE music: poke=0x40100140:0x40100500 poke=0x40100148:0x40100600
// PON_FIXTURE music: poke=0x40100170:5 poke=0x40100174:{50|0x01000003|0xFFFFFFFF} poke=0x40100178:{0|-1}
// PON_FIXTURE music: poke=0x4010017C:2 poke=0x40100180:0x40100300 poke=0x40100188:0x40100480
// PON_FIXTURE music: poke=0x40100190:0x40100580 poke=0x40100198:0x40100680
// PON_FIXTURE music: poke=0x40100200:0x10 poke=0x40100204:-1 poke=0x40100208:{-1|1} poke=0x4010020C:{0|2|1}
// PON_FIXTURE music: poke=0x40100210:0x40100700
// PON_FIXTURE music: poke=0x40100218:0x11 poke=0x4010021C:{-1|0|1} poke=0x40100220:{1|-1} poke=0x40100224:{2|0|1}
// PON_FIXTURE music: poke=0x40100228:0x40100700
// PON_FIXTURE music: poke=0x40100230:0x12 poke=0x40100234:{1|-1} poke=0x40100238:{0|-1} poke=0x4010023C:{1|0}
// PON_FIXTURE music: poke=0x40100240:0x40100720
// PON_FIXTURE music: poke=0x40100700:{5|7|3} poke=0x40100704:1 poke=0x40100708:{-1|1}
// PON_FIXTURE music: poke=0x40100710:{5|9} poke=0x40100714:0 poke=0x40100718:{1|-1}
// PON_FIXTURE music: poke=0x40100720:{5|9} poke=0x40100724:1 poke=0x40100728:{0|-1}
// PON_FIXTURE music: poke=0x40100300:0xA0 poke=0x40100304:0 poke=0x40100308:0 poke=0x4010030C:0
// PON_FIXTURE music: poke=0x40100318:0xA1 poke=0x4010031C:{-1|0} poke=0x40100320:{-1|1} poke=0x40100324:0

// ==== header helpers ==========================================================================

// TRUE while a song plays (the instance is starting or playing).
// PON_TEST: conv=thiscall ret=int poke=0x4F0002C0:{0|0xF|0x10|0x11|0x12|-1}
PON_FUNC(0x000C78CC) BOOL CIMS::getIsPlaying() {
    if (m_state == IMS_STATE_PLAYING || m_state == IMS_STATE_STARTING)
        return TRUE;
    return FALSE;
}

// CNP3MixMan::getGroupMixingGain (a header inline the linker kept here).
// PON_TEST: conv=thiscall args={0|0x16|0x5F|0x60|0x61|-1},ptr ret=int poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F000108:{0|1|1}
PON_FUNC(0x000C78E3) BOOL __thiscall CNP3MixMan_getGroupMixingGain(CNP3MixMan* self, u32 group, f32* out) {
    if (!self->m_isSetup)
        return FALSE;
    if (!self->m_dataLoaded) {
        RimTrace("CNP3MixMan::getGroupMixingGain():  No data loaded!\n");
        return FALSE;
    }
    if (group >= NP3_MIXMAN_PROGRAMS) {
        RimTrace("CNP3MixMan::getGroupMixingGain():  Group ID %u is out of range!\n", group);
        return FALSE;
    }
    *out = imsFld(self->m_groupGain[group]);
    return TRUE;
}

// ==== construction ============================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000C7928) CIMS::CIMS() {
    m_dt = 0.0f;
    m_isSetup = FALSE;
    m_isLoaded = FALSE;
    m_versionName[0] = 0;
    m_dataName[0] = 0;
    m_indexName[0] = 0;
    m_wadName[0] = 0;
    m_version = 0xFFFFFFFF;
    m_dataSize = 0;
    m_id = (s32)0x80000000;
    m_index = NULL;
    m_buffer = NULL;
    m_alignedBuffer = NULL;
    m_sampleHandle = -1;
    m_capture = -1;
    m_captureVoice = -1;
    m_queuedSample = -1;
    m_playingSample = -1;
    m_data = NULL;
    m_state = IMS_STATE_NONE;
    m_ending = FALSE;
    m_requestedStyle = -1;
    m_currentSong = -1;
    m_segmentType = IMS_SEGMENT_REGULAR;
    m_segment = -1;
    m_startSegment = -1;
    m_volume = 1.0f;
    m_style = -1;
    m_fadeFrames = 450;
    m_fadeCounter = 0xFFFFFFFF;
    for (s32 i = 0; i < IMS_NUM_STYLES; i++) {
        m_loopCount[i] = 0;
        m_maxLoops[i] = 0xFFFFFFFF;
    }
    m_readsDone = 0;
    m_readsRequested = 0;
}

// Deletes the instance (through its virtual destructor).
// PON_TEST: ret=int poke=0x0030AC38:{0|0x40500100} poke=0x40500100:0x00289BCC
PON_FUNC(0x000C7A25) BOOL CIMS::destroy() {
    if (s_instance) {
        delete s_instance;
        s_instance = NULL;
    }
    return TRUE;
}

// The song of a style (-1 when none, or before the data is loaded).
// PON_TEST: conv=thiscall args={3|5|0|-1},{0x40000100|0} ret=int use=music poke=0x4F000108:{0|1|1|1|2}
// PON_TEST: poke=0x40100000:{2|2|1|0}
PON_FUNC(0x000C7A40) BOOL CIMS::findSong(s32 style, s32* out) {
    s32 song = -1;
    if (out == NULL)
        return FALSE;
    if (m_isLoaded == TRUE) {
        for (u32 i = 0; i < m_data->m_numSongs; i++) {
            if (m_data->m_songs[i].m_style == style) {
                song = i;
                break;
            }
        }
    }
    *out = song;
    return TRUE;
}

// ==== the loader's waiting states: on once every requested read is done ===========================

// PON_TEST: conv=thiscall ret=int poke=0x4F00044C:{0|1|2|0x10002} poke=0x4F00044E:{0|1|2}
PON_FUNC(0x000C7A8B) BOOL CIMS::stateLoadingVersion() {
    if (m_readsDone == m_readsRequested)
        m_state = IMS_STATE_LOADED_VERSION;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F00044C:{0|1|2|0x10002} poke=0x4F00044E:{0|1|2}
PON_FUNC(0x000C7AA9) BOOL CIMS::stateLoadingIndexHeader() {
    if (m_readsDone == m_readsRequested)
        m_state = IMS_STATE_LOADED_INDEX_HEADER;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F00044C:{0|1|2|0x10002} poke=0x4F00044E:{0|1|2}
PON_FUNC(0x000C7AC7) BOOL CIMS::stateLoadingIndexBody() {
    if (m_readsDone == m_readsRequested)
        m_state = IMS_STATE_LOADED_INDEX_BODY;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F00044C:{0|1|2|0x10002} poke=0x4F00044E:{0|1|2}
PON_FUNC(0x000C7AE5) BOOL CIMS::stateLoadingDataHeader() {
    if (m_readsDone == m_readsRequested)
        m_state = IMS_STATE_LOADED_DATA_HEADER;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F00044C:{0|1|2|0x10002} poke=0x4F00044E:{0|1|2}
PON_FUNC(0x000C7B03) BOOL CIMS::stateLoadingData() {
    if (m_readsDone == m_readsRequested)
        m_state = IMS_STATE_LOADING_DATA + 1;
    return TRUE;
}

// Fixes up the data's pointers in place and numbers the samples: song s owns
// the sample ids s * 0x90 + (regular segments 0.., beginnings 0x48..,
// ends 0x60.., transitions 0x78..).
// The data at 0x40300004 (songs from 0x40300014): {0|1|2} songs; song 0 has
// {2|1|0} segments ({1|0} and 2 jumps), 1 transition, 2 beginnings, 1 end;
// song 1 (at 0x40300064) 1 segment (no jumps) and no pieces. The counts of
// song 1 lie where song 0's pieces go when there is one song (its data then
// starts at 0x40300064 too).
// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x4F0002A0:0x40300000 poke=0x40300004:{0|1|2|2}
// PON_TEST: poke=0x40300040:{2|1|0|2} poke=0x40300048:1 poke=0x40300050:2 poke=0x40300058:1
// PON_TEST: poke=0x40300090:1 poke=0x40300098:0 poke=0x403000A0:0 poke=0x403000A8:0
// PON_TEST: poke=0x403000C0:{1|0} poke=0x403000D8:2 poke=0x403000F0:{1|0}
PON_FUNC(0x000C7B21) BOOL CIMS::stateLoadedData() {
    m_data = (SIMSData*)(m_alignedBuffer + 4);
    u8* p = (u8*)m_data + sizeof(SIMSData);
    m_data->m_songs = (SIMSSong*)p;
    p += m_data->m_numSongs * sizeof(SIMSSong);
    for (u32 s = 0; s < m_data->m_numSongs; s++) {
        SIMSSong* song = &m_data->m_songs[s];
        u32 base = s * 0x90;
        song->m_segments = (SIMSSegment*)p;
        p += song->m_numSegments * sizeof(SIMSSegment);
        for (u32 i = 0; i < song->m_numSegments; i++) {
            SIMSSegment* segment = &song->m_segments[i];
            if (segment->m_numJumps) {
                segment->m_jumps = (SIMSJump*)p;
                p += segment->m_numJumps * sizeof(SIMSJump);
            }
            segment->m_sample = base + i;
        }
        song->m_transitions = (SIMSPiece*)p;
        p += song->m_numTransitions * sizeof(SIMSPiece);
        for (u32 i = 0; i < song->m_numTransitions; i++)
            song->m_transitions[i].m_sample = base + 0x78 + i;
        song->m_beginnings = (SIMSPiece*)p;
        p += song->m_numBeginnings * sizeof(SIMSPiece);
        for (u32 i = 0; i < song->m_numBeginnings; i++)
            song->m_beginnings[i].m_sample = base + 0x48 + i;
        song->m_ends = (SIMSPiece*)p;
        p += song->m_numEnds * sizeof(SIMSPiece);
        for (u32 i = 0; i < song->m_numEnds; i++)
            song->m_ends[i].m_sample = base + 0x60 + i;
    }
    m_state = IMS_STATE_FIXED_UP;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000C7C4A) BOOL CIMS::stateLoaded() {
    m_readsDone = 0;
    m_readsRequested = 0;
    m_isLoaded = TRUE;
    m_state = IMS_STATE_STOPPED;
    return TRUE;
}

// The style of the current song (-1 when none).
// PON_TEST: conv=thiscall ret=int use=music poke=0x4F000104:{0|1|1|1} poke=0x4F0002CC:{-1|0|1}
PON_FUNC(0x000C7C6B) s32 CIMS::getCurrentStyle() {
    if (m_isSetup && m_currentSong != -1)
        return m_data->m_songs[m_currentSong].m_style;
    return -1;
}

// ==== NoisePilot3 allocation of the index classes (template instances emitted here) ===============

// `p = count ? new CNP3Index[count] : new CNP3Index`.
// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100} stub=0x000E408B:{0|0x40800100}
template <> PON_FUNC(0x000C7C94) void NP3New<CNP3Index>(CNP3Index*& p, u32 count) {
    u32 bytes = count ? count * sizeof(CNP3Index) : sizeof(CNP3Index);
    if (count == 0) {
        void* object = CNP3Index::operator new(sizeof(CNP3Index));
        p = object ? CNP3Index_Ctor_0002C194(object) : NULL;
    } else {
        u32* block = (u32*)NP3_ClassNewArray_000E408B(count * sizeof(CNP3Index) + 4);
        CNP3Index* array = NULL;
        if (block) {
            *block = count;
            array = (CNP3Index*)(block + 1);
            eh_vector_constructor_iterator_001F93BA(array, sizeof(CNP3Index), count,
                                                    (void*)&CNP3Index_Ctor_0002C194,
                                                    (void*)&CNP3Index_Dtor_000D1801);
        }
        p = array;
    }
    CHeap::trackAlloc(p, bytes);
}

// A byte array from the NoisePilot3 heap (at least one byte).
// PON_TEST: args=ptr,{0|1|0x41|0x10000} ret=void stub=0x000EF5A1:{0|0x40800100}
template <> PON_FUNC(0x000C7D32) void NP3New<u8>(u8*& p, u32 count) {
    if (count == 0)
        count = 1;
    p = (u8*)NP3_HeapNew(count, 0, 0, 0, 0);
    CHeap::trackAlloc(p, count);
}

// `p = count ? new CNP3IndexEntry[count] : new CNP3IndexEntry`.
// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100} stub=0x000E408B:{0|0x40800100}
template <> PON_FUNC(0x000C7D5C) void NP3New<CNP3IndexEntry>(CNP3IndexEntry*& p, u32 count) {
    u32 bytes = count ? count * sizeof(CNP3IndexEntry) : sizeof(CNP3IndexEntry);
    if (count == 0) {
        p = new CNP3IndexEntry;
    } else {
        u32* block = (u32*)NP3_ClassNewArray_000E408B(count * sizeof(CNP3IndexEntry) + 4);
        CNP3IndexEntry* array = NULL;
        if (block) {
            *block = count;
            array = (CNP3IndexEntry*)(block + 1);
            eh_vector_constructor_iterator_001F93BA(array, sizeof(CNP3IndexEntry), count,
                                                    (void*)&CNP3IndexEntry_Ctor_000D1290,
                                                    (void*)&NP3_EmptyFunction_00023ECD);
        }
        p = array;
    }
    CHeap::trackAlloc(p, bytes);
}

// `delete[]` (flags & 2) or `delete` of a CNP3Index (the compiler's vector
// deleting destructor of a class without a vftable).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
PON_FUNC(0x000C7DFA) void* __thiscall CNP3Index_vectorDeletingDestructor(CNP3Index* self, u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)self - 1;
        eh_vector_destructor_iterator_001F92F8(self, sizeof(CNP3Index), *cookie, (void*)&CNP3Index_Dtor_000D1801);
        if (flags & 1)
            NP3_ClassDeleteArray_00011724(cookie);
        return cookie;
    }
    self->~CNP3Index();
    if (flags & 1)
        CNP3Index::operator delete(self);
    return self;
}

// `delete[]` (flags & 2) or `delete` of index entries.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
PON_FUNC(0x000C7E45) void* CNP3IndexEntry::vectorDeletingDestructor(u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)this - 1;
        eh_vector_destructor_iterator_001F92F8(this, sizeof(CNP3IndexEntry), *cookie,
                                               (void*)&NP3_EmptyFunction_00023ECD);
        if (flags & 1)
            NP3_ClassDeleteArray_00011724(cookie);
        return cookie;
    }
    this->~CNP3IndexEntry();
    if (flags & 1)
        CNP3IndexEntry::operator delete(this);
    return this;
}

// `delete p` / `delete[] p` of an index.
// PON_TEST: args=ptr,{0|1} ret=void poke=0x40000100:{0|0x40800100}
template <> PON_FUNC(0x000C7E90) void NP3Delete<CNP3Index>(CNP3Index*& p, BOOL array) {
    if (p) {
        if (!array)
            delete p;
        else
            CNP3Index_vectorDeletingDestructor(p, 3);
        CHeap::trackFree(p);
        p = NULL;
    }
}

// ==== playing =================================================================================

// Starts a style (the current one when `style` is -1, style 0 when nothing
// played yet): the stopped state starts its song; while a regular segment
// plays, its queued successor is dropped so that the change comes sooner.
// The loop limit is stored before `style` is checked: style -1 writes it into
// m_loopCount[0x2B] (an original slip).
// PON_TEST: conv=thiscall args={-1|3|5|0},{-1|0|2},{-1|2} ret=int seeds=256 use=music,np3
// PON_TEST: poke=0x4F000104:{0|1|1|1|1|1} poke=0x4F000108:{1|1|0|1} poke=0x4F0002CC:{-1|0|1}
// PON_TEST: stub=0x000C7C6B:{-1|3|5|0} stub=0x000C78CC:{0|1} stub=0x000C7A40:{0|1|1}
// PON_TEST: out=0x000C7A40:1:{-1|0|1} poke=0x4F0002A4:{-1|7} poke=0x4F0002D0:{0|3|1}
PON_FUNC(0x000C7EC8) BOOL CIMS::start(s32 style, s32 segment, u32 maxLoops) {
    s32 song = -1;
    s32 current = 0;
    if (!m_isSetup)
        return FALSE;
    if (m_isLoaded == TRUE)
        current = getCurrentStyle();
    m_maxLoops[style] = maxLoops;
    m_startSegment = segment;
    if (style != -1 && style != current) {
        m_requestedStyle = style;
    } else if (current != -1) {
        if (getIsPlaying() == TRUE)
            return TRUE;
        m_requestedStyle = current;
    } else {
        if (!findSong(0, &song))
            return FALSE;
        if (song == -1) {
            RimTrace("CIMS::start():  Could not start with old style -- start cancelled!\n");
            return FALSE;
        }
        RimTrace("CIMS::start():  Could not start with old style -- using default style %i\n", 0);
        m_requestedStyle = 0;
    }
    if (m_sampleHandle != -1 && m_segmentType == IMS_SEGMENT_REGULAR)
        CNP3::getInstance()->dequeueSample(m_sampleHandle);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=np3 poke=0x4F000104:{0|1|1|1} poke=0x4F0002A4:{-1|3|3} stub=0x000CACF9:{0|1}
PON_FUNC(0x000C7F94) BOOL CIMS::pause() {
    CNP3* np3 = CNP3::getInstance();
    if (!m_isSetup)
        return FALSE;
    if (m_sampleHandle != -1 && !np3->pause(m_sampleHandle, NP3_TYPE_SAMPLE)) {
        RimTrace("CIMS::pause():  Failed to pause Sample instance!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|2} ret=int use=np3 poke=0x4F000104:{0|1|1|1} poke=0x4F0002A4:{-1|3|3}
// PON_TEST: stub=0x000CAD68:{0|1}
PON_FUNC(0x000C7FD3) BOOL CIMS::resume(BOOL all) {
    CNP3* np3 = CNP3::getInstance();
    if (!m_isSetup)
        return FALSE;
    if (m_sampleHandle != -1 && !np3->resume(m_sampleHandle, NP3_TYPE_SAMPLE, all)) {
        RimTrace("CIMS::resume():  Failed to resume Sample instance!\n");
        return FALSE;
    }
    return TRUE;
}

// The music's gain: the global music group's gain (the smallest gain while
// it is muted) times the music group's gain and level gain (the second one
// while the player flag is set) times its mixing gain, faded out as
// (remaining / fade)^4 while fading, times the song's volume.
// PON_FIXTURE vol: poke=0x4080046C:{1|0|2} stub=0x000C9B93:{0|1|1|1|1|1|1|1|1}
// PON_FIXTURE vol: out=0x000C9B93:1:{0x3F000000|0x3F800000|0x3E99999A|0x00000001}
// PON_FIXTURE vol: stub=0x000C9C01:{0|1|1|1|1|1|1|1} out=0x000C9C01:1:{0|1|0|0|2} stub=0x000C9FDE:{0|1|1|1|1|1|1}
// PON_FIXTURE vol: out=0x000C9FDE:1:{0x40400100} poke=0x40400116:{0x3F400000|0x3DCCCCCD} poke=0x4040011A:{0x3F19999A|0x41200000}
// PON_FIXTURE vol: stub=0x000D1A0F:{0|1|1|1|1|1} out=0x000D1A0F:0:{0x3F333333|0x3F800000}
// PON_FIXTURE vol: poke=0x002EA6DC:0x40900100 stub=0x000C78E3:{0|1|1|1|1|1} out=0x000C78E3:1:{0x3F666666|0x3F800000}
// PON_TEST: conv=thiscall ret=int seeds=512 use=np3,vol
// PON_TEST: poke=0x4F0002E8:{-1|-1|1|100|0|451|0x80000001} poke=0x4F0002E4:{450|450|7|0x80000000}
// PON_TEST: poke=0x4F0002DC:{0x3F800000|0x3E4CCCCD|0x3F3D70A4} poke=0x4F0002A4:{-1|5} stub=0x000CADE2:{0|1|1|1}
PON_FUNC(0x000C8018) BOOL CIMS::updateVolume() {
    CNP3* np3 = CNP3::getInstance();
    BOOL muted = FALSE;
    f32 musicGain = 1.0f;
    if (!np3->getGroupGain(IMS_GLOBAL_MUSIC, &musicGain)) {
        RimTrace("CIMS::udpateVolume():  Failed to get global music gain!\n");
        return FALSE;
    }
    if (!np3->getIsGroupMuted(IMS_GLOBAL_MUSIC, &muted)) {
        RimTrace("CIMS::udpateVolume():  Failed to get global mute flag!\n");
        return FALSE;
    }
    f32 gain = NP3_MIN_GAIN;
    if (muted != TRUE)
        gain = musicGain;
    CNP3Group* group = NULL;
    f32 groupGain = 1.0f;
    if (!np3->getGroup(IMS_MUSIC_GROUP, &group)) {
        RimTrace("CIMS::updateVolume():  Failed to get music group!\n");
        return FALSE;
    }
    if (!group->getGain(&groupGain)) {
        RimTrace("CIMS::updateVolume():  Failed to get music group gain!\n");
        return FALSE;
    }
    f32 levelGain = np3->m_playerFlag == 1 ? group->m_data.m_0C : group->m_data.m_08;
    groupGain = levelGain * groupGain;
    gain = groupGain * gain;
    f32 mixGain = 1.0f;
    if (!CNP3MixMan_getGroupMixingGain(CSingleton<CNP3MixMan>::getInstance(), IMS_MUSIC_GROUP, &mixGain)) {
        RimTrace("CIMS::updateVolume():  Failed to get Group's current mixing gain!\n");
        return FALSE;
    }
    gain = mixGain * gain;
    if (m_fadeCounter != 0xFFFFFFFF) {
        m_fadeCounter--;
        x87 t = (x87)m_fadeCounter / (x87)m_fadeFrames;
        gain = (f32)(t * t * t * t * gain);
    }
    if (!np3->setGain(m_sampleHandle, NP3_TYPE_SAMPLE, (f32)((x87)gain * m_volume))) {
        RimTrace("CIMS::updateVolume():  Failed to set IMS gain!\n");
        return FALSE;
    }
    return TRUE;
}

// Builds the index entries from the loaded index body, then frees the buffer.
// PON_TEST: conv=thiscall ret=int use=np3 poke=0x4F000298:0x40200000 poke=0x40200000:{0|1|3}
// PON_TEST: poke=0x4F0002A0:0x40300040 stub=0x000EF426:{1} out=0x000EF426:1:{0|1|1|1}
// PON_TEST: out=0x000C7D5C:0@4:{0x40400000}
PON_FUNC(0x000C81B9) BOOL CIMS::stateLoadedIndexBody() {
    BOOL possible = FALSE;
    CHeap::getIsAllocationPossible(m_index->m_count * sizeof(CNP3IndexEntry) + 4, &possible);
    if (!possible) {
        RimTrace("CIMS::stateLoadedIndexBody():  Not enough memory for index entries!  Unloading aged Presets!\n");
        CNP3::getInstance()->unloadAgedPresets(FALSE);
    } else {
        NP3New(m_index->m_entries, m_index->m_count);
        for (u32 i = 0; i < m_index->m_count; i++)
            m_index->m_entries[i].set(&((const u32*)m_alignedBuffer)[i]);
        NP3Delete(m_buffer, TRUE);
        m_alignedBuffer = NULL;
        m_state = IMS_STATE_LOADED_INDEX;
    }
    return TRUE;
}

// After a segment started: the volume, and the start segment is used up.
// PON_TEST: conv=thiscall ret=int stub=0x000C8018:{0|1}
PON_FUNC(0x000C8275) BOOL CIMS::onSegmentStarted() {
    updateVolume();
    m_startSegment = -1;
    return TRUE;
}

// Back to "stopped": no sample instance, the queued / playing samples released.
// PON_TEST: conv=thiscall ret=int use=np3 poke=0x4F0002B0:{-1|9} poke=0x4F0002B4:{-1|8|7}
PON_FUNC(0x000C8289) BOOL CIMS::reset() {
    m_fadeCounter = 0xFFFFFFFF;
    m_style = -1;
    m_sampleHandle = -1;
    if (m_queuedSample != -1) {
        CNP3::getInstance()->releaseSample(m_queuedSample);
        m_queuedSample = -1;
    }
    if (m_playingSample != -1) {
        CNP3::getInstance()->releaseSample(m_playingSample);
        m_playingSample = -1;
    }
    m_ending = FALSE;
    memset(m_loopCount, 0, sizeof(m_loopCount));
    m_state = IMS_STATE_STOPPED;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|0x1234} ret=int use=np3 poke=0x4F0002A4:{-1|5} stub=0x000CAC68:{0|1}
PON_FUNC(0x000C8302) BOOL CIMS::enqueueSample(u32 sample) {
    if (!CNP3::getInstance()->enqueueSample(m_sampleHandle, sample)) {
        RimTrace("CIMS::enqueueSample():  Enqueue failed!\n");
        return FALSE;
    }
    m_queuedSample = sample;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|0|-1|-1|30|0x1C2} ret=int seeds=256 use=np3 poke=0x4F000104:{0|1|1|1|1}
// PON_TEST: poke=0x4F0002A4:{-1|4} poke=0x4F0002A8:{-1|6} poke=0x4F0002AC:{-1|7} poke=0x4F0002C0:{0xF|0x11|0x10}
// PON_TEST: poke=0x4F0002C4:{0|1|0} poke=0x4F0002D0:{0|3|-1}
PON_FUNC(0x000C8342) BOOL CIMS::stop(s32 fade) {
    if (!m_isSetup)
        return FALSE;
    if (fade == 0) {
        CNP3* np3 = CNP3::getInstance();
        if (m_sampleHandle != -1) {
            np3->setCallback(m_sampleHandle, NP3_TYPE_SAMPLE, NULL, 0, 0);
            np3->stop(m_sampleHandle, NP3_TYPE_SAMPLE);
        }
        if (m_capture != -1) {
            np3->removeSampleCallback(m_capture, m_captureVoice);
            m_captureVoice = -1;
            np3->releaseSample(m_capture);
            m_capture = -1;
        }
        reset();
    } else if (fade == -1) {
        if (m_state != IMS_STATE_STOPPED && !m_ending) {
            if (m_sampleHandle != -1 && m_segmentType == IMS_SEGMENT_REGULAR)
                CNP3::getInstance()->dequeueSample(m_sampleHandle);
            m_ending = TRUE;
        }
    } else {
        m_fadeFrames = fade;
        m_fadeCounter = fade;
    }
    m_requestedStyle = -1;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000C842C) BOOL CIMS::shutdown() {
    stop(0);
    m_isLoaded = FALSE;
    m_dataSize = 0;
    m_versionName[0] = 0;
    m_dataName[0] = 0;
    m_indexName[0] = 0;
    m_wadName[0] = 0;
    m_data = NULL;
    m_version = 0xFFFFFFFF;
    m_id = (s32)0x80000000;
    NP3Delete(m_buffer, TRUE);
    m_alignedBuffer = NULL;
    NP3Delete(m_index, FALSE);
    m_sampleHandle = -1;
    m_capture = -1;
    m_captureVoice = -1;
    m_queuedSample = -1;
    m_playingSample = -1;
    m_dt = 0.0f;
    m_readsDone = 0;
    m_readsRequested = 0;
    for (s32 i = 0; i < IMS_NUM_STYLES; i++) {
        m_loopCount[i] = 0;
        m_maxLoops[i] = 0xFFFFFFFF;
    }
    m_isSetup = FALSE;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0x00289BCC
PON_FUNC(0x000C84E9) CIMS::~CIMS() {
    shutdown();
}

// Names the data files (see IMS.h) and starts loading (nothing without sound,
// file source 0 or 3; the CNP3 instance must exist). Set up with the same id
// it does nothing; with another it starts over.
// PON_TEST: conv=thiscall args=str:music\ims,str:music\idx,str:sound\w|sound\musicwad|w,{5|0x80000000|7}
// PON_TEST: ret=int seeds=256 poke=0x002EF594:0x40800000 poke=0x408002E0:{1|0|3|2|1|1}
// PON_TEST: poke=0x002EA6D8:{0x40900100|0x40900100|0|0x40900100} poke=0x4F000104:{0|1|0|1|1}
// PON_TEST: poke=0x4F000294:{7|5} execute=0x001FA1D0,0x001FA1E0
PON_FUNC(0x000C8521) BOOL CIMS::setup(const char* name, const char* indexName, const char* wadName, s32 id) {
    if (g_imsDebugSettings_002EF594->m_fileSource == 0 || g_imsDebugSettings_002EF594->m_fileSource == 3)
        return TRUE;
    if (CSingleton<CNP3>::s_instance == NULL)
        return FALSE;
    if (m_isSetup == TRUE) {
        if (m_id == id)
            return TRUE;
        shutdown();
    }
    m_versionName[0] = 0;
    m_dataName[0] = 0;
    m_indexName[0] = 0;
    m_wadName[0] = 0;
    strcpy(m_versionName, name);
    strcat(m_versionName, "VersionV3");
    strcpy(m_dataName, name);
    strcpy(m_indexName, indexName);
    strcpy(m_wadName, wadName);
    const char* base = strrchr(m_wadName, '\\');
    if (base == NULL)
        base = m_wadName;
    while (strlen(base) < 9)
        strcat(m_wadName, "_");
    m_id = id;
    m_state = IMS_STATE_READY;
    m_isLoaded = FALSE;
    m_dataSize = 0;
    m_index = NULL;
    m_buffer = NULL;
    m_alignedBuffer = NULL;
    m_sampleHandle = -1;
    m_capture = -1;
    m_captureVoice = -1;
    m_queuedSample = -1;
    m_playingSample = -1;
    m_volume = 1.0f;
    m_ending = FALSE;
    m_requestedStyle = -1;
    m_currentSong = -1;
    m_segmentType = IMS_SEGMENT_REGULAR;
    m_segment = -1;
    m_startSegment = -1;
    m_style = -1;
    m_fadeFrames = 450;
    m_fadeCounter = 0xFFFFFFFF;
    for (s32 i = 0; i < IMS_NUM_STYLES; i++) {
        m_loopCount[i] = 0;
        m_maxLoops[i] = 0xFFFFFFFF;
    }
    m_readsDone = 0;
    m_readsRequested = 0;
    m_isSetup = TRUE;
    return TRUE;
}

// `p = count ? new CIMS[count] : new CIMS`.
// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x000C86CB) void NP3New<CIMS>(CIMS*& p, u32 count) {
    u32 bytes = count ? count * sizeof(CIMS) : sizeof(CIMS);
    if (count == 0) {
        p = new CIMS;
    } else {
        u32* block = (u32*)CIMS::operator new[](count * sizeof(CIMS) + 4);
        CIMS* array = NULL;
        if (block) {
            *block = count;
            array = (CIMS*)(block + 1);
            eh_vector_constructor_iterator_001F93BA(array, sizeof(CIMS), count, (void*)&CIMS_Ctor_000C7928,
                                                    (void*)&CIMS_Dtor_000C84E9);
        }
        p = array;
    }
    CHeap::trackAlloc(p, bytes);
}

// Slot 0 of the CIMS vftable.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4} poke=0x4F000100:0x00289BCC
PON_FUNC(0x000C8779) void* CIMS::vectorDeletingDestructor(u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)this - 1;
        eh_vector_destructor_iterator_001F92F8(this, sizeof(CIMS), *cookie, (void*)&CIMS_Dtor_000C84E9);
        if (flags & 1)
            CIMS::operator delete[](cookie);
        return cookie;
    }
    this->CIMS::~CIMS();
    if (flags & 1)
        CIMS::operator delete(this);
    return this;
}

// PON_TEST: ret=int poke=0x0030AC38:{0|0|0x40500100} stub=0x000C86CB:{0} out=0x000C86CB:0:{0|0x40600100|0}
PON_FUNC(0x000C87C7) BOOL CIMS::create() {
    if (!s_instance) {
        NP3New(s_instance, 0);
        if (!s_instance)
            return FALSE;
    }
    return TRUE;
}

// PON_TEST: ret=ptr poke=0x0030AC38:{0|0x40500100}
PON_FUNC(0x000C87EE) CIMS* CIMS::getInstance() {
    create();
    return s_instance;
}

// ==== callbacks ===============================================================================

// The sample instance's events: 2 it plays; 4 the queued sample started (the
// one before is released); 6 the queued sample was dropped; 7 the instance
// ended; on failures (1, 3, 5) the music stops and starts its style again.
// PON_TEST: args={0|1|2|3|4|5|6|7|8|9|10|-1},{0|0|0|1},int,int,int ret=void seeds=256 use=ims,np3,music
// PON_TEST: poke=0x4F000104:{0|1|1|1|1} poke=0x4F0002B0:{-1|9} poke=0x4F0002B4:{-1|8}
// PON_TEST: stub=0x000C7C6B:{-1|2|0} poke=0x4F0002A4:{0|3}
PON_FUNC(0x000C87F9) void CIMS::callbackNP3(s32 event, s32 type, s32 index, u32 user1, u32 user2) {
    if (!s_instance)
        return;
    CIMS* ims = getInstance();
    if (!ims->m_isSetup)
        return;
    if (type != NP3_TYPE_SAMPLE) {
        RimTrace("CIMS::callbackNP3():  Unknown sound type %i!\n", type);
        return;
    }
    switch (event) {
    case 0:
    case 8:
    case 9:
        break;
    case 1:
        RimTrace("CIMS::callbackNP3():  Sample instance capture failed!\n");
        goto restart;
    case 2:
        ims->m_state = IMS_STATE_PLAYING;
        break;
    case 3:
        RimTrace("CIMS::callbackNP3():  Sample instance playing failed!\n");
    restart:
        ims->stop(0);
        CNP3::getInstance()->unloadAgedPresets(FALSE);
        ims->start(ims->getCurrentStyle(), 0, ims->m_maxLoops[ims->getCurrentStyle()]);
        break;
    case 4: {
        if (ims->m_playingSample != -1) {
            CNP3::getInstance()->releaseSample(ims->m_playingSample);
            ims->m_playingSample = -1;
        }
        s32 queued = ims->m_queuedSample;
        ims->m_queuedSample = -1;
        ims->m_playingSample = queued;
        break;
    }
    case 5:
        RimTrace("CIMS::callbackNP3():  Failed to enqueue Sample!\n");
        CNP3::getInstance()->releaseSample(ims->m_queuedSample);
        ims->m_queuedSample = -1;
        ims->stop(0);
        ims->start(ims->getCurrentStyle(), 0, ims->m_maxLoops[ims->getCurrentStyle()]);
        break;
    case 6:
        CNP3::getInstance()->releaseSample(ims->m_queuedSample);
        ims->m_queuedSample = -1;
        break;
    case 7:
        ims->reset();
        return;
    default:
        RimTrace("CIMS::callbackNP3():  Unknown event %i!\n", event);
        break;
    }
}

// The audio manager's capture events: 0 captured (queue the sample on the
// instance), 1 failed. The music stops unless the sample could be queued.
// PON_TEST: args={0|1|2|-1},{0|0x55},{0|1|2},int ret=void use=ims,np3 poke=0x4F000104:{0|1|1|1|1}
// PON_TEST: poke=0x4F0002A8:{-1|6} poke=0x4F0002AC:{-1|7} stub=0x000C8302:{0|1}
PON_FUNC(0x000C8985) void CIMS::callbackAudioMan(s32 event, u32 sample, u32 type, u32 id) {
    if (!s_instance)
        return;
    CIMS* ims = getInstance();
    if (!ims->m_isSetup)
        return;
    switch (event) {
    case 0:
        CNP3::getInstance()->removeSampleCallback(ims->m_capture, ims->m_captureVoice);
        ims->m_capture = -1;
        ims->m_captureVoice = -1;
        if (ims->enqueueSample(sample))
            return;
        RimTrace("CIMS::callbackAudioMan():  Enqueue failed!\n");
        break;
    case 1:
        RimTrace("CIMS::callbackAudioMan():  Capture failed (type %u, ID %u!  Sample must not exist!\n", type, id);
        CNP3::getInstance()->removeSampleCallback(ims->m_capture, ims->m_captureVoice);
        ims->m_capture = -1;
        ims->m_captureVoice = -1;
        break;
    default:
        RimTrace("CIMS::callbackAudioMan():  Unknown event %i!\n", event);
        return;
    }
    ims->stop(0);
}

// A read is done: counted when complete (the context is the size asked for).
// PON_TEST: args={4|0|0x100},{4|0x100|4},int ret=void use=ims poke=0x4F000104:{0|1|1|1|1}
// PON_TEST: poke=0x4F00044C:{0|5|0xFFFF}
PON_FUNC(0x000C8A4F) void CIMS::callbackDiskMan(u32 bytesRead, void* context, u32 userData) {
    if (!s_instance)
        return;
    CIMS* ims = getInstance();
    if (!ims->m_isSetup)
        return;
    if (bytesRead != (u32)context) {
        RimTrace("CIMS::callbackDiskMan():  only read %u/%u bytes!\n", bytesRead, (u32)context);
        return;
    }
    ims->m_readsDone++;
}

// ==== the loader ==============================================================================

// Reads the data version from "<name>VersionV3.BIN".
// PON_TEST: conv=thiscall ret=int use=np3 poke=0x002EB708:0x40A00100 stub=0x000C9D63:{0x40720000}
// PON_TEST: stub=0x000F5044:{0|1} poke=0x4F00044E:{0|3}
PON_FUNC(0x000C8A88) BOOL CIMS::stateReady() {
    m_readsDone = 0;
    m_readsRequested = 0;
    CNP3* np3 = CNP3::getInstance();
    CDiskManFront* diskMan = CSingleton<CDiskManFront>::getInstance();
    if (!diskMan->requestRead(10, np3->figureFilename(m_versionName, "BIN", 0, NP3_LANGUAGE_GLOBAL), 0, 0,
                              &m_version, 4, 1, callbackDiskMan, (void*)4, 0, NULL, TRUE, 0)) {
        RimTrace("CIMS::stateReady():  Failed to request read of IMS version!\n");
        return FALSE;
    }
    m_readsRequested++;
    m_state = IMS_STATE_LOADING_VERSION;
    return TRUE;
}

// Appends "_<version>" to the data, index and WAD names, makes the WAD the
// CNP3 auxiliary source 1 and reads the index header (its entry count).
// PON_TEST: conv=thiscall ret=int use=np3 poke=0x002EB708:0x40A00100 stub=0x000C9D63:{0x40720000|0x40730000}
// PON_TEST: stub=0x000CCB52:{0|1|1} stub=0x000F5044:{0|1} poke=0x4F00028C:{3|0xFFFFFFFF|17}
// PON_TEST: poke=0x4F00016C:0x6973756D poke=0x4F0001CC:0x786469 poke=0x4F00022C:0x5F5F5F77
// PON_TEST: out=0x000C7C94:0:{0x40300000} execute=0x001FA2C8,0x001FA1E0
PON_FUNC(0x000C8B12) BOOL CIMS::stateLoadedVersion() {
    char suffix[15] = {0};
    sprintf(suffix, "_%u", m_version);
    strcat(m_dataName, suffix);
    strcat(m_indexName, suffix);
    strcat(m_wadName, suffix);
    CNP3* np3 = CNP3::getInstance();
    const char* wad = CNP3::getInstance()->figureFilename(m_wadName, "WAD", 0, NP3_LANGUAGE_GLOBAL);
    if (!np3->setFilenameSource(IMS_SOURCE, wad, 4)) {
        RimTrace("CIMS::stateLoadedVersion():  Failed to set NP3 aux source filename to %s!\n", m_wadName);
        return FALSE;
    }
    NP3New(m_index, 0);
    m_readsDone = 0;
    m_readsRequested = 0;
    np3 = CNP3::getInstance();
    CDiskManFront* diskMan = CSingleton<CDiskManFront>::getInstance();
    if (!diskMan->requestRead(10, np3->figureFilename(m_indexName, "IDX", 0, NP3_LANGUAGE_GLOBAL), 0, 0,
                              m_index, 4, 1, callbackDiskMan, (void*)4, 0, NULL, TRUE, 0)) {
        RimTrace("CIMS::stateLoadedVersion():  Failed to request read of Index header!\n");
        return FALSE;
    }
    m_readsRequested++;
    m_state = IMS_STATE_LOADING_INDEX_HEADER;
    return TRUE;
}

// Reads the index body (the entries after the count) into a 0x40-aligned buffer.
// PON_TEST: conv=thiscall ret=int use=np3 poke=0x002EB708:0x40A00100 stub=0x000C9D63:{0x40720000}
// PON_TEST: poke=0x4F000298:0x40200000 poke=0x40200000:{0|1|0x10|0x3FFFFFF0} stub=0x000EF426:{1}
// PON_TEST: out=0x000EF426:1:{0|1|1|1} out=0x000C7D32:0:{0x40300010|0x40300040} stub=0x000F5044:{0|1}
// PON_TEST: stub=0x00170432:{0x40300040}
PON_FUNC(0x000C8C44) BOOL CIMS::stateLoadedIndexHeader() {
    BOOL possible = FALSE;
    u32 size = m_index->m_count * sizeof(CNP3IndexEntry) + 0x40;
    CHeap::getIsAllocationPossible(size, &possible);
    if (!possible) {
        RimTrace("CIMS::stateLoadedIndexHeader():  Not enough memory for load buffer!  Unloading aged Presets!\n");
        CNP3::getInstance()->unloadAgedPresets(FALSE);
        return TRUE;
    }
    NP3New(m_buffer, size);
    memset(m_buffer, 0, size);
    m_alignedBuffer = (u8*)AlignUpU32((u32)m_buffer, 0x40);
    m_readsDone = 0;
    m_readsRequested = 0;
    CNP3* np3 = CNP3::getInstance();
    CDiskManFront* diskMan = CSingleton<CDiskManFront>::getInstance();
    u32 bytes = m_index->m_count * sizeof(CNP3IndexEntry);
    if (!diskMan->requestRead(10, np3->figureFilename(m_indexName, "IDX", 0, NP3_LANGUAGE_GLOBAL), 4, 0,
                              m_alignedBuffer, bytes, 1, callbackDiskMan, (void*)bytes, 0, NULL, TRUE, 0)) {
        RimTrace("CIMS::stateLoadedIndexHeader():  Failed to request read of Index body!\n");
        NP3Delete(m_buffer, TRUE);
        return FALSE;
    }
    m_readsRequested++;
    m_state = IMS_STATE_LOADING_INDEX_BODY;
    return TRUE;
}

// Reads the size of the music data (the data file's first word).
// PON_TEST: conv=thiscall ret=int use=np3 poke=0x002EB708:0x40A00100 stub=0x000C9D63:{0x40720000}
// PON_TEST: stub=0x000F5044:{0|1} poke=0x4F00044E:{0|3}
PON_FUNC(0x000C8D63) BOOL CIMS::stateLoadedIndex() {
    m_readsDone = 0;
    m_readsRequested = 0;
    CNP3* np3 = CNP3::getInstance();
    CDiskManFront* diskMan = CSingleton<CDiskManFront>::getInstance();
    if (!diskMan->requestRead(10, np3->figureFilename(m_dataName, "IMS", 0, NP3_LANGUAGE_GLOBAL), 0, 0,
                              &m_dataSize, 4, 1, callbackDiskMan, (void*)4, 0, NULL, TRUE, 0)) {
        RimTrace("CIMS::stateLoadedIndex():  Failed to request read of IMS data file size!\n");
        return FALSE;
    }
    m_readsRequested++;
    m_state = IMS_STATE_LOADING_DATA_HEADER;
    return TRUE;
}

// Reads the music data (from the file's start) into a 0x40-aligned buffer.
// The buffer is kept when the request fails.
// PON_TEST: conv=thiscall ret=int use=np3 poke=0x002EB708:0x40A00100 stub=0x000C9D63:{0x40720000}
// PON_TEST: poke=0x4F000290:{0|4|0x1234|0xFFFFFFF0} stub=0x000EF426:{1}
// PON_TEST: out=0x000EF426:1:{0|1|1|1} out=0x000C7D32:0:{0x40300010|0x40300040} stub=0x000F5044:{0|1}
// PON_TEST: stub=0x00170432:{0x40300040}
PON_FUNC(0x000C8DED) BOOL CIMS::stateLoadedDataHeader() {
    u32 size = m_dataSize + 0x40;
    BOOL possible = FALSE;
    CHeap::getIsAllocationPossible(size, &possible);
    if (!possible) {
        RimTrace("CIMS::stateLoadedHeader():  Not enough memory for load buffer!  Unloading aged Presets!\n");
        CNP3::getInstance()->unloadAgedPresets(FALSE);
        return TRUE;
    }
    NP3New(m_buffer, size);
    memset(m_buffer, 0, size);
    m_alignedBuffer = (u8*)AlignUpU32((u32)m_buffer, 0x40);
    m_readsDone = 0;
    m_readsRequested = 0;
    CNP3* np3 = CNP3::getInstance();
    CDiskManFront* diskMan = CSingleton<CDiskManFront>::getInstance();
    u32 bytes = m_dataSize;
    if (!diskMan->requestRead(10, np3->figureFilename(m_dataName, "IMS", 0, NP3_LANGUAGE_GLOBAL), 0, 0,
                              m_alignedBuffer, bytes, 1, callbackDiskMan, (void*)bytes, 0, NULL, TRUE, 0)) {
        RimTrace("CIMS::stateLoadedDataHeader():  Failed to request read of IMS data!\n");
        return FALSE;
    }
    m_readsRequested++;
    m_state = IMS_STATE_LOADING_DATA;
    return TRUE;
}

// ==== the player ==============================================================================

// Sets up a new sample instance for the music (streamed from source 1,
// priority 100; the rear channels at half gain with Dolby Digital surround).
static inline BOOL imsSetUpInstance(CNP3SampleInstance* instance, u32 offset, const char** message,
                                    const char* priorityMessage, const char* gainsMessage) {
    instance->m_offset = offset;
    instance->m_source = IMS_SOURCE;
    instance->m_flags |= NP3_INSTANCE_FLAG_800;
    instance->m_flags |= NP3_INSTANCE_FLAG_FASTER;
    if (!instance->setPriority(100)) {
        *message = priorityMessage;
        return FALSE;
    }
    BOOL ok;
    if (NP3_IsSurroundAC3_000E39C8() == TRUE)
        ok = instance->setChannelGains(1.0f, 1.0f, NP3_MIN_GAIN, NP3_MIN_GAIN, 0.5f, 0.5f);
    else
        ok = instance->setChannelGains(1.0f, 1.0f, NP3_MIN_GAIN, NP3_MIN_GAIN, NP3_MIN_GAIN, NP3_MIN_GAIN);
    if (!ok) {
        *message = gainsMessage;
        return FALSE;
    }
    return TRUE;
}

// Plays a regular segment: on a new sample instance when `start`, else
// captured (and queued on the playing instance by callbackAudioMan). After the
// instance is playing a failure stops it but still returns TRUE.
// PON_FIXTURE inst: stub=0x000C9EC4:{0|1|1|1|1} out=0x000C9EC4:1:{0x40500100} poke=0x40500100:0x00290C2C
// PON_FIXTURE inst: stub=0x000D6CD1:{0|1|1|1} stub=0x000E39C8:{0|1|2}
// PON_TEST: conv=thiscall args={0|1},{0x40100200|0x40100218},{1|1|0|2} ret=int seeds=256 use=np3,music,index,inst
// PON_TEST: stub=0x000CB7B3:{0|1|1|1|1} stub=0x000CE7EF:{0|1} poke=0x40100200:{0x10|0x10010}
PON_FUNC(0x000C8EED) BOOL CIMS::playRegularSegment(s32 song, SIMSSegment* segment, BOOL start) {
    CNP3* np3 = CNP3::getInstance();
    CNP3SampleInstance* instance = NULL;
    if (start == TRUE) {
        if (!np3->play((u16)segment->m_sample, NP3_TYPE_SAMPLE, callbackNP3, 0, segment->m_sample, &m_sampleHandle)) {
            RimTrace("CIMS::playRegularSegment():  Failed to play regular %i!\n", segment->m_sample);
            return FALSE;
        }
        const char* message;
        if (!np3->getSampleInstance(m_sampleHandle, &instance)) {
            message = "CIMS::playRegularSegment():  Failed to get new Sample instance!\n";
        } else if (imsSetUpInstance(instance, m_index->m_entries[segment->m_sample].m_value, &message,
                                    "CIMS::playRegularSegment():  Failed to set Sample instance priority!\n",
                                    "CIMS::playRegularSegment():  Failed to set channel gains!\n")) {
            return TRUE;
        }
        RimTrace(message);
        np3->stop(m_sampleHandle, NP3_TYPE_SAMPLE);
        m_sampleHandle = -1;
        return TRUE;
    }
    if (!np3->captureSample((u16)segment->m_sample, IMS_SOURCE, m_index->m_entries[segment->m_sample].m_value, 1,
                            0, 1, 0, 0, 1, 1, (u32)callbackAudioMan, IMS_SEGMENT_REGULAR, segment->m_sample,
                            (u32)&m_capture, (u32)&m_captureVoice)) {
        RimTrace("CIMS::playRegularSegment():  Failed to capture Sample!\n");
        return FALSE;
    }
    return TRUE;
}

// Plays a beginning on a new sample instance (as playRegularSegment does).
// PON_TEST: conv=thiscall args={0|1},{0x40100500|0x40100508} ret=int seeds=128 use=np3,index,inst
// PON_TEST: stub=0x000CB7B3:{0|1|1|1|1} poke=0x40100500:{0x48|0x10049}
PON_FUNC(0x000C9080) BOOL CIMS::playBeginning(s32 song, SIMSPiece* beginning) {
    CNP3* np3 = CNP3::getInstance();
    CNP3SampleInstance* instance = NULL;
    if (!np3->play((u16)beginning->m_sample, NP3_TYPE_SAMPLE, callbackNP3, IMS_SEGMENT_BEGINNING, beginning->m_sample,
                   &m_sampleHandle)) {
        RimTrace("CIMS::playBeginning():  Failed to play beginning %i!\n", beginning->m_sample);
        return FALSE;
    }
    const char* message;
    if (!np3->getSampleInstance(m_sampleHandle, &instance)) {
        message = "CIMS::playBeginning():  Failed to get new Sample instance!\n";
    } else if (imsSetUpInstance(instance, m_index->m_entries[beginning->m_sample].m_value, &message,
                                "CIMS::playBeginning():  Failed to set Sample instance priority!\n",
                                "CIMS::playBeginning():  Failed to set channel gains!\n")) {
        return TRUE;
    }
    RimTrace(message);
    np3->stop(m_sampleHandle, NP3_TYPE_SAMPLE);
    m_sampleHandle = -1;
    return TRUE;
}

// Captures an end (queued by callbackAudioMan).
// PON_TEST: conv=thiscall args={0|1},{0x40100600|0x40100608} ret=int use=np3,index stub=0x000CE7EF:{0|1}
// PON_TEST: poke=0x40100600:{0x60|0x10061}
PON_FUNC(0x000C91BE) BOOL CIMS::playEnd(s32 song, SIMSPiece* end) {
    if (!CNP3::getInstance()->captureSample((u16)end->m_sample, IMS_SOURCE, m_index->m_entries[end->m_sample].m_value,
                                            1, 0, 1, 0, 0, 1, 1, (u32)callbackAudioMan, IMS_SEGMENT_END,
                                            end->m_sample, (u32)&m_capture, (u32)&m_captureVoice)) {
        RimTrace("CIMS::playEnd():  Failed to capture Sample!\n");
        return FALSE;
    }
    return TRUE;
}

// Captures a transition (queued by callbackAudioMan).
// PON_TEST: conv=thiscall args={0|1},{0x40100400|0x40100408} ret=int use=np3,index stub=0x000CE7EF:{0|1}
// PON_TEST: poke=0x40100400:{0x78|0x10079}
PON_FUNC(0x000C9227) BOOL CIMS::playTransition(s32 song, SIMSPiece* transition) {
    if (!CNP3::getInstance()->captureSample((u16)transition->m_sample, IMS_SOURCE,
                                            m_index->m_entries[transition->m_sample].m_value, 1, 0, 1, 0, 0, 1, 1,
                                            (u32)callbackAudioMan, IMS_SEGMENT_TRANSITION, transition->m_sample,
                                            (u32)&m_capture, (u32)&m_captureVoice)) {
        RimTrace("CIMS::playTransition():  Failed to capture Sample!\n");
        return FALSE;
    }
    return TRUE;
}

// Starts the requested style's song: the same song goes on with its next
// segment (or its loop segment; nothing when it ends there), another starts
// at the start segment (clamped) or at 0, through its beginning when the
// segment has one.
// PON_TEST: conv=thiscall ret=int seeds=512 use=music poke=0x4F0002C8:{3|-1|5|3|9}
// PON_TEST: stub=0x000C7A40:{0|1|1|1|1|1} out=0x000C7A40:1:{-1|0|1|0|0}
// PON_TEST: poke=0x4F0002CC:{0|1|-1|0} poke=0x4F0002D4:{0|1|2|1} poke=0x4F0002D8:{-1|1|7|0|2|-2}
// PON_TEST: stub=0x000C8EED:{0|1|1} stub=0x000C9080:{0|1|1}
PON_FUNC(0x000C9291) BOOL CIMS::stateStopped() {
    s32 style = m_requestedStyle;
    if (style == -1)
        return TRUE;
    s32 songIndex = -1;
    if (!findSong(style, &songIndex))
        return FALSE;
    if (songIndex == -1) {
        RimTrace("CIMS::stateStopped():  No song available for style %i!\n", style);
        m_requestedStyle = -1;
        return FALSE;
    }
    m_requestedStyle = -1;
    SIMSSong* song = &m_data->m_songs[songIndex];
    if (m_currentSong == songIndex) {
        s32 next = m_segment + 1;
        if ((u32)next == song->m_numSegments) {
            if (song->m_loopSegment == -1)
                return TRUE;
            m_segment = 0;
        } else {
            m_segment = next;
        }
    } else if (m_startSegment == -1) {
        m_segment = 0;
    } else {
        u32 start = m_startSegment;
        u32 last = song->m_numSegments - 1;
        m_segment = start > last ? last : start;
    }
    SIMSSegment* segment = &song->m_segments[m_segment];
    if (m_segment == 0 || segment->m_beginning == -1) {
        if (!playRegularSegment(songIndex, segment, TRUE)) {
            RimTrace("CIMS::stateStopped():  Failed to start with Regular %i\n", m_segment);
            return FALSE;
        }
        m_segmentType = IMS_SEGMENT_REGULAR;
    } else {
        if (!playBeginning(songIndex, &song->m_beginnings[segment->m_beginning])) {
            RimTrace("CIMS::stateStopped():  Failed to start with Beginning %i\n", segment->m_beginning);
            return FALSE;
        }
        m_segmentType = IMS_SEGMENT_BEGINNING;
    }
    m_currentSong = songIndex;
    m_state = IMS_STATE_STARTING;
    m_volume = (f32)((x87)m_data->m_songs[songIndex].m_volume * 0.01f);
    m_style = m_data->m_songs[songIndex].m_style;
    onSegmentStarted();
    return TRUE;
}

// A regular segment started playing: a requested style is reached through
// the current segment's jump to it (and its transition); otherwise the song
// goes on (looping while the style's loop limit allows). An ending song plays
// the end of the segment that was current.
// PON_TEST: conv=thiscall ret=int seeds=1024 use=music poke=0x4F0002C4:{0|0|0|0|1}
// PON_TEST: poke=0x4F0002CC:0 poke=0x4F0002D4:{0|1|2|1|0|2} poke=0x4F0002C8:{5|-1|3|7|5|9}
// PON_TEST: stub=0x000C7A40:{1} out=0x000C7A40:1:{1|-1|1|1}
// PON_TEST: poke=0x4F0002F8:{0|2|5} poke=0x4F0003A8:{-1|2|3|0} poke=0x4F000300:{0|4}
// PON_TEST: stub=0x000C8EED:{0|1|1|1} stub=0x000C9227:{0|1|1} stub=0x000C91BE:{0|1|1}
PON_FUNC(0x000C940B) BOOL CIMS::statePlayingRegular() {
    SIMSSong* song = &m_data->m_songs[m_currentSong];
    SIMSSegment* segment = &song->m_segments[m_segment];
    const char* message;
    if (!m_ending) {
        if (song->m_style != m_requestedStyle && m_requestedStyle != -1 && segment->m_numJumps == 0) {
            RimTrace("CIMS::statePlayingRegular():  Jump to style %i requested, but no jumps defined for current "
                     "segment!  Jump cancelled!\n",
                     m_requestedStyle);
            m_requestedStyle = -1;
        }
        s32 style = m_requestedStyle;
        if (song->m_style != style && style != -1) {
            for (u32 i = 0; i < segment->m_numJumps; i++) {
                SIMSJump* jump = &segment->m_jumps[i];
                if (jump->m_style != style)
                    continue;
                s32 target = -1;
                findSong(style, &target);
                if (target == -1) {
                    RimTrace("CIMS::statePlayingRegular():  No song available for style %i -- jump cancelled!\n",
                             m_requestedStyle);
                    m_requestedStyle = -1;
                    break;
                }
                m_requestedStyle = -1;
                s32 previous = m_currentSong;
                m_currentSong = target;
                m_segment = jump->m_segment;
                m_loopCount[song->m_style] = 0;
                if (jump->m_transition != -1) {
                    if (!playTransition(previous, &song->m_transitions[jump->m_transition])) {
                        message = "CIMS::statePlayingRegular():  Failed to play transition!\n";
                        goto fail;
                    }
                    m_segmentType = IMS_SEGMENT_TRANSITION;
                } else {
                    if (!playRegularSegment(target, &m_data->m_songs[m_currentSong].m_segments[m_segment], FALSE)) {
                        message = "CIMS::statePlayingRegular():  Failed to play next regular segment!\n";
                        goto fail;
                    }
                    m_segmentType = IMS_SEGMENT_REGULAR;
                    onSegmentStarted();
                }
                break;
            }
        } else {
            m_volume = (f32)((x87)m_data->m_songs[m_currentSong].m_volume * 0.01f);
            m_requestedStyle = -1;
            m_style = m_data->m_songs[m_currentSong].m_style;
            s32 next = m_segment + 1;
            if ((u32)next == song->m_numSegments) {
                s32 loopStyle = song->m_style;
                if (song->m_loopSegment == -1 || !(m_loopCount[loopStyle] < m_maxLoops[loopStyle])) {
                    m_ending = TRUE;
                } else {
                    if (m_maxLoops[loopStyle] != 0xFFFFFFFF)
                        m_loopCount[loopStyle]++;
                    m_segment = song->m_loopSegment;
                }
            } else {
                m_segment = next;
            }
            if (!m_ending) {
                if (!playRegularSegment(m_currentSong, &song->m_segments[m_segment], FALSE)) {
                    message = "CIMS::statePlayingRegular():  Failed to play next regular segment!\n";
                    goto fail;
                }
                m_segmentType = IMS_SEGMENT_REGULAR;
            }
        }
    }
    if (m_ending == TRUE) {
        if (segment->m_end == -1) {
            m_segmentType = IMS_SEGMENT_NONE;
        } else {
            if (!playEnd(m_currentSong, &song->m_ends[segment->m_end])) {
                message = "CIMS::statePlayingRegular():  Failed to play end!\n";
                goto fail;
            }
            m_segmentType = IMS_SEGMENT_END;
        }
    }
    return TRUE;
fail:
    RimTrace(message);
    return FALSE;
}

// A beginning started playing: queue the regular segment.
// PON_TEST: conv=thiscall ret=int use=music poke=0x4F0002CC:{0|1} poke=0x4F0002D4:{0|1|2} stub=0x000C8EED:{0|1}
PON_FUNC(0x000C96BC) BOOL CIMS::statePlayingBeginning() {
    if (!playRegularSegment(m_currentSong, &m_data->m_songs[m_currentSong].m_segments[m_segment], FALSE)) {
        RimTrace("CIMS::statePlayingBeginning():  Failed to play regular segment!\n");
        return FALSE;
    }
    m_segmentType = IMS_SEGMENT_REGULAR;
    return TRUE;
}

// A transition started playing: queue the regular segment of the new song.
// PON_TEST: conv=thiscall ret=int use=music poke=0x4F0002CC:{0|1} poke=0x4F0002D4:{0|1|2} stub=0x000C8EED:{0|1}
PON_FUNC(0x000C9710) BOOL CIMS::statePlayingTransition() {
    if (!playRegularSegment(m_currentSong, &m_data->m_songs[m_currentSong].m_segments[m_segment], FALSE)) {
        RimTrace("CIMS::statePlayingTransition():  Failed to play regular segment!\n");
        return FALSE;
    }
    m_segmentType = IMS_SEGMENT_REGULAR;
    onSegmentStarted();
    return TRUE;
}

// Once the instance has nothing queued (and no capture is under way), the
// next piece is chosen by what plays now. A finished fade-out stops the music.
// PON_TEST: conv=thiscall ret=int seeds=256 use=np3 poke=0x4F0002E8:{1|0|-1|1|1|1|1}
// PON_TEST: stub=0x000C9EC4:{0|1|1|1|1|1|1|1} out=0x000C9EC4:1:{0x40500100} poke=0x4F0002A8:{-1|-1|-1|5}
// PON_TEST: stub=0x000D6BD5:{0|1|1|1|1|1} out=0x000D6BD5:0:{-1|-1|-1|3}
// PON_TEST: poke=0x4F0002D0:{-1|0|1|2|3|4|-2}
PON_FUNC(0x000C976B) BOOL CIMS::statePlaying() {
    if (m_fadeCounter == 0) {
        stop(0);
        return TRUE;
    }
    CNP3SampleInstance* instance = NULL;
    s32 queued = -1;
    if (!CNP3::getInstance()->getSampleInstance(m_sampleHandle, &instance)) {
        RimTrace("CIMS::statePlaying():  Faild to get Sample instance!\n");
        return FALSE;
    }
    if (m_capture != -1)
        return TRUE;
    if (!instance->getSampleQueued(&queued)) {
        RimTrace("CIMS::statePlaying():  Failed to get handle of queued Sample!\n");
        return FALSE;
    }
    if (queued != -1)
        return TRUE;
    switch (m_segmentType) {
    case IMS_SEGMENT_NONE:
        return TRUE;
    case IMS_SEGMENT_REGULAR:
        return statePlayingRegular();
    case IMS_SEGMENT_END:
        m_segmentType = IMS_SEGMENT_NONE;
        return TRUE;
    case IMS_SEGMENT_TRANSITION:
        return statePlayingTransition();
    case IMS_SEGMENT_BEGINNING:
        return statePlayingBeginning();
    default:
        RimTrace("CIMS::statePlaying():  Invalid current segment type %!\n", m_segmentType);
        return FALSE;
    }
}

// Runs the state machine until the state stays the same (a failure stops the
// music). The volume is updated first.
// PON_TEST: conv=thiscall args=float ret=int seeds=512 poke=0x4F000104:{0|1|1|1|1}
// PON_TEST: poke=0x4F0002C0:{0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|18|-1}
// PON_TEST: stub=0x000C8A88:{0|1} stub=0x000C7C4A:{0|1} stub=0x000C9291:{1|0} stub=0x000C976B:{0|1}
PON_FUNC(0x000C9840) BOOL CIMS::update(f32 dt) {
    BOOL result = FALSE;
    if (!m_isSetup)
        return FALSE;
    m_dt = dt;
    updateVolume();
    s32 state;
    do {
        state = m_state;
        switch (state) {
        case IMS_STATE_NONE:
            break;
        case IMS_STATE_READY:
            result = stateReady();
            break;
        case IMS_STATE_LOADING_VERSION:
            result = stateLoadingVersion();
            break;
        case IMS_STATE_LOADED_VERSION:
            result = stateLoadedVersion();
            break;
        case IMS_STATE_LOADING_INDEX_HEADER:
            result = stateLoadingIndexHeader();
            break;
        case IMS_STATE_LOADED_INDEX_HEADER:
            result = stateLoadedIndexHeader();
            break;
        case IMS_STATE_LOADING_INDEX_BODY:
            result = stateLoadingIndexBody();
            break;
        case IMS_STATE_LOADED_INDEX_BODY:
            result = stateLoadedIndexBody();
            break;
        case IMS_STATE_LOADED_INDEX:
            result = stateLoadedIndex();
            break;
        case IMS_STATE_LOADING_DATA_HEADER:
            result = stateLoadingDataHeader();
            break;
        case IMS_STATE_LOADED_DATA_HEADER:
            result = stateLoadedDataHeader();
            break;
        case IMS_STATE_LOADING_DATA:
            result = stateLoadingData();
            break;
        case IMS_STATE_LOADED_DATA:
            result = stateLoadedData();
            break;
        case IMS_STATE_FIXED_UP:
            m_state = IMS_STATE_LOADED;
            // fall through
        case IMS_STATE_STARTING:
            result = TRUE;
            break;
        case IMS_STATE_LOADED:
            result = stateLoaded();
            break;
        case IMS_STATE_STOPPED:
            result = stateStopped();
            break;
        case IMS_STATE_PLAYING:
            result = statePlaying();
            break;
        default:
            result = FALSE;
            RimTrace("CIMS::update():  Invalid state %i!\n", state);
            break;
        }
        if (!result) {
            stop(0);
            return FALSE;
        }
    } while (state != m_state);
    return result;
}

// ==== more header helpers (other classes' inline members kept in this file) =======================

// PON_TEST: conv=thiscall args=str:dsp\image|a23456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456|a2345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345 ret=int
PON_FUNC(0x000C9996) BOOL CAudioManConfig::setDspImageName(const char* name) {
    if (strlen(name) >= sizeof(m_dspImage))
        return FALSE;
    strcpy(m_dspImage, name);
    return TRUE;
}

// PON_TEST: conv=thiscall args=str:sound\wad|a23456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456|a2345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345 ret=int
PON_FUNC(0x000C99C2) BOOL CAudioManConfig::setSampleWadName(const char* name) {
    if (strlen(name) >= sizeof(m_sampleWad))
        return FALSE;
    strcpy(m_sampleWad, name);
    return TRUE;
}

// Sets or clears an instance's flag bit 1 (CNP3::setIsFastLoaded; one folded
// body for other classes' setters of that bit; name descriptive).
// PON_TEST: conv=thiscall args={0|1|2} ret=int poke=0x4F000104:{0|2|0xFFFFFFFF}
PON_FUNC(0x000C99F1) BOOL __thiscall NP3_SetFlag2_000C99F1(CNP3Instance* self, BOOL on) {
    if (on == TRUE)
        self->m_flags |= 2;
    else
        self->m_flags &= ~2u;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000160:{0|4|9|5}
PON_FUNC(0x000C9A07) BOOL CNP3SampleInstance::getIsFailed() {
    if (m_state == 4 || m_state == 9)
        return TRUE;
    return FALSE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F0001A0:{0|1|0xFFFF|0x7FFF|0x1FFFF}
PON_FUNC(0x000C9A1B) BOOL CNP3Preset::addRef() {
    if (m_refCount == 0xFFFF)
        return FALSE;
    m_refCount++;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F0001A0:{0|1|0xFFFF|0x10000}
PON_FUNC(0x000C9A36) BOOL CNP3Preset::release() {
    if (m_refCount == 0)
        return FALSE;
    m_refCount--;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000118:{6|5|6|7} poke=0x4F000104:{0|2|0xFFFFFFFD|3}
PON_FUNC(0x000C9A4F) BOOL CNP3Preset::getIsLoaded() {
    if (m_state == CNP3Preset::STATE_PLAYABLE && !(m_flags & CNP3Preset::FLAG_UNLOAD))
        return TRUE;
    return FALSE;
}

// The batch directory's name hash (lower case, '/' as '\\'): each character's
// contributions depend on three running parameters and on the position of the
// character's address (its low two bits shift it).
// PON_TEST: args=str:common\sound\np.wad|Sound/IMS/Music_3.WAD|x|ABCDEFGHIJKLMNOPQRSTUVWXYZ[@`/,int,int,int ret=int
PON_FUNC(0x000C9A65) u32 NP3Batch_HashString_000C9A65(const char* s, s32 a, s32 b, s32 c) {
    u32 hash = 0;
    for (; *s; s++) {
        char ch = *s;
        if (ch <= 'Z' && ch >= 'A')
            ch += 'a' - 'A';
        if (ch == '/')
            ch = '\\';
        s32 v = ch;
        hash += v * a;
        a += ((v >> 4) & 3) + b;
        b += (v & 0xF) + c;
        hash += v << (((u32)s & 3) << 3);
    }
    return hash;
}

// The hash of a file name (without a drive: the part after "X:\"), 0 without a
// directory.
// PON_TEST: args=str:d:\common\sound\np.wad|Sound/IMS/Music_3.WAD|x: ret=int
// PON_TEST: poke=0x0030B860:{0|0x40800000} execute=0x000C9A65,0x001FB120,0x001FA1D0
PON_FUNC(0x000C9ABF) u32 NP3Batch_Hash_000C9ABF(const char* name) {
    if (!g_np3BatchDirectory_0030B860)
        return 0;
    char buffer[0x200] = {0};
    const char* colon = strchr(name, ':');
    if (colon)
        name = colon + 2;
    strcpy(buffer, name);
    return NP3Batch_HashString_000C9A65(buffer, g_np3BatchDirectory_0030B860->m_hashA,
                                        g_np3BatchDirectory_0030B860->m_hashB,
                                        g_np3BatchDirectory_0030B860->m_hashC);
}

// Binary search of the batch directory (sorted by hash).
// The directory at 0x40800000: {0|1|5|8|-3} entries with the hashes 10, 20, ...
// PON_TEST: args={10|20|30|40|50|60|70|80|90|5|15|85|100} ret=ptr seeds=512 poke=0x0030B860:{0x40800000|0x40800000|0x40800000|0}
// PON_TEST: poke=0x40800000:{0|1|5|8|-3|2} poke=0x40800018:10 poke=0x40800028:20 poke=0x40800038:30
// PON_TEST: poke=0x40800048:40 poke=0x40800058:50 poke=0x40800068:60 poke=0x40800078:70 poke=0x40800088:80
PON_FUNC(0x000C9B2E) SNP3BatchEntry_000C9B2E* NP3Batch_Find_000C9B2E(u32 hash) {
    if (!g_np3BatchDirectory_0030B860)
        return NULL;
    s32 count = g_np3BatchDirectory_0030B860->m_count;
    s32 base = 0;
    s32 step = count;
    for (;;) {
        step = (step + 1) / 2;
        if (step == 0)
            break;
        s32 probe = step + base;
        if (probe < count) {
            SNP3BatchEntry_000C9B2E* entry = &g_np3BatchDirectory_0030B860->m_entries[probe];
            if (entry->m_hash == hash)
                return entry;
            if (entry->m_hash < hash) {
                base = probe;
                if (base > count)
                    return NULL;
            }
        }
        if (step == 1)
            break;
    }
    if (base < count) {
        SNP3BatchEntry_000C9B2E* entry = &g_np3BatchDirectory_0030B860->m_entries[base];
        if (entry->m_hash == hash)
            return entry;
    }
    return NULL;
}

// ---- CNP3's group helpers ----

// PON_TEST: conv=thiscall args={0|1|6},ptr ret=int poke=0x4F000104:{0|1|1} poke=0x4F00041C:{0x3F000000|0x7FA00000}
PON_FUNC(0x000C9B93) BOOL CNP3::getGroupGain(u32 group, f32* out) {
    if (!m_isSetup)
        return FALSE;
    *out = imsFld(m_groupGain[group]);
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3|6} ret=int poke=0x4F000104:{0|1|1}
PON_FUNC(0x000C9BB4) BOOL CNP3::muteGroup(u32 group) {
    if (!m_isSetup)
        return FALSE;
    m_groupMuteCount[group]++;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3|6},{0|1|2} ret=int poke=0x4F000104:{0|1|1} poke=0x4F000440:{0|1|7}
PON_FUNC(0x000C9BD1) BOOL CNP3::unmuteGroup(u32 group, BOOL all) {
    if (!m_isSetup)
        return FALSE;
    if (m_groupMuteCount[group]) {
        if (all == TRUE)
            m_groupMuteCount[group] = 0;
        else
            m_groupMuteCount[group]--;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3|6},ptr ret=int poke=0x4F000104:{0|1|1} poke=0x4F000440:{0|7}
PON_FUNC(0x000C9C01) BOOL CNP3::getIsGroupMuted(u32 group, BOOL* out) {
    if (!m_isSetup)
        return FALSE;
    *out = m_groupMuteCount[group] != 0;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3|6},ptr ret=int poke=0x4F000104:{0|1|1} poke=0x4F00045C:{0|7}
PON_FUNC(0x000C9C22) BOOL CNP3::getIsGroupPaused(u32 group, BOOL* out) {
    if (!m_isSetup)
        return FALSE;
    *out = m_groupPauseCount[group] != 0;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|2|3|9|0xA|0xD|0xE|0x15|0x16|0x17|0x1B|0x1C|0x1D|0x32|0x57|0x58|0x59|0x80000000},ptr
// PON_TEST: ret=int seeds=128 poke=0x4F000104:{0|1|1|1} stub=0x000C9C22:{0|1}
PON_FUNC(0x000C9C43) BOOL CNP3::getIsCategoryPaused(u32 category, BOOL* out) {
    if (!m_isSetup)
        return FALSE;
    return getIsGroupPaused(imsGlobalGroup(category), out);
}
