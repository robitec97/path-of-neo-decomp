// NP3DirectSound.h - the XDK DirectSound functions (statically linked library,
// external) the audio manager's back end calls, bound to their addresses.
// Names as XbSymbolDatabase reports them (config/names.tsv); signatures from
// the XDK's dsound.h, argument counts matching each body's `ret N` (stdcall).
// The buffer / DirectSound objects are opaque here.
#pragma once
#include <pon/pon.h>

struct IDirectSound;
struct IDirectSoundBuffer;

typedef long HRESULT;

// DSMIXBINS / DSMIXBINVOLUMEPAIR (dsound.h).
struct NP3MixBinVolumePair {
    u32 dwMixBin;
    s32 lVolume;
};
struct NP3MixBins {
    u32 dwMixBinCount;
    NP3MixBinVolumePair* lpMixBinVolumePairs;
};

// DSBUFFERDESC (dsound.h).
struct NP3BufferDesc {
    u32 dwSize;
    u32 dwFlags;
    u32 dwBufferBytes;
    void* lpwfxFormat;
    NP3MixBins* lpMixBins;
    u32 dwInputMixBin;
};

extern "C" {
HRESULT __stdcall IDirectSoundBuffer_Lock(IDirectSoundBuffer* buffer, u32 offset, u32 bytes, void** ptr1,
                                          u32* bytes1, void** ptr2, u32* bytes2, u32 flags);   // 0x00258944
HRESULT __stdcall IDirectSoundBuffer_Unlock(IDirectSoundBuffer* buffer, void* ptr1, u32 bytes1, void* ptr2,
                                            u32 bytes2);                                       // 0x00257AE1
HRESULT __stdcall IDirectSoundBuffer_SetCurrentPosition(IDirectSoundBuffer* buffer, u32 position);   // 0x00258928
HRESULT __stdcall IDirectSoundBuffer_SetMixBinVolumes_8(IDirectSoundBuffer* buffer,
                                                        const NP3MixBins* mixBins);            // 0x00258870
HRESULT __stdcall IDirectSoundBuffer_SetMixBins(IDirectSoundBuffer* buffer, const NP3MixBins* mixBins);   // 0x00259006
u32 __stdcall IDirectSoundBuffer_Release(IDirectSoundBuffer* buffer);                          // 0x00257AE6
HRESULT __stdcall IDirectSoundBuffer_SetHeadroom(IDirectSoundBuffer* buffer, u32 headroom);    // 0x00258854
HRESULT __stdcall IDirectSoundBuffer_SetVolume(IDirectSoundBuffer* buffer, s32 volume);        // 0x00258838
HRESULT __stdcall IDirectSoundBuffer_SetFrequency(IDirectSoundBuffer* buffer, u32 frequency);  // 0x00258FEA
HRESULT __stdcall IDirectSoundBuffer_SetPosition(IDirectSoundBuffer* buffer, f32 x, f32 y, f32 z,
                                                 u32 apply);                                   // 0x0025906A
HRESULT __stdcall IDirectSoundBuffer_SetVelocity(IDirectSoundBuffer* buffer, f32 x, f32 y, f32 z,
                                                 u32 apply);                                   // 0x0025909F
HRESULT __stdcall IDirectSoundBuffer_SetMaxDistance(IDirectSoundBuffer* buffer, f32 distance, u32 apply);   // 0x00259022
HRESULT __stdcall IDirectSoundBuffer_SetMinDistance(IDirectSoundBuffer* buffer, f32 distance, u32 apply);   // 0x00259046
HRESULT __stdcall IDirectSoundBuffer_Play(IDirectSoundBuffer* buffer, u32 reserved1, u32 reserved2,
                                          u32 flags);                                          // 0x0025888C
HRESULT __stdcall IDirectSoundBuffer_StopEx(IDirectSoundBuffer* buffer, u64 timeStamp, u32 flags);   // 0x002588C8
HRESULT __stdcall IDirectSoundBuffer_GetStatus(IDirectSoundBuffer* buffer, u32* status);       // 0x002588EC
HRESULT __stdcall IDirectSoundBuffer_GetCurrentPosition(IDirectSoundBuffer* buffer, u32* play,
                                                        u32* write);                           // 0x00258908
HRESULT __stdcall IDirectSoundBuffer_SetFormat(IDirectSoundBuffer* buffer, const void* format);   // 0x0025967C
HRESULT __stdcall IDirectSoundBuffer_SetBufferData(IDirectSoundBuffer* buffer, void* data, u32 bytes);   // 0x00259698

HRESULT __stdcall IDirectSound_CommitDeferredSettings(IDirectSound* ds);                       // 0x00259A8B
HRESULT __stdcall IDirectSound_CreateSoundBuffer(IDirectSound* ds, const NP3BufferDesc* desc,
                                                 IDirectSoundBuffer** buffer, void* outer);    // 0x00259E7F
HRESULT __stdcall IDirectSound_SetDistanceFactor(IDirectSound* ds, f32 factor, u32 apply);     // 0x00259EA3
HRESULT __stdcall IDirectSound_SetDopplerFactor(IDirectSound* ds, f32 factor, u32 apply);      // 0x00259EC7
HRESULT __stdcall IDirectSound_SetRolloffFactor(IDirectSound* ds, f32 factor, u32 apply);      // 0x00259F6A
HRESULT __stdcall IDirectSound_SetPosition(IDirectSound* ds, f32 x, f32 y, f32 z, u32 apply);  // 0x00259F35
HRESULT __stdcall IDirectSound_SetOrientation(IDirectSound* ds, f32 xFront, f32 yFront, f32 zFront, f32 xTop,
                                              f32 yTop, f32 zTop, u32 apply);                  // 0x00259EEB
HRESULT __stdcall IDirectSound_SetI3DL2Listener(IDirectSound* ds, const void* listener, u32 apply);   // 0x00259F8E
HRESULT __stdcall IDirectSound_EnableHeadphones(IDirectSound* ds, BOOL enable);                // 0x002587FC
HRESULT __stdcall IDirectSound_SetMixBinHeadroom(IDirectSound* ds, u32 mixBin, u32 headroom);  // 0x00258818
}  // extern "C"

