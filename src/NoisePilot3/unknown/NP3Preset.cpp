// NP3Preset.cpp - CNP3Preset (see NP3Preset.h), 0x000D3454-0x000D41CB.
//
// Bounds (no __FILE__ string): the .rdata of this unit is the CNP3Preset
// vftable (0x0028EEAC, right after NP3MixMan.cpp's last string) and the
// "CNP3Preset::..." messages (to 0x0028F18F); the CNP3PresetInstance vftable
// (0x0028F194) starts the next unit. The code starts with the three flag
// setters setup() calls (0x000D3454; the linker kept these copies of bodies
// other classes share) and ends with operator= (0x000D40C8); the next unit
// starts with CNP3PresetInstance's flag setters (0x000D41CC). File name after
// the class (a hypothesis).
#include "NoisePilot3/unknown/NP3Preset.h"

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Heap.h"
#include "NoisePilot3/unknown/DiskManFront.h"
#include "NoisePilot3/unknown/NP3.h"
#include "NoisePilot3/unknown/Sleeper.h"
#include "unknown/RimTrace.h"

extern "C" void* memset(void* dst, int value, unsigned int size);   // CRT 0x001F9DF0 (transparent)

// ---- other translation units -------------------------------------------------------------
PON_REF(0x002EA6D8, &CSingleton<CNP3>::s_instance);
PON_REF(0x00022E10, &CSingleton<CNP3>::create);
PON_REF(0x0002BEFB, &CSingleton<CSleeper>::create);
PON_REF(0x002EB6A4, &CSingleton<CSleeper>::s_instance);
PON_REF(0x000F0405, &CSleeper::sleep);

// Header helpers emitted in CIMS's file (before NP3.cpp's range).
PON_REF(0x000C9A4F, &CNP3Preset::getIsLoaded);

// NP3New<u8> 0x000C7D32 / NP3Delete<u8> 0x000E3A19: config/symbols.d/NP3.tsv.
// Heap.cpp's round-up helper.
u32 AlignUpU32(u32 value, u32 align);
PON_REF(0x00170432, &AlignUpU32);

// Presets with FLAG_10 whose data load is under way (.bss; a resource manager
// request waits until it is 0). Name descriptive.
extern s32 g_np3PresetsLoading_0030ACB4;
PON_REF(0x0030ACB4, &g_np3PresetsLoading_0030ACB4);

static inline CNP3* np3() {
    return CSingleton<CNP3>::getInstance();
}

// "preset": a set-up preset at `this` with three layers (layer table at
// 0x40300000; samples / voices partly captured).
// PON_FIXTURE preset: poke=0x4F000104:{1|1|3|0x89|0xF9|0x41|0x21|0x11|0} poke=0x4F000108:{2|0x10}
// PON_FIXTURE preset: poke=0x4F00010C:{0x1234|0x10077} poke=0x4F0001B4:{3|1|0|5} poke=0x4F0001BC:0x40300000
// PON_FIXTURE preset: poke=0x4F000120:{0x11|0xFFFF} poke=0x4F000122:{0xFFFF|0x22} poke=0x4F000124:{0x33|0xFFFF}
// PON_FIXTURE preset: poke=0x4F000160:{0x44|0xFFFF} poke=0x4F000162:{0x55|0xFFFF} poke=0x4F000164:{0xFFFF|0x66}

// ==== flag setters ===================================================================================

// PON_TEST: conv=thiscall args={0|1|2} ret=int poke=0x4F000104:{0|8|0xFFFFFFFF}
PON_FUNC(0x000D3454) BOOL CNP3Preset::setFlag08(BOOL on) {
    if (on == TRUE)
        m_flags |= FLAG_08;
    else
        m_flags &= ~FLAG_08;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|2} ret=int poke=0x4F000104:{0|0x40|0xFFFFFFFF}
