// NP3PresetInstance.cpp - CNP3PresetInstance (see NP3PresetInstance.h),
// 0x000D41CC-0x000D591C.
//
// Bounds (no __FILE__ string): the .rdata of this unit is the
// CNP3PresetInstance vftable (0x0028F194, right after NP3Preset.cpp's last
// message) and the "CNP3PresetInstance::..." messages (to 0x0029044B); the
// resource manager's messages follow (0x0029044C). The code starts with two
// CNP3SampleInstance flag setters only this file calls (0x000D41CC,
// 0x000D41E2) and ends with update() (0x000D578D); the resource manager's code
// starts at 0x000D591D. File name after the class (a hypothesis).
#include "NoisePilot3/unknown/NP3PresetInstance.h"

#include "NoisePilot3/unknown/NP3.h"
#include "NoisePilot3/unknown/NP3Preset.h"
#include "NoisePilot3/unknown/NP3SampleInstance.h"
#include "NoisePilot3/unknown/Sleeper.h"
#include "NoisePilot3/unknown/Utility.h"
#include "unknown/RimTrace.h"

// ---- other translation units -------------------------------------------------------------
PON_REF(0x002EA6D8, &CSingleton<CNP3>::s_instance);
PON_REF(0x00022E10, &CSingleton<CNP3>::create);
PON_REF(0x0002BEFB, &CSingleton<CSleeper>::create);
PON_REF(0x002EB6A4, &CSingleton<CSleeper>::s_instance);
PON_REF(0x000F0405, &CSleeper::sleep);
PON_REF(0x000F07DB, &NP3_RandomRange);

// The audio manager's front end and the mix manager (other files): only what
// is called here, as free __thiscall functions (names descriptive).
class CAudioManFront;
class CNP3MixMan;
PON_REF(0x000CB5B9, &CSingleton<CAudioManFront>::create);
PON_REF(0x0030ACA8, &CSingleton<CAudioManFront>::s_instance);
PON_REF(0x00022E2B, &CSingleton<CNP3MixMan>::create);
PON_REF(0x002EA6DC, &CSingleton<CNP3MixMan>::s_instance);
// The listener's position (out: a pointer to the audio manager's vector).
BOOL __thiscall CAudioManFront_GetListener_000E9DAD(CAudioManFront* self, CAudioManVector** position, void* a2,
                                                    void* a3);
PON_REF(0x000E9DAD, &CAudioManFront_GetListener_000E9DAD);
// "CNP3MixMan::getGroupMixingGain()" (emitted in CIMS's file).
BOOL __thiscall CNP3MixMan_GetGroupMixingGain_000C78E3(CNP3MixMan* self, u32 category, f32* out);
PON_REF(0x000C78E3, &CNP3MixMan_GetGroupMixingGain_000C78E3);

// The audio manager's conversions (AudioManUtility.cpp; unrounded ST0).
x87 NP3_SemitonesToScalar_000E3853(f32 semitones);
PON_REF(0x000E3853, &NP3_SemitonesToScalar_000E3853);
x87 NP3_DbToScalar_000E3917(f32 db);
PON_REF(0x000E3917, &NP3_DbToScalar_000E3917);
// TRUE when the console's audio output is Dolby Digital surround (AudioManUtility.cpp).
BOOL NP3_GetIsSurroundAC3_000E39C8();
PON_REF(0x000E39C8, &NP3_GetIsSurroundAC3_000E39C8);
// CAudioManVector::getDistance (AudioManVector.cpp).
PON_REF(0x000E3D79, &CAudioManVector::getDistance);

// Flag setters folded with other classes' (NP3.cpp's names): bit 1 ("fast
// loaded") / bit 2 ("faster loaded") of an instance's flags.
BOOL __thiscall NP3_SetFlag2_000C99F1(CNP3Instance* self, BOOL on);
PON_REF(0x000C99F1, &NP3_SetFlag2_000C99F1);
BOOL __thiscall NP3_SetFlag4_000E3EBC(CNP3Instance* self, BOOL on);
PON_REF(0x000E3EBC, &NP3_SetFlag4_000E3EBC);

// Preset instances waiting for their master preset (.bss). Name descriptive.
extern s32 g_np3PresetInstancesLoading_0030ACB8;
PON_REF(0x0030ACB8, &g_np3PresetInstancesLoading_0030ACB8);

#define NP3_MIN_GAIN 0.0001f

static inline CNP3* np3() {
    return CSingleton<CNP3>::getInstance();
}

// The halfwords of a preset layer (CNP3PresetLayer, NP3Group.h) as this file
// reads them (names descriptive).
struct NP3Layer {
    u16 m_sampleId;       // 0x00
    u16 m_flags;          // 0x02 1/2/4 sample instance flags 0x800/0x1000/0x2000 (4: positional),
                          //      8 bend back to zero, 0x10 re-randomize when looping,
                          //      0x20 / 0x200 aux gain / pitch for the player, 0x40 LFE,
                          //      0x80 all channels, 0x100 priority + 1, 0x400 / 0x800 player only / never
    s16 m_gain;           // 0x04 hundredths of a dB
    s16 m_auxGain;        // 0x06
    s16 m_gainRange;      // 0x08 random +-
    s16 m_pitch;          // 0x0A hundredths of a semitone
    s16 m_auxPitch;       // 0x0C
    s16 m_pitchRange;     // 0x0E random +-
    s16 m_bend;           // 0x10 pitch bend, hundredths of a semitone
    u16 m_bendTime;       // 0x12
    u16 m_14;             // 0x14
    u16 m_delay;          // 0x16
    u16 m_delayRange;     // 0x18 random +-
    u16 m_reverb;         // 0x1A hundredths
    u16 m_minDistance;    // 0x1C
    u16 m_maxDistance;    // 0x1E
};
static inline const NP3Layer* np3Layer(const CNP3PresetLayer* layer) {
    return (const NP3Layer*)layer;
}

// The global group of a group category (as NP3.cpp's np3GlobalGroup).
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

// "pi": a set-up preset instance at `this` with the real vftable (its virtual
// calls reach the original slots), three layers started.
// PON_FIXTURE pi: poke=0x4F000100:0x0028F194 poke=0x4F000104:{0x100|0x101|0x107|0x1100|0x900|0x500|0x300}
// PON_FIXTURE pi: poke=0x4F000108:{5|0x30} poke=0x4F00010C:{0x1234|0x10077} poke=0x4F00010E:0 poke=0x4F00011C:0x0028A95C
// PON_FIXTURE pi: poke=0x4F000164:{2|-1} poke=0x4F00016C:{3|1|0|5} poke=0x4F000174:{7|-1} poke=0x4F000178:{-1|9}
// PON_FIXTURE pi: poke=0x4F00017C:{4|-1}
// "np3": the engine at 0x40800100, a master preset at 0x40700100 (data
// +0xB0, layers at 0x40300000), its group at 0x40600100, a sample instance
// (with its vftable) at 0x40500100.
// PON_FIXTURE np3: poke=0x002EA6D8:0x40800100 stub=0x000C9EF8:{0|1|1|1|1|1} out=0x000C9EF8:1:0x40700100
// PON_FIXTURE np3: poke=0x407001BC:0x40300000 stub=0x000C9FDE:{1|1|1|1|0} out=0x000C9FDE:1:0x40600100
// PON_FIXTURE np3: stub=0x000C9EC4:{1|1|1|1|0} out=0x000C9EC4:1:0x40500100 poke=0x40500100:0x00290C2C

// ==== CNP3SampleInstance's flag setters ===================================================================

