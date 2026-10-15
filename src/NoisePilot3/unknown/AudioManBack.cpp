// AudioManBack.cpp - CAudioManBack, the audio manager's back end (see
// AudioManBack.h), with the singletons it creates and the CChain instances
// of the back-end classes (AudioManBackChains.h), 0x000D8EB4-0x000DD4B4.
//
// Bounds: the .rdata of this unit starts with the CSingleton<CAudioManBack> /
// CAudioManBack vftables (0x002922A0 / 0x002922A8, right after CReverbMan's),
// then the receivePackets / downloadDSPImage messages, the four CChain
// vftables (0x00292C14-0x00292D10), the updateCourier / update messages and
// the setup messages (to 0x002932D0); CSingleton<CAudioManBankBack>'s vftable
// (0x002934E0) belongs to the next unit. The code runs from
// CSingleton<CAudioManBack>() (0x000D8EB4, after CReverbMan::getInstance) to
// setup (0x000DD2B7-0x000DD4B4); CAudioManBankBack's file starts at
// 0x000DD4B5. The update messages say "CAudioManFront::update()" for the bank
// and performance failures (the original's copy-paste). File name after the
// class (a hypothesis).
//
// The chain members are emitted in address order (generated from one
// description per instance by the scratch helper gen.py, then reviewed).
#include "NoisePilot3/unknown/AudioManBackChains.h"

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/ChainImpl.h"
#include "NoisePilot3/unknown/AudioManBack.h"
#include "NoisePilot3/unknown/AudioManBankBack.h"
#include "NoisePilot3/unknown/AudioManPerformanceBack.h"
#include "NoisePilot3/unknown/DiskManBack.h"
#include "NoisePilot3/unknown/Ticker.h"
#include "unknown/RimTrace.h"

extern "C" void* memset(void* dst, int value, unsigned int size);   // CRT 0x001F9DF0 (transparent)
void operator delete(void* p);                                     // 0x0004697B (SXAlloc.cpp)

// ---- other translation units -------------------------------------------------------------
PON_REF(0x000E6242, &NP3_ClassNew_000E6242);
PON_REF(0x000E449A, &NP3_ClassDelete_000E449A);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);
PON_REF(0x00023ECD, &NP3_NameAllocation_00023ECD);

// DirectSound (XDK library; stdcall, addresses in config/symbols.d/AudioManBack.tsv).
struct IDirectSound;
struct NP3DSEffectImageLoc {   // DSEFFECTIMAGELOC
    u32 dwI3DL2ReverbIndex;
    u32 dwCrosstalkIndex;
};
extern "C" {
u32 __stdcall IDirectSound_Release(IDirectSound* self);                                        // 0x00257ACB
s32 __stdcall DirectSoundCreate(void* guid, IDirectSound** out, void* outer);                   // 0x0025A154
void __stdcall DirectSoundUseFullHRTF(void);                                                     // 0x00257AFC
void __stdcall DirectSoundDoWork(void);                                                          // 0x00258974
s32 __stdcall IDirectSound_DownloadEffectsImage(IDirectSound* self, const void* image, u32 size,
                                                 NP3DSEffectImageLoc* loc, void** desc);         // 0x002587D5
s32 __stdcall IDirectSound_SetI3DL2Listener(IDirectSound* self, const NP3I3DL2Listener* listener,
                                             u32 apply);                                         // 0x00259F8E
}

// The front end (its courier, at +0x10, is the partner of ours).
class CAudioManFront;
PON_REF(0x0030ACA8, &CSingleton<CAudioManFront>::s_instance);

// The bank's and the performance's members this file calls (their files;
// bound here too, so this file links on its own).
PON_REF(0x000DE887, &CAudioManBankBack::setFilenameSource);
PON_REF(0x000DEC6E, &CAudioManBankBack::loadWave);
PON_REF(0x000DD636, &CAudioManBankBack::unloadWave);
PON_REF(0x000DD6CA, &CAudioManBankBack::batchWaveLoadBegin);
PON_REF(0x000DD6F3, &CAudioManBankBack::batchWaveLoadEnd);
PON_REF(0x000DDFC9, &CAudioManBankBack::captureVoice);
PON_REF(0x000DE17B, &CAudioManBankBack::releaseVoice);
PON_REF(0x000DDADB, &CAudioManBankBack::setVoiceGain);
PON_REF(0x000DDB25, &CAudioManBankBack::setVoicePitch);
PON_REF(0x000DDB6F, &CAudioManBankBack::setVoicePan);
PON_REF(0x000DDBB9, &CAudioManBankBack::setVoiceReverbWetness);
PON_REF(0x000DDC03, &CAudioManBankBack::setVoicePosition);
PON_REF(0x000DDC4D, &CAudioManBankBack::setVoiceMinMaxDistance);
PON_REF(0x000DDCA3, &CAudioManBankBack::setVoiceVelocity);
PON_REF(0x000DDCED, &CAudioManBankBack::setVoiceChannelGains);
PON_REF(0x000DF2B3, &CAudioManPerformanceBack::play);
PON_REF(0x000DEDB6, &CAudioManPerformanceBack::stop);
PON_REF(0x000DEE0C, &CAudioManPerformanceBack::release);
PON_REF(0x000DEE4B, &CAudioManPerformanceBack::pause);
PON_REF(0x000DEE95, &CAudioManPerformanceBack::resume);
PON_REF(0x000DF3D4, &CAudioManPerformanceBack::enqueue);
PON_REF(0x000DF456, &CAudioManPerformanceBack::dequeue);
PON_REF(0x000DF741, &CAudioManPerformanceBack::deactivateReverb);
PON_REF(0x000DEEF6, &CAudioManPerformanceBack::setReverbType);
PON_REF(0x000DEF10, &CAudioManPerformanceBack::setReverbWetness);
PON_REF(0x000DF4CD, &CAudioManPerformanceBack::setListenerStance);
PON_REF(0x000DF5B6, &CAudioManPerformanceBack::setIsUsingHeadphones);
PON_REF(0x000DF1E8, &CAudioManPerformanceBack::pauseAll);
PON_REF(0x000DF223, &CAudioManPerformanceBack::resumeAll);
PON_REF(0x000DF6E5, &CAudioManPerformanceBack::update);
PON_REF(0x000DFCE5, &CAudioManPerformanceBack::setup);

// CAudioManPerformanceBack::activateReverb (0x000DEEDF) returns BOOL (0 when
// not set up); called here by address so its return value is tested as the
// original does.
BOOL __thiscall NP3PerformanceBack_ActivateReverb_000DEEDF(CAudioManPerformanceBack* self);
PON_REF(0x000DEEDF, &NP3PerformanceBack_ActivateReverb_000DEEDF);

// The listener stance's defaults (.data CAudioManVector globals, their vptrs
// set by dynamic initializers): (0, 0, 0), (0, 1, 0), (0, 0, 1). Names descriptive.
extern CAudioManVector g_np3Origin_002D551C;
PON_REF(0x002D551C, &g_np3Origin_002D551C);
extern CAudioManVector g_np3UnitY_002D552C;
PON_REF(0x002D552C, &g_np3UnitY_002D552C);
extern CAudioManVector g_np3UnitZ_002D553C;
PON_REF(0x002D553C, &g_np3UnitZ_002D553C);

// Constructors and destructors the array forms pass to the runtime iterators,
// by address; the singletons' destructors are also called through these
// aliases by the written-out vector deleting destructors.
extern "C" void CChainLink_WaveBack_Ctor_000DA9E4();
PON_REF(0x000DA9E4, &CChainLink_WaveBack_Ctor_000DA9E4);
extern "C" void CChainLink_WaveBack_Dtor_000D8FD5();
PON_REF(0x000D8FD5, &CChainLink_WaveBack_Dtor_000D8FD5);
extern "C" void CChain_WaveBack_Ctor_000DC9A6();
PON_REF(0x000DC9A6, &CChain_WaveBack_Ctor_000DC9A6);
extern "C" void CChain_WaveBack_Dtor_000DA2CE();
PON_REF(0x000DA2CE, &CChain_WaveBack_Dtor_000DA2CE);
extern "C" void CChainLink_VoiceBack_Ctor_000DB12C();
PON_REF(0x000DB12C, &CChainLink_VoiceBack_Ctor_000DB12C);
extern "C" void CChainLink_VoiceBack_Dtor_000D8FDD();
PON_REF(0x000D8FDD, &CChainLink_VoiceBack_Dtor_000D8FDD);
extern "C" void CChain_VoiceBack_Ctor_000DCC8E();
PON_REF(0x000DCC8E, &CChain_VoiceBack_Ctor_000DCC8E);
extern "C" void CChain_VoiceBack_Dtor_000DA9FE();
PON_REF(0x000DA9FE, &CChain_VoiceBack_Dtor_000DA9FE);
extern "C" void CChainLink_PlayStateBack_Ctor_000DB85C();
PON_REF(0x000DB85C, &CChainLink_PlayStateBack_Ctor_000DB85C);
extern "C" void CChainLink_PlayStateBack_Dtor_000D9093();
PON_REF(0x000D9093, &CChainLink_PlayStateBack_Dtor_000D9093);
extern "C" void CChain_PlayStateBack_Ctor_000DCF8B();
PON_REF(0x000DCF8B, &CChain_PlayStateBack_Ctor_000DCF8B);
extern "C" void CChain_PlayStateBack_Dtor_000DB146();
PON_REF(0x000DB146, &CChain_PlayStateBack_Dtor_000DB146);
extern "C" void CChainLink_DiskManRequestBack_Ctor_000DBF8C();
PON_REF(0x000DBF8C, &CChainLink_DiskManRequestBack_Ctor_000DBF8C);
extern "C" void CChainLink_DiskManRequestBack_Dtor_000D9149();
PON_REF(0x000D9149, &CChainLink_DiskManRequestBack_Dtor_000D9149);
extern "C" void CChain_DiskManRequestBack_Ctor_000DD288();
PON_REF(0x000DD288, &CChain_DiskManRequestBack_Ctor_000DD288);
extern "C" void CChain_DiskManRequestBack_Dtor_000DB876();
PON_REF(0x000DB876, &CChain_DiskManRequestBack_Dtor_000DB876);
extern "C" void CAudioManBankBack_Ctor_000DE914();
PON_REF(0x000DE914, &CAudioManBankBack_Ctor_000DE914);
void __thiscall CAudioManBankBack_Dtor_000DE9A6(CAudioManBankBack* self);
PON_REF(0x000DE9A6, &CAudioManBankBack_Dtor_000DE9A6);
extern "C" void CAudioManPerformanceBack_Ctor_000DF7B7();
PON_REF(0x000DF7B7, &CAudioManPerformanceBack_Ctor_000DF7B7);
void __thiscall CAudioManPerformanceBack_Dtor_000DFC6E(CAudioManPerformanceBack* self);
PON_REF(0x000DFC6E, &CAudioManPerformanceBack_Dtor_000DFC6E);
extern "C" void CDiskManBack_Ctor_000F23D6();
PON_REF(0x000F23D6, &CDiskManBack_Ctor_000F23D6);
void __thiscall CDiskManBack_Dtor_000F2483(CDiskManBack* self);
PON_REF(0x000F2483, &CDiskManBack_Dtor_000F2483);
void __thiscall CSingleton_AudioManBack_Dtor_000D8EC6(void* self);
PON_REF(0x000D8EC6, &CSingleton_AudioManBack_Dtor_000D8EC6);