PON_FUNC(0x000D346A) BOOL CNP3Preset::setFlag40(BOOL on) {
    if (on == TRUE)
        m_flags |= FLAG_40;
    else
        m_flags &= ~FLAG_40;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|2} ret=int poke=0x4F000104:{0|0x80|0xFFFFFFFF}
PON_FUNC(0x000D3480) BOOL CNP3Preset::setFlag80(BOOL on) {
    if (on == TRUE)
        m_flags |= FLAG_80;
    else
        m_flags &= ~FLAG_80;
    return TRUE;
}

// ==== construction ===================================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000D3496) CNP3Preset::CNP3Preset() {
    m_index = -1;
    m_fileOffset = -1;
    m_id = 0xFFFF;
    m_callback = NULL;
    m_user = 0;
    m_state = STATE_NONE;
    m_flags = 0;
    for (s32 i = 0; i < 32; i++) {
        m_samples[i] = 0xFFFF;
        m_voices[i] = 0xFFFF;
    }
    m_refCount = 0;
    m_loadCount = 0;
    m_buffer = NULL;
    m_bufferBlock = NULL;
    m_numLoaded = 0;
    m_numRequested = 0;
}

// vftable slot 2: presets are equal when their ids are.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=int poke=0x4000010C:{0x1234|7} poke=0x4F00010C:{0x1234|8}
PON_FUNC(0x000D352C) BOOL CNP3Preset::operator==(const CNP3Preset& other) {
    return m_id == other.m_id;
}

// ==== states (1/2) ===================================================================================

// Requests the unload (update() then releases everything).
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|2|0xFFFFFFFE|0xFFFFFFFF}
PON_FUNC(0x000D353E) BOOL CNP3Preset::unload() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    m_flags |= FLAG_UNLOAD;
    return TRUE;
}

// STATE_LOADING: the data is in when every requested load completed.
// PON_TEST: conv=thiscall ret=int poke=0x4F0001AC:{0|1|2} poke=0x4F0001AE:{0|1|2|0x101}
PON_FUNC(0x000D3552) BOOL CNP3Preset::stateLoading() {
    if (m_numRequested == m_numLoaded)
        m_state = STATE_LOADED;
    return TRUE;
}

// STATE_CAPTURING: done when every requested sample was captured.
// PON_TEST: conv=thiscall ret=int poke=0x4F0001AC:{0|1|2|0x8000} poke=0x4F0001AE:{0|1|2|3|0x8001}
PON_FUNC(0x000D356D) BOOL CNP3Preset::stateCapturing() {
    if (m_numRequested <= m_numLoaded)
        m_state = STATE_CAPTURED;
    return TRUE;
}

// STATE_FAILED: waits for the unload request.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|2|3|0xFD|0x202}
PON_FUNC(0x000D3588) BOOL CNP3Preset::stateFailed() {
    if ((u8)(m_flags & FLAG_UNLOAD) == FLAG_UNLOAD)
        m_state = STATE_UNLOADING;
    return TRUE;
}

// STATE_UNLOADED: still referenced -> load again, else done.
// PON_TEST: conv=thiscall ret=int poke=0x4F0001A0:{0|1|0x100|0xFFFF} poke=0x4F000104:{2|0xFFFFFFFF|3}
PON_FUNC(0x000D359D) BOOL CNP3Preset::stateUnloaded() {
    if (m_refCount != 0) {
        m_flags &= ~FLAG_UNLOAD;
        m_state = STATE_READY;
    } else {
        m_state = STATE_DONE;
    }
    return TRUE;
}

// Tells the owner (event, this preset's index, the user word).
// PON_TEST: conv=thiscall args={0|1|7} ret=int poke=0x4F000110:{0|0x40100000} poke=0x4F000108:{3|-1}
PON_FUNC(0x000D35BA) BOOL CNP3Preset::notify(s32 event) {
    if (m_callback)
        m_callback(event, m_index, m_user);
    return TRUE;
}

