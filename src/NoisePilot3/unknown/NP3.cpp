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
#include "NoisePilot3/unknown/NP3Views.h"
#include "unknown/RimTrace.h"

extern "C" int sprintf(char* buffer, const char* format, ...);   // CRT 0x001FA2C8 (config/symbols.tsv)

// ---- other translation units -------------------------------------------------------------------
PON_REF(0x002EA6D8, &CSingleton<CNP3>::s_instance);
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
PON_REF(0x000C9A4F, &CNP3Preset::getIsAged);

// NP3Group.cpp's members (bound here too, so this file links on its own).
PON_REF(0x000D180F, &CNP3PresetData::clear);
PON_REF(0x000D18BD, &CNP3PresetData::operator=);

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
    if (i >= *m_presetIndex) {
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
PON_FUNC(0x000CA0F5) BOOL CNP3::setPresetsChanged() {
    if (!m_isSetup)
        return FALSE;
    m_presetsChanged = TRUE;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|2}
PON_FUNC(0x000CA104) BOOL CNP3::setPresetInstancesChanged() {
    if (!m_isSetup)
        return FALSE;
    m_presetInstancesChanged = TRUE;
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