// ---- test fixtures -------------------------------------------------------------------------
// `this` is 0x4F000100. "chainXX": a chain of that instance that is its own root,
// with four links at 0x4E000000 listed 0 -> 1 -> 2 -> 3 and a free link 4 (link 5
// follows it) ("linksXX"; the payload's vptr is the element class's vftable);
// "otherXX": a second chain at 0x4F800100 (links at 0x4E800000). "instance":
// CHeap::s_heap is the heap at `this` (execute "getinst" to get it back).
// PON_FIXTURE instance: poke=0x0030ACF4:{0|0x4F000100|0x4F000100|0x4F000100}
// PON_FIXTURE getinst: execute=0x000EED20,0x000EE4AE
// PON_FIXTURE chainW: poke=0x4F000100:0x00292C14 poke=0x4F000104:{0|1|1|1|1} poke=0x4F000108:4 poke=0x4F00010C:{0|4|4|1}
// PON_FIXTURE chainW: poke=0x4F000110:{0x4E000000|0x4E000000|0x4E000034|0} poke=0x4F000114:{0x4E00009C|0x4E00009C|0x4E000000|0} poke=0x4F000118:{0|0x4E0000D0}
// PON_FIXTURE chainW: poke=0x4F00011C:{0|2} poke=0x4F000120:0 poke=0x4F000124:0x4F000100 poke=0x4F000128:0x4E000000 poke=0x4F00012C:0 poke=0x4F000130:0 use=linksW
// PON_FIXTURE linksW: poke=0x4E000000:0 poke=0x4E000004:0x4E000034 poke=0x4E000008:0 poke=0x4E00000C:0x00297450
// PON_FIXTURE linksW: poke=0x4E000034:1 poke=0x4E000038:0x4E000068 poke=0x4E00003C:0x4E000000 poke=0x4E000040:0x00297450
// PON_FIXTURE linksW: poke=0x4E000068:2 poke=0x4E00006C:0x4E00009C poke=0x4E000070:0x4E000034 poke=0x4E000074:0x00297450
// PON_FIXTURE linksW: poke=0x4E00009C:3 poke=0x4E0000A0:0 poke=0x4E0000A4:0x4E000068 poke=0x4E0000A8:0x00297450
// PON_FIXTURE linksW: poke=0x4E0000D0:4 poke=0x4E0000D4:{0|0x4E000104} poke=0x4E0000D8:0 poke=0x4E0000DC:0x00297450
// PON_FIXTURE otherW: poke=0x4F800100:0x00292C14 poke=0x4F800104:{1|1|1|0} poke=0x4F800108:4 poke=0x4F80010C:{4|4|4|3} poke=0x4F800110:0x4E800000 poke=0x4F800114:0x4E80009C
// PON_FIXTURE otherW: poke=0x4F800118:0 poke=0x4F80011C:{0|0|0|2} poke=0x4F800120:0 poke=0x4F800124:0x4F800100 poke=0x4F800128:0x4E800000 poke=0x4F80012C:0 poke=0x4F800130:0
// PON_FIXTURE otherW: poke=0x4E800000:0 poke=0x4E800004:0x4E800034 poke=0x4E800008:0 poke=0x4E80000C:0x00297450
// PON_FIXTURE otherW: poke=0x4E800034:1 poke=0x4E800038:0x4E800068 poke=0x4E80003C:0x4E800000 poke=0x4E800040:0x00297450
// PON_FIXTURE otherW: poke=0x4E800068:2 poke=0x4E80006C:0x4E80009C poke=0x4E800070:0x4E800034 poke=0x4E800074:0x00297450
// PON_FIXTURE otherW: poke=0x4E80009C:3 poke=0x4E8000A0:0 poke=0x4E8000A4:0x4E800068 poke=0x4E8000A8:0x00297450

// PON_FIXTURE chainV: poke=0x4F000100:0x00292C54 poke=0x4F000104:{0|1|1|1|1} poke=0x4F000108:4 poke=0x4F00010C:{0|4|4|1}
// PON_FIXTURE chainV: poke=0x4F000110:{0x4E000000|0x4E000000|0x4E0000FC|0} poke=0x4F000114:{0x4E0002F4|0x4E0002F4|0x4E000000|0} poke=0x4F000118:{0|0x4E0003F0}
// PON_FIXTURE chainV: poke=0x4F00011C:{0|2} poke=0x4F000120:0 poke=0x4F000124:0x4F000100 poke=0x4F000128:0x4E000000 poke=0x4F00012C:0 poke=0x4F000130:0 use=linksV
// PON_FIXTURE linksV: poke=0x4E000000:0 poke=0x4E000004:0x4E0000FC poke=0x4E000008:0 poke=0x4E00000C:0x0029597C
// PON_FIXTURE linksV: poke=0x4E0000FC:1 poke=0x4E000100:0x4E0001F8 poke=0x4E000104:0x4E000000 poke=0x4E000108:0x0029597C
// PON_FIXTURE linksV: poke=0x4E0001F8:2 poke=0x4E0001FC:0x4E0002F4 poke=0x4E000200:0x4E0000FC poke=0x4E000204:0x0029597C
// PON_FIXTURE linksV: poke=0x4E0002F4:3 poke=0x4E0002F8:0 poke=0x4E0002FC:0x4E0001F8 poke=0x4E000300:0x0029597C
// PON_FIXTURE linksV: poke=0x4E0003F0:4 poke=0x4E0003F4:{0|0x4E0004EC} poke=0x4E0003F8:0 poke=0x4E0003FC:0x0029597C
// PON_FIXTURE otherV: poke=0x4F800100:0x00292C54 poke=0x4F800104:{1|1|1|0} poke=0x4F800108:4 poke=0x4F80010C:{4|4|4|3} poke=0x4F800110:0x4E800000 poke=0x4F800114:0x4E8002F4
// PON_FIXTURE otherV: poke=0x4F800118:0 poke=0x4F80011C:{0|0|0|2} poke=0x4F800120:0 poke=0x4F800124:0x4F800100 poke=0x4F800128:0x4E800000 poke=0x4F80012C:0 poke=0x4F800130:0
// PON_FIXTURE otherV: poke=0x4E800000:0 poke=0x4E800004:0x4E8000FC poke=0x4E800008:0 poke=0x4E80000C:0x0029597C
// PON_FIXTURE otherV: poke=0x4E8000FC:1 poke=0x4E800100:0x4E8001F8 poke=0x4E800104:0x4E800000 poke=0x4E800108:0x0029597C
// PON_FIXTURE otherV: poke=0x4E8001F8:2 poke=0x4E8001FC:0x4E8002F4 poke=0x4E800200:0x4E8000FC poke=0x4E800204:0x0029597C
// PON_FIXTURE otherV: poke=0x4E8002F4:3 poke=0x4E8002F8:0 poke=0x4E8002FC:0x4E8001F8 poke=0x4E800300:0x0029597C

// PON_FIXTURE chainPS: poke=0x4F000100:0x00292C94 poke=0x4F000104:{0|1|1|1|1} poke=0x4F000108:4 poke=0x4F00010C:{0|4|4|1}
// PON_FIXTURE chainPS: poke=0x4F000110:{0x4E000000|0x4E000000|0x4E00002C|0} poke=0x4F000114:{0x4E000084|0x4E000084|0x4E000000|0} poke=0x4F000118:{0|0x4E0000B0}
// PON_FIXTURE chainPS: poke=0x4F00011C:{0|2} poke=0x4F000120:0 poke=0x4F000124:0x4F000100 poke=0x4F000128:0x4E000000 poke=0x4F00012C:0 poke=0x4F000130:0 use=linksPS
// PON_FIXTURE linksPS: poke=0x4E000000:0 poke=0x4E000004:0x4E00002C poke=0x4E000008:0 poke=0x4E00000C:0x00295338
// PON_FIXTURE linksPS: poke=0x4E00002C:1 poke=0x4E000030:0x4E000058 poke=0x4E000034:0x4E000000 poke=0x4E000038:0x00295338
// PON_FIXTURE linksPS: poke=0x4E000058:2 poke=0x4E00005C:0x4E000084 poke=0x4E000060:0x4E00002C poke=0x4E000064:0x00295338
// PON_FIXTURE linksPS: poke=0x4E000084:3 poke=0x4E000088:0 poke=0x4E00008C:0x4E000058 poke=0x4E000090:0x00295338
// PON_FIXTURE linksPS: poke=0x4E0000B0:4 poke=0x4E0000B4:{0|0x4E0000DC} poke=0x4E0000B8:0 poke=0x4E0000BC:0x00295338
// PON_FIXTURE otherPS: poke=0x4F800100:0x00292C94 poke=0x4F800104:{1|1|1|0} poke=0x4F800108:4 poke=0x4F80010C:{4|4|4|3} poke=0x4F800110:0x4E800000 poke=0x4F800114:0x4E800084
// PON_FIXTURE otherPS: poke=0x4F800118:0 poke=0x4F80011C:{0|0|0|2} poke=0x4F800120:0 poke=0x4F800124:0x4F800100 poke=0x4F800128:0x4E800000 poke=0x4F80012C:0 poke=0x4F800130:0
// PON_FIXTURE otherPS: poke=0x4E800000:0 poke=0x4E800004:0x4E80002C poke=0x4E800008:0 poke=0x4E80000C:0x00295338
// PON_FIXTURE otherPS: poke=0x4E80002C:1 poke=0x4E800030:0x4E800058 poke=0x4E800034:0x4E800000 poke=0x4E800038:0x00295338
// PON_FIXTURE otherPS: poke=0x4E800058:2 poke=0x4E80005C:0x4E800084 poke=0x4E800060:0x4E80002C poke=0x4E800064:0x00295338
// PON_FIXTURE otherPS: poke=0x4E800084:3 poke=0x4E800088:0 poke=0x4E80008C:0x4E800058 poke=0x4E800090:0x00295338

// PON_FIXTURE chainRB: poke=0x4F000100:0x00292CD4 poke=0x4F000104:{0|1|1|1|1} poke=0x4F000108:4 poke=0x4F00010C:{0|4|4|1}
// PON_FIXTURE chainRB: poke=0x4F000110:{0x4E000000|0x4E000000|0x4E00004C|0} poke=0x4F000114:{0x4E0000E4|0x4E0000E4|0x4E000000|0} poke=0x4F000118:{0|0x4E000130}
// PON_FIXTURE chainRB: poke=0x4F00011C:{0|2} poke=0x4F000120:0 poke=0x4F000124:0x4F000100 poke=0x4F000128:0x4E000000 poke=0x4F00012C:0 poke=0x4F000130:0 use=linksRB
// PON_FIXTURE linksRB: poke=0x4E000000:0 poke=0x4E000004:0x4E00004C poke=0x4E000008:0 poke=0x4E00000C:0x0029D01C
// PON_FIXTURE linksRB: poke=0x4E00004C:1 poke=0x4E000050:0x4E000098 poke=0x4E000054:0x4E000000 poke=0x4E000058:0x0029D01C
// PON_FIXTURE linksRB: poke=0x4E000098:2 poke=0x4E00009C:0x4E0000E4 poke=0x4E0000A0:0x4E00004C poke=0x4E0000A4:0x0029D01C
// PON_FIXTURE linksRB: poke=0x4E0000E4:3 poke=0x4E0000E8:0 poke=0x4E0000EC:0x4E000098 poke=0x4E0000F0:0x0029D01C
// PON_FIXTURE linksRB: poke=0x4E000130:4 poke=0x4E000134:{0|0x4E00017C} poke=0x4E000138:0 poke=0x4E00013C:0x0029D01C
// PON_FIXTURE otherRB: poke=0x4F800100:0x00292CD4 poke=0x4F800104:{1|1|1|0} poke=0x4F800108:4 poke=0x4F80010C:{4|4|4|3} poke=0x4F800110:0x4E800000 poke=0x4F800114:0x4E8000E4
// PON_FIXTURE otherRB: poke=0x4F800118:0 poke=0x4F80011C:{0|0|0|2} poke=0x4F800120:0 poke=0x4F800124:0x4F800100 poke=0x4F800128:0x4E800000 poke=0x4F80012C:0 poke=0x4F800130:0
// PON_FIXTURE otherRB: poke=0x4E800000:0 poke=0x4E800004:0x4E80004C poke=0x4E800008:0 poke=0x4E80000C:0x0029D01C
// PON_FIXTURE otherRB: poke=0x4E80004C:1 poke=0x4E800050:0x4E800098 poke=0x4E800054:0x4E800000 poke=0x4E800058:0x0029D01C
// PON_FIXTURE otherRB: poke=0x4E800098:2 poke=0x4E80009C:0x4E8000E4 poke=0x4E8000A0:0x4E80004C poke=0x4E8000A4:0x0029D01C
// PON_FIXTURE otherRB: poke=0x4E8000E4:3 poke=0x4E8000E8:0 poke=0x4E8000EC:0x4E800098 poke=0x4E8000F0:0x0029D01C

// "back": a set-up back end at `this` with the bank at 0x40500100, the
// performance at 0x40600100, the disk manager at 0x40700100 and the front end
// at 0x40800100.
// PON_FIXTURE back: poke=0x0030ACC4:0x40500100 poke=0x0030ACC8:0x40600100 poke=0x0030ACCC:0x40700100
// PON_FIXTURE back: poke=0x0030ACA8:0x40800100 poke=0x40500100:0x00294210 poke=0x40600100:0x002950A8

