// NP3MiscMan.cpp - CNP3MiscMan and its sound modes (see NP3MiscMan.h),
// 0x000D223C-0x000D2ABA. One translation unit by its .rdata: the CNP3SoundMode,
// CSingleton<CNP3MiscMan> and CNP3MiscMan vftables (0x0028E8FC-0x0028E90C),
// then the CNP3SoundMode / CNP3MiscMan messages and "common\misc\SoundModes.bin"
// (to 0x0028ED0B); NP3MixMan.cpp's CNP3MixManProgram vftable follows. File
// name after the class (a hypothesis).
#include "NoisePilot3/unknown/NP3MiscMan.h"

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/ChainImpl.h"
#include "NoisePilot3/unknown/NP3.h"
#include "unknown/RimTrace.h"

// ---- other translation units -------------------------------------------------------------
PON_REF(0x002EA6D8, &CSingleton<CNP3>::s_instance);
PON_REF(0x00022E10, &CSingleton<CNP3>::create);
PON_REF(0x0030ACA0, &CSingleton<CNP3MiscMan>::s_instance);
PON_REF(0x000CB684, &CSingleton<CNP3MiscMan>::create);
PON_REF(0x000CB2B9, &CNP3::setCallback);
PON_REF(0x000CABF9, &CNP3::stop);
PON_REF(0x000CADE2, &CNP3::setGain);
PON_REF(0x000CB7B3, &CNP3::play);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);

// The gain slider (a later file's class).
PON_REF(0x000D8253, &CNP3Slider::shutdown);
PON_REF(0x000D8339, &CNP3Slider::setup);
PON_REF(0x000D826C, &CNP3Slider::update);
PON_REF(0x000D82B6, &CNP3Slider::getValue);
PON_REF(0x000D83B0, &CNP3Slider::start);

// The game's file helpers (cdecl; the flag reads from the WAD).
bool File_Exists_00157291(const char* name, bool inWad);
PON_REF(0x00157291, &File_Exists_00157291);
u32 File_GetSize_001572E0(const char* name, bool inWad);
PON_REF(0x001572E0, &File_GetSize_001572E0);
void* File_Incbin_001576CD(const char* name, bool inWad, bool a3);
PON_REF(0x001576CD, &File_Incbin_001576CD);

// The platform interface's free callback (0x002EEC88 + 0xE84).
extern void (*g_np3PlatformFree_002EFB0C)(void* p);
PON_REF(0x002EFB0C, &g_np3PlatformFree_002EFB0C);

// The constructors / destructors the array forms pass by address.
extern "C" void CNP3SoundMode_Ctor_000D223C();
PON_REF(0x000D223C, &CNP3SoundMode_Ctor_000D223C);
extern "C" void CNP3SoundMode_Dtor_000D282A();
PON_REF(0x000D282A, &CNP3SoundMode_Dtor_000D282A);

// The fade time of a record field (milliseconds, unsigned) as a float.
static inline f32 np3FadeTime(s32 ms) {
    return (f32)(u32)ms;
}

// "mode": a set-up sound mode at `this` (id 1), its gain slider at +0x1C; the
// engine at 0x40800100, the misc manager (records at 0x40300000) at 0x40900100.
// PON_FIXTURE mode: poke=0x4F000104:{0|1|1|1} poke=0x4F000108:1 poke=0x002EA6D8:0x40800100
// PON_FIXTURE mode: poke=0x0030ACA0:0x40900100 poke=0x40900108:0x40300000 poke=0x40300014:0x123
// PON_FIXTURE mode: poke=0x40300018:{0xFFFF|0x124|0x2C3} poke=0x4030001C:{0x125|-1} poke=0x40300020:{500|0x80000001}
// PON_FIXTURE mode: poke=0x40300024:{250|0xFFFFFFFF}

// ==== CNP3SoundMode (1/2) ===========================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000D223C) CNP3SoundMode::CNP3SoundMode() {
    m_isSetup = 0;
    m_id = 0;
    m_handles[0] = -1;
    m_handles[1] = -1;
    m_handles[2] = -1;
    m_activeCount = 0;
}

// ==== CSingleton<CNP3MiscMan> =====================================================================

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000D228A) CSingleton<CNP3MiscMan>::CSingleton() {}