// A failed preset may be aborted: it is unloaded and its owner told (event 1).
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1|3|0x8} poke=0x4F000118:{8|8|0|7|12}
// PON_TEST: poke=0x4F0001A0:{0|5}
PON_FUNC(0x000D35D6) BOOL CNP3Preset::loadAbort() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (m_state == STATE_FAILED) {
        m_refCount = 0;
        m_flags |= FLAG_UNLOAD;
        notify(1);
        return TRUE;
    }
    RimTrace("CNP3Preset::loadAbort():  Abort attempted on Preset in state %i!\n", m_state);
    return FALSE;
}

// STATE_CAPTURED: the layers' sample callbacks are removed, the preset is
// loaded (its id marked in CNP3) and the owner told (event 0).
// PON_TEST: conv=thiscall ret=int seeds=128 use=preset poke=0x002EA6D8:0x40800100
PON_FUNC(0x000D360E) BOOL CNP3Preset::stateCaptured() {
    CNP3* engine = np3();
    for (u32 i = 0; i < m_data.m_numLayers; i++) {
        u16 sample = m_samples[i];
        if (sample != 0xFFFF) {
            u16 voice = m_voices[i];
            if (voice != 0xFFFF) {
                engine->removeSampleCallback(sample, voice);
                m_voices[i] = 0xFFFF;
            }
        }
    }
    if ((u8)(m_flags & FLAG_08) == FLAG_08)
        m_loadCount = 1;
    m_state = STATE_PLAYABLE;
    np3()->setIsPresetLoaded((u16)m_id, TRUE);
    notify(0);
    return TRUE;
}

// STATE_PLAYABLE: on an unload request the data goes to CNP3's graveyard.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|2|3|0xFD} poke=0x002EA6D8:0x40800100
PON_FUNC(0x000D36A5) BOOL CNP3Preset::statePlayable() {
    if ((u8)(m_flags & FLAG_UNLOAD) == FLAG_UNLOAD) {
        np3()->buryPresetData(&m_data);
        m_state = STATE_UNLOADING;
    }
    return TRUE;
}

// STATE_CAPTURE_FAILED: once every requested sample was captured or given up
// (its slot reset by callbackAudioMan), the preset failed.
// PON_TEST: conv=thiscall ret=int seeds=128 use=preset poke=0x4F0001AC:{0|1|2} poke=0x4F0001AE:{0|1|2|3|4}
// PON_TEST: poke=0x002EA6D8:0x40800100
PON_FUNC(0x000D36D5) BOOL CNP3Preset::stateCaptureFailed() {
    u16 missing = 0;
    for (u32 i = 0; i < m_data.m_numLayers; i++) {
        if (m_samples[i] == 0xFFFF)
            missing++;
    }
    if (m_numLoaded + missing >= m_numRequested) {
        np3()->setPresetsLoadingFailed();
        m_state = STATE_FAILED;
    }
    return TRUE;
}

// Releases the captured samples (and their callbacks), the data and the load
// buffer.
// PON_TEST: conv=thiscall ret=int seeds=128 use=preset poke=0x002EA6D8:0x40800100 stub=0x000CC9F9:{0|1}
PON_FUNC(0x000D372A) BOOL CNP3Preset::releaseData() {
    CNP3* engine = np3();
    for (u16 i = 0; i < m_data.m_numLayers; i++) {
        u16* sample = &m_samples[i];
        if (*sample != 0xFFFF) {
            u16* voice = &m_voices[i];
            if (*voice != 0xFFFF) {
                engine->removeSampleCallback(*sample, *voice);
                *voice = 0xFFFF;
            }
            if (!engine->releaseSample(*sample))
                RimTrace("CNP3Preset::unloadData():  Failed to release Sample!\n");
            *sample = 0xFFFF;
        }
    }
    m_data.clear();
    NP3Delete<u8>(m_bufferBlock, TRUE);
    m_buffer = NULL;
    return TRUE;
}