// The packets of one command: type and id (and data size) from receivePacket,
// then FALSE (no more packets). The stub draws one random number per call for
// all three values, so the id list repeats 0..15 once per type entry (every
// type meets every id).
// PON_FIXTURE packet: out=0x000EDCF7:0:{1|2|1|2|0|3|5|1|2} out=0x000EDCF7:2:{0|8|0x60}
// PON_FIXTURE packet: out=0x000EDCF7:1:{0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15}
// PON_FIXTURE packet: stub=0x000EDCF7:{1|0}
// (dequeuePacketDataU32s is a varargs member: `this`, the count, then the
// pointers; out= fills the first two pointers, the only ones every call has.)
// PON_FIXTURE packet: out=0x000EDE2D:2:{3|0x10005} out=0x000EDE2D:3:{7|-1}

// ==== CSingleton<CAudioManBack> ====================================================================

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000D8EB4) CSingleton<CAudioManBack>::CSingleton() {}

// 0x000D8EC6: inline, so that ~CAudioManBack inlines it as MSVC did; its
// out-of-line copy is a generated function. The empty statement keeps clang
// from skipping the vptr store.
template <> inline __attribute__((used)) CSingleton<CAudioManBack>::~CSingleton() {
    ;
}

// Slot 0 of the CSingleton<CAudioManBack> vftable (compiler-generated).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
template <> PON_FUNC(0x000D8ED1) void* CSingleton<CAudioManBack>::scalarDeletingDestructor(u32 flags) {
    CSingleton_AudioManBack_Dtor_000D8EC6(this);
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}

// ==== allocation helpers ===========================================================================

// The array form's slot-0 call: the class's vector deleting destructor with
// flags 3 (delete[] of a polymorphic array as MSVC 7.1 compiles it).
static inline void np3DeleteArrayVirtual(void* p) {
    typedef void* (__thiscall * VectorDeletingDestructor)(void* self, u32 flags);
    (*(VectorDeletingDestructor**)p)[0](p, 3);
}

// `delete p` / `delete[] p` for a class with a virtual destructor, reported to
// CHeap::trackFree: one folded body for every such class (see
// AudioManBackChains.h). An empty array goes to the global operator delete.
// PON_TEST: args=ptr,{0|1|1} ret=void poke=0x40000100:{0|0x40800100|0x40800100}
// PON_TEST: poke=0x40800100:0x00294210 poke=0x408000FC:{0|3}
template <> PON_FUNC(0x000D8EED) void NP3Delete<CAudioManBankBack>(CAudioManBankBack*& p, BOOL array) {
    if (p) {
        if (!array) {
            delete p;
        } else {
            u32* cookie = (u32*)p - 1;
            if (*cookie == 0)
                ::operator delete(cookie);
            else
                np3DeleteArrayVirtual(p);
        }
        CHeap::trackFree(p);
        p = NULL;
    }
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x000D8F27) void NP3New<CAudioManBankBack>(CAudioManBankBack*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CAudioManBankBack_Ctor_000DE914, (void*)&CAudioManBankBack_Dtor_000DE9A6);
}

// The link's destructor (`add ecx, 0xC; jmp` the payload's destructor).
// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x000D8FD5) CChainLink<CAudioManWaveBack>::~CChainLink() {
    // m_data's destructor
}

// The link's destructor (`add ecx, 0xC; jmp` the payload's destructor).
// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x000D8FDD) CChainLink<CAudioManVoiceBack>::~CChainLink() {
    // m_data's destructor
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x000D8FE5) void NP3New<CAudioManPerformanceBack>(CAudioManPerformanceBack*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CAudioManPerformanceBack_Ctor_000DF7B7,
                         (void*)&CAudioManPerformanceBack_Dtor_000DFC6E);
}

// The link's destructor (`add ecx, 0xC; jmp` the payload's destructor).
// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x000D9093) CChainLink<CAudioManPlayStateBack>::~CChainLink() {
    // m_data's destructor
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x000D909B) void NP3New<CDiskManBack>(CDiskManBack*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CDiskManBack_Ctor_000F23D6, (void*)&CDiskManBack_Dtor_000F2483);
}

// The link's destructor (`add ecx, 0xC; jmp` the payload's destructor).
// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x000D9149) CChainLink<CDiskManRequestBack>::~CChainLink() {
    // m_data's destructor
}

// The vector deleting destructors (vftable slot 0) of the singletons this
// file creates (compiler-generated, written out as functions: their classes
// belong to other files).
template <class T>
static inline __attribute__((always_inline)) void* np3SingletonVectorDeletingDestructor(T* self, u32 flags,
                                                                                         void* dtor) {
    typedef void(__thiscall * Destructor)(T * self);
    if (flags & 2) {
        u32* cookie = (u32*)self - 1;
        eh_vector_destructor_iterator_001F92F8(self, sizeof(T), *cookie, dtor);
        if (flags & 1)
            CHeapBase::operator delete[](cookie);
        return cookie;
    }
    ((Destructor)dtor)(self);
    if (flags & 1)
        CHeapBase::operator delete(self);
    return self;
}

// Slot 0 of the CAudioManBankBack vftable.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
PON_FUNC(0x000D9151) void* __thiscall CAudioManBankBack_VectorDeletingDestructor_000D9151(CAudioManBankBack* self,
                                                                                          u32 flags) {
    return np3SingletonVectorDeletingDestructor(self, flags, (void*)&CAudioManBankBack_Dtor_000DE9A6);
}

// Slot 0 of the CAudioManPerformanceBack vftable.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
PON_FUNC(0x000D919F) void* __thiscall CAudioManPerformanceBack_VectorDeletingDestructor_000D919F(
    CAudioManPerformanceBack* self, u32 flags) {
    return np3SingletonVectorDeletingDestructor(self, flags, (void*)&CAudioManPerformanceBack_Dtor_000DFC6E);
}

// Slot 0 of the CDiskManBack vftable.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
PON_FUNC(0x000D91ED) void* __thiscall CDiskManBack_VectorDeletingDestructor_000D91ED(CDiskManBack* self, u32 flags) {
    return np3SingletonVectorDeletingDestructor(self, flags, (void*)&CDiskManBack_Dtor_000F2483);
}

// ==== CAudioManBack (1/4) ==========================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000D923B) CAudioManBack::CAudioManBack() {
    m_isSetup = 0;
    m_idle = 0;
    m_lastPacketTime = 0;
    m_directSound = NULL;
}

// ==== the singletons ===============================================================================

// PON_TEST: ret=int poke=0x0030ACC4:{0|0x40500100}
template <> PON_FUNC(0x000D9281) BOOL CSingleton<CAudioManBankBack>::destroy() {
    if (s_instance)
        NP3Delete(s_instance, FALSE);
    return TRUE;
}

// PON_TEST: ret=int poke=0x0030ACC8:{0|0x40600100}
template <> PON_FUNC(0x000D929C) BOOL CSingleton<CAudioManPerformanceBack>::destroy() {
    if (s_instance)
        NP3Delete(s_instance, FALSE);
    return TRUE;
}

// PON_TEST: ret=int poke=0x0030ACC4:{0|0x40500100} stub=0x000D8F27:{0}
template <> PON_FUNC(0x000D92B7) BOOL CSingleton<CAudioManBankBack>::create() {
    if (!s_instance)
        NP3New(s_instance, 0);
    return TRUE;
}

// PON_TEST: ret=int poke=0x0030ACC8:{0|0x40600100} stub=0x000D8FE5:{0}
template <> PON_FUNC(0x000D92D2) BOOL CSingleton<CAudioManPerformanceBack>::create() {
    if (!s_instance)
        NP3New(s_instance, 0);
    return TRUE;
}

