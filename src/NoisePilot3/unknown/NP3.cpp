// NP3.cpp - CNP3, NoisePilot3's sound engine object (see NP3.h), with the
// template instances and inline members the compiler emitted in this file:
// CAudioManVector's slots, CSingleton<CNP3> / <CAudioManFront> /
// <CNP3MiscMan> / <CNP3ResourceMan> members, NP3New / vector deleting
// destructors of the classes CNP3 creates, CTrain<CNP3Preset>,
// CTrain<CNP3PresetData>, CChain<unsigned short> and
// CChain<CNP3ResourceManRequest>.
//
// Bounds (no __FILE__ string): the .rdata of this unit starts with the
// CAudioManVector vftable (0x0028A95C, right after CIMS's last message
// 0x0028A934) and runs to the last "CNP3::capturePresetForPresetInstance()"
// message (0x0028E638); NP3Group.cpp's messages follow (0x0028E678). The code
// starts with header helpers: 0x000C9996-0x000C9BF1 (CAudioManConfig name
// setters, CNP3Preset helpers, the WAD batch hash, CNP3 group gain / mute) are
// most likely this unit's too (only CNP3 code and later files call most of
// them), but they lie before 0x000C9C00 and belong to the previous range; this
// file starts at 0x000C9C01. It ends with 0x000D1278 (NP3Group.cpp starts with
// CNP3IndexEntry at 0x000D1290).
#include "NoisePilot3/unknown/NP3.h"

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/ChainImpl.h"
#include "NoisePilot3/unknown/DiskManFront.h"
#include "NoisePilot3/unknown/NP3MiscMan.h"
#include "NoisePilot3/unknown/NP3MixMan.h"
#include "NoisePilot3/unknown/NP3Views.h"
#include "NoisePilot3/unknown/Sleeper.h"
#include "unknown/RimTrace.h"
#include "unknown/VectorMath.h"

template <> CChainLink<CNP3ResourceManRequest>::~CChainLink();
template <> void* CChainLink<CNP3ResourceManRequest>::vectorDeletingDestructor(u32 flags);

// MSVC inlined CChainLink::setData() into add() for unsigned short (as for
// CNP3PresetData); CNP3ResourceManRequest's operator= / operator== are virtual.
template <>
struct NP3ChainInlineSetData<u16> {
    enum { value = 1 };
};

extern "C" int sprintf(char* buffer, const char* format, ...);   // CRT 0x001FA2C8 (config/symbols.tsv)
extern "C" char* strcpy(char* dst, const char* src);             // CRT 0x001FA1D0 (config/symbols.d/DiskManFile.tsv)
extern "C" char* strrchr(const char* s, int c);                  // CRT 0x001FA320 (config/symbols.tsv)
extern "C" void* memset(void* dst, int value, unsigned int size);   // CRT 0x001F9DF0 (transparent)

// ---- other translation units -------------------------------------------------------------------
PON_REF(0x002EA6D8, &CSingleton<CNP3>::s_instance);
PON_REF(0x002EA6DC, &CSingleton<CNP3MixMan>::s_instance);
PON_REF(0x0030ACA0, &CSingleton<CNP3MiscMan>::s_instance);
PON_REF(0x0030ACA4, &CSingleton<CNP3ResourceMan>::s_instance);
PON_REF(0x0030ACA8, &CSingleton<CAudioManFront>::s_instance);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);
PON_REF(0x000E6242, &NP3_ClassNew_000E6242);
PON_REF(0x000E449A, &NP3_ClassDelete_000E449A);
PON_REF(0x00023ECD, &NP3_NameAllocation_00023ECD);

// CAudioManVector (audio manager files; constructor / destructor symbols in
// config/symbols.d/NP3.tsv).
PON_REF(0x000E3B72, &CAudioManVector::scale);

// CNP3Preset helpers emitted before this file's range (header inlines) and its
// out-of-line members (CNP3Preset's file).
PON_REF(0x000C9A1B, &CNP3Preset::addRef);
PON_REF(0x000C9A36, &CNP3Preset::release);
PON_REF(0x000C9A4F, &CNP3Preset::getIsLoaded);

// Globals of other files: the audio manager's origin vector (.data, its vptr
// set by a dynamic initializer) and the game's pause flag.
extern CAudioManVector g_np3Origin_002D551C;
PON_REF(0x002D551C, &g_np3Origin_002D551C);
extern u8 g_np3GamePaused_002EEC95;
PON_REF(0x002EEC95, &g_np3GamePaused_002EEC95);

// The link destructor below, by address (the array forms pass it).
extern "C" void CChainLink_ResourceManRequest_Dtor_000CAA7D();
PON_REF(0x000CAA7D, &CChainLink_ResourceManRequest_Dtor_000CAA7D);

// CIMS and the reverb manager (their files).
PON_REF(0x000C87EE, &CIMS::getInstance);
PON_REF(0x000C7F94, &CIMS::pause);
PON_REF(0x000C7FD3, &CIMS::resume);
PON_REF(0x000D8EA9, &CNP3ReverbMan::getInstance);
PON_REF(0x000D8BD5, &CNP3ReverbMan::setIsPaused);

// The batch ("WAD") file's table of contents (see DiskManFront.cpp) and the
// game's path conversion (cdecl).
struct SNP3BatchEntry_000C9B2E {
    u32 m_hash;     // 0x00
    u32 m_04;       // 0x04
    u32 m_08;       // 0x08
    u32 m_size;     // 0x0C
};
u32 NP3Batch_Hash_000C9ABF(const char* name);
PON_REF(0x000C9ABF, &NP3Batch_Hash_000C9ABF);
SNP3BatchEntry_000C9B2E* NP3Batch_Find_000C9B2E(u32 hash);
PON_REF(0x000C9B2E, &NP3Batch_Find_000C9B2E);
const char* NP3Batch_GetLocation_000F596D(SNP3BatchEntry_000C9B2E* entry, u32* offset, u32* size);
PON_REF(0x000F596D, &NP3Batch_GetLocation_000F596D);
const char* NP3_ConvertPath_00157013(const char* name);
PON_REF(0x00157013, &NP3_ConvertPath_00157013);

// The game's pointer block (a view): the game state word and the player actor,
// whose +0x178 object's byte +0x5D5 bit 0 CNP3 copies each frame.
struct NP3PlayerState {
    u8 m_000[0x5D5];
    u8 m_5D5;
};
struct NP3PlayerView {
    u8 m_000[0x178];
    NP3PlayerState* m_178;
};
struct NP3GamePointers {
    u8 m_000[0x144];
    NP3PlayerView* m_player;   // 0x144
    u8 m_148[0x6B0 - 0x148];
    s32 m_6B0;                 // 0x6B0 the game's state (2 and up: in game; hypothesis)
};
extern NP3GamePointers* g_np3GamePointers_002EEC54;
PON_REF(0x002EEC54, &g_np3GamePointers_002EEC54);

// Instance pointers of the reverb manager and the interactive music (their files).
extern CNP3ReverbMan* g_np3ReverbMan_0030ACC0;
PON_REF(0x0030ACC0, &g_np3ReverbMan_0030ACC0);
extern CIMS* g_np3IMS_0030AC38;
PON_REF(0x0030AC38, &g_np3IMS_0030AC38);

// The audio manager's static tables, released by CNP3::shutdown() (names descriptive).
void NP3_ShutdownTables_000E3AA2();
PON_REF(0x000E3AA2, &NP3_ShutdownTables_000E3AA2);
void NP3_ShutdownTables_000E3B12();
PON_REF(0x000E3B12, &NP3_ShutdownTables_000E3B12);

// The audio manager's scalar tables (semitones / decibels to scalars; names
// descriptive) and Heap.cpp's round-up helper.
BOOL NP3_SetupSemitoneTable_000E3A40();
PON_REF(0x000E3A40, &NP3_SetupSemitoneTable_000E3A40);
BOOL NP3_SetupDecibelTable_000E3AB4();
PON_REF(0x000E3AB4, &NP3_SetupDecibelTable_000E3AB4);
u32 AlignUpU32(u32 value, u32 align);
PON_REF(0x00170432, &AlignUpU32);

// The game's current viewport (its camera matrix at +0x238).
struct NP3Viewport {
    u8 m_000[0x238];
    Mat4 m_camera;   // 0x238
};
extern NP3Viewport* g_np3Viewport_002EEC5C;
PON_REF(0x002EEC5C, &g_np3Viewport_002EEC5C);

// The game: the current checkpoint (SX2Game.cpp) and the per-level mix table
// (a pointer to 4-byte records whose first byte is the level's mix program;
// set by other code, descriptive name).
s32 SX2Game_CheckpointNumber_000428FE();
PON_REF(0x000428FE, &SX2Game_CheckpointNumber_000428FE);
struct NP3LevelMix {
    u8 m_program;
    u8 m_01[3];
};
extern NP3LevelMix* g_np3LevelMix_0030ACB0;
PON_REF(0x0030ACB0, &g_np3LevelMix_0030ACB0);

// NP3Group.cpp's members (bound here too, so this file links on its own).
PON_REF(0x000D180F, &CNP3PresetData::clear);
PON_REF(0x000D18BD, &CNP3PresetData::operator=);

// Members of the classes in the next files of this range (NP3Group.cpp,
// NP3MiscMan.cpp, NP3MixMan.cpp), bound here too.
PON_REF(0x000D198A, &CNP3Group::shutdown);
PON_REF(0x000D1AC9, &CNP3Group::set);
PON_REF(0x000D26FF, &CNP3MiscMan::activateSoundMode);
PON_REF(0x000D2746, &CNP3MiscMan::deactivateSoundMode);
PON_REF(0x000D29F9, &CNP3MiscMan::setup);
PON_REF(0x000D2F39, &CNP3MixMan::startProgram);
PON_REF(0x000D2FB5, &CNP3MixMan::stopProgram);
PON_REF(0x000D3097, &CNP3MixMan::stopLevel);
PON_REF(0x000D33C4, &CNP3MixMan::setup);

// CNP3's helpers emitted before this file's range (header inlines).
PON_REF(0x000C9B93, &CNP3::getGroupGain);
PON_REF(0x000C9BB4, &CNP3::muteGroup);
PON_REF(0x000C9BD1, &CNP3::unmuteGroup);

// The preset, sequence, resource manager and audio manager files.
PON_REF(0x000D3F1D, &CNP3Preset::unload_D3F1D);
PON_REF(0x000D3E01, &CNP3Preset::update);
PON_REF(0x000D3FE7, &CNP3Preset::setup);
PON_REF(0x000D353E, &CNP3Preset::unloadData);
PON_REF(0x000D35D6, &CNP3Preset::loadAbort);
PON_REF(0x000D38F5, &CNP3Preset::load);
PON_REF(0x000C9A07, &CNP3SampleInstance::getIsFailed);
PON_REF(0x000E9BB0, &CAudioManFront::captureWave);
PON_REF(0x000E9BEB, &CAudioManFront::unloadAgedWaves);
PON_REF(0x000EA3C2, &CAudioManFront::update);
PON_REF(0x000D5AA1, &CNP3ResourceMan::release);
PON_REF(0x000D5B59, &CNP3ResourceMan::update);
PON_REF(0x000C7A25, &CIMS::destroy);
PON_REF(0x000C87C7, &CIMS::create);
PON_REF(0x000C9996, &CAudioManConfig::setDspImageName);
PON_REF(0x000C99C2, &CAudioManConfig::setSampleWadName);
PON_REF(0x000EA4B8, &CAudioManFront::setup);
PON_REF(0x000E9DE3, &CAudioManFront::getAreVoicesFree);
PON_REF(0x000E9F0F, &CAudioManFront::queuePlayState);
PON_REF(0x000E9DFE, &CAudioManFront::playPlayState);
PON_REF(0x000D5C4A, &CNP3ResourceMan::setup);
PON_REF(0x000D8D0F, &CNP3ReverbMan::setup);
PON_REF(0x000D4314, &CNP3PresetInstance::onPresetLoaded);
PON_REF(0x000D4325, &CNP3PresetInstance::onPresetFailed);
PON_REF(0x000D4346, &CNP3PresetInstance::onSample0);
PON_REF(0x000D4356, &CNP3PresetInstance::onSample1);
PON_REF(0x000D782D, &CNP3PresetInstance::onSample2);
PON_REF(0x000D47C0, &CNP3PresetInstance::onSample3);
PON_REF(0x000D4837, &CNP3PresetInstance::onSample7);
PON_REF(0x000D48AE, &CNP3PresetInstance::onSample8);
PON_REF(0x000D4375, &CNP3PresetInstance::onSample9);
PON_REF(0x000D782D, &CNP3SequenceInstance::onPreset);
PON_REF(0x000D7839, &CNP3SequenceInstance::onPreset2);
PON_REF(0x000D7A8E, &CNP3SequenceInstance::onPreset9);
PON_REF(0x000D70AD, &CNP3SampleInstance::onAudioMan0);
PON_REF(0x000D70EF, &CNP3SampleInstance::onAudioMan1);
PON_REF(0x000D68DD, &CNP3SampleInstance::onAudioMan2);
PON_REF(0x000D7131, &CNP3SampleInstance::onAudioMan3);
PON_REF(0x000D6909, &CNP3SampleInstance::onAudioMan4);
PON_REF(0x000D691D, &CNP3SampleInstance::onAudioMan5);
PON_REF(0x000D6931, &CNP3SampleInstance::onAudioMan6);
PON_REF(0x000D6945, &CNP3SampleInstance::onAudioMan7);
PON_REF(0x000D696F, &CNP3SampleInstance::onAudioMan8);
PON_REF(0x000D6983, &CNP3SampleInstance::onAudioMan9);
PON_REF(0x000C9840, &CIMS::update);
PON_REF(0x000D8594, &CNP3ReverbMan::destroy);
PON_REF(0x000D85AF, &CNP3ReverbMan::update);
PON_REF(0x0002BEFB, &CSingleton<CSleeper>::create);
PON_REF(0x002EB6A4, &CSingleton<CSleeper>::s_instance);
PON_REF(0x000F0405, &CSleeper::sleep);
PON_REF(0x000D762B, &CNP3Sequence::shutdown);
PON_REF(0x000D76EA, &CNP3Sequence::set);
PON_REF(0x000D5CE3, &CNP3ResourceMan::load);
PON_REF(0x000D591D, &CNP3ResourceMan::unload);
PON_REF(0x000D596C, &CNP3ResourceMan::setCallback);
PON_REF(0x000E9AE3, &CAudioManFront::setSourceFilename);
PON_REF(0x000E9BD0, &CAudioManFront::releaseWave);
PON_REF(0x000E9C36, &CAudioManFront::removeSampleCallback);
PON_REF(0x000E9DC8, &CAudioManFront::setListener);
PON_REF(0x000E9EBE, &CAudioManFront::releasePlayState);
PON_REF(0x000E9FF2, &CAudioManFront::setIsUsingHeadphones);
PON_REF(0x000C8342, &CIMS::stop);

// CNP3SampleInstance (its file).
PON_REF(0x000D6B46, &CNP3SampleInstance::enqueue);
PON_REF(0x000D6B8D, &CNP3SampleInstance::dequeue);

// Flag setters folded with other classes' (one body each): set or clear bit 1
// ("fast loaded") / bit 2 ("faster loaded") of an instance's flags (descriptive).
BOOL __thiscall NP3_SetFlag2_000C99F1(CNP3Instance* self, BOOL on);
PON_REF(0x000C99F1, &NP3_SetFlag2_000C99F1);
BOOL __thiscall NP3_SetFlag4_000E3EBC(CNP3Instance* self, BOOL on);
PON_REF(0x000E3EBC, &NP3_SetFlag4_000E3EBC);

// The file name buffer of figureFilename (.bss) and the language suffixes
// ("_EN", "_FR", "_JA", "_SP", "_GE", "_IT", "_KO", "_SI", "_MA", "_PO", "_DA"; .data).
extern char g_np3Filename_0030AC40[];
PON_REF(0x0030AC40, &g_np3Filename_0030AC40);
extern char g_np3LanguageSuffix_002D4EA4[NP3_LANGUAGE_GLOBAL][4];
PON_REF(0x002D4EA4, &g_np3LanguageSuffix_002D4EA4);

// The game's path conversion: two identical functions (one is a jump to the
// other) chosen by the debug settings' file source (2 = the second).
const char* File_FullPath_00156FFD(const char* name);
PON_REF(0x00156FFD, &File_FullPath_00156FFD);
const char* File_FullPathAlt_0015700E(const char* name);
PON_REF(0x0015700E, &File_FullPathAlt_0015700E);

struct NP3DebugSettings {
    u8 m_000[0x2E0];
    s32 m_fileSource;   // 0x2E0 2 = the second path conversion; 0 = no sound
};
extern NP3DebugSettings* g_np3DebugSettings_002EF594;
PON_REF(0x002EF594, &g_np3DebugSettings_002EF594);

// ---- test fixtures ---------------------------------------------------------------------------
// `this` (0x4F000100) is a CNP3; "np3": set up or not, with the real vftables of
// its chains (so their virtual methods are called at their real addresses):
// presets 0x4F000144, graveyard 0x4F000190, sample instances 0x4F0001E4,
// preset instances 0x4F0003B0, sequence instances 0x4F0003E4.
// PON_FIXTURE np3: poke=0x4F000104:{0|1|1|1} poke=0x4F000144:0x0028CF44 poke=0x4F000190:0x0028CF94
// PON_FIXTURE np3: poke=0x4F0001E4:0x0027EC04 poke=0x4F0003B0:0x0027EC44 poke=0x4F0003E4:0x0027EC84
// "instance": CHeap::s_heap is the object at `this` (execute "getinst" to get it back).
// PON_FIXTURE instance: poke=0x0030ACF4:{0|0x4F000100|0x4F000100|0x4F000100}
// PON_FIXTURE getinst: execute=0x000EED20,0x000EE4AE
// "sample" / "presetinst" / "seqinst": an instance at 0x40500100 with its real
// vftable (the stubbed chains return it).
// PON_FIXTURE sample: poke=0x40500100:0x00290C2C
// PON_FIXTURE presetinst: poke=0x40500100:0x0028F194
// PON_FIXTURE seqinst: poke=0x40500100:0x00291A0C

// The CNP3 chains' virtual methods are called through their vptrs, as MSVC did:
// the pointers keep clang from resolving them statically.
#define NP3_PRESETS() static_cast<CChain<CNP3Preset>*>(&m_presets)
#define NP3_GRAVEYARD() static_cast<CChain<CNP3PresetData>*>(&m_graveyard)
#define NP3_SAMPLE_INSTANCES() (&m_sampleInstances)
#define NP3_PRESET_INSTANCES() (&m_presetInstances)
#define NP3_SEQUENCE_INSTANCES() (&m_sequenceInstances)

// The smallest gain (also CNP3Instance's), 1e-4 (.rdata 0x00283BC8).
#define NP3_MIN_GAIN 0.0001f

// The global group (0..6) of a group category (CNP3GroupData::m_id); inlined
// wherever it is used.
static inline u32 np3GlobalGroup(u32 category) {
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

// ==== groups =====================================================================================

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
// PON_TEST: ret=int seeds=128 poke=0x4F000104:{0|1|1|1}
PON_FUNC(0x000C9C43) BOOL CNP3::getIsCategoryPaused(u32 category, BOOL* out) {
    if (!m_isSetup)
        return FALSE;
    return getIsGroupPaused(np3GlobalGroup(category), out);
}

// ==== CAudioManVector's inline slots ==============================================================

// Slot 2: the components are equal (NaN differs).
// PON_TEST: conv=thiscall args=ptr ret=int seeds=128 poke=0x4F000104:{0|0x3F800000|0x7FC00000}
// PON_TEST: poke=0x40000104:{0|0x3F800000|0x80000000} poke=0x4F000108:{0|1} poke=0x40000108:{0|1}
// PON_TEST: poke=0x4F00010C:{0|0x7FC00000} poke=0x4000010C:0
PON_FUNC(0x000C9CAA) BOOL CAudioManVector::operator==(const CAudioManVector& other) {
    return x == other.x && y == other.y && z == other.z;
}

// Slot 0: the compiler's scalar deleting destructor.
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x000C9CE5) void* CAudioManVector::scalarDeletingDestructor(u32 flags) {
    this->CAudioManVector::~CAudioManVector();
    if (flags & 1)
        CAudioManVector::operator delete(this);
    return this;
}

// ==== lookups ======================================================================================

// PON_TEST: conv=thiscall args={0|7|8|0x1F|0x20|0xFFFF|0x10007},ptr ret=int seeds=128 poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F000120:0x40300000 poke=0x40300000:{0x20|0x10000} poke=0x4F00013C:0x40310000
// PON_TEST: poke=0x40310000:{0|0x81|0xFFFFFFFF} poke=0x40310004:{0|0x80000000}
PON_FUNC(0x000C9D01) BOOL CNP3::getIsPresetLoaded(u16 id, BOOL* out) {
    *out = FALSE;
    if (!m_isSetup)
        return FALSE;
    u32 i = id;
    if (i >= m_presetIndex->m_count) {
        RimTrace("CNP3::getIsPresetLoaded():  Invalid Preset ID %u!\n", i);
        return FALSE;
    }
    *out = (m_presetLoaded[i >> 3] & (u8)(1 << ((s32)i % 8))) != 0;
    return TRUE;
}

// The name of one of the sound files: kind 1 = global-WAD versioned
// ("<name><GLOBAL or language suffix>_<global version>.<ext>"), kind 2 =
// language-WAD versioned, otherwise "<name>.<ext>"; through the game's path
// conversion.
// PON_TEST: conv=thiscall args=str:Sound\NS,str:WAD,{0|1|2|3},{0|3|10|11} ret=ptr seeds=128
// PON_TEST: poke=0x4F000474:{0|7} poke=0x4F000478:5 poke=0x4F000484:9 poke=0x4F0004A0:12
// PON_TEST: poke=0x002EF594:0x40700000 poke=0x407002E0:{0|2|1} stub=0x00156FFD:{0x40720000} stub=0x0015700E:{0x40730000}
PON_FUNC(0x000C9D63) const char* CNP3::figureFilename(const char* name, const char* ext, s32 kind, u32 language) {
    char* buffer = g_np3Filename_0030AC40;
    if (kind == 1) {
        if (language == NP3_LANGUAGE_GLOBAL)
            sprintf(buffer, "%s%s_%u.%s", name, "GLOBAL", m_globalWadVersion, ext);
        else
            sprintf(buffer, "%s%s_%u.%s", name, g_np3LanguageSuffix_002D4EA4[language], m_globalWadVersion, ext);
    } else if (kind == 2) {
        sprintf(buffer, "%s%s_%u.%s", name, g_np3LanguageSuffix_002D4EA4[language], m_languageWadVersion[language], ext);
    } else {
        sprintf(buffer, "%s.%s", name, ext);
    }
    if (g_np3DebugSettings_002EF594->m_fileSource == 2)
        return File_FullPathAlt_0015700E(buffer);
    return File_FullPath_00156FFD(buffer);
}

// PON_TEST: conv=thiscall args={0|3} ret=int use=np3 stub=0x00012B9D:{0|0x40500100}
PON_FUNC(0x000C9DE7) BOOL CNP3::releasePreset(s32 index) {
    if (!m_isSetup)
        return FALSE;
    CNP3Preset* preset = NP3_PRESETS()->getElement(index);
    if (!preset) {
        RimTrace("CNP3::releasePreset():  Failed to get target Preset!\n");
        return FALSE;
    }
    preset->release();
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|0x123|0x10123} ret=int use=np3 stub=0x00014536:{0|1|1}
// PON_TEST: out=0x00014536:1:{0|0x40500100} poke=0x40500108:{0|5} stub=0x000C9DE7:{0|1}
// PON_TEST: deref=0x00014536:0@0x0C:4
PON_FUNC(0x000C9E19) BOOL CNP3::releasePresetByID(u16 id) {
    CNP3Preset key;
    CNP3Preset* found = NULL;
    BOOL result;
    if (!m_isSetup) {
        result = FALSE;
    } else {
        u32 i = id;
        key.m_id = i;
        if (!NP3_PRESETS()->findData(&key, &found, 1, -1)) {
            RimTrace("CNP3::releasePresetByID():  Failed to search for Preset with ID %u!\n", i);
            result = FALSE;
        } else if (found) {
            result = releasePreset(found->m_index);
        } else {
            RimTrace("CNP3::releasePresetByID():  Failed to find Preset with ID %u!\n", i);
            result = TRUE;
        }
    }
    return result;
}

// PON_TEST: conv=thiscall args={0|3|-1},ptr ret=int use=np3 stub=0x00013A1E:{0|0x40500100}
PON_FUNC(0x000C9EC4) BOOL CNP3::getSampleInstance(s32 index, CNP3SampleInstance** out) {
    if (!m_isSetup)
        return FALSE;
    CNP3SampleInstance* instance = NP3_SAMPLE_INSTANCES()->getElement(index);
    if (!instance) {
        RimTrace("CNP3::getSampleInstance():  Failed to get target Sample instance!\n");
        return FALSE;
    }
    *out = instance;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3|-1},ptr ret=int use=np3 stub=0x00012B9D:{0|0x40500100}
PON_FUNC(0x000C9EF8) BOOL CNP3::getPreset(s32 index, CNP3Preset** out) {
    if (!m_isSetup)
        return FALSE;
    CNP3Preset* preset = NP3_PRESETS()->getElement(index);
    if (!preset) {
        RimTrace("CNP3::getPreset():  Failed to get target Preset (handle %u)!\n", index);
        return FALSE;
    }
    *out = preset;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3|-1},ptr ret=int use=np3 stub=0x00014165:{0|0x40500100}
PON_FUNC(0x000C9F2E) BOOL CNP3::getPresetInstance(s32 index, CNP3PresetInstance** out) {
    if (!m_isSetup)
        return FALSE;
    CNP3PresetInstance* instance = NP3_PRESET_INSTANCES()->getElement(index);
    if (!instance) {
        RimTrace("CNP3::getPresetInstance():  Failed to get target Preset instance!\n");
        return FALSE;
    }
    *out = instance;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|4|5|0x10001},ptr ret=int seeds=128 poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F00012C:{0|5|0x10002} poke=0x4F000130:0x40300000
// PON_TEST: poke=0x40300004:{0|1|3} poke=0x4030001E:{0|1} poke=0x40300086:{1|0}
PON_FUNC(0x000C9F62) BOOL CNP3::getSequence(u16 id, CNP3Sequence** out) {
    if (!m_isSetup)
        return FALSE;
    u32 i = id;
    if (i >= m_numSequences) {
        RimTrace("CNP3::getSequence():  Invalid ID %i!  (Likely not in Global WAD)\n", i);
        return FALSE;
    }
    CNP3Sequence* sequence = &m_sequences[i];
    if (!(sequence->m_flags & 1)) {
        RimTrace("CNP3::getSequence():  Sequence ID %u not set up!  It is likely not in the Global WAD!\n", i);
        return FALSE;
    }
    *out = sequence;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3|-1},ptr ret=int use=np3 stub=0x000148EC:{0|0x40500100}
PON_FUNC(0x000C9FAA) BOOL CNP3::getSequenceInstance(s32 index, CNP3SequenceInstance** out) {
    if (!m_isSetup)
        return FALSE;
    CNP3SequenceInstance* instance = NP3_SEQUENCE_INSTANCES()->getElement(index);
    if (!instance) {
        RimTrace("CNP3::getSequenceInstance():  Failed to get target Sequence instance!\n");
        return FALSE;
    }
    *out = instance;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|4|5|0x10001},ptr ret=int seeds=128 poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F000134:{0|5|0x10002} poke=0x4F000138:0x40300000
// PON_TEST: poke=0x40300004:{0|1|3} poke=0x40300026:{0|1} poke=0x403000AE:{1|0}
PON_FUNC(0x000C9FDE) BOOL CNP3::getGroup(u16 id, CNP3Group** out) {
    if (!m_isSetup)
        return FALSE;
    u32 i = id;
    if (i >= m_numGroups) {
        RimTrace("CNP3::getGroup():  Invalid ID %i!  (Likely not in Global WAD)\n", i);
        return FALSE;
    }
    CNP3Group* group = &m_groups[i];
    if (!(group->m_flags & 1)) {
        RimTrace("CNP3::getGroup():  Group ID %u not set up!  It is likely not in the Global WAD!\n", i);
        return FALSE;
    }
    *out = group;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|7|8|0x1F|0x10007},{0|1|2} ret=int seeds=128 poke=0x4F000104:{0|1|1}
// PON_TEST: poke=0x4F00013C:0x40310000 poke=0x40310000:{0|0x81|0xFF} poke=0x40310003:{0|0x80}
PON_FUNC(0x000CA026) BOOL CNP3::setIsPresetLoaded(u16 id, BOOL loaded) {
    if (!m_isSetup)
        return FALSE;
    u32 i = id;
    u8* byte = &m_presetLoaded[i >> 3];
    u8 bit = (u8)(1 << ((s32)i % 8));
    if (loaded == TRUE)
        *byte |= bit;
    else
        *byte &= ~bit;
    return TRUE;
}

// Takes a released preset's data back from the graveyard: copies the
// graveyard's record with the same id into *data and removes it there.
// PON_TEST: conv=thiscall args=0x40000100 ret=int use=np3
// PON_TEST: stub=0x0014B2B4:{0|1|1|1} out=0x0014B2B4:1:{-1|2|2} stub=0x00014878:{0x40100100}
// PON_TEST: stub=0x000D18BD:this out=0x000D18BD:ecx@0xC:{0|0x40200000}
PON_FUNC(0x000CA063) BOOL CNP3::digPresetData(CNP3PresetData* data) {
    s32 index = -1;
    if (!m_isSetup)
        return FALSE;
    CChain<CNP3PresetData>* graveyard = NP3_GRAVEYARD();
    if (!graveyard->findIndex(data, &index, 1, -1)) {
        RimTrace("CNP3::digPresetData():  Failed to search graveyard for target data!\n");
        return FALSE;
    }
    if (index == -1)
        return FALSE;
    CNP3PresetData* buried = (*graveyard)[index];
    data->clear();
    *data = *buried;
    if (data->m_layers == NULL) {
        data->clear();
        return FALSE;
    }
    buried->clear();
    graveyard->remove(index, NULL);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|2}
PON_FUNC(0x000CA0F5) BOOL CNP3::setPresetsLoadingFailed() {
    if (!m_isSetup)
        return FALSE;
    m_presetsLoadingFailed = TRUE;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|2}
PON_FUNC(0x000CA104) BOOL CNP3::setSampleInstancesPlayingFailed() {
    if (!m_isSetup)
        return FALSE;
    m_sampleInstancesPlayingFailed = TRUE;
    return TRUE;
}

// (No set-up test.)
// PON_TEST: conv=thiscall args={0|7|8|0x1F|0x10007},{0|1|2} ret=int seeds=128
// PON_TEST: poke=0x4F000140:0x40310000 poke=0x40310000:{0|0x81|0xFF} poke=0x40310003:{0|0x80}
PON_FUNC(0x000CA113) BOOL CNP3::setIsPresetListed(u16 id, BOOL listed) {
    u32 i = id;
    u8* byte = &m_presetListed[i >> 3];
    u8 bit = (u8)(1 << ((s32)i % 8));
    if (listed == TRUE)
        *byte |= bit;
    else
        *byte &= ~bit;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|7|8|0x1F|0x10007},ptr ret=int seeds=128
