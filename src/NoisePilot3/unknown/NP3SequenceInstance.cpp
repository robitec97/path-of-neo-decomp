// NP3SequenceInstance.cpp - CNP3SequenceInstance (see NP3SequenceInstance.h),
// 0x000D7760-0x000D821C.
//
// Bounds (no __FILE__ string): the .rdata of this unit is the
// CNP3SequenceInstance vftable (0x00291A0C, after NP3Sequence.cpp's messages),
// its messages and the constants 65536 / 65535 (to 0x0029228B); the CNP3Slider
// and CReverbMan vftables (0x00292290 / 0x00292298) follow. The code runs from
// the constructor (0x000D7760) to update() (0x000D812A); CNP3Slider's
// constructor follows at 0x000D821D. File name after the class (a hypothesis).
#include "NoisePilot3/unknown/NP3SequenceInstance.h"

#include "NoisePilot3/unknown/DiskManFront.h"
#include "NoisePilot3/unknown/NP3.h"
#include "NoisePilot3/unknown/NP3Preset.h"
#include "NoisePilot3/unknown/NP3PresetInstance.h"
#include "NoisePilot3/unknown/NP3Sequence.h"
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

#define NP3_SEQUENCE_LAYERS 8

static inline CNP3* np3() {
    return CSingleton<CNP3>::getInstance();
}

// "qi": a set-up sequence instance at `this` with the real vftable (its
// virtual calls reach the original slots) and some preset instances.
// PON_FIXTURE qi: poke=0x4F000100:0x00291A0C poke=0x4F000104:{0x100|0x500|0x100|0x300|0x106|0}
// PON_FIXTURE qi: poke=0x4F00010C:{0x1234|0x10077} poke=0x4F00010E:0 poke=0x4F00011C:0x0028A95C
// PON_FIXTURE qi: poke=0x4F000168:{-1|3} poke=0x4F00016C:{5|-1} poke=0x4F000184:{-1|9} poke=0x002EA6D8:0x40800100

// ==== construction =======================================================================================

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000104:{0|0xFFFFFFFF|0x1F00}
PON_FUNC(0x000D7760) CNP3SequenceInstance::CNP3SequenceInstance() {
    m_state = STATE_NONE;
    m_flags &= ~(FLAG_SETUP | FLAG_STOP | FLAG_PLAYING);
    m_time = 0.0f;
    for (s32 i = 0; i < NP3_SEQUENCE_LAYERS; i++)
        m_handles[i] = -1;
}

// vftable slot 24: a sequence.
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000D778F) s32 CNP3SequenceInstance::getType() {
    return NP3_TYPE_SEQUENCE;
}

// vftable slot 25: the base's copy, then (when the other one is set up) a
// fresh set-up and this class's state.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr use=qi poke=0x40000104:{0|0x100|0x1FF}
// PON_TEST: poke=0x4000010C:{0x22|0x10022} stub=0x000D78AD:{1|1|0}
PON_FUNC(0x000D7793) CNP3SequenceInstance& CNP3SequenceInstance::operator=(const CNP3SequenceInstance& other) {
    if (this != &other) {
        CNP3Instance::operator=(other);
        shutdown();
        if (other.m_flags & FLAG_SETUP) {
            if (setup(other.m_index, other.m_soundId, other.m_callback, other.m_user1, other.m_user2) == TRUE) {
                m_state = other.m_state;
                m_pauseCount = other.m_pauseCount;
                m_time = other.m_time;
                for (s32 i = 0; i < NP3_SEQUENCE_LAYERS; i++)
                    m_handles[i] = other.m_handles[i];
            } else {
                RimTrace("CNP3SequenceInstance::operator=():  Failed to setup this Sequence instance!\n");
            }
        }
    }
    return *this;
}

// vftable slot 28.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x100|0x100} poke=0x4F000160:{0|0|3}
PON_FUNC(0x000D780C) BOOL CNP3SequenceInstance::play() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (m_state == STATE_NONE) {
        m_state = STATE_READY;
        return TRUE;
    }
    RimTrace("CNP3SequenceInstance::play():  Sequence instance is not in the none state!\n");
    return FALSE;
}