// PON_TEST: ret=int poke=0x0030ACCC:{0|0x40700100} stub=0x000D909B:{0}
template <> PON_FUNC(0x000D92ED) BOOL CSingleton<CDiskManBack>::create() {
    if (!s_instance)
        NP3New(s_instance, 0);
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
template <> PON_FUNC(0x000D9308) void* CChainLink<CAudioManWaveBack>::vectorDeletingDestructor(u32 flags) {
    return NP3ChainImpl::linkVectorDeletingDestructor(this, flags, (void*)&CChainLink_WaveBack_Dtor_000D8FD5);
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
template <> PON_FUNC(0x000D9353) void* CChainLink<CAudioManVoiceBack>::vectorDeletingDestructor(u32 flags) {
    return NP3ChainImpl::linkVectorDeletingDestructor(this, flags, (void*)&CChainLink_VoiceBack_Dtor_000D8FDD);
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
template <> PON_FUNC(0x000D93A1) void* CChainLink<CAudioManPlayStateBack>::vectorDeletingDestructor(u32 flags) {
    return NP3ChainImpl::linkVectorDeletingDestructor(this, flags, (void*)&CChainLink_PlayStateBack_Dtor_000D9093);
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
template <> PON_FUNC(0x000D93EC) void* CChainLink<CDiskManRequestBack>::vectorDeletingDestructor(u32 flags) {
    return NP3ChainImpl::linkVectorDeletingDestructor(this, flags, (void*)&CChainLink_DiskManRequestBack_Dtor_000D9149);
}

// (argmask: the harness counts the original's `push edi`, a register save
// scheduled before the link destructor's call, as its argument; it takes none.)
// PON_TEST: args=ptr,{0|1} ret=void poke=0x40000100:{0|0x40800100} argmask=0x000D8FD5:0:0
template <> PON_FUNC(0x000D9437) void NP3Delete<CChainLink<CAudioManWaveBack> >(CChainLink<CAudioManWaveBack>*& p, BOOL array) {
    NP3ChainImpl::np3DeleteLinks(p, array);
}

// (argmask: the harness counts the original's `push edi`, a register save
// scheduled before the link destructor's call, as its argument; it takes none.)
// PON_TEST: args=ptr,{0|1} ret=void poke=0x40000100:{0|0x40800100} argmask=0x000D8FDD:0:0
template <> PON_FUNC(0x000D946F) void NP3Delete<CChainLink<CAudioManVoiceBack> >(CChainLink<CAudioManVoiceBack>*& p, BOOL array) {
    NP3ChainImpl::np3DeleteLinks(p, array);
}

// (argmask: the harness counts the original's `push edi`, a register save
// scheduled before the link destructor's call, as its argument; it takes none.)
// PON_TEST: args=ptr,{0|1} ret=void poke=0x40000100:{0|0x40800100} argmask=0x000D9093:0:0
template <> PON_FUNC(0x000D94A7) void NP3Delete<CChainLink<CAudioManPlayStateBack> >(CChainLink<CAudioManPlayStateBack>*& p, BOOL array) {
    NP3ChainImpl::np3DeleteLinks(p, array);
}

// (argmask: the harness counts the original's `push edi`, a register save
// scheduled before the link destructor's call, as its argument; it takes none.)
// PON_TEST: args=ptr,{0|1} ret=void poke=0x40000100:{0|0x40800100} argmask=0x000D9149:0:0
template <> PON_FUNC(0x000D94DF) void NP3Delete<CChainLink<CDiskManRequestBack> >(CChainLink<CDiskManRequestBack>*& p, BOOL array) {
    NP3ChainImpl::np3DeleteLinks(p, array);
}

// ==== CAudioManBack (2/4) ==========================================================================

// Destroys the performance and the bank, releases DirectSound and the courier.
// PON_TEST: conv=thiscall ret=int poke=0x4F000154:{0|0x40900100}
PON_FUNC(0x000D9517) BOOL CAudioManBack::shutdown() {
    CSingleton<CAudioManPerformanceBack>::destroy();
    CSingleton<CAudioManBankBack>::destroy();
    if (m_directSound) {
        IDirectSound_Release(m_directSound);
        m_directSound = NULL;
    }
    m_courier.shutdown();
    m_idle = 0;
    m_lastPacketTime = 0;
    m_isSetup = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=chainW
template <> PON_FUNC(0x000D954E) BOOL CChain<CAudioManWaveBack>::shutdown() {
    return NP3ChainImpl::shutdown(this);
}

// PON_TEST: conv=thiscall ret=int use=chainV
template <> PON_FUNC(0x000D9590) BOOL CChain<CAudioManVoiceBack>::shutdown() {
    return NP3ChainImpl::shutdown(this);
}

// PON_TEST: conv=thiscall ret=int use=chainPS
template <> PON_FUNC(0x000D95D2) BOOL CChain<CAudioManPlayStateBack>::shutdown() {
    return NP3ChainImpl::shutdown(this);
}

// PON_TEST: conv=thiscall ret=int use=chainRB
template <> PON_FUNC(0x000D9614) BOOL CChain<CDiskManRequestBack>::shutdown() {
    return NP3ChainImpl::shutdown(this);
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000D9656) CAudioManBack::~CAudioManBack() {
    shutdown();
}

// Handles every packet the front end sent: system commands (a source file
// name), bank commands (waves, voices) and performance commands (play states,
// reverb, listener). Unknown commands are skipped; a failed wave load is
// reported back (notify packet 2 with the front end's handle).
// (argmask: the one-argument RIMTRACE calls share the stack cleanup of the
// two-argument ones, so the harness counts a stale second word.)
// PON_TEST: conv=thiscall ret=int seeds=1024 use=back use=packet poke=0x4F000104:1 argmask=0x00117227:1:0
// PON_TEST: stub=0x000DF2B3:{0|1} stub=0x000DEDB6:{0|1} stub=0x000DEE0C:{0|1} stub=0x000DEE4B:{0|1}
// PON_TEST: stub=0x000DEE95:{0|1} stub=0x000DF3D4:{0|1} stub=0x000DF456:{0|1} stub=0x000DF741:{0|1}
// PON_TEST: stub=0x000DEEDF:{0|1} stub=0x000DEEF6:{0|1} stub=0x000DEF10:{0|1} stub=0x000DF4CD:{0|1}
// PON_TEST: stub=0x000DF5B6:{0|1} stub=0x000DD6CA:{0|1} stub=0x000DD6F3:{0|1} stub=0x000DEC6E:{0|1}
// PON_TEST: stub=0x000DD636:{0|1} stub=0x000DDFC9:{0|1} stub=0x000DE17B:{0|1} stub=0x000DDADB:{0|1}
// PON_TEST: stub=0x000DDB25:{0|1} stub=0x000DDB6F:{0|1} stub=0x000DDBB9:{0|1} stub=0x000DDC03:{0|1}
// PON_TEST: stub=0x000DDC4D:{0|1} stub=0x000DDCA3:{0|1} stub=0x000DDCED:{0|1} stub=0x000DE887:{0|1}
// PON_TEST: out=0x000EDE03:0:{5|0x10007|-1} out=0x000EDE79:0:{0x3F800000|0xC1200000|0x3E800000}
// PON_TEST: deref=0x000DF4CD:0:16 deref=0x000DF4CD:1:16 deref=0x000DF4CD:2:16 deref=0x000DDC03:1@4:12
// PON_TEST: deref=0x000DDCA3:1@4:12 deref=0x000DE887:1:0x60
PON_FUNC(0x000D96A3) BOOL CAudioManBack::receivePackets() {
    u32 type = 0;
    u32 id = 0;
    u32 size = 0;
    CAudioManBankBack* bank = CSingleton<CAudioManBankBack>::getInstance();
    CAudioManPerformanceBack* performance = CSingleton<CAudioManPerformanceBack>::getInstance();
    CCourier* courier = &m_courier;
    while (courier->receivePacket(&type, &id, &size) == TRUE) {
        switch (type) {
        case COMMAND_SYSTEM:
            if (id == 0)
                break;
            if (id == 1) {
                u32 source = 0;
                s32 sharee = 0;
                char name[0x60] = {0};
                courier->dequeuePacketDataU32(&source);
                courier->dequeuePacketData(name, sizeof(name));
                courier->dequeuePacketDataU32((u32*)&sharee);
                if (!bank->setFilenameSource(source, name, sharee))
                    RimTrace("CAudioManBack::receivePackets():  Failed to set source filename %u to %s!\n", source,
                             name);
                break;
            }
            RimTrace("CAudioManBack::receivePackets():  Unknown command ID %i encountered!\n", id);
            courier->dequeuePacketData(NULL, size);
            break;

        case COMMAND_BANK:
            switch (id) {
            case 0: {   // load a wave
                s32 frontHandle = -1;
                u32 sample = 0xFFFFFFFF;
                u32 file = 0;
                u32 offset = 0xFFFFFFFF;
                u32 flags = 0;
                courier->dequeuePacketDataU32s(5, &frontHandle, &sample, &file, &offset, &flags);
                if (!bank->loadWave(frontHandle, (u16)sample, (u16)file, offset, (flags >> 1) & 1, (flags >> 2) & 1,
                                    (flags >> 3) & 1, (flags >> 4) & 1, (flags >> 5) & 1, (flags >> 6) & 1,
                                    (flags >> 7) & 1)) {
                    RimTrace("CAudioManBack::recievePackets():  Failed to load Wave!\n");
                    courier->enqueuePacketBegin(COMMAND_NOTIFY, 2);
                    courier->enqueuePacketDataU32(frontHandle);
                    courier->enqueuePacketEnd();
                }
                break;
            }
            case 1: {
                s32 handle = -1;
                courier->dequeuePacketDataU32((u32*)&handle);
                if (!bank->unloadWave(handle))
                    RimTrace("CAudioManBack::receivePackets():  Failed to unload Wave!\n");
                break;
            }
            case 2:
                if (!bank->batchWaveLoadBegin())
                    RimTrace("CAudioManBack::receivePackets():  Failed to begin batched Wave load!\n");
                break;
            case 3:
                if (!bank->batchWaveLoadEnd())
                    RimTrace("CAudioManBack::receivePackets():  Failed to end batched Wave load!\n");
                break;
            case 4: {
                s32 voice = -1;
                s32 wave = -1;
                BOOL is3D = FALSE;
                courier->dequeuePacketDataU32s(3, &voice, &wave, &is3D);
                if (!bank->captureVoice(voice, wave, is3D))
                    RimTrace("CAudioManBack::receivePackets():  Failed to capture Voice!\n");
                break;
            }
            case 5: {
                u32 voice = 0xFFFFFFFF;
                courier->dequeuePacketDataU32(&voice);
                if (!bank->releaseVoice(voice))
                    RimTrace("CAudioManBack::receivePackets():  Failed to release Voice!\n");
                break;
            }
            case 6: {
                u32 voice = 0xFFFFFFFF;
                s32 gain = 0;
                courier->dequeuePacketDataU32s(2, &voice, &gain);
                if (!bank->setVoiceGain(voice, gain))
                    RimTrace("CAudioManBack::recievePackets():  Failed to set Voice gain!\n");
                break;
            }
            case 7: {
                u32 voice = 0xFFFFFFFF;
                s32 pitch = 0;
                courier->dequeuePacketDataU32s(2, &voice, &pitch);
                if (!bank->setVoicePitch(voice, pitch))
                    RimTrace("CAudioManBack::recievePackets():  Failed to set Voice pitch!\n");
                break;
            }
            case 8: {
                u32 voice = 0xFFFFFFFF;
                s32 pan = 0;
                courier->dequeuePacketDataU32s(2, &voice, &pan);
                if (!bank->setVoicePan(voice, pan))
                    RimTrace("CAudioManBack::receivePackets():  Failed to set Voice pan!\n");
                break;
            }
            case 9: {
                u32 voice = 0xFFFFFFFF;
                s32 wetness = -8000;
                courier->dequeuePacketDataU32s(2, &voice, &wetness);
                if (!bank->setVoiceReverbWetness(voice, wetness))
                    RimTrace("CAudioManBack::receivePackets():  Failed to set Voice reverb wetness!\n");
                break;
            }
            case 10: {
                u32 voice = 0xFFFFFFFF;
                f32 x = 0.0f;
                f32 y = 0.0f;
                f32 z = 0.0f;
                CAudioManVector position;
                courier->dequeuePacketDataU32(&voice);
                courier->dequeuePacketDataF32(&x);
                courier->dequeuePacketDataF32(&y);
                courier->dequeuePacketDataF32(&z);
                position.x = x;
                position.y = y;
                position.z = z;
                if (!bank->setVoicePosition(voice, &position))
                    RimTrace("CAudioManBack::receivePackets():  Failed to set Voice position!\n");
                break;
            }
            case 11: {
                u32 voice = 0xFFFFFFFF;
                f32 minDistance = 0.0f;
                f32 maxDistance = 0.0f;
                courier->dequeuePacketDataU32(&voice);
                courier->dequeuePacketDataF32(&minDistance);
                courier->dequeuePacketDataF32(&maxDistance);
                if (!bank->setVoiceMinMaxDistance(voice, minDistance, maxDistance))
                    RimTrace("CAudioManBack::receivePackets():  Failed to set Voice min/max distances!\n");
                break;
            }
            case 12: {
                u32 voice = 0xFFFFFFFF;
                f32 x = 0.0f;
                f32 y = 0.0f;
                f32 z = 0.0f;
                CAudioManVector velocity;
                courier->dequeuePacketDataU32(&voice);
                courier->dequeuePacketDataF32(&x);
                courier->dequeuePacketDataF32(&y);
                courier->dequeuePacketDataF32(&z);
                velocity.x = x;
                velocity.y = y;
                velocity.z = z;
                if (!bank->setVoiceVelocity(voice, &velocity))
                    RimTrace("CAudioManBack::receivePackets():  Failed to set Voice velocity!\n");
                break;
            }
            case 13: {
                u32 voice = 0xFFFFFFFF;
                s32 gains[6] = {0, 0, 0, 0, 0, 0};
                courier->dequeuePacketDataU32s(7, &voice, &gains[0], &gains[1], &gains[2], &gains[3], &gains[4],
                                               &gains[5]);
                if (!bank->setVoiceChannelGains(voice, gains[0], gains[1], gains[2], gains[3], gains[4], gains[5]))
                    RimTrace("CAudioManBack::receivePackets():  Failed to set Voice channel gains!\n");
                break;
            }
            default:
                RimTrace("CAudioManBack::receivePackets():  Unknown command ID %i encountered!\n", id);
                courier->dequeuePacketData(NULL, size);
                break;
            }
            break;

        case COMMAND_PERFORMANCE:
            switch (id) {
            case 0: {   // play
                s32 frontHandle = -1;
                s32 wave = -1;
                s32 voice = -1;
                BOOL paused = FALSE;
                courier->dequeuePacketDataU32s(4, &frontHandle, &wave, &voice, &paused);
                if (!performance->play(frontHandle, wave, voice, paused))
                    RimTrace("CAudioManBack::recievePackets():  Failed to play!\n");
                break;
            }
            case 1: {
                s32 playState = -1;
                courier->dequeuePacketDataU32((u32*)&playState);
                if (!performance->stop(playState))
                    RimTrace("CAudioManBack::receivePackets():  Failed to stop PlayState (handle %u)!\n", playState);
                break;
            }
            case 2: {
                s32 playState = -1;
                courier->dequeuePacketDataU32((u32*)&playState);
                if (!performance->release(playState))
                    RimTrace("CAudioManBack::receivePackets():  Failed to release PlayState (handle %u)!\n",
                             playState);
                break;
            }
            case 3: {
                s32 playState = -1;
                courier->dequeuePacketDataU32((u32*)&playState);
                if (!performance->pause(playState))
                    RimTrace("CAudioManBack::receivePackets():  Failed to pause!\n");
                break;
            }
            case 4: {
                s32 playState = -1;
                courier->dequeuePacketDataU32((u32*)&playState);
                if (!performance->resume(playState))
                    RimTrace("CAudioManBack::receivePackets():  Failed to resume!\n");
                break;
            }
            case 5: {
                s32 playState = -1;
                s32 wave = -1;
                courier->dequeuePacketDataU32s(2, &playState, &wave);
                if (!performance->enqueue(playState, wave))
                    RimTrace("CAudioManBack::receivePackets():  Failed to enqueue!\n");
                break;
            }
            case 6: {
                s32 playState = -1;
                courier->dequeuePacketDataU32((u32*)&playState);
                if (!performance->dequeue(playState))
                    RimTrace("CAudioManBack::receivePackets():  Failed to dequeue!\n");
                break;
            }
            case 7:
                if (!performance->deactivateReverb())
                    RimTrace("CAudioManBack::receivePackets():  Failed to deactivate reverb!\n");
                break;
            case 8:
                if (!NP3PerformanceBack_ActivateReverb_000DEEDF(performance))
                    RimTrace("CAudioManBack::receivePackets():  Failed to activate reverb!\n");
                break;
            case 9: {
                u32 reverbType = 0;
                courier->dequeuePacketDataU32(&reverbType);
                if (!performance->setReverbType(reverbType))
                    RimTrace("CAudioManBack::receivePackets():  Failed to set reverb type!\n");
                break;
            }
            case 10: {
                s32 wetness = -8000;
                courier->dequeuePacketDataU32((u32*)&wetness);
                if (!performance->setReverbWetness(wetness))
                    RimTrace("CAudioManBack::receivePackets():  Failed to set reverb wetness!\n");
                break;
            }
            case 11: {   // the listener's stance: position, top and front vectors
                f32 values[9] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
                CAudioManVector position(g_np3Origin_002D551C);
                CAudioManVector top(g_np3UnitY_002D552C);
                CAudioManVector front(g_np3UnitZ_002D553C);
                for (s32 i = 0; i < 9; i++)
                    courier->dequeuePacketDataF32(&values[i]);
                position.x = values[0];
                position.y = values[1];
                position.z = values[2];
                top.x = values[3];
                top.y = values[4];
                top.z = values[5];
                front.x = values[6];
                front.y = values[7];
                front.z = values[8];
                if (!performance->setListenerStance(&position, &top, &front))
                    RimTrace("CAudioManBack::receivePackets():  Failed to set Listener's stance!\n");
                break;
            }
            case 12: {
                BOOL on = FALSE;
                courier->dequeuePacketDataU32((u32*)&on);
                if (!performance->setIsUsingHeadphones(on))
                    RimTrace("CAudioManBack::receivePackets():  Failed to enable/disable headphones!\n");
                break;
            }
            default:
                RimTrace("CAudioManBack::receivePackets():  Unknown command ID %i encountered!\n", id);
                courier->dequeuePacketData(NULL, size);
                break;
            }
            break;

        case COMMAND_NOTIFY:
            RimTrace("CAudioManBack::receivePackets():  Back End should not receive notification messages!\n");
            courier->dequeuePacketData(NULL, size);
            break;

        default:
            RimTrace("CAudioManBack::receivePackets():  Unknown command type %i encountered!  Skipping...\n", type);
            courier->dequeuePacketData(NULL, size);
            break;
        }
    }
    return TRUE;
}

// Loads the DSP image file through the disk manager and downloads it to
// DirectSound, then sets a dry I3DL2 reverb (room and reverb at -10000 mB).
// PON_TEST: conv=thiscall args=ptr ret=int seeds=128 use=back poke=0x4F000154:0x40900100
// PON_TEST: stub=0x000F0E17:{0|1|1|1|1} out=0x000F0E17:1:{0x200|0x8000} out=0x000C7D32:0:0x40A00000
// PON_TEST: stub=0x000F2686:{0|1|1|1} stub=0x002587D5:{-1|0|0} stub=0x00259F8E:{-1|0|0|1}
// PON_TEST: deref=0x002587D5:3:8 deref=0x00259F8E:1:0x30
PON_FUNC(0x000DA136) BOOL CAudioManBack::downloadDSPImage(const char* name) {
    NP3DSEffectImageLoc loc;
    void* desc;
    BOOL ok = FALSE;
    u32 size = 0;
    u8* image = NULL;
    memset(&loc, 0, sizeof(loc));
    if (!CSingleton<CDiskManBack>::getInstance()->getFileSize(name, &size)) {
        RimTrace("CAudioManBack::downloadDSPImage():  Failed to get size of DSP image file %s!\n", name);
    } else {
        NP3New<u8>(image, size);
        memset(image, 0, size);
        if (!CSingleton<CDiskManBack>::getInstance()->requestRead(15, name, 0, 0, image, size, 1, NULL, NULL, 0,
                                                                   NULL)) {
            RimTrace("CAudioManBack::downloadDSPImage():  Failed to read DSP image file %s!\n", name);
        } else {
            loc.dwI3DL2ReverbIndex = 0;
            loc.dwCrosstalkIndex = 1;
            if (IDirectSound_DownloadEffectsImage(m_directSound, image, size, &loc, &desc) < 0) {
                RimTrace("CAudioManBack::downloadDSPImage():  Failed to download DSP image!\n");
            } else {
                NP3I3DL2Listener dry;
                dry.lRoom = -10000;
                dry.lRoomHF = -10000;
                dry.flRoomRolloffFactor = 0.0f;
                dry.flDecayTime = 1.0f;
                dry.flDecayHFRatio = 1.0f;
                dry.lReflections = -10000;
                dry.flReflectionsDelay = 0.0f;
                dry.lReverb = -10000;
                dry.flReverbDelay = 0.0f;
                dry.flDiffusion = 0.0f;
                dry.flDensity = 0.0f;
                dry.flHFReference = 5000.0f;
                if (IDirectSound_SetI3DL2Listener(m_directSound, &dry, 0) < 0)
                    RimTrace("CAudioManBack::downloadDSPImage():  Failed to set initial dry reverb!\n");
                else
                    ok = TRUE;
            }
        }
    }
    NP3Delete<u8>(image, TRUE);
    return ok;
}

// No packet for 200 ms: the performance pauses everything.
// PON_TEST: conv=thiscall ret=int use=back poke=0x4F000108:{0|1|2}
PON_FUNC(0x000DA288) BOOL CAudioManBack::setIdle() {
    if (m_idle != TRUE) {
        CSingleton<CAudioManPerformanceBack>::getInstance()->pauseAll();
        m_idle = TRUE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=back poke=0x4F000108:{0|1|2}
PON_FUNC(0x000DA2AC) BOOL CAudioManBack::clearIdle() {
    if (m_idle) {
        CSingleton<CAudioManPerformanceBack>::getInstance()->resumeAll();
        m_idle = 0;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|2|4|-1},ptr ret=int use=chainW execute=0x000DA30D
template <> PON_FUNC(0x000DA2D9) BOOL CChain<CAudioManWaveBack>::get(u32 index, CAudioManWaveBack** out) const {
    return NP3ChainImpl::get(this, index, out);
}

// PON_TEST: conv=thiscall args={0|3|4|5|9|-1},ptr ret=int use=chainW
// PON_TEST: poke=0x4F000120:{0|0x4F800100|0x4F800100} poke=0x4F800108:{2|8} poke=0x4F800128:0x4E800000
template <> PON_FUNC(0x000DA30D) BOOL CChain<CAudioManWaveBack>::getLink(u32 index, CChainLink<CAudioManWaveBack>** out) const {
    return NP3ChainImpl::getLink(this, index, out);
}

// PON_TEST: conv=thiscall args={0|3|9} ret=ptr
template <> PON_FUNC(0x000DA345) CAudioManWaveBack* CChain<CAudioManWaveBack>::getElement(u32 index) {
    return NP3ChainImpl::getElement(this, index);
}

// PON_TEST: conv=thiscall args={0|3|4|5|9|-1} ret=ptr use=chainW
// PON_TEST: poke=0x4F000120:{0|0x4F800100|0x4F800100} poke=0x4F800108:{2|8} poke=0x4F800128:0x4E800000
// PON_TEST: poke=0x4F800120:{0|0x4F900100} poke=0x4F900108:{1|9} poke=0x4F900120:0 poke=0x4F900128:0x4E900000
template <> PON_FUNC(0x000DA354) CChainLink<CAudioManWaveBack>* CChain<CAudioManWaveBack>::getLinkFast(u32 index) const {
    return NP3ChainImpl::getLinkFast(this, index);
}

// PON_TEST: conv=thiscall args={-1|0|1|2|3|-1},{0|0x40100100} ret=int seeds=256 use=chainW execute=0x000DA30D
// PON_TEST: poke=0x40100100:0x00297450
template <> PON_FUNC(0x000DA377) BOOL CChain<CAudioManWaveBack>::remove(s32 index, CAudioManWaveBack* out) {
    return NP3ChainImpl::remove(this, index, out);
}

// PON_TEST: conv=thiscall args={0|1|2|3},{-1|0|1|2|3|7} ret=int seeds=256 use=chainW execute=0x000DA30D
template <> PON_FUNC(0x000DA4A9) BOOL CChain<CAudioManWaveBack>::move(s32 index, s32 before) {
    return NP3ChainImpl::move(this, index, before);
}

// PON_TEST: conv=thiscall args={0|1|2|3},{0|1|2|3|7} ret=int seeds=256 use=chainW execute=0x000DA30D
template <> PON_FUNC(0x000DA5EF) BOOL CChain<CAudioManWaveBack>::swap(s32 a, s32 b) {
    return NP3ChainImpl::swap(this, a, b);
}

// PON_TEST: conv=thiscall args=ptr,ptr,{1|0|-1},{-1|-1|0|2|9} ret=int seeds=256 use=chainW execute=0x000DA30D
// PON_TEST: stub=0x000E28B9:{0|0|0|1}
template <> PON_FUNC(0x000DA716) BOOL CChain<CAudioManWaveBack>::find(const CAudioManWaveBack* key, CChainLink<CAudioManWaveBack>** out, s32 direction, s32 start) {
    return NP3ChainImpl::find(this, key, out, direction, start);
}

// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=int seeds=256 use=chainW use=otherW
// PON_TEST: execute=0x000DA88B,0x00013833,0x000DA30D,0x000DA8A4
// PON_TEST: stub=0x000E28B9:{1|1|1|0}
template <> PON_FUNC(0x000DA7AF) BOOL CChain<CAudioManWaveBack>::operator==(const CChain<CAudioManWaveBack>& other) const {
    return NP3ChainImpl::equals(this, other);
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000108:{0|4|0x10} poke=0x4F000120:{0|0x4F800100}
template <> PON_FUNC(0x000DA88B) u32 CChain<CAudioManWaveBack>::getCapacity() const {
    return NP3ChainImpl::getCapacity(this);
}

// PON_TEST: conv=thiscall args={0|1|2|3|9} ret=int use=chainW execute=0x000DA30D
template <> PON_FUNC(0x000DA8A4) s32 CChain<CAudioManWaveBack>::getNext(s32 index) const {
    return NP3ChainImpl::getNext(this, index);
}

// PON_TEST: conv=thiscall args={0|1|4|0x100} ret=int use=instance use=getinst poke=0x4F000104:{0|1}
// PON_TEST: stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
template <> PON_FUNC(0x000DA8D7) BOOL CChain<CAudioManWaveBack>::allocateLinks(u32 count) {
    return NP3ChainImpl::allocateLinks(this, count);
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100}
template <> PON_FUNC(0x000DA939) void NP3New<CChainLink<CAudioManWaveBack> >(CChainLink<CAudioManWaveBack>*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CChainLink_WaveBack_Ctor_000DA9E4, (void*)&CChainLink_WaveBack_Dtor_000D8FD5);
}

// PON_TEST: conv=thiscall args={0|2|4|-1},ptr ret=int use=chainV execute=0x000DAA3D
template <> PON_FUNC(0x000DAA09) BOOL CChain<CAudioManVoiceBack>::get(u32 index, CAudioManVoiceBack** out) const {
    return NP3ChainImpl::get(this, index, out);
}

// PON_TEST: conv=thiscall args={0|3|4|5|9|-1},ptr ret=int use=chainV
// PON_TEST: poke=0x4F000120:{0|0x4F800100|0x4F800100} poke=0x4F800108:{2|8} poke=0x4F800128:0x4E800000
template <> PON_FUNC(0x000DAA3D) BOOL CChain<CAudioManVoiceBack>::getLink(u32 index, CChainLink<CAudioManVoiceBack>** out) const {
    return NP3ChainImpl::getLink(this, index, out);
}

// PON_TEST: conv=thiscall args={0|3|9} ret=ptr
template <> PON_FUNC(0x000DAA78) CAudioManVoiceBack* CChain<CAudioManVoiceBack>::getElement(u32 index) {
    return NP3ChainImpl::getElement(this, index);
}

// PON_TEST: conv=thiscall args={0|3|4|5|9|-1} ret=ptr use=chainV
// PON_TEST: poke=0x4F000120:{0|0x4F800100|0x4F800100} poke=0x4F800108:{2|8} poke=0x4F800128:0x4E800000
// PON_TEST: poke=0x4F800120:{0|0x4F900100} poke=0x4F900108:{1|9} poke=0x4F900120:0 poke=0x4F900128:0x4E900000
template <> PON_FUNC(0x000DAA87) CChainLink<CAudioManVoiceBack>* CChain<CAudioManVoiceBack>::getLinkFast(u32 index) const {
    return NP3ChainImpl::getLinkFast(this, index);
}

// PON_TEST: conv=thiscall args={-1|0|1|2|3|-1},{0|0x40100100} ret=int seeds=256 use=chainV execute=0x000DAA3D
// PON_TEST: poke=0x40100100:0x0029597C
template <> PON_FUNC(0x000DAAAD) BOOL CChain<CAudioManVoiceBack>::remove(s32 index, CAudioManVoiceBack* out) {
    return NP3ChainImpl::remove(this, index, out);
}

// PON_TEST: conv=thiscall args={0|1|2|3},{-1|0|1|2|3|7} ret=int seeds=256 use=chainV execute=0x000DAA3D
template <> PON_FUNC(0x000DABDF) BOOL CChain<CAudioManVoiceBack>::move(s32 index, s32 before) {
    return NP3ChainImpl::move(this, index, before);
}

// PON_TEST: conv=thiscall args={0|1|2|3},{0|1|2|3|7} ret=int seeds=256 use=chainV execute=0x000DAA3D
template <> PON_FUNC(0x000DAD25) BOOL CChain<CAudioManVoiceBack>::swap(s32 a, s32 b) {
    return NP3ChainImpl::swap(this, a, b);
}

// PON_TEST: conv=thiscall args=ptr,ptr,{1|0|-1},{-1|-1|0|2|9} ret=int seeds=256 use=chainV execute=0x000DAA3D
// PON_TEST: stub=0x000E0711:{0|0|0|1}
template <> PON_FUNC(0x000DAE4C) BOOL CChain<CAudioManVoiceBack>::find(const CAudioManVoiceBack* key, CChainLink<CAudioManVoiceBack>** out, s32 direction, s32 start) {
    return NP3ChainImpl::find(this, key, out, direction, start);
}

// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=int seeds=256 use=chainV use=otherV
// PON_TEST: execute=0x000DAFC1,0x00013833,0x000DAA3D,0x000DAFDA
// PON_TEST: stub=0x000E0711:{1|1|1|0}
template <> PON_FUNC(0x000DAEE5) BOOL CChain<CAudioManVoiceBack>::operator==(const CChain<CAudioManVoiceBack>& other) const {
    return NP3ChainImpl::equals(this, other);
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000108:{0|4|0x10} poke=0x4F000120:{0|0x4F800100}
template <> PON_FUNC(0x000DAFC1) u32 CChain<CAudioManVoiceBack>::getCapacity() const {
    return NP3ChainImpl::getCapacity(this);
}

// PON_TEST: conv=thiscall args={0|1|2|3|9} ret=int use=chainV execute=0x000DAA3D
template <> PON_FUNC(0x000DAFDA) s32 CChain<CAudioManVoiceBack>::getNext(s32 index) const {
    return NP3ChainImpl::getNext(this, index);
}

// PON_TEST: conv=thiscall args={0|1|4|0x100} ret=int use=instance use=getinst poke=0x4F000104:{0|1}
// PON_TEST: stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
template <> PON_FUNC(0x000DB00D) BOOL CChain<CAudioManVoiceBack>::allocateLinks(u32 count) {
    return NP3ChainImpl::allocateLinks(this, count);
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100}
template <> PON_FUNC(0x000DB072) void NP3New<CChainLink<CAudioManVoiceBack> >(CChainLink<CAudioManVoiceBack>*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CChainLink_VoiceBack_Ctor_000DB12C, (void*)&CChainLink_VoiceBack_Dtor_000D8FDD);
}

// PON_TEST: conv=thiscall args={0|2|4|-1},ptr ret=int use=chainPS execute=0x000DB185
template <> PON_FUNC(0x000DB151) BOOL CChain<CAudioManPlayStateBack>::get(u32 index, CAudioManPlayStateBack** out) const {
    return NP3ChainImpl::get(this, index, out);
}

// PON_TEST: conv=thiscall args={0|3|4|5|9|-1},ptr ret=int use=chainPS
// PON_TEST: poke=0x4F000120:{0|0x4F800100|0x4F800100} poke=0x4F800108:{2|8} poke=0x4F800128:0x4E800000
template <> PON_FUNC(0x000DB185) BOOL CChain<CAudioManPlayStateBack>::getLink(u32 index, CChainLink<CAudioManPlayStateBack>** out) const {
    return NP3ChainImpl::getLink(this, index, out);
}

// PON_TEST: conv=thiscall args={0|3|9} ret=ptr
template <> PON_FUNC(0x000DB1BD) CAudioManPlayStateBack* CChain<CAudioManPlayStateBack>::getElement(u32 index) {
    return NP3ChainImpl::getElement(this, index);
}

// PON_TEST: conv=thiscall args={0|3|4|5|9|-1} ret=ptr use=chainPS
// PON_TEST: poke=0x4F000120:{0|0x4F800100|0x4F800100} poke=0x4F800108:{2|8} poke=0x4F800128:0x4E800000
// PON_TEST: poke=0x4F800120:{0|0x4F900100} poke=0x4F900108:{1|9} poke=0x4F900120:0 poke=0x4F900128:0x4E900000
template <> PON_FUNC(0x000DB1CC) CChainLink<CAudioManPlayStateBack>* CChain<CAudioManPlayStateBack>::getLinkFast(u32 index) const {
    return NP3ChainImpl::getLinkFast(this, index);
}

// PON_TEST: conv=thiscall args={-1|0|1|2|3|-1},{0|0x40100100} ret=int seeds=256 use=chainPS execute=0x000DB185
// PON_TEST: poke=0x40100100:0x00295338
template <> PON_FUNC(0x000DB1EF) BOOL CChain<CAudioManPlayStateBack>::remove(s32 index, CAudioManPlayStateBack* out) {
    return NP3ChainImpl::remove(this, index, out);
}

// PON_TEST: conv=thiscall args={0|1|2|3},{-1|0|1|2|3|7} ret=int seeds=256 use=chainPS execute=0x000DB185
template <> PON_FUNC(0x000DB321) BOOL CChain<CAudioManPlayStateBack>::move(s32 index, s32 before) {
    return NP3ChainImpl::move(this, index, before);
}

// PON_TEST: conv=thiscall args={0|1|2|3},{0|1|2|3|7} ret=int seeds=256 use=chainPS execute=0x000DB185
template <> PON_FUNC(0x000DB467) BOOL CChain<CAudioManPlayStateBack>::swap(s32 a, s32 b) {
    return NP3ChainImpl::swap(this, a, b);
}

// PON_TEST: conv=thiscall args=ptr,ptr,{1|0|-1},{-1|-1|0|2|9} ret=int seeds=256 use=chainPS execute=0x000DB185
// PON_TEST: stub=0x000EB872:{0|0|0|1}
template <> PON_FUNC(0x000DB58E) BOOL CChain<CAudioManPlayStateBack>::find(const CAudioManPlayStateBack* key, CChainLink<CAudioManPlayStateBack>** out, s32 direction, s32 start) {
    return NP3ChainImpl::find(this, key, out, direction, start);
}

// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=int seeds=256 use=chainPS use=otherPS
// PON_TEST: execute=0x000DB703,0x00013833,0x000DB185,0x000DB71C
// PON_TEST: stub=0x000EB872:{1|1|1|0}
template <> PON_FUNC(0x000DB627) BOOL CChain<CAudioManPlayStateBack>::operator==(const CChain<CAudioManPlayStateBack>& other) const {
    return NP3ChainImpl::equals(this, other);
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000108:{0|4|0x10} poke=0x4F000120:{0|0x4F800100}
template <> PON_FUNC(0x000DB703) u32 CChain<CAudioManPlayStateBack>::getCapacity() const {
    return NP3ChainImpl::getCapacity(this);
}

// PON_TEST: conv=thiscall args={0|1|2|3|9} ret=int use=chainPS execute=0x000DB185
template <> PON_FUNC(0x000DB71C) s32 CChain<CAudioManPlayStateBack>::getNext(s32 index) const {
    return NP3ChainImpl::getNext(this, index);
}

// PON_TEST: conv=thiscall args={0|1|4|0x100} ret=int use=instance use=getinst poke=0x4F000104:{0|1}
// PON_TEST: stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
template <> PON_FUNC(0x000DB74F) BOOL CChain<CAudioManPlayStateBack>::allocateLinks(u32 count) {
    return NP3ChainImpl::allocateLinks(this, count);
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100}
template <> PON_FUNC(0x000DB7B1) void NP3New<CChainLink<CAudioManPlayStateBack> >(CChainLink<CAudioManPlayStateBack>*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CChainLink_PlayStateBack_Ctor_000DB85C, (void*)&CChainLink_PlayStateBack_Dtor_000D9093);
}

// PON_TEST: conv=thiscall args={0|2|4|-1},ptr ret=int use=chainRB execute=0x000DB8B5
template <> PON_FUNC(0x000DB881) BOOL CChain<CDiskManRequestBack>::get(u32 index, CDiskManRequestBack** out) const {
    return NP3ChainImpl::get(this, index, out);
}

// PON_TEST: conv=thiscall args={0|3|4|5|9|-1},ptr ret=int use=chainRB
// PON_TEST: poke=0x4F000120:{0|0x4F800100|0x4F800100} poke=0x4F800108:{2|8} poke=0x4F800128:0x4E800000
template <> PON_FUNC(0x000DB8B5) BOOL CChain<CDiskManRequestBack>::getLink(u32 index, CChainLink<CDiskManRequestBack>** out) const {
    return NP3ChainImpl::getLink(this, index, out);
}

// PON_TEST: conv=thiscall args={0|3|9} ret=ptr
template <> PON_FUNC(0x000DB8ED) CDiskManRequestBack* CChain<CDiskManRequestBack>::getElement(u32 index) {
    return NP3ChainImpl::getElement(this, index);
}

// PON_TEST: conv=thiscall args={0|3|4|5|9|-1} ret=ptr use=chainRB
// PON_TEST: poke=0x4F000120:{0|0x4F800100|0x4F800100} poke=0x4F800108:{2|8} poke=0x4F800128:0x4E800000
// PON_TEST: poke=0x4F800120:{0|0x4F900100} poke=0x4F900108:{1|9} poke=0x4F900120:0 poke=0x4F900128:0x4E900000
template <> PON_FUNC(0x000DB8FC) CChainLink<CDiskManRequestBack>* CChain<CDiskManRequestBack>::getLinkFast(u32 index) const {
    return NP3ChainImpl::getLinkFast(this, index);
}

// PON_TEST: conv=thiscall args={-1|0|1|2|3|-1},{0|0x40100100} ret=int seeds=256 use=chainRB execute=0x000DB8B5
// PON_TEST: poke=0x40100100:0x0029D01C
template <> PON_FUNC(0x000DB91F) BOOL CChain<CDiskManRequestBack>::remove(s32 index, CDiskManRequestBack* out) {
    return NP3ChainImpl::remove(this, index, out);
}

// PON_TEST: conv=thiscall args={0|1|2|3},{-1|0|1|2|3|7} ret=int seeds=256 use=chainRB execute=0x000DB8B5
template <> PON_FUNC(0x000DBA51) BOOL CChain<CDiskManRequestBack>::move(s32 index, s32 before) {
    return NP3ChainImpl::move(this, index, before);
}

// PON_TEST: conv=thiscall args={0|1|2|3},{0|1|2|3|7} ret=int seeds=256 use=chainRB execute=0x000DB8B5
template <> PON_FUNC(0x000DBB97) BOOL CChain<CDiskManRequestBack>::swap(s32 a, s32 b) {
    return NP3ChainImpl::swap(this, a, b);
}

// PON_TEST: conv=thiscall args=ptr,ptr,{1|0|-1},{-1|-1|0|2|9} ret=int seeds=256 use=chainRB execute=0x000DB8B5
// PON_TEST: stub=0x000F3D25:{0|0|0|1}
template <> PON_FUNC(0x000DBCBE) BOOL CChain<CDiskManRequestBack>::find(const CDiskManRequestBack* key, CChainLink<CDiskManRequestBack>** out, s32 direction, s32 start) {
    return NP3ChainImpl::find(this, key, out, direction, start);
}

// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=int seeds=256 use=chainRB use=otherRB
// PON_TEST: execute=0x000DBE33,0x00013833,0x000DB8B5,0x000DBE4C
// PON_TEST: stub=0x000F3D25:{1|1|1|0}
template <> PON_FUNC(0x000DBD57) BOOL CChain<CDiskManRequestBack>::operator==(const CChain<CDiskManRequestBack>& other) const {
    return NP3ChainImpl::equals(this, other);
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000108:{0|4|0x10} poke=0x4F000120:{0|0x4F800100}
template <> PON_FUNC(0x000DBE33) u32 CChain<CDiskManRequestBack>::getCapacity() const {
    return NP3ChainImpl::getCapacity(this);
}

// PON_TEST: conv=thiscall args={0|1|2|3|9} ret=int use=chainRB execute=0x000DB8B5
template <> PON_FUNC(0x000DBE4C) s32 CChain<CDiskManRequestBack>::getNext(s32 index) const {
    return NP3ChainImpl::getNext(this, index);
}

// PON_TEST: conv=thiscall args={0|1|4|0x100} ret=int use=instance use=getinst poke=0x4F000104:{0|1}
// PON_TEST: stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
template <> PON_FUNC(0x000DBE7F) BOOL CChain<CDiskManRequestBack>::allocateLinks(u32 count) {
    return NP3ChainImpl::allocateLinks(this, count);
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100}
template <> PON_FUNC(0x000DBEE1) void NP3New<CChainLink<CDiskManRequestBack> >(CChainLink<CDiskManRequestBack>*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CChainLink_DiskManRequestBack_Ctor_000DBF8C, (void*)&CChainLink_DiskManRequestBack_Dtor_000D9149);
}

// vftable slot 0.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4} poke=0x4F000100:0x00292C14
template <> PON_FUNC(0x000DBFA6) void* CChain<CAudioManWaveBack>::vectorDeletingDestructor(u32 flags) {
    return NP3ChainImpl::vectorDeletingDestructor(this, flags, (void*)&CChain_WaveBack_Dtor_000DA2CE);
}

// vftable slot 0.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4} poke=0x4F000100:0x00292C54
template <> PON_FUNC(0x000DBFF7) void* CChain<CAudioManVoiceBack>::vectorDeletingDestructor(u32 flags) {
    return NP3ChainImpl::vectorDeletingDestructor(this, flags, (void*)&CChain_VoiceBack_Dtor_000DA9FE);
}

// vftable slot 0.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4} poke=0x4F000100:0x00292C94
template <> PON_FUNC(0x000DC048) void* CChain<CAudioManPlayStateBack>::vectorDeletingDestructor(u32 flags) {
    return NP3ChainImpl::vectorDeletingDestructor(this, flags, (void*)&CChain_PlayStateBack_Dtor_000DB146);
}

// vftable slot 0.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4} poke=0x4F000100:0x00292CD4
template <> PON_FUNC(0x000DC099) void* CChain<CDiskManRequestBack>::vectorDeletingDestructor(u32 flags) {
    return NP3ChainImpl::vectorDeletingDestructor(this, flags, (void*)&CChain_DiskManRequestBack_Dtor_000DB876);
}

// ==== CAudioManBack (3/4) ==========================================================================

// Sends the queued packets (send) and, with `receive`, handles the front
// end's packets; 200 ms without any make the back end idle (the performance
// pauses), the next packet wakes it.
// PON_TEST: conv=thiscall args={0|1},{0|1|1} ret=int seeds=256 use=back poke=0x4F000108:{0|1}
// PON_TEST: poke=0x4F00010C:{1000|1000|0} stub=0x000F064A:{1200|1201|1199|5000|1000}
// PON_TEST: stub=0x000EDFBA:{0|1|1|1} out=0x000EDFBA:0:{0|1|1} stub=0x000D96A3:{0|1|1}
PON_FUNC(0x000DC0EA) BOOL CAudioManBack::updateCourier(BOOL send, BOOL receive) {
    BOOL pending = FALSE;
    u32 now = g_np3Ticker_0030ACE4.getTime();
    if (!m_courier.update(&pending, send)) {
        RimTrace("CAudioManBack::updateCourier():  Failed to update courier!\n");
        return FALSE;
    }
    if (receive == TRUE) {
        if (pending == TRUE) {
            m_lastPacketTime = now;
            if (m_idle == TRUE)
                clearIdle();
            if (!receivePackets()) {
                RimTrace("CAudioManBack::updateCourier():  Failed to receive packets!\n");
                return FALSE;
            }
        } else if (m_idle == 0 && now - m_lastPacketTime > 200) {
            setIdle();
        }
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=ptr use=otherW
// PON_TEST: execute=0x00013833,0x000DA8A4,0x000DA30D,0x000DA2D9 poke=0x4F800104:{0|1|1}
// PON_TEST: stub=0x000DC1ED:{0|1|1} poke=0x4F800100:0x00292C14 poke=0x4F000100:0x00292C14
template <> PON_FUNC(0x000DC173) CChain<CAudioManWaveBack>& CChain<CAudioManWaveBack>::operator=(const CChain<CAudioManWaveBack>& other) {
    return NP3ChainImpl::assign(this, other);
}

// PON_TEST: conv=thiscall args={1|2|4},{0|2|-2},ptr,ptr ret=int use=chainW poke=0x4F000104:{0|0|1}
// PON_TEST: stub=0x000DA8D7:{0|1|1}
template <> PON_FUNC(0x000DC1ED) BOOL CChain<CAudioManWaveBack>::setup(u32 count, u32 growBy, Compare less, Compare greater) {
    return NP3ChainImpl::setup(this, count, growBy, less, greater);
}

// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=ptr use=otherV
// PON_TEST: execute=0x00013833,0x000DAFDA,0x000DAA3D,0x000DAA09 poke=0x4F800104:{0|1|1}
// PON_TEST: stub=0x000DC324:{0|1|1} poke=0x4F800100:0x00292C54 poke=0x4F000100:0x00292C54
template <> PON_FUNC(0x000DC2AA) CChain<CAudioManVoiceBack>& CChain<CAudioManVoiceBack>::operator=(const CChain<CAudioManVoiceBack>& other) {
    return NP3ChainImpl::assign(this, other);
}

// PON_TEST: conv=thiscall args={1|2|4},{0|2|-2},ptr,ptr ret=int use=chainV poke=0x4F000104:{0|0|1}
// PON_TEST: stub=0x000DB00D:{0|1|1}
template <> PON_FUNC(0x000DC324) BOOL CChain<CAudioManVoiceBack>::setup(u32 count, u32 growBy, Compare less, Compare greater) {
    return NP3ChainImpl::setup(this, count, growBy, less, greater);
}

// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=ptr use=otherPS
// PON_TEST: execute=0x00013833,0x000DB71C,0x000DB185,0x000DB151 poke=0x4F800104:{0|1|1}
// PON_TEST: stub=0x000DC464:{0|1|1} poke=0x4F800100:0x00292C94 poke=0x4F000100:0x00292C94
template <> PON_FUNC(0x000DC3EA) CChain<CAudioManPlayStateBack>& CChain<CAudioManPlayStateBack>::operator=(const CChain<CAudioManPlayStateBack>& other) {
    return NP3ChainImpl::assign(this, other);
}

// PON_TEST: conv=thiscall args={1|2|4},{0|2|-2},ptr,ptr ret=int use=chainPS poke=0x4F000104:{0|0|1}
// PON_TEST: stub=0x000DB74F:{0|1|1}
template <> PON_FUNC(0x000DC464) BOOL CChain<CAudioManPlayStateBack>::setup(u32 count, u32 growBy, Compare less, Compare greater) {
    return NP3ChainImpl::setup(this, count, growBy, less, greater);
}

// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=ptr use=otherRB
// PON_TEST: execute=0x00013833,0x000DBE4C,0x000DB8B5,0x000DB881 poke=0x4F800104:{0|1|1}
// PON_TEST: stub=0x000DC59B:{0|1|1} poke=0x4F800100:0x00292CD4 poke=0x4F000100:0x00292CD4
template <> PON_FUNC(0x000DC521) CChain<CDiskManRequestBack>& CChain<CDiskManRequestBack>::operator=(const CChain<CDiskManRequestBack>& other) {
    return NP3ChainImpl::assign(this, other);
}

// PON_TEST: conv=thiscall args={1|2|4},{0|2|-2},ptr,ptr ret=int use=chainRB poke=0x4F000104:{0|0|1}
// PON_TEST: stub=0x000DBE7F:{0|1|1}
template <> PON_FUNC(0x000DC59B) BOOL CChain<CDiskManRequestBack>::setup(u32 count, u32 growBy, Compare less, Compare greater) {
    return NP3ChainImpl::setup(this, count, growBy, less, greater);
}

// Handles the courier (receiving), lets DirectSound work, updates the bank and
// the performance, then sends the courier's packets.
// PON_TEST: conv=thiscall ret=int use=back poke=0x4F000104:{0|1|1|1|1}
// PON_TEST: stub=0x000DC0EA:{0|1|1|1|1|1|0|1} stub=0x000DE83D:{0|1|1} stub=0x000DF6E5:{0|1|1}
PON_FUNC(0x000DC658) BOOL CAudioManBack::update() {
    if (!m_isSetup)
        return FALSE;
    g_np3Ticker_0030ACE4.update();
    if (updateCourier(FALSE, TRUE)) {
        DirectSoundDoWork();
        if (!CSingleton<CAudioManBankBack>::getInstance()->update()) {
            RimTrace("CAudioManFront::update():  Failed to update Bank!\n");
            return FALSE;
        }
        if (!CSingleton<CAudioManPerformanceBack>::getInstance()->update()) {
            RimTrace("CAudioManFront::update():  Failed to update Performance!\n");
            return FALSE;
        }
        if (updateCourier(TRUE, TRUE))
            return TRUE;
    }
    RimTrace("CAudioManBack::update():  Failed to update courier!\n");
    return FALSE;
}

// vftable slot 7.
// PON_TEST: conv=thiscall args={0x40000100|0x4E000040},{-1|-1|0|2|3|9},{0|0x40200100} ret=int seeds=256 use=chainW
// PON_TEST: stub=0x000DC811:{0|1|1|1} stub=0x00015BAC:{0|1|1|1} out=0x00015BAC:0:{0x4E0000D0|0x4E0000D0|0x4E000104}
// PON_TEST: execute=0x000DA30D poke=0x4E000104:5 poke=0x4E000108:{0|0x4E000034} poke=0x4E00010C:{0|0x4E000068}
// PON_TEST: stub=0x000DC7F3:{0|1|1|1}
template <> PON_FUNC(0x000DC6D8) BOOL CChain<CAudioManWaveBack>::add(const CAudioManWaveBack* data, s32 before, s32* outIndex) {
    return NP3ChainImpl::add(this, data, before, outIndex);
}

// m_data = data, then TRUE when they compare equal (the payload's operator=
// and operator== are virtual).
// PON_TEST: conv=thiscall args=ptr ret=int poke=0x4F00010C:0x00297450 stub=0x000E28B9:{0|1}
template <> PON_FUNC(0x000DC7F3) BOOL CChainLink<CAudioManWaveBack>::setData(const CAudioManWaveBack& data) {
    return NP3ChainImpl::linkSetData(this, data);
}

// PON_TEST: conv=thiscall ret=int seeds=256 use=chainW poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F00010C:{4|4|3|6} poke=0x4F00011C:{0|2|2|2} poke=0x4F000120:{0|0|0x4F800100}
// PON_TEST: execute=0x000DA88B stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
// PON_TEST: out=0x000DC907:0:0x4F900100 stub=0x000DC1ED:{0|1|1} poke=0x4F80011C:{0|2}
// PON_TEST: poke=0x4F800104:1 poke=0x4F800108:2 poke=0x4F80010C:2 poke=0x4F800124:0x4F000100 poke=0x4F800120:0
// PON_TEST: poke=0x4F900108:{0|2} poke=0x4F900128:0x4E900000
template <> PON_FUNC(0x000DC811) BOOL CChain<CAudioManWaveBack>::grow() {
    return NP3ChainImpl::grow(this);
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100}
template <> PON_FUNC(0x000DC907) void NP3New<CChain<CAudioManWaveBack> >(CChain<CAudioManWaveBack>*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CChain_WaveBack_Ctor_000DC9A6, (void*)&CChain_WaveBack_Dtor_000DA2CE);
}

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000DC9A6) CChain<CAudioManWaveBack>::CChain() {
    NP3ChainImpl::construct(this);
}

// vftable slot 7.
// PON_TEST: conv=thiscall args={0x40000100|0x4E000108},{-1|-1|0|2|3|9},{0|0x40200100} ret=int seeds=256 use=chainV
// PON_TEST: stub=0x000DCAF0:{0|1|1|1} stub=0x00015BAC:{0|1|1|1} out=0x00015BAC:0:{0x4E0003F0|0x4E0003F0|0x4E0004EC}
// PON_TEST: execute=0x000DAA3D poke=0x4E0004EC:5 poke=0x4E0004F0:{0|0x4E0000FC} poke=0x4E0004F4:{0|0x4E0001F8}
// PON_TEST: stub=0x000DCDD8:{0|1|1|1}
template <> PON_FUNC(0x000DC9D5) BOOL CChain<CAudioManVoiceBack>::add(const CAudioManVoiceBack* data, s32 before, s32* outIndex) {
    return NP3ChainImpl::add(this, data, before, outIndex);
}

// PON_TEST: conv=thiscall ret=int seeds=256 use=chainV poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F00010C:{4|4|3|6} poke=0x4F00011C:{0|2|2|2} poke=0x4F000120:{0|0|0x4F800100}
// PON_TEST: execute=0x000DAFC1 stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
// PON_TEST: out=0x000DCBEF:0:0x4F900100 stub=0x000DC324:{0|1|1} poke=0x4F80011C:{0|2}
// PON_TEST: poke=0x4F800104:1 poke=0x4F800108:2 poke=0x4F80010C:2 poke=0x4F800124:0x4F000100 poke=0x4F800120:0
// PON_TEST: poke=0x4F900108:{0|2} poke=0x4F900128:0x4E900000
template <> PON_FUNC(0x000DCAF0) BOOL CChain<CAudioManVoiceBack>::grow() {
    return NP3ChainImpl::grow(this);
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100}
template <> PON_FUNC(0x000DCBEF) void NP3New<CChain<CAudioManVoiceBack> >(CChain<CAudioManVoiceBack>*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CChain_VoiceBack_Ctor_000DCC8E, (void*)&CChain_VoiceBack_Dtor_000DA9FE);
}

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000DCC8E) CChain<CAudioManVoiceBack>::CChain() {
    NP3ChainImpl::construct(this);
}

// vftable slot 7.
// PON_TEST: conv=thiscall args={0x40000100|0x4E000038},{-1|-1|0|2|3|9},{0|0x40200100} ret=int seeds=256 use=chainPS
// PON_TEST: stub=0x000DCDF6:{0|1|1|1} stub=0x00015BAC:{0|1|1|1} out=0x00015BAC:0:{0x4E0000B0|0x4E0000B0|0x4E0000DC}
// PON_TEST: execute=0x000DB185 poke=0x4E0000DC:5 poke=0x4E0000E0:{0|0x4E00002C} poke=0x4E0000E4:{0|0x4E000058}
// PON_TEST: stub=0x000DCDD8:{0|1|1|1}
template <> PON_FUNC(0x000DCCBD) BOOL CChain<CAudioManPlayStateBack>::add(const CAudioManPlayStateBack* data, s32 before, s32* outIndex) {
    return NP3ChainImpl::add(this, data, before, outIndex);
}

// m_data = data, then TRUE when they compare equal (the payload's operator=
// and operator== are virtual).
// PON_TEST: conv=thiscall args=ptr ret=int poke=0x4F00010C:0x00295338 stub=0x000EB872:{0|1}
template <> PON_FUNC(0x000DCDD8) BOOL CChainLink<CAudioManPlayStateBack>::setData(const CAudioManPlayStateBack& data) {
    return NP3ChainImpl::linkSetData(this, data);
}

// PON_TEST: conv=thiscall ret=int seeds=256 use=chainPS poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F00010C:{4|4|3|6} poke=0x4F00011C:{0|2|2|2} poke=0x4F000120:{0|0|0x4F800100}
// PON_TEST: execute=0x000DB703 stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
// PON_TEST: out=0x000DCEEC:0:0x4F900100 stub=0x000DC464:{0|1|1} poke=0x4F80011C:{0|2}
// PON_TEST: poke=0x4F800104:1 poke=0x4F800108:2 poke=0x4F80010C:2 poke=0x4F800124:0x4F000100 poke=0x4F800120:0
// PON_TEST: poke=0x4F900108:{0|2} poke=0x4F900128:0x4E900000
template <> PON_FUNC(0x000DCDF6) BOOL CChain<CAudioManPlayStateBack>::grow() {
    return NP3ChainImpl::grow(this);
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100}
template <> PON_FUNC(0x000DCEEC) void NP3New<CChain<CAudioManPlayStateBack> >(CChain<CAudioManPlayStateBack>*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CChain_PlayStateBack_Ctor_000DCF8B, (void*)&CChain_PlayStateBack_Dtor_000DB146);
}

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000DCF8B) CChain<CAudioManPlayStateBack>::CChain() {
    NP3ChainImpl::construct(this);
}

// vftable slot 7.
// PON_TEST: conv=thiscall args={0x40000100|0x4E000058},{-1|-1|0|2|3|9},{0|0x40200100} ret=int seeds=256 use=chainRB
// PON_TEST: stub=0x000DD0F3:{0|1|1|1} stub=0x00015BAC:{0|1|1|1} out=0x00015BAC:0:{0x4E000130|0x4E000130|0x4E00017C}
// PON_TEST: execute=0x000DB8B5 poke=0x4E00017C:5 poke=0x4E000180:{0|0x4E00004C} poke=0x4E000184:{0|0x4E000098}
// PON_TEST: stub=0x000DD0D5:{0|1|1|1}
template <> PON_FUNC(0x000DCFBA) BOOL CChain<CDiskManRequestBack>::add(const CDiskManRequestBack* data, s32 before, s32* outIndex) {
    return NP3ChainImpl::add(this, data, before, outIndex);
}

// m_data = data, then TRUE when they compare equal (the payload's operator=
// and operator== are virtual).
// PON_TEST: conv=thiscall args=ptr ret=int poke=0x4F00010C:0x0029D01C stub=0x000F3D25:{0|1}
template <> PON_FUNC(0x000DD0D5) BOOL CChainLink<CDiskManRequestBack>::setData(const CDiskManRequestBack& data) {
    return NP3ChainImpl::linkSetData(this, data);
}

// PON_TEST: conv=thiscall ret=int seeds=256 use=chainRB poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F00010C:{4|4|3|6} poke=0x4F00011C:{0|2|2|2} poke=0x4F000120:{0|0|0x4F800100}
// PON_TEST: execute=0x000DBE33 stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
// PON_TEST: out=0x000DD1E9:0:0x4F900100 stub=0x000DC59B:{0|1|1} poke=0x4F80011C:{0|2}
// PON_TEST: poke=0x4F800104:1 poke=0x4F800108:2 poke=0x4F80010C:2 poke=0x4F800124:0x4F000100 poke=0x4F800120:0
// PON_TEST: poke=0x4F900108:{0|2} poke=0x4F900128:0x4E900000
template <> PON_FUNC(0x000DD0F3) BOOL CChain<CDiskManRequestBack>::grow() {
    return NP3ChainImpl::grow(this);
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100}
template <> PON_FUNC(0x000DD1E9) void NP3New<CChain<CDiskManRequestBack> >(CChain<CDiskManRequestBack>*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CChain_DiskManRequestBack_Ctor_000DD288, (void*)&CChain_DiskManRequestBack_Dtor_000DB876);
}

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000DD288) CChain<CDiskManRequestBack>::CChain() {
    NP3ChainImpl::construct(this);
}

// ==== CAudioManBack (4/4) ==========================================================================

#define NP3_LINE "================================================================================\n"

// Sets the back end up for the front end of the same AUDIOMAN version: the
// courier (partner: the front end's), DirectSound and its DSP image, the bank
// and the performance; prints the configuration, tells the front end (notify
// packet 0) and runs one update. Any failure shuts the back end down again.
// PON_TEST: conv=thiscall args={0x6D|0x6D|0x6D|0x6C},ptr,{0x10000|0x8000},int,int,int,int,int,int,ptr ret=int seeds=256
// PON_TEST: use=back poke=0x4F000104:{0|0|0|0|0|0|1} stub=0x000EDA93:{0|1|1|1|1|1|1}
// PON_TEST: stub=0x0025A154:{-1|0|0|0|0|0} stub=0x000DA136:{0|1|1|1|1} stub=0x000DEA15:{0|1|1|1}
// PON_TEST: stub=0x000DFCE5:{0|1|1}
PON_FUNC(0x000DD2B7) BOOL CAudioManBack::setup(u32 version, const char* source, u32 courierSize, u32 numWaves,
                                               u32 num3D, u32 numMono, u32 numStereo, u32 numSurround,
                                               u32 numPlayStates, const char* dspImage) {
    BOOL ok = FALSE;
    if (m_isSetup == TRUE)
        return TRUE;
    if (version != VERSION) {
        RimTrace(NP3_LINE);
        RimTrace(NP3_LINE);
        RimTrace("CAudioManBack::setup():  AUDIOMAN version mismatch (Front:  %i, Back:  %i)!\n", version, VERSION);
        RimTrace("\t\t\t\t\t\t   Please get latest Z:\\M3\\Code\\NoisePilot3\\!\n");
        RimTrace(NP3_LINE);
        RimTrace(NP3_LINE);
        return FALSE;
    }
    // The partner is the front end's courier (CAudioManFront +0x10).
    CCourier* partner = (CCourier*)((u8*)CSingleton<CAudioManFront>::getInstance() + 0x10);
    const char* failure;
    if (!m_courier.setup(3, courierSize, partner)) {
        failure = "CAudioManBack::setup():  Failed to setup courier!\n";
    } else if (DirectSoundCreate(NULL, &m_directSound, NULL) < 0) {
        failure = "CAudioManBack::setup():  Failed to create DirectSound!\n";
    } else {
        DirectSoundUseFullHRTF();
        if (!downloadDSPImage(dspImage)) {
            failure = "CAudioManBack::setup():  Failed to download DSP image!\n";
        } else if (!CSingleton<CAudioManBankBack>::getInstance()->setup(source, numWaves, num3D, numMono, numStereo,
                                                                         numSurround)) {
            failure = "CAudioManBack::setup():  Failed to setup Bank!\n";
        } else if (!CSingleton<CAudioManPerformanceBack>::getInstance()->setup(numPlayStates)) {
            failure = "CAudioManBack::setup():  Failed to setup Performance!\n";
        } else {
            m_idle = 0;
            m_lastPacketTime = 0;
            RimTrace("\n=====================================================\n");
            RimTrace("AUDIOMAN for %s (%s)\n", "XBOX", "RELEASE");
            RimTrace("-----------------------------------------------------\n");
            RimTrace("Source filename:\n     %s\n", source);
            RimTrace("Courier buffer size:               %4i KB\n", courierSize >> 10);
            RimTrace("Number of Waves:                   %4i\n", numWaves);
            RimTrace("Number of 3D Voices:               %4i\n", num3D);
            RimTrace("Number of 2D mono Voices:          %4i\n", numMono);
            RimTrace("Number of 2D stereo Voices:        %4i\n", numStereo);
            RimTrace("Number of 2D surround Voices:      %4i\n", numSurround);
            RimTrace("Number of PlayStates:              %4i\n", numPlayStates);
            RimTrace("=====================================================\n\n");
            m_isSetup = TRUE;
            ok = TRUE;
            m_courier.enqueuePacketBegin(COMMAND_NOTIFY, 0);
            m_courier.enqueuePacketEnd();
            update();
            return ok;
        }
    }
    RimTrace(failure);
    shutdown();
    return ok;
}

// Every remaining member of the instances is emitted here (the generated
// functions in config/generated_functions.d/AudioManBack.tsv are validated
// from them).
template class CChainLink<CAudioManWaveBack>;
template class CChain<CAudioManWaveBack>;
template class CChainLink<CAudioManVoiceBack>;
template class CChain<CAudioManVoiceBack>;
template class CChainLink<CAudioManPlayStateBack>;
template class CChain<CAudioManPlayStateBack>;
template class CChainLink<CDiskManRequestBack>;
template class CChain<CDiskManRequestBack>;