// The disk manager's callback for the data load (context: the size asked for,
// user data: the preset's index).
// PON_TEST: args={0x400|0x3FF|0},{0x400|0x400|0},{3|7} ret=void poke=0x002EA6D8:0x40800100
// PON_TEST: stub=0x000C9EF8:{0|1|1|1} out=0x000C9EF8:1:0x4F000100 poke=0x4F000104:{0x10|0|0x11}
// PON_TEST: poke=0x4F00010C:{0x1234|0x10077} poke=0x0030ACB4:{5|0}
PON_FUNC(0x000D37DB) void CNP3Preset::callbackLoaded(u32 bytesRead, u32 size, s32 index) {
    CNP3* engine = np3();
    CNP3Preset* preset = NULL;
    if (!engine->getPreset(index, &preset)) {
        RimTrace("CNP3Preset::callbackLoaded():  Failed to get target Preset!\n");
        return;
    }
    if ((u8)(preset->m_flags & FLAG_10) == FLAG_10)
        g_np3PresetsLoading_0030ACB4--;
    if (bytesRead != size) {
        RimTrace("CNP3Preset::callbackLoaded():  Preset %i only loaded %i/%i bytes!\n", (u16)preset->m_id, bytesRead,
                 size);
        NP3Delete<u8>(preset->m_bufferBlock, TRUE);
        preset->m_buffer = NULL;
        preset->m_data.clear();
        engine->setPresetsLoadingFailed();
        preset->m_state = STATE_FAILED;
        return;
    }
    preset->m_numLoaded++;
}

// The audio manager's callback for a layer's sample capture (user words: the
// preset's index and the layer).
// PON_TEST: args={0|1|2|5},int,{3|7},{0|2|31} ret=void poke=0x002EA6D8:0x40800100
// PON_TEST: stub=0x000C9EF8:{0|1|1|1} out=0x000C9EF8:1:0x4F000100
PON_FUNC(0x000D3885) void CNP3Preset::callbackAudioMan(s32 event, u32 a2, s32 index, u32 layer) {
    CNP3Preset* preset = NULL;
    if (!np3()->getPreset(index, &preset)) {
        RimTrace("CNP3Preset::callbackAudioMan():  Failed to get target Preset!\n");
        return;
    }
    switch (event) {
    case 0:
        preset->m_numLoaded++;
        break;
    case 1:
        preset->m_samples[layer] = 0xFFFF;
        preset->m_state = STATE_CAPTURE_FAILED;
        break;
    default:
        RimTrace("CNP3Preset::callbackAudioMan():  Unknown event %i!\n", event);
        break;
    }
}

// Starts a load unless the preset is playable (a failed one is released
// first); loads of FLAG_08 presets are counted.
// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x4F000104:{0|1|1|9|9|0xB} poke=0x4F000118:{0|8|3|0|8|6}
// PON_TEST: stub=0x000C9A4F:{0|0|0|1} stub=0x000D372A:{1}
PON_FUNC(0x000D38F5) BOOL CNP3Preset::load() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    if (!getIsLoaded()) {
        if (m_state == STATE_NONE || m_state == STATE_FAILED) {
            if (m_state == STATE_FAILED)
                releaseData();
            m_state = STATE_READY;
        }
        if ((u8)(m_flags & FLAG_08) == FLAG_08)
            m_loadCount++;
    }
    return TRUE;
}

