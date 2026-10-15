// AudioManUtility.cpp - the audio manager's conversion helpers and plain
// arrays, 0x000E380C-0x000E3B23: pitch ratio <-> semitones and gain scalar <->
// decibels (with lookup tables CNP3::setup builds), the 2D voice type for a
// channel count, the AC-3 check, NP3New / NP3Delete of plain arrays.
//
// No class: all functions are free (cdecl). Its .rdata after CAudioManMatrix's
// vftable holds this code's float constants (0x00297838-0x00297840) and its
// one message "Get2DVoiceTypeForChannelCount():" (0x00297844), the only name
// with evidence; the others are descriptive (the NP3_* ones as NP3.cpp and
// NP3MixMan.cpp already named them). Whether this code shares a file with
// CAudioManMatrix is unknown; file name descriptive.
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Chain.h"
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Heap.h"
#include "unknown/RimTrace.h"

// ---- other translation units / libraries -------------------------------------------------
x87 PowF_0004CA2D(f32 x, f32 y);             // math.h float pow (SXCamera.cpp): CRT pow's ST0
PON_REF(0x0004CA2D, &PowF_0004CA2D);
x87 CRT_Log_001FB1E0(double x);               // CRT log (fldln2, fyl2x): the result in ST0
PON_REF(0x001FB1E0, &CRT_Log_001FB1E0);
x87 CRT_Log10_001FB2BC(double x);             // CRT log10 (fldlg2, fyl2x)
PON_REF(0x001FB2BC, &CRT_Log10_001FB2BC);
extern "C" DWORD __stdcall XGetAudioFlags();   // XAPI 0x0017C7FB (ExQueryNonVolatileSetting 9)
PON_REF(0x0017C7FB, &XGetAudioFlags);
PON_REF(0x000EF5A1, &NP3_HeapNew);
PON_REF(0x000EF1A1, &NP3_HeapDelete);

// ---- this file's globals ------------------------------------------------------------------
// The lookup tables (NULL until set up): 2^(i/120) for i = -2400..2400 in
// steps of 10 (pitch ratio of i/10 semitones), and 10^(i/200) for i =
// -8000..0 in steps of 10 (gain scalar of i/10 dB).
PON_DATA(0x0030ACD4) f32* g_np3SemitoneTable_0030ACD4;
PON_DATA(0x0030ACD8) f32* g_np3DecibelTable_0030ACD8;

x87 NP3_ScalarToSemitones_000E380C(f32 ratio);
x87 NP3_SemitonesToScalar_000E3853(f32 semitones);
x87 NP3_ScalarToDb_000E38D6(f32 scalar);
x87 NP3_DbToScalar_000E3917(f32 db);
BOOL Get2DVoiceTypeForChannelCount(u32 channels, s32* type);
BOOL NP3_GetIsSurroundAC3_000E39C8();
BOOL NP3_SetupSemitoneTable_000E3A40();
BOOL NP3_ShutdownTables_000E3AA2();
BOOL NP3_SetupDecibelTable_000E3AB4();
BOOL NP3_ShutdownTables_000E3B12();

// A pitch ratio in semitones, clamped to +-24 (ratios 4 and 0.25); the
// product stays on the x87 stack.
// PON_TEST: args={0x3F800000|0x40000000|0x3F000000|0x40800000|0x40900000|0x3E800000|0x3E4CCCCD|0x3FC00000|0x3F7FFFFF} ret=double stub=0x001FB1E0:f{0|0.693147180559945|-0.25|1.5}
PON_FUNC(0x000E380C) x87 NP3_ScalarToSemitones_000E380C(f32 ratio) {
    if (ratio > 4.0f)
        return 24.0f;
    if (0.25f > ratio)
        return -24.0f;
    return CRT_Log_001FB1E0(ratio) * (x87)1.44269502f * (x87)12.0f;
}

// Semitones as a pitch ratio, clamped to +-24: from the table when it exists
// (rounded to the nearest tenth, halves away from zero), else 2^(s/12).
// PON_TEST: args={0x00000000|0x3F800000|0xBF800000|0x41400000|0x41C00000|0x41C80000|0xC1C00000|0xC1F00000|0x3D4CCCCD|0xBD4CCCCD|0x3D23D70A|0xBE189375|0x41BFAE14|0x80000000} ret=double
// PON_TEST: poke=0x0030ACD4:{0|0x40800100} stub=0x0004CA2D:f{1|2|0.5|1.059463094359295}
PON_FUNC(0x000E3853) x87 NP3_SemitonesToScalar_000E3853(f32 semitones) {
    if (semitones > 24.0f)
        return 4.0f;
    if (-24.0f > semitones)
        return 0.25f;
    if (g_np3SemitoneTable_0030ACD4) {
        f32 t = semitones * 10.0f;
        s32 i = semitones > 0.0f ? (s32)(t + 0.5f) : (s32)(t - 0.5f);
        return g_np3SemitoneTable_0030ACD4[i + 240];
    }
    return PowF_0004CA2D(2.0f, semitones * 0.0833333358f);
}

// A gain scalar in decibels, clamped to 0 (scalar 1) and -80 (1e-4).
// PON_TEST: args={0x3F800000|0x3FC00000|0x3F000000|0x38D1B717|0x3851B717|0x00000000|0x3DCCCCCD|0x3E000000} ret=double stub=0x001FB2BC:f{0|-0.30102999566398|-4|-1}
PON_FUNC(0x000E38D6) x87 NP3_ScalarToDb_000E38D6(f32 scalar) {
    if (scalar > 1.0f)
        return 0.0f;
    if (0.0001f > scalar)
        return -80.0f;
    return CRT_Log10_001FB2BC(scalar) * (x87)20.0f;
}