// 0x000D229C: inline, so that ~CNP3MiscMan inlines it as MSVC did; its
// out-of-line copy is a generated function. The empty statement keeps clang
// from skipping the vptr store.
template <> inline __attribute__((used)) CSingleton<CNP3MiscMan>::~CSingleton() {
    ;
}

void __thiscall CSingleton_NP3MiscMan_Dtor_000D229C(void* self);
PON_REF(0x000D229C, &CSingleton_NP3MiscMan_Dtor_000D229C);

// Slot 0 of the CSingleton<CNP3MiscMan> vftable (compiler-generated).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
template <> PON_FUNC(0x000D22A7) void* CSingleton<CNP3MiscMan>::scalarDeletingDestructor(u32 flags) {
    CSingleton_NP3MiscMan_Dtor_000D229C(this);
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}

// ==== CNP3MiscMan (1/2) ===========================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000D22C3) CNP3MiscMan::CNP3MiscMan() {
    m_isSetup = 0;
    m_records = NULL;
    m_numSoundModes = 0;
    m_soundModes = NULL;
}

// ==== CNP3SoundMode (2/2) ===========================================================================

// Stops one part (its sequence instance) after detaching the callback.
// PON_TEST: conv=thiscall args={0|1|2} ret=int use=mode poke=0x4F00010C:{-1|7} poke=0x4F000110:{-1|8} poke=0x4F000114:{-1|9}
PON_FUNC(0x000D22E3) BOOL CNP3SoundMode::stopPart(u32 part) {
    CSingleton<CNP3>::create();
    CNP3* np3 = CSingleton<CNP3>::s_instance;
    s32* handle = &m_handles[part];
    if (*handle != -1) {
        np3->setCallback(*handle, NP3_TYPE_SEQUENCE, NULL, 0, 0);
        np3->stop(*handle, NP3_TYPE_SEQUENCE);
        *handle = -1;
    }
    return TRUE;
}

// Runs the gain slider; while it rises the loop's gain follows it, once it fell
// and the mode is inactive the loop stops.
// PON_TEST: conv=thiscall ret=int seeds=128 use=mode poke=0x4F000110:{-1|8} poke=0x4F000118:{0|1}
// PON_TEST: poke=0x4F000134:{0x3F000000|0x3F800000} poke=0x4F000138:{0x3F800000|0x3F000000|0x7FC00000}
// PON_TEST: stub=0x000D826C:{0|1|1|1} stub=0x000D82B6:f{0.25|0.7} stub=0x000D22E3:{1}
PON_FUNC(0x000D2326) BOOL CNP3SoundMode::update() {
    if (!m_isSetup)
        return FALSE;
    BOOL rising = m_gain.m_target > m_gain.m_value;
    if (!m_gain.update(1.0f)) {
        RimTrace("CNP3SoundMode::update():  Failed to update gain slider!\n");
        return FALSE;
    }
    s32 loop = m_handles[1];
    if (loop != -1) {
        if (rising == TRUE) {
            CSingleton<CNP3>::create();
            CNP3* np3 = CSingleton<CNP3>::s_instance;
            np3->setGain(loop, NP3_TYPE_SEQUENCE, (f32)m_gain.getValue());
        } else if (m_activeCount == 0) {
            stopPart(1);
        }
    }
    return TRUE;
}

// The loop started: fade the gain in.
// PON_TEST: conv=thiscall args={0|1|2} ret=int use=mode stub=0x000D82B6:f{0.25|0.7} stub=0x000D83B0:{0|1}
PON_FUNC(0x000D23AE) BOOL CNP3SoundMode::onStarted(s32 part) {
    if (part == 1) {
        CSingleton<CNP3MiscMan>::create();
        f32 time = np3FadeTime(CSingleton<CNP3MiscMan>::s_instance->m_records[m_id].m_fadeInMs);
        if (!m_gain.start((f32)m_gain.getValue(), 1.0f, time, 2)) {
            RimTrace("CNP3SoundMode::onStarted():  Failed to start gain slider!\n");
            return FALSE;
        }
    }
    return TRUE;
}