// STATE_READY: takes the data from CNP3's graveyard when it is there, else
// requests its load into a fresh buffer (disk priority 9 with FLAG_20 /
// FLAG_40, 10 with FLAG_80, else 7; from the sample WAD when the presets are
// part of it).
// PON_TEST: conv=thiscall ret=int seeds=256 poke=0x002EA6D8:0x40800100 poke=0x408001DC:{0x400|0x1000}
// PON_TEST: poke=0x4F000104:{1|1|0x21|0x41|0x81|0x91|0x11|0x13|1} poke=0x4F0001A0:{1|1|1|2|5|1|1|1|0}
// PON_TEST: poke=0x4080050C:{-1|0x800} poke=0x40800518:{3|-1} poke=0x40800510:{4|6} poke=0x4F00011C:{0x3000|0}
// PON_TEST: poke=0x4F0001A8:0x40A00010 out=0x000C7D32:0:0x40A00010 execute=0x00170432
// PON_TEST: stub=0x000CA063:{0|0|0|0|0|0|1} stub=0x000EF426:{1} out=0x000EF426:1:{1|1|1|1|1|0}
// PON_TEST: poke=0x002EB708:0x40900100 stub=0x000F5365:{0|1|1|1} poke=0x0030ACB4:{0|4}
PON_FUNC(0x000D393C) BOOL CNP3Preset::stateReady() {
    CNP3* engine = np3();
    if ((u8)(m_flags & FLAG_UNLOAD) == FLAG_UNLOAD) {
        m_state = STATE_DONE;
        return TRUE;
    }
    if (m_refCount == 0) {
        m_state = STATE_UNLOADED;
        return TRUE;
    }
    m_data.clear();
    m_numLoaded = 0;
    m_numRequested = 0;
    m_data.m_id = (u16)m_id;
    if (engine->digPresetData(&m_data) == TRUE) {
        m_state = STATE_LOADED;
        return TRUE;
    }
    u32 size = engine->m_0DC;
    BOOL possible = FALSE;
    CHeap::getIsAllocationPossible(size + 0x40, &possible);
    if (!possible) {
        RimTrace("CNP3Preset::stateReady():  Failed to allocate load buffer!\n");
    } else {
        NP3Delete<u8>(m_bufferBlock, TRUE);
        NP3New<u8>(m_bufferBlock, size + 0x40);
        memset(m_bufferBlock, 0, size + 0x40);
        m_buffer = (u8*)AlignUpU32((u32)m_bufferBlock, 0x40);
        u32 flags = m_flags;
        s32 priority;
        if ((u8)(flags & FLAG_20) == FLAG_20 || (u8)(flags & FLAG_40) == FLAG_40)
            priority = 9;
        else
            priority = (u8)(flags & FLAG_80) == FLAG_80 ? 10 : 7;
        u32 offset;
        s32 file;
        if (engine->m_40C == -1) {
            offset = m_fileOffset;
            file = engine->m_presetFile;
        } else {
            offset = m_fileOffset + engine->m_40C;
            file = engine->m_sampleFile;
        }
        if (CSingleton<CDiskManFront>::getInstance()->requestReadBatch(
                (u8)priority, file, offset, 0, m_buffer, size, 1, (CDiskManRequest::Callback)&callbackLoaded,
                (void*)size, m_index, NULL)) {
            m_numRequested++;
            if ((u8)(m_flags & FLAG_10) == FLAG_10)
                g_np3PresetsLoading_0030ACB4++;
            m_state = STATE_LOADING;
            return TRUE;
        }
        NP3Delete<u8>(m_bufferBlock, TRUE);
        m_buffer = NULL;
        RimTrace("CNP3Preset::stateReady():  Failed to request read!\n");
    }
    engine->setPresetsLoadingFailed();
    m_state = STATE_FAILED;
    return TRUE;
}

