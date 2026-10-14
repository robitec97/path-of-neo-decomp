// NP3MixMan.cpp - CNP3MixMan and its programs (see NP3MixMan.h),
// 0x000D2ABB-0x000D3453. One translation unit by its .rdata: the
// CNP3MixManProgram vftable (0x0028ED10), the getIsProgramActive /
// figureGroupMixingGains messages, the CSingleton<CNP3MixMan> vftable, the
// startProgram message, the CNP3MixMan vftable, the loadData / setup
// messages and "common\Sound\MixManData" (to 0x0028EEA7); CNP3Preset's
// vftable (0x0028EEAC) starts the next unit, whose code starts at 0x000D3454.
// File name after the class (a hypothesis).
#include "NoisePilot3/unknown/NP3MixMan.h"

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Heap.h"
#include "NoisePilot3/unknown/DiskManFront.h"
#include "NoisePilot3/unknown/NP3.h"
#include "unknown/RimTrace.h"

extern "C" void* memset(void* dst, int value, unsigned int size);   // CRT 0x001F9DF0 (transparent)

// ---- other translation units -------------------------------------------------------------
PON_REF(0x002EA6D8, &CSingleton<CNP3>::s_instance);
PON_REF(0x00022E10, &CSingleton<CNP3>::create);
PON_REF(0x000C9D63, &CNP3::figureFilename);
PON_REF(0x000E449A, &NP3_ClassDelete_000E449A);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);
PON_REF(0x000C7D32, &NP3New<u8>);
PON_REF(0x000E3A19, &NP3Delete<u8>);

// The gain slider (a later file's class).
PON_REF(0x000D8253, &CNP3Slider::shutdown);
PON_REF(0x000D8339, &CNP3Slider::setup);
PON_REF(0x000D826C, &CNP3Slider::update);
PON_REF(0x000D82B6, &CNP3Slider::getValue);
PON_REF(0x000D83B0, &CNP3Slider::start);

// Decibels to a gain scalar (the audio manager's table; cdecl, ST0).
x87 NP3_DbToScalar_000E3917(f32 db);
PON_REF(0x000E3917, &NP3_DbToScalar_000E3917);

// Constructors / destructors the eh vector iterators get by address.
extern "C" void CNP3MixManProgram_Ctor_000D3139();
PON_REF(0x000D3139, &CNP3MixManProgram_Ctor_000D3139);
extern "C" void CNP3MixManProgram_Dtor_000D2B09();
PON_REF(0x000D2B09, &CNP3MixManProgram_Dtor_000D2B09);
extern "C" void CNP3Slider_Ctor_000D821D();
PON_REF(0x000D821D, &CNP3Slider_Ctor_000D821D);
extern "C" void CNP3Slider_Dtor_000D8319();
PON_REF(0x000D8319, &CNP3Slider_Dtor_000D8319);

#define NP3_MIN_GAIN 0.0001f

// A fade time (an unsigned count) as a float.
static inline f32 np3FadeTime(u32 fade) {
    return (f32)fade;
}

// "mix": a set-up mix manager at `this`, data loaded, top level {-1|1|3}
// (programs 5 / 9 / 0x20 at levels 1 / 3 / 0). Program p is at
// 0x4F00040C + 0x48 * p (header +4: fade-out, fade-in, level at +6; buses
// from +8): 5 at 0x4F000574, 9 at 0x4F000694, 0x20 at 0x4F000D0C; the level
// programs are at 0x4F00230C, the top level at 0x4F00232C.
// PON_FIXTURE mix: poke=0x4F000104:{0|1|1|1} poke=0x4F000108:{0|1|1} poke=0x4F00232C:{-1|1|3}
// PON_FIXTURE mix: poke=0x4F002310:{-1|5} poke=0x4F002318:{-1|9|-1} poke=0x4F00230C:{0x20|-1}

// ==== CNP3MixManProgram (1/2) ==================================================================

// The bus's attenuation in dB (-0.01 per unit), unrounded.
// PON_TEST: conv=thiscall args={0|5|31} ret=double poke=0x4F000108:{0|0x1F40|0xFFFF} poke=0x4F000112:{0|0x2001|0x1F3F}
// PON_TEST: poke=0x4F000146:{0|0x1F40|0xE001}
PON_FUNC(0x000D2ABB) x87 CNP3MixManProgram::getAttenuationDb(u32 bus) {
    s32 units = -(s32)(m_buses[bus] & 0x1FFF);
    return (x87)units * (x87)0.01f;
}