// Decibels as a gain scalar, clamped to 1 (0 dB) and 1e-4 (-80 dB): from the
// table when it exists (to the nearest tenth below), else 10^(db/20).
// PON_TEST: args={0x00000000|0x3F800000|0xBF800000|0xC0C00000|0xC2A00000|0xC2A20000|0xBD23D70A|0xBD4CCCCD|0xC29FEB85|0x80000000} ret=double
// PON_TEST: poke=0x0030ACD8:{0|0x40800100} stub=0x0004CA2D:f{1|0.5|0.0001|0.501187233627272}
PON_FUNC(0x000E3917) x87 NP3_DbToScalar_000E3917(f32 db) {
    if (db > 0.0f)
        return 1.0f;
    if (-80.0f > db)
        return 0.0001f;
    if (g_np3DecibelTable_0030ACD8) {
        s32 i = (s32)(db * 10.0f - 0.5f);
        return g_np3DecibelTable_0030ACD8[i + 800];
    }
    return PowF_0004CA2D(10.0f, db * 0.05f);
}

// 1, 2 and 6 channels: 2D mono, stereo and surround voices. Any other count
// is reported, and the type stays mono; the result is TRUE either way.
// PON_TEST: args={0|1|2|3|5|6|7|0xFFFFFFFF},ptr ret=int
PON_FUNC(0x000E3987) BOOL Get2DVoiceTypeForChannelCount(u32 channels, s32* type) {
    *type = 1;
    switch (channels) {
    case 1:
        *type = 1;
        break;
    case 2:
        *type = 2;
        break;
    case 6:
        *type = 3;
        break;
    default:
        RimTrace("Get2DVoiceTypeForChannelCount():  Invalid channel count (%u)!\n", channels);
        break;
    }
    return TRUE;
}

// Surround output (XC_AUDIO_FLAGS_SURROUND) with AC-3 enabled (0x10000).
// PON_TEST: ret=int stub=0x0017C7FB:{0|2|0x10000|0x10002|0x10001|0x30002|0x20002|0x50002}
PON_FUNC(0x000E39C8) BOOL NP3_GetIsSurroundAC3_000E39C8() {
    DWORD flags = XGetAudioFlags();
    if ((flags & 0xFFFF) == 2 && (flags & 0x10000))
        return TRUE;
    return FALSE;
}

// `p = new f32[count ? count : 1]` from NoisePilot3's heap; one body for the
// plain 4-byte arrays (the front end uses it too).
// PON_TEST: args=ptr,{0|1|7|0x1E1} ret=void stub=0x000EF5A1:{0|0x40800100}
template <> PON_FUNC(0x000E39E8) void NP3New<f32>(f32*& p, u32 count) {
    u32 bytes = count ? count * 4 : 4;
    p = (f32*)NP3_HeapNew(bytes, 0, 0, 0, 0);
    CHeap::trackAlloc(p, bytes);
}

// Frees a plain array and clears the pointer; one body for every plain array
// (NP3.cpp maps NP3Delete<u8> / <u16> here, the disk manager and the courier
// call it as a block free). `array` is not read.
// PON_TEST: args=ptr,{0|1} ret=void poke=0x40000100:{0|0x40800100}
template <> PON_FUNC(0x000E3A19) void NP3Delete<f32>(f32*& p, BOOL array) {
    if (p) {
        NP3_HeapDelete(p, 0, 0, 0, 0);
        CHeap::trackFree(p);
        p = NULL;
    }
}

// The semitone table, once: 481 ratios computed before the table is
// published (the conversion uses pow while the global is still NULL).
// PON_TEST: ret=int poke=0x0030ACD4:{0|0|0x40900100} out=0x000E39E8:0:{0x40800100}
// PON_TEST: stub=0x000E3853:f{1|0.5|1.059463094359295|4}
PON_FUNC(0x000E3A40) BOOL NP3_SetupSemitoneTable_000E3A40() {
    f32* table = NULL;
    if (!g_np3SemitoneTable_0030ACD4) {
        NP3New<f32>(table, 481);
        f32* p = table;
        for (s32 i = -240; i <= 240; i++)
            *p++ = (f32)NP3_SemitonesToScalar_000E3853((f32)i * 0.1f);
        g_np3SemitoneTable_0030ACD4 = table;
    }
    return TRUE;
}

// PON_TEST: ret=int poke=0x0030ACD4:{0|0x40800100}
PON_FUNC(0x000E3AA2) BOOL NP3_ShutdownTables_000E3AA2() {
    NP3Delete<f32>(g_np3SemitoneTable_0030ACD4, TRUE);
    return TRUE;
}

// The decibel table, once: 801 scalars.
// PON_TEST: ret=int poke=0x0030ACD8:{0|0|0x40900100} out=0x000E39E8:0:{0x40800100}
// PON_TEST: stub=0x000E3917:f{1|0.5|0.0001|0.501187233627272}
PON_FUNC(0x000E3AB4) BOOL NP3_SetupDecibelTable_000E3AB4() {
    f32* table = NULL;
    if (!g_np3DecibelTable_0030ACD8) {
        NP3New<f32>(table, 801);
        f32* p = table;
        for (s32 i = -800; i <= 0; i++)
            *p++ = (f32)NP3_DbToScalar_000E3917((f32)i * 0.1f);
        g_np3DecibelTable_0030ACD8 = table;
    }
    return TRUE;
}

// PON_TEST: ret=int poke=0x0030ACD8:{0|0x40800100}
PON_FUNC(0x000E3B12) BOOL NP3_ShutdownTables_000E3B12() {
    NP3Delete<f32>(g_np3DecibelTable_0030ACD8, TRUE);
    return TRUE;
}