// STATE_LOADED: parses the loaded data (unless it came from the graveyard),
// then captures each layer's sample. The capture kind and two of its flags
// follow the preset's group (10-13: kind 2, 11 also "faster"; 0x15: kind 3;
// 0x58: kind 0; both with flag 10 and "faster"); FLAG_20 / FLAG_40 ask for a
// fast capture, FLAG_80 for a faster one (which wins).
// PON_TEST: conv=thiscall ret=int seeds=512 poke=0x002EA6D8:0x40800100
// PON_TEST: poke=0x4F000104:{1|1|1|0x21|0x41|0x81|0xA1|0x05|0x03|1} poke=0x4F0001BC:{0|0x40300000|0x40300000}
// PON_TEST: poke=0x4F0001B4:{0x000B0002|0x000C0003|0x000A0001|0x000D0000|0x00150002|0x00580003|0x00070002}
// PON_TEST: poke=0x4F0001A4:0x40400000 poke=0x40400024:{0x000B0002|0x000C0001|0x00150003|0x00580002|0x00070001}
// PON_TEST: poke=0x40300002:{0|1|2|3} poke=0x40300022:{3|2} poke=0x40300042:{1|0}
// PON_TEST: execute=0x000D12A4 execute=0x000D12FB execute=0x000D12C6
// PON_TEST: stub=0x000D165C:{1|1|1|0} out=0x000D165C:ecx@0xC:0x40300000
// PON_TEST: stub=0x000CE7EF:{1|1|1|1|1|0} out=0x000CE7EF:13:{0x1234|0x10066} out=0x000CE7EF:14:{0x77|0xFFFF0088}
PON_FUNC(0x000D3B0E) BOOL CNP3Preset::stateLoaded() {
    CNP3* engine = np3();
    if ((u8)(m_flags & FLAG_CAPTURING) == FLAG_CAPTURING)
        return TRUE;
    if ((u8)(m_flags & FLAG_UNLOAD) == FLAG_UNLOAD) {
        m_state = STATE_UNLOADING;
        return TRUE;
    }
    s32 sample = -1;
    s32 voice = -1;
    BOOL fast = FALSE;
    BOOL faster = FALSE;
    BOOL a10 = FALSE;
    m_numLoaded = 0;
    m_numRequested = 0;
    u16 numLayers;
    if (m_data.m_layers == NULL) {
        CNP3PresetHeaderLocal header;
        header.set(m_buffer);
        u32 offset = 0x40;
        if (!m_data.setup(header.m_numLayers)) {
            engine->setPresetsLoadingFailed();
            m_state = STATE_FAILED;
            return TRUE;
        }
        static_cast<CNP3PresetHeader&>(m_data) = header;
        numLayers = m_data.m_numLayers;
        for (u16 i = 0; i < numLayers; i++) {
            m_data.m_layers[i].set((const u16*)(m_buffer + offset));
            offset += 0x20;
        }
        NP3Delete<u8>(m_bufferBlock, TRUE);
        m_buffer = NULL;
    } else {
        numLayers = m_data.m_numLayers;
    }
    for (u16 i = 0; i < numLayers; i++) {
        m_samples[i] = 0xFFFF;
        m_voices[i] = 0xFFFF;
    }
    s32 kind;
    switch (m_data.m_06) {
    case 0xB:
        faster = TRUE;
        kind = 2;
        break;
    case 0xC:
    case 0xA:
    case 0xD:
        kind = 2;
        break;
    case 0x15:
        kind = 3;
        a10 = TRUE;
        faster = TRUE;
        break;
    case 0x58:
        kind = 0;
        a10 = TRUE;
        faster = TRUE;
        break;
    default:
        kind = 0;
        break;
    }
    u32 flags = m_flags;
    if ((u8)(flags & FLAG_20) == FLAG_20 || (u8)(flags & FLAG_40) == FLAG_40)
        fast = TRUE;
    if ((u8)(flags & FLAG_80) == FLAG_80)
        faster = TRUE;
    if (faster == TRUE)
        fast = FALSE;
    for (u32 i = 0; (u16)i < numLayers; i++) {
        u32 layer = (u16)i;
        m_flags |= FLAG_CAPTURING;
        u32 bits = m_flags;
        CNP3PresetLayer* data = &m_data.m_layers[layer];
        u32 layerFlags = data->m_02[0];
        if (!engine->captureSample(data->m_sampleId, kind, 0xFFFFFFFF, layerFlags & 1, (layerFlags >> 1) & 1, 0,
                                   (bits >> 5) & 1, fast, faster, a10, (u32)&callbackAudioMan, m_index, layer,
                                   (u32)&sample, (u32)&voice)) {
            m_flags &= ~FLAG_CAPTURING;
            m_numRequested = numLayers;
            m_state = STATE_CAPTURE_FAILED;
            return TRUE;
        }
        m_samples[layer] = (u16)sample;
        m_voices[layer] = (u16)voice;
        m_flags &= ~FLAG_CAPTURING;
        m_numRequested++;
    }
    m_state = STATE_CAPTURING;
    return TRUE;
}