// PON_TEST: conv=thiscall args={0|5|31} ret=double stub=0x000D2ABB:f{0|-80|-0.5} stub=0x000E3917:f{1|0.5|0.25}
PON_FUNC(0x000D2ADD) x87 CNP3MixManProgram::getBusGain(u32 bus) {
    return NP3_DbToScalar_000E3917((f32)getAttenuationDb(bus));
}

// ==== CNP3MixMan (1/3) ==========================================================================

// PON_TEST: conv=thiscall ret=int poke=0x4F00232C:{-1|0|3|7} poke=0x4F002318:{-1|0x12}
PON_FUNC(0x000D2AF3) s32 CNP3MixMan::getActiveProgram() {
    if (m_topLevel == -1)
        return -1;
    return m_levelProgram[m_topLevel];
}

// ==== CNP3MixManProgram (2/2) ==================================================================

// vftable slot 1.
// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr
PON_FUNC(0x000D2B10) CNP3MixManProgram& CNP3MixManProgram::operator=(const CNP3MixManProgram& other) {
    if (this != &other) {
        m_header = other.m_header;
        for (s32 i = 0; i < NP3_MIXMAN_BUSES; i++)
            m_buses[i] = other.m_buses[i];
    }
    return *this;
}

// The record: the header word, then the 32 bus words.
// PON_TEST: conv=thiscall args=ptr ret=int
PON_FUNC(0x000D2B3B) BOOL CNP3MixManProgram::set(const u32* record) {
    m_header = record[0];
    const u16* bus = (const u16*)(record + 1);
    for (s32 i = 0; i < NP3_MIXMAN_BUSES; i++)
        m_buses[i] = bus[i];
    return TRUE;
}

// Any bus but the first flagged 0x4000.
// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x4F000108:{0|0x4000} poke=0x4F00010A:{0|0x4000|0x8000}
// PON_TEST: poke=0x4F000146:{0|0x4000|0xBFFF}
PON_FUNC(0x000D2B62) BOOL CNP3MixManProgram::getHasMusicFlag() {
    for (u32 i = 1; i < NP3_MIXMAN_BUSES; i++) {
        if (m_buses[i] & 0x4000)
            return TRUE;
    }
    return FALSE;
}

// ==== CNP3MixMan (2/3) ==========================================================================

// PON_TEST: conv=thiscall args={0|5|9|0x5F|0x60},ptr ret=int poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F000412:{0|1} poke=0x4F00057A:{0|1|7} poke=0x4F00069A:{1|3} poke=0x4F00230C:{0|-1}
// PON_TEST: poke=0x4F002310:{5|-1} poke=0x4F002318:{9|5}
PON_FUNC(0x000D2B7D) BOOL CNP3MixMan::getIsProgramActive(u32 program, BOOL* out) {
    if (!m_isSetup)
        return FALSE;
    if (program >= NP3_MIXMAN_PROGRAMS) {
        RimTrace("CNP3MixMan::getIsProgramActive():  Program ID %u is out of bounds!\n", program);
        return FALSE;
    }
    *out = (u32)m_levelProgram[programs()[program].m_level] == program;
    return TRUE;
}