// ==== events ===========================================================================================

// Events 0, 1, 3, 7, 8 of a preset instance: nothing but the set-up test (one
// folded body with a preset instance's sample event 2).
// PON_TEST: conv=thiscall args=int,int ret=int poke=0x4F000104:{0|0x100|0xFFFFFEFF|0xFFFFFFFF}
PON_FUNC(0x000D782D) BOOL CNP3SequenceInstance::onPreset(u32 layer, s32 index) {
    return (m_flags >> 8) & 1;
}

// Event 2: the first preset instance that plays makes the sequence playing.
// PON_TEST: conv=thiscall args=int,int ret=int poke=0x4F000100:0x00291A0C poke=0x4F000104:{0|0x100|0x500}
PON_FUNC(0x000D7839) BOOL CNP3SequenceInstance::onPreset2(u32 layer, s32 index) {
    u32 flags = m_flags;
    if (!(flags & FLAG_SETUP))
        return FALSE;
    if (!(flags & FLAG_PLAYING)) {
        notify(2);
        m_flags |= FLAG_PLAYING;
    }
    return TRUE;
}

// vftable slot 23: the base's (also the preset instances' slot 23).
// PON_TEST: conv=thiscall args={0|7} ret=int stub=0x000D1F7B:{0|1}
PON_FUNC(0x000D7866) BOOL CNP3SequenceInstance::notify(s32 event) {
    return CNP3Instance::notify(event);
}

// ==== states (1/2) =====================================================================================