// PON_TEST: poke=0x4F000140:0x40310000 poke=0x40310000:{0|0x81|0xFFFFFFFF} poke=0x40310000:{0|0x80000000}
PON_FUNC(0x000CA146) BOOL CNP3::getIsPresetListed(u16 id, BOOL* out) {
    u32 i = id;
    *out = FALSE;
    *out = (m_presetListed[i >> 3] & (u8)(1 << ((s32)i % 8))) != 0;
    return TRUE;
}

// ==== instances ==================================================================================
// add*Instance append a blank instance to the chain, set it up and play / load
// it; on failure the new instance is shut down and the element at *outIndex
// (the caller's value, not the new index: an original slip) is removed.

// PON_FIXTURE add: poke=0x4F0001E4:0x0027EC04 poke=0x4F0003B0:0x0027EC44 poke=0x4F0003E4:0x0027EC84
// PON_FIXTURE add: out=0x000F18C8:1:{0|2|7} stub=0x000F18C8:{0|1|1|1|1} poke=0x40400100:{3|5}

// PON_TEST: conv=thiscall args={0x123|0x10123},ptr,int,int,0x40400100 ret=int seeds=128 use=add use=sample
// PON_TEST: stub=0x00013A1E:{0x40500100} stub=0x000D67AE:{0|1|1} stub=0x000D6868:{0|1}
PON_FUNC(0x000CA186) BOOL CNP3::addSampleInstance(u16 soundId, NP3InstanceCallback callback, u32 user1, u32 user2, s32* outIndex) {
    CNP3SampleInstance blank;
    s32 index = -1;
    CChain<CNP3SampleInstance>* instances = NP3_SAMPLE_INSTANCES();
    if (!instances->append(&blank, &index)) {
        RimTrace("CNP3::addSampleInstance():  Failed to add Sample instance to list!\n");
        return FALSE;
    }
    CNP3SampleInstance* instance = instances->getElement(index);
    if (!instance->setup(index, soundId, callback, user1, user2)) {
        RimTrace("CNP3::addSampleInstance():  Failed to setup new Sample instance!\n");
    } else if (!instance->play()) {
        RimTrace("CNP3::addSampleInstance():  Failed to play new Sample instance!\n");
    } else {
        *outIndex = index;
        return TRUE;
    }
    instance->shutdown();
    instances->remove(*outIndex, NULL);
    return FALSE;
}