// The parts' sequence callback: event 2 (started) / 9 (ended; the handle is
// dropped). User word 1 is the sound mode, 2 the part.
// PON_TEST: args={0|2|9},int,int,0x4F000100,{0|1|2} ret=void stub=0x000D23AE:{1}
PON_FUNC(0x000D2420) void CNP3SoundMode::callback(s32 event, s32 type, s32 index, u32 user1, u32 user2) {
    CNP3SoundMode* mode = (CNP3SoundMode*)user1;
    if (event == 2)
        mode->onStarted(user2);
    else if (event == 9)
        mode->m_handles[user2] = -1;
}

// ==== CNP3MiscMan (2/2) ===========================================================================

// PON_TEST: conv=thiscall ret=int poke=0x4F00010C:{0|1|3} poke=0x4F000110:0x40300000 stub=0x000D2326:{0|1}
PON_FUNC(0x000D2449) BOOL CNP3MiscMan::updateSoundModes() {
    for (u32 i = 0; i < m_numSoundModes; i++)
        m_soundModes[i].update();
    return TRUE;
}

// Plays a part (0 intro, 1 loop, 2 outro): an intro / outro that still plays is
// detached first; nothing for an empty id (0xFFFF, -1) or the silent sequence
// 0x2C3; the loop's gain then fades in (when it already plays) and follows the
// slider.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=int seeds=256 use=mode
// PON_TEST: poke=0x4F00010C:{-1|7} poke=0x4F000110:{-1|8} poke=0x4F000114:{-1|9} poke=0x40300014:{0x123|0xFFFF}
// PON_TEST: stub=0x000CB7B3:{0|1|1} stub=0x000D82B6:f{0.25|0.7} stub=0x000D83B0:{0|1|1}
PON_FUNC(0x000D2471) BOOL CNP3SoundMode::playPart(u32 part) {
    CSingleton<CNP3>::create();
    CNP3* np3 = CSingleton<CNP3>::s_instance;
    CSingleton<CNP3MiscMan>::create();
    NP3SoundModeRecord* records = CSingleton<CNP3MiscMan>::s_instance->m_records;
    u32 sound;
    if (part == 0) {
        sound = records[m_id].m_sounds[0];
        if (m_handles[0] != -1) {
            np3->setCallback(m_handles[0], NP3_TYPE_SEQUENCE, NULL, 0, 0);
            m_handles[0] = -1;
        }
    } else if (part == 1) {
        sound = records[m_id].m_sounds[1];
    } else if (part == 2) {
        sound = records[m_id].m_sounds[2];
        if (m_handles[2] != -1) {
            np3->setCallback(m_handles[2], NP3_TYPE_SEQUENCE, NULL, 0, 0);
            m_handles[2] = -1;
        }
    } else {
        RimTrace("CNP3SoundMode::playPart():  Invalid part %u!\n", part);
        return FALSE;
    }
    if (sound != 0xFFFF && sound != 0xFFFFFFFF && sound != 0x2C3) {
        s32* handle = &m_handles[part];
        if (*handle == -1) {
            if (!np3->play(sound, NP3_TYPE_SEQUENCE, (NP3InstanceCallback)&callback, (u32)this, part, handle)) {
                RimTrace("CNP3SoundMode::playPart():  Failed to play!\n");
                return FALSE;
            }
        } else {
            if (part != 1)
                return TRUE;
            CSingleton<CNP3MiscMan>::create();
            f32 time = np3FadeTime(CSingleton<CNP3MiscMan>::s_instance->m_records[m_id].m_fadeInMs);
            if (!m_gain.start((f32)m_gain.getValue(), 1.0f, time, 2)) {
                RimTrace("CNP3SoundMode::playPart():  Failed to start gain slider!\n");
                return FALSE;
            }
            np3->setGain(m_handles[1], NP3_TYPE_SEQUENCE, (f32)m_gain.getValue());
            return TRUE;
        }
    }
    if (part == 1)
        np3->setGain(m_handles[1], NP3_TYPE_SEQUENCE, (f32)m_gain.getValue());
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1} stub=0x000D2449:{0|1}
PON_FUNC(0x000D25E7) BOOL CNP3MiscMan::update() {
    if (!m_isSetup)
        return FALSE;
    if (!updateSoundModes()) {
        RimTrace("CNP3MiscMan::update():  Failed to update Sound Modes!\n");
        return FALSE;
    }
    return TRUE;
}