// STATE_UNLOADING.
// PON_TEST: conv=thiscall ret=int poke=0x4F00010C:{0x1234|0x10077} poke=0x002EA6D8:0x40800100
PON_FUNC(0x000D3DD6) BOOL CNP3Preset::stateUnloading() {
    releaseData();
    m_state = STATE_UNLOADED;
    np3()->setIsPresetLoaded((u16)m_id, FALSE);
    return TRUE;
}

// Runs the state machine until a state handler fails or leaves the state as
// it was; a failure moves to STATE_PURGE (from STATE_PURGE: purged). A preset
// back at STATE_NONE is shut down.
// PON_TEST: conv=thiscall ret=int seeds=256 poke=0x4F000104:{0|1|1|1|1|1|1}
// PON_TEST: poke=0x4F000118:{0|1|2|3|4|5|6|7|8|9|10|11|12|13|-1|0|12}
// PON_TEST: stub=0x000D393C:{0|1|1} out=0x000D393C:ecx@0x18:{12|1|12|2} stub=0x000D3552:{0|1|1}
// PON_TEST: stub=0x000D3B0E:{0|1|1} stub=0x000D356D:{0|1|1} stub=0x000D360E:{0|1|1} stub=0x000D36A5:{0|1|1}
// PON_TEST: stub=0x000D36D5:{0|1|1} stub=0x000D3588:{0|1|1} stub=0x000D3DD6:{0|1|1} stub=0x000D359D:{0|1|1}
PON_FUNC(0x000D3E01) BOOL CNP3Preset::update() {
    if (!(m_flags & FLAG_SETUP))
        return FALSE;
    BOOL done = FALSE;
    BOOL ok;
    do {
        s32 state = m_state;
        switch (state) {
        case STATE_NONE:
            ok = TRUE;
            break;
        case STATE_READY:
            ok = stateReady();
            break;
        case STATE_LOADING:
            ok = stateLoading();
            break;
        case STATE_LOADED:
            ok = stateLoaded();
            break;
        case STATE_CAPTURING:
            ok = stateCapturing();
            break;
        case STATE_CAPTURED:
            ok = stateCaptured();
            break;
        case STATE_PLAYABLE:
            ok = statePlayable();
            break;
        case STATE_CAPTURE_FAILED:
            ok = stateCaptureFailed();
            break;
        case STATE_FAILED:
            ok = stateFailed();
            break;
        case STATE_UNLOADING:
            ok = stateUnloading();
            break;
        case STATE_UNLOADED:
            ok = stateUnloaded();
            break;
        case STATE_DONE:
        case STATE_PURGE:
            m_state = STATE_NONE;
            ok = TRUE;
            break;
        default:
            RimTrace("CNP3Preset::update():  Invalid state %i!\n", state);
            ok = FALSE;
            break;
        }
        if (!ok || state == m_state)
            done = TRUE;
    } while (!done);
    if (!ok) {
        RimTrace("CNP3Preset::update():  Failed to update state!\n");
        if (m_state != STATE_PURGE) {
            m_state = STATE_PURGE;
        } else {
            RimTrace("CNP3Preset::update():  Preset will be purged!\n");
            m_state = STATE_NONE;
        }
    }
    if (m_state == STATE_NONE)
        shutdown();
    return TRUE;
}