// PON_TEST: conv=thiscall args={0|1|2} ret=int poke=0x4F000104:{0|0x8000|0xFFFFFFFF}
PON_FUNC(0x000D41CC) BOOL CNP3SampleInstance::setFlag8000(BOOL on) {
    if (on == TRUE)
        m_flags |= FLAG_8000;
    else
        m_flags &= ~FLAG_8000;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|2} ret=int poke=0x4F000104:{0|0x10000|0xFFFFFFFF}
PON_FUNC(0x000D41E2) BOOL CNP3SampleInstance::setFlag10000(BOOL on) {
    if (on == TRUE)
        m_flags |= FLAG_10000;
    else
        m_flags &= ~FLAG_10000;
    return TRUE;
}

// ==== construction ===================================================================================

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000104:{0|0xFFFFFFFF|0x1F00}
PON_FUNC(0x000D41F7) CNP3PresetInstance::CNP3PresetInstance() {
    m_flags &= ~(FLAG_SETUP | FLAG_STOP);
    m_presetIndex = -1;
    m_state = STATE_NONE;
    m_time = 0.0f;
    m_numLayers = 0;
    m_priority = 0;
    for (s32 i = 0; i < 32; i++)
        m_sampleInstances[i] = -1;
    m_flags &= ~(FLAG_PLAYING | FLAG_800);
    m_numCaptured = 0;
    m_numCaptureFailed = 0;
    m_numDone = 0;
}

// vftable slot 24: a preset.
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000D4240) s32 CNP3PresetInstance::getType() {
    return NP3_TYPE_PRESET;
}

// vftable slot 25: the base's copy, then (when the other one is set up) a
// fresh set-up and this class's state.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr seeds=128 use=pi poke=0x40000104:{0|0x100|0x1FF}
// PON_TEST: poke=0x4000010C:{0x22|0x10022} stub=0x000D444D:{1|1|0}
PON_FUNC(0x000D4244) CNP3PresetInstance& CNP3PresetInstance::operator=(const CNP3PresetInstance& other) {
    if (this != &other) {
        CNP3Instance::operator=(other);
        shutdown();
        if (other.m_flags & FLAG_SETUP) {
            if (setup(other.m_index, other.m_soundId, other.m_callback, other.m_user1, other.m_user2) == TRUE) {
                m_state = other.m_state;
                m_presetIndex = other.m_presetIndex;
                m_pauseCount = other.m_pauseCount;
                m_time = other.m_time;
                m_numLayers = other.m_numLayers;
                m_priority = other.m_priority;
                for (s32 i = 0; i < 32; i++)
                    m_sampleInstances[i] = other.m_sampleInstances[i];
                m_numCaptured = other.m_numCaptured;
                m_numCaptureFailed = other.m_numCaptureFailed;
                m_numDone = other.m_numDone;
            } else {
                RimTrace("CNP3PresetInstance::operator=():  Failed to setup this Preset instance!\n");
            }
        }
    }
    return *this;
}

// vftable slot 28.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100|0x100} poke=0x4F000160:{0|0|3}
PON_FUNC(0x000D42F3) BOOL CNP3PresetInstance::play() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (m_state == STATE_NONE) {
        m_state = STATE_READY;
        return TRUE;
    }
    RimTrace("CNP3PresetInstance::play():  Preset instance is not in the none state!\n");
    return FALSE;
}

// ==== events ===========================================================================================

// The master preset is loaded (CNP3::callbackPreset).
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100|0xFFFFFEFF}
PON_FUNC(0x000D4314) BOOL CNP3PresetInstance::onPresetLoaded() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    m_state = STATE_LOADED_MASTER;
    return TRUE;
}

// The master preset failed to load.
// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x0028F194 poke=0x4F000104:{0|0x100} poke=0x0030ACB8:{1|5}
PON_FUNC(0x000D4325) BOOL CNP3PresetInstance::onPresetFailed() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    g_np3PresetInstancesLoading_0030ACB8--;
    m_state = STATE_UNLOADED;
    notify(1);
    return TRUE;
}

// PON_TEST: conv=thiscall args=int,int ret=int poke=0x4F000104:{0|0x100} poke=0x4F00016E:{0|1|0xFFFF}
PON_FUNC(0x000D4346) BOOL CNP3PresetInstance::onSampleInstanceCaptured(u32 layer, s32 sampleIndex) {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    m_numCaptured++;
    return TRUE;
}

// PON_TEST: conv=thiscall args=int,int ret=int poke=0x4F000104:{0|0x100} poke=0x4F000170:{0|1|0xFFFF}
PON_FUNC(0x000D4356) BOOL CNP3PresetInstance::onSampleInstanceCaptureFailed(u32 layer, s32 sampleIndex) {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    m_numCaptureFailed++;
    RimTrace("CNP3PresetInstance():  Received sample instance capture failed note!  This shouldn't happen!\n");
    return TRUE;
}

// A layer's sample instance is done: its slot is freed.
// PON_TEST: conv=thiscall args={0|3|31},int ret=int poke=0x4F000104:{0|0x100} poke=0x4F000172:{0|1|0xFFFF}
PON_FUNC(0x000D4375) BOOL CNP3PresetInstance::onSampleInstanceDone(u32 layer, s32 sampleIndex) {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    m_sampleInstances[layer] = -1;
    m_numDone++;
    return TRUE;
}

// ==== states (1/2) =====================================================================================

// STATE_CAPTURING: once every layer's sample was captured or failed; a
// failure stops the instance.
// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x4F000100:0x0028F194 poke=0x4F00016C:{2|3|0|0x80}
// PON_TEST: poke=0x4F00016E:{0|1|2|3|0x8000} poke=0x4F000170:{0|0|1|2|0x8000} poke=0x0030ACB8:{1|5}
PON_FUNC(0x000D4392) BOOL CNP3PresetInstance::stateCapturing() {
    u16 failed = m_numCaptureFailed;
    if (m_numCaptured + failed >= m_numLayers) {
        if (failed != 0) {
            g_np3PresetInstancesLoading_0030ACB8--;
            m_state = STATE_PRE_STOPPING;
            notify(1);
        } else {
            m_state = STATE_CAPTURED;
        }
    }
    return TRUE;
}

// STATE_CAPTURED: loaded (event 0).
// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x0028F194 poke=0x0030ACB8:{1|5}
PON_FUNC(0x000D43CF) BOOL CNP3PresetInstance::stateCaptured() {
    g_np3PresetInstancesLoading_0030ACB8--;
    m_state = STATE_LOADED;
    notify(0);
    return TRUE;
}

// STATE_PRE_PLAYING: playing from time 0 (event 2).
// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x0028F194 poke=0x4F000104:{0|0x100|0xFFFFFBFF}
PON_FUNC(0x000D43E7) BOOL CNP3PresetInstance::statePrePlaying() {
    m_time = 0.0f;
    m_state = STATE_PLAYING;
    notify(2);
    m_flags |= FLAG_PLAYING;
    return TRUE;
}