// The first activation plays the intro and the loop; activations nest.
// PON_TEST: conv=thiscall ret=int seeds=128 use=mode poke=0x4F000118:{0|0|2} stub=0x000D2471:{0|1|1|0|1}
PON_FUNC(0x000D2608) BOOL CNP3SoundMode::activate() {
    if (!m_isSetup)
        return FALSE;
    if (m_activeCount == 0) {
        if (!playPart(0)) {
            RimTrace("CNP3SoundMode::activate():  Failed to play intro!\n");
            return FALSE;
        }
        if (!playPart(1)) {
            RimTrace("CNP3SoundMode::activate():  Failed to play loop!\n");
            return FALSE;
        }
    }
    m_activeCount++;
    return TRUE;
}

// The last deactivation (or any with `all`) plays the outro and fades the gain out.
// PON_TEST: conv=thiscall args={0|1|2} ret=int seeds=256 use=mode poke=0x4F000118:{0|1|1|3}
// PON_TEST: stub=0x000D2471:{0|1|1} stub=0x000D82B6:f{0.25|0.7} stub=0x000D83B0:{0|1|1}
PON_FUNC(0x000D264C) BOOL CNP3SoundMode::deactivate(BOOL all) {
    if (!m_isSetup)
        return FALSE;
    if (m_activeCount == 0)
        return TRUE;
    if (all == TRUE)
        m_activeCount = 1;
    if (m_activeCount == 1) {
        if (!playPart(2)) {
            RimTrace("CNP3SoundMode::deactivate():  Failed to play outro!\n");
            return FALSE;
        }
        CSingleton<CNP3MiscMan>::create();
        f32 time = np3FadeTime(CSingleton<CNP3MiscMan>::s_instance->m_records[m_id].m_fadeOutMs);
        if (!m_gain.start((f32)m_gain.getValue(), 0.0001f, time, 2)) {
            RimTrace("CNP3SoundMode::deactivate():  Failed to start gain slider!\n");
            return FALSE;
        }
    }
    m_activeCount--;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|5} ret=int poke=0x4F000104:{0|1|1|1} poke=0x4F00010C:{0|2|8}