// STATE_READY: started (event 0) unless stopped first.
// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x00291A0C poke=0x4F000104:{0x100|0x300}
PON_FUNC(0x000D786B) BOOL CNP3SequenceInstance::stateReady() {
    if (m_flags & FLAG_STOP) {
        m_state = STATE_DONE;
    } else {
        m_state = STATE_PRE_PLAYING;
        notify(0);
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x00291A0C stub=0x000D2059:{0|1}
PON_FUNC(0x000D788C) BOOL CNP3SequenceInstance::setInitialSettings() {
    if (!setReverbWetness(1.0f)) {
        RimTrace("CNP3SequenceInstance::setInitialSettings():  Failed to set initial reverb wetness!\n");
        return FALSE;
    }
    return TRUE;
}

// vftable slot 3: the base's set-up, then this class's state.
// PON_TEST: conv=thiscall args=int,{0x22|0x10022},ptr,int,int ret=int poke=0x4F000100:0x00291A0C
// PON_TEST: poke=0x4F000104:{0|0|0x100|0xFFFFFEFF} stub=0x000D1CE6:{0|1|1} stub=0x000D788C:{0|1}
PON_FUNC(0x000D78AD) BOOL CNP3SequenceInstance::setup(s32 index, u16 soundId, NP3InstanceCallback callback, u32 user1,
                                                      u32 user2) {
    if (m_flags & FLAG_SETUP)
        return TRUE;
    if (!CNP3Instance::setup(index, soundId, callback, user1, user2)) {
        RimTrace("CNP3SequenceInstance::setup():  Failed to setup base!\n");
        shutdown();
        return FALSE;
    }
    m_flags &= ~(FLAG_STOP | FLAG_PLAYING);
    m_state = STATE_NONE;
    m_time = 0.0f;
    for (s32 i = 0; i < NP3_SEQUENCE_LAYERS; i++)
        m_handles[i] = -1;
    m_flags |= FLAG_SETUP;
    setInitialSettings();
    return TRUE;
}

// vftable slot 4: stops, updates until done, then resets.
// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x00291A0C poke=0x4F000104:{0xFFFFFFFF|0x100|0x700}
// PON_TEST: poke=0x4F000160:{0|0|3|3} poke=0x002EB6A4:0x40800100 stub=0x000D812A:{1} out=0x000D812A:ecx@0x60:{0|3|0}
PON_FUNC(0x000D7925) BOOL CNP3SequenceInstance::shutdown() {
    stop();
    while (m_state != STATE_NONE) {
        CSleeper::getInstance()->sleep(16666);
        update(0.0f);
    }
    CNP3Instance::shutdown();
    m_flags &= ~(FLAG_STOP | FLAG_PLAYING);
    m_state = STATE_NONE;
    m_time = 0.0f;
    for (s32 i = 0; i < NP3_SEQUENCE_LAYERS; i++)
        m_handles[i] = -1;
    m_flags &= ~FLAG_SETUP;
    return TRUE;
}

// vftable slot 5: the first pause pauses every preset instance.
// PON_TEST: conv=thiscall ret=int seeds=128 use=qi poke=0x4F00010E:{0|0|0|2} stub=0x000CACF9:{0|1|1}
// PON_TEST: stub=0x000D1E22:{1|1|0}
PON_FUNC(0x000D7984) BOOL CNP3SequenceInstance::pause() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (m_pauseCount == 0) {
        CNP3* engine = np3();
        for (s32 i = 0; i < NP3_SEQUENCE_LAYERS; i++) {
            s32 handle = m_handles[i];
            if (handle != -1 && !engine->pause(handle, NP3_TYPE_PRESET))
                RimTrace("CNP3SequenceInstance::pause():  Failed to pause layer %i!\n", i);
        }
    }
    if (!CNP3Instance::pause()) {
        RimTrace("CNP3SequenceInstance::pause():  Failed to pause base!\n");
        return FALSE;
    }
    return TRUE;
}

// vftable slot 6: the last resume resumes every preset instance (each with
// `all` FALSE; the failure message is pause()'s).
// PON_TEST: conv=thiscall args={0|1} ret=int seeds=128 use=qi poke=0x4F00010E:{0|1|1|2} stub=0x000D1E32:{0|1|1|1}
// PON_TEST: out=0x000D1E32:ecx@0xC:{0x00000022|0x00010022} stub=0x000CAD68:{0|1|1}
PON_FUNC(0x000D7A05) BOOL CNP3SequenceInstance::resume(BOOL all) {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (m_pauseCount == 0)
        return TRUE;
    if (!CNP3Instance::resume(all)) {
        RimTrace("CNP3SequenceInstance::resume():  Failed to resume base!\n");
        return FALSE;
    }
    if (m_pauseCount == 0) {
        CNP3* engine = np3();
        for (s32 i = 0; i < NP3_SEQUENCE_LAYERS; i++) {
            s32 handle = m_handles[i];
            if (handle != -1 && !engine->resume(handle, NP3_TYPE_PRESET, FALSE))
                RimTrace("CNP3SequenceInstance::pause():  Failed to pause layer %i!\n", i);
        }
    }
    return TRUE;
}

// Event 9: a preset instance is done; the sequence is stopped (event 7)
// unless it plays one layer at a time (sequence flag 2) and others still play
// or it is not stopping.
// PON_TEST: conv=thiscall args={0|1|7},int ret=int use=qi stub=0x000C9F62:{0|1|1|1|1} out=0x000C9F62:1:0x40600100
// PON_TEST: poke=0x4060010A:{0|2|3|2} poke=0x4F000160:{5|5|3}
PON_FUNC(0x000D7A8E) BOOL CNP3SequenceInstance::onPresetInstanceDone(u32 layer, s32 index) {
    CNP3* engine = np3();
    CNP3Sequence* sequence = NULL;
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    m_handles[layer] = -1;
    if (!engine->getSequence(m_soundId, &sequence)) {
        RimTrace("CNP3SequenceInstance::onPresetInstanceDone():  Failed to get master Sequence!\n");
        return FALSE;
    }
    if ((u8)sequence->m_data.m_02 & 2) {
        if (m_state != STATE_STOPPING)
            return TRUE;
        u16 i;
        for (i = 0; i < NP3_SEQUENCE_LAYERS; i++) {
            if (m_handles[i] != -1)
                break;
        }
        if (i < NP3_SEQUENCE_LAYERS)
            return TRUE;
    }
    m_state = STATE_STOPPED;
    notify(7);
    return TRUE;
}

// STATE_PRE_PLAYING: a sequence without presets (or none) stops at once.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0x100|0x300|0x100} poke=0x4F00010C:{0x1234|0x10077}
// PON_TEST: poke=0x4F00010E:{0|0|2} poke=0x002EA6D8:0x40800100 stub=0x000C9F62:{0|1|1|1}
// PON_TEST: out=0x000C9F62:1:0x40600100 poke=0x40600110:{0|3|1}
PON_FUNC(0x000D7B15) BOOL CNP3SequenceInstance::statePrePlaying() {
    CNP3Sequence* sequence = NULL;
    if (!np3()->getSequence(m_soundId, &sequence)) {
        RimTrace("CNP3SequenceInstance::statePrePlaying():  Failed to get master Sequence (ID %u)!\n",
                 (u32)m_soundId);
        m_flags |= FLAG_STOP;
    } else if (sequence->m_data.m_numPresets == 0) {
        m_flags |= FLAG_STOP;
    }
    if (m_flags & FLAG_STOP)
        m_state = STATE_STOPPED;
    else if (m_pauseCount == 0)
        m_state = STATE_PLAYING;
    return TRUE;
}

// STATE_PRE_STOPPING: stops every preset instance (a failed stop frees the
// slot); without any the sequence is stopped (event 7).
// PON_TEST: conv=thiscall ret=int seeds=128 use=qi poke=0x4F000170:{-1|4} poke=0x4F000174:{-1|-1|6}
// PON_TEST: poke=0x4F000178:{-1|-1|6} poke=0x4F00017C:-1 poke=0x4F000180:-1 stub=0x000CABF9:{0|1|1}
PON_FUNC(0x000D7B88) BOOL CNP3SequenceInstance::statePreStopping() {
    u32 count = 0;
    for (s32 i = 0; i < NP3_SEQUENCE_LAYERS; i++) {
        if (m_handles[i] != -1) {
            if (!np3()->stop(m_handles[i], NP3_TYPE_PRESET)) {
                RimTrace("CNP3SequenceInstance::statePreStopping():  Failed to stop Preset instance for layer %i!\n",
                         i);
                m_handles[i] = -1;
            }
            count++;
        }
    }
    if ((u16)count == 0) {
        m_state = STATE_STOPPED;
        notify(7);
    } else {
        m_state = STATE_STOPPING;
    }
    return TRUE;
}

// The prefetched presets' callback: CNP3's, and a loaded one is released at
// once (it stays loaded until aged).
// PON_TEST: args={0|1|2|5},int,int ret=void poke=0x002EA6D8:{0|0x40800100|0x40800100} poke=0x40800104:{0|1|1}
PON_FUNC(0x000D7C02) void CNP3SequenceInstance::callbackPreset(s32 event, s32 presetIndex, u32 soundId) {
    if (!CSingleton<CNP3>::s_instance)
        return;
    CNP3* engine = np3();
    if (!engine->m_isSetup)
        return;
    switch (event) {
    case 0:
        CNP3::callbackPreset(0, presetIndex, soundId);
        engine->releasePreset(presetIndex);
        break;
    case 1:
        CNP3::callbackPreset(1, presetIndex, soundId);
        break;
    default:
        RimTrace("CNP3SequenceInstance::callbackPreset():  Unknown event %i!\n", event);
        break;
    }
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000D7C6B) CNP3SequenceInstance::~CNP3SequenceInstance() {
    CNP3SequenceInstance::shutdown();
}

// STATE_PLAYING: (sequences of flag 2 wait while their playing preset's
// group is paused globally) the time to the next layer runs down; at 0 the
// next preset (the only one; in order; or at random -- up to 16 picks for a
// loaded one other than the last, else the first loaded one from after the
// last; a different, unlisted first pick is captured for later) starts in a
// free slot, and the time is set again (random within the sequence's range
// for flag 2, else 65536). Every playing preset instance gets this instance's
// gain, pitch, position and distance multiplier. Failures stop the instance.
// PON_TEST: conv=thiscall args=float ret=int seeds=1024 use=qi poke=0x4F00010E:{0|0|0|0|0|0|0|1}
// PON_TEST: poke=0x4F000164:{0|0|0|0xBF800000|0x3F800000|0x47800000|0x7FC00000|0x477FFF00} poke=0x4F000170:{-1|-1|2}
// PON_TEST: poke=0x4F000174:-1 poke=0x4F000178:-1 poke=0x4F00017C:-1 poke=0x4F000180:-1
// PON_TEST: this={0x4F000100|0x4F000100|0x4E000100} poke=0x4E000100:0x00291A0C poke=0x4E000104:0x100 poke=0x4E00010C:0x22
// PON_TEST: poke=0x4E00011C:0x0028A95C poke=0x4E000164:{0|0xBF800000} poke=0x4E000168:1 poke=0x4E00016C:2 poke=0x4E000170:3
// PON_TEST: poke=0x4E000174:4 poke=0x4E000178:5 poke=0x4E00017C:6 poke=0x4E000180:7 poke=0x4E000184:8
// PON_TEST: stub=0x000C9F62:{1|1|1|1|1|1|1|1|0} out=0x000C9F62:1:0x40600100
// PON_TEST: poke=0x4060010A:{0|1|2|3|0|1} poke=0x4060010C:{0x00050002|0x00030001} poke=0x40600110:{1|2|3|5}
// PON_TEST: poke=0x40600114:0x40300000 poke=0x40300000:{0x00220011|0x00440033} poke=0x40300004:0x00660055
// PON_TEST: poke=0x40600118:{0xFFFF|0|1|4} stub=0x000F07DB:{0|1|2|1|0|3|0x80000000|0xFFFF}
// PON_TEST: stub=0x000C9D01:{1} out=0x000C9D01:1:{0|0|0|0|0|0|0|1} stub=0x000CA146:{1} out=0x000CA146:1:{0|0|1}
// PON_TEST: poke=0x002EB708:0x40900100 poke=0x40900234:{0|0|1} stub=0x000D00CE:{0|1}
// PON_TEST: stub=0x000C9F2E:{1|1|1|1|1|1|1|1|1|0} out=0x000C9F2E:1:0x40500100 poke=0x40500100:0x0028F194
// PON_TEST: poke=0x40500164:{3|-1} stub=0x000C9EF8:{1|1|1|0} out=0x000C9EF8:1:0x40700100 poke=0x407001B6:{0x16|0}
// PON_TEST: stub=0x000C9C43:{1|1|1|0} out=0x000C9C43:1:{0|0|1}
// PON_TEST: stub=0x000CB369:{1|1|1|1|1|1|0} out=0x000CB369:5:{4|8} stub=0x000CB165:{1|1|1|1|1|0}
// PON_TEST: stub=0x000CB20F:{1|1|1|1|0} stub=0x000D7644:{1|1|1|0}
// PON_TEST: stub=0x000D1FEB:{1|1|1|1|1|1|0} stub=0x000D2022:{1|1|1|1|1|0} stub=0x000D1EBE:{1|1|1|1|0}
// PON_TEST: stub=0x000D208B:{1|1|1|0}
PON_FUNC(0x000D7CA3) BOOL CNP3SequenceInstance::statePlaying(f32 dt) {
    CNP3* engine;
    BOOL paused;
    CNP3Sequence* sequence;
    CNP3PresetInstance* instance;
    CNP3Preset* preset;
    CNP3SequenceData* data;
    u16 slot;
    u32 next;
    u32 attempts;
    BOOL loaded;
    BOOL listed;
    u32 first;
    u32 current;
    if (m_flags & FLAG_STOP)
        goto stop;
    engine = np3();
    paused = FALSE;
    sequence = NULL;
    instance = NULL;
    preset = NULL;
    if (m_pauseCount != 0)
        return TRUE;
    if (!engine->getSequence(m_soundId, &sequence)) {
        RimTrace("CNP3SequenceInstance::statePlaying():  Failed to get master Sequence!\n");
        goto stop;
    }
    data = &sequence->m_data;
    if ((u8)data->m_02 & 2) {
        u16 i;
        for (i = 0; i < NP3_SEQUENCE_LAYERS; i++) {
            if (m_handles[i] != -1)
                break;
        }
        if (i < NP3_SEQUENCE_LAYERS) {
            if (!engine->getPresetInstance(m_handles[i], &instance)) {
                RimTrace("CNP3SequenceInstance::statePlaying():  Failed to get Preset instance!\n");
                goto stop;
            }
            if (!engine->getPreset(instance->m_presetIndex, &preset)) {
                RimTrace("CNP3SequenceInstance::statePlaying():  Failed to grab Preset!\n");
                goto stop;
            }
            if (!engine->getIsCategoryPaused(preset->m_data.m_06, &paused)) {
                RimTrace("CNP3SequenceInstance::statePlaying():  Failed to determine if Preset's Group is paused "
                         "globally!\n");
                goto stop;
            }
            if (paused == TRUE)
                return TRUE;
        }
    }
    if (m_time <= 65535.0f)
        m_time -= dt;
    if (m_time <= 0.0f) {
        for (slot = 0; slot < NP3_SEQUENCE_LAYERS; slot++) {
            if (m_handles[slot] == -1)
                break;
        }
        if (slot >= NP3_SEQUENCE_LAYERS || slot == 0xFFFF) {
            RimTrace("CNP3SequenceInstance::statePlaying():  Out of slots for Preset instance handles!\n");
            goto stop;
        }
        if (data->m_numPresets == 1) {
            next = 0;
            goto play;
        }
        if ((u8)data->m_02 & 1) {
            loaded = FALSE;
            listed = FALSE;
            first = 0xFFFF;
            attempts = 0;
            do {
                next = NP3_RandomRange(0, data->m_numPresets - 1);
                if ((u16)next != sequence->m_lastLayer) {
                    if ((u16)first == 0xFFFF)
                        first = next;
                    engine->getIsPresetLoaded(data->m_presets[(u16)next], &loaded);
                    if (loaded)
                        break;
                }
                attempts++;
            } while ((u16)attempts < 16);
            if ((u16)first != 0xFFFF) {
                if (!loaded) {
                    if (sequence->m_lastLayer == 0xFFFF)
                        next = NP3_RandomRange(0, data->m_numPresets - 1);
                    else
                        next = (s32)(u16)(sequence->m_lastLayer + 1) % (s32)data->m_numPresets;
                    current = next;
                    for (;;) {
                        u32 index = (u16)current;
                        engine->getIsPresetLoaded(data->m_presets[index], &loaded);
                        if (loaded == TRUE) {
                            next = current;
                            break;
                        }
                        current = (s32)(index + 1) % (s32)data->m_numPresets;
                        if ((u16)current == (u16)next) {
                            next = first;
                            break;
                        }
                    }
                }
                if ((u16)next != (u16)first) {
                    engine->getIsPresetListed(data->m_presets[(u16)first], &listed);
                    if (!listed && !CSingleton<CDiskManFront>::getInstance()->m_throttled) {
                        u16 id = data->m_presets[(u16)first];
                        u32 flags = m_flags;
                        engine->capturePreset(id, 1, (flags >> 1) & 1, (flags >> 2) & 1, (u32)&callbackPreset, id,
                                              FALSE, FALSE);
                    }
                }
            }
        } else {
            next = (s32)(u16)(sequence->m_lastLayer + 1) % (s32)data->m_numPresets;
        }
        if ((u16)next == 0xFFFF) {
            m_flags |= FLAG_STOP;
        } else {
        play:
            s32* handle = &m_handles[slot];
            if (!engine->playInternal(data->m_presets[(u16)next], NP3_TYPE_PRESET, &CNP3::callbackNP3, m_index, slot,
                                      handle)) {
                RimTrace("CNP3SequenceInstance::statePlaying():  Failed to play layer!\n");
                goto stop;
            }
            if (!engine->setIsFastLoaded(*handle, NP3_TYPE_PRESET, (m_flags >> 1) & 1)) {
                RimTrace("CNP3SequenceInstance::statePlaying():  Failed to set fastloaded flag on layer!\n");
                goto stop;
            }
            if (!engine->setIsFasterLoaded(*handle, NP3_TYPE_PRESET, (m_flags >> 2) & 1)) {
                RimTrace("CNP3SequenceInstance::statePlaying():  Failed to set fasterloaded flag on layer!\n");
                goto stop;
            }
            if (!sequence->setIndexLayerLast((s16)next)) {
                RimTrace("CNP3SequenceInstance::statePlaying():  Failed to set new last layer index!\n");
                goto stop;
            }
        }
        if ((u8)data->m_02 & 2)
            m_time = (f32)NP3_RandomRange(data->m_04, data->m_06);
        else
            m_time = 65536.0f;
    }
    for (u16 i = 0; i < NP3_SEQUENCE_LAYERS; i++) {
        s32 handle = m_handles[i];
        if (handle == -1)
            continue;
        if (!engine->getPresetInstance(handle, &instance)) {
            RimTrace("CNP3SequenceInstance::statePlaying():  Failed to get Preset instance!\n");
            goto stop;
        }
        if (!instance->setGain(m_gain)) {
            RimTrace("CNP3SequenceInstance::statePlaying():  Failed to set Preset instance's gain!\n");
            goto stop;
        }
        if (!instance->setPitch(m_pitch)) {
            RimTrace("CNP3SequenceInstance::statePlaying():  Failed to set Preset instance's pitch!\n");
            goto stop;
        }
        if (!instance->setPosition(&m_position)) {
            RimTrace("CNP3SequenceInstance::statePlaying():  Failed to set Preset instance's position!\n");
            goto stop;
        }
        if (!instance->setMinMaxDistanceMultiplier(m_distanceMultiplier)) {
            RimTrace("CNP3SequenceInstance::statePlaying():  Failed to set Preset instance's min/max distance "
                     "multiplier!\n");
            goto stop;
        }
    }
    return TRUE;
stop:
    m_state = STATE_PRE_STOPPING;
    return TRUE;
}

// vftable slot 27: the state machine runs until a handler fails or leaves the
// state as it was; a failure moves to STATE_PURGE (from STATE_PURGE: purged).
// Back at STATE_NONE the instance shuts down.
// PON_TEST: conv=thiscall args=float ret=int seeds=256 poke=0x4F000100:0x00291A0C poke=0x4F000104:{0|0x100|0x100|0x100}
// PON_TEST: poke=0x4F000160:{0|1|2|3|4|5|6|7|8|9|-1|0|8|6}
// PON_TEST: stub=0x000D786B:{0|1|1} out=0x000D786B:ecx@0x60:{8|1|8|2} stub=0x000D7B15:{0|1|1} stub=0x000D7CA3:{0|1|1}
// PON_TEST: stub=0x000D7B88:{0|1|1} stub=0x000D69C1:{0|1|1} out=0x000D69C1:ecx@0x60:0
PON_FUNC(0x000D812A) BOOL CNP3SequenceInstance::update(f32 dt) {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    BOOL done = FALSE;
    BOOL ok;
    do {
        s32 state = m_state;
        switch (state) {
        case STATE_NONE:
        case STATE_STOPPING:
            ok = TRUE;
            break;
        case STATE_READY:
            ok = stateReady();
            break;
        case STATE_PRE_PLAYING:
            ok = statePrePlaying();
            break;
        case STATE_PLAYING:
            ok = statePlaying(dt);
            break;
        case STATE_PRE_STOPPING:
            ok = statePreStopping();
            break;
        case STATE_STOPPED:
            m_state = STATE_DONE;
            ok = TRUE;
            break;
        case STATE_DONE:
        case STATE_PURGE:
            ok = stateDone();
            break;
        default:
            RimTrace("CNP3SequenceInstance::update():  Invalid state %i!\n", state);
            ok = FALSE;
            break;
        }
        if (!ok || state == m_state)
            done = TRUE;
    } while (!done);
    if (!ok) {
        RimTrace("CNP3SequenceInstance::update():  Failed to update state!\n");
        if (m_state != STATE_PURGE) {
            m_state = STATE_PURGE;
        } else {
            RimTrace("CNP3SequenceInstance::update():  Sequence instance will be purged!\n");
            m_state = STATE_NONE;
        }
    }
    if (m_state == STATE_NONE)
        shutdown();
    return TRUE;
}