// Fades every bus to the active program's mix: with no program to unity; a bus
// the program keeps (flag 0x8000) takes the mix of the highest lower level
// that does not keep it (unity when none); with `keepAbove` only kept buses
// change. The time is the fade in frames (hypothesis), the mode the slider's.
// PON_TEST: conv=thiscall args={0|30|0x80000001},{0|1} ret=int seeds=256 use=mix
// PON_TEST: poke=0x4F00057C:{0x8000|0x80000000|0x80008000|0} poke=0x4F00069C:{0x8000|0x80000000|0x80008000|0}
// PON_TEST: poke=0x4F000D14:{0|0x8000|0x80008000} poke=0x4F002314:{-1|-1|5}
// PON_TEST: stub=0x000D82B6:f{0.25|0.7} stub=0x000D2ADD:f{0.5|1} stub=0x000D83B0:{1} execute=0x000D2AF3
PON_FUNC(0x000D2BC2) BOOL CNP3MixMan::applyProgram(u32 fade, BOOL keepAbove) {
    s32 active = getActiveProgram();
    if (active == -1) {
        f32 time = np3FadeTime(fade);
        CNP3Slider* slider = busGain();
        for (s32 n = NP3_MIXMAN_BUSES; n != 0; n--, slider++)
            slider->start((f32)slider->getValue(), 1.0f, time, slider->m_mode);
        return TRUE;
    }
    CNP3MixManProgram* program = &programs()[active];
    CNP3Slider* slider = busGain();
    for (u32 bus = 0; bus < NP3_MIXMAN_BUSES; bus++, slider++) {
        if (!(program->m_buses[bus] & 0x8000)) {
            if (keepAbove)
                continue;
            f32 time = np3FadeTime(fade);
            f32 to = (f32)program->getBusGain(bus);
            slider->start((f32)slider->getValue(), to, time, slider->m_mode);
            continue;
        }
        s32 level;
        for (level = m_topLevel - 1; level >= 0; level--) {
            s32 lower = m_levelProgram[level];
            if (lower != -1 && !(programs()[lower].m_buses[bus] & 0x8000))
                break;
        }
        if (level >= 0) {
            f32 time = np3FadeTime(fade);
            f32 to = (f32)programs()[m_levelProgram[level]].getBusGain(bus);
            slider->start((f32)slider->getValue(), to, time, slider->m_mode);
        } else {
            f32 time = np3FadeTime(fade);
            slider->start((f32)slider->getValue(), 1.0f, time, slider->m_mode);
        }
    }
    return TRUE;
}

// Each group's gain: the master bus's gain, times its own bus's (unless 0);
// the active program mutes (x 1e-4) buses flagged 0x2000, buses not flagged
// 0x4000 when it has music buses, and everything when its master is flagged.
// (getHasMusicFlag keeps ECX in the original's caller: it runs for real.)
// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x4F000108:{0|1|1|1} poke=0x4F000110:{0|1|5}
// PON_TEST: poke=0x4F000114:{0|31} poke=0x4F00232C:{-1|0} poke=0x4F00230C:2 poke=0x4F0004A4:{0|0x2000|0x4000}
// PON_TEST: poke=0x4F0004A6:{0|0x2000|0x4000} poke=0x4F0004AE:{0|0x4000|0x2000} poke=0x4F0004E2:{0|0x2000|0x4000}
// PON_TEST: stub=0x000D82B6:f{0.25|0.7|1} execute=0x000D2B62,0x000D2AF3
PON_FUNC(0x000D2D39) BOOL CNP3MixMan::figureGroupMixingGains() {
    if (!m_dataLoaded) {
        RimTrace("CNP3MixMan::figureGroupMixingGains():  No data loaded!\n");
        return FALSE;
    }
    f32 master = (f32)busGain()[0].getValue();
    for (u32 group = 0; group < NP3_MIXMAN_PROGRAMS; group++) {
        u32 bus = m_groupBus[group];
        f32 gain = master;
        if (bus != 0)
            gain = (f32)(busGain()[bus].getValue() * (x87)master);
        s32 active = getActiveProgram();
        if (active != -1) {
            CNP3MixManProgram* program = &programs()[active];
            u16 flags = program->m_buses[bus];
            if ((flags & 0x2000) || (program->getHasMusicFlag() == TRUE && !(flags & 0x4000)))
                gain = gain * NP3_MIN_GAIN;
            if (program->m_buses[0] & 0x2000)
                gain = gain * NP3_MIN_GAIN;
        }
        m_groupGain[group] = gain;
    }
    return TRUE;
}

// ==== CSingleton<CNP3MixMan> ======================================================================

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000D2E1C) CSingleton<CNP3MixMan>::CSingleton() {}

// 0x000D2E2E: inline, so that ~CNP3MixMan inlines it as MSVC did; its
// out-of-line copy is a generated function.
template <> inline __attribute__((used)) CSingleton<CNP3MixMan>::~CSingleton() {
    ;
}

void __thiscall CSingleton_NP3MixMan_Dtor_000D2E2E(void* self);
PON_REF(0x000D2E2E, &CSingleton_NP3MixMan_Dtor_000D2E2E);

// Slot 0 of the CSingleton<CNP3MixMan> vftable (compiler-generated).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
template <> PON_FUNC(0x000D2E39) void* CSingleton<CNP3MixMan>::scalarDeletingDestructor(u32 flags) {
    CSingleton_NP3MixMan_Dtor_000D2E2E(this);
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}