// PON_TEST: poke=0x4F000110:0x40300000 stub=0x000D2608:{0|1}
PON_FUNC(0x000D26FF) BOOL CNP3MiscMan::activateSoundMode(u32 id) {
    if (!m_isSetup)
        return FALSE;
    if (id >= m_numSoundModes) {
        RimTrace("CNP3MiscMan::activateSoundMode():  Invalid Sound Mode ID %u!\n", id);
        return FALSE;
    }
    if (!m_soundModes[id].activate()) {
        RimTrace("CNP3MiscMan::activateSoundMode():  Failed to activate Sound Mode ID %u!\n", id);
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|5},{0|1} ret=int poke=0x4F000104:{0|1|1|1} poke=0x4F00010C:{0|2|8}
// PON_TEST: poke=0x4F000110:0x40300000 stub=0x000D264C:{0|1}
PON_FUNC(0x000D2746) BOOL CNP3MiscMan::deactivateSoundMode(u32 id, BOOL all) {
    if (!m_isSetup)
        return FALSE;
    if (id >= m_numSoundModes) {
        RimTrace("CNP3MiscMan::deactivateSoundMode():  Invalid Sound Mode ID %u!\n", id);
        return FALSE;
    }
    if (!m_soundModes[id].deactivate(all)) {
        RimTrace("CNP3MiscMan::deactivateSoundMode():  Failed to deactivate Sound Mode ID %u!\n", id);
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int stub=0x000D264C:{1} stub=0x000D22E3:{1} stub=0x000D8253:{1}
PON_FUNC(0x000D2791) BOOL CNP3SoundMode::shutdown() {
    deactivate(TRUE);
    stopPart(0);
    stopPart(1);
    stopPart(2);
    m_gain.shutdown();
    m_id = 0;
    m_handles[0] = -1;
    m_handles[1] = -1;
    m_handles[2] = -1;
    m_activeCount = 0;
    m_isSetup = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F00010C:{0|1|3} poke=0x4F000110:{0|0x40300004}
// PON_TEST: poke=0x4F000108:{0|0x40400000} poke=0x002EFB0C:0x00012345 stub=0x000D2791:{1}
PON_FUNC(0x000D27DA) BOOL CNP3MiscMan::shutdown() {
    for (u32 i = 0; i < m_numSoundModes; i++)
        m_soundModes[i].shutdown();
    NP3Delete(m_soundModes, TRUE);
    if (m_records) {
        g_np3PlatformFree_002EFB0C(m_records);
        m_records = NULL;
    }
    m_numSoundModes = 0;
    m_isSetup = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void stub=0x000D2791:{1}
PON_FUNC(0x000D282A) CNP3SoundMode::~CNP3SoundMode() {
    shutdown();
}

// PON_TEST: conv=thiscall args={0|1|7} ret=int poke=0x4F000104:{0|1|2} stub=0x000D8339:{0|1|1} stub=0x000D2791:{1}
PON_FUNC(0x000D2871) BOOL CNP3SoundMode::setup(u32 id) {
    if (m_isSetup == TRUE)
        return TRUE;
    m_id = id;
    if (m_gain.setup(0.0001f, 2)) {
        m_handles[0] = -1;
        m_handles[1] = -1;
        m_handles[2] = -1;
        m_activeCount = 0;
        m_isSetup = TRUE;
        return TRUE;
    }
    RimTrace("CNP3SoundMode::setup():  Failed to setup gain slider!\n");
    shutdown();
    return FALSE;
}

// PON_TEST: conv=thiscall ret=void stub=0x000D27DA:{1}
PON_FUNC(0x000D28D1) CNP3MiscMan::~CNP3MiscMan() {
    shutdown();
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x000D290F) void NP3New<CNP3SoundMode>(CNP3SoundMode*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CNP3SoundMode_Ctor_000D223C, (void*)&CNP3SoundMode_Dtor_000D282A);
}

// Slot 0 of the CNP3SoundMode vftable (the compiler's vector deleting destructor).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
PON_FUNC(0x000D29AE) void* CNP3SoundMode::vectorDeletingDestructor(u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)this - 1;
        eh_vector_destructor_iterator_001F92F8(this, sizeof(*this), *cookie, (void*)&CNP3SoundMode_Dtor_000D282A);
        if (flags & 1)
            CHeapBase::operator delete[](cookie);
        return cookie;
    }
    this->CNP3SoundMode::~CNP3SoundMode();
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}

// Reads "common\misc\SoundModes.bin" (records of 5 words; when the file is
// missing, the modes already counted are set up) and sets every mode up.
// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x4F000104:{0|0|0|1} poke=0x002EA6D8:{0|0x40800100|0x40800100}
// PON_TEST: stub=0x00157291:{0|1|1} stub=0x001572E0:{0x14|0x3C|0x13} stub=0x001576CD:{0|0x40300000|0x40300000}
// PON_TEST: poke=0x4F00010C:{0|2} stub=0x000D290F:{0} out=0x000D290F:0:0x40400004 stub=0x000D2871:{1|1|0|1}
// PON_TEST: stub=0x000D27DA:{1}
PON_FUNC(0x000D29F9) BOOL CNP3MiscMan::setup() {
    BOOL result = FALSE;
    if (m_isSetup == TRUE)
        return TRUE;
    if (!CSingleton<CNP3>::s_instance)
        return FALSE;
    const char* name = "common\\misc\\SoundModes.bin";
    if (File_Exists_00157291(name, true)) {
        m_numSoundModes = File_GetSize_001572E0(name, true) / sizeof(NP3SoundModeRecord);
        m_records = (NP3SoundModeRecord*)File_Incbin_001576CD(name, true, false);
        if (!m_records) {
            RimTrace("CNP3MiscMan::setup():  Failed to read %s!\n", name);
            shutdown();
            return result;
        }
    }
    NP3New(m_soundModes, m_numSoundModes);
    for (u32 i = 0; i < m_numSoundModes; i++) {
        if (!m_soundModes[i].setup(i)) {
            RimTrace("CNP3MiscMan::setup():  Failed to setup Sound Mode!\n");
            shutdown();
            return result;
        }
    }
    m_isSetup = TRUE;
    result = TRUE;
    return result;
}