// PON_TEST: conv=thiscall args={0|3} ret=int use=np3 use=sample stub=0x00013A1E:{0x40500100} stub=0x000E2A50:{0|1}
PON_FUNC(0x000CA263) BOOL CNP3::stopSampleInstance(s32 index) {
    if (!NP3_SAMPLE_INSTANCES()->getElement(index)->stop()) {
        RimTrace("CNP3::stopSampleInstance():  Failed to stop target Sample instance!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3} ret=int use=np3 use=sample stub=0x00013A1E:{0x40500100} stub=0x000D6C1C:{0|1}
PON_FUNC(0x000CA292) BOOL CNP3::pauseSampleInstance(s32 index) {
    if (!NP3_SAMPLE_INSTANCES()->getElement(index)->pause()) {
        RimTrace("CNP3::pauseSampleInstance():  Failed to pause target Sample instance!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3},{0|1} ret=int use=np3 use=sample stub=0x00013A1E:{0x40500100} stub=0x000D6C6F:{0|1}
PON_FUNC(0x000CA2C1) BOOL CNP3::resumeSampleInstance(s32 index, BOOL all) {
    if (!NP3_SAMPLE_INSTANCES()->getElement(index)->resume(all)) {
        RimTrace("CNP3::resumeSampleInstance():  Failed to resume target Sample instance!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0x123|0x10123},ptr,int,int,0x40400100 ret=int seeds=128 use=add use=presetinst
// PON_TEST: stub=0x00014165:{0x40500100} stub=0x000D444D:{0|1|1} stub=0x000D42F3:{0|1}
PON_FUNC(0x000CA2F4) BOOL CNP3::addPresetInstance(u16 soundId, NP3InstanceCallback callback, u32 user1, u32 user2, s32* outIndex) {
    CNP3PresetInstance blank;
    s32 index = -1;
    CChain<CNP3PresetInstance>* instances = NP3_PRESET_INSTANCES();
    if (!instances->append(&blank, &index)) {
        RimTrace("CNP3::addPresetInstance():  Failed to add Preset instance to list!\n");
        return FALSE;
    }
    CNP3PresetInstance* instance = instances->getElement(index);
    if (!instance->setup(index, soundId, callback, user1, user2)) {
        RimTrace("CNP3::addPresetInstance():  Failed to setup new Preset instance!\n");
    } else if (!instance->load()) {
        RimTrace("CNP3::addPresetInstance():  Failed to load new Preset instance!\n");
    } else {
        *outIndex = index;
        return TRUE;
    }
    instance->shutdown();
    instances->remove(*outIndex, NULL);
    return FALSE;
}

// PON_TEST: conv=thiscall args={0|3} ret=int use=np3 use=presetinst stub=0x00014165:{0x40500100} stub=0x000E2A50:{0|1}
PON_FUNC(0x000CA3D1) BOOL CNP3::stopPresetInstance(s32 index) {
    if (!NP3_PRESET_INSTANCES()->getElement(index)->stop()) {
        RimTrace("CNP3::stopPresetInstance():  Failed to stop target Preset instance!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3} ret=int use=np3 use=presetinst stub=0x00014165:{0x40500100} stub=0x000D46B5:{0|1}
PON_FUNC(0x000CA400) BOOL CNP3::pausePresetInstance(s32 index) {
    if (!NP3_PRESET_INSTANCES()->getElement(index)->pause()) {
        RimTrace("CNP3::pausePresetInstance():  Failed to pause target Preset instance!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3},{0|1} ret=int use=np3 use=presetinst stub=0x00014165:{0x40500100} stub=0x000D4731:{0|1}
PON_FUNC(0x000CA42F) BOOL CNP3::resumePresetInstance(s32 index, BOOL all) {
    if (!NP3_PRESET_INSTANCES()->getElement(index)->resume(all)) {
        RimTrace("CNP3::resumePresetInstance():  Failed to resume target Preset instance!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3} ret=int use=np3 use=presetinst stub=0x00014165:{0x40500100} stub=0x00014197:{0|1}
PON_FUNC(0x000CA462) BOOL CNP3::removePresetInstance(s32 index) {
    CChain<CNP3PresetInstance>* instances = NP3_PRESET_INSTANCES();
    instances->getElement(index)->shutdown();
    if (!instances->remove(index, NULL)) {
        RimTrace("CNP3::removePresetInstance():  Failed to remove target Preset instance!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0x123|0x10123},ptr,int,int,0x40400100 ret=int seeds=128 use=add use=seqinst
// PON_TEST: stub=0x000148EC:{0x40500100} stub=0x000D78AD:{0|1|1} stub=0x000D780C:{0|1}
PON_FUNC(0x000CA4A2) BOOL CNP3::addSequenceInstance(u16 soundId, NP3InstanceCallback callback, u32 user1, u32 user2, s32* outIndex) {
    CNP3SequenceInstance blank;
    s32 index = -1;
    CChain<CNP3SequenceInstance>* instances = NP3_SEQUENCE_INSTANCES();
    if (!instances->append(&blank, &index)) {
        RimTrace("CNP3::addSequenceInstance():  Failed to add Sequence instance to list!\n");
        return FALSE;
    }
    CNP3SequenceInstance* instance = instances->getElement(index);
    if (!instance->setup(index, soundId, callback, user1, user2)) {
        RimTrace("CNP3::addSequenceInstance():  Failed to setup new Sequence instance!\n");
    } else if (!instance->load()) {
        RimTrace("CNP3::addSequenceInstance():  Failed to load new Sequence instance!\n");
    } else {
        *outIndex = index;
        return TRUE;
    }
    instance->shutdown();
    instances->remove(*outIndex, NULL);
    return FALSE;
}

// PON_TEST: conv=thiscall args={0|3} ret=int use=np3 use=seqinst stub=0x000148EC:{0x40500100} stub=0x000E2A50:{0|1}
PON_FUNC(0x000CA57F) BOOL CNP3::stopSequenceInstance(s32 index) {
    if (!NP3_SEQUENCE_INSTANCES()->getElement(index)->stop()) {
        RimTrace("CNP3::stopSequenceInstance():  Failed to stop target Sequence instance!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3} ret=int use=np3 use=seqinst stub=0x000148EC:{0x40500100} stub=0x000D7984:{0|1}
PON_FUNC(0x000CA5AE) BOOL CNP3::pauseSequenceInstance(s32 index) {
    if (!NP3_SEQUENCE_INSTANCES()->getElement(index)->pause()) {
        RimTrace("CNP3::pauseSequenceInstance():  Failed to pause target Sequence instance!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3},{0|1} ret=int use=np3 use=seqinst stub=0x000148EC:{0x40500100} stub=0x000D7A05:{0|1}
PON_FUNC(0x000CA5DD) BOOL CNP3::resumeSequenceInstance(s32 index, BOOL all) {
    if (!NP3_SEQUENCE_INSTANCES()->getElement(index)->resume(all)) {
        RimTrace("CNP3::resumeSequenceInstance():  Failed to resume target Sequence instance!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3} ret=int use=np3 use=seqinst stub=0x000148EC:{0x40500100} stub=0x00014921:{0|1}
PON_FUNC(0x000CA610) BOOL CNP3::removeSequenceInstance(s32 index) {
    CChain<CNP3SequenceInstance>* instances = NP3_SEQUENCE_INSTANCES();
    instances->getElement(index)->shutdown();
    if (!instances->remove(index, NULL)) {
        RimTrace("CNP3::removeSequenceInstance():  Failed to remove target Sequence instance!\n");
        return FALSE;
    }
    return TRUE;
}

// ==== CSingleton<CNP3> ============================================================================

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000CA650) CSingleton<CNP3>::CSingleton() {}

// 0x000CA662: inline, so that ~CNP3 inlines it as MSVC did; its out-of-line copy
// is validated as a generated function (config/generated_functions.d/NP3.tsv).
// The empty statement keeps clang from skipping the vptr store MSVC makes.
template <> inline __attribute__((used)) CSingleton<CNP3>::~CSingleton() {
    ;
}

// The out-of-line copy, called by address as the scalar deleting destructor does.
void __thiscall CSingleton_NP3_Dtor_000CA662(void* self);
PON_REF(0x000CA662, &CSingleton_NP3_Dtor_000CA662);

// ==== CChain helpers folded across instances (kept copies in this file) ===========================

// getLast(): the index of the last used link (-1 when none); one body for every
// CChain instance (Heap.cpp, DiskManBack.cpp, ... map it).
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1} poke=0x4F000124:0x4F000100
// PON_TEST: poke=0x4F000114:{0|0x40000100} poke=0x40000100:{0|7}
template <> PON_FUNC(0x000CA66D) s32 CChain<CNP3PresetData>::getLast() const {
    if (m_isSetup && m_root->m_tail)
        return m_root->m_tail->m_index;
    return -1;
}

// ==== NP3New / vector deleting destructors of the classes CNP3 creates ===========================

// The constructors / destructors the array forms pass by address.
extern "C" void CNP3Sequence_Ctor_000D75CB();
PON_REF(0x000D75CB, &CNP3Sequence_Ctor_000D75CB);
extern "C" void CNP3Sequence_Dtor_000D7676();
PON_REF(0x000D7676, &CNP3Sequence_Dtor_000D7676);
extern "C" void CNP3Group_Ctor_000D191D();
PON_REF(0x000D191D, &CNP3Group_Ctor_000D191D);
extern "C" void CNP3Group_Dtor_000D1A3E();
PON_REF(0x000D1A3E, &CNP3Group_Dtor_000D1A3E);
extern "C" void CAudioManFront_Ctor_000E9A06();
PON_REF(0x000E9A06, &CAudioManFront_Ctor_000E9A06);
extern "C" void CAudioManFront_Dtor_000EA45F();
PON_REF(0x000EA45F, &CAudioManFront_Dtor_000EA45F);
extern "C" void CNP3MiscMan_Ctor_000D22C3();
PON_REF(0x000D22C3, &CNP3MiscMan_Ctor_000D22C3);
extern "C" void CNP3MiscMan_Dtor_000D28D1();
PON_REF(0x000D28D1, &CNP3MiscMan_Dtor_000D28D1);
extern "C" void CNP3ResourceMan_Ctor_000D5BD5();
PON_REF(0x000D5BD5, &CNP3ResourceMan_Ctor_000D5BD5);
extern "C" void CNP3ResourceMan_Dtor_000D5BF7();
PON_REF(0x000D5BF7, &CNP3ResourceMan_Dtor_000D5BF7);

// `delete[]` (flags & 2) or `delete` (flags & 1 frees) of an object of a class
// with a virtual destructor, as MSVC 7.1 compiled the vector deleting destructor.
template <class T>
static inline __attribute__((always_inline)) void* np3VectorDeletingDestructor(T* self, u32 flags, void* dtor) {
    if (flags & 2) {
        u32* cookie = (u32*)self - 1;
        eh_vector_destructor_iterator_001F92F8(self, sizeof(T), *cookie, dtor);
        if (flags & 1)
            T::operator delete[](cookie);
        return cookie;
    }
    self->T::~T();
    if (flags & 1)
        T::operator delete(self);
    return self;
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x000CA684) void NP3New<CNP3Sequence>(CNP3Sequence*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CNP3Sequence_Ctor_000D75CB, (void*)&CNP3Sequence_Dtor_000D7676);
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x000CA723) void NP3New<CNP3Group>(CNP3Group*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CNP3Group_Ctor_000D191D, (void*)&CNP3Group_Dtor_000D1A3E);
}

// Slot 0 of the CSingleton<CNP3> vftable (compiler-generated).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
template <> PON_FUNC(0x000CA7C2) void* CSingleton<CNP3>::scalarDeletingDestructor(u32 flags) {
    CSingleton_NP3_Dtor_000CA662(this);
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}

// Slot 0 of the CNP3Sequence vftable.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
PON_FUNC(0x000CA7DE) void* CNP3Sequence::vectorDeletingDestructor(u32 flags) {
    return np3VectorDeletingDestructor(this, flags, (void*)&CNP3Sequence_Dtor_000D7676);
}

// Slot 0 of the CNP3Group vftable.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
PON_FUNC(0x000CA829) void* CNP3Group::vectorDeletingDestructor(u32 flags) {
    return np3VectorDeletingDestructor(this, flags, (void*)&CNP3Group_Dtor_000D1A3E);
}

// isEmpty(): one body for every CChain instance.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1} poke=0x4F000124:0x4F000100 poke=0x4F00010C:{0|3}
template <> PON_FUNC(0x000CA874) BOOL CChain<CNP3PresetData>::isEmpty() const {
    return getCount() == 0;
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x000CA88E) void NP3New<CAudioManFront>(CAudioManFront*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CAudioManFront_Ctor_000E9A06, (void*)&CAudioManFront_Dtor_000EA45F);
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x000CA93C) void NP3New<CNP3MiscMan>(CNP3MiscMan*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CNP3MiscMan_Ctor_000D22C3, (void*)&CNP3MiscMan_Dtor_000D28D1);
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x000CA9DE) void NP3New<CNP3ResourceMan>(CNP3ResourceMan*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CNP3ResourceMan_Ctor_000D5BD5, (void*)&CNP3ResourceMan_Dtor_000D5BF7);
}

// ~CChainLink<CNP3ResourceManRequest>: the payload's destructor (`add ecx, 0xC;
// jmp ~CNP3ResourceManRequest`); called out of line and passed to the eh vector
// iterators.
// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x000CAA7D) CChainLink<CNP3ResourceManRequest>::~CChainLink() {
    // m_data's destructor
}

// Slot 0 of the CAudioManFront vftable.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
PON_FUNC(0x000CAA85) void* CAudioManFront::vectorDeletingDestructor(u32 flags) {
    return np3VectorDeletingDestructor(this, flags, (void*)&CAudioManFront_Dtor_000EA45F);
}

// Slot 0 of the CNP3MiscMan vftable.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
PON_FUNC(0x000CAAD3) void* CNP3MiscMan::vectorDeletingDestructor(u32 flags) {
    return np3VectorDeletingDestructor(this, flags, (void*)&CNP3MiscMan_Dtor_000D28D1);
}

// Slot 0 of the CNP3ResourceMan vftable.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
PON_FUNC(0x000CAB1E) void* CNP3ResourceMan::vectorDeletingDestructor(u32 flags) {
    return np3VectorDeletingDestructor(this, flags, (void*)&CNP3ResourceMan_Dtor_000D5BF7);
}

// ==== key comparators of the preset trains (setup passes them) ===================================

// PON_TEST: args=ptr,ptr ret=int seeds=128 poke=0x40000100:{0|1|0x8000|0xFFFF|0x10001} poke=0x40100100:{0|1|0x8000|0xFFFF}
PON_FUNC(0x000CAB69) BOOL NP3_ComparePresetDataLess(const CNP3PresetData* a, const CNP3PresetData* b) {
    return a->m_id < b->m_id;
}

// PON_TEST: args=ptr,ptr ret=int seeds=128 poke=0x40000100:{0|1|0x8000|0xFFFF|0x10001} poke=0x40100100:{0|1|0x8000|0xFFFF}
PON_FUNC(0x000CAB7C) BOOL NP3_ComparePresetDataGreater(const CNP3PresetData* a, const CNP3PresetData* b) {
    return b->m_id < a->m_id;
}

// (The preset's key is the low halfword of m_id.)
// PON_TEST: args=ptr,ptr ret=int seeds=128 poke=0x4000010C:{0|1|0x8000|0xFFFF|0x10001} poke=0x4010010C:{0|1|0x8000|0xFFFF|0x20000}
PON_FUNC(0x000CAB8F) BOOL NP3_ComparePresetLess(const CNP3Preset* a, const CNP3Preset* b) {
    return (u16)a->m_id < (u16)b->m_id;
}

// PON_TEST: args=ptr,ptr ret=int seeds=128 poke=0x4000010C:{0|1|0x8000|0xFFFF|0x10001} poke=0x4010010C:{0|1|0x8000|0xFFFF|0x20000}
PON_FUNC(0x000CABA4) BOOL NP3_ComparePresetGreater(const CNP3Preset* a, const CNP3Preset* b) {
    return (u16)b->m_id < (u16)a->m_id;
}

// ==== the game's interface ========================================================================

// Clamped to [the minimum gain (0x00283BC8), 1].
// PON_TEST: conv=thiscall args={0|3|6},float ret=int seeds=128 poke=0x4F000104:{0|1|1|1}
// PON_TEST: args={0|6},{0|0x3F800000|0x3F800001|0xBF800000|0x3A83126F|0x7FC00000|0x3F000000}
PON_FUNC(0x000CABB9) BOOL CNP3::setGroupGain(u32 group, f32 gain) {
    if (!m_isSetup)
        return FALSE;
    f32 g = gain;
    if (NP3_MIN_GAIN > g)
        g = NP3_MIN_GAIN;
    else if (g > 1.0f)
        g = 1.0f;
    m_groupGain[group] = g;
    return TRUE;
}

// An invalid type is reported and counts as success.
// PON_TEST: conv=thiscall args={-1|0|5},{0|1|2|3} ret=int seeds=128 poke=0x4F000104:{0|1|1|1}
// PON_TEST: stub=0x000CA263:{0|1} stub=0x000CA3D1:{0|1} stub=0x000CA57F:{0|1}
PON_FUNC(0x000CABF9) BOOL CNP3::stop(s32 handle, s32 type) {
    if (!m_isSetup)
        return FALSE;
    if (handle == -1)
        return TRUE;
    if (type == NP3_TYPE_SAMPLE) {
        if (!stopSampleInstance(handle)) {
            RimTrace("CNP3::stop():  Failed to stop target Sample instance!\n");
            return FALSE;
        }
    } else if (type == NP3_TYPE_PRESET) {
        if (!stopPresetInstance(handle)) {
            RimTrace("CNP3::stop():  Failed to stop target Preset instance!\n");
            return FALSE;
        }
    } else if (type == NP3_TYPE_SEQUENCE) {
        if (!stopSequenceInstance(handle)) {
            RimTrace("CNP3::stop():  Failed to stop target Sequence instance!\n");
            return FALSE;
        }
    } else {
        RimTrace("CNP3::stop():  Invalid sound type %i!\n", type);
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|5},int ret=int poke=0x4F000104:{0|1|1|1}
// PON_TEST: stub=0x000C9EC4:{0|1|1} out=0x000C9EC4:1:0x40500100 stub=0x000D6B46:{0|1}
PON_FUNC(0x000CAC68) BOOL CNP3::enqueueSample(s32 handle, u32 sample) {
    CNP3SampleInstance* instance = NULL;
    if (!m_isSetup)
        return FALSE;
    if (!getSampleInstance(handle, &instance)) {
        RimTrace("CNP3::enqueueSample():  Failed to get Sample instance!\n");
        return FALSE;
    }
    if (!instance->enqueue(sample)) {
        RimTrace("CNP3::enqueueSample():  Failed to enqueue!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|5} ret=int poke=0x4F000104:{0|1|1|1}
// PON_TEST: stub=0x000C9EC4:{0|1|1} out=0x000C9EC4:1:0x40500100 stub=0x000D6B8D:{0|1}
PON_FUNC(0x000CACB2) BOOL CNP3::dequeueSample(s32 handle) {
    CNP3SampleInstance* instance = NULL;
    if (!m_isSetup)
        return FALSE;
    if (!getSampleInstance(handle, &instance)) {
        RimTrace("CNP3::dequeueSample():  Failed to get Sample instance!\n");
        return FALSE;
    }
    if (!instance->dequeue()) {
        RimTrace("CNP3::dequeueSample():  Failed to dequeue!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={-1|0|5},{0|1|2|3} ret=int seeds=128 poke=0x4F000104:{0|1|1|1}
// PON_TEST: stub=0x000CA292:{0|1} stub=0x000CA400:{0|1} stub=0x000CA5AE:{0|1}
PON_FUNC(0x000CACF9) BOOL CNP3::pause(s32 handle, s32 type) {
    if (!m_isSetup)
        return FALSE;
    if (handle == -1)
        return TRUE;
    if (type == NP3_TYPE_SAMPLE) {
        if (!pauseSampleInstance(handle)) {
            RimTrace("CNP3::pause():  Failed to pause target Sample instance!\n");
            return FALSE;
        }
    } else if (type == NP3_TYPE_PRESET) {
        if (!pausePresetInstance(handle)) {
            RimTrace("CNP3::pause():  Failed to pause target Preset instance!\n");
            return FALSE;
        }
    } else if (type == NP3_TYPE_SEQUENCE) {
        if (!pauseSequenceInstance(handle)) {
            RimTrace("CNP3::pause():  Failed to pause target Sequence instance!\n");
            return FALSE;
        }
    } else {
        RimTrace("CNP3::pause():  Invalid sound type %i!\n", type);
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={-1|0|5},{0|1|2|3},{0|1} ret=int seeds=128 poke=0x4F000104:{0|1|1|1}
// PON_TEST: stub=0x000CA2C1:{0|1} stub=0x000CA42F:{0|1} stub=0x000CA5DD:{0|1}
PON_FUNC(0x000CAD68) BOOL CNP3::resume(s32 handle, s32 type, BOOL all) {
    if (!m_isSetup)
        return FALSE;
    if (handle == -1)
        return TRUE;
    if (type == NP3_TYPE_SAMPLE) {
        if (!resumeSampleInstance(handle, all)) {
            RimTrace("CNP3::resume():  Failed to resume target Sample instance!\n");
            return FALSE;
        }
    } else if (type == NP3_TYPE_PRESET) {
        if (!resumePresetInstance(handle, all)) {
            RimTrace("CNP3::resume():  Failed to resume target Preset instance!\n");
            return FALSE;
        }
    } else if (type == NP3_TYPE_SEQUENCE) {
        if (!resumeSequenceInstance(handle, all)) {
            RimTrace("CNP3::resume():  Failed to resume target Sequence instance!\n");
            return FALSE;
        }
    } else {
        RimTrace("CNP3::resume():  Invalid sound type %i!\n", type);
    }
    return TRUE;
}

// "get" fixture: the instance getters succeed or fail and hand out an instance
// at 0x40500100 (its vftable chosen by the "sample" / "presetinst" / "seqinst" fixtures).
// PON_FIXTURE get: stub=0x000C9EC4:{0|1|1} out=0x000C9EC4:1:0x40500100 stub=0x000C9F2E:{0|1|1}
// PON_FIXTURE get: out=0x000C9F2E:1:0x40500100 stub=0x000C9FAA:{0|1|1} out=0x000C9FAA:1:0x40500100
// PON_FIXTURE get: poke=0x4F000104:{0|1|1|1|1}

// PON_TEST: conv=thiscall args={-1|0|5},{0|1|2|3},{0x3F000000|0x7FC00000} ret=int seeds=256 use=get
// PON_TEST: poke=0x40500100:{0x00290C2C|0x0028F194|0x00291A0C}
// PON_TEST: stub=0x000D6D4A:{0|1} stub=0x000D1FEB:{0|1}
PON_FUNC(0x000CADE2) BOOL CNP3::setGain(s32 handle, s32 type, f32 gain) {
    if (!m_isSetup)
        return FALSE;
    if (handle == -1)
        return TRUE;
    BOOL ok;
    if (type == NP3_TYPE_SAMPLE) {
        CNP3SampleInstance* instance = NULL;
        if (!getSampleInstance(handle, &instance)) {
            RimTrace("CNP3::setGain():  Failed to get target Sample instance!\n");
            return FALSE;
        }
        ok = instance->setSampleGain(gain, FALSE);
    } else if (type == NP3_TYPE_PRESET) {
        CNP3PresetInstance* instance = NULL;
        if (!getPresetInstance(handle, &instance)) {
            RimTrace("CNP3::setGain():  Failed to get target Preset instance!\n");
            return FALSE;
        }
        ok = instance->setGain(gain);
    } else if (type == NP3_TYPE_SEQUENCE) {
        CNP3SequenceInstance* instance = NULL;
        if (!getSequenceInstance(handle, &instance)) {
            RimTrace("CNP3::setGain():  Failed to get target Sequence instance!\n");
            return FALSE;
        }
        ok = instance->setGain(gain);
    } else {
        RimTrace("CNP3::setGain():  Invalid sound type %i!\n", type);
        return TRUE;
    }
    if (!ok) {
        RimTrace("CNP3::setGain():  Failed to set gain!\n");
        return FALSE;
    }
    return TRUE;
}

// (The Sample and Sequence failures print "CNP3::setGain():  Failed to set
// pitch!", the Preset one "CNP3::setPitch()...": as in the original.)
// PON_TEST: conv=thiscall args={-1|0|5},{0|1|2|3},{0x3F000000|0x7FC00000} ret=int seeds=256 use=get
// PON_TEST: poke=0x40500100:{0x00290C2C|0x0028F194|0x00291A0C}
// PON_TEST: stub=0x000D6DD0:{0|1} stub=0x000D2022:{0|1}
PON_FUNC(0x000CAE9F) BOOL CNP3::setPitch(s32 handle, s32 type, f32 pitch) {
    if (!m_isSetup)
        return FALSE;
    if (handle == -1)
        return TRUE;
    BOOL ok;
    if (type == NP3_TYPE_SAMPLE) {
        CNP3SampleInstance* instance = NULL;
        if (!getSampleInstance(handle, &instance)) {
            RimTrace("CNP3::setPitch():  Failed to get target Sample instance!\n");
            return FALSE;
        }
        ok = instance->setSamplePitch(pitch, FALSE);
    } else if (type == NP3_TYPE_PRESET) {
        CNP3PresetInstance* instance = NULL;
        if (!getPresetInstance(handle, &instance)) {
            RimTrace("CNP3::setPitch():  Failed to get target Preset instance!\n");
            return FALSE;
        }
        if (!instance->setPitch(pitch)) {
            RimTrace("CNP3::setPitch():  Failed to set pitch!\n");
            return FALSE;
        }
        return TRUE;
    } else if (type == NP3_TYPE_SEQUENCE) {
        CNP3SequenceInstance* instance = NULL;
        if (!getSequenceInstance(handle, &instance)) {
            RimTrace("CNP3::setPitch():  Failed to get target Sequence instance!\n");
            return FALSE;
        }
        ok = instance->setPitch(pitch);
    } else {
        RimTrace("CNP3::setPitch():  Invalid sound type %i!\n", type);
        return TRUE;
    }
    if (!ok) {
        RimTrace("CNP3::setGain():  Failed to set pitch!\n");
        return FALSE;
    }
    return TRUE;
}

// The instance's position, scaled by the engine's distance scale.
// PON_TEST: conv=thiscall args={-1|0|5},{0|1|2|3},float,float,float ret=int seeds=256 use=get
// PON_TEST: poke=0x40500100:{0x00290C2C|0x0028F194|0x00291A0C} poke=0x4F000114:{0x3F000000|0x40000000}
// PON_TEST: stub=0x000D6EB4:{0|1} stub=0x000D1EBE:{0|1} deref=0x000E3B72:ecx:16
// PON_TEST: deref=0x000D6EB4:0:16 deref=0x000D1EBE:0:16
PON_FUNC(0x000CAF7C) BOOL CNP3::setPosition(s32 handle, s32 type, f32 x, f32 y, f32 z) {
    CAudioManVector position = g_np3Origin_002D551C;
    if (!m_isSetup)
        return FALSE;
    if (handle == -1)
        return TRUE;
    position.x = x;
    position.y = y;
    position.z = z;
    position.scale(m_distanceScale, &position);
    CNP3Instance* instance;
    if (type == NP3_TYPE_SAMPLE) {
        CNP3SampleInstance* sample = NULL;
        if (!getSampleInstance(handle, &sample)) {
            RimTrace("CNP3::setPosition():  Failed to get target Sample instance!\n");
            return FALSE;
        }
        instance = sample;
    } else if (type == NP3_TYPE_PRESET) {
        CNP3PresetInstance* preset = NULL;
        if (!getPresetInstance(handle, &preset)) {
            RimTrace("CNP3::setPosition():  Failed to get target Preset instance!\n");
            return FALSE;
        }
        instance = preset;
    } else if (type == NP3_TYPE_SEQUENCE) {
        CNP3SequenceInstance* sequence = NULL;
        if (!getSequenceInstance(handle, &sequence)) {
            RimTrace("CNP3::setPosition():  Failed to get target Sequence instance!\n");
            return FALSE;
        }
        instance = sequence;
    } else {
        RimTrace("CNP3::setPosition():  Invalid sound type %i!\n", type);
        return TRUE;
    }
    if (!instance->setPosition(&position)) {
        RimTrace("CNP3::setPosition():  Failed to set position!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={-1|0|5},{0|1|2|3},{0x3F000000|0x7FC00000} ret=int seeds=256 use=get
// PON_TEST: poke=0x40500100:{0x00290C2C|0x0028F194|0x00291A0C} stub=0x000D208B:{0|1}
PON_FUNC(0x000CB0B7) BOOL CNP3::setMinMaxDistanceMultiplier(s32 handle, s32 type, f32 multiplier) {
    if (!m_isSetup)
        return FALSE;
    if (handle == -1)
        return TRUE;
    CNP3Instance* instance;
    if (type == NP3_TYPE_SAMPLE) {
        CNP3SampleInstance* sample = NULL;
        if (!getSampleInstance(handle, &sample)) {
            RimTrace("CNP3::setMinMaxDistanceMultiplier():  Failed to get target Sample instance!\n");
            return FALSE;
        }
        instance = sample;
    } else if (type == NP3_TYPE_PRESET) {
        CNP3PresetInstance* preset = NULL;
        if (!getPresetInstance(handle, &preset)) {
            RimTrace("CNP3::setMinMaxDistanceMultiplier():  Failed to get target Preset instance!\n");
            return FALSE;
        }
        instance = preset;
    } else if (type == NP3_TYPE_SEQUENCE) {
        CNP3SequenceInstance* sequence = NULL;
        if (!getSequenceInstance(handle, &sequence)) {
            RimTrace("CNP3::setMinMaxDistanceMultiplier():  Failed to get target Sequence instance!\n");
            return FALSE;
        }
        instance = sequence;
    } else {
        RimTrace("CNP3::setMinMaxDistanceMultiplier():  Invalid sound type %i!\n", type);
        return TRUE;
    }
    if (!instance->setMinMaxDistanceMultiplier(multiplier)) {
        RimTrace("CNP3::setMinMaxDistanceMultiplier():  Failed to set min/max distance multiplier!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={-1|0|5},{0|1|2|3},{0|1|2} ret=int seeds=256 use=get
// PON_TEST: poke=0x40500100:{0x00290C2C|0x0028F194|0x00291A0C} stub=0x000C99F1:{0|1}
PON_FUNC(0x000CB165) BOOL CNP3::setIsFastLoaded(s32 handle, s32 type, BOOL fast) {
    if (!m_isSetup)
        return FALSE;
    if (handle == -1)
        return TRUE;
    CNP3Instance* instance;
    if (type == NP3_TYPE_SAMPLE) {
        CNP3SampleInstance* sample = NULL;
        if (!getSampleInstance(handle, &sample)) {
            RimTrace("CNP3::setIsFastLoaded():  Failed to get target Sample instance!\n");
            return FALSE;
        }
        instance = sample;
    } else if (type == NP3_TYPE_PRESET) {
        CNP3PresetInstance* preset = NULL;
        if (!getPresetInstance(handle, &preset)) {
            RimTrace("CNP3::setIsFastLoaded():  Failed to get target Preset instance!\n");
            return FALSE;
        }
        instance = preset;
    } else if (type == NP3_TYPE_SEQUENCE) {
        CNP3SequenceInstance* sequence = NULL;
        if (!getSequenceInstance(handle, &sequence)) {
            RimTrace("CNP3::setIsFastLoaded(): Failed to get target Sequence instance!\n");
            return FALSE;
        }
        instance = sequence;
    } else {
        RimTrace("CNP3::setIsFastLoaded():  Invalid sound type %i!\n", type);
        return TRUE;
    }
    if (!NP3_SetFlag2_000C99F1(instance, fast)) {
        RimTrace("CNP3::setIsFastLoaded():  Failed to set fastloaded flag!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={-1|0|5},{0|1|2|3},{0|1|2} ret=int seeds=256 use=get
// PON_TEST: poke=0x40500100:{0x00290C2C|0x0028F194|0x00291A0C} stub=0x000E3EBC:{0|1}
PON_FUNC(0x000CB20F) BOOL CNP3::setIsFasterLoaded(s32 handle, s32 type, BOOL faster) {
    if (!m_isSetup)
        return FALSE;
    if (handle == -1)
        return TRUE;
    CNP3Instance* instance;
    if (type == NP3_TYPE_SAMPLE) {
        CNP3SampleInstance* sample = NULL;
        if (!getSampleInstance(handle, &sample)) {
            RimTrace("CNP3::setIsFasterLoaded():  Failed to get target Sample instance!\n");
            return FALSE;
        }
        instance = sample;
    } else if (type == NP3_TYPE_PRESET) {
        CNP3PresetInstance* preset = NULL;
        if (!getPresetInstance(handle, &preset)) {
            RimTrace("CNP3::setIsFasterLoaded():  Failed to get target Preset instance!\n");
            return FALSE;
        }
        instance = preset;
    } else if (type == NP3_TYPE_SEQUENCE) {
        CNP3SequenceInstance* sequence = NULL;
        if (!getSequenceInstance(handle, &sequence)) {
            RimTrace("CNP3::setIsFasterLoaded(): Failed to get target Sequence instance!\n");
            return FALSE;
        }
        instance = sequence;
    } else {
        RimTrace("CNP3::setIsFasterLoaded():  Invalid sound type %i!\n", type);
        return TRUE;
    }
    if (!NP3_SetFlag4_000E3EBC(instance, faster)) {
        RimTrace("CNP3::setIsFasterLoaded():  Failed to set fasterloaded flag!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={-1|0|5},{0|1|2|3},ptr,int,int ret=int seeds=256 use=get
// PON_TEST: poke=0x40500100:{0x00290C2C|0x0028F194|0x00291A0C} stub=0x000D1E52:{0|1}
PON_FUNC(0x000CB2B9) BOOL CNP3::setCallback(s32 handle, s32 type, NP3InstanceCallback callback, u32 user1, u32 user2) {
    if (!m_isSetup)
        return FALSE;
    if (handle == -1)
        return TRUE;
    CNP3Instance* instance;
    if (type == NP3_TYPE_SAMPLE) {
        CNP3SampleInstance* sample = NULL;
        if (!getSampleInstance(handle, &sample)) {
            RimTrace("CNP3::setCallback():  Failed to get target Sample instance!\n");
            return FALSE;
        }
        instance = sample;
    } else if (type == NP3_TYPE_PRESET) {
        CNP3PresetInstance* preset = NULL;
        if (!getPresetInstance(handle, &preset)) {
            RimTrace("CNP3::setCallback():  Failed to get target Preset instance!\n");
            return FALSE;
        }
        instance = preset;
    } else if (type == NP3_TYPE_SEQUENCE) {
        CNP3SequenceInstance* sequence = NULL;
        if (!getSequenceInstance(handle, &sequence)) {
            RimTrace("CNP3::setCallback():  Failed to get target Sequence instance!\n");
            return FALSE;
        }
        instance = sequence;
    } else {
        RimTrace("CNP3::setCallback():  Invalid sound type %i!\n", type);
        return TRUE;
    }
    if (!instance->setCallback(callback, user1, user2)) {
        RimTrace("CNP3::setCallback():  Failed to set callback!\n");
        return FALSE;
    }
    return TRUE;
}

// A Preset instance started while the game is paused keeps playing (flag 0x800,
// hypothesis).
// PON_TEST: conv=thiscall args={0x123|0xFFFF|0x1FFFF},{0|1|2|3},ptr,int,int,0x40100100 ret=int seeds=256
// PON_TEST: poke=0x4F000104:{0|1|1|1|1} poke=0x4F0003B0:0x0027EC44 poke=0x40100100:{2|5}
// PON_TEST: stub=0x000CA186:{0|1} stub=0x000CA2F4:{0|1|1} stub=0x000CA4A2:{0|1}
// PON_TEST: poke=0x002EEC95:{0|1} stub=0x00014878:{0x40500100} poke=0x40500104:{0|0x100}
PON_FUNC(0x000CB369) BOOL CNP3::playInternal(u16 soundId, s32 type, NP3InstanceCallback callback, u32 user1, u32 user2, s32* outHandle) {
    if (!m_isSetup)
        return FALSE;
    if (soundId == 0xFFFF) {
        RimTrace("CNP3::playInternal():  Tried to play NIL ID!\n");
        return FALSE;
    }
    if (type == NP3_TYPE_SAMPLE) {
        if (!addSampleInstance(soundId, callback, user1, user2, outHandle)) {
            RimTrace("CNP3::playInternal():  Failed to add Sample instance!\n");
            return FALSE;
        }
    } else if (type == NP3_TYPE_PRESET) {
        if (!addPresetInstance(soundId, callback, user1, user2, outHandle)) {
            RimTrace("CNP3::playInternal():  Failed to add Preset instance!\n");
            return FALSE;
        }
        if (g_np3GamePaused_002EEC95)
            (*NP3_PRESET_INSTANCES())[*outHandle]->m_flags |= 0x800;
    } else if (type == NP3_TYPE_SEQUENCE) {
        if (!addSequenceInstance(soundId, callback, user1, user2, outHandle)) {
            RimTrace("CNP3::playInternal():  Failed to add Sequence instance!\n");
            return FALSE;
        }
    } else {
        RimTrace("CNP3::playInternal():  Invalid sound type %i!\n", type);
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3} ret=int use=np3 stub=0x00014878:{0x40500100} poke=0x4050010C:{0x1234|0x51234}
// PON_TEST: stub=0x00012BD2:{0|1}
PON_FUNC(0x000CB43F) BOOL CNP3::removePreset(s32 index) {
    CChain<CNP3Preset>* presets = NP3_PRESETS();
    CNP3Preset* preset = (*presets)[index];
    setIsPresetListed((u16)preset->m_id, FALSE);
    preset->unload_D3F1D();
    if (!presets->remove(index, NULL)) {
        RimTrace("CNP3::removePreset():  Failed to remove Preset from list!\n");
        return FALSE;
    }
    return TRUE;
}

// isFull(): no growth step and every link in use.
// PON_TEST: conv=thiscall ret=int poke=0x4F00011C:{0|0|0|2} poke=0x4F000104:{0|1|1}
// PON_TEST: poke=0x4F000124:0x4F000100 poke=0x4F00010C:{0|5} stub=0x000130E6:{0|5}
template <> PON_FUNC(0x000CB494) BOOL CChain<CNP3Preset>::isFull() const {
    return m_growBy == 0 && getCount() == getCapacity();
}

// PON_TEST: conv=thiscall ret=int poke=0x4F00011C:{0|0|0|2} poke=0x4F000104:{0|1|1}
// PON_TEST: poke=0x4F000124:0x4F000100 poke=0x4F00010C:{0|5} stub=0x0001381A:{0|5}
template <> PON_FUNC(0x000CB4BB) BOOL CChain<CNP3PresetData>::isFull() const {
    return m_growBy == 0 && getCount() == getCapacity();
}

// ==== CSingleton members (inline, emitted out of line here) ======================================

// PON_TEST: ret=int poke=0x0030ACA8:{0|0x40500100}
template <> PON_FUNC(0x000CB4E2) BOOL CSingleton<CAudioManFront>::destroy() {
    if (s_instance)
        NP3Delete(s_instance, FALSE);
    return TRUE;
}

// getPrev(): the index of the link before `index` (-1 when none).
// PON_TEST: conv=thiscall args={0|3|9} ret=int poke=0x4F000104:{0|1|1} stub=0x000139E3:{0|1|1}
// PON_TEST: out=0x000139E3:1:0x40000100 poke=0x40000108:{0|0x40100100} poke=0x40100100:{0|7}
template <> PON_FUNC(0x000CB4FD) s32 CChain<CNP3SampleInstance>::getPrev(s32 index) const {
    CChainLink<CNP3SampleInstance>* link = NULL;
    if (m_isSetup && getLink(index, &link) && link->m_prev)
        return link->m_prev->m_index;
    return -1;
}

// PON_TEST: ret=int poke=0x0030ACA0:{0|0x40500100}
template <> PON_FUNC(0x000CB530) BOOL CSingleton<CNP3MiscMan>::destroy() {
    if (s_instance)
        NP3Delete(s_instance, FALSE);
    return TRUE;
}

// PON_TEST: ret=int poke=0x0030ACA4:{0|0x40500100}
template <> PON_FUNC(0x000CB54B) BOOL CSingleton<CNP3ResourceMan>::destroy() {
    if (s_instance)
        NP3Delete(s_instance, FALSE);
    return TRUE;
}

// PON_TEST: ret=int poke=0x002EA6DC:{0|0x40500100}
template <> PON_FUNC(0x000CB566) BOOL CSingleton<CNP3MixMan>::destroy() {
    if (s_instance)
        NP3Delete(s_instance, FALSE);
    return TRUE;
}

// NP3Delete<CNP3IndexEntry>: `delete p` (the entry's destructor is the empty
// out-of-line function) or `delete[] p`.
// PON_TEST: args=ptr,{0|1} ret=void poke=0x40000100:{0|0x40800100}
template <> PON_FUNC(0x000CB581) void NP3Delete<CNP3IndexEntry>(CNP3IndexEntry*& p, BOOL array) {
    if (p) {
        if (!array)
            delete p;
        else
            p->vectorDeletingDestructor(3);
        CHeap::trackFree(p);
        p = NULL;
    }
}

// PON_TEST: ret=int poke=0x0030ACA8:{0|0x40500100} stub=0x000CA88E:{0}
template <> PON_FUNC(0x000CB5B9) BOOL CSingleton<CAudioManFront>::create() {
    if (!s_instance)
        NP3New(s_instance, 0);
    return TRUE;
}

// ==== CTrain tree rotations (one body for every CTrain instance) =================================

// PON_FIXTURE tree: poke=0x4F000134:{0|1|1|1} poke=0x4F00013C:{0x4D000000|0x4D000010|0x4D000020}
// PON_FIXTURE tree: poke=0x4D000000:0 poke=0x4D000004:{0|0x4D000010} poke=0x4D000008:{0|0x4D000020}
// PON_FIXTURE tree: poke=0x4D000010:0x4D000000 poke=0x4D000014:{0|0x4D000030} poke=0x4D000018:{0|0x4D000040}
// PON_FIXTURE tree: poke=0x4D000020:0x4D000000 poke=0x4D000024:{0|0x4D000050} poke=0x4D000028:{0|0x4D000060}
// PON_FIXTURE tree: poke=0x4D000030:0x4D000010 poke=0x4D000040:0x4D000010 poke=0x4D000050:0x4D000020 poke=0x4D000060:0x4D000020

// PON_TEST: conv=thiscall args={0x4D000000|0x4D000010|0x4D000020},{0|0x40100100} ret=int seeds=256 use=tree
template <> PON_FUNC(0x000CB5D4) BOOL CTrain<CNP3Preset>::rotateRight(CTrainLink<CNP3Preset>* node, CTrainLink<CNP3Preset>** out) {
    if (!m_trainSetup)
        return FALSE;
    CTrainLink<CNP3Preset>* pivot = node->m_left;
    if (pivot) {
        node->m_left = pivot->m_right;
        if (pivot->m_right)
            pivot->m_right->m_parent = node;
        pivot->m_parent = node->m_parent;
        if (node == m_treeRoot)
            m_treeRoot = pivot;
        else if (node == node->m_parent->m_left)
            node->m_parent->m_left = pivot;
        else
            node->m_parent->m_right = pivot;
        pivot->m_right = node;
        node->m_parent = pivot;
    }
    if (out)
        *out = pivot;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0x4D000000|0x4D000010|0x4D000020},{0|0x40100100} ret=int seeds=256 use=tree
template <> PON_FUNC(0x000CB62C) BOOL CTrain<CNP3Preset>::rotateLeft(CTrainLink<CNP3Preset>* node, CTrainLink<CNP3Preset>** out) {
    if (!m_trainSetup)
        return FALSE;
    CTrainLink<CNP3Preset>* pivot = node->m_right;
    if (pivot) {
        node->m_right = pivot->m_left;
        if (pivot->m_left)
            pivot->m_left->m_parent = node;
        pivot->m_parent = node->m_parent;
        if (node == m_treeRoot)
            m_treeRoot = pivot;
        else if (node == node->m_parent->m_left)
            node->m_parent->m_left = pivot;
        else
            node->m_parent->m_right = pivot;
        pivot->m_left = node;
        node->m_parent = pivot;
    }
    if (out)
        *out = pivot;
    return TRUE;
}

// PON_TEST: ret=int poke=0x0030ACA0:{0|0x40500100} stub=0x000CA93C:{0}
template <> PON_FUNC(0x000CB684) BOOL CSingleton<CNP3MiscMan>::create() {
    if (!s_instance)
        NP3New(s_instance, 0);
    return TRUE;
}

// PON_TEST: ret=int poke=0x0030ACA4:{0|0x40500100} stub=0x000CA9DE:{0}
template <> PON_FUNC(0x000CB69F) BOOL CSingleton<CNP3ResourceMan>::create() {
    if (!s_instance)
        NP3New(s_instance, 0);
    return TRUE;
}

// ==== CChain<unsigned short> / CChain<CNP3ResourceManRequest> links (1/2) =======================

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
PON_FUNC(0x000CB6BA) void* CChainLink<u16>::vectorDeletingDestructor(u32 flags) {
    return NP3ChainImpl::linkVectorDeletingDestructor(this, flags, (void*)&NP3_NameAllocation_00023ECD);
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
template <> PON_FUNC(0x000CB6FE) void* CChainLink<CNP3ResourceManRequest>::vectorDeletingDestructor(u32 flags) {
    return NP3ChainImpl::linkVectorDeletingDestructor(this, flags, (void*)&CChainLink_ResourceManRequest_Dtor_000CAA7D);
}

// PON_TEST: args=ptr,{0|1} ret=void poke=0x40000100:{0|0x40800100}
template <> PON_FUNC(0x000CB74C) void NP3Delete<CChainLink<u16> >(CChainLink<u16>*& p, BOOL array) {
    NP3ChainImpl::np3DeleteLinks(p, array);
}

// (argmask: a register save pushed before the link destructor's call.)
// PON_TEST: args=ptr,{0|1} ret=void poke=0x40000100:{0|0x40800100} argmask=0x000CAA7D:0:0
template <> PON_FUNC(0x000CB77B) void NP3Delete<CChainLink<CNP3ResourceManRequest> >(CChainLink<CNP3ResourceManRequest>*& p, BOOL array) {
    NP3ChainImpl::np3DeleteLinks(p, array);
}

// ==== play / global pause =========================================================================

// Ignores two placeholder ids (Preset 0x6B2, Sequence 0x2C3), NIL, everything
// while the sound is off (debug settings), and ids above 16383; nothing plays
// before a language is selected.
// PON_TEST: conv=thiscall args={0x123|0x6B2|0x2C3|0xFFFF|0x4000|0x13FFF},{0|1|2},ptr,int,int,ptr ret=int seeds=256
// PON_TEST: poke=0x4F000104:{0|1|1|1|1} poke=0x002EF594:0x40700000 poke=0x407002E0:{0|1|1|2}
// PON_TEST: poke=0x4F0004A4:{11|0|0|3} stub=0x000CB369:{0|1}
PON_FUNC(0x000CB7B3) BOOL CNP3::play(u16 soundId, s32 type, NP3InstanceCallback callback, u32 user1, u32 user2, s32* outHandle) {
    if (!m_isSetup)
        return FALSE;
    if (type == NP3_TYPE_PRESET && soundId == 0x6B2)
        return FALSE;
    if (type == NP3_TYPE_SEQUENCE && soundId == 0x2C3)
        return FALSE;
    if (soundId == 0xFFFF)
        return FALSE;
    if (g_np3DebugSettings_002EF594->m_fileSource == 0)
        return FALSE;
    if (m_language == NP3_LANGUAGE_GLOBAL) {
        RimTrace("CNP3::play():  Cannot play sound until language is selected!\n");
        return FALSE;
    }
    if (soundId > 0x3FFF) {
        RimTrace("CNP3::play():  Can't use IDs higher than 16383!\n");
        return FALSE;
    }
    return playInternal(soundId, type, callback, user1, user2, outHandle);
}

// "globals": two Preset instances (indices 0 and 2) whose master presets'
// groups map to some global group, or fail at some step.
// PON_FIXTURE globals: poke=0x4F000104:{0|1|1|1|1|1|1|1} poke=0x4F0003B0:0x0027EC44
// PON_FIXTURE globals: stub=0x00013833:{-1|0|0} stub=0x0001470A:{2|-1|-1} stub=0x00014878:{0x40500100|0x40600100}
// PON_FIXTURE globals: poke=0x40500164:{-1|1|1|1|1} poke=0x40600164:{3|-1}
// PON_FIXTURE globals: stub=0x000C9EF8:{0|1|1|1|1|1} out=0x000C9EF8:1:{0x40700100|0x40710100}
// PON_FIXTURE globals: poke=0x4070010C:{0x15|0x80015} poke=0x407001B0:0x1234 poke=0x407001B6:{0xFFFF|1|2}
// PON_FIXTURE globals: poke=0x4071010C:0x16 poke=0x407101B0:0x4321 poke=0x407101B6:{3|4}
// PON_FIXTURE globals: stub=0x000C9D01:{0|1|1|1|1|1|1} out=0x000C9D01:1:{0|1|1|1}
// PON_FIXTURE globals: stub=0x000C9FDE:{0|1|1|1|1|1} out=0x000C9FDE:1:{0x40800100|0x40810100}
// PON_FIXTURE globals: poke=0x4080010E:{0|1|0xA|0x15|0x16|0x1B|0x32|0x57|0x58|0x10}
// PON_FIXTURE globals: poke=0x4081010E:{2|0xD|0x16|0x1C|0x32|0x57|0x58|0x40}

// PON_TEST: conv=thiscall args={0|1|2|3|4|5|6},ptr ret=int seeds=512 use=globals stub=0x000CABF9:{0|1}
PON_FUNC(0x000CB82A) BOOL CNP3::stopGlobal(u32 group) {
    CNP3Preset* preset = NULL;
    CNP3Group* presetGroup = NULL;
    BOOL loaded = FALSE;
    if (!m_isSetup)
        return FALSE;
    CChain<CNP3PresetInstance>* instances = NP3_PRESET_INSTANCES();
    for (s32 i = instances->getFirst(); i != -1; i = instances->getNext(i)) {
        s32 presetIndex = (*instances)[i]->m_presetIndex;
        if (presetIndex == -1)
            continue;
        if (!getPreset(presetIndex, &preset)) {
            RimTrace("CNP3::stopGlobal():  Failed to get master Preset!\n");
            continue;
        }
        if (!getIsPresetLoaded((u16)preset->m_id, &loaded)) {
            RimTrace("CNP3::stopGlobal():  Failed to determine if Preset %u is loaded!\n", (u32)(u16)preset->m_id);
            continue;
        }
        if (!loaded)
            continue;
        u16 groupId = preset->m_data.m_06;
        if (groupId == 0xFFFF)
            continue;
        if (!getGroup(groupId, &presetGroup)) {
            RimTrace("CNP3::stopGlobal():  Failed to get Group (ID %u) for master Preset (ID %u)!\n",
                     (u32)preset->m_data.m_06, (u32)preset->m_data.m_id);
            continue;
        }
        if (np3GlobalGroup(presetGroup->m_data.m_id) == group)
            stop(i, NP3_TYPE_PRESET);
    }
    return TRUE;
}

// The first pause of a global group pauses its Preset instances (and the
// interactive music for group 1); pauses are counted.
// PON_TEST: conv=thiscall args={0|1|2|3|4|5|6},ptr ret=int seeds=512 use=globals stub=0x000CACF9:{0|1}
// PON_TEST: poke=0x4F000450:{0|0|0|1} poke=0x4F000454:{0|0|0|3} stub=0x000C87EE:{0x40900100}
// PON_TEST: poke=0x40900104:{0|1|1} stub=0x000C7F94:{0|1}
PON_FUNC(0x000CB998) BOOL CNP3::pauseGlobal(u32 group) {
    if (!m_isSetup)
        return FALSE;
    u32* count = &m_groupPauseCount[group];
    if (*count == 0) {
        CNP3Preset* preset = NULL;
        CNP3Group* presetGroup = NULL;
        BOOL loaded = FALSE;
        CChain<CNP3PresetInstance>* instances = NP3_PRESET_INSTANCES();
        for (s32 i = instances->getFirst(); i != -1; i = instances->getNext(i)) {
            s32 presetIndex = (*instances)[i]->m_presetIndex;
            if (presetIndex == -1)
                continue;
            if (!getPreset(presetIndex, &preset)) {
                RimTrace("CNP3::pauseGlobal():  Failed to get master Preset!\n");
                continue;
            }
            if (!getIsPresetLoaded((u16)preset->m_id, &loaded)) {
                RimTrace("CNP3::pauseGlobal():  Failed to determine if Preset %u is loaded!\n", (u32)(u16)preset->m_id);
                continue;
            }
            if (!loaded)
                continue;
            u16 groupId = preset->m_data.m_06;
            if (groupId == 0xFFFF)
                continue;
            if (!getGroup(groupId, &presetGroup)) {
                RimTrace("CNP3::pauseGlobal():  Failed to get Group (ID %u) for master Preset (ID %u)!\n",
                         (u32)preset->m_data.m_06, (u32)preset->m_data.m_id);
                continue;
            }
            if (np3GlobalGroup(presetGroup->m_data.m_id) == group)
                pause(i, NP3_TYPE_PRESET);
        }
        if (group == 1) {
            CIMS* ims = CIMS::getInstance();
            if (ims->m_isSetup == 1 && !ims->pause())
                RimTrace("CNP3::pauseGlobal():  Failed to pause IMS!\n");
        }
    }
    (*count)++;
    return TRUE;
}

// The last resume (or any with `all`) resumes the group's Preset instances
// (and the interactive music for group 1).
// PON_TEST: conv=thiscall args={0|1|2|3|4|5|6},{0|1|2},ptr ret=int seeds=512 use=globals stub=0x000CAD68:{0|1}
// PON_TEST: poke=0x4F000450:{0|1|1|2} poke=0x4F000454:{1|0|3|1} stub=0x000C87EE:{0x40900100}
// PON_TEST: poke=0x40900104:{0|1|1} stub=0x000C7FD3:{0|1}
PON_FUNC(0x000CBB4A) BOOL CNP3::resumeGlobal(u32 group, BOOL all) {
    if (!m_isSetup)
        return FALSE;
    if (all == TRUE)
        m_groupPauseCount[group] = 1;
    u32* count = &m_groupPauseCount[group];
    if (*count == 1) {
        CNP3Preset* preset = NULL;
        CNP3Group* presetGroup = NULL;
        BOOL loaded = FALSE;
        CChain<CNP3PresetInstance>* instances = NP3_PRESET_INSTANCES();
        for (s32 i = instances->getFirst(); i != -1; i = instances->getNext(i)) {
            s32 presetIndex = (*instances)[i]->m_presetIndex;
            if (presetIndex == -1)
                continue;
            if (!getPreset(presetIndex, &preset)) {
                RimTrace("CNP3::resumeGlobal():  Failed to get master Preset!\n");
                continue;
            }
            if (!getIsPresetLoaded((u16)preset->m_id, &loaded)) {
                RimTrace("CNP3::resumeGlobal():  Failed to determine if Preset %u is loaded!\n", (u32)(u16)preset->m_id);
                continue;
            }
            if (!loaded)
                continue;
            u16 groupId = preset->m_data.m_06;
            if (groupId == 0xFFFF)
                continue;
            if (!getGroup(groupId, &presetGroup)) {
                RimTrace("CNP3::resumeGlobal():  Failed to get Group (ID %u) for master Preset (ID %u)!\n",
                         (u32)preset->m_data.m_06, (u32)preset->m_data.m_id);
                continue;
            }
            if (np3GlobalGroup(presetGroup->m_data.m_id) == group)
                resume(i, NP3_TYPE_PRESET, FALSE);
        }
        if (group == 1) {
            CIMS* ims = CIMS::getInstance();
            if (ims->m_isSetup == 1 && !ims->resume(FALSE))
                RimTrace("CNP3::resumeGlobal():  Failed to resume IMS!\n");
        }
    }
    if (*count)
        (*count)--;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1} stub=0x000D8EA9:{0x40900100}
PON_FUNC(0x000CBD16) BOOL CNP3::pauseAll() {
    if (!m_isSetup)
        return FALSE;
    CNP3ReverbMan::getInstance()->setIsPaused(FALSE, FALSE);
    pauseGlobal(0);
    pauseGlobal(1);
    pauseGlobal(2);
    pauseGlobal(3);
    pauseGlobal(4);
    pauseGlobal(5);
    pauseGlobal(6);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1} stub=0x000D8EA9:{0x40900100}
PON_FUNC(0x000CBD77) BOOL CNP3::resumeAll() {
    if (!m_isSetup)
        return FALSE;
    resumeGlobal(0, FALSE);
    resumeGlobal(1, FALSE);
    resumeGlobal(2, FALSE);
    resumeGlobal(3, FALSE);
    resumeGlobal(4, FALSE);
    resumeGlobal(5, FALSE);
    resumeGlobal(6, FALSE);
    CNP3ReverbMan::getInstance()->setIsPaused(TRUE, FALSE);
    return TRUE;
}

// Two one-jump functions (the game's pause hooks call them; names descriptive).
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000CBDE0) BOOL CNP3::onGamePaused() {
    return pauseAll();
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000CBDE5) BOOL CNP3::onGameResumed() {
    return resumeAll();
}

// Frees a WAD index (always succeeds).
// PON_TEST: conv=thiscall args=ptr ret=int
PON_FUNC(0x000CBDEA) BOOL CNP3::unloadIndex(CNP3Index*& index) {
    NP3Delete(index, FALSE);
    return TRUE;
}

// ==== presets' data, sample instance order ==========================================================

// Keeps a released preset's data in the graveyard (newest first); when it is
// full, the oldest record is cleared and dropped first.
// PON_TEST: conv=thiscall args=0x40000100 ret=int use=np3 poke=0x4000010C:{0|0x40100000|0x40100000|0x40100000}
// PON_TEST: stub=0x000CB4BB:{0|1|1} stub=0x000CA66D:{3} stub=0x00014878:{0x40200100} stub=0x000D180F:{1}
// PON_TEST: stub=0x000CD6A1:{0|1|1} stub=0x00013833:{2} stub=0x000CF681:{0|1|2}
PON_FUNC(0x000CBDFD) BOOL CNP3::buryPresetData(CNP3PresetData* data) {
    if (!m_isSetup)
        return FALSE;
    if (data->m_layers == NULL) {
        RimTrace("CNP3::buryPresetData():  Preset data is not set up!\n");
        return FALSE;
    }
    CChain<CNP3PresetData>* graveyard = NP3_GRAVEYARD();
    if (graveyard->isFull() == TRUE) {
        s32 last = graveyard->getLast();
        (*graveyard)[last]->clear();
        if (!graveyard->remove(last, NULL)) {
            RimTrace("CNP3::buryPresetData():  Failed to eject least-popular element from graveyard!\n");
            return FALSE;
        }
    }
    return graveyard->add(data, graveyard->getFirst(), NULL) != 0;
}

// Moves a sample instance right after the last-moved instance of its priority
// (m_priorityHead), else after that of the next higher priority, else to the
// front, and makes it its priority's head.
// PON_TEST: conv=thiscall args={0|4} ret=int seeds=256 use=np3
// PON_TEST: stub=0x000C9EC4:{0|1|1|1|1} out=0x000C9EC4:1:0x40500100 poke=0x40500174:{3|99|100}
// PON_TEST: poke=0x4F000224:{-1|-1|5} poke=0x4F000228:{-1|7} poke=0x4F0003A4:{-1|2} poke=0x4F0003A8:{-1|6}
// PON_TEST: stub=0x00013F80:{-1|8|9} stub=0x00013833:{1|0} stub=0x00013B85:{0|1|1}
PON_FUNC(0x000CBE88) BOOL CNP3::onSampleInstanceChangedPriority(s32 index) {
    if (!m_isSetup)
        return FALSE;
    CNP3SampleInstance* instance = NULL;
    if (!getSampleInstance(index, &instance)) {
        RimTrace("CNP3::onSampleInstanceChangedPriority():  Failed to get target Sample instance!\n");
        return FALSE;
    }
    s32 priority = instance->m_priority;
    s32* head = &m_priorityHead[priority];
    CChain<CNP3SampleInstance>* instances = NP3_SAMPLE_INSTANCES();
    s32 before;
    if (*head != -1) {
        before = instances->getNext(*head);
    } else {
        s32 p;
        for (p = priority + 1; p <= NP3_MAX_PRIORITY; p++) {
            if (m_priorityHead[p] != -1)
                break;
        }
        if (p <= NP3_MAX_PRIORITY)
            before = instances->getNext(m_priorityHead[p]);
        else
            before = instances->getFirst();
    }
    if (!instances->move(index, before)) {
        RimTrace("CNP3::onSampleInstanceChangedPriority():  Failed to relocate Sample instance!\n");
        return FALSE;
    }
    *head = index;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int stub=0x000CBDEA:{0|1}
PON_FUNC(0x000CBF83) BOOL CNP3::unloadWADPresets() {
    if (!unloadIndex(m_presetIndex))
        RimTrace("CNP3::unloadWADPresets():  Failed to unload index!\n");
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000130:{0|0x40300004} poke=0x4F00012C:{0|1|3} stub=0x000CBDEA:{0|1}
PON_FUNC(0x000CBF9F) BOOL CNP3::unloadWADSequences() {
    if (m_sequences) {
        for (u32 i = 0; i < m_numSequences; i++)
            m_sequences[i].shutdown();
        NP3Delete(m_sequences, TRUE);
        m_numSequences = 0;
    }
    if (!unloadIndex(m_sequenceIndex))
        RimTrace("CNP3::unloadWADSequences():  Failed to unload index!\n");
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000138:{0|0x40300004} poke=0x4F000134:{0|1|3} stub=0x000CBDEA:{0|1}
PON_FUNC(0x000CBFF7) BOOL CNP3::unloadWADGroups() {
    if (m_groups) {
        for (u32 i = 0; i < m_numGroups; i++)
            m_groups[i].shutdown();
        NP3Delete(m_groups, TRUE);
        m_numGroups = 0;
    }
    if (!unloadIndex(m_groupIndex))
        RimTrace("CNP3::unloadWADGroups():  Failed to unload index!\n");
    return TRUE;
}

// Instances that stopped playing (flag 0x100 clear) are removed.
// PON_TEST: conv=thiscall args=float,float ret=int seeds=128 use=np3
// PON_TEST: stub=0x00013833:{-1|0|0} stub=0x0001470A:{2|-1} stub=0x00014878:{0x40500100|0x40600100}
// PON_TEST: poke=0x40500100:0x0028F194 poke=0x40600100:0x0028F194 poke=0x40500104:{0|0x100} poke=0x40600104:{0x100|0}
// PON_TEST: stub=0x000D578D:{1|1|0|1} stub=0x000CA462:{0|1}
PON_FUNC(0x000CC04F) BOOL CNP3::updatePresetInstances(f32 dt, f32 a2) {
    CChain<CNP3PresetInstance>* instances = NP3_PRESET_INSTANCES();
    s32 i = instances->getFirst();
    while (i != -1) {
        CNP3PresetInstance* instance = (*instances)[i];
        if (!instance->update(dt, a2)) {
            RimTrace("CNP3::updatePresetInstances():  Failed to update Preset instance!\n");
            return FALSE;
        }
        s32 next = instances->getNext(i);
        if (!(instance->m_flags & 0x100))
            removePresetInstance(i);
        i = next;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=float ret=int seeds=128 use=np3
// PON_TEST: stub=0x00013833:{-1|0|0} stub=0x00014E4E:{2|-1} stub=0x00014878:{0x40500100|0x40600100}
// PON_TEST: poke=0x40500100:0x00291A0C poke=0x40600100:0x00291A0C poke=0x40500104:{0|0x100} poke=0x40600104:{0x100|0}
// PON_TEST: stub=0x000D812A:{1|1|0|1} stub=0x000CA610:{0|1}
PON_FUNC(0x000CC0CA) BOOL CNP3::updateSequenceInstances(f32 dt) {
    CChain<CNP3SequenceInstance>* instances = NP3_SEQUENCE_INSTANCES();
    s32 i = instances->getFirst();
    while (i != -1) {
        CNP3SequenceInstance* instance = (*instances)[i];
        if (!instance->update(dt)) {
            RimTrace("CNP3::updateSequenceInstances():  Failed to update Sequence instance!\n");
            return FALSE;
        }
        s32 next = instances->getNext(i);
        if (!(instance->m_flags & 0x100))
            removeSequenceInstance(i);
        i = next;
    }
    return TRUE;
}

// Adds a copy of the preset to the train, captures it and marks its id listed.
// PON_TEST: conv=thiscall args=0x40000100,ptr ret=int use=np3 poke=0x4000010C:{0x1234|0x51234}
// PON_TEST: stub=0x000F18C8:{0|0|1} out=0x000F18C8:1:{-1|3|3} stub=0x00014878:{0x40500100}
// PON_TEST: stub=0x000CB43F:{0|1} stub=0x000C9A1B:{0|1}
PON_FUNC(0x000CC13D) BOOL CNP3::addPreset(const CNP3Preset* preset, s32* outIndex) {
    s32 index = -1;
    BOOL result = FALSE;
    CChain<CNP3Preset>* presets = NP3_PRESETS();
    if (!presets->append(preset, &index)) {
        RimTrace("CNP3::addPreset():  Failed to add Preset to list!\n");
        if (index != -1)
            removePreset(index);
        return result;
    }
    (*presets)[index]->addRef();
    *outIndex = index;
    result = TRUE;
    setIsPresetListed((u16)preset->m_id, TRUE);
    return result;
}

// Removes a sample instance; when it was its priority's head, the instance
// before it becomes the head if it has the same priority.
// PON_TEST: conv=thiscall args={2|4} ret=int seeds=256 use=np3
// PON_TEST: stub=0x00013A1E:{0x40500100|0x40600100|0} poke=0x40500100:0x00290C2C poke=0x40500174:{3|5}
// PON_TEST: poke=0x40600174:{3|4} poke=0x4F000224:{2|4|-1} poke=0x4F00022C:{4|2}
// PON_TEST: stub=0x000CB4FD:{-1|1|1} stub=0x000D6ABC:{0|1} stub=0x00013A53:{0|1}
PON_FUNC(0x000CC1BA) BOOL CNP3::removeSampleInstance(s32 index) {
    CChain<CNP3SampleInstance>* instances = NP3_SAMPLE_INSTANCES();
    CNP3SampleInstance* instance = instances->getElement(index);
    s32 priority = instance->m_priority;
    s32* head = &m_priorityHead[priority];
    if (index == *head) {
        *head = -1;
        s32 prev = instances->getPrev(index);
        if (prev != -1) {
            CNP3SampleInstance* before = instances->getElement(prev);
            if (before && before->m_priority == priority)
                *head = prev;
        }
    }
    instance->shutdown();
    if (!instances->remove(index, NULL)) {
        RimTrace("CNP3::removeSampleInstance():  Failed to remove target Sample instance!\n");
        return FALSE;
    }
    return TRUE;
}

// ==== CChain<unsigned short> / CChain<CNP3ResourceManRequest> (2/3) ==========================

// PON_TEST: conv=thiscall ret=int poke=0x4F000120:{0|0x40000100} poke=0x4F000128:{0|0x40100100}
template <> PON_FUNC(0x000CC242) BOOL CChain<u16>::shutdown() {
    return NP3ChainImpl::shutdown(this);
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000120:{0|0x40000100} poke=0x4F000128:{0|0x40100100}
template <> PON_FUNC(0x000CC284) BOOL CChain<CNP3ResourceManRequest>::shutdown() {
    return NP3ChainImpl::shutdown(this);
}

// ==== local WADs, audio manager requests ========================================================

// PON_TEST: conv=thiscall args=ptr,int,int,int,ptr ret=int poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x002EF594:0x40700000 poke=0x407002E0:{0|1|2} poke=0x0030ACA4:0x40800100 stub=0x000D5CE3:{0|1}
PON_FUNC(0x000CC2C6) BOOL CNP3::loadWADLocal(const char* name, u32 a2, u32 a3, u32 a4, s32* outHandle) {
    if (!m_isSetup || g_np3DebugSettings_002EF594->m_fileSource == 0)
        return FALSE;
    CSingleton<CNP3ResourceMan>::create();
    if (!CSingleton<CNP3ResourceMan>::s_instance->load(name, a2, a3, a4, outHandle)) {
        RimTrace("CNP3::loadWADLocal():  Failed to request load!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x002EF594:0x40700000 poke=0x407002E0:{0|1|2} poke=0x0030ACA4:0x40800100 stub=0x000D591D:{0|1}
PON_FUNC(0x000CC316) BOOL CNP3::unloadWADLocal(s32 handle) {
    if (!m_isSetup || g_np3DebugSettings_002EF594->m_fileSource == 0)
        return FALSE;
    CSingleton<CNP3ResourceMan>::create();
    if (!CSingleton<CNP3ResourceMan>::s_instance->unload(handle)) {
        RimTrace("CNP3::unloadWADLocal():  Failed to request unload!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int,int,int,int ret=int poke=0x4F000104:{0|1|1} poke=0x0030ACA4:0x40800100 stub=0x000D596C:{0|1}
PON_FUNC(0x000CC357) BOOL CNP3::setWADLocalCallback(u32 a1, u32 a2, u32 a3, u32 a4) {
    if (!m_isSetup)
        return FALSE;
    CSingleton<CNP3ResourceMan>::create();
    if (!CSingleton<CNP3ResourceMan>::s_instance->setCallback(a1, a2, a3, a4)) {
        RimTrace("CNP3::setWADLocalCallback():  Failed to set callback params!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1} ret=int poke=0x4F000104:{0|1|1} poke=0x0030ACA8:0x40800100 stub=0x000E9FF2:{0|1}
PON_FUNC(0x000CC396) BOOL CNP3::setIsUsingHeadphones(BOOL on) {
    if (!m_isSetup)
        return FALSE;
    CSingleton<CAudioManFront>::create();
    if (!CSingleton<CAudioManFront>::s_instance->setIsUsingHeadphones(on)) {
        RimTrace("CNP3::setIsUsingHeadphones():  Failed to enable/disable headphones!\n");
        return FALSE;
    }
    return TRUE;
}

// In-game mix (hypothesis: entering a level): mix program 0 off, 1 on, the
// level's program on (table 0x0030ACB0, by checkpoint), larger resource budget.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1} poke=0x002EA6DC:0x40800100 poke=0x0030ACA4:0x40900100
// PON_TEST: stub=0x000428FE:{0|3} poke=0x0030ACB0:0x40300000 poke=0x40300000:0x11223344 poke=0x4030000C:0x55667788
PON_FUNC(0x000CC3C9) BOOL CNP3::startGameMix() {
    if (!m_isSetup)
        return FALSE;
    CSingleton<CNP3MixMan>::create();
    CNP3MixMan* mixMan = CSingleton<CNP3MixMan>::s_instance;
    s32 checkpoint = SX2Game_CheckpointNumber_000428FE();
    mixMan->stopProgram(0, -1, FALSE);
    mixMan->startProgram(1, -1, FALSE);
    mixMan->startProgram(g_np3LevelMix_0030ACB0[checkpoint].m_program, -1, FALSE);
    CSingleton<CNP3ResourceMan>::create();
    CSingleton<CNP3ResourceMan>::s_instance->m_budget = 0x280000;
    return TRUE;
}

// Front-end mix (hypothesis): program 0 on, levels 0..5 stopped, the smaller
// resource budget, the interactive music stopped.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1} poke=0x002EA6DC:0x40800100 poke=0x0030ACA4:0x40900100
// PON_TEST: stub=0x000428FE:{0|3} stub=0x000C87EE:{0x40A00100}
PON_FUNC(0x000CC42C) BOOL CNP3::startFrontEndMix() {
    if (!m_isSetup)
        return FALSE;
    CSingleton<CNP3MixMan>::create();
    CNP3MixMan* mixMan = CSingleton<CNP3MixMan>::s_instance;
    m_checkpoint = SX2Game_CheckpointNumber_000428FE();
    mixMan->startProgram(0, -1, FALSE);
    for (s32 level = 0; level < 6; level++)
        mixMan->stopLevel(level, 0, FALSE);
    CSingleton<CNP3ResourceMan>::create();
    CSingleton<CNP3ResourceMan>::s_instance->m_budget = 0x200000;
    CIMS::getInstance()->stop(FALSE);
    return TRUE;
}

// Undoes a mute / pause of the global groups 0, 4, 3 (and 1 / 5 when asked;
// hypothesis: the end of a movie or pause menu); with both, mix program 0x5E
// stops too. Nothing happens before a language is selected.
// PON_TEST: conv=thiscall args={0|1|2},{0|1|2} ret=int seeds=128 poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F0004A4:{11|0|3} poke=0x002EA6DC:0x40800100
PON_FUNC(0x000CC494) BOOL CNP3::unmuteAndResume(BOOL group5, BOOL group1) {
    if (!m_isSetup)
        return FALSE;
    if (m_language == NP3_LANGUAGE_GLOBAL)
        return TRUE;
    unmuteGroup(0, FALSE);
    if (group1 == TRUE)
        unmuteGroup(1, FALSE);
    if (group5 == TRUE)
        unmuteGroup(5, FALSE);
    unmuteGroup(4, FALSE);
    unmuteGroup(3, FALSE);
    resumeGlobal(0, FALSE);
    if (group1 == TRUE)
        resumeGlobal(1, FALSE);
    if (group5 == TRUE)
        resumeGlobal(5, FALSE);
    resumeGlobal(4, FALSE);
    resumeGlobal(3, FALSE);
    if (group5 == TRUE && group1 == TRUE) {
        CSingleton<CNP3MixMan>::create();
        CSingleton<CNP3MixMan>::s_instance->stopProgram(0x5E, -1, FALSE);
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int poke=0x4F000104:{0|1|1} poke=0x0030ACA0:0x40800100
PON_FUNC(0x000CC55C) BOOL CNP3::activateSoundMode(u32 id) {
    if (!m_isSetup)
        return FALSE;
    CSingleton<CNP3MiscMan>::create();
    return CSingleton<CNP3MiscMan>::s_instance->activateSoundMode(id);
}

// PON_TEST: conv=thiscall args=int,{0|1} ret=int poke=0x4F000104:{0|1|1} poke=0x0030ACA0:0x40800100
PON_FUNC(0x000CC577) BOOL CNP3::deactivateSoundMode(u32 id, BOOL all) {
    if (!m_isSetup)
        return FALSE;
    CSingleton<CNP3MiscMan>::create();
    return CSingleton<CNP3MiscMan>::s_instance->deactivateSoundMode(id, all);
}

// Reads the lipsync data of a playing preset instance's sound (from the
// lipsync index) through the dialog batch file.
// PON_TEST: conv=thiscall args={0|3},{1|5},ptr,int,ptr,int,int ret=int seeds=256 poke=0x4F000104:{0|1|1|1|1}
// PON_TEST: stub=0x000C9F2E:{0|1|1|1|1} out=0x000C9F2E:1:0x40500100 poke=0x40500164:{-1|4}
// PON_TEST: poke=0x4050010C:{0x10002|0x10005|3} stub=0x000C9EF8:{0|1|1|1}
// PON_TEST: poke=0x4F00011C:0x40600000 poke=0x40600000:{0|4|8} poke=0x40600004:0x40610000
// PON_TEST: poke=0x40610008:{-1|0x1200} poke=0x4061000C:0x3400 poke=0x4F000514:{7|9}
// PON_TEST: poke=0x002EB708:0x40800100 stub=0x000F5365:{0|1}
PON_FUNC(0x000CC592) BOOL CNP3::loadLipsyncData(s32 handle, u8 priority, void* buffer, u32 size,
                                               CDiskManRequest::Callback callback, void* context, u32 userData) {
    CNP3PresetInstance* instance = NULL;
    if (!m_isSetup)
        return FALSE;
    if (!getPresetInstance(handle, &instance)) {
        RimTrace("CNP3::loadLipsyncData():  Failed to get Preset instance with handle %i!\n", handle);
        return FALSE;
    }
    CNP3Preset* preset;
    if (!getPreset(instance->m_presetIndex, &preset)) {
        RimTrace("CNP3::loadLipsyncData():  Failed to get Preset with handle %i!\n", instance->m_presetIndex);
        return FALSE;
    }
    u32 id = instance->m_soundId;
    if (id >= m_lipsyncIndex->m_count || m_lipsyncIndex->m_entries[id].m_value == 0xFFFFFFFF) {
        RimTrace("CNP3::loadLipsyncData():  Lipsync data for Preset ID %i is not in WAD!\n", id);
        return FALSE;
    }
    CNP3IndexEntry* entry = &m_lipsyncIndex->m_entries[id];
    CSingleton<CDiskManFront>::create();
    if (!CSingleton<CDiskManFront>::s_instance->requestReadBatch(priority, m_lipsyncFile, entry->m_value, 0, buffer, size, 1,
                                                                 callback, context, userData, NULL)) {
        RimTrace("CNP3::loadLipsyncData():  Failed to request load of lipsync data!\n");
        return FALSE;
    }
    return TRUE;
}

// The global sample WAD: "Sound\NS<GLOBAL>_<version>.WAD" through the path
// conversion, unless the same file name exists in the utility region (Z:);
// captured for batch reads.
// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x002EF594:0x40700000 poke=0x407002E0:{0|2}
// PON_TEST: stub=0x00156FFD:{0x40720000} stub=0x0015700E:{0x40720000} stub=0x00157013:{0x40730000|0x40740000}
// PON_TEST: poke=0x40730000:0x6E756F53 poke=0x40730004:0x4E5C6564 poke=0x40730008:0x00412E53
// PON_TEST: poke=0x40740000:0x5753 poke=0x002EB708:0x40800100 stub=0x000F525B:{0|1|1|1}
// PON_TEST: out=0x000F525B:1:{-1|0x1000} stub=0x000F4AFE:{0|1} deref=0x000F525B:0:0x60
PON_FUNC(0x000CC65A) BOOL CNP3::figureFilenameWADSampleGlobal() {
    char* name = m_sampleWadName;
    strcpy(name, NP3_ConvertPath_00157013(figureFilename("Sound\\NS", "WAD", 1, NP3_LANGUAGE_GLOBAL)));
    char utility[0x60] = {0};
    u32 size = 0xFFFFFFFF;
    sprintf(utility, "Z:\\%s", strrchr(name, '\\') + 1);
    CSingleton<CDiskManFront>::create();
    if (!CSingleton<CDiskManFront>::s_instance->getFileSize(utility, &size)) {
        RimTrace("CNP3::figureFilenameWADSampleGlobal():  Failed to find size of file %s!\n", utility);
        return FALSE;
    }
    if (size != 0xFFFFFFFF) {
        RimTrace("CNP3::figureFilenameWADSampleGlobal():  Global Sample WAD discovered in Utility Region (Z:) and will be used!\n");
        strcpy(name, utility);
    }
    CSingleton<CDiskManFront>::create();
    if (!CSingleton<CDiskManFront>::s_instance->captureFileBatch(name, 0, FALSE, &m_sampleFile, NULL)) {
        RimTrace("CNP3::figureFilenameWADSampleGlobal():  Failed to capture %s!\n", name);
        return FALSE;
    }
    return TRUE;
}

// Reads a WAD index file: its entry count, then the entries; *outUsed counts
// the entries that are not -1. On a failed entry read the index is freed (with
// `delete[]`, as the original does for this single object).
// PON_TEST: conv=thiscall args=0x40000100,str:common\Sound\NP,{0|0x40100100} ret=int seeds=128
// PON_TEST: poke=0x002EB708:0x40800100 stub=0x000F5044:{0|1|1|0} out=0x000F5044:4:{0|3|5}
// PON_TEST: poke=0x40000100:{0|0x40300100} poke=0x40300104:0x40310000 poke=0x40310000:{-1|5} poke=0x40310004:{3|-1}
// PON_TEST: poke=0x40310008:{-1|7} poke=0x4031000C:9 poke=0x40310010:-1
PON_FUNC(0x000CC739) BOOL CNP3::loadIndex(CNP3Index** index, const char* name, u32* outUsed) {
    u32 count = 0;
    u32 used = 0;
    BOOL result = FALSE;
    CSingleton<CDiskManFront>::create();
    if (!CSingleton<CDiskManFront>::s_instance->requestRead(10, name, 0, 0, &count, 4, 0, NULL, NULL, 0, NULL, TRUE, 0)) {
        RimTrace("CNP3::loadIndex():  Could not load index size!\n");
        return FALSE;
    }
    NP3New(*index, 0);
    (*index)->m_count = count;
    NP3New((*index)->m_entries, count);
    CSingleton<CDiskManFront>::create();
    if (CSingleton<CDiskManFront>::s_instance->requestRead(10, name, 4, 0, (*index)->m_entries, count * 4, 0, NULL, NULL, 0,
                                                            NULL, TRUE, 0)) {
        CNP3IndexEntry* entry = (*index)->m_entries;
        for (u32 n = count; n != 0; n--, entry++) {
            if (entry->m_value != 0xFFFFFFFF)
                used++;
        }
        result = TRUE;
    } else {
        RimTrace("CNP3::loadIndex():  Could not load index entries!\n");
        NP3Delete((*index)->m_entries, TRUE);
        NP3Delete(*index, TRUE);
    }
    if (outUsed)
        *outUsed = used;
    return result;
}

// The sample / lipsync indices are allocated once (0x4000 entries) by setup();
// every entry is reset to -1 before the read.
// PON_TEST: conv=thiscall args=str:Sound\NS,{0|0x40100100} ret=int seeds=128
// PON_TEST: poke=0x002EB708:0x40800100 stub=0x000F5044:{0|1|1|0} out=0x000F5044:4:{0|3|5}
// PON_TEST: poke=0x4F000118:0x40300100 poke=0x40300104:0x40310000
PON_FUNC(0x000CC833) BOOL CNP3::loadIndexSamples(const char* name, u32* outUsed) {
    u32 used = 0;
    u32 count = 0;
    BOOL result = FALSE;
    CSingleton<CDiskManFront>::create();
    if (!CSingleton<CDiskManFront>::s_instance->requestRead(10, name, 0, 0, &count, 4, 0, NULL, NULL, 0, NULL, TRUE, 0)) {
        RimTrace("CNP3::loadIndexSamples():  Could not load index size!\n");
        return FALSE;
    }
    m_sampleIndex->m_count = count;
    for (u32 offset = 0; offset < 0x10000; offset += 4)
        *(u32*)((u8*)m_sampleIndex->m_entries + offset) = 0xFFFFFFFF;
    CSingleton<CDiskManFront>::create();
    if (CSingleton<CDiskManFront>::s_instance->requestRead(10, name, 4, 0, m_sampleIndex->m_entries, count * 4, 0, NULL, NULL,
                                                            0, NULL, TRUE, 0)) {
        CNP3IndexEntry* entry = m_sampleIndex->m_entries;
        for (u32 n = count; n != 0; n--, entry++) {
            if (entry->m_value != 0xFFFFFFFF)
                used++;
        }
        result = TRUE;
    } else {
        RimTrace("CNP3::loadIndexSamples():  Could not load index entries!\n");
    }
    if (outUsed)
        *outUsed = used;
    return result;
}

// PON_TEST: conv=thiscall args=str:Sound\NL,{0|0x40100100} ret=int seeds=128
// PON_TEST: poke=0x002EB708:0x40800100 stub=0x000F5044:{0|1|1|0} out=0x000F5044:4:{0|3|5}
// PON_TEST: poke=0x4F00011C:0x40300100 poke=0x40300104:0x40310000
PON_FUNC(0x000CC916) BOOL CNP3::loadIndexLipsync(const char* name, u32* outUsed) {
    u32 used = 0;
    u32 count = 0;
    BOOL result = FALSE;
    CSingleton<CDiskManFront>::create();
    if (!CSingleton<CDiskManFront>::s_instance->requestRead(10, name, 0, 0, &count, 4, 0, NULL, NULL, 0, NULL, TRUE, 0)) {
        RimTrace("CNP3::loadIndexLipsync():  Could not load index size!\n");
        return FALSE;
    }
    m_lipsyncIndex->m_count = count;
    for (u32 offset = 0; offset < 0x10000; offset += 4)
        *(u32*)((u8*)m_lipsyncIndex->m_entries + offset) = 0xFFFFFFFF;
    CSingleton<CDiskManFront>::create();
    if (CSingleton<CDiskManFront>::s_instance->requestRead(10, name, 4, 0, m_lipsyncIndex->m_entries, count * 4, 0, NULL, NULL,
                                                            0, NULL, TRUE, 0)) {
        CNP3IndexEntry* entry = m_lipsyncIndex->m_entries;
        for (u32 n = count; n != 0; n--, entry++) {
            if (entry->m_value != 0xFFFFFFFF)
                used++;
        }
        result = TRUE;
    } else {
        RimTrace("CNP3::loadIndexLipsync():  Could not load index entries!\n");
    }
    if (outUsed)
        *outUsed = used;
    return result;
}

// PON_TEST: conv=thiscall args=int ret=int poke=0x4F000104:{0|1|1} poke=0x0030ACA8:0x40800100 stub=0x000E9BD0:{0|1}
PON_FUNC(0x000CC9F9) BOOL CNP3::releaseSample(u32 sample) {
    if (!m_isSetup)
        return FALSE;
    CSingleton<CAudioManFront>::create();
    if (!CSingleton<CAudioManFront>::s_instance->releaseWave(sample, FALSE)) {
        RimTrace("CNP3::releaseSample():  Failed to release Wave for Sample!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int,int ret=int poke=0x4F000104:{0|1|1} poke=0x0030ACA8:0x40800100 stub=0x000E9C36:{0|1}
PON_FUNC(0x000CCA2E) BOOL CNP3::removeSampleCallback(u32 a1, u32 a2) {
    if (!m_isSetup)
        return FALSE;
    CSingleton<CAudioManFront>::create();
    if (!CSingleton<CAudioManFront>::s_instance->removeSampleCallback(a1, a2)) {
        RimTrace("CNP3::removeSampleCallback():  Failed to remove Sample callback!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int poke=0x4F000104:{0|1|1} poke=0x0030ACA8:0x40800100 stub=0x000E9EBE:{0|1}
PON_FUNC(0x000CCA65) BOOL CNP3::releasePlayState(u32 playState) {
    if (!m_isSetup)
        return FALSE;
    CSingleton<CAudioManFront>::create();
    if (!CSingleton<CAudioManFront>::s_instance->releasePlayState(playState)) {
        RimTrace("CNP3::releasePlayState():  Failed to stop PlayState!\n");
        return FALSE;
    }
    return TRUE;
}

// Raises the resource budget on some checkpoints, then latches "memory low"
// once the audio manager uses more than the budget.
// PON_TEST: conv=thiscall args=ptr ret=int seeds=256 poke=0x4F000104:{0|1|1|1} poke=0x0030ACA8:0x40800100
// PON_TEST: poke=0x0030ACA4:0x40900100 poke=0x4090013C:{0x200000|0x200000|0x280000}
// PON_TEST: stub=0x000428FE:{7|10|0x24|0x2F|0x1A|0x1C|0x32|0x1B|0x35|0x12|9|0x3D|0xC|0x3A|0x39|0x11|0|8}
// PON_TEST: poke=0x40800184:{0x100000|0x240000|0x300000} poke=0x4F000508:{0|0|1}
PON_FUNC(0x000CCA98) BOOL CNP3::getIsMemoryLow(BOOL* out) {
    CSingleton<CAudioManFront>::create();
    CAudioManFront* audioMan = CSingleton<CAudioManFront>::s_instance;
    CSingleton<CNP3ResourceMan>::create();
    if (!m_isSetup)
        return FALSE;
    CNP3ResourceMan* resourceMan = CSingleton<CNP3ResourceMan>::s_instance;
    if (resourceMan->m_budget == 0x200000) {
        switch (SX2Game_CheckpointNumber_000428FE()) {
        case 7: case 10: case 0x24: case 0x2F: case 0x1A: case 0x1C: case 0x32: case 0x1B:
        case 0x35: case 0x12: case 9: case 0x3D: case 0xC: case 0x3A: case 0x39: case 0x11:
            resourceMan->m_budget = 0x280000;
            break;
        }
    }
    if (audioMan->m_memoryUsed > resourceMan->m_budget && m_memoryLow == 0)
        m_memoryLow = TRUE;
    *out = m_memoryLow;
    return TRUE;
}

// Points one of the audio manager's sources at a file: when the file is in the
// batch file, at the batch file (its offset is kept in m_sourceOffset);
// without a file, at the global sample WAD. Kind 4 means -1.
// PON_TEST: conv=thiscall args={0|3},str:a.wad,{0|4} ret=int seeds=128
// PON_TEST: stub=0x000C9ABF:{0x1234} stub=0x000C9B2E:{0|0x40300100} stub=0x000F596D:{0|0x40310000}
// PON_TEST: out=0x000F596D:1:{0x800|0x900} stub=0x00157013:{0x40320000} poke=0x0030ACA8:0x40800100
// PON_TEST: stub=0x000E9AE3:{0|1}
PON_FUNC(0x000CCB52) BOOL CNP3::setFilenameSource(u32 index, const char* name, s32 kind) {
    s32 source = kind == 4 ? -1 : kind;
    const char* file = name;
    SNP3BatchEntry_000C9B2E* entry = NP3Batch_Find_000C9B2E(NP3Batch_Hash_000C9ABF(name));
    if (entry) {
        u32 size = 0;
        u32 offset = 0;
        file = NP3Batch_GetLocation_000F596D(entry, &offset, &size);
        m_sourceOffset[index] = offset;
    } else {
        m_sourceOffset[index] = 0;
    }
    CSingleton<CAudioManFront>::create();
    BOOL ok;
    if (file)
        ok = CSingleton<CAudioManFront>::s_instance->setSourceFilename(index, NP3_ConvertPath_00157013(file), source);
    else
        ok = CSingleton<CAudioManFront>::s_instance->setSourceFilename(index, m_sampleWadName, source);
    if (!ok) {
        RimTrace("CNP3::setFilenameSource():  Failed to set source filename!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int stub=0x000CBFF7:{0|1} stub=0x000CBF9F:{0|1} stub=0x000CBF83:{0|1}
PON_FUNC(0x000CCC06) BOOL CNP3::unloadWAD() {
    unloadWADGroups();
    unloadWADSequences();
    unloadWADPresets();
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F0004A4:{0|3|11} stub=0x000C9D63:{0x40720000|0x40730000}
// PON_TEST: stub=0x000CC833:{0|1|1} stub=0x000CC916:{0|1}
PON_FUNC(0x000CCC21) BOOL CNP3::loadWADSamples() {
    if (!loadIndexSamples(figureFilename("Sound\\NS", "IDX", 1, m_language), NULL)) {
        RimTrace("CNP3::loadWADSamples():  Failed to load Sample index!\n");
        return FALSE;
    }
    if (!loadIndexLipsync(figureFilename("Sound\\NL", "IDX", 1, m_language), NULL)) {
        RimTrace("CNP3::loadWADSamples():  Failed to load lipsync index!\n");
        return FALSE;
    }
    return TRUE;
}

// The preset WAD: its index, the "loaded" / "listed" bit sets (one bit per
// id), and a batch handle: when the global sample WAD is larger than 100 MB the
// presets are read from it (from the offset m_40C, the size rounded to 100 MB
// units, halved), else from their own WAD.
// PON_TEST: conv=thiscall ret=int seeds=128 stub=0x000C9D63:{0x40720000|0x40730000|0x40740000}
// PON_TEST: stub=0x000CC739:{0|1|1|1} poke=0x4F000120:0x40300100 poke=0x40300100:{0|7|8|0x123}
// PON_TEST: poke=0x002EB708:0x40800100 stub=0x000F525B:{0|1|1|1} out=0x000F525B:1:{0x100|0x6400000|0x6400001|0x1F400001}
// PON_TEST: stub=0x000F4AFE:{0|1|1}
PON_FUNC(0x000CCC8A) BOOL CNP3::loadWADPresets() {
    u32 size = 0;
    if (!loadIndex(&m_presetIndex, figureFilename("common\\Sound\\NP", "IDX", 1, NP3_LANGUAGE_GLOBAL), NULL)) {
        RimTrace("CNP3::loadWADPresets():  Failed to load index!\n");
        return FALSE;
    }
    size = (m_presetIndex->m_count >> 3) + 1;
    NP3New(m_presetLoaded, size);
    memset(m_presetLoaded, 0, size);
    NP3New(m_presetListed, size);
    memset(m_presetListed, 0, size);
    CSingleton<CDiskManFront>::create();
    if (!CSingleton<CDiskManFront>::s_instance->getFileSize(m_sampleWadName, &size)) {
        RimTrace("CNP3::loadWADPresets():  Failed to get size of file %s!\n", m_sampleWadName);
        return FALSE;
    }
    BOOL ok;
    if (size <= 0x6400000) {
        m_40C = -1;
        CSingleton<CDiskManFront>::create();
        CDiskManFront* diskMan = CSingleton<CDiskManFront>::s_instance;
        ok = diskMan->captureFileBatch(figureFilename("common\\Sound\\NP", "WAD", 1, NP3_LANGUAGE_GLOBAL), 0, TRUE,
                                       &m_presetFile, NULL);
    } else {
        m_40C = ((size / 0x6400000 + 1) >> 1) * 0x6400000;
        CSingleton<CDiskManFront>::create();
        ok = CSingleton<CDiskManFront>::s_instance->captureFileBatch(m_sampleWadName, 0, FALSE, &m_presetFile, NULL);
    }
    if (!ok) {
        RimTrace("CNP3::loadWADPresets():  Failed to capture %s for batch loading!\n", m_sampleWadName);
        return FALSE;
    }
    return TRUE;
}

// The sequence WAD: index, sequences and their records (read whole).
// PON_TEST: conv=thiscall ret=int seeds=256 stub=0x000C9D63:{0x40720000|0x40730000|0x40740000}
// PON_TEST: stub=0x000CC739:{0|1|1|1|1} poke=0x4F000124:0x40300100 poke=0x40300100:{0|1|3}
// PON_TEST: poke=0x40300104:0x40310000 poke=0x40310000:{-1|0} poke=0x40310004:{4|-1} poke=0x40310008:8
// PON_TEST: poke=0x002EB708:0x40800100 stub=0x000F525B:{0|1|1|1|1} out=0x000F525B:1:{0x100|0x40}
// PON_TEST: stub=0x000CA684:{0} out=0x000CA684:0:0x40400100 stub=0x000C7D32:{0} out=0x000C7D32:0:0x40500000
// PON_TEST: stub=0x000F5044:{0|1|1|1} stub=0x000D76EA:{1|1|0|1} stub=0x000CBDEA:{1}
PON_FUNC(0x000CCDC4) BOOL CNP3::loadWADSequences() {
    u8* data = NULL;
    BOOL result = FALSE;
    u32 size = 0;
    u32 used;
    if (!loadIndex(&m_sequenceIndex, figureFilename("common\\Sound\\NQ", "IDX", 1, NP3_LANGUAGE_GLOBAL), &used)) {
        RimTrace("CNP3::loadWADSequences():  Failed to load index!\n");
        return FALSE;
    }
    CSingleton<CDiskManFront>::create();
    CDiskManFront* diskMan = CSingleton<CDiskManFront>::s_instance;
    if (!diskMan->getFileSize(figureFilename("common\\Sound\\NQ", "WAD", 1, NP3_LANGUAGE_GLOBAL), &size)) {
        RimTrace("CNP3::loadWADSequences():  Failed to get size of Sequence WAD file!\n");
        return FALSE;
    }
    m_numSequences = m_sequenceIndex->m_count;
    NP3New(m_sequences, m_numSequences);
    u32 bytes = size;
    NP3New(data, bytes);
    CSingleton<CDiskManFront>::create();
    diskMan = CSingleton<CDiskManFront>::s_instance;
    if (diskMan->requestRead(15, figureFilename("common\\Sound\\NQ", "WAD", 1, NP3_LANGUAGE_GLOBAL), 0, 0, data, bytes, 1,
                             NULL, NULL, 0, NULL, TRUE, 0)) {
        for (u16 i = 0; i < m_numSequences; i++) {
            u32 offset = m_sequenceIndex->m_entries[i].m_value;
            if (offset != 0xFFFFFFFF && !m_sequences[i].set(data + offset)) {
                RimTrace("CNP3::loadWADSequences():  Failed to set up Sequence!\n");
                goto done;
            }
        }
        result = TRUE;
    } else {
        RimTrace("CNP3::loadWADSequences():  Could not load Sequence WAD data!\n");
    }
done:
    NP3Delete(data, TRUE);
    unloadIndex(m_sequenceIndex);
    return result;
}

// The group WAD: index, groups and their records (64 bytes per used entry).
// PON_TEST: conv=thiscall ret=int seeds=256 stub=0x000C9D63:{0x40720000|0x40730000}
// PON_TEST: stub=0x000CC739:{0|1|1|1|1} out=0x000CC739:2:{0|2|3} poke=0x4F000128:0x40300100 poke=0x40300100:{0|1|3}
// PON_TEST: poke=0x40300104:0x40310000 poke=0x40310000:{-1|0} poke=0x40310004:{4|-1} poke=0x40310008:8
// PON_TEST: stub=0x000CA723:{0} out=0x000CA723:0:0x40400100 stub=0x000C7D32:{0} out=0x000C7D32:0:0x40500000
// PON_TEST: poke=0x002EB708:0x40800100 stub=0x000F5044:{0|1|1|1} stub=0x000D1AC9:{1|1|0|1} stub=0x000CBDEA:{1}
PON_FUNC(0x000CCF1D) BOOL CNP3::loadWADGroups() {
    u8* data = NULL;
    BOOL result = FALSE;
    u32 used = 0;
    if (!loadIndex(&m_groupIndex, figureFilename("common\\Sound\\NG", "IDX", 1, NP3_LANGUAGE_GLOBAL), &used)) {
        RimTrace("CNP3::loadWADGroups():  Failed to load index!\n");
        return FALSE;
    }
    m_numGroups = m_groupIndex->m_count;
    NP3New(m_groups, m_numGroups);
    u32 bytes = used << 6;
    NP3New(data, bytes);
    CSingleton<CDiskManFront>::create();
    CDiskManFront* diskMan = CSingleton<CDiskManFront>::s_instance;
    if (diskMan->requestRead(15, figureFilename("common\\Sound\\NG", "WAD", 1, NP3_LANGUAGE_GLOBAL), 0, 0, data, bytes, 1,
                             NULL, NULL, 0, NULL, TRUE, 0)) {
        for (u16 i = 0; i < m_numGroups; i++) {
            u32 offset = m_groupIndex->m_entries[i].m_value;
            if (offset != 0xFFFFFFFF && !m_groups[i].set(data + offset)) {
                RimTrace("CNP3::loadWADGroups():  Failed to set up Group!\n");
                goto done;
            }
        }
        result = TRUE;
    } else {
        RimTrace("CNP3::loadWADGroups():  Could not load Group WAD data!\n");
    }
done:
    NP3Delete(data, TRUE);
    unloadIndex(m_groupIndex);
    return result;
}

// The listener: the inverse of the camera matrix (viewport +0x238) gives the
// position (row 3, scaled by the distance scale), up (row 1) and front (minus
// row 2) vectors.
// PON_TEST: conv=thiscall ret=int poke=0x002EEC5C:0x40300000 poke=0x4F000114:{0x3F800000|0x40000000}
// PON_TEST: poke=0x0030ACA8:0x40800100 stub=0x000E9DC8:{0|1} execute=0x001101ED stub=0x00110941:{0|1}
// PON_TEST: deref=0x000E3B72:ecx:16 deref=0x000E9DC8:0:16 deref=0x000E9DC8:1:16 deref=0x000E9DC8:2:16
PON_FUNC(0x000CD03E) BOOL CNP3::updateListener() {
    CAudioManVector position;
    CAudioManVector up;
    CAudioManVector front;
    Mat4 m;
    m = g_np3Viewport_002EEC5C->m_camera;
    m.Invert();
    position.x = m.m[12];
    position.y = m.m[13];
    position.z = m.m[14];
    up.x = m.m[4];
    up.y = m.m[5];
    up.z = m.m[6];
    m.m[8] = 0.0f - m.m[8];
    m.m[9] = 0.0f - m.m[9];
    m.m[10] = 0.0f - m.m[10];
    front.x = m.m[8];
    front.y = m.m[9];
    front.z = m.m[10];
    position.scale(m_distanceScale, &position);
    CSingleton<CAudioManFront>::create();
    if (!CSingleton<CAudioManFront>::s_instance->setListener(&position, &up, &front)) {
        RimTrace("CNP3::updateListener():  Failed to set Listener stance!\n");
        return FALSE;
    }
    return TRUE;
}

// Instances that stopped playing (flag 0x100 clear) are removed.
// PON_TEST: conv=thiscall ret=int seeds=128 use=np3
// PON_TEST: stub=0x00013833:{-1|0|0} stub=0x00013F80:{2|-1} stub=0x00014878:{0x40500100|0x40600100}
// PON_TEST: poke=0x40500100:0x00290C2C poke=0x40600100:0x00290C2C poke=0x40500104:{0|0x100} poke=0x40600104:{0x100|0}
// PON_TEST: stub=0x000D7494:{1|1|0|1} stub=0x000CC1BA:{0|1}
PON_FUNC(0x000CD177) BOOL CNP3::updateSampleInstances() {
    CChain<CNP3SampleInstance>* instances = NP3_SAMPLE_INSTANCES();
    s32 i = instances->getFirst();
    while (i != -1) {
        CNP3SampleInstance* instance = (*instances)[i];
        if (!instance->update()) {
            RimTrace("CNP3::updateSampleInstances():  Failed to update Sample instance!\n");
            return FALSE;
        }
        s32 next = instances->getNext(i);
        if (!(instance->m_flags & 0x100))
            removeSampleInstance(i);
        i = next;
    }
    return TRUE;
}

// Rebalances both trains, updates the presets (all, or only the ones with flag
// 2) and removes the ones that are no longer set up.
// PON_TEST: conv=thiscall args={0|1} ret=int seeds=128 use=np3
// PON_TEST: stub=0x00013833:{-1|0|0} stub=0x000130FF:{2|-1} stub=0x00014878:{0x40500100|0x40600100}
// PON_TEST: poke=0x40500104:{0|1|2|3} poke=0x40600104:{3|2|1|0} stub=0x000D3E01:{1|1|0|1} stub=0x000CB43F:{0|1}
PON_FUNC(0x000CD1E2) BOOL CNP3::updatePresets(BOOL all) {
    m_presets.balance();
    m_graveyard.balance();
    CChain<CNP3Preset>* presets = NP3_PRESETS();
    s32 i = presets->getFirst();
    while (i != -1) {
        CNP3Preset* preset = (*presets)[i];
        if (!all || (u8)(preset->m_flags & 2) == 2) {
            if (!preset->update()) {
                RimTrace("CNP3::updatePresets():  Failed to update Preset!\n");
                return FALSE;
            }
        }
        s32 next = presets->getNext(i);
        if (!(preset->m_flags & 1))
            removePreset(i);
        i = next;
    }
    return TRUE;
}

// ==== CChain<unsigned short> / CChain<CNP3ResourceManRequest> (3/3) ==============================
// The member bodies come from ChainImpl.h. "chainU" / "chainR": a four-link chain
// at `this` (links at 0x4E000000, 0x0E / 0xD4 bytes apart; the request links
// carry their payload's vftable), "otherU" / "otherR" a second one at 0x4F800100.
// PON_FIXTURE chainU: poke=0x4F000100:0x0028CFDC poke=0x4F000104:{0|1|1|1|1} poke=0x4F000108:4 poke=0x4F00010C:{0|4|4|1}
// PON_FIXTURE chainU: poke=0x4F000110:{0x4E000000|0x4E000000|0x4E00000E|0} poke=0x4F000114:{0x4E00002A|0x4E00002A|0x4E000000|0} poke=0x4F000118:{0|0x4E000038}
// PON_FIXTURE chainU: poke=0x4F00011C:{0|2} poke=0x4F000120:0 poke=0x4F000124:0x4F000100 poke=0x4F000128:0x4E000000 poke=0x4F00012C:0 poke=0x4F000130:0 use=linksU
// PON_FIXTURE linksU: poke=0x4E00000C:{0x2000|0x3000|0x1000} poke=0x4E000000:0 poke=0x4E000004:0x4E00000E poke=0x4E000008:0x00000000
// PON_FIXTURE linksU: poke=0x4E00001A:{0x3000|0x1010|0x2000} poke=0x4E00000E:1 poke=0x4E000012:0x4E00001C poke=0x4E000016:0x4E000000
// PON_FIXTURE linksU: poke=0x4E000028:{0x1000|0x2010|0x4000} poke=0x4E00001C:2 poke=0x4E000020:0x4E00002A poke=0x4E000024:0x4E00000E
// PON_FIXTURE linksU: poke=0x4E000036:{0x1000|0x2050|0x4000} poke=0x4E00002A:3 poke=0x4E00002E:0x00000000 poke=0x4E000032:0x4E00001C
// PON_FIXTURE linksU: poke=0x4E000044:{0x5000|0x2000} poke=0x4E000038:4 poke=0x4E00003C:{0|0x4E000046} poke=0x4E000040:0
// PON_FIXTURE otherU: poke=0x4F800100:0x0028CFDC poke=0x4F800104:{1|1|1|0} poke=0x4F800108:4 poke=0x4F80010C:{4|4|4|3} poke=0x4F800110:0x4E800000 poke=0x4F800114:0x4E80002A
// PON_FIXTURE otherU: poke=0x4F800118:0 poke=0x4F80011C:{0|0|0|2} poke=0x4F800120:0 poke=0x4F800124:0x4F800100 poke=0x4F800128:0x4E800000 poke=0x4F80012C:0 poke=0x4F800130:0
// PON_FIXTURE otherU: poke=0x4E80000C:{0x1000|0x1000|0x3000} poke=0x4E800000:0 poke=0x4E800004:0x4E80000E poke=0x4E800008:0x00000000
// PON_FIXTURE otherU: poke=0x4E80001A:{0x2000|0x1010} poke=0x4E80000E:1 poke=0x4E800012:0x4E80001C poke=0x4E800016:0x4E800000
// PON_FIXTURE otherU: poke=0x4E800028:{0x1000|0x2010} poke=0x4E80001C:2 poke=0x4E800020:0x4E80002A poke=0x4E800024:0x4E80000E
// PON_FIXTURE otherU: poke=0x4E800036:{0x4000|0x2050} poke=0x4E80002A:3 poke=0x4E80002E:0x00000000 poke=0x4E800032:0x4E80001C
// PON_FIXTURE chainR: poke=0x4F000100:0x0028D01C poke=0x4F000104:{0|1|1|1|1} poke=0x4F000108:4 poke=0x4F00010C:{0|4|4|1}
// PON_FIXTURE chainR: poke=0x4F000110:{0x4E000000|0x4E000000|0x4E0000D4|0} poke=0x4F000114:{0x4E00027C|0x4E00027C|0x4E000000|0} poke=0x4F000118:{0|0x4E000350}
// PON_FIXTURE chainR: poke=0x4F00011C:{0|2} poke=0x4F000120:0 poke=0x4F000124:0x4F000100 poke=0x4F000128:0x4E000000 poke=0x4F00012C:0 poke=0x4F000130:0 use=linksR
// PON_FIXTURE linksR: poke=0x4E00000C:0x00290A10 poke=0x4E000000:0 poke=0x4E000004:0x4E0000D4 poke=0x4E000008:0x00000000
// PON_FIXTURE linksR: poke=0x4E0000E0:0x00290A10 poke=0x4E0000D4:1 poke=0x4E0000D8:0x4E0001A8 poke=0x4E0000DC:0x4E000000
// PON_FIXTURE linksR: poke=0x4E0001B4:0x00290A10 poke=0x4E0001A8:2 poke=0x4E0001AC:0x4E00027C poke=0x4E0001B0:0x4E0000D4
// PON_FIXTURE linksR: poke=0x4E000288:0x00290A10 poke=0x4E00027C:3 poke=0x4E000280:0x00000000 poke=0x4E000284:0x4E0001A8
// PON_FIXTURE linksR: poke=0x4E00035C:0x00290A10 poke=0x4E000350:4 poke=0x4E000354:{0|0x4E000424} poke=0x4E000358:0
// PON_FIXTURE otherR: poke=0x4F800100:0x0028D01C poke=0x4F800104:{1|1|1|0} poke=0x4F800108:4 poke=0x4F80010C:{4|4|4|3} poke=0x4F800110:0x4E800000 poke=0x4F800114:0x4E80027C
// PON_FIXTURE otherR: poke=0x4F800118:0 poke=0x4F80011C:{0|0|0|2} poke=0x4F800120:0 poke=0x4F800124:0x4F800100 poke=0x4F800128:0x4E800000 poke=0x4F80012C:0 poke=0x4F800130:0
// PON_FIXTURE otherR: poke=0x4E80000C:0x00290A10 poke=0x4E800000:0 poke=0x4E800004:0x4E8000D4 poke=0x4E800008:0x00000000
// PON_FIXTURE otherR: poke=0x4E8000E0:0x00290A10 poke=0x4E8000D4:1 poke=0x4E8000D8:0x4E8001A8 poke=0x4E8000DC:0x4E800000
// PON_FIXTURE otherR: poke=0x4E8001B4:0x00290A10 poke=0x4E8001A8:2 poke=0x4E8001AC:0x4E80027C poke=0x4E8001B0:0x4E8000D4
// PON_FIXTURE otherR: poke=0x4E800288:0x00290A10 poke=0x4E80027C:3 poke=0x4E800280:0x00000000 poke=0x4E800284:0x4E8001A8

// The out-of-line constructors / destructors the array forms pass by address.
extern "C" void CChainLink_u16_Ctor_000CDF1E();
PON_REF(0x000CDF1E, &CChainLink_u16_Ctor_000CDF1E);
extern "C" void CChain_u16_Ctor_000CFA79();
PON_REF(0x000CFA79, &CChain_u16_Ctor_000CFA79);
extern "C" void CChain_u16_Dtor_000CD82F();
PON_REF(0x000CD82F, &CChain_u16_Dtor_000CD82F);
extern "C" void CChainLink_ResourceManRequest_Ctor_000CE64B();
PON_REF(0x000CE64B, &CChainLink_ResourceManRequest_Ctor_000CE64B);
extern "C" void CChain_ResourceManRequest_Ctor_000CFD61();
PON_REF(0x000CFD61, &CChain_ResourceManRequest_Ctor_000CFD61);
extern "C" void CChain_ResourceManRequest_Dtor_000CDF2C();
PON_REF(0x000CDF2C, &CChain_ResourceManRequest_Dtor_000CDF2C);

// PON_TEST: conv=thiscall args={0|2|4|-1},ptr ret=int use=chainU execute=0x000CD86E
template <> PON_FUNC(0x000CD83A) BOOL CChain<u16>::get(u32 index, u16** out) const {
    return NP3ChainImpl::get(this, index, out);
}

// PON_TEST: conv=thiscall args={0|3|4|5|9|-1},ptr ret=int use=chainU
// PON_TEST: poke=0x4F000120:{0|0x4F800100|0x4F800100} poke=0x4F800108:{2|8} poke=0x4F800128:0x4E800000
template <> PON_FUNC(0x000CD86E) BOOL CChain<u16>::getLink(u32 index, CChainLink<u16>** out) const {
    return NP3ChainImpl::getLink(this, index, out);
}

// PON_TEST: conv=thiscall args={0|3|9} ret=ptr
template <> PON_FUNC(0x000CD8A6) u16* CChain<u16>::getElement(u32 index) {
    return NP3ChainImpl::getElement(this, index);
}

// PON_TEST: conv=thiscall args={0|3|4|5|9|-1} ret=ptr use=chainU
// PON_TEST: poke=0x4F000120:{0|0x4F800100|0x4F800100} poke=0x4F800108:{2|8} poke=0x4F800128:0x4E800000
// PON_TEST: poke=0x4F800120:{0|0x4F900100} poke=0x4F900108:{1|9} poke=0x4F900120:0 poke=0x4F900128:0x4E900000
template <> PON_FUNC(0x000CD8B5) CChainLink<u16>* CChain<u16>::getLinkFast(u32 index) const {
    return NP3ChainImpl::getLinkFast(this, index);
}

// PON_TEST: conv=thiscall args={-1|0|1|2|3|-1},{0|0x40100100} ret=int seeds=256 use=chainU execute=0x000CD86E
template <> PON_FUNC(0x000CD8D8) BOOL CChain<u16>::remove(s32 index, u16* out) {
    return NP3ChainImpl::remove(this, index, out);
}

// PON_TEST: conv=thiscall args={0|1|2|3},{-1|0|1|2|3|7} ret=int seeds=256 use=chainU execute=0x000CD86E
template <> PON_FUNC(0x000CDA05) BOOL CChain<u16>::move(s32 index, s32 before) {
    return NP3ChainImpl::move(this, index, before);
}

// PON_TEST: conv=thiscall args={0|1|2|3},{0|1|2|3|7} ret=int seeds=256 use=chainU execute=0x000CD86E
template <> PON_FUNC(0x000CDB4B) BOOL CChain<u16>::swap(s32 a, s32 b) {
    return NP3ChainImpl::swap(this, a, b);
}

// PON_TEST: conv=thiscall args=ptr,ptr,{1|0|-1},{-1|-1|0|2|9} ret=int seeds=256 use=chainU execute=0x000CD86E
// PON_TEST: poke=0x40000100:{0x1000|0x2000|0x4000|0x2050|0x5000}
template <> PON_FUNC(0x000CDC72) BOOL CChain<u16>::find(const u16* key, CChainLink<u16>** out, s32 direction, s32 start) {
    return NP3ChainImpl::find(this, key, out, direction, start);
}

// (argmask: a register save pushed before the first getCapacity() call.)
// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=int seeds=256 use=chainU use=otherU
// PON_TEST: execute=0x000CDDD9,0x00013833,0x000CD86E,0x000CDDF2 argmask=0x000CDDD9:0:0 argmask=0x000CDDD9:1:0
template <> PON_FUNC(0x000CDD03) BOOL CChain<u16>::operator==(const CChain<u16>& other) const {
    return NP3ChainImpl::equals(this, other);
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000108:{0|4|0x10} poke=0x4F000120:{0|0x4F800100} poke=0x4F800108:3 poke=0x4F800120:0
template <> PON_FUNC(0x000CDDD9) u32 CChain<u16>::getCapacity() const {
    return NP3ChainImpl::getCapacity(this);
}

// PON_TEST: conv=thiscall args={0|1|2|3|9} ret=int use=chainU execute=0x000CD86E
template <> PON_FUNC(0x000CDDF2) s32 CChain<u16>::getNext(s32 index) const {
    return NP3ChainImpl::getNext(this, index);
}

// PON_TEST: conv=thiscall args={0|1|4|0x100} ret=int use=instance use=getinst poke=0x4F000104:{0|1}
// PON_TEST: stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
template <> PON_FUNC(0x000CDE25) BOOL CChain<u16>::allocateLinks(u32 count) {
    return NP3ChainImpl::allocateLinks(this, count);
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100} argmask=0x000E6242:1:0
template <> PON_FUNC(0x000CDE87) void NP3New<CChainLink<u16> >(CChainLink<u16>*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CChainLink_u16_Ctor_000CDF1E, (void*)&NP3_NameAllocation_00023ECD);
}

// PON_TEST: conv=thiscall args={0|2|4|-1},ptr ret=int use=chainR execute=0x000CDF6B
template <> PON_FUNC(0x000CDF37) BOOL CChain<CNP3ResourceManRequest>::get(u32 index, CNP3ResourceManRequest** out) const {
    return NP3ChainImpl::get(this, index, out);
}

// PON_TEST: conv=thiscall args={0|3|4|5|9|-1},ptr ret=int use=chainR
// PON_TEST: poke=0x4F000120:{0|0x4F800100|0x4F800100} poke=0x4F800108:{2|8} poke=0x4F800128:0x4E800000
template <> PON_FUNC(0x000CDF6B) BOOL CChain<CNP3ResourceManRequest>::getLink(u32 index, CChainLink<CNP3ResourceManRequest>** out) const {
    return NP3ChainImpl::getLink(this, index, out);
}

// PON_TEST: conv=thiscall args={0|3|4|5|9|-1} ret=ptr use=chainR
// PON_TEST: poke=0x4F000120:{0|0x4F800100|0x4F800100} poke=0x4F800108:{2|8} poke=0x4F800128:0x4E800000
// PON_TEST: poke=0x4F800120:{0|0x4F900100} poke=0x4F900108:{1|9} poke=0x4F900120:0 poke=0x4F900128:0x4E900000
template <> PON_FUNC(0x000CDFA6) CChainLink<CNP3ResourceManRequest>* CChain<CNP3ResourceManRequest>::getLinkFast(u32 index) const {
    return NP3ChainImpl::getLinkFast(this, index);
}

// PON_TEST: conv=thiscall args={-1|0|1|2|3|-1},{0|0x40100100} ret=int seeds=256 use=chainR execute=0x000CDF6B
// PON_TEST: poke=0x40100100:0x00290A10
template <> PON_FUNC(0x000CDFCC) BOOL CChain<CNP3ResourceManRequest>::remove(s32 index, CNP3ResourceManRequest* out) {
    return NP3ChainImpl::remove(this, index, out);
}

// PON_TEST: conv=thiscall args={0|1|2|3},{-1|0|1|2|3|7} ret=int seeds=256 use=chainR execute=0x000CDF6B
template <> PON_FUNC(0x000CE0FE) BOOL CChain<CNP3ResourceManRequest>::move(s32 index, s32 before) {
    return NP3ChainImpl::move(this, index, before);
}

// PON_TEST: conv=thiscall args={0|1|2|3},{0|1|2|3|7} ret=int seeds=256 use=chainR execute=0x000CDF6B
template <> PON_FUNC(0x000CE244) BOOL CChain<CNP3ResourceManRequest>::swap(s32 a, s32 b) {
    return NP3ChainImpl::swap(this, a, b);
}

// PON_TEST: conv=thiscall args=ptr,ptr,{1|0|-1},{-1|-1|0|2|9} ret=int seeds=256 use=chainR execute=0x000CDF6B
// PON_TEST: stub=0x000F0919:{0|0|1}
template <> PON_FUNC(0x000CE36B) BOOL CChain<CNP3ResourceManRequest>::find(const CNP3ResourceManRequest* key, CChainLink<CNP3ResourceManRequest>** out,
                                                                          s32 direction, s32 start) {
    return NP3ChainImpl::find(this, key, out, direction, start);
}

// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=int seeds=256 use=chainR use=otherR
// PON_TEST: execute=0x000CE4E0,0x00013833,0x000CDF6B,0x000CE4F9 argmask=0x000CE4E0:0:0 argmask=0x000CE4E0:1:0
// PON_TEST: stub=0x000F0919:{1|1|0|1}
template <> PON_FUNC(0x000CE404) BOOL CChain<CNP3ResourceManRequest>::operator==(const CChain<CNP3ResourceManRequest>& other) const {
    return NP3ChainImpl::equals(this, other);
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000108:{0|4|0x10} poke=0x4F000120:{0|0x4F800100} poke=0x4F800108:3 poke=0x4F800120:0
template <> PON_FUNC(0x000CE4E0) u32 CChain<CNP3ResourceManRequest>::getCapacity() const {
    return NP3ChainImpl::getCapacity(this);
}

// PON_TEST: conv=thiscall args={0|1|2|3|9} ret=int use=chainR execute=0x000CDF6B
template <> PON_FUNC(0x000CE4F9) s32 CChain<CNP3ResourceManRequest>::getNext(s32 index) const {
    return NP3ChainImpl::getNext(this, index);
}

// PON_TEST: conv=thiscall args={0|1|4|0x100} ret=int use=instance use=getinst poke=0x4F000104:{0|1}
// PON_TEST: stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
template <> PON_FUNC(0x000CE52C) BOOL CChain<CNP3ResourceManRequest>::allocateLinks(u32 count) {
    return NP3ChainImpl::allocateLinks(this, count);
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100} argmask=0x000E6242:1:0
template <> PON_FUNC(0x000CE591) void NP3New<CChainLink<CNP3ResourceManRequest> >(CChainLink<CNP3ResourceManRequest>*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CChainLink_ResourceManRequest_Ctor_000CE64B, (void*)&CChainLink_ResourceManRequest_Dtor_000CAA7D);
}

// vftable slot 0.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4} poke=0x4F000100:0x0028CFDC
template <> PON_FUNC(0x000CE665) void* CChain<u16>::vectorDeletingDestructor(u32 flags) {
    return NP3ChainImpl::vectorDeletingDestructor(this, flags, (void*)&CChain_u16_Dtor_000CD82F);
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4} poke=0x4F000100:0x0028D01C
template <> PON_FUNC(0x000CE6B6) void* CChain<CNP3ResourceManRequest>::vectorDeletingDestructor(u32 flags) {
    return NP3ChainImpl::vectorDeletingDestructor(this, flags, (void*)&CChain_ResourceManRequest_Dtor_000CDF2C);
}

// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=ptr use=otherU
// PON_TEST: execute=0x00013833,0x000CDDF2,0x000CD86E,0x000CD83A poke=0x4F800104:{0|1|1}
// PON_TEST: stub=0x000CECA9:{0|1|1} poke=0x4F800100:0x0028CFDC poke=0x4F000100:0x0028CFDC argmask=0x00013833:0:0
template <> PON_FUNC(0x000CEC2F) CChain<u16>& CChain<u16>::operator=(const CChain<u16>& other) {
    return NP3ChainImpl::assign(this, other);
}

// PON_TEST: conv=thiscall args={1|2|4},{0|2|-2},ptr,ptr ret=int use=chainU poke=0x4F000104:{0|0|1}
// PON_TEST: stub=0x000CDE25:{0|1|1}
template <> PON_FUNC(0x000CECA9) BOOL CChain<u16>::setup(u32 count, u32 growBy, Compare less, Compare greater) {
    return NP3ChainImpl::setup(this, count, growBy, less, greater);
}

// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=ptr use=otherR
// PON_TEST: execute=0x00013833,0x000CE4F9,0x000CDF6B,0x000CDF37 poke=0x4F800104:{0|1|1}
// PON_TEST: stub=0x000CEDE0:{0|1|1} poke=0x4F800100:0x0028D01C poke=0x4F000100:0x0028D01C argmask=0x00013833:0:0
template <> PON_FUNC(0x000CED66) CChain<CNP3ResourceManRequest>& CChain<CNP3ResourceManRequest>::operator=(const CChain<CNP3ResourceManRequest>& other) {
    return NP3ChainImpl::assign(this, other);
}

// PON_TEST: conv=thiscall args={1|2|4},{0|2|-2},ptr,ptr ret=int use=chainR poke=0x4F000104:{0|0|1}
// PON_TEST: stub=0x000CE52C:{0|1|1}
template <> PON_FUNC(0x000CEDE0) BOOL CChain<CNP3ResourceManRequest>::setup(u32 count, u32 growBy, Compare less, Compare greater) {
    return NP3ChainImpl::setup(this, count, growBy, less, greater);
}

// vftable slot 7.
// PON_TEST: conv=thiscall args={0x40000100|0x4E00000C},{-1|-1|0|2|3|9},{0|0x40200100} ret=int seeds=256 use=chainU
// PON_TEST: stub=0x000CF8E4:{0|1|1|1} stub=0x00015BAC:{0|1|1|1} out=0x00015BAC:0:{0x4E000038|0x4E000038|0x4E000046}
// PON_TEST: execute=0x000CD86E poke=0x4E000046:5 poke=0x4E00004A:{0|0x4E00000E} poke=0x4E00004E:{0|0x4E00001C}
// PON_TEST: poke=0x40000100:{0x5000|0x1234}
template <> PON_FUNC(0x000CF7C1) BOOL CChain<u16>::add(const u16* data, s32 before, s32* outIndex) {
    return NP3ChainImpl::add(this, data, before, outIndex);
}

// PON_TEST: conv=thiscall ret=int seeds=256 use=chainU poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F00010C:{4|4|3|6} poke=0x4F00011C:{0|2|2|2} poke=0x4F000120:{0|0|0x4F800100}
// PON_TEST: execute=0x000CDDD9 stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
// PON_TEST: out=0x000CF9DA:0:0x4F900100 stub=0x000CECA9:{0|1|1} poke=0x4F80011C:{0|2}
// PON_TEST: poke=0x4F800104:1 poke=0x4F800108:2 poke=0x4F80010C:2 poke=0x4F800124:0x4F000100 poke=0x4F800120:0
// PON_TEST: poke=0x4F900108:{0|2} poke=0x4F900128:0x4E900000
template <> PON_FUNC(0x000CF8E4) BOOL CChain<u16>::grow() {
    return NP3ChainImpl::grow(this);
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100} argmask=0x000E6242:1:0
template <> PON_FUNC(0x000CF9DA) void NP3New<CChain<u16> >(CChain<u16>*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CChain_u16_Ctor_000CFA79, (void*)&CChain_u16_Dtor_000CD82F);
}

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000CFA79) CChain<u16>::CChain() {
    NP3ChainImpl::construct(this);
}

// vftable slot 7.
// PON_TEST: conv=thiscall args={0x40000100|0x4E00000C},{-1|-1|0|2|3|9},{0|0x40200100} ret=int seeds=256 use=chainR
// PON_TEST: stub=0x000CFBC3:{0|1|1|1} stub=0x00015BAC:{0|1|1|1} out=0x00015BAC:0:{0x4E000350|0x4E000350|0x4E000424}
// PON_TEST: execute=0x000CDF6B poke=0x4E000424:5 poke=0x4E000428:{0|0x4E0000D4} poke=0x4E00042C:{0|0x4E0001A8}
// PON_TEST: stub=0x00015ECE:{0|1|1|1}
template <> PON_FUNC(0x000CFAA8) BOOL CChain<CNP3ResourceManRequest>::add(const CNP3ResourceManRequest* data, s32 before, s32* outIndex) {
    return NP3ChainImpl::add(this, data, before, outIndex);
}

// PON_TEST: conv=thiscall ret=int seeds=256 use=chainR poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F00010C:{4|4|3|6} poke=0x4F00011C:{0|2|2|2} poke=0x4F000120:{0|0|0x4F800100}
// PON_TEST: execute=0x000CE4E0 stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
// PON_TEST: out=0x000CFCC2:0:0x4F900100 stub=0x000CEDE0:{0|1|1} poke=0x4F80011C:{0|2}
// PON_TEST: poke=0x4F800104:1 poke=0x4F800108:2 poke=0x4F80010C:2 poke=0x4F800124:0x4F000100 poke=0x4F800120:0
// PON_TEST: poke=0x4F900108:{0|2} poke=0x4F900128:0x4E900000
template <> PON_FUNC(0x000CFBC3) BOOL CChain<CNP3ResourceManRequest>::grow() {
    return NP3ChainImpl::grow(this);
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100} argmask=0x000E6242:1:0
template <> PON_FUNC(0x000CFCC2) void NP3New<CChain<CNP3ResourceManRequest> >(CChain<CNP3ResourceManRequest>*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CChain_ResourceManRequest_Ctor_000CFD61, (void*)&CChain_ResourceManRequest_Dtor_000CDF2C);
}

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000CFD61) CChain<CNP3ResourceManRequest>::CChain() {
    NP3ChainImpl::construct(this);
}

// ==== CTrain<CNP3Preset> / CTrain<CNP3PresetData> =================================================
// Bodies as Heap.cpp's CTrain<CHeapRecord> instance, except that getPredecessor
// inlines getRightmost (and is one folded body for both instances, like the
// rotations and insertNode, which every CTrain instance shares).

namespace np3Train {
#define NP3_TRAIN_INLINE inline __attribute__((always_inline))

template <class T>
NP3_TRAIN_INLINE void construct(CTrain<T>* self) {
    self->m_trainSetup = 0;
    self->m_nodes = NULL;
    self->m_keyLess = NULL;
    self->m_keyGreater = NULL;
    self->m_treeRoot = NULL;
}

template <class T>
NP3_TRAIN_INLINE BOOL allocateLinks(CTrain<T>* self, u32 count) {
    if (!self->CChain<T>::allocateLinks(count))
        return FALSE;
    BOOL possible = FALSE;
    CHeap::getIsAllocationPossible(count * sizeof(CTrainLink<T>) + 4, &possible);
    if (!possible)
        return FALSE;
    NP3New(self->m_nodes, count);
    if (!CHeap::s_heap || !CHeap::getInstance()->m_isSetup)
        NP3_NameAllocation_00023ECD(self->m_nodes, "CTrainLinks");
    return TRUE;
}

template <class T>
NP3_TRAIN_INLINE BOOL shutdown(CTrain<T>* self) {
    self->CChain<T>::shutdown();
    NP3Delete(self->m_nodes, TRUE);
    self->m_unbalanced = 0;
    self->m_keyLess = NULL;
    self->m_keyGreater = NULL;
    self->m_treeRoot = NULL;
    self->m_trainSetup = 0;
    return TRUE;
}

template <class T>
NP3_TRAIN_INLINE BOOL remove(CTrain<T>* self, s32 index, T* out) {
    if (!self->m_trainSetup)
        return FALSE;
    if (index == -1) {
        self->clearNodes(self->m_treeRoot);
    } else {
        CTrainLink<T>* node = &self->m_nodes[index];
        if (!self->removeNode(node))
            return FALSE;
        node->m_link = NULL;
    }
    return self->CChain<T>::remove(index, out) != 0;
}

template <class T>
NP3_TRAIN_INLINE BOOL clearNodes(CTrain<T>* self, CTrainLink<T>* node) {
    if (node->m_left) {
        self->clearNodes(node->m_left);
        node->m_left = NULL;
    }
    if (node->m_right) {
        self->clearNodes(node->m_right);
        node->m_right = NULL;
    }
    if (node == self->m_treeRoot)
        self->m_treeRoot = NULL;
    else
        node->m_parent = NULL;
    return TRUE;
}

// Unlinks a node from the tree; a node with two children is replaced by its
// in-order predecessor.
template <class T>
NP3_TRAIN_INLINE BOOL removeNode(CTrain<T>* self, CTrainLink<T>* node) {
    CTrainLink<T>* child;
    if (node->m_left == NULL) {
        if (node->m_right == NULL) {
            if (node == self->m_treeRoot)
                self->m_treeRoot = NULL;
            else if (node == node->m_parent->m_left)
                node->m_parent->m_left = NULL;
            else
                node->m_parent->m_right = NULL;
            node->m_parent = NULL;
            return TRUE;
        }
        child = node->m_right;
    } else if (node->m_right != NULL) {
        CTrainLink<T>* pred = NULL;
        self->getPredecessor(node, &pred);
        self->removeNode(pred);
        if (node->m_left)
            node->m_left->m_parent = pred;
        if (node->m_right)
            node->m_right->m_parent = pred;
        if (node->m_parent) {
            if (node == node->m_parent->m_left)
                node->m_parent->m_left = pred;
            else
                node->m_parent->m_right = pred;
        }
        pred->m_parent = node->m_parent;
        pred->m_left = node->m_left;
        pred->m_right = node->m_right;
        if (node == self->m_treeRoot)
            self->m_treeRoot = pred;
        else
            node->m_parent = NULL;
        node->m_left = NULL;
        node->m_right = NULL;
        return TRUE;
    } else {
        child = node->m_left;
    }
    if (node == self->m_treeRoot) {
        child->m_parent = NULL;
        self->m_treeRoot = child;
    } else {
        if (node == node->m_parent->m_left)
            node->m_parent->m_left = child;
        else
            node->m_parent->m_right = child;
        child->m_parent = node->m_parent;
    }
    node->m_left = NULL;
    node->m_right = NULL;
    node->m_parent = NULL;
    return TRUE;
}

template <class T>
NP3_TRAIN_INLINE BOOL setup(CTrain<T>* self, u32 count, typename CTrain<T>::Compare keyLess,
                            typename CTrain<T>::Compare keyGreater, typename CTrain<T>::Compare less,
                            typename CTrain<T>::Compare greater) {
    BOOL result = FALSE;
    if (self->m_trainSetup == 1)
        return TRUE;
    if (!self->CChain<T>::setup(count, 0, less, greater)) {
        self->shutdown();
    } else {
        self->m_unbalanced = 0;
        self->m_treeRoot = NULL;
        self->m_keyLess = keyLess;
        self->m_keyGreater = keyGreater;
        self->m_trainSetup = 1;
        result = TRUE;
    }
    return result;
}

template <class T>
NP3_TRAIN_INLINE CTrain<T>& assign(CTrain<T>* self, const CTrain<T>& other) {
    if (self != &other) {
        self->shutdown();
        self->CChain<T>::operator=(other);
        if (other.m_trainSetup == 1 &&
            self->setup(other.getCapacity(), other.m_keyLess, other.m_keyGreater, other.m_less, other.m_greater) == 1)
            self->m_unbalanced = other.m_unbalanced;
    }
    return *self;
}

// Adds the element to the chain, then its node to the tree; when the node
// cannot be placed the element is removed again (through the vftable).
template <class T>
NP3_TRAIN_INLINE BOOL add(CTrain<T>* self, const T* data, s32 before, s32* outIndex) {
    BOOL result = FALSE;
    s32 index = -1;
    CChainLink<T>* link = NULL;
    if (!self->m_trainSetup || !self->CChain<T>::add(data, before, &index))
        return FALSE;
    if (self->getLink(index, &link)) {
        CTrainLink<T>* node = &self->m_nodes[index];
        node->m_link = link;
        if (self->insertNode(node)) {
            result = TRUE;
            if (outIndex)
                *outIndex = index;
            return result;
        }
    }
    CChain<T>* chain = self;
    chain->remove(index, NULL);
    return result;
}

#undef NP3_TRAIN_INLINE
}  // namespace np3Train

// "trainP" / "trainD": a train at `this` (CTrain<CNP3Preset> / <CNP3PresetData>
// vftable) over the chain fixtures "chainPR2" / "chainPD2" below, whose tree
// (nodes at 0x4D000000, stride 0x10, node i for link i) has node 1 at the root,
// node 0 its left child (children 5, 6 optional), node 2 its right child
// (children 4, 3 optional); the keys are the real comparators.
// PON_FIXTURE trainP: poke=0x4F000100:0x0028CF44 poke=0x4F000104:{0|1|1|1|1} poke=0x4F000108:7 poke=0x4F00010C:{0|4|4|1}
// PON_FIXTURE trainP: poke=0x4F000110:0x4E000000 poke=0x4F000114:0x4E000264 poke=0x4F000118:{0|0x4E000330}
// PON_FIXTURE trainP: poke=0x4F00011C:0 poke=0x4F000120:0 poke=0x4F000124:0x4F000100 poke=0x4F000128:0x4E000000
// PON_FIXTURE trainP: poke=0x4F00012C:0x000CAB8F poke=0x4F000130:0x000CABA4 poke=0x4F000134:{0|1|1|1} poke=0x4F000138:{0|1}
// PON_FIXTURE trainP: poke=0x4F00013C:{0x4D000010|0x4D000010|0x4D000020|0} poke=0x4F000140:0x4D000000
// PON_FIXTURE trainP: poke=0x4F000144:0x000CAB8F poke=0x4F000148:0x000CABA4 use=nodesP
// PON_FIXTURE nodesP: poke=0x4D000000:0x4D000010 poke=0x4D000004:{0|0x4D000050} poke=0x4D000008:{0|0x4D000060} poke=0x4D00000C:0x4E000000
// PON_FIXTURE nodesP: poke=0x4D000010:0 poke=0x4D000014:0x4D000000 poke=0x4D000018:{0x4D000020|0x4D000020|0} poke=0x4D00001C:0x4E0000CC
// PON_FIXTURE nodesP: poke=0x4D000020:0x4D000010 poke=0x4D000024:{0|0x4D000040} poke=0x4D000028:{0x4D000030|0} poke=0x4D00002C:0x4E000198
// PON_FIXTURE nodesP: poke=0x4D000030:0x4D000020 poke=0x4D000034:0 poke=0x4D000038:0 poke=0x4D00003C:0x4E000264
// PON_FIXTURE nodesP: poke=0x4D000040:0x4D000020 poke=0x4D000044:0 poke=0x4D000048:0 poke=0x4D00004C:0x4E000330
// PON_FIXTURE nodesP: poke=0x4D000050:0x4D000000 poke=0x4D000054:0 poke=0x4D000058:0 poke=0x4D00005C:0x4E0003FC
// PON_FIXTURE nodesP: poke=0x4D000060:0x4D000000 poke=0x4D000064:0 poke=0x4D000068:0 poke=0x4D00006C:0x4E0004C8
// PON_FIXTURE nodesP: poke=0x4E000018:0x20 poke=0x4E0000E4:0x40 poke=0x4E0001B0:0x60 poke=0x4E00027C:0x80
// PON_FIXTURE nodesP: poke=0x4E000348:0x50 poke=0x4E000414:0x10 poke=0x4E0004E0:0x30
// PON_FIXTURE trainD: poke=0x4F000100:0x0028CF94 poke=0x4F000104:{0|1|1|1|1} poke=0x4F000108:7 poke=0x4F00010C:{0|4|4|1}
// PON_FIXTURE trainD: poke=0x4F000110:0x4E000000 poke=0x4F000114:0x4E000054 poke=0x4F000118:{0|0x4E000070}
// PON_FIXTURE trainD: poke=0x4F00011C:0 poke=0x4F000120:0 poke=0x4F000124:0x4F000100 poke=0x4F000128:0x4E000000
// PON_FIXTURE trainD: poke=0x4F00012C:0x000CAB69 poke=0x4F000130:0x000CAB7C poke=0x4F000134:{0|1|1|1} poke=0x4F000138:{0|1}
// PON_FIXTURE trainD: poke=0x4F00013C:{0x4D000010|0x4D000010|0x4D000020|0} poke=0x4F000140:0x4D000000
// PON_FIXTURE trainD: poke=0x4F000144:0x000CAB69 poke=0x4F000148:0x000CAB7C use=nodesD
// PON_FIXTURE nodesD: poke=0x4D000000:0x4D000010 poke=0x4D000004:{0|0x4D000050} poke=0x4D000008:{0|0x4D000060} poke=0x4D00000C:0x4E000000
// PON_FIXTURE nodesD: poke=0x4D000010:0 poke=0x4D000014:0x4D000000 poke=0x4D000018:{0x4D000020|0x4D000020|0} poke=0x4D00001C:0x4E00001C
// PON_FIXTURE nodesD: poke=0x4D000020:0x4D000010 poke=0x4D000024:{0|0x4D000040} poke=0x4D000028:{0x4D000030|0} poke=0x4D00002C:0x4E000038
// PON_FIXTURE nodesD: poke=0x4D000030:0x4D000020 poke=0x4D000034:0 poke=0x4D000038:0 poke=0x4D00003C:0x4E000054
// PON_FIXTURE nodesD: poke=0x4D000040:0x4D000020 poke=0x4D000044:0 poke=0x4D000048:0 poke=0x4D00004C:0x4E000070
// PON_FIXTURE nodesD: poke=0x4D000050:0x4D000000 poke=0x4D000054:0 poke=0x4D000058:0 poke=0x4D00005C:0x4E00008C
// PON_FIXTURE nodesD: poke=0x4D000060:0x4D000000 poke=0x4D000064:0 poke=0x4D000068:0 poke=0x4D00006C:0x4E0000A8
// PON_FIXTURE nodesD: poke=0x4E00000C:0x20 poke=0x4E000028:0x40 poke=0x4E000044:0x60 poke=0x4E000060:0x80
// PON_FIXTURE nodesD: poke=0x4E00007C:0x50 poke=0x4E000098:0x10 poke=0x4E0000B4:0x30

// The constructor the node array form passes (folded with another instance's).
extern "C" void CTrainLink_Ctor_000E694E();
PON_REF(0x000E694E, &CTrainLink_Ctor_000E694E);

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000CD26F) CTrain<CNP3Preset>::CTrain() {
    np3Train::construct(this);
}

// PON_TEST: conv=thiscall args={0|1|4|0x100} ret=int use=instance use=getinst poke=0x4F000104:{0|1}
// PON_TEST: stub=0x00013132:{0|1|1} stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
template <> PON_FUNC(0x000CD292) BOOL CTrain<CNP3Preset>::allocateLinks(u32 count) {
    return np3Train::allocateLinks(this, count);
}

// (One body for every CTrainLink<T>: all are 0x10 bytes.)
// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100} argmask=0x000E6242:1:0
template <> PON_FUNC(0x000CD300) void NP3New<CTrainLink<CNP3Preset> >(CTrainLink<CNP3Preset>*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CTrainLink_Ctor_000E694E, (void*)&NP3_NameAllocation_00023ECD);
}

// PON_TEST: conv=thiscall ret=int use=trainP
template <> PON_FUNC(0x000CD399) BOOL CTrain<CNP3Preset>::shutdown() {
    return np3Train::shutdown(this);
}

// PON_TEST: conv=thiscall args={-1|0|1|2|3},{0|0x40100100} ret=int use=trainP stub=0x000CD457:{0|1|1}
template <> PON_FUNC(0x000CD3C2) BOOL CTrain<CNP3Preset>::remove(s32 index, CNP3Preset* out) {
    return np3Train::remove(this, index, out);
}

// PON_TEST: conv=thiscall args={0x4D000000|0x4D000010|0x4D000020} ret=int use=trainP
template <> PON_FUNC(0x000CD415) BOOL CTrain<CNP3Preset>::clearNodes(CTrainLink<CNP3Preset>* node) {
    return np3Train::clearNodes(this, node);
}

// PON_TEST: conv=thiscall args={0x4D000000|0x4D000010|0x4D000020|0x4D000030|0x4D000040|0x4D000050} ret=int seeds=256 use=trainP
// PON_TEST: poke=0x4D000014:{0x4D000000|0|0x4D000000} execute=0x000CD550
template <> PON_FUNC(0x000CD457) BOOL CTrain<CNP3Preset>::removeNode(CTrainLink<CNP3Preset>* node) {
    return np3Train::removeNode(this, node);
}

// In-order predecessor (the rightmost node of the left subtree, else the first
// ancestor whose right subtree holds the node). One body for both instances.
// PON_TEST: conv=thiscall args={0x4D000000|0x4D000010|0x4D000020|0x4D000030},ptr ret=int use=nodesP seeds=128
// PON_TEST: poke=0x4D000004:{0|0|0x4D000030} poke=0x4D000000:{0x4D000010|0x4D000020|0} poke=0x4D000038:{0|0x4D000040}
template <> PON_FUNC(0x000CD550) BOOL CTrain<CNP3Preset>::getPredecessor(CTrainLink<CNP3Preset>* node, CTrainLink<CNP3Preset>** out) {
    if (node->m_left) {
        CTrainLink<CNP3Preset>* n = node->m_left;
        while (n->m_right)
            n = n->m_right;
        *out = n;
        return TRUE;
    }
    for (;;) {
        CTrainLink<CNP3Preset>* parent = node->m_parent;
        if (!parent) {
            *out = NULL;
            return TRUE;
        }
        if (node == parent->m_right) {
            *out = parent;
            return TRUE;
        }
        node = parent;
    }
}

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000CD588) CTrain<CNP3PresetData>::CTrain() {
    np3Train::construct(this);
}

// Tree search by key (the halfword id), keyGreater going right; the original
// tests isEmpty() (out of line) first.
// PON_TEST: conv=thiscall args=ptr,ptr,int,int ret=int seeds=256 use=trainD execute=0x000CA874,0x000CAB7C
// PON_TEST: poke=0x40000100:{0x10|0x20|0x30|0x40|0x45|0x80|0x90}
template <> PON_FUNC(0x000CD5AB) BOOL CTrain<CNP3PresetData>::find(const CNP3PresetData* key, CChainLink<CNP3PresetData>** out,
                                                                  s32 direction, s32 start) {
    *out = NULL;
    if (!this->isEmpty()) {
        CTrainLink<CNP3PresetData>* node = m_treeRoot;
        while (node) {
            CNP3PresetData* data = &node->m_link->m_data;
            if (m_keyGreater(key, data) == 1)
                node = node->m_right;
            else if (data->m_id == key->m_id)
                break;
            else
                node = node->m_left;
        }
        if (node)
            *out = node->m_link;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|4|0x100} ret=int use=instance use=getinst poke=0x4F000104:{0|1}
// PON_TEST: stub=0x0001387D:{0|1|1} stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
template <> PON_FUNC(0x000CD60A) BOOL CTrain<CNP3PresetData>::allocateLinks(u32 count) {
    return np3Train::allocateLinks(this, count);
}

// PON_TEST: conv=thiscall ret=int use=trainD
template <> PON_FUNC(0x000CD678) BOOL CTrain<CNP3PresetData>::shutdown() {
    return np3Train::shutdown(this);
}

// PON_TEST: conv=thiscall args={-1|0|1|2|3},{0|0x40100100} ret=int use=trainD stub=0x000CD736:{0|1|1}
template <> PON_FUNC(0x000CD6A1) BOOL CTrain<CNP3PresetData>::remove(s32 index, CNP3PresetData* out) {
    return np3Train::remove(this, index, out);
}

// PON_TEST: conv=thiscall args={0x4D000000|0x4D000010|0x4D000020} ret=int use=trainD
template <> PON_FUNC(0x000CD6F4) BOOL CTrain<CNP3PresetData>::clearNodes(CTrainLink<CNP3PresetData>* node) {
    return np3Train::clearNodes(this, node);
}

// PON_TEST: conv=thiscall args={0x4D000000|0x4D000010|0x4D000020|0x4D000030|0x4D000040|0x4D000050} ret=int seeds=256 use=trainD
// PON_TEST: poke=0x4D000014:{0x4D000000|0|0x4D000000} execute=0x000CD550
template <> PON_FUNC(0x000CD736) BOOL CTrain<CNP3PresetData>::removeNode(CTrainLink<CNP3PresetData>* node) {
    return np3Train::removeNode(this, node);
}

// PON_TEST: conv=thiscall ret=void use=trainP
template <> PON_FUNC(0x000CEAFF) CTrain<CNP3Preset>::~CTrain() {
    shutdown();
}

// PON_TEST: conv=thiscall args={1|4},ptr,ptr,ptr,ptr ret=int poke=0x4F000134:{0|0|1} stub=0x000154D9:{0|1|1}
template <> PON_FUNC(0x000CEB3D) BOOL CTrain<CNP3Preset>::setup(u32 count, Compare keyLess, Compare keyGreater, Compare less, Compare greater) {
    return np3Train::setup(this, count, keyLess, keyGreater, less, greater);
}

// PON_TEST: conv=thiscall ret=void use=trainD
template <> PON_FUNC(0x000CEB97) CTrain<CNP3PresetData>::~CTrain() {
    shutdown();
}

// PON_TEST: conv=thiscall args={1|4},ptr,ptr,ptr,ptr ret=int poke=0x4F000134:{0|0|1} stub=0x00015619:{0|1|1}
template <> PON_FUNC(0x000CEBD5) BOOL CTrain<CNP3PresetData>::setup(u32 count, Compare keyLess, Compare keyGreater, Compare less, Compare greater) {
    return np3Train::setup(this, count, keyLess, keyGreater, less, greater);
}

// The index the next added preset will get (growing the chain when it is full
// and may grow), -1 when there is none. Descriptive name; a CChain<CNP3Preset>
// member emitted here (bound as a free function, it is not in Chain.h).
// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x4F000104:{0|1|1|1} poke=0x4F000124:{0x4F000100|0x4F800100}
// PON_TEST: poke=0x4F000118:{0|0x40000100} poke=0x4F800118:{0|0x40100100} poke=0x40000100:5 poke=0x40100100:9
// PON_TEST: poke=0x4F800104:{0|1} poke=0x4F800124:0x4F000100 poke=0x4F00010C:{2|4} stub=0x000130E6:{4}
// PON_TEST: poke=0x4F00011C:{0|2} stub=0x000161CB:{0|1}
PON_FUNC(0x000CF513) s32 __thiscall CChain_NP3Preset_GetFreeIndex_000CF513(CChain<CNP3Preset>* chain) {
    if (!chain->m_isSetup)
        return -1;
    if (!chain->m_root->m_free) {
        if (chain->m_root->getCount() == chain->m_root->getCapacity() && chain->m_growBy != 0)
            chain->grow();
        if (!chain->m_root->m_free)
            return -1;
    }
    return chain->m_root->m_free->m_index;
}

// vftable slot 15.
// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=ptr poke=0x4F800134:{0|1|1} stub=0x000CEB3D:{0|1|1}
// PON_TEST: stub=0x000CD399:{1} stub=0x0001545F:{0x4F000100} stub=0x000130E6:{4|7} poke=0x4F800138:{0|1}
template <> PON_FUNC(0x000CF560) CTrain<CNP3Preset>& CTrain<CNP3Preset>::operator=(const CTrain<CNP3Preset>& other) {
    return np3Train::assign(this, other);
}

// vftable slot 7.
// PON_TEST: conv=thiscall args=ptr,{-1|0|2},{0|0x40200100} ret=int use=trainP
// PON_TEST: stub=0x000160B0:{0|1|1|1} out=0x000160B0:2:{0|1|3|9} stub=0x00012B62:{0|1|1} stub=0x000CF706:{0|1|1}
// PON_TEST: stub=0x000CD3C2:{0|1}
template <> PON_FUNC(0x000CF5AE) BOOL CTrain<CNP3Preset>::add(const CNP3Preset* data, s32 before, s32* outIndex) {
    return np3Train::add(this, data, before, outIndex);
}

// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=ptr poke=0x4F800134:{0|1|1} stub=0x000CEBD5:{0|1|1}
// PON_TEST: stub=0x000CD678:{1} stub=0x0001559F:{0x4F000100} stub=0x0001381A:{4|7} poke=0x4F800138:{0|1}
template <> PON_FUNC(0x000CF633) CTrain<CNP3PresetData>& CTrain<CNP3PresetData>::operator=(const CTrain<CNP3PresetData>& other) {
    return np3Train::assign(this, other);
}

// PON_TEST: conv=thiscall args=ptr,{-1|0|2},{0|0x40200100} ret=int use=trainD
// PON_TEST: stub=0x00016398:{0|1|1|1} out=0x00016398:2:{0|1|3|9} stub=0x000132AA:{0|1|1} stub=0x000CF706:{0|1|1}
// PON_TEST: stub=0x000CD6A1:{0|1}
template <> PON_FUNC(0x000CF681) BOOL CTrain<CNP3PresetData>::add(const CNP3PresetData* data, s32 before, s32* outIndex) {
    return np3Train::add(this, data, before, outIndex);
}

// Inserts a node under its key (keyGreater to the right, keyLess to the left;
// an equal key goes between the node and its left subtree) and flags the tree
// unbalanced when it is deeper than the element count needs. One body for
// every CTrain instance.
// PON_TEST: conv=thiscall args={0x4D000070|0x4D000080} ret=int seeds=256 use=trainP
// PON_TEST: poke=0x4D000070:0 poke=0x4D000074:0 poke=0x4D000078:0 poke=0x4D00007C:0x4E000594
// PON_TEST: poke=0x4D000080:0 poke=0x4D000084:0 poke=0x4D000088:0 poke=0x4D00008C:0x4E000660
// PON_TEST: poke=0x4E0005AC:{0x05|0x20|0x35|0x60|0x90} poke=0x4E000678:{0x40|0x80|0x15} execute=0x000CAB8F,0x000CABA4
template <> PON_FUNC(0x000CF706) BOOL CTrain<CNP3Preset>::insertNode(CTrainLink<CNP3Preset>* node) {
    CTrainLink<CNP3Preset>* cur = m_treeRoot;
    if (!cur) {
        m_treeRoot = node;
        return TRUE;
    }
    u32 depth = 1;
    for (;;) {
        CTrainLink<CNP3Preset>* next;
        if (m_keyGreater(&node->m_link->m_data, &cur->m_link->m_data) == 1) {
            next = cur->m_right;
            if (!next) {
                node->m_parent = cur;
                cur->m_right = node;
                break;
            }
        } else {
            BOOL less = m_keyLess(&node->m_link->m_data, &cur->m_link->m_data) == 1;
            next = cur->m_left;
            if (!less) {
                node->m_left = next;
                if (cur->m_left)
                    cur->m_left->m_parent = node;
                node->m_parent = cur;
                cur->m_left = node;
                break;
            }
            if (!next) {
                node->m_parent = cur;
                cur->m_left = node;
                break;
            }
        }
        depth++;
        cur = next;
    }
    u32 levels = depth + 1;
    if (levels > 2 && this->getCount() <= (2u << (levels - 2)) - 1)
        m_unbalanced = 1;
    return TRUE;
}

// Every remaining member of the instances is emitted here (the generated functions
// in config/generated_functions.d/NP3.tsv are validated from them).
template class CChain<u16>;
template class CChainLink<CNP3ResourceManRequest>;
template class CChain<CNP3ResourceManRequest>;
template class CTrain<CNP3Preset>;
template class CTrain<CNP3PresetData>;

// ==== aged presets, captures, WAD loading, update ================================================

// Unloads the data of presets that aged out (loaded, not flagged, no users):
// at most 0x60 unless `all`; then the presets are updated and the audio
// manager drops its aged waves. Once per update.
// PON_TEST: conv=thiscall args={0|1} ret=int seeds=256 use=np3 poke=0x4F00051C:{0|1|0|0}
// PON_TEST: stub=0x00013833:{-1|0|0} stub=0x000130FF:{2|-1} stub=0x00014878:{0x40500100|0x40600100}
// PON_TEST: stub=0x000C9A4F:{1|0|1} poke=0x405001A0:{0|1} poke=0x406001A0:{0|0} stub=0x000D353E:{1}
// PON_TEST: stub=0x000CD1E2:{0|1|1} poke=0x0030ACA8:0x40800100 stub=0x000E9BEB:{0|1}
PON_FUNC(0x000CE707) BOOL CNP3::unloadAgedPresets(BOOL all) {
    s32 unloaded = 0;
    if (!m_isSetup)
        return FALSE;
    if (m_agedUnloaded == TRUE)
        return TRUE;
    RimTrace("CNP3::unloadAgedPresets():  UNLOADING AGED PRESETS!\n");
    CChain<CNP3Preset>* presets = NP3_PRESETS();
    for (s32 i = presets->getFirst(); i != -1; i = presets->getNext(i)) {
        if (!all && (u32)unloaded >= 0x60)
            break;
        CNP3Preset* preset = (*presets)[i];
        if (preset->getIsLoaded() == TRUE && preset->m_refCount == 0) {
            preset->unloadData();
            unloaded++;
        }
    }
    RimTrace("CNP3::unloadAgedPresets():  %i AGED PRESETS UNLOADED.\n", unloaded);
    if (unloaded) {
        if (!updatePresets(TRUE)) {
            RimTrace("CNP3::unloadAgedPresets():  Failed to update Presets!\n");
            return FALSE;
        }
        CSingleton<CAudioManFront>::create();
        if (!CSingleton<CAudioManFront>::s_instance->unloadAgedWaves()) {
            RimTrace("CNP3::unloadAgedPresets():  Failed to unload aged Waves!\n");
            return FALSE;
        }
        m_agedUnloaded = TRUE;
    }
    return TRUE;
}

// Captures a sample's wave (by index entry, or for kind 1 at an offset into the
// second audio source); on failure aged presets are unloaded (then all aged
// ones) and the capture retried.
// PON_TEST: conv=thiscall args={0x10003|7},{0|1},int,int,int,int,int,int,int,int,int,int,int,int,int ret=int seeds=256
// PON_TEST: poke=0x4F000104:{0|1|1|1|1|1} poke=0x4F000118:0x40300100 poke=0x40300100:{4|8} poke=0x40300104:0x40310000
// PON_TEST: poke=0x4031000C:{-1|0x800} poke=0x4F000524:0x100 poke=0x0030ACA8:0x40800100
// PON_TEST: stub=0x000E9BB0:{0|0|0|1|0|1|1} stub=0x000CE707:{1}
PON_FUNC(0x000CE7EF) BOOL CNP3::captureSample(u32 sampleId, s32 kind, u32 offset, u32 a4, u32 a5, u32 a6, u32 a7,
                                             u32 a8, u32 a9, u32 a10, u32 a11, u32 a12, u32 a13, u32 a14, u32 a15) {
    if (!m_isSetup)
        return FALSE;
    u32 position;
    if (kind != 1) {
        u32 id = (u16)sampleId;
        if (id >= m_sampleIndex->m_count) {
            RimTrace("CNP3::captureSample():  Invalid Sample ID %i!  (Likely not in Global WAD)\n", id);
            return FALSE;
        }
        u32 value = m_sampleIndex->m_entries[id].m_value;
        if (value == 0xFFFFFFFF) {
            RimTrace("CNP3::captureSample():  Sample %i is not in Global WAD!\n", id);
            return FALSE;
        }
        position = value;
    } else {
        position = m_sourceOffset[1] + offset;
    }
    CSingleton<CAudioManFront>::create();
    if (CSingleton<CAudioManFront>::s_instance->captureWave(sampleId, kind, position, a4, a5, a6, a7, a8, a9, a10, a11,
                                                            a12, a13, a14, a15))
        return TRUE;
    RimTrace("CNP3::captureSample():  Unloading aged Presets due to Sample capture failure!\n");
    unloadAgedPresets(FALSE);
    CSingleton<CAudioManFront>::create();
    if (CSingleton<CAudioManFront>::s_instance->captureWave(sampleId, kind, position, a4, a5, a6, a7, a8, a9, a10, a11,
                                                            a12, a13, a14, a15))
        return TRUE;
    RimTrace("CNP3::captureSample():  Unloading ALL aged Presets due to Sample capture failure!\n");
    unloadAgedPresets(TRUE);
    CSingleton<CAudioManFront>::create();
    if (CSingleton<CAudioManFront>::s_instance->captureWave(sampleId, kind, position, a4, a5, a6, a7, a8, a9, a10, a11,
                                                            a12, a13, a14, a15))
        return TRUE;
    RimTrace("CNP3::captureSample():  Failed to capture Wave for Sample %i!\n", (u32)(u16)sampleId);
    return FALSE;
}

// PON_TEST: conv=thiscall args={0|1|2} ret=int seeds=128 stub=0x000CCC21:{0|1|1} stub=0x000CCC8A:{0|1|1}
// PON_TEST: stub=0x000CCDC4:{0|1|1} stub=0x000CCF1D:{0|1|1}
PON_FUNC(0x000CE948) BOOL CNP3::loadWAD(BOOL samples) {
    if (samples == TRUE && !loadWADSamples()) {
        RimTrace("CNP3::loadWAD():  Failed to load sample WAD!\n");
        return FALSE;
    }
    if (!loadWADPresets()) {
        RimTrace("CNP3::loadWAD():  Failed to load preset WAD!\n");
        return FALSE;
    }
    if (!loadWADSequences()) {
        RimTrace("CNP3::loadWAD():  Failed to load sequence WAD!\n");
        return FALSE;
    }
    if (!loadWADGroups()) {
        RimTrace("CNP3::loadWAD():  Failed to load group WAD!\n");
        return FALSE;
    }
    return TRUE;
}

// Sample instances whose load / play failed (state 4 or 9) are retried, or
// given up after two retries; any retry unloads aged presets first.
// PON_TEST: conv=thiscall ret=int seeds=256 use=np3 poke=0x4F0003AC:{0|1|1|1}
// PON_TEST: stub=0x00013833:{-1|0|0} stub=0x00013F80:{2|-1} stub=0x00014878:{0x40500100|0x40600100}
// PON_TEST: poke=0x40500100:0x00290C2C poke=0x40600100:0x00290C2C stub=0x000C9A07:{1|0|1}
// PON_TEST: poke=0x4050017E:{0|2|5} poke=0x4060017E:{1|3} stub=0x000D68A1:{1} stub=0x000D6868:{1} stub=0x000CE707:{1}
PON_FUNC(0x000CE9A7) BOOL CNP3::handleSampleInstancesPlayingFailed() {
    if (m_sampleInstancesPlayingFailed != TRUE)
        return TRUE;
    BOOL retried = FALSE;
    CChain<CNP3SampleInstance>* instances = NP3_SAMPLE_INSTANCES();
    for (s32 i = instances->getFirst(); i != -1; i = instances->getNext(i)) {
        CNP3SampleInstance* instance = (*instances)[i];
        if (instance->getIsFailed() == TRUE) {
            if (instance->m_retries >= 2) {
                RimTrace("CNP3::handleSampleInstancesPlayingFailed():  Sample I couldn't be loaded/played after max retries (Master ID %i)\n",
                         (u32)instance->m_soundId);
                instance->giveUp();
            } else {
                retried = TRUE;
                instance->play();
            }
        }
    }
    if (retried == TRUE) {
        RimTrace("CNP3::handleSampleInstancesPlayingFailed():  Unloading aged Presets due to Sample instance load/play retry!\n");
        unloadAgedPresets(FALSE);
    }
    m_sampleInstancesPlayingFailed = FALSE;
    return TRUE;
}

// Presets whose load failed (state 8) are reloaded, or aborted after eight
// retries; any retry unloads aged presets first (the message names the last
// preset looked at).
// PON_TEST: conv=thiscall ret=int seeds=256 use=np3 poke=0x4F0001E0:{0|1|1|1}
// PON_TEST: stub=0x00013833:{-1|0|0} stub=0x000130FF:{2|-1} stub=0x00014878:{0x40500100|0x40600100}
// PON_TEST: poke=0x40500118:{8|6|8} poke=0x40600118:{8|2} poke=0x405001A2:{0|8|9} poke=0x406001A2:{7|8}
// PON_TEST: poke=0x4050010C:0x1234 poke=0x4060010C:0x4321 stub=0x000D35D6:{1} stub=0x000D38F5:{1} stub=0x000CE707:{1}
PON_FUNC(0x000CEA52) BOOL CNP3::handlePresetsLoadingFailed() {
    if (m_presetsLoadingFailed != TRUE)
        return TRUE;
    BOOL retried = FALSE;
    CChain<CNP3Preset>* presets = NP3_PRESETS();
    s32 i = presets->getFirst();
    if (i != -1) {
        CNP3Preset* preset;
        do {
            preset = (*presets)[i];
            if (preset->m_state == 8) {
                if (preset->m_loadRetries >= 8) {
                    RimTrace("CNP3::handlePresetsLoadingFailed():  Preset could not be loaded, even after max retries (ID %i)\n",
                             (u32)(u16)preset->m_id);
                    preset->loadAbort();
                } else {
                    retried = TRUE;
                    preset->load();
                }
            }
            i = presets->getNext(i);
        } while (i != -1);
        if (retried == TRUE) {
            RimTrace("CNP3::handlePresetsLoadingFailed():  Unloading aged Presets due to Preset load retry (ID %i)!\n",
                     (u32)(u16)preset->m_id);
            unloadAgedPresets(FALSE);
        }
    }
    m_presetsLoadingFailed = FALSE;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000CEEDE) CNP3::CNP3() {
    m_isSetup = 0;
    m_frame = 0;
    m_gameState = 0;
    m_globalWadVersion = 0xFFFFFFFF;
    for (s32 i = 0; i < NP3_LANGUAGE_GLOBAL; i++)
        m_languageWadVersion[i] = 0xFFFFFFFF;
    m_language = NP3_LANGUAGE_GLOBAL;
    m_sampleWadName[0] = 0;
    m_localWad = -1;
    m_distanceScale = 1.0f;
    m_sampleIndex = NULL;
    m_lipsyncIndex = NULL;
    m_presetIndex = NULL;
    m_sequenceIndex = NULL;
    m_groupIndex = NULL;
    m_numSequences = 0;
    m_sequences = NULL;
    m_numGroups = 0;
    m_groups = NULL;
    m_0DC = 0;
    m_presetLoaded = NULL;
    m_presetListed = NULL;
    for (s32 i = 0; i <= NP3_MAX_PRIORITY; i++)
        m_priorityHead[i] = -1;
    for (s32 i = 0; i < NP3_NUM_GLOBAL_GROUPS; i++) {
        m_groupGain[i] = 1.0f;
        m_groupMuteCount[i] = 0;
        m_groupPauseCount[i] = 0;
    }
    m_sourceOffset[0] = 0;
    m_sourceOffset[1] = 0;
    m_sourceOffset[2] = 0;
    m_sourceOffset[3] = 0;
    m_40C = -1;
    m_presetFile = -1;
    m_lipsyncFile = -1;
    m_sampleFile = -1;
    m_playerFlag = 0;
    m_checkpoint = 0;
    m_memoryLow = 0;
    m_agedUnloaded = 0;
}

// One engine frame: the in-game mix starts when the game state reaches 2; the
// player flag follows the player actor's state (hypothesis); then the heap,
// resource manager, disk manager, misc / mix / reverb managers, interactive
// music, listener, failure handling, instances, presets and the audio manager
// are updated in turn.
// PON_TEST: conv=thiscall args=float,float ret=int seeds=256 poke=0x4F000104:{0|1|1|1|1|1|1|1|1|1|1|1}
// PON_TEST: poke=0x002EEC54:0x40300000 poke=0x403006B0:{0|2|3|1} poke=0x4F00010C:{0|1|2|5}
// PON_TEST: poke=0x40300144:{0|0x40310000} poke=0x40310178:{0|0x40320000} poke=0x403205D5:{0|1}
// PON_TEST: poke=0x0030ACF4:0x40330000 poke=0x0030ACA4:{0|0x40340000} poke=0x002EB708:0x40350000
// PON_TEST: poke=0x0030ACA0:{0|0x40360000} poke=0x002EA6DC:{0|0x40370000} poke=0x0030ACC0:{0|0x40380000}
// PON_TEST: poke=0x0030AC38:{0|0x40390000} poke=0x0030ACA8:0x403A0000 stub=0x000D8EA9:{0x40380000} stub=0x000C87EE:{0x40390000}
// PON_TEST: stub=0x000F4ECB:{0|1|1|1|1|1|1|1|1|1|1} stub=0x000CD03E:{0|1|1|1|1|1|1|1|1|1}
// PON_TEST: stub=0x000CE9A7:{0|1|1|1|1|1|1|1|1} stub=0x000CEA52:{0|1|1|1|1|1|1|1} stub=0x000CC0CA:{0|1|1|1|1|1|1}
// PON_TEST: stub=0x000CC04F:{0|1|1|1|1|1} stub=0x000CD177:{0|1|1|1|1} stub=0x000CD1E2:{0|1|1|1} stub=0x000EA3C2:{0|1|1}
PON_FUNC(0x000CEFF0) BOOL CNP3::update(f32 dt, f32 a2) {
    if (!m_isSetup)
        return FALSE;
    m_frame++;
    s32 gameState = g_np3GamePointers_002EEC54->m_6B0;
    if (m_gameState < 2 && gameState >= 2)
        startGameMix();
    m_gameState = gameState >= m_gameState ? gameState : 0;
    m_playerFlag = 0;
    NP3PlayerView* player = g_np3GamePointers_002EEC54->m_player;
    if (player && player->m_178 && (player->m_178->m_5D5 & 1))
        m_playerFlag = TRUE;
    CHeap::getInstance()->update();
    if (CSingleton<CNP3ResourceMan>::s_instance) {
        CSingleton<CNP3ResourceMan>::create();
        CSingleton<CNP3ResourceMan>::s_instance->update();
    }
    CSingleton<CDiskManFront>::create();
    if (!CSingleton<CDiskManFront>::s_instance->update(FALSE)) {
        RimTrace("CNP3::update():  Failed to (redundantly) update DiskMan!\n");
        return FALSE;
    }
    if (CSingleton<CNP3MiscMan>::s_instance) {
        CSingleton<CNP3MiscMan>::create();
        CSingleton<CNP3MiscMan>::s_instance->update();
    }
    if (CSingleton<CNP3MixMan>::s_instance) {
        CSingleton<CNP3MixMan>::create();
        CSingleton<CNP3MixMan>::s_instance->update(dt);
    }
    if (g_np3ReverbMan_0030ACC0)
        CNP3ReverbMan::getInstance()->update();
    if (g_np3IMS_0030AC38)
        CIMS::getInstance()->update(dt);
    if (!updateListener()) {
        RimTrace("CNP3::update():  Failed to update Listener!\n");
        return FALSE;
    }
    if (!handleSampleInstancesPlayingFailed()) {
        RimTrace("CNP3::update():  Failed to handle failed Sample instance load/plays!\n");
        return FALSE;
    }
    if (!handlePresetsLoadingFailed()) {
        RimTrace("CNP3::update():  Failed to handle failed Preset loads!\n");
        return FALSE;
    }
    if (!updateSequenceInstances(dt)) {
        RimTrace("CNP3::update():  Failed to update Sequence instances!\n");
        return FALSE;
    }
    if (!updatePresetInstances(dt, a2)) {
        RimTrace("CNP3::update():  Failed to update Preset instances!\n");
        return FALSE;
    }
    if (!updateSampleInstances()) {
        RimTrace("CNP3::update():  Failed to update Sample instances!\n");
        return FALSE;
    }
    if (!updatePresets(FALSE)) {
        RimTrace("CNP3::update():  Failed to update Presets!\n");
        return FALSE;
    }
    CSingleton<CAudioManFront>::create();
    if (!CSingleton<CAudioManFront>::s_instance->update(TRUE, TRUE)) {
        RimTrace("CNP3::update():  Failed to update AudioMan!\n");
        return FALSE;
    }
    m_agedUnloaded = 0;
    return TRUE;
}

// Stops every sequence instance and every global group's presets, unloads the
// local WAD and all aged presets, and lets the engine settle (descriptive name;
// hypothesis: the end of a level).
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1} poke=0x0030ACF4:0x40330000 stub=0x000EED20:{0x40330000}
// PON_TEST: stub=0x00013833:{-1|0} stub=0x00014E4E:{2|-1} poke=0x0030ACA4:0x40340000 poke=0x002EB6A4:0x40350000
PON_FUNC(0x000CF1EC) BOOL CNP3::stopAllAndUnload() {
    if (!m_isSetup)
        return FALSE;
    CHeap::getInstance()->coalesce();
    CChain<CNP3SequenceInstance>* instances = NP3_SEQUENCE_INSTANCES();
    for (s32 i = instances->getFirst(); i != -1; i = instances->getNext(i))
        stop(i, NP3_TYPE_SEQUENCE);
    stopGlobal(0);
    stopGlobal(1);
    stopGlobal(2);
    stopGlobal(3);
    stopGlobal(4);
    stopGlobal(5);
    stopGlobal(6);
    CSingleton<CNP3ResourceMan>::create();
    CSingleton<CNP3ResourceMan>::s_instance->release(m_localWad);
    update(1.0f, 1.0f);
    unloadAgedPresets(TRUE);
    update(1.0f, 1.0f);
    m_memoryLow = 0;
    CSingleton<CSleeper>::create();
    CSingleton<CSleeper>::s_instance->sleep(500000);
    update(1.0f, 1.0f);
    return TRUE;
}

// Mutes and pauses the global groups 0, 4, 3 (and 1 / 5 when asked); with both,
// mix program 0x5E starts. The counterpart of unmuteAndResume().
// (muteGroup keeps ECX in the original's caller: it runs for real.)
// PON_TEST: conv=thiscall args={0|1|2},{0|1|2} ret=int seeds=128 poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F0004A4:{11|0|3} poke=0x002EA6DC:0x40800100 execute=0x000C9BB4
PON_FUNC(0x000CF2E7) BOOL CNP3::muteAndPause(BOOL group5, BOOL group1) {
    if (!m_isSetup)
        return FALSE;
    if (m_language == NP3_LANGUAGE_GLOBAL)
        return TRUE;
    muteGroup(0);
    if (group1 == TRUE)
        muteGroup(1);
    if (group5 == TRUE)
        muteGroup(5);
    muteGroup(4);
    muteGroup(3);
    update(0.0f, 1.0f);
    pauseGlobal(0);
    if (group1 == TRUE)
        pauseGlobal(1);
    if (group5 == TRUE)
        pauseGlobal(5);
    pauseGlobal(4);
    pauseGlobal(3);
    if (group5 == TRUE && group1 == TRUE) {
        CSingleton<CNP3MixMan>::create();
        CSingleton<CNP3MixMan>::s_instance->startProgram(0x5E, -1, FALSE);
    }
    return TRUE;
}

// Switches the speech language (0, 1, 3, 4, 5; others mean English): the sample
// and lipsync indices, the dialog sources and the dialog batch file; on
// failure the previous language is set again.
// PON_TEST: conv=thiscall args={0|1|2|3|5|6},ptr ret=int seeds=256 poke=0x002EB708:0x40800100 poke=0x4F0004A4:{0|11|3}
// PON_TEST: stub=0x000CCC21:{0|1|1|1|1} stub=0x000C9D63:{0x40720000|0x40730000} stub=0x000CCB52:{0|1|1|1|1|1}
// PON_TEST: poke=0x4F000514:{-1|5} stub=0x000F4AFE:{0|1|1} stub=0x000CF3B3:{0|1}
PON_FUNC(0x000CF3B3) BOOL CNP3::setLanguageInternal(u32 language) {
    BOOL result = FALSE;
    CSingleton<CDiskManFront>::create();
    CDiskManFront* diskMan = CSingleton<CDiskManFront>::s_instance;
    if (language != 0 && language != 1 && language != 3 && language != 4 && language != 5) {
        RimTrace("CNP3::setLanguageInternal():  Language %u is not a valid audio language!  Using English...\n", language);
        language = 0;
    }
    if (language == m_language)
        return TRUE;
    RimTrace("CNP3::setLanguageInternal():  Setting language to %s!\n", g_np3LanguageSuffix_002D4EA4[language]);
    u32 previous = m_language;
    m_language = language;
    if (!loadWADSamples()) {
        RimTrace("CNP3::setLangaugeInternal():  Failed to load Sample WAD!\n");
    } else if (!setFilenameSource(2, figureFilename("Sound\\NSD", "WAD", 2, language), 0) ||
               !setFilenameSource(3, figureFilename("Sound\\NSF", "WAD", 2, language), 0)) {
        RimTrace("CNP3::setLanguageInternal():  Failed to switch dialog WADs!\n");
    } else {
        if (m_lipsyncFile != -1) {
            diskMan->closeFile(m_lipsyncFile);
            m_lipsyncFile = -1;
        }
        if (diskMan->captureFileBatch(figureFilename("Sound\\NSD", "WAD", 2, language), 0, FALSE, &m_lipsyncFile, NULL)) {
            result = TRUE;
            update(1.0f, 1.0f);
            return result;
        }
        RimTrace("CNP3::setLanguageInternal():  Failed to capture new dialog WAD for batch reads!\n");
    }
    setLanguageInternal(previous);
    return result;
}

// Shuts the engine down: unloads the local WAD, destroys the managers, stops
// every instance and waits (one 60 Hz frame at a time, updating) until each
// list is empty, removes the presets, clears the graveyard, closes the batch
// files, shuts the lists down and resets the state (the batch handles keep
// their values).
// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x4F000110:{-1|3} poke=0x002EB6A4:0x40350000 poke=0x002EB708:0x40360000
// PON_TEST: poke=0x4F0003B0:0x0027EC44 poke=0x4F0003E4:0x0027EC84 poke=0x4F0001E4:0x0027EC04
// PON_TEST: poke=0x4F000144:0x0028CF44 poke=0x4F000190:0x0028CF94
// PON_TEST: poke=0x4F0003E8:{0|1} poke=0x4F000408:0x4F0003E4 poke=0x4F0003F0:{0|2}
// PON_TEST: poke=0x4F0003B4:{0|1} poke=0x4F0003D4:0x4F0003B0 poke=0x4F0003BC:{0|1}
// PON_TEST: poke=0x4F0001E8:{0|1} poke=0x4F000208:0x4F0001E4 poke=0x4F0001F0:{0|3}
// PON_TEST: out=0x000CEFF0:ecx@0x2F0:0 out=0x000CEFF0:ecx@0x2BC:0 out=0x000CEFF0:ecx@0xF0:0
// PON_TEST: stub=0x00013833:{-1|0} stub=0x00014E4E:{-1} stub=0x0001470A:{-1} stub=0x00013F80:{-1}
// PON_TEST: stub=0x000130FF:{-1} stub=0x0001384A:{-1} stub=0x00014878:{0x40500100}
// PON_TEST: poke=0x40500100:{0x00291A0C|0x0028F194|0x00290C2C} poke=0x4F000518:{-1|7} poke=0x4F000514:{-1|8} poke=0x4F000510:{-1|9}
PON_FUNC(0x000CFD90) BOOL CNP3::shutdown() {
    if (m_localWad != -1)
        unloadWADLocal(m_localWad);
    CSingleton<CNP3MixMan>::destroy();
    CSingleton<CNP3MiscMan>::destroy();
    CSingleton<CNP3ResourceMan>::destroy();
    CNP3ReverbMan::destroy();
    CIMS::destroy();
    CChain<CNP3SequenceInstance>* sequences = NP3_SEQUENCE_INSTANCES();
    for (s32 i = sequences->getFirst(); i != -1; i = sequences->getNext(i))
        (*sequences)[i]->stop();
    while (sequences->getCount() != 0) {
        CSingleton<CSleeper>::create();
        CSingleton<CSleeper>::s_instance->sleep(16666);
        update(0.0f, 1.0f);
    }
    CChain<CNP3PresetInstance>* presetInstances = NP3_PRESET_INSTANCES();
    for (s32 i = presetInstances->getFirst(); i != -1; i = presetInstances->getNext(i))
        (*presetInstances)[i]->stop();
    while (presetInstances->getCount() != 0) {
        CSingleton<CSleeper>::create();
        CSingleton<CSleeper>::s_instance->sleep(16666);
        update(0.0f, 1.0f);
    }
    CChain<CNP3SampleInstance>* samples = NP3_SAMPLE_INSTANCES();
    for (s32 i = samples->getFirst(); i != -1; i = samples->getNext(i))
        (*samples)[i]->stop();
    while (samples->getCount() != 0) {
        CSingleton<CSleeper>::create();
        CSingleton<CSleeper>::s_instance->sleep(16666);
        update(0.0f, 1.0f);
    }
    CChain<CNP3Preset>* presets = NP3_PRESETS();
    for (s32 i = presets->getFirst(); i != -1;) {
        s32 next = presets->getNext(i);
        removePreset(i);
        i = next;
    }
    CChain<CNP3PresetData>* graveyard = NP3_GRAVEYARD();
    for (s32 i = graveyard->getFirst(); i != -1;) {
        s32 next = graveyard->getNext(i);
        (*graveyard)[i]->clear();
        i = next;
    }
    if (m_presetFile != -1) {
        CSingleton<CDiskManFront>::create();
        CSingleton<CDiskManFront>::s_instance->closeFile(m_presetFile);
    }
    if (m_lipsyncFile != -1) {
        CSingleton<CDiskManFront>::create();
        CSingleton<CDiskManFront>::s_instance->closeFile(m_lipsyncFile);
    }
    if (m_sampleFile != -1) {
        CSingleton<CDiskManFront>::create();
        CSingleton<CDiskManFront>::s_instance->closeFile(m_sampleFile);
    }
    m_sequenceInstances.shutdown();
    m_presetInstances.shutdown();
    m_sampleInstances.shutdown();
    m_presets.shutdown();
    m_graveyard.shutdown();
    for (s32 i = 0; i <= NP3_MAX_PRIORITY; i++)
        m_priorityHead[i] = -1;
    NP3Delete(m_presetLoaded, TRUE);
    NP3Delete(m_presetListed, TRUE);
    unloadWAD();
    NP3Delete(m_sampleIndex, FALSE);
    NP3Delete(m_lipsyncIndex, FALSE);
    CSingleton<CAudioManFront>::destroy();
    NP3_ShutdownTables_000E3AA2();
    NP3_ShutdownTables_000E3B12();
    m_language = NP3_LANGUAGE_GLOBAL;
    m_0DC = 0;
    m_frame = 0;
    m_gameState = 0;
    m_globalWadVersion = 0xFFFFFFFF;
    for (s32 i = 0; i < NP3_LANGUAGE_GLOBAL; i++)
        m_languageWadVersion[i] = 0xFFFFFFFF;
    m_sampleWadName[0] = 0;
    m_distanceScale = 1.0f;
    for (s32 i = 0; i < NP3_NUM_GLOBAL_GROUPS; i++) {
        m_groupGain[i] = 1.0f;
        m_groupMuteCount[i] = 0;
        m_groupPauseCount[i] = 0;
    }
    m_sourceOffset[0] = 0;
    m_sourceOffset[1] = 0;
    m_sourceOffset[2] = 0;
    m_sourceOffset[3] = 0;
    m_playerFlag = 0;
    m_checkpoint = 0;
    m_memoryLow = 0;
    m_40C = -1;
    m_agedUnloaded = 0;
    m_isSetup = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3} ret=int poke=0x4F000104:{0|1|1}
PON_FUNC(0x000D00BE) BOOL CNP3::setLanguage(u32 language) {
    if (!m_isSetup)
        return FALSE;
    return setLanguageInternal(language);
}

// Captures a preset (by id): sets up a copy (data offset from the preset index,
// the slot the train will give it), flags 0x10 / 0x20 from the last arguments;
// an id already listed only gains a user, else the copy is added and loaded.
// PON_TEST: conv=thiscall args={0x10003|7},int,int,int,int,int,{0|1|2},{0|1|2} ret=int seeds=256
// PON_TEST: poke=0x4F000104:{0|1|1|1|1|1|1} poke=0x4F000120:0x40300100 poke=0x40300100:{4|8} poke=0x40300104:0x40310000
// PON_TEST: poke=0x4031000C:{-1|0x800} poke=0x4F000144:0x0028CF44 stub=0x000CB494:{0|1} stub=0x000CE707:{1}
// PON_TEST: stub=0x000CF513:{2|5} stub=0x000D3FE7:{0|1|1|1|1} stub=0x000CA146:{0|1|1|1} out=0x000CA146:1:{0|1|1}
// PON_TEST: stub=0x0014B2B4:{0|1|1} out=0x0014B2B4:1:{3|4} stub=0x00014878:{0x40500100} stub=0x000C9A1B:{1}
// PON_TEST: stub=0x000CC13D:{0|1|1} out=0x000CC13D:1:{5|6} stub=0x000D38F5:{1}
PON_FUNC(0x000D00CE) BOOL CNP3::capturePreset(u16 id, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6, BOOL flag10, BOOL flag20) {
    CNP3Preset preset;
    s32 index = -1;
    BOOL listed = FALSE;
    if (!m_isSetup)
        return FALSE;
    u32 i = id;
    if (i >= m_presetIndex->m_count) {
        RimTrace("CNP3::capturePreset():  Invalid Preset ID %i!  (Likely not in Global WAD)\n", i);
        return FALSE;
    }
    CNP3IndexEntry* entry = &m_presetIndex->m_entries[i];
    if (entry->m_value == 0xFFFFFFFF) {
        RimTrace("CNP3::capturePreset():  Preset %i is not in Global WAD!\n", i);
        return FALSE;
    }
    CChain<CNP3Preset>* presets = NP3_PRESETS();
    if (presets->isFull() == TRUE) {
        RimTrace("CNP3::capturePreset():  Unloading aged Presets due to Preset list being full!\n");
        unloadAgedPresets(FALSE);
    }
    if (!preset.setup(CChain_NP3Preset_GetFreeIndex_000CF513(presets), id, entry->m_value, a2, a3, a4, a5, a6)) {
        RimTrace("CNP3::capturePreset():  Failed to setup new Preset!\n");
        return FALSE;
    }
    if (flag10 == TRUE)
        preset.m_flags |= 0x10;
    else
        preset.m_flags &= ~0x10;
    if (flag20 == TRUE)
        preset.m_flags |= 0x20;
    else
        preset.m_flags &= ~0x20;
    if (!getIsPresetListed(id, &listed)) {
        RimTrace("CNP3::capturePreset():  Failed to determine if given Preset is listed!\n");
        return FALSE;
    }
    if (listed == TRUE) {
        if (!presets->findIndex(&preset, &index, 1, -1)) {
            RimTrace("CNP3::capturePreset():  Failed to search Preset list for duplicate!\n");
            return FALSE;
        }
        (*presets)[index]->addRef();
    } else {
        if (!addPreset(&preset, &index)) {
            RimTrace("CNP3::capturePreset():  Failed to add Preset!\n");
            return FALSE;
        }
        (*presets)[index]->load();
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F0003E4:0x0027EC84 poke=0x4F0003B0:0x0027EC44 poke=0x4F0001E4:0x0027EC04
PON_FUNC(0x000D0264) CNP3::~CNP3() {
    shutdown();
}

// ==== setup ======================================================================================

// Sets the engine up (the heap and the disk manager first): the scalar tables,
// the WAD versions, the global sample WAD, the audio manager (DSP image, voice
// counts, listener space factors), the sample / lipsync indices, the WADs, the
// language, the lists and the managers; then the local WAD loads, mix program 1
// starts and one update runs. Any failure shuts the engine down again.
// PON_TEST: conv=thiscall args=float,{0|3|11} ret=int seeds=512 poke=0x4F000104:{0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|1}
// PON_TEST: poke=0x0030ACF4:{0|0x40330000|0x40330000|0x40330000|0x40330000|0x40330000|0x40330000|0x40330000|0x40330000}
// PON_TEST: poke=0x002EB708:{0|0x40350000|0x40350000|0x40350000|0x40350000|0x40350000|0x40350000|0x40350000}
// PON_TEST: poke=0x40350004:{0|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1}
// PON_TEST: stub=0x000E3A40:{0|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1} stub=0x000E3AB4:{0|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1}
// PON_TEST: stub=0x000F5044:{0|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1}
// PON_TEST: stub=0x000CC65A:{0|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1} stub=0x000EA4B8:{0|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1}
// PON_TEST: stub=0x000CE948:{0|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1} stub=0x000CF3B3:{0|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1}
// PON_TEST: stub=0x000CEB3D:{0|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1} stub=0x000CEBD5:{0|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1}
// PON_TEST: stub=0x00015750:{0|1|1|1|1|1|1|1|1|1|1|1|1|1|1} stub=0x0001588E:{0|1|1|1|1|1|1|1|1|1|1|1|1|1}
// PON_TEST: stub=0x000159CB:{0|1|1|1|1|1|1|1|1|1|1|1|1} stub=0x000D8D0F:{0|1|1|1|1|1|1|1|1|1|1|1}
// PON_TEST: stub=0x000C87C7:{0|1|1|1|1|1|1|1|1|1|1} stub=0x000D5C4A:{0|1|1|1|1|1|1|1|1|1} stub=0x000D29F9:{0|1|1|1|1|1|1|1|1}
// PON_TEST: stub=0x000D33C4:{0|1|1|1|1|1|1|1} stub=0x000D8EA9:{0x40360000} stub=0x000C7C94:{0} out=0x000C7C94:0:0x40370000
// PON_TEST: poke=0x0030ACA4:0x40380000 poke=0x0030ACA0:0x40390000 poke=0x002EA6DC:0x403A0000
// PON_TEST: deref=0x000EA4B8:0@0x64:0x1C deref=0x000EA4B8:0@0xE0:4 deref=0x000EA4B8:0@0xE8:4
PON_FUNC(0x000D02FF) BOOL CNP3::setup(f32 distanceScale, u32 language) {
    BOOL result = FALSE;
    if (m_isSetup == TRUE)
        return TRUE;
    if (!CHeap::s_heap) {
        RimTrace("CNP3::setup():  Heap must be set up first!\n");
        return FALSE;
    }
    if (!CSingleton<CDiskManFront>::s_instance) {
        RimTrace("CNP3::setup():  DiskMan must be set up first!\n");
        return FALSE;
    }
    CSingleton<CDiskManFront>::create();
    if (!CSingleton<CDiskManFront>::s_instance->m_isSetup) {
        RimTrace("CNP3::setup():  DiskMan must be set up first!\n");
        return FALSE;
    }
    const char* failure = NULL;
    if (!NP3_SetupSemitoneTable_000E3A40()) {
        failure = "CNP3::setup():  Failed to setup semitones-to-scalar table!\n";
    } else if (!NP3_SetupDecibelTable_000E3AB4()) {
        failure = "CNP3::setup():  Failed to setup decibel-to-scalar table!\n";
    } else {
        CSingleton<CDiskManFront>::create();
        CDiskManFront* diskMan = CSingleton<CDiskManFront>::s_instance;
        if (!diskMan->requestRead(15, figureFilename("common\\Sound\\NGlobalWADVersionsV1", "BIN", 0, NP3_LANGUAGE_GLOBAL), 0, 0,
                                  &m_globalWadVersion, 4, 1, NULL, NULL, 0, NULL, TRUE, 0)) {
            failure = "CNP3::setup():  Failed to read Global WAD version!\n";
        } else {
            CSingleton<CDiskManFront>::create();
            diskMan = CSingleton<CDiskManFront>::s_instance;
            if (!diskMan->requestRead(15, figureFilename("common\\Sound\\NGlobalWADVersionsV1", "BIN", 0, NP3_LANGUAGE_GLOBAL), 4, 0,
                                      m_languageWadVersion, 0x2C, 1, NULL, NULL, 0, NULL, TRUE, 0))
                failure = "CNP3::setup():  Failed to read Dialog WAD version!\n";
            else if (!figureFilenameWADSampleGlobal())
                failure = "CNP3::setup():  Failed to figure filename for global Sample WAD!\n";
        }
    }
    if (failure) {
        RimTrace(failure);
    } else {
        {
            CAudioManConfig config;
            u8 spaceFactors[0x90];
            config.setDspImageName(NP3_ConvertPath_00157013(figureFilename("Sound\\DSPImage", "BIN", 0, NP3_LANGUAGE_GLOBAL)));
            config.m_64 = 0x3800;
            config.m_68 = 0x2EE;
            config.m_6C = 0x40;
            config.m_70 = 8;
            config.m_74 = 6;
            config.m_78 = 0;
            config.m_7C = 0x5E;
            config.setSampleWadName(m_sampleWadName);
            config.m_E0 = 30.0f;
            CSingleton<CDiskManFront>::create();
            CDiskManFront* diskMan = CSingleton<CDiskManFront>::s_instance;
            BOOL languageFailed = FALSE;
            if (!diskMan->requestRead(15, figureFilename("common\\misc\\ListenerSpaceFactors", "BIN", 0, NP3_LANGUAGE_GLOBAL), 0, 0,
                                      spaceFactors, 0x90, 1, NULL, NULL, 0, NULL, TRUE, 0)) {
                failure = "CNP3::setup():  Failed to load Listener space factors!\n";
            } else {
                config.m_spaceFactors = spaceFactors;
                config.m_numSpaceFactors = 0x24;
                CSingleton<CAudioManFront>::create();
                if (!CSingleton<CAudioManFront>::s_instance->setup(&config)) {
                    failure = "CNP3::setup():  Failed to setup AudioMan!\n";
                } else {
                    NP3New(m_sampleIndex, 0);
                    NP3New(m_sampleIndex->m_entries, 0x4000);
                    NP3New(m_lipsyncIndex, 0);
                    NP3New(m_lipsyncIndex->m_entries, 0x4000);
                    if (!loadWAD(FALSE)) {
                        failure = "CNP3::setup():  Could not load WADs!\n";
                    } else if (language != NP3_LANGUAGE_GLOBAL && !setLanguageInternal(language)) {
                        RimTrace("CNP3::setup():  Failed to set initial language to %s!\n", g_np3LanguageSuffix_002D4EA4[language]);
                        languageFailed = TRUE;
                    } else if (!m_presets.setup(0x28A, NP3_ComparePresetLess, NP3_ComparePresetGreater, NULL, NULL) ||
                               !m_graveyard.setup(0x64, NP3_ComparePresetDataLess, NP3_ComparePresetDataGreater, NULL, NULL)) {
                        failure = "CNP3::setup():  Failed to setup Preset list!\n";
                    } else {
                        for (s32 i = 0; i <= NP3_MAX_PRIORITY; i++)
                            m_priorityHead[i] = -1;
                        if (!m_sampleInstances.setup(0x190, 0, NULL, NULL))
                            failure = "CNP3::setup():  Failed to setup Sample instance list!\n";
                        else if (!m_presetInstances.setup(0xC8, 0, NULL, NULL))
                            failure = "CNP3::setup():  Failed to setup Preset instance list!\n";
                        else if (!m_sequenceInstances.setup(0xC8, 0, NULL, NULL))
                            failure = "CNP3::setup():  Failed to setup Sequence instance list!\n";
                        else if (!CNP3ReverbMan::getInstance()->setup())
                            failure = "CNP3::setup():  Failed to setup ReverbMan!\n";
                        else if (!CIMS::create())
                            failure = "CNP3::setup():  Failed to create IMS!\n";
                        else {
                            CSingleton<CNP3ResourceMan>::create();
                            if (!CSingleton<CNP3ResourceMan>::s_instance->setup(0x200000)) {
                                failure = "CNP3::setup():  Failed to setup resource manager!\n";
                            } else {
                                CSingleton<CNP3MiscMan>::create();
                                if (!CSingleton<CNP3MiscMan>::s_instance->setup()) {
                                    failure = "CNP3::setup():  Failed to setup MiscMan!\n";
                                } else {
                                    CSingleton<CNP3MixMan>::create();
                                    if (!CSingleton<CNP3MixMan>::s_instance->setup()) {
                                        failure = "CNP3::setup():  Failed to setup MixMan!\n";
                                    } else {
                                        for (s32 i = 0; i < NP3_NUM_GLOBAL_GROUPS; i++) {
                                            m_groupGain[i] = 1.0f;
                                            m_groupMuteCount[i] = 0;
                                            m_groupPauseCount[i] = 0;
                                        }
                                        m_distanceScale = distanceScale;
                                        m_0DC = AlignUpU32(0x400, 0x40) + 0x40;
                                        m_sourceOffset[0] = 0;
                                        m_sourceOffset[1] = 0;
                                        m_sourceOffset[2] = 0;
                                        m_sourceOffset[3] = 0;
                                        m_playerFlag = 0;
                                        m_checkpoint = 0;
                                        m_memoryLow = 0;
                                        m_agedUnloaded = 0;
                                        m_isSetup = TRUE;
                                        result = TRUE;
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if (failure)
                RimTrace(failure);
            (void)languageFailed;
        }
        if (result) {
            loadWADLocal(figureFilename("Sound\\NP3_PSTL_GameWide", "WAD", 0, NP3_LANGUAGE_GLOBAL), 0, 0, 0, &m_localWad);
            CSingleton<CNP3MixMan>::create();
            CSingleton<CNP3MixMan>::s_instance->startProgram(1, -1, FALSE);
            update(1.0f, 1.0f);
            return result;
        }
    }
    RimTrace("CNP3::setup():  FAILED TO SET UP NP3 -- SHUTTING DOWN!\n");
    shutdown();
    return result;
}

// ==== callbacks ====================================================================================

// A preset's load finished (event 0) or failed (1): the preset instances that
// wait for it (state 2, same preset and sound id) are told.
// PON_TEST: args={0|1|2},{3|5},{0x10022|0x22} ret=void seeds=256 poke=0x002EA6D8:{0|0x4F000100|0x4F000100|0x4F000100}
// PON_TEST: poke=0x4F000104:{0|1|1|1} poke=0x4F0003B0:0x0027EC44 stub=0x00013833:{-1|0|0} stub=0x0001470A:{2|-1}
// PON_TEST: stub=0x00014878:{0x40500100|0x40600100} poke=0x40500164:{3|5} poke=0x40600164:3 poke=0x4050010C:{0x22|0x23}
// PON_TEST: poke=0x4060010C:0x22 poke=0x40500160:{2|1} poke=0x40600160:{2|2}
PON_FUNC(0x000D0820) void CNP3::callbackPreset(s32 event, s32 presetIndex, u32 soundId) {
    if (!CSingleton<CNP3>::s_instance)
        return;
    CSingleton<CNP3>::create();
    CNP3* np3 = CSingleton<CNP3>::s_instance;
    if (!np3->m_isSetup)
        return;
    CChain<CNP3PresetInstance>* instances = &np3->m_presetInstances;
    if (event == 0) {
        for (s32 i = instances->getFirst(); i != -1; i = instances->getNext(i)) {
            CNP3PresetInstance* instance = (*instances)[i];
            if (instance->m_presetIndex == presetIndex && instance->m_soundId == (u16)soundId && instance->m_state == 2)
                instance->onPresetLoaded();
        }
    } else if (event == 1) {
        for (s32 i = instances->getFirst(); i != -1; i = instances->getNext(i)) {
            CNP3PresetInstance* instance = (*instances)[i];
            if (instance->m_presetIndex == presetIndex && instance->m_soundId == (u16)soundId && instance->m_state == 2)
                instance->onPresetFailed();
        }
    } else {
        RimTrace("CNP3::callbackPreset():  Unknown event %i!\n", event);
    }
}

// The same for presets captured to be released when loaded.
// PON_TEST: args={0|1|2},{3|5},int ret=void poke=0x002EA6D8:{0|0x4F000100|0x4F000100|0x4F000100}
// PON_TEST: poke=0x4F000104:{0|1|1|1}
PON_FUNC(0x000D08F4) void CNP3::callbackPresetAutoRelease(s32 event, s32 presetIndex, u32 soundId) {
    if (!CSingleton<CNP3>::s_instance)
        return;
    CSingleton<CNP3>::create();
    CNP3* np3 = CSingleton<CNP3>::s_instance;
    if (!np3->m_isSetup)
        return;
    if (event == 0) {
        callbackPreset(0, presetIndex, soundId);
        np3->releasePreset(presetIndex);
    } else if (event == 1) {
        callbackPreset(1, presetIndex, soundId);
    } else {
        RimTrace("CNP3::callbackPresetAutoRelease():  Unknown event %i!\n", event);
    }
}

// The instances' callback: a sample instance's event goes to the preset
// instance that owns it (user word 1 is its index), a preset instance's to its
// sequence instance; sequence instances' events are ignored.
// PON_TEST: args={0|1|2|3|4|7|8|9|10},{0|1|2|3},int,{0|2},int ret=void seeds=512
// PON_TEST: poke=0x002EA6D8:{0|0x4F000100|0x4F000100|0x4F000100|0x4F000100} poke=0x4F000104:{0|1|1|1|1}
// PON_TEST: poke=0x4F0003B0:0x0027EC44 poke=0x4F0003E4:0x0027EC84 stub=0x00014878:{0x40500100}
PON_FUNC(0x000D095D) void CNP3::callbackNP3(s32 event, s32 type, s32 index, u32 user1, u32 user2) {
    if (!CSingleton<CNP3>::s_instance)
        return;
    CSingleton<CNP3>::create();
    CNP3* np3 = CSingleton<CNP3>::s_instance;
    if (!np3->m_isSetup)
        return;
    switch (type) {
    case NP3_TYPE_SAMPLE: {
        CChain<CNP3PresetInstance>* owners = &np3->m_presetInstances;
        switch (event) {
        case 0: (*owners)[user1]->onSample0(user2, index); return;
        case 1: (*owners)[user1]->onSample1(user2, index); return;
        case 2: (*owners)[user1]->onSample2(user2, index); return;
        case 3: (*owners)[user1]->onSample3(user2, index); return;
        case 4: case 5: case 6: return;
        case 7: (*owners)[user1]->onSample7(user2, index); return;
        case 8: (*owners)[user1]->onSample8(user2, index); return;
        case 9: (*owners)[user1]->onSample9(user2, index); return;
        }
        break;
    }
    case NP3_TYPE_PRESET: {
        CChain<CNP3SequenceInstance>* owners = &np3->m_sequenceInstances;
        switch (event) {
        case 0: (*owners)[user1]->onPreset(user2, index); return;
        case 1: (*owners)[user1]->onPreset(user2, index); return;
        case 2: (*owners)[user1]->onPreset2(user2, index); return;
        case 3: (*owners)[user1]->onPreset(user2, index); return;
        case 7: (*owners)[user1]->onPreset(user2, index); return;
        case 8: (*owners)[user1]->onPreset(user2, index); return;
        case 9: (*owners)[user1]->onPreset9(user2, index); return;
        }
        break;
    }
    case NP3_TYPE_SEQUENCE:
        switch (event) {
        case 0: case 1: case 2: case 3: case 7: case 8: case 9:
            return;
        }
        break;
    default:
        RimTrace("CNP3::callbackNP3():  Unknown sound type %i!\n", type);
        return;
    }
    RimTrace("CNP3::callbackNP3():  Unknown event %i!\n", event);
}

// The audio manager's callback for sample instances (user word 1 is the
// instance's index).
// PON_TEST: args={0|1|2|3|4|5|6|7|8|9|10},int,{0|2} ret=void seeds=256
// PON_TEST: poke=0x002EA6D8:{0|0x4F000100|0x4F000100|0x4F000100|0x4F000100} poke=0x4F000104:{0|1|1|1|1}
// PON_TEST: poke=0x4F0001E4:0x0027EC04 stub=0x00014878:{0x40500100}
PON_FUNC(0x000D0C07) void CNP3::callbackAudioMan(s32 event, u32 a2, s32 index) {
    if (!CSingleton<CNP3>::s_instance)
        return;
    CSingleton<CNP3>::create();
    CNP3* np3 = CSingleton<CNP3>::s_instance;
    if (!np3->m_isSetup)
        return;
    CChain<CNP3SampleInstance>* instances = &np3->m_sampleInstances;
    switch (event) {
    case 0: (*instances)[index]->onAudioMan0(); return;
    case 1: (*instances)[index]->onAudioMan1(); return;
    case 2: (*instances)[index]->onAudioMan2(); return;
    case 3: (*instances)[index]->onAudioMan3(); return;
    case 4: (*instances)[index]->onAudioMan4(); return;
    case 5: (*instances)[index]->onAudioMan5(); return;
    case 6: (*instances)[index]->onAudioMan6(); return;
    case 7: (*instances)[index]->onAudioMan7(); return;
    case 8: (*instances)[index]->onAudioMan8(); return;
    case 9: (*instances)[index]->onAudioMan9(); return;
    }
    RimTrace("CNP3::callbackAudioMan():  Unknown event %i!\n", event);
}

// Captures a preset that is released again as soon as it is loaded (a
// preload), unless it is listed already; retries after unloading aged presets.
// PON_TEST: conv=thiscall args={0x10003|7},int,int ret=int seeds=256 poke=0x4F000104:{0|1|1|1|1}
// PON_TEST: stub=0x000CA146:{0|1|1|1} out=0x000CA146:1:{0|1|0|0} stub=0x000D00CE:{0|0|0|1|0|1} stub=0x000CE707:{1}
PON_FUNC(0x000D0D51) BOOL CNP3::captureAndReleasePreset(u16 id, u32 a2, u32 a3) {
    BOOL listed = FALSE;
    if (!m_isSetup)
        return FALSE;
    if (!getIsPresetListed(id, &listed)) {
        RimTrace("CNP3::captureAndReleasePreset():  Failed to determine if Preset %u is listed!\n", (u32)id);
        return FALSE;
    }
    if (listed == TRUE)
        return TRUE;
    u32 i = id;
    if (capturePreset(id, 1, a2, a3, (u32)&callbackPresetAutoRelease, i, FALSE, FALSE))
        return TRUE;
    RimTrace("CNP3::captureAndReleasePreset():  Unloading aged Presets due to Preset capture failure!\n");
    unloadAgedPresets(FALSE);
    if (capturePreset(id, 1, a2, a3, (u32)&callbackPresetAutoRelease, i, FALSE, FALSE))
        return TRUE;
    RimTrace("CNP3::captureAndReleasePreset():  Unloading ALL aged Presets due to Preset capture failure!\n");
    unloadAgedPresets(TRUE);
    if (capturePreset(id, 1, a2, a3, (u32)&callbackPresetAutoRelease, i, FALSE, FALSE))
        return TRUE;
    RimTrace("CNP3::captureAndReleasePreset():  Failed to capture Preset (ID %u)!\n", i);
    return FALSE;
}

// Captures the wave of a sample instance's sample, with the audio manager's
// callback for that instance; retries after unloading aged presets.
// PON_TEST: conv=thiscall args={2|5},{0x10003|7},{0|1},int,int,int,int,int,int,int,int,int,int ret=int seeds=256
// PON_TEST: poke=0x4F000104:{0|1|1|1|1|1} poke=0x4F000118:0x40300100 poke=0x40300100:{4|8} poke=0x40300104:0x40310000
// PON_TEST: poke=0x4031000C:{-1|0x800} poke=0x4F000524:0x100 poke=0x0030ACA8:0x40800100
// PON_TEST: stub=0x000E9BB0:{0|0|0|1|0|1|1} stub=0x000CE707:{1}
PON_FUNC(0x000D0E37) BOOL CNP3::captureSampleForSampleInstance(s32 index, u32 sampleId, s32 kind, u32 offset, u32 a5, u32 a6,
                                                              u32 a7, u32 a8, u32 a9, u32 a10, u32 a11, u32 a12, u32 a13) {
    if (!m_isSetup)
        return FALSE;
    u32 position;
    if (kind != 1) {
        u32 id = (u16)sampleId;
        if (id >= m_sampleIndex->m_count) {
            RimTrace("CNP3::captureSampleForSampleInstance():  Invalid Sample ID %i!\n", id);
            return FALSE;
        }
        u32 value = m_sampleIndex->m_entries[id].m_value;
        if (value == 0xFFFFFFFF) {
            RimTrace("CNP3::captureSampleForSampleInstance():  Sample %i is not in Global WAD!\n", id);
            return FALSE;
        }
        position = value;
    } else {
        position = m_sourceOffset[1] + offset;
    }
    u32 callback = (u32)&callbackAudioMan;
    CSingleton<CAudioManFront>::create();
    if (CSingleton<CAudioManFront>::s_instance->captureWave(sampleId, kind, position, a5, a6, a7, a8, a9, a10, a11, callback,
                                                            index, 0, a12, a13))
        return TRUE;
    RimTrace("CNP3::captureSampleForSampleInstance():  Unloading aged Presets due to Sample capture failure!\n");
    unloadAgedPresets(FALSE);
    CSingleton<CAudioManFront>::create();
    if (CSingleton<CAudioManFront>::s_instance->captureWave(sampleId, kind, position, a5, a6, a7, a8, a9, a10, a11, callback,
                                                            index, 0, a12, a13))
        return TRUE;
    RimTrace("CNP3::captureSampleForSampleInstance():  Unloading ALL aged Presets due to Sample capture failure!\n");
    unloadAgedPresets(TRUE);
    CSingleton<CAudioManFront>::create();
    if (CSingleton<CAudioManFront>::s_instance->captureWave(sampleId, kind, position, a5, a6, a7, a8, a9, a10, a11, callback,
                                                            index, 0, a12, a13))
        return TRUE;
    RimTrace("CNP3::captureSampleForSampleInstance():  Failed to capture Wave for Sample %i!\n", (u32)(u16)sampleId);
    return FALSE;
}

// Plays a play state for a sample instance: queued (handles -1) when not
// enough voices are free, else started; retries after unloading aged presets.
// PON_TEST: conv=thiscall args={2|5},int,int,int,ptr,ptr ret=int seeds=256 poke=0x4F000104:{0|1|1|1|1}
// PON_TEST: poke=0x0030ACA8:0x40800100 stub=0x000E9DE3:{0|1|1|1} out=0x000E9DE3:2:{0|1|1}
// PON_TEST: stub=0x000E9F0F:{0|1} stub=0x000E9DFE:{0|0|0|1|0|1|1} stub=0x000CE707:{1}
PON_FUNC(0x000D0F98) BOOL CNP3::capturePlayState(s32 index, u32 a2, u32 a3, u32 a4, s32* outHandle1, s32* outHandle2) {
    BOOL enough = FALSE;
    if (!m_isSetup)
        return FALSE;
    CSingleton<CAudioManFront>::create();
    if (!CSingleton<CAudioManFront>::s_instance->getAreVoicesFree(a2, a3, &enough)) {
        RimTrace("CNP3::capturePlayState():  Failed to determine if enough Voices are free to play!\n");
        return FALSE;
    }
    u32 callback = (u32)&callbackAudioMan;
    if (!enough) {
        *outHandle1 = -1;
        *outHandle2 = -1;
        CSingleton<CAudioManFront>::create();
        if (CSingleton<CAudioManFront>::s_instance->queuePlayState(a2, a3, a4, callback, index, 0))
            return TRUE;
        return FALSE;
    }
    CSingleton<CAudioManFront>::create();
    if (CSingleton<CAudioManFront>::s_instance->playPlayState(a2, a3, callback, index, 0, outHandle1, outHandle2))
        return TRUE;
    RimTrace("CNP3::capturePlayState():  Unloading aged Presets due to Preset play failure!\n");
    unloadAgedPresets(FALSE);
    CSingleton<CAudioManFront>::create();
    if (CSingleton<CAudioManFront>::s_instance->playPlayState(a2, a3, callback, index, 0, outHandle1, outHandle2))
        return TRUE;
    RimTrace("CNP3::capturePlayState():  Unloading ALL aged Presets due to Preset play failure!\n");
    unloadAgedPresets(TRUE);
    CSingleton<CAudioManFront>::create();
    if (CSingleton<CAudioManFront>::s_instance->playPlayState(a2, a3, callback, index, 0, outHandle1, outHandle2))
        return TRUE;
    RimTrace("CNP3::capturePlayState():  Failed to play PlayState!\n");
    return FALSE;
}

// Captures the preset a preset instance plays (its load reports through
// callbackPreset); a preset already listed only gains a user, and when it is
// loaded already the instance is told at once.
// PON_TEST: conv=thiscall args={2|5},{0x10003|7},int,int,int,0x40400100 ret=int seeds=256
// PON_TEST: poke=0x4F000104:{0|1|1|1|1|1|1} poke=0x4F000120:0x40300100 poke=0x40300100:{4|8} poke=0x40300104:0x40310000
// PON_TEST: poke=0x4031000C:{-1|0x800} poke=0x4F000144:0x0028CF44 poke=0x4F0003B0:0x0027EC44 stub=0x000CB494:{0|1}
// PON_TEST: stub=0x000CE707:{1} stub=0x000CF513:{2|5} stub=0x000D3FE7:{0|1|1|1|1} stub=0x000CA146:{0|1|1|1}
// PON_TEST: out=0x000CA146:1:{0|1|1} stub=0x0014B2B4:{0|1|1} out=0x0014B2B4:1:{3|4} stub=0x00014878:{0x40500100}
// PON_TEST: stub=0x000C9A1B:{1} stub=0x000C9A4F:{0|1} stub=0x000D4314:{1} stub=0x000CC13D:{0|1|1} out=0x000CC13D:1:{5|6}
// PON_TEST: stub=0x000D38F5:{1}
PON_FUNC(0x000D10D6) BOOL CNP3::capturePresetForPresetInstance(s32 instanceIndex, u16 id, u32 a3, u32 a4, u32 a5, s32* outIndex) {
    CNP3Preset preset;
    BOOL listed = FALSE;
    if (!m_isSetup)
        return FALSE;
    u32 i = id;
    if (i >= m_presetIndex->m_count) {
        RimTrace("CNP3::capturePresetForPresetInstance():  Invalid Preset ID %i!\n", i);
        return FALSE;
    }
    CNP3IndexEntry* entry = &m_presetIndex->m_entries[i];
    if (entry->m_value == 0xFFFFFFFF) {
        RimTrace("CNP3::capturePresetForPresetInstance():  Preset %i is not in Global WAD!\n", i);
        return FALSE;
    }
    *outIndex = -1;
    CChain<CNP3Preset>* presets = NP3_PRESETS();
    if (presets->isFull() == TRUE) {
        RimTrace("CNP3::capturePresetForPresetInstance():  Unloading aged Presets due to Preset list being full!\n");
        unloadAgedPresets(FALSE);
    }
    if (!preset.setup(CChain_NP3Preset_GetFreeIndex_000CF513(presets), id, entry->m_value, a3, a4, a5,
                      (u32)&callbackPreset, i)) {
        RimTrace("CNP3::capturePresetForPresetInstance():  Failed to setup new Preset!\n");
        return FALSE;
    }
    if (!getIsPresetListed(id, &listed)) {
        RimTrace("CNP3::capturePresetForPresetInstance():  Failed to determine if given Preset is listed!\n");
        return FALSE;
    }
    if (listed == TRUE) {
        if (!presets->findIndex(&preset, outIndex, 1, -1)) {
            RimTrace("CNP3::capturePresetForPresetInstance():  Failed to search Preset list for duplicate!\n");
            return FALSE;
        }
        (*presets)[*outIndex]->addRef();
        if ((*presets)[*outIndex]->getIsLoaded() == TRUE)
            (*NP3_PRESET_INSTANCES())[instanceIndex]->onPresetLoaded();
    } else {
        if (!addPreset(&preset, outIndex)) {
            RimTrace("CNP3::capturePresetForPresetInstance():  Failed to add Preset!\n");
            return FALSE;
        }
        (*presets)[*outIndex]->load();
    }
    return TRUE;
}

// Sets the NoisePilot3 heap up (cdecl; a static member, name descriptive).
// PON_TEST: args=int,int,int ret=int poke=0x0030ACF4:0x40300000 poke=0x40300000:0x0029AFA8 stub=0x000EED20:{0x40300000}
PON_FUNC(0x000D1278) BOOL CNP3::setupHeap(u32 size, u32 count, u32 align) {
    return CHeap::getInstance()->setup(size, count, align);
}