// Unloads the preset (updating until it is back at STATE_NONE) and resets it.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0xFFFFFFFF|1|0x80} poke=0x4F000118:{0|0|5|5}
// PON_TEST: stub=0x000D3E01:{1} out=0x000D3E01:ecx@0x18:{0|5|0} poke=0x002EB6A4:0x40800100
PON_FUNC(0x000D3F1D) BOOL CNP3Preset::shutdown() {
    unload();
    while (m_state != STATE_NONE) {
        CSleeper::getInstance()->sleep(16666);
        update();
    }
    m_index = -1;
    m_flags &= 0xFFFFFF01;
    m_fileOffset = -1;
    m_callback = NULL;
    m_user = 0;
    m_state = STATE_NONE;
    m_data.clear();
    m_flags &= ~FLAG_SETUP;
    m_refCount = 0;
    m_loadCount = 0;
    m_buffer = NULL;
    m_bufferBlock = NULL;
    m_numLoaded = 0;
    m_numRequested = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000D3F9D) CNP3Preset::~CNP3Preset() {
    shutdown();
}

// Sets the preset up (unless it is): FLAG_40 only without FLAG_80.
// PON_TEST: conv=thiscall args=int,{0x1234|0x10077},{0x800|-1|0},{0|1|2},{0|1|2},{0|1|2},ptr,int ret=int seeds=128
// PON_TEST: poke=0x4F000104:{0|0|0|1|0xFFFFFFFE}
PON_FUNC(0x000D3FE7) BOOL CNP3Preset::setup(s32 index, u16 id, s32 fileOffset, BOOL flag08, BOOL flag40, BOOL flag80,
                                            NP3PresetCallback callback, u32 user) {
    if ((u8)(m_flags & FLAG_SETUP) == FLAG_SETUP)
        return TRUE;
    if (fileOffset == -1) {
        RimTrace("CNP3Preset::setup():  Invalid file offset!\n");
        return FALSE;
    }
    m_index = index;
    m_id = id;
    m_callback = callback;
    m_user = user;
    m_flags = 0;
    m_fileOffset = fileOffset;
    setFlag08(flag08);
    if (flag80 == FALSE)
        setFlag40(flag40);
    setFlag80(flag80);
    m_flags &= ~(FLAG_UNLOAD | FLAG_CAPTURING | FLAG_10 | FLAG_20);
    m_state = STATE_NONE;
    for (s32 i = 0; i < 32; i++) {
        m_samples[i] = 0xFFFF;
        m_voices[i] = 0xFFFF;
    }
    m_flags |= FLAG_SETUP;
    m_refCount = 0;
    m_loadCount = 0;
    m_buffer = NULL;
    m_bufferBlock = NULL;
    m_numLoaded = 0;
    m_numRequested = 0;
    return TRUE;
}

// vftable slot 1: shuts this preset down and, when the other one is set up,
// sets it up the same way and copies its state (not its load buffer).
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr seeds=128 poke=0x40000104:{0|1|0xC9|0xFFFFFFFF}
// PON_TEST: poke=0x4000010C:{0x1234|0x10077} poke=0x40000120:{0x11|0xFFFF} poke=0x400001A0:{3|0}
// PON_TEST: stub=0x000D3FE7:{1|1|0}
PON_FUNC(0x000D40C8) CNP3Preset& CNP3Preset::operator=(const CNP3Preset& other) {
    if (this != &other) {
        shutdown();
        u32 flags = other.m_flags;
        if ((u8)(flags & FLAG_SETUP) == FLAG_SETUP) {
            if (setup(other.m_index, (u16)other.m_id, other.m_fileOffset, (flags >> 3) & 1, (flags >> 6) & 1,
                      (flags >> 7) & 1, other.m_callback, other.m_user) == TRUE) {
                m_flags = other.m_flags;
                m_state = other.m_state;
                m_data = other.m_data;
                for (s32 i = 0; i < 32; i++) {
                    m_samples[i] = other.m_samples[i];
                    m_voices[i] = other.m_voices[i];
                }
                m_refCount = other.m_refCount;
                m_buffer = NULL;
                m_bufferBlock = NULL;
                m_loadCount = other.m_loadCount;
                m_numLoaded = other.m_numLoaded;
                m_numRequested = other.m_numRequested;
            } else {
                RimTrace("CNP3Preset::operator=():  Failed to setup this Preset!\n");
            }
        }
    }
    return *this;
}