// STATE_STOPPING: stopped once every layer is done (event 7 after playing).
// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x0028F194 poke=0x4F000104:{0x100|0x500}
// PON_TEST: poke=0x4F00016C:{2|3|0x80} poke=0x4F000172:{2|3|0x80|0x180}
PON_FUNC(0x000D4409) BOOL CNP3PresetInstance::stateStopping() {
    if (m_numDone == m_numLayers) {
        m_state = STATE_STOPPED;
        if (m_flags & FLAG_PLAYING)
            notify(7);
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x0028F194 stub=0x000D2059:{0|1}
PON_FUNC(0x000D442C) BOOL CNP3PresetInstance::setInitialSettings() {
    if (!setPan(1.0f)) {
        RimTrace("CNP3PresetInstance::setInitialSettings():  Failed to set initial reverb wetness!\n");
        return FALSE;
    }
    return TRUE;
}

// vftable slot 3: the base's set-up, then this class's state.
// PON_TEST: conv=thiscall args=int,{0x22|0x10022},ptr,int,int ret=int poke=0x4F000100:0x0028F194
// PON_TEST: poke=0x4F000104:{0|0|0x100|0xFFFFFEFF} stub=0x000D1CE6:{0|1|1} stub=0x000D442C:{0|1}
PON_FUNC(0x000D444D) BOOL CNP3PresetInstance::setup(s32 index, u16 soundId, NP3InstanceCallback callback, u32 user1,
                                                    u32 user2) {
    if (m_flags & FLAG_SETUP)
        return TRUE;
    if (!CNP3Instance::setup(index, soundId, callback, user1, user2)) {
        RimTrace("CNP3PresetInstance::setup():  Failed to setup base!\n");
        shutdown();
        return FALSE;
    }
    m_flags &= ~FLAG_STOP;
    m_state = STATE_NONE;
    m_presetIndex = -1;
    m_time = 0.0f;
    m_numLayers = 0;
    m_priority = 0;
    for (s32 i = 0; i < 32; i++)
        m_sampleInstances[i] = -1;
    m_numCaptured = 0;
    m_numCaptureFailed = 0;
    m_numDone = 0;
    m_flags = (m_flags & ~(FLAG_PLAYING | FLAG_800)) | FLAG_SETUP;
    setInitialSettings();
    return TRUE;
}

// A sample instance's native / aux gain and pitch from the layer: a random
// value in base +- range for the native one, the aux one offset from it by
// (aux - base).
// PON_TEST: conv=thiscall args=ptr,ptr ret=int seeds=128 poke=0x40000100:0x00290C2C poke=0x40100104:{0|-300|1200}
// PON_TEST: poke=0x40100106:{0|-600|0x8000} poke=0x40100108:{0|100|-100|0x8000} poke=0x4010010A:{0|-1200|700}
// PON_TEST: poke=0x4010010C:{0|1200} poke=0x4010010E:{0|50|-50|0x8000}
// PON_TEST: stub=0x000F07DB:{0|-300|-200|1150|7|0x80000000}
// PON_TEST: stub=0x000E3917:f{1|0.5|0.7079457843841379} stub=0x000E3853:f{1|2|1.0594630943592953}
// PON_TEST: stub=0x000D69D0:{1|1|1|1|1|0} stub=0x000D6A0B:{1|1|1|1|0} stub=0x000D6A46:{1|1|1|0} stub=0x000D6A81:{1|1|0}
PON_FUNC(0x000D44E8) BOOL CNP3PresetInstance::setSampleInstanceLoopingSettings(CNP3SampleInstance* instance,
                                                                               const CNP3PresetLayer* layer) {
    const NP3Layer* l = np3Layer(layer);
    s32 base = l->m_gain;
    s32 aux = l->m_auxGain;
    s32 range = l->m_gainRange;
    if (range < 0)
        range = -range;
    range = (s16)range;
    s32 r = NP3_RandomRange(base - range, base + range);
    f32 nativeGain = (f32)NP3_DbToScalar_000E3917((f32)r * 0.01f);
    f32 auxGain = (f32)NP3_DbToScalar_000E3917((f32)(r - base + aux) * 0.01f);
    if (!instance->setNativeGain(nativeGain)) {
        RimTrace("CNP3PresetInstance::setSampleInstanceLoopingSettings():  Failed to set native gain!\n");
        return FALSE;
    }
    if (!instance->setAuxGain(auxGain)) {
        RimTrace("CNP3PresetInstance::setSampleInstanceLoopingSettings():  Failed to set aux gain!\n");
        return FALSE;
    }
    base = l->m_pitch;
    aux = l->m_auxPitch;
    range = l->m_pitchRange;
    if (range < 0)
        range = -range;
    range = (s16)range;
    r = NP3_RandomRange(base - range, base + range);
    f32 nativePitch = (f32)NP3_SemitonesToScalar_000E3853((f32)r * 0.01f);
    f32 auxPitch = (f32)NP3_SemitonesToScalar_000E3853((f32)(r - base + aux) * 0.01f);
    if (!instance->setNativePitch(nativePitch)) {
        RimTrace("CNP3PresetInstance::setSampleInstanceLoopingSettings():  Failed to set native pitch!\n");
        return FALSE;
    }
    if (!instance->setAuxPitch(auxPitch)) {
        RimTrace("CNP3PresetInstance::setSampleInstanceLoopingSettings():  Failed to set aux pitch!\n");
        return FALSE;
    }
    return TRUE;
}

// vftable slot 4: stops, updates until done, then resets.
// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x0028F194 poke=0x4F000104:{0xFFFFFFFF|0x100|0xD00}
// PON_TEST: poke=0x4F000160:{0|0|8|8} poke=0x002EB6A4:0x40800100 stub=0x000D578D:{1} out=0x000D578D:ecx@0x60:{0|8|0}
PON_FUNC(0x000D4638) BOOL CNP3PresetInstance::shutdown() {
    stop();
    while (m_state != STATE_NONE) {
        CSleeper::getInstance()->sleep(16666);
        update(0.0f, 1.0f);
    }
    CNP3Instance::shutdown();
    m_flags &= ~FLAG_STOP;
    m_presetIndex = -1;
    m_state = STATE_NONE;
    m_numLayers = 0;
    m_priority = 0;
    m_time = 0.0f;
    for (s32 i = 0; i < 32; i++)
        m_sampleInstances[i] = -1;
    m_flags &= ~(FLAG_SETUP | FLAG_PLAYING | FLAG_800);
    m_numCaptured = 0;
    m_numCaptureFailed = 0;
    m_numDone = 0;
    return TRUE;
}

// vftable slot 5: the first pause pauses every layer's sample instance.
// PON_TEST: conv=thiscall ret=int seeds=128 use=pi poke=0x4F00010E:{0|0|0|2} poke=0x002EA6D8:0x40800100
// PON_TEST: stub=0x000CACF9:{0|1|1} stub=0x000D1E22:{1|1|0}
PON_FUNC(0x000D46B5) BOOL CNP3PresetInstance::pause() {
    u32 flags = m_flags;
    if (!(flags & FLAG_SETUP))
        return FALSE;
    if (flags & FLAG_NO_PAUSE)
        return TRUE;
    if (m_pauseCount == 0) {
        CNP3* engine = np3();
        for (u8 i = 0; i < m_numLayers; i++) {
            s32 handle = m_sampleInstances[i];
            if (handle != -1 && !engine->pause(handle, NP3_TYPE_SAMPLE))
                RimTrace("CNP3PresetInstance::pause():  Failed to pause layer %i!\n", (u32)i);
        }
    }
    if (!CNP3Instance::pause()) {
        RimTrace("CNP3PresetInstance::pause():  Failed to pause base!\n");
        return FALSE;
    }
    return TRUE;
}

// vftable slot 6: the last resume resumes every layer's sample instance.
// PON_TEST: conv=thiscall args={0|1} ret=int seeds=128 use=pi poke=0x4F00010E:{0|1|1|2}
// PON_TEST: poke=0x002EA6D8:0x40800100 stub=0x000CAD68:{0|1|1} stub=0x000D1E32:{1|1|0}
// PON_TEST: out=0x000D1E32:ecx@0xC:{0x00000022|0x00010022}
PON_FUNC(0x000D4731) BOOL CNP3PresetInstance::resume(BOOL all) {
    u32 flags = m_flags;
    if (!(flags & FLAG_SETUP))
        return FALSE;
    if (flags & FLAG_NO_PAUSE)
        return TRUE;
    if (m_pauseCount == 0)
        return TRUE;
    if (!CNP3Instance::resume(all)) {
        RimTrace("CNP3PresetInstance::resume():  Failed to resume base!\n");
        return FALSE;
    }
    if (m_pauseCount == 0) {
        CNP3* engine = np3();
        for (u8 i = 0; i < m_numLayers; i++) {
            s32 handle = m_sampleInstances[i];
            if (handle != -1 && !engine->resume(handle, NP3_TYPE_SAMPLE, all))
                RimTrace("CNP3PresetInstance::pause():  Failed to resume layer %i!\n", (u32)i);
        }
    }
    return TRUE;
}

// A sample instance could not start: its group plays one sample less.
// PON_TEST: conv=thiscall args=int,int ret=int use=pi use=np3
PON_FUNC(0x000D47C0) BOOL CNP3PresetInstance::onSampleInstancePlayingFailed(u32 layer, s32 sampleIndex) {
    CNP3* engine = np3();
    CNP3Preset* preset = NULL;
    CNP3Group* group = NULL;
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (!engine->getPreset(m_presetIndex, &preset)) {
        RimTrace("CNP3PresetInstance::onSampleInstancePlayingFailed():  Failed to get master Preset!\n");
        return FALSE;
    }
    if (!engine->getGroup(preset->m_data.m_06, &group)) {
        RimTrace("CNP3PresetInstance::onSampleInstancePlayingFailed():  Failed to get master Preset's Group!\n");
        return FALSE;
    }
    group->subtractNumSampleInstancesPlaying(1);
    return TRUE;
}

// A sample instance stopped: its group plays one sample less.
// PON_TEST: conv=thiscall args=int,int ret=int use=pi use=np3
PON_FUNC(0x000D4837) BOOL CNP3PresetInstance::onSampleInstanceStopped(u32 layer, s32 sampleIndex) {
    CNP3* engine = np3();
    CNP3Preset* preset = NULL;
    CNP3Group* group = NULL;
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (!engine->getPreset(m_presetIndex, &preset)) {
        RimTrace("CNP3PresetInstance::onSampleInstanceStopped():  Failed to get master Preset!\n");
        return FALSE;
    }
    if (!engine->getGroup(preset->m_data.m_06, &group)) {
        RimTrace("CNP3PresetInstance::onSampleInstanceStopped():  Failed to get master Preset's Group!\n");
        return FALSE;
    }
    group->subtractNumSampleInstancesPlaying(1);
    return TRUE;
}

// A sample instance looped: layers with flag 0x10 get new random gains /
// pitches.
// PON_TEST: conv=thiscall args={0|1|0x10002},int ret=int use=pi use=np3 poke=0x40300002:{0x10|0} poke=0x40300022:{0x11|0}
// PON_TEST: stub=0x000D44E8:{0|1}
PON_FUNC(0x000D48AE) BOOL CNP3PresetInstance::onSampleInstanceLooped(u32 layer, s32 sampleIndex) {
    CNP3* engine = np3();
    CNP3Preset* preset = NULL;
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (!engine->getPreset(m_presetIndex, &preset)) {
        RimTrace("CNP3PresetInstance::onSampleInstanceLooped():  Failed to get master Preset!\n");
        return FALSE;
    }
    CNP3PresetLayer* data = &preset->m_data.m_layers[(u16)layer];
    if (np3Layer(data)->m_flags & 0x10) {
        CNP3SampleInstance* instance = NULL;
        if (!engine->getSampleInstance(sampleIndex, &instance)) {
            RimTrace("CNP3PresetInstance::onSampleInstanceLooped():  Failed to get Sample instance!\n");
            return FALSE;
        }
        if (!setSampleInstanceLoopingSettings(instance, data)) {
            RimTrace("CNP3PresetInstance::onSampleInstanceLooped():  Failed to re-figure Sample instance's looping "
                     "settings!\n");
            return FALSE;
        }
    }
    return TRUE;
}

// STATE_READY: captures the master preset (fast / faster from the base flags).
// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x0028F194 poke=0x4F000104:{0x100|0x102|0x104|0x300|0x107}
// PON_TEST: poke=0x4F00010C:{0x1234|0x10077} poke=0x002EA6D8:0x40800100 stub=0x000D10D6:{0|1|1} poke=0x0030ACB8:{0|3}
PON_FUNC(0x000D4948) BOOL CNP3PresetInstance::stateReady() {
    if (m_flags & FLAG_STOP) {
        m_state = STATE_DONE;
        return TRUE;
    }
    m_state = STATE_LOADING_MASTER;
    CNP3* engine = np3();
    u32 flags = m_flags;
    if (!engine->capturePresetForPresetInstance(m_index, m_soundId, 1, (flags >> 1) & 1, (flags >> 2) & 1,
                                                &m_presetIndex)) {
        m_state = STATE_UNLOADED;
        notify(1);
        RimTrace("CNP3PresetInstance::stateReady():  Failed to request load of master Preset!\n");
    } else {
        g_np3PresetInstancesLoading_0030ACB8++;
    }
    return TRUE;
}

// STATE_LOADED: presets of flag-1 groups stop when they started too late (15
// frames for groups 10 / 12, else 10); instances started while the game was
// paused stop unless in a front-end group; else play once not paused.
// PON_TEST: conv=thiscall ret=int seeds=256 poke=0x4F000100:0x0028F194 poke=0x002EA6D8:0x40800100
// PON_TEST: stub=0x000C9EF8:{0|1|1|1|1|1} out=0x000C9EF8:1:0x40700100 poke=0x407001B2:{1|0|1|0x101}
// PON_TEST: poke=0x407001B6:{0xC|0xA|0xB|0x1B|0x1C|0|1|2|0x57|0x58|3} poke=0x4F000168:{0x41000000|0x41500000|0x41800000|0x7FC00000}
// PON_TEST: poke=0x4F000104:{0x100|0x900|0x300|0x900} poke=0x4F00010E:{0|0|1}
PON_FUNC(0x000D49BF) BOOL CNP3PresetInstance::stateLoaded() {
    CNP3Preset* preset = NULL;
    if (!np3()->getPreset(m_presetIndex, &preset)) {
        RimTrace("CNP3PresetInstance::stateLoaded():  Failed to get master Preset!\n");
        return FALSE;
    }
    if ((u8)preset->m_data.m_02 & 1) {
        u16 group = preset->m_data.m_06;
        if (group == 0xC || group == 0xA) {
            if (m_time > 15.0f)
                m_flags |= FLAG_STOP;
        } else if (m_time > 10.0f) {
            m_flags |= FLAG_STOP;
        }
    }
    u32 flags = m_flags;
    if (flags & FLAG_800) {
        u16 group = preset->m_data.m_06;
        if (group != 0x1B && group != 0x1C && group != 0 && group != 1 && group != 2 && group != 0x57)
            m_flags = flags | FLAG_STOP;
    }
    if (m_flags & FLAG_STOP)
        m_state = STATE_PRE_STOPPING;
    else if (m_pauseCount == 0)
        m_state = STATE_PRE_PLAYING;
    return TRUE;
}

// STATE_PRE_STOPPING: stops every layer's sample instance.
// PON_TEST: conv=thiscall ret=int seeds=128 use=pi poke=0x002EA6D8:0x40800100 stub=0x000CABF9:{0|1|1}
PON_FUNC(0x000D4A93) BOOL CNP3PresetInstance::statePreStopping() {
    for (u8 i = 0; i < m_numLayers; i++) {
        if (m_sampleInstances[i] != -1) {
            if (!np3()->stop(m_sampleInstances[i], NP3_TYPE_SAMPLE))
                RimTrace("CNP3PresetInstance::statePreStopping():  Failed to stop Sample instance for layer %i!\n",
                         (u32)i);
        }
    }
    m_state = STATE_STOPPING;
    return TRUE;
}

// STATE_UNLOADING: releases the master preset.
// PON_TEST: conv=thiscall ret=int poke=0x4F000164:{-1|3|7} poke=0x002EA6D8:0x40800100 stub=0x000C9DE7:{0|1}
PON_FUNC(0x000D4AE5) BOOL CNP3PresetInstance::stateUnloading() {
    if (m_presetIndex != -1) {
        if (!np3()->releasePreset(m_presetIndex))
            RimTrace("CNP3PresetInstance::stateUnloading():  Failed to release master Preset!\n");
        m_presetIndex = -1;
    }
    m_state = STATE_UNLOADED;
    return TRUE;
}

// A new sample instance's settings from its layer: flags, priority, channel
// gains (all ones with layer flag 0x80; LFE only with 0x04; else by group:
// front only for 11, front pair for 0x1B / 0x1C, rears at half for the others
// -- for the surround groups only on Dolby Digital output), looping settings,
// a random start delay, the capture kind and fast / faster / 0x10000 flags,
// reverb wetness, Doppler factor and (positional layers) position and
// distances.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=int seeds=1024 poke=0x40000100:0x00290C2C
// PON_TEST: poke=0x40000104:{0x100|0x2100|0x2106} poke=0x4F000104:{0x100|0x102|0x104|0x106}
// PON_TEST: poke=0x40100104:{0x000B0300|0x000C6000|0x000A6300|0x000D6400|0x00151000|0x00582000|0x0000FF00|0x00008000}
// PON_TEST: poke=0x40100106:{0x0B|0x0C|0x0A|0x0D|0x15|0x58|0x1B|0x1C|0|1|2|0x16|0x32|0x57|5|0x14|0x17|0x40|0x60}
// PON_TEST: poke=0x40100108:{0x3F800000|0x3FC00000}
// PON_TEST: poke=0x40200102:{0|1|2|4|7|0x80|0x84|0x44|0x04|0x100|0x103} poke=0x40200116:{0|100|5}
// PON_TEST: poke=0x40200118:{0|100|300} poke=0x4020011A:{0|50|100|33|12345|777|0xFFFF|4093} poke=0x4020011C:{0x00C80032|0x01F40000}
// PON_TEST: poke=0x40300104:{0|0x20|0x40|0x80|0x60|0xE0} poke=0x4F000118:{0x3F800000|0x3F000000|0x3DCCCCCD|0x3F1A2B3C|0x3E99999A|0x3F7FFFFF}
// PON_TEST: poke=0x4F000138:{0x3F800000|0x40000000} poke=0x4F00012C:{0x3F800000|0x40000000}
// PON_TEST: poke=0x002EA6D8:0x40800100 poke=0x40800114:{0x3F800000|0x3E800000}
// PON_TEST: stub=0x000D6CD1:{1|1|1|1|1|1|1|1|1|0} stub=0x000E39C8:{0|1} stub=0x000D6FFF:{1|1|1|1|1|1|1|1|0}
// PON_TEST: stub=0x000D44E8:{1|1|1|1|1|1|1|0} stub=0x000F07DB:{0|5|-5|-200|0xFFFFFF00}
// PON_TEST: stub=0x000D6E56:{1|1|1|1|1|1|0} stub=0x000D6F9A:{1|1|1|1|1|0} stub=0x000D6EB4:{1|1|1|1|0}
// PON_TEST: stub=0x000D208B:{1|1|1|0} stub=0x000D6F11:{1|1|0}
PON_FUNC(0x000D4B20) BOOL CNP3PresetInstance::setSampleInstanceInitialSettings(CNP3SampleInstance* instance,
                                                                               const CNP3PresetData* data,
                                                                               const CNP3PresetLayer* layer,
                                                                               const CNP3Preset* preset) {
    const NP3Layer* l = np3Layer(layer);
    BOOL fastLoad = FALSE;
    BOOL fast = FALSE;
    BOOL faster = FALSE;
    BOOL flag10000 = FALSE;
    if (l->m_flags & 1)
        instance->m_flags |= CNP3SampleInstance::FLAG_LAYER_1;
    else
        instance->m_flags &= ~CNP3SampleInstance::FLAG_LAYER_1;
    if (l->m_flags & 2)
        instance->m_flags |= CNP3SampleInstance::FLAG_LAYER_2;
    else
        instance->m_flags &= ~CNP3SampleInstance::FLAG_LAYER_2;
    if (l->m_flags & 4)
        instance->m_flags |= CNP3SampleInstance::FLAG_POSITIONAL;
    else
        instance->m_flags &= ~CNP3SampleInstance::FLAG_POSITIONAL;
    u16 group = data->m_06;
    s32 priority = (s8)data->m_05;
    if (l->m_flags & 0x100) {
        priority++;
        if ((u32)priority > 100)
            priority = 100;
    }
    if (!instance->setPriority(priority)) {
        RimTrace("CNP3PresetInstance::setSampleInstanceInitialSettings():  Failed to set priority!\n");
        return FALSE;
    }
    u32 flags = l->m_flags;
    BOOL ok;
    if (flags & 0x80) {
        ok = instance->setChannelGains(1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
    } else if (flags & 4) {
        f32 lfe = (flags & 0x40) ? 1.0f : NP3_MIN_GAIN;
        ok = instance->setChannelGains(1.0f, 1.0f, 1.0f, lfe, 1.0f, 1.0f);
    } else {
        switch (group) {
        case 0xB:
            ok = instance->setChannelGains(1.0f, 1.0f, 1.0f, NP3_MIN_GAIN, NP3_MIN_GAIN, NP3_MIN_GAIN);
            break;
        case 0x1B:
        case 0x1C:
            ok = instance->setChannelGains(1.0f, 1.0f, NP3_MIN_GAIN, NP3_MIN_GAIN, NP3_MIN_GAIN, NP3_MIN_GAIN);
            break;
        case 0: case 1: case 2:
        case 0x15: case 0x16:
        case 0x32:
        case 0x57: case 0x58:
            if (NP3_GetIsSurroundAC3_000E39C8() == TRUE)
                ok = instance->setChannelGains(1.0f, 1.0f, NP3_MIN_GAIN, NP3_MIN_GAIN, 0.5f, 0.5f);
            else
                ok = instance->setChannelGains(1.0f, 1.0f, NP3_MIN_GAIN, NP3_MIN_GAIN, NP3_MIN_GAIN, NP3_MIN_GAIN);
            break;
        default:
            ok = instance->setChannelGains(1.0f, 1.0f, NP3_MIN_GAIN, NP3_MIN_GAIN, 0.5f, 0.5f);
            break;
        }
    }
    if (!ok) {
        RimTrace("CNP3PresetInstance::setSampleInstanceInitialSettings():  Failed to set channel gains!\n");
        return FALSE;
    }
    if (!setSampleInstanceLoopingSettings(instance, layer)) {
        RimTrace("CNP3PresetInstance::setSampleInstanceInitialSettings():  Failed to set looping settings!\n");
        return FALSE;
    }
    u32 range = l->m_delayRange;
    s32 r = NP3_RandomRange(-(s32)range, range);
    instance->m_delay = (s32)(l->m_delay + r) < 0 ? 0 : r;
    s32 kind;
    if (group == 0xB) {
        faster = TRUE;
        kind = 2;
    } else if (group == 0xC || group == 0xA || group == 0xD) {
        kind = 2;
    } else if (group == 0x15) {
        flag10000 = TRUE;
        faster = TRUE;
        kind = 3;
    } else {
        kind = 0;
        if (group == 0x58) {
            flag10000 = TRUE;
            faster = TRUE;
        }
    }
    u32 presetFlags = preset->m_flags;
    if ((u8)(presetFlags & CNP3Preset::FLAG_20) == CNP3Preset::FLAG_20) {
        fastLoad = TRUE;
        fast = TRUE;
    }
    if ((u8)(presetFlags & CNP3Preset::FLAG_40) == CNP3Preset::FLAG_40 || (u8)(m_flags & 2) == 2)
        fast = TRUE;
    if ((u8)(presetFlags & CNP3Preset::FLAG_80) == CNP3Preset::FLAG_80 || (u8)(m_flags & 4) == 4)
        faster = TRUE;
    instance->m_kind = (u16)kind;
    instance->setFlag8000(fastLoad);
    if (faster == FALSE)
        NP3_SetFlag2_000C99F1(instance, fast);
    NP3_SetFlag4_000E3EBC(instance, faster);
    instance->setFlag10000(flag10000);
    if (!instance->setPan((f32)((x87)(s32)l->m_reverb * (x87)0.01f * (x87)m_pan))) {
        RimTrace("CNP3PresetInstance::setSampleInstanceInitialSettings():  Failed to set reverb wetness!\n");
        return FALSE;
    }
    if (!instance->setReverbMix((f32)((x87)m_reverbMix * (x87)data->m_08))) {
        RimTrace("CNP3PresetInstance::setSampleInstanceInitialSettings():  Failed to set Doppler factor!\n");
        return FALSE;
    }
    if (instance->m_flags & CNP3SampleInstance::FLAG_POSITIONAL) {
        f32 scale = np3()->m_distanceScale;
        if (!instance->setPosition(&m_position)) {
            RimTrace("CNP3PresetInstance::setSampleInstanceInitialSettings():  Failed to set Sample instance's "
                     "position!\n");
            return FALSE;
        }
        if (!instance->setMinMaxDistanceMultiplier(m_distanceMultiplier)) {
            RimTrace("CNP3PresetInstance::setSampleInstanceInitialSettings():  Failed to set Sample instance's "
                     "min/max distance multiplier!\n");
            return FALSE;
        }
        if (!instance->setMinMaxDistance((f32)l->m_minDistance * scale, (f32)l->m_maxDistance * scale)) {
            RimTrace("CNP3PresetInstance::setSampleInstanceInitialSettings():  Failed to set Sample instance's "
                     "min/max distances!\n");
            return FALSE;
        }
    }
    return TRUE;
}

// Whether the sample instance is within its maximum distance of the listener
// (scaled by this instance's distance multiplier).
// PON_TEST: conv=thiscall args=ptr,ptr ret=int seeds=128 poke=0x40000100:0x00290C2C poke=0x0030ACA8:0x40900100
// PON_TEST: stub=0x000E9DAD:{0|1|1|1|1} out=0x000E9DAD:0:0x40A00100 stub=0x000E3D79:{0|1|1|1}
// PON_TEST: out=0x000E3D79:1:{0x41200000|0x42C80000|0x7FC00000} stub=0x000D1EFF:{0|1|1}
// PON_TEST: out=0x000D1EFF:1:{0x42480000|0x41200000} poke=0x4F00012C:{0x3F800000|0x40000000|0x3E800000}
PON_FUNC(0x000D4F1E) BOOL CNP3PresetInstance::checkRange(CNP3SampleInstance* instance, BOOL* inRange) {
    CAudioManVector* listener = NULL;
    f32 distance = 0.0f;
    f32 minDistance = 0.0f;
    f32 maxDistance = 0.0f;
    if (!CAudioManFront_GetListener_000E9DAD(CSingleton<CAudioManFront>::getInstance(), &listener, NULL, NULL)) {
        RimTrace("CNP3PresetInstance::checkRange():  Failed to get Listener stance!\n");
        return FALSE;
    }
    if (!m_position.getDistance(listener, &distance)) {
        RimTrace("CNP3PresetInstance::checkRange():  Failed to get distance to Listener!\n");
        return FALSE;
    }
    if (!instance->getMinMaxDistance(&minDistance, &maxDistance)) {
        RimTrace("CNP3PresetInstance::checkRange():  Failed to get Sample instance's min/max distances!\n");
        return FALSE;
    }
    if (distance > m_distanceMultiplier * maxDistance)
        *inRange = FALSE;
    else
        *inRange = TRUE;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000D4FC3) CNP3PresetInstance::~CNP3PresetInstance() {
    CNP3PresetInstance::shutdown();
}

// STATE_LOADED_MASTER: starts one sample instance per layer (paused, with
// the layer's settings); the instance pauses too when its group is paused
// globally. Any failure stops it.
// PON_TEST: conv=thiscall ret=int seeds=512 use=pi use=np3 poke=0x4F000104:{0x100|0x100|0x100|0x100|0x300}
// PON_TEST: poke=0x407001B4:{0x00000002|0x00000103|0x00000201|0x00000000} poke=0x40300000:{0x11|0x20011}
// PON_TEST: poke=0x40300020:{0x22|0x10022} stub=0x000C9C43:{1|1|1|1|0} out=0x000C9C43:1:{0|1|2}
// PON_TEST: stub=0x000CB369:{1|1|1|1|1|0} out=0x000CB369:5:{7|9} stub=0x000D4B20:{1|1|1|1|1|0} stub=0x000CACF9:{1|1|1|1|1|0}
// PON_TEST: poke=0x0030ACB8:{1|5}
PON_FUNC(0x000D4FFB) BOOL CNP3PresetInstance::stateLoadedMaster() {
    if (m_flags & FLAG_STOP) {
        g_np3PresetInstancesLoading_0030ACB8--;
        m_state = STATE_UNLOADING;
        return TRUE;
    }
    CNP3* engine = np3();
    CNP3Preset* preset = NULL;
    CNP3SampleInstance* instance = NULL;
    BOOL paused = FALSE;
    if (!engine->getPreset(m_presetIndex, &preset)) {
        RimTrace("CNP3PresetInstance::stateLoadedMaster():  Failed to get master Preset!\n");
    } else {
        CNP3PresetData* data = &preset->m_data;
        if (!engine->getIsCategoryPaused(data->m_06, &paused)) {
            RimTrace("CNP3PresetInstance::stateLoadedMaster():  Failed to determine if Preset's Group is paused "
                     "globally!\n");
        } else {
            u8 numLayers = data->m_numLayers;
            m_priority = data->m_05;
            u8 i = 0;
            for (; i < numLayers; i++) {
                s32* slot = &m_sampleInstances[i];
                CNP3PresetLayer* layer = &data->m_layers[i];
                if (!engine->playInternal(layer->m_sampleId, NP3_TYPE_SAMPLE, &CNP3::callbackNP3, m_index, i, slot)) {
                    RimTrace("CNP3PresetInstance::stateLoadedMaster():  Failed to play Sample instance for layer %i!\n",
                             (u32)i);
                    break;
                }
                m_numLayers++;
                if (!engine->getSampleInstance(*slot, &instance)) {
                    RimTrace("CNP3PreseInstance::stateLoadedMaster():  Failed to get new Sample instance!\n");
                    break;
                }
                if (!setSampleInstanceInitialSettings(instance, data, layer, preset)) {
                    RimTrace("CNP3PresetInstance::stateLoadedMaster():  Failed to set new Sample instance's initial "
                             "settings!\n");
                    break;
                }
                if (!engine->pause(*slot, NP3_TYPE_SAMPLE)) {
                    RimTrace("CNP3PresetInstance::stateLoadedMaster():  Failed initial pause of Sample instance for "
                             "layer %i!\n",
                             (u32)i);
                    break;
                }
            }
            if (i >= numLayers) {
                if (paused == TRUE)
                    pause();
                m_state = STATE_CAPTURING;
                return TRUE;
            }
        }
    }
    g_np3PresetInstancesLoading_0030ACB8--;
    m_state = STATE_PRE_STOPPING;
    notify(1);
    return TRUE;
}

// STATE_PLAYING: every frame, each layer whose start time (its delay plus
// the sample instance's random delay) falls in this frame starts when it is
// in range, its group is not full and the player conditions hold (else it is
// stopped); the others are kept or (out of range) stopped. Then the gain
// (the group's mix, or near-silence when muted) and the pitch (with the
// layer's pitch bend) are set, and for positional layers position and
// distances. Time moves by one frame or `dt` (group flag 1).
// PON_TEST: conv=thiscall args=float,float ret=int seeds=1024 use=pi use=np3 poke=0x4F00010E:{0|0|0|0|0|0|1}
// PON_TEST: poke=0x4F000104:{0x100|0x100|0x100|0x500|0x100|0x300} poke=0x4F000172:{0|0|0|1|3}
// PON_TEST: poke=0x4F000168:{0|0|0|0x3F800000|0x40A00000|0x7FC00000} poke=0x40800108:{5|0x30|0x31}
// PON_TEST: poke=0x4080046C:{1|0|1} poke=0x40800114:{0x3F800000|0x41200000}
// PON_TEST: poke=0x4060010E:{0x00000016|0x0001000B|0x00000058|0x0001001B|0x00000032|0x00010000|0x00000057|0x00010005}
// PON_TEST: poke=0x40600116:{0x3F000000|0x3F800000} poke=0x4060011A:{0x3F400000|0x3E800000}
// PON_TEST: poke=0x4060011E:{0|0x3FC00000|0x7FC00000}
// PON_TEST: poke=0x4F000110:{0x3F4CCCCD|0x3F800000} poke=0x4F000114:{0x3FA00000|0x3F800000}
// PON_TEST: poke=0x40300002:{0x0004|0x0024|0x0208|0x0408|0x0808|0x0000|0x022C|0x0400|0x0800} poke=0x40300010:{0x00C8|0xFF38|0}
// PON_TEST: poke=0x40300012:{0|5|20} poke=0x40300016:{0|0|0|1|0x7FFF} poke=0x4030001C:{0x00C80032|0x01F40000}
// PON_TEST: poke=0x40300022:{0x0004|0x0008} poke=0x40300030:{0x00C8|0} poke=0x40300032:{10|0} poke=0x40300036:{0|2}
// PON_TEST: poke=0x40500104:{0x2100|0x100|0x100} poke=0x40500190:{0|0|0|1|-5}
// PON_TEST: stub=0x000C9C01:{1} out=0x000C9C01:1:{0|0|0|0|0|1} stub=0x000C9B93:{1} out=0x000C9B93:1:{0x3F800000|0x3F000000}
// PON_TEST: stub=0x000D1A0F:{1|1|1|1|1|1|1|0} out=0x000D1A0F:0:{0x3F800000|0x3F400000}
// PON_TEST: stub=0x000C78E3:{1|1|1|1|1|1|0} out=0x000C78E3:1:{0x3F800000|0x3E800000}
// PON_TEST: stub=0x000D4F1E:{1} out=0x000D4F1E:1:{1|1|0|1|2} stub=0x000D1A27:{0|0|0|1}
// PON_TEST: stub=0x000CAD68:{1|1|1|1|0} stub=0x000CABF9:{1|1|1|0}
// PON_TEST: stub=0x000D6D4A:{1|1|1|1|1|1|1|1|0} stub=0x000D6DD0:{1|1|1|1|1|1|1|0} stub=0x000E3853:f{1|0.5|1.0594630943592953}
// PON_TEST: stub=0x000D6EB4:{1|1|1|1|1|1|0} stub=0x000D208B:{1|1|1|1|1|0} stub=0x000D6F11:{1|1|1|1|0}
PON_FUNC(0x000D5174) BOOL CNP3PresetInstance::statePlaying(f32 dt, f32 pitch) {
    if (m_flags & FLAG_STOP) {
        m_state = STATE_PRE_STOPPING;
        return TRUE;
    }
    CNP3* engine = np3();
    CNP3MixMan* mixMan = CSingleton<CNP3MixMan>::getInstance();
    f32 globalGain = 1.0f;
    f32 groupGain = 1.0f;
    f32 mixGain = 1.0f;
    f32 pitchScale = 1.0f;
    BOOL muted = FALSE;
    BOOL inRange = FALSE;
    f32 minDistance = 0.0f;
    f32 maxDistance = 0.0f;
    CNP3Preset* preset = NULL;
    CNP3Group* group = NULL;
    CNP3SampleInstance* instance = NULL;
    if (m_pauseCount != 0)
        return TRUE;
    if (m_numDone == m_numLayers) {
        m_state = STATE_STOPPED;
        if (m_flags & FLAG_PLAYING)
            notify(7);
        return TRUE;
    }
    u32 player = engine->m_playerFlag;
    f32 scale = engine->m_distanceScale;
    if (!engine->getPreset(m_presetIndex, &preset)) {
        RimTrace("CNP3PresetInstance::statePlaying():  Failed to get master Preset!\n");
        m_state = STATE_PRE_STOPPING;
        return TRUE;
    }
    CNP3PresetData* data = &preset->m_data;
    if (!engine->getGroup(data->m_06, &group)) {
        RimTrace("CNP3PresetInstance::statePlaying():  Failed to get master Preset's Group!\n");
        m_state = STATE_PRE_STOPPING;
        return TRUE;
    }
    CNP3GroupData* groupData = &group->m_data;
    u32 global = np3GlobalGroup(groupData->m_id);
    engine->getGroupGain(global, &globalGain);
    engine->getIsGroupMuted(global, &muted);
    if (!group->getGain(&groupGain)) {
        RimTrace("CNP3PresetInstance::statePlaying():  Failed to get Group's current gain!\n");
        m_state = STATE_PRE_STOPPING;
        return TRUE;
    }
    if (!CNP3MixMan_GetGroupMixingGain_000C78E3(mixMan, groupData->m_id, &mixGain)) {
        RimTrace("CNP3PresetInstance::statePlaying():  Failed to get Group's current mixing gain!\n");
        m_state = STATE_PRE_STOPPING;
        return TRUE;
    }
    if (player == 1) {
        f32 groupPitch = groupData->m_10;
        pitchScale = (groupPitch == 0.0f) ? pitch : groupPitch;
    }
    f32 newTime = m_time + (((u8)groupData->m_02 & 1) ? 1.0f : dt);
    BOOL checkNow = ((u8)((u8)engine->m_frame ^ (u8)m_index) & 0xF) == 0 ? TRUE : FALSE;
    BOOL ok = TRUE;
    for (u32 layer = 0; layer < m_numLayers; layer++) {
        s32* slot = &m_sampleInstances[layer];
        s32 handle = *slot;
        if (handle == -1)
            continue;
        const NP3Layer* l = np3Layer(&data->m_layers[(u16)layer]);
        u32 flags = l->m_flags;
        u32 delay = l->m_delay;
        u32 positional = flags & 4;
        if (positional) {
            minDistance = (f32)l->m_minDistance;
            maxDistance = (f32)l->m_maxDistance;
        }
        f32 bendTime = (f32)l->m_bendTime;
        if (!engine->getSampleInstance(handle, &instance)) {
            RimTrace("CNP3PresetInstance::statePlaying():  Failed to get Sample instance!\n");
            ok = FALSE;
            break;
        }
        f32 start = (f32)(s32)(instance->m_delay + delay);
        if (start >= m_time && newTime > start) {
            if (instance->m_flags & CNP3SampleInstance::FLAG_POSITIONAL)
                checkRange(instance, &inRange);
            else
                inRange = TRUE;
            if (inRange != TRUE || group->getIsFull() || ((flags & 0x400) && player != 1) ||
                ((flags & 0x800) && player != 0)) {
                if (!engine->stop(*slot, NP3_TYPE_SAMPLE)) {
                    RimTrace("CNP3PresetInstance::statePlaying():  Failed to stop Sample instance for skipped layer "
                             "%i!\n",
                             layer);
                    ok = FALSE;
                    break;
                }
                continue;
            }
            if (!engine->resume(*slot, NP3_TYPE_SAMPLE, FALSE)) {
                RimTrace("CNP3PresetInstance::statePlaying():  Failed to resume Sample instance for layer %i!\n",
                         layer);
                ok = FALSE;
                break;
            }
            group->addNumSampleInstancesPlaying(1);
        } else {
            if (checkNow == TRUE && (instance->m_flags & CNP3SampleInstance::FLAG_POSITIONAL))
                checkRange(instance, &inRange);
            else
                inRange = TRUE;
            if (inRange == FALSE) {
                engine->stop(*slot, NP3_TYPE_SAMPLE);
                continue;
            }
        }
        BOOL auxGain = (player == 1 && (flags & 0x20)) ? TRUE : FALSE;
        BOOL auxPitch = (player == 1 && (flags & 0x200)) ? TRUE : FALSE;
        f32 gain;
        if (muted == TRUE)
            gain = NP3_MIN_GAIN;
        else
            gain = m_gain * (player == 1 ? groupData->m_0C : groupData->m_08) * mixGain * groupGain * globalGain;
        if (!instance->setSampleGain(gain, auxGain)) {
            RimTrace("CNP3PresetInstance::statePlaying():  Failed to set Sample instance gain!\n");
            ok = FALSE;
            break;
        }
        x87 bend;
        if (bendTime > 0.0f && !((flags & 8) && m_time >= bendTime)) {
            f32 semitones = (f32)l->m_bend * 0.01f;
            if (flags & 8)
                bend = NP3_SemitonesToScalar_000E3853(-1.0f / bendTime * semitones * m_time + semitones);
            else
                bend = NP3_SemitonesToScalar_000E3853(!(m_time >= bendTime) ? semitones / bendTime * m_time
                                                                             : semitones);
        } else {
            f32 one = 1.0f;
            bend = one;
        }
        if (!instance->setSamplePitch((f32)(bend * ((x87)pitchScale * (x87)m_pitch)), auxPitch)) {
            RimTrace("CNP3PresetInstance::statePlaying():  Failed to set Sample instance pitch!\n");
            ok = FALSE;
            break;
        }
        if (positional) {
            if (!instance->setPosition(&m_position)) {
                RimTrace("CNP3PresetInstance::statePlaying():  Failed to set Sample instance's position!\n");
                ok = FALSE;
                break;
            }
            if (!instance->setMinMaxDistanceMultiplier(m_distanceMultiplier)) {
                RimTrace("CNP3PresetInstance::statePlaying():  Failed to set Sample instance's min/max distance "
                         "multiplier!\n");
                return FALSE;
            }
            if (!instance->setMinMaxDistance(scale * minDistance, scale * maxDistance)) {
                RimTrace("CNP3PresetInstance::statePlaying():  Failed to set Sample instance's min/max distances!\n");
                return FALSE;
            }
        }
    }
    m_time = newTime;
    if (!ok)
        m_state = STATE_PRE_STOPPING;
    return TRUE;
}

// vftable slot 27: frames count while loading (states 1-5); the state
// machine runs until a handler fails or leaves the state as it was; a failure
// moves to STATE_PURGE (from STATE_PURGE: purged). Back at STATE_NONE the
// instance shuts down.
// PON_TEST: conv=thiscall args=float,float ret=int seeds=256 poke=0x4F000100:0x0028F194 poke=0x4F000104:{0|0x100|0x100|0x100}
// PON_TEST: poke=0x4F000160:{0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|-1|0|15|11} poke=0x4F000168:{0|0x3F800000}
// PON_TEST: stub=0x000D4948:{0|1|1} out=0x000D4948:ecx@0x60:{15|1|15|3} stub=0x000D4FFB:{0|1|1} stub=0x000D4392:{0|1|1}
// PON_TEST: stub=0x000D43CF:{0|1|1} stub=0x000D49BF:{0|1|1} stub=0x000D43E7:{0|1|1} stub=0x000D5174:{0|1|1}
// PON_TEST: stub=0x000D4A93:{0|1|1} stub=0x000D4409:{0|1|1} stub=0x000D4AE5:{0|1|1} stub=0x000D69C1:{0|1|1}
// PON_TEST: out=0x000D69C1:ecx@0x60:0
PON_FUNC(0x000D578D) BOOL CNP3PresetInstance::update(f32 dt, f32 pitch) {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (m_state >= STATE_READY && m_state <= STATE_CAPTURED)
        m_time += 1.0f;
    BOOL done = FALSE;
    BOOL ok;
    do {
        s32 state = m_state;
        switch (state) {
        case STATE_NONE:
        case STATE_LOADING_MASTER:
            ok = TRUE;
            break;
        case STATE_READY:
            ok = stateReady();
            break;
        case STATE_LOADED_MASTER:
            ok = stateLoadedMaster();
            break;
        case STATE_CAPTURING:
            ok = stateCapturing();
            break;
        case STATE_CAPTURED:
            ok = stateCaptured();
            break;
        case STATE_LOADED:
            ok = stateLoaded();
            break;
        case STATE_PRE_PLAYING:
            ok = statePrePlaying();
            break;
        case STATE_PLAYING:
            ok = statePlaying(dt, pitch);
            break;
        case STATE_PRE_STOPPING:
            ok = statePreStopping();
            break;
        case STATE_STOPPING:
            ok = stateStopping();
            break;
        case STATE_STOPPED:
            m_state = STATE_UNLOADING;
            ok = TRUE;
            break;
        case STATE_UNLOADING:
            ok = stateUnloading();
            break;
        case STATE_UNLOADED:
            m_state = STATE_DONE;
            ok = TRUE;
            break;
        case STATE_DONE:
        case STATE_PURGE:
            ok = stateDone();
            break;
        default:
            RimTrace("CNP3PresetInstance::update():  Invalid state %i!\n", state);
            ok = FALSE;
            break;
        }
        if (!ok || state == m_state)
            done = TRUE;
    } while (!done);
    if (!ok) {
        RimTrace("CNP3PresetInstance::update():  Failed to update state!\n");
        if (m_state != STATE_PURGE) {
            m_state = STATE_PURGE;
        } else {
            RimTrace("CNP3PresetInstance::update():  Preset instance will be purged!\n");
            m_state = STATE_NONE;
        }
    }
    if (m_state == STATE_NONE)
        shutdown();
    return TRUE;
}