PON_REF(0x00258944, &IDirectSoundBuffer_Lock);
PON_REF(0x00257AE1, &IDirectSoundBuffer_Unlock);
PON_REF(0x00258928, &IDirectSoundBuffer_SetCurrentPosition);
PON_REF(0x00258870, &IDirectSoundBuffer_SetMixBinVolumes_8);
PON_REF(0x00259006, &IDirectSoundBuffer_SetMixBins);
PON_REF(0x00257AE6, &IDirectSoundBuffer_Release);
PON_REF(0x00258854, &IDirectSoundBuffer_SetHeadroom);
PON_REF(0x00258838, &IDirectSoundBuffer_SetVolume);
PON_REF(0x00258FEA, &IDirectSoundBuffer_SetFrequency);
PON_REF(0x0025906A, &IDirectSoundBuffer_SetPosition);
PON_REF(0x0025909F, &IDirectSoundBuffer_SetVelocity);
PON_REF(0x00259022, &IDirectSoundBuffer_SetMaxDistance);
PON_REF(0x00259046, &IDirectSoundBuffer_SetMinDistance);
PON_REF(0x0025888C, &IDirectSoundBuffer_Play);
PON_REF(0x002588C8, &IDirectSoundBuffer_StopEx);
PON_REF(0x002588EC, &IDirectSoundBuffer_GetStatus);
PON_REF(0x00258908, &IDirectSoundBuffer_GetCurrentPosition);
PON_REF(0x0025967C, &IDirectSoundBuffer_SetFormat);
PON_REF(0x00259698, &IDirectSoundBuffer_SetBufferData);
PON_REF(0x00259A8B, &IDirectSound_CommitDeferredSettings);
PON_REF(0x00259E7F, &IDirectSound_CreateSoundBuffer);
PON_REF(0x00259EA3, &IDirectSound_SetDistanceFactor);
PON_REF(0x00259EC7, &IDirectSound_SetDopplerFactor);
PON_REF(0x00259F6A, &IDirectSound_SetRolloffFactor);
PON_REF(0x00259F35, &IDirectSound_SetPosition);
PON_REF(0x00259EEB, &IDirectSound_SetOrientation);
PON_REF(0x00259F8E, &IDirectSound_SetI3DL2Listener);
PON_REF(0x002587FC, &IDirectSound_EnableHeadphones);
PON_REF(0x00258818, &IDirectSound_SetMixBinHeadroom);