// ==== CNP3MixManProgram / CNP3MixMan (3/3) =========================================================

// The attenuation of a bus in hundredths of a dB (clamped to [-8000, 0]); its
// flag bits stay.
// PON_TEST: conv=thiscall args={0|5|31},{0|-1|-8000|-8001|1|0x80000000} ret=int seeds=128
// PON_TEST: poke=0x4F000108:{0|0xFFFF|0xE123} poke=0x4F000112:{0|0xFFFF} poke=0x4F000146:{0x2000|0x1FFF}
PON_FUNC(0x000D2E55) BOOL CNP3MixManProgram::setAttenuation(u32 bus, s32 value) {
    s32 v = -8000;
    if (value >= -8000) {
        v = value;
        if (value > 0)
            v = 0;
    }
    m_buses[bus] = (u16)((m_buses[bus] & 0xE000) | (u32)(-v));
    return TRUE;
}

// No level, no fades, every bus at 0 dB without flags.
// PON_TEST: conv=thiscall ret=int execute=0x000D2E55 poke=0x4F000104:{0|0x12345678|0xFFFFFFFF}
PON_FUNC(0x000D2EA7) BOOL CNP3MixManProgram::reset() {
    m_level = 0xFFFF;
    m_fadeIn = 0;
    m_fadeOut = 0;
    for (u32 bus = 0; bus < NP3_MIXMAN_BUSES; bus++) {
        setAttenuation(bus, 0);
        m_buses[bus] &= 0x1FFF;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=float ret=int poke=0x4F000104:{0|1|1} stub=0x000D826C:{1} stub=0x000D2D39:{0|1}
PON_FUNC(0x000D2EFC) BOOL CNP3MixMan::update(f32 dt) {
    if (!m_isSetup)
        return FALSE;
    CNP3Slider* slider = busGain();
    for (s32 n = NP3_MIXMAN_BUSES; n != 0; n--, slider++)
        slider->update(dt);
    figureGroupMixingGains();
    return TRUE;
}

// Makes a program its level's; a new top level fades every bus, a lower one
// only the kept buses. The fade defaults to the top program's fade-in.
// PON_TEST: conv=thiscall args={0|5|9|0x60},{-1|0|7},int ret=int seeds=256 use=mix
// PON_TEST: poke=0x4F000411:7 poke=0x4F000579:9 poke=0x4F000699:11 poke=0x4F000D11:13
// PON_TEST: poke=0x4F000412:{1|3|0} poke=0x4F00057A:{1|3|0} poke=0x4F00069A:{1|3} stub=0x000D2BC2:{1}
PON_FUNC(0x000D2F39) BOOL CNP3MixMan::startProgram(u32 program, s32 fade, BOOL a3) {
    BOOL raised = FALSE;
    if (!m_isSetup)
        return FALSE;
    if (program >= NP3_MIXMAN_PROGRAMS) {
        RimTrace("CNP3MixMan::startProgram():  Program ID %u is out of bounds!\n", program);
        return FALSE;
    }
    s32 level = programs()[program].m_level;
    if (level >= m_topLevel) {
        m_topLevel = level;
        raised = TRUE;
    }
    m_levelProgram[level] = program;
    if (fade == -1)
        fade = programs()[m_levelProgram[m_topLevel]].m_fadeIn;
    applyProgram(fade, raised != TRUE);
    return TRUE;
}

// Ends a program (when it still is its level's): the top program hands over
// to the next lower active level (started with this program's fade-out), or
// every bus fades back; a lower program refades the kept buses.
// PON_TEST: conv=thiscall args={0|5|9|0x60},{-1|0|7},int ret=int seeds=256 use=mix
// PON_TEST: poke=0x4F000410:6 poke=0x4F000578:8 poke=0x4F000698:10 poke=0x4F002314:{-1|-1|7}
// PON_TEST: poke=0x4F000412:{1|3|0} poke=0x4F00057A:{1|3|0} poke=0x4F00069A:{1|3} stub=0x000D2BC2:{1}
// PON_TEST: stub=0x000D2F39:{1}
PON_FUNC(0x000D2FB5) BOOL CNP3MixMan::stopProgram(u32 program, s32 fade, BOOL a3) {
    if (!m_isSetup)
        return FALSE;
    if (program >= NP3_MIXMAN_PROGRAMS) {
        RimTrace("CNP3MixMan::startProgram():  Program ID %u is out of bounds!\n", program);
        return FALSE;
    }
    CNP3MixManProgram* p = &programs()[program];
    s32* slot = &m_levelProgram[p->m_level];
    if ((u32)*slot != program)
        return TRUE;
    BOOL wasTop = (u32)m_levelProgram[m_topLevel] == program;
    if (wasTop == TRUE) {
        s32 level;
        for (level = m_topLevel - 1; level >= 0; level--) {
            if (m_levelProgram[level] != -1)
                break;
        }
        if (level >= 0) {
            s32 lower = m_levelProgram[level];
            m_topLevel = level;
            startProgram(lower, p->m_fadeOut, a3);
        } else {
            m_topLevel = -1;
            applyProgram(fade == -1 ? p->m_fadeOut : fade, FALSE);
        }
    }
    *slot = -1;
    if (wasTop == FALSE)
        applyProgram(fade == -1 ? p->m_fadeOut : fade, TRUE);
    return TRUE;
}

// Stops a level's program (every level for -1: then with the third argument
// as the fade, an original slip).
// PON_TEST: conv=thiscall args={-1|0|3|7},{0|5},{0|9} ret=int poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F002318:{-1|9} poke=0x4F00230C:{-1|4} poke=0x4F002328:{-1|3} stub=0x000D2FB5:{0|1}
PON_FUNC(0x000D3097) BOOL CNP3MixMan::stopLevel(s32 level, s32 fade, BOOL a3) {
    if (!m_isSetup)
        return FALSE;
    if (level == -1) {
        for (u32 i = 0; i <= 7; i++)
            stopLevel(i, a3, FALSE);
        return TRUE;
    }
    s32 program = m_levelProgram[level];
    if (program == -1)
        return TRUE;
    return stopProgram(program, fade, a3);
}

// PON_TEST: conv=thiscall args=int ret=int poke=0x4F000104:{0|1|1} stub=0x000D3097:{1} stub=0x000D2EA7:{1}
PON_FUNC(0x000D30EF) BOOL CNP3MixMan::unloadData(s32 fade) {
    if (!m_isSetup)
        return FALSE;
    stopLevel(-1, fade, FALSE);
    for (s32 i = 0; i < NP3_MIXMAN_PROGRAMS; i++)
        m_groupBus[i] = 0;
    CNP3MixManProgram* program = programs();
    for (s32 n = NP3_MIXMAN_PROGRAMS; n != 0; n--, program++)
        program->reset();
    m_dataLoaded = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=ptr stub=0x000D2EA7:{1}
PON_FUNC(0x000D3139) CNP3MixManProgram::CNP3MixManProgram() {
    reset();
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000D314B) CNP3MixMan::CNP3MixMan() {
    eh_vector_constructor_iterator_001F93BA(m_programData, 0x48, NP3_MIXMAN_PROGRAMS, (void*)&CNP3MixManProgram_Ctor_000D3139,
                                            (void*)&CNP3MixManProgram_Dtor_000D2B09);
    eh_vector_constructor_iterator_001F93BA(m_busGainData, 0x20, NP3_MIXMAN_BUSES, (void*)&CNP3Slider_Ctor_000D821D,
                                            (void*)&CNP3Slider_Dtor_000D8319);
    m_isSetup = 0;
    m_dataLoaded = 0;
    for (s32 i = 0; i < NP3_MIXMAN_PROGRAMS; i++) {
        m_groupBus[i] = 0;
        m_groupGain[i] = 1.0f;
    }
    for (s32 i = 0; i < NP3_MIXMAN_LEVELS; i++)
        m_levelProgram[i] = -1;
    m_topLevel = -1;
}

// PON_TEST: conv=thiscall ret=int stub=0x000D8253:{1} stub=0x000D30EF:{1}
PON_FUNC(0x000D31F0) BOOL CNP3MixMan::shutdown() {
    CNP3Slider* slider = busGain();
    for (s32 n = NP3_MIXMAN_BUSES; n != 0; n--, slider++)
        slider->shutdown();
    unloadData(0);
    for (s32 i = 0; i < NP3_MIXMAN_LEVELS; i++)
        m_levelProgram[i] = -1;
    m_topLevel = -1;
    for (s32 i = 0; i < NP3_MIXMAN_PROGRAMS; i++)
        m_groupGain[i] = 1.0f;
    m_isSetup = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void stub=0x000D31F0:{1}
PON_FUNC(0x000D3243) CNP3MixMan::~CNP3MixMan() {
    shutdown();
    eh_vector_destructor_iterator_001F92F8(m_busGainData, 0x20, NP3_MIXMAN_BUSES, (void*)&CNP3Slider_Dtor_000D8319);
    eh_vector_destructor_iterator_001F92F8(m_programData, 0x48, NP3_MIXMAN_PROGRAMS, (void*)&CNP3MixManProgram_Dtor_000D2B09);
}

// Reads "common\Sound\MixManData": each group's bus, then the programs'
// records (0x64 bytes apart). A record that cannot be set is reported and the
// rest skipped; the data counts as loaded either way (a failed read too
// reports, without loading).
// PON_TEST: conv=thiscall args=int ret=int seeds=128 poke=0x4F000104:{0|1|1|1} stub=0x000D30EF:{1}
// PON_TEST: stub=0x000C7D32:{0} out=0x000C7D32:0:0x40300000 poke=0x002EA6D8:0x40800100 poke=0x002EB708:0x40900100
// PON_TEST: stub=0x000C9D63:{0x40720000} stub=0x000F5044:{0|1|1}
// (Each program fails once in 96: a third of the runs populate all 96.)
// PON_TEST: stub=0x000D2B3B:{1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|0}
PON_FUNC(0x000D32B6) BOOL CNP3MixMan::loadData(s32 fade) {
    u8* data = NULL;
    u32 offset = 0;
    BOOL result = FALSE;
    if (!m_isSetup)
        return FALSE;
    unloadData(fade);
    NP3New(data, 0x2700);
    memset(data, 0, 0x2700);
    CSingleton<CNP3>::create();
    CSingleton<CDiskManFront>::create();
    CDiskManFront* diskMan = CSingleton<CDiskManFront>::s_instance;
    if (diskMan->requestRead(15, CSingleton<CNP3>::s_instance->figureFilename("common\\Sound\\MixManData", "BIN", 0,
                                                                              NP3_LANGUAGE_GLOBAL),
                             0, 0, data, 0x2700, 1, NULL, NULL, 0, NULL, TRUE, 0)) {
        for (s32 i = 0; i < NP3_MIXMAN_PROGRAMS; i++) {
            m_groupBus[i] = *(u32*)(data + offset);
            offset += 4;
        }
        const u8* record = data + offset;
        CNP3MixManProgram* program = programs();
        for (u32 p = 0; p < NP3_MIXMAN_PROGRAMS; p++, record += 0x64, program++) {
            if (!program->set((const u32*)record)) {
                RimTrace("CNP3MixMan::loadData():  Failed to populate Program!\n");
                break;
            }
        }
        m_dataLoaded = TRUE;
        result = TRUE;
    } else {
        RimTrace("CNP3MixMan::loadData():  Failed to load Programs!\n");
    }
    NP3Delete(data, TRUE);
    return result;
}

// Sets the 32 bus sliders up (at unity), clears the levels and loads the data.
// (Each slider set-up fails once in 32: a third of the runs set all 32 up.)
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0|1} stub=0x000D31F0:{1} stub=0x000D32B6:{1}
// PON_TEST: stub=0x000D8339:{1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|0}
PON_FUNC(0x000D33C4) BOOL CNP3MixMan::setup() {
    BOOL result = FALSE;
    if (m_isSetup == TRUE)
        return TRUE;
    CNP3Slider* slider = busGain();
    for (u32 bus = 0; bus < NP3_MIXMAN_BUSES; bus++, slider++) {
        if (!slider->setup(1.0f, 2)) {
            RimTrace("CNP3MixMan::setup():  Failed to setup slider for bus mix %u!\n", bus);
            shutdown();
            return result;
        }
    }
    for (s32 i = 0; i < NP3_MIXMAN_LEVELS; i++)
        m_levelProgram[i] = -1;
    for (s32 i = 0; i < NP3_MIXMAN_PROGRAMS; i++)
        m_groupGain[i] = 1.0f;
    m_topLevel = -1;
    m_isSetup = TRUE;
    result = TRUE;
    loadData(0);
    return result;
}
