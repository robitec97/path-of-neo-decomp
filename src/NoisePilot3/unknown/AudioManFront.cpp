// AudioManFront.cpp - CAudioManConfig, CSingleton<CAudioManFront>,
// CAudioManFront, and the bank's and the performance's singleton helpers the
// linker placed here (0x000E9737-0x000EA6D8, between CAudioManBankFront's file
// and CAudioManPerformanceFront's). See AudioManFront.h.
#include "NoisePilot3/unknown/AudioManFront.h"

#include <pon/crt.h>

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/ChainImpl.h"
#include "NoisePilot3/unknown/AudioManBack.h"
#include "NoisePilot3/unknown/AudioManBankFront.h"
#include "NoisePilot3/unknown/AudioManPerformanceFront.h"
#include "NoisePilot3/unknown/DiskManFront.h"
#include "NoisePilot3/unknown/Sleeper.h"
#include "NoisePilot3/unknown/Ticker.h"
#include "unknown/RimTrace.h"

extern "C" char* strcpy(char* dst, const char* src);   // CRT 0x001FA1D0 (config/symbols.d/DiskManFile.tsv)

// ---- other translation units -------------------------------------------------------------
PON_REF(0x000C9996, &CAudioManConfig::setDspImageName);
PON_REF(0x000C99C2, &CAudioManConfig::setSampleWadName);
PON_REF(0x0030ACA8, &CSingleton<CAudioManFront>::s_instance);
PON_REF(0x0030ACE0, &CSingleton<CAudioManBankFront>::s_instance);
PON_REF(0x000E58ED, &CSingleton<CAudioManPerformanceFront>::create);
PON_REF(0x0030ACDC, &CSingleton<CAudioManPerformanceFront>::s_instance);
PON_REF(0x000DF1CD, &CSingleton<CAudioManBack>::create);
PON_REF(0x000DD2B7, &CAudioManBack::setup);
PON_REF(0x000DC658, &CAudioManBack::update);
PON_REF(0x000F4ECB, &CDiskManFront::update);
PON_REF(0x0030ACE4, &g_np3Ticker_0030ACE4);
PON_REF(0x000495C8, &CTicker::update);
PON_REF(0x000F0564, &CThread::setup);
PON_REF(0x000F0466, &CThread::shutdown);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);

// The bank's and the performance's methods this file calls.
PON_REF(0x000E8FEC, &CAudioManBankFront::captureWave);
PON_REF(0x000E63DD, &CAudioManBankFront::releaseWave);
PON_REF(0x000E7D22, &CAudioManBankFront::unloadAgedWaves);
PON_REF(0x000E641F, &CAudioManBankFront::batchWaveLoadBegin);
PON_REF(0x000E6453, &CAudioManBankFront::batchWaveLoadEnd);
PON_REF(0x000E415E, &CAudioManBankFront::removeWaveCallback);
PON_REF(0x000E4715, &CAudioManBankFront::setVoicePriority);
PON_REF(0x000E475F, &CAudioManBankFront::setVoiceGain);
PON_REF(0x000E47AD, &CAudioManBankFront::setVoicePitch);
PON_REF(0x000E47FB, &CAudioManBankFront::setVoiceReverbWetness);
PON_REF(0x000E4849, &CAudioManBankFront::setVoicePosition);
PON_REF(0x000E4893, &CAudioManBankFront::setVoiceMinMaxDistance);
PON_REF(0x000E48E9, &CAudioManBankFront::setVoiceDopplerFactor);
PON_REF(0x000E4937, &CAudioManBankFront::setVoiceChannelGains);
PON_REF(0x000E4656, &CAudioManBankFront::getIsEnoughVoicesFree);
PON_REF(0x000E6487, &CAudioManBankFront::captureVoice);
PON_REF(0x000E664C, &CAudioManBankFront::releaseVoice);
PON_REF(0x000E4198, &CAudioManBankFront::onWaveLoaded);
PON_REF(0x000E7DB8, &CAudioManBankFront::onWaveLoadingFailed);
PON_REF(0x000EA76E, &CAudioManPerformanceFront::getListener);
PON_REF(0x000EA7C7, &CAudioManPerformanceFront::setListener);
PON_REF(0x000EB39F, &CAudioManPerformanceFront::play);
PON_REF(0x000EA8C9, &CAudioManPerformanceFront::stop);
PON_REF(0x000EA8FB, &CAudioManPerformanceFront::pause);
PON_REF(0x000EA92D, &CAudioManPerformanceFront::resume);
PON_REF(0x000EAD78, &CAudioManPerformanceFront::rob);
PON_REF(0x000EAF4B, &CAudioManPerformanceFront::enqueue);
PON_REF(0x000EA988, &CAudioManPerformanceFront::dequeue);
PON_REF(0x000EA963, &CAudioManPerformanceFront::getQueuedWave);
PON_REF(0x000EAFF9, &CAudioManPerformanceFront::activateReverb);
PON_REF(0x000EB039, &CAudioManPerformanceFront::deactivateReverb);
PON_REF(0x000EB077, &CAudioManPerformanceFront::setReverbType);
PON_REF(0x000EB0B8, &CAudioManPerformanceFront::setReverbWetness);
PON_REF(0x000EB126, &CAudioManPerformanceFront::setIsUsingHeadphones);
PON_REF(0x000EA9BA, &CAudioManPerformanceFront::getIsSourceChangeAllowed);
PON_REF(0x000EA9C5, &CAudioManPerformanceFront::onPlaying);
PON_REF(0x000EA9FB, &CAudioManPerformanceFront::onStopped);
PON_REF(0x000EB167, &CAudioManPerformanceFront::onPlayingFailed);
PON_REF(0x000EAA2D, &CAudioManPerformanceFront::onLooped);
PON_REF(0x000EAA5F, &CAudioManPerformanceFront::onEnqueueFailed);
PON_REF(0x000EAA91, &CAudioManPerformanceFront::onPlayingQueued);
PON_REF(0x000EAAC3, &CAudioManPerformanceFront::onDequeued);
PON_REF(0x000EB367, &CAudioManPerformanceFront::update);
PON_REF(0x000EB646, &CAudioManPerformanceFront::setup);

// Set while the front end sets the back end up (DiskManBack.cpp).
extern u32 g_np3AudioStreaming_0030B6B8;
PON_REF(0x0030B6B8, &g_np3AudioStreaming_0030B6B8);

// The bank's constructor and destructor, passed to the eh vector iterators
// by address, and the out-of-line ~CSingleton<CAudioManFront>.
extern "C" void CAudioManBankFront_Ctor_000E84DB();
PON_REF(0x000E84DB, &CAudioManBankFront_Ctor_000E84DB);
extern "C" void CAudioManBankFront_Dtor_000E8540();
PON_REF(0x000E8540, &CAudioManBankFront_Dtor_000E8540);
void __thiscall CSingleton_AudioManFront_Dtor_000E98C7(void* self);
PON_REF(0x000E98C7, &CSingleton_AudioManFront_Dtor_000E98C7);

// One frame at 60 Hz, in microseconds (the update thread's period, and the
// wait for the back end).
#define AUDIOMAN_POLL_US 16666
// The update thread's priority (CThread::setup).
#define AUDIOMAN_THREAD_PRIORITY 1

// ---- test fixtures -----------------------------------------------------------------------
// "front": a CAudioManFront at `this` (set up or not, back end ready or not,
// frame count) with a courier and a thread; the bank's and the performance's
// instances with their real vftables, and the back end's.
// PON_FIXTURE front: poke=0x4F000100:0x00298C00 poke=0x4F000104:{0|1|1|1} poke=0x4F000108:{0|1|1}
// PON_FIXTURE front: poke=0x4F00010C:{0|7} poke=0x4F000110:0x0029AB18 poke=0x4F000154:0x0029B94C
// PON_FIXTURE front: poke=0x0030ACE0:0x40820100 poke=0x40820100:0x00298754 poke=0x0030ACDC:0x40840100
// PON_FIXTURE front: poke=0x40840100:0x00299F60 poke=0x0030ACD0:0x40850100 poke=0x40850100:0x002922A8
// "config": an audio manager configuration at 0x40100100 (DSP image "dsp",
// sample WAD "dat\a.wad", counts, frame rate 30, two space gains or none).
// PON_FIXTURE config: poke=0x40100100:0x00298BE8 poke=0x40100104:0x00707364 poke=0x40100164:0x8000
// PON_FIXTURE config: poke=0x40100168:0x40 poke=0x4010016C:8 poke=0x40100170:4 poke=0x40100174:2 poke=0x40100178:1
// PON_FIXTURE config: poke=0x4010017C:0x20 poke=0x40100180:0x5C746164 poke=0x40100184:0x61772E61 poke=0x40100188:0x00000064
// PON_FIXTURE config: poke=0x401001E0:0x41F00000 poke=0x401001E4:{0|0x40400100} poke=0x401001E8:{0|2}

// ==== CAudioManConfig ============================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000E9737) CAudioManConfig::CAudioManConfig() {
    m_dspImage[0] = '\0';
    m_courierSize = 0;
    m_numWaves = 0;
    m_num3DVoices = 0;
    m_num2DMonoVoices = 0;
    m_num2DStereoVoices = 0;
    m_num2DSurroundVoices = 0;
    m_numPlayStates = 0;
    m_sampleWad[0] = '\0';
    m_spaceGains = NULL;
    m_numSpaceGains = 0;
    m_E0 = 30.0f;
}

// The empty statement keeps clang from skipping the vptr store MSVC makes.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000E9785) CAudioManConfig::~CAudioManConfig() {
    ;
}

// PON_TEST: conv=thiscall args={0x40100100|0x4F000100} ret=ptr use=config
PON_FUNC(0x000E9790) CAudioManConfig& CAudioManConfig::operator=(const CAudioManConfig& other) {
    if (this != &other) {
        setDspImageName(other.m_dspImage);
        m_courierSize = other.m_courierSize;
        m_numWaves = other.m_numWaves;
        m_num3DVoices = other.m_num3DVoices;
        m_num2DMonoVoices = other.m_num2DMonoVoices;
        m_num2DStereoVoices = other.m_num2DStereoVoices;
        m_num2DSurroundVoices = other.m_num2DSurroundVoices;
        m_numPlayStates = other.m_numPlayStates;
        setSampleWadName(other.m_sampleWad);
        *(u32*)&m_E0 = *(const u32*)&other.m_E0;
        m_spaceGains = other.m_spaceGains;
        m_numSpaceGains = other.m_numSpaceGains;
    }
    return *this;
}

// The float compares unordered as unequal.
// PON_TEST: conv=thiscall args=0x40100100 ret=int seeds=512 use=config
// PON_TEST: poke=0x4F000104:{0x00707364|0x00707364|0x00707365} poke=0x4F000164:{0x8000|0x8000|0x8000|0x8001}
// PON_TEST: poke=0x4F000168:{0x40|0x40|0x40|0x41} poke=0x4F00016C:{8|8|8|9} poke=0x4F000170:{4|4|4|0}
// PON_TEST: poke=0x4F000174:{2|2|2|1} poke=0x4F000178:{1|1|1|0} poke=0x4F00017C:{0x20|0x20|0x20|0x21}
// PON_TEST: poke=0x4F000180:0x5C746164 poke=0x4F000184:{0x61772E61|0x61772E61|0x61772E62} poke=0x4F000188:0x00000064
// PON_TEST: poke=0x4F0001E0:{0x41F00000|0x41F00000|0x7FC00000|0x41F00001} poke=0x4F0001E4:{0|0|0x40400100}
// PON_TEST: poke=0x4F0001E8:{0|0|2} execute=0x001FA580
PON_FUNC(0x000E9808) BOOL CAudioManConfig::operator==(const CAudioManConfig& other) {
    if (m_courierSize == other.m_courierSize && strcmp(m_dspImage, other.m_dspImage) == 0 &&
        m_numWaves == other.m_numWaves && m_num3DVoices == other.m_num3DVoices &&
        m_num2DMonoVoices == other.m_num2DMonoVoices && m_num2DStereoVoices == other.m_num2DStereoVoices &&
        m_num2DSurroundVoices == other.m_num2DSurroundVoices && m_numPlayStates == other.m_numPlayStates &&
        strcmp(m_sampleWad, other.m_sampleWad) == 0 && m_E0 == other.m_E0 && m_spaceGains == other.m_spaceGains &&
        m_numSpaceGains == other.m_numSpaceGains)
        return TRUE;
    return FALSE;
}

// ==== CSingleton<CAudioManFront> ================================================================

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000E98B5) CSingleton<CAudioManFront>::CSingleton() {}

// 0x000E98C7: inline, so that ~CAudioManFront inlines it as MSVC did; its
// out-of-line copy is a generated function.
template <> inline __attribute__((used)) CSingleton<CAudioManFront>::~CSingleton() {
    ;
}

// Slot 0 of the CSingleton<CAudioManFront> vftable.
// PON_TEST: conv=thiscall args={0|1} ret=ptr poke=0x0030ACF4:0
template <> PON_FUNC(0x000E98D2) void* CSingleton<CAudioManFront>::scalarDeletingDestructor(u32 flags) {
    CSingleton_AudioManFront_Dtor_000E98C7(this);
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}

// ==== the bank's and the performance's singleton helpers ========================================

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x000E98EE) void NP3New<CAudioManBankFront>(CAudioManBankFront*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CAudioManBankFront_Ctor_000E84DB, (void*)&CAudioManBankFront_Dtor_000E8540);
}

// Slot 0 of the CAudioManBankFront vftable: `delete[]` of a bank array
// (flags & 2) or `delete` of one bank, the destructor called out of line.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4} poke=0x0030ACF4:0
PON_FUNC(0x000E999C) void* CAudioManBankFront::vectorDeletingDestructor(u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)this - 1;
        eh_vector_destructor_iterator_001F92F8(this, sizeof(CAudioManBankFront), *cookie,
                                               (void*)&CAudioManBankFront_Dtor_000E8540);
        if (flags & 1)
            CHeapBase::operator delete[](cookie);
        return cookie;
    }
    this->CAudioManBankFront::~CAudioManBankFront();
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}

// ==== CAudioManFront (1/2) ======================================================================

// The constructor clears the first byte of 0x60 file names, 0x60 bytes apart
// (the name length as the count): 4 inside the object, the rest past its end.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000E9A06) CAudioManFront::CAudioManFront() {
    m_isSetup = 0;
    m_backEndReady = 0;
    m_frame = 0;
    m_80 = 0.0f;
    m_memoryUsed = 0;
    u8* name = (u8*)m_filenames;
    for (u32 i = AUDIOMAN_MAX_FILENAME; i != 0; i--, name += AUDIOMAN_MAX_FILENAME)
        *name = 0;
}

// PON_TEST: ret=int poke=0x0030ACE0:{0|0x40800100}
template <> PON_FUNC(0x000E9A77) BOOL CSingleton<CAudioManBankFront>::destroy() {
    if (s_instance)
        NP3Delete(s_instance, FALSE);
    return TRUE;
}

// PON_TEST: ret=int poke=0x0030ACDC:{0|0x40800100}
template <> PON_FUNC(0x000E9A92) BOOL CSingleton<CAudioManPerformanceFront>::destroy() {
    if (s_instance)
        NP3Delete(s_instance, FALSE);
    return TRUE;
}

// PON_TEST: ret=int poke=0x0030ACD0:{0|0x40800100}
template <> PON_FUNC(0x000E9AAD) BOOL CSingleton<CAudioManBack>::destroy() {
    if (s_instance)
        NP3Delete(s_instance, FALSE);
    return TRUE;
}

// PON_TEST: ret=int poke=0x0030ACE0:{0|0x40800100}
template <> PON_FUNC(0x000E9AC8) BOOL CSingleton<CAudioManBankFront>::create() {
    if (!s_instance)
        NP3New(s_instance, 0);
    return TRUE;
}

// Sends a source file name (system command 1: index, name, flags). The
// second check was meant for the bank but asks the performance again.
// PON_TEST: conv=thiscall args={0|1|3},{0x40200100|0x40300100},int ret=int use=front
// PON_TEST: poke=0x40200100:0x5C746164 poke=0x40200104:0x61772E62 poke=0x40200108:0x00000064
// PON_TEST: poke=0x40300100:0x65656565 poke=0x40300104:0x65656565 poke=0x40300108:0x65656565 poke=0x4030010C:0x65656565
// PON_TEST: poke=0x40300110:0x65656565 poke=0x40300114:0x65656565 poke=0x40300118:0x65656565 poke=0x4030011C:0x65656565
// PON_TEST: poke=0x40300120:0x65656565 poke=0x40300124:0x65656565 poke=0x40300128:0x65656565 poke=0x4030012C:0x65656565
// PON_TEST: poke=0x40300130:0x65656565 poke=0x40300134:0x65656565 poke=0x40300138:0x65656565 poke=0x4030013C:0x65656565
// PON_TEST: poke=0x40300140:0x65656565 poke=0x40300144:0x65656565 poke=0x40300148:0x65656565 poke=0x4030014C:0x65656565
// PON_TEST: poke=0x40300150:0x65656565 poke=0x40300154:0x65656565 poke=0x40300158:{0x65656565|0x00656565}
// PON_TEST: poke=0x4030015C:{0x65656565|0} poke=0x40300160:0 stub=0x000EA9BA:{0|1|1|1|1} execute=0x001FA1D0
PON_FUNC(0x000E9AE3) BOOL CAudioManFront::setFilenameSource(u32 index, const char* name, u32 flags) {
    if (strlen(name) >= AUDIOMAN_MAX_FILENAME) {
        RimTrace("CAudioManFront::setFilenameSource():  Filename %s is too long!\n", name);
        return FALSE;
    }
    if (!CAudioManPerformanceFront::getInstance()->getIsSourceChangeAllowed(index)) {
        RimTrace("CAudioManFront::setFilenameSource():  Performance will not allow source filename to change at this time!\n");
        return FALSE;
    }
    if (!CAudioManPerformanceFront::getInstance()->getIsSourceChangeAllowed(index)) {
        RimTrace("CAudioManFront::setFilenameSource():  Bank will not allow source filename to change at this time!\n");
        return FALSE;
    }
    char* filename = m_filenames[index];
    memset(filename, 0, AUDIOMAN_MAX_FILENAME);
    strcpy(filename, name);
    m_courier.enqueuePacketBegin(AUDIOMAN_CMD_SYSTEM, 1);
    m_courier.enqueuePacketDataU32(index);
    m_courier.enqueuePacketData(filename, AUDIOMAN_MAX_FILENAME);
    m_courier.enqueuePacketDataU32(flags);
    m_courier.enqueuePacketEnd();
    return TRUE;
}

// ---- requests forwarded to the bank (when set up) ----------------------------------------------

// PON_TEST: conv=thiscall args=int,int,int,int,int,int,int,int,int,int,int,int,int,int,int ret=int use=front
PON_FUNC(0x000E9BB0) BOOL CAudioManFront::captureWave(u32 sample, u32 file, u32 offset, BOOL streaming, BOOL looping,
                                                      BOOL queueable, BOOL budgeted, BOOL priority9, BOOL priority10,
                                                      BOOL priorityUp, void* callback, u32 user1, u32 user2,
                                                      s32* outWave, s32* outCallback) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManBankFront::getInstance()->captureWave(sample, file, offset, streaming, looping, queueable, budgeted,
                                                          priority9, priority10, priorityUp,
                                                          (CAudioManWaveFrontCallback::Callback)callback, user1, user2,
                                                          outWave, outCallback);
}

// PON_TEST: conv=thiscall args=int,int ret=int use=front
PON_FUNC(0x000E9BD0) BOOL CAudioManFront::releaseWave(s32 wave, BOOL stopPlayStates) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManBankFront::getInstance()->releaseWave(wave, stopPlayStates);
}

// PON_TEST: conv=thiscall ret=int use=front
PON_FUNC(0x000E9BEB) BOOL CAudioManFront::unloadAgedWaves() {
    if (!m_isSetup)
        return FALSE;
    return CAudioManBankFront::getInstance()->unloadAgedWaves();
}

// PON_TEST: conv=thiscall ret=int use=front
PON_FUNC(0x000E9C04) BOOL CAudioManFront::batchWaveLoadBegin() {
    if (!m_isSetup)
        return FALSE;
    return CAudioManBankFront::getInstance()->batchWaveLoadBegin();
}

// PON_TEST: conv=thiscall ret=int use=front
PON_FUNC(0x000E9C1D) BOOL CAudioManFront::batchWaveLoadEnd() {
    if (!m_isSetup)
        return FALSE;
    return CAudioManBankFront::getInstance()->batchWaveLoadEnd();
}

// PON_TEST: conv=thiscall args=int,int ret=int use=front
PON_FUNC(0x000E9C36) BOOL CAudioManFront::removeWaveCallback(s32 wave, s32 callback) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManBankFront::getInstance()->removeWaveCallback(wave, callback);
}

// PON_TEST: conv=thiscall args=int,int ret=int use=front
PON_FUNC(0x000E9C51) BOOL CAudioManFront::setVoicePriority(s32 voice, u32 priority) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManBankFront::getInstance()->setVoicePriority(voice, priority);
}

// PON_TEST: conv=thiscall args=int,float ret=int use=front
PON_FUNC(0x000E9C6C) BOOL CAudioManFront::setVoiceGain(s32 voice, f32 gain) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManBankFront::getInstance()->setVoiceGain(voice, gain);
}

// PON_TEST: conv=thiscall args=int,float ret=int use=front
PON_FUNC(0x000E9C95) BOOL CAudioManFront::setVoicePitch(s32 voice, f32 pitch) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManBankFront::getInstance()->setVoicePitch(voice, pitch);
}

// PON_TEST: conv=thiscall args=int,float ret=int use=front
PON_FUNC(0x000E9CBE) BOOL CAudioManFront::setVoiceReverbWetness(s32 voice, f32 wetness) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManBankFront::getInstance()->setVoiceReverbWetness(voice, wetness);
}

// PON_TEST: conv=thiscall args=int,ptr ret=int use=front
PON_FUNC(0x000E9CE7) BOOL CAudioManFront::setVoicePosition(s32 voice, const CAudioManVector* position) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManBankFront::getInstance()->setVoicePosition(voice, position);
}

// PON_TEST: conv=thiscall args=int,float,float ret=int use=front
PON_FUNC(0x000E9D02) BOOL CAudioManFront::setVoiceMinMaxDistance(s32 voice, f32 minDistance, f32 maxDistance) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManBankFront::getInstance()->setVoiceMinMaxDistance(voice, minDistance, maxDistance);
}

// PON_TEST: conv=thiscall args=int,float ret=int use=front
PON_FUNC(0x000E9D34) BOOL CAudioManFront::setVoiceDopplerFactor(s32 voice, f32 factor) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManBankFront::getInstance()->setVoiceDopplerFactor(voice, factor);
}

// PON_TEST: conv=thiscall args=int,float,float,float,float,float,float ret=int use=front
PON_FUNC(0x000E9D5D) BOOL CAudioManFront::setVoiceChannelGains(s32 voice, f32 g0, f32 g1, f32 g2, f32 g3, f32 g4,
                                                               f32 g5) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManBankFront::getInstance()->setVoiceChannelGains(voice, g0, g1, g2, g3, g4, g5);
}

// ---- requests forwarded to the performance (when set up) ---------------------------------------

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=int use=front
PON_FUNC(0x000E9DAD) BOOL CAudioManFront::getListener(CAudioManVector** position, CAudioManVector** up,
                                                      CAudioManVector** front) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManPerformanceFront::getInstance()->getListener(position, up, front);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=int use=front
PON_FUNC(0x000E9DC8) BOOL CAudioManFront::setListener(const CAudioManVector* position, const CAudioManVector* up,
                                                      const CAudioManVector* front) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManPerformanceFront::getInstance()->setListener(position, up, front);
}

// PON_TEST: conv=thiscall args=int,int,ptr ret=int use=front
PON_FUNC(0x000E9DE3) BOOL CAudioManFront::getIsEnoughVoicesFree(s32 wave, s32 type, BOOL* out) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManBankFront::getInstance()->getIsEnoughVoicesFree(wave, type, out);
}

// Captures a voice for the wave and plays it on a new play state; on failure
// the play state is stopped or the voice released.
// PON_TEST: conv=thiscall args=int,int,ptr,int,int,ptr,ptr ret=int seeds=128 use=front
// PON_TEST: stub=0x000E6487:{0|1|1} out=0x000E6487:2:{0xFFFFFFFF|5} stub=0x000EB39F:{0|1|1} out=0x000EB39F:5:{0xFFFFFFFF|9}
PON_FUNC(0x000E9DFE) BOOL CAudioManFront::play(s32 wave, s32 type, CAudioManPlayStateFront_Callback callback, u32 user1,
                                               u32 user2, s32* outVoice, s32* outPlayState) {
    s32 voice = -1;
    s32 playState = -1;
    BOOL result = FALSE;
    if (!m_isSetup)
        return FALSE;
    if (!CAudioManBankFront::getInstance()->captureVoice(wave, type, &voice)) {
        RimTrace("CAudioManFront::play():  Failed to capture Voice!\n");
    } else if (!CAudioManPerformanceFront::getInstance()->play(wave, voice, callback, user1, user2, &playState)) {
        RimTrace("CAudioManFront::play():  Failed to play PlayState!\n");
    } else {
        *outVoice = voice;
        result = TRUE;
        *outPlayState = playState;
        return result;
    }
    if (playState != -1)
        CAudioManPerformanceFront::getInstance()->stop(playState);
    else if (voice != -1)
        CAudioManBankFront::getInstance()->releaseVoice(voice);
    return result;
}

// PON_TEST: conv=thiscall args=int ret=int use=front
PON_FUNC(0x000E9EBE) BOOL CAudioManFront::stop(s32 playState) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManPerformanceFront::getInstance()->stop(playState);
}

// PON_TEST: conv=thiscall args=int ret=int use=front
PON_FUNC(0x000E9ED9) BOOL CAudioManFront::pause(s32 playState) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManPerformanceFront::getInstance()->pause(playState);
}

// PON_TEST: conv=thiscall args=int,int ret=int use=front
PON_FUNC(0x000E9EF4) BOOL CAudioManFront::resume(s32 playState, BOOL a2) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManPerformanceFront::getInstance()->resume(playState, a2);
}

// PON_TEST: conv=thiscall args=int,int,int,ptr,int,int ret=int use=front
PON_FUNC(0x000E9F0F) BOOL CAudioManFront::rob(s32 wave, BOOL is3D, u32 maxPriority,
                                              CAudioManPlayStateFront_Callback callback, u32 user1, u32 user2) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManPerformanceFront::getInstance()->rob(wave, is3D, maxPriority, callback, user1, user2);
}

// PON_TEST: conv=thiscall args=int,int ret=int use=front
PON_FUNC(0x000E9F2F) BOOL CAudioManFront::enqueue(s32 playState, s32 wave) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManPerformanceFront::getInstance()->enqueue(playState, wave);
}

// PON_TEST: conv=thiscall args=int ret=int use=front
PON_FUNC(0x000E9F4A) BOOL CAudioManFront::dequeue(s32 playState) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManPerformanceFront::getInstance()->dequeue(playState);
}

// PON_TEST: conv=thiscall args=int,ptr ret=int use=front
PON_FUNC(0x000E9F65) BOOL CAudioManFront::getQueuedWave(s32 playState, s32* out) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManPerformanceFront::getInstance()->getQueuedWave(playState, out);
}

// PON_TEST: conv=thiscall ret=int use=front
PON_FUNC(0x000E9F80) BOOL CAudioManFront::activateReverb() {
    if (!m_isSetup)
        return FALSE;
    return CAudioManPerformanceFront::getInstance()->activateReverb();
}

// PON_TEST: conv=thiscall ret=int use=front
PON_FUNC(0x000E9F99) BOOL CAudioManFront::deactivateReverb() {
    if (!m_isSetup)
        return FALSE;
    return CAudioManPerformanceFront::getInstance()->deactivateReverb();
}

// PON_TEST: conv=thiscall args=int ret=int use=front
PON_FUNC(0x000E9FB2) BOOL CAudioManFront::setReverbType(u32 type) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManPerformanceFront::getInstance()->setReverbType(type);
}

// PON_TEST: conv=thiscall args=float ret=int use=front
PON_FUNC(0x000E9FCD) BOOL CAudioManFront::setReverbWetness(f32 wetness) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManPerformanceFront::getInstance()->setReverbWetness(wetness);
}

// PON_TEST: conv=thiscall args=int ret=int use=front
PON_FUNC(0x000E9FF2) BOOL CAudioManFront::setIsUsingHeadphones(BOOL on) {
    if (!m_isSetup)
        return FALSE;
    return CAudioManPerformanceFront::getInstance()->setIsUsingHeadphones(on);
}

// ==== CAudioManFront (2/2) ======================================================================

// The back end's notifications (type 3): 0 back end ready, 1 wave loaded
// (wave, back-end handle, a word), 2 wave failed to load, 3 play state playing
// (play state, back-end handle), 4 stopped, 5 failed to play, 6 looped,
// 7 enqueue failed, 8 playing the queued wave, 9 dequeued, 10 memory used.
// Other packets are skipped. The receivePacket stub ends the loop after a few
// packets; their data comes from the dequeue stubs. (argmask: the one-argument
// message for types 0-2 shares the two-argument messages' stack cleanup, so the
// harness counts a stale second word.)
// PON_TEST: conv=thiscall ret=int seeds=1024 use=front stub=0x000EDCF7:{0|1|1|1} argmask=0x00117227:1:0
// PON_TEST: out=0x000EDCF7:0:{0|1|2|3|3|3|3|3|3|3|3|3|3|3|4} out=0x000EDCF7:1:{0|1|2|3|4|5|6|7|8|9|10|11|0xFFFFFFFF}
// PON_TEST: out=0x000EDCF7:2:{0|8} stub=0x000EDE03:{0|1} out=0x000EDE03:0:{5|0xFFFFFFFF}
// PON_TEST: stub=0x000E4198:{0|1} stub=0x000E7DB8:{0|1} stub=0x000EA9C5:{0|1} stub=0x000EA9FB:{0|1}
// PON_TEST: stub=0x000EB167:{0|1} stub=0x000EAA2D:{0|1} stub=0x000EAA5F:{0|1} stub=0x000EAA91:{0|1}
// PON_TEST: stub=0x000EAAC3:{0|1}
PON_FUNC(0x000EA00D) BOOL CAudioManFront::receivePackets() {
    u32 type = 0;
    u32 id = 0;
    u32 size = 0;
    CAudioManBankFront* bank = CAudioManBankFront::getInstance();
    CAudioManPerformanceFront* performance = CAudioManPerformanceFront::getInstance();
    while (m_courier.receivePacket(&type, &id, &size) == 1) {
        if (type <= AUDIOMAN_CMD_PERFORMANCE) {
            RimTrace("CAudioManFront::receivePackets():  Front End should not receive System/Bank/Performance commands!\n");
            m_courier.dequeuePacketData(NULL, size);
            continue;
        }
        if (type != AUDIOMAN_CMD_NOTIFY) {
            RimTrace("CAudioManFront::receivePackets():  Unknown command type %i encountered!  Skipping...\n", type);
            m_courier.dequeuePacketData(NULL, size);
            continue;
        }
        switch (id) {
        case 0:
            m_backEndReady = 1;
            break;
        case 1: {
            u32 a3 = 0;
            s32 wave = -1;
            s32 backHandle = -1;
            m_courier.dequeuePacketDataU32s(3, &wave, &backHandle, &a3);
            if (!bank->onWaveLoaded(wave, backHandle, a3))
                RimTrace("CAudioManFront::receivePackets():  Failed to notify Bank of Wave load!\n");
            break;
        }
        case 2: {
            s32 wave = -1;
            m_courier.dequeuePacketDataU32((u32*)&wave);
            if (!bank->onWaveLoadingFailed(wave))
                RimTrace("CAudioManFront::receivePackets():  Failed to notify Bank of failed Wave load!\n");
            break;
        }
        case 3: {
            s32 playState = -1;
            s32 backHandle = -1;
            m_courier.dequeuePacketDataU32s(2, &playState, &backHandle);
            if (!performance->onPlaying(playState, backHandle))
                RimTrace("CAudioManFront::receivePackets():  Failed to notify Performance that PlayState is playing!\n");
            break;
        }
        case 4: {
            s32 playState = -1;
            m_courier.dequeuePacketDataU32((u32*)&playState);
            if (!performance->onStopped(playState))
                RimTrace("CAudioManFront::receivePackets():  Failed to notify Performance that PlayState has stopped!\n");
            break;
        }
        case 5: {
            s32 playState = -1;
            m_courier.dequeuePacketDataU32((u32*)&playState);
            if (!performance->onPlayingFailed(playState))
                RimTrace("CAudioManFront::receivePackets():  Failed to notify Performance that PlayState has failed playback!\n");
            break;
        }
        case 6: {
            s32 playState = -1;
            m_courier.dequeuePacketDataU32((u32*)&playState);
            if (!performance->onLooped(playState))
                RimTrace("CAudioManFront::receivePackets():  Failed to notify Performance that PlayState has looped!\n");
            break;
        }
        case 7: {
            s32 playState = -1;
            m_courier.dequeuePacketDataU32((u32*)&playState);
            if (!performance->onEnqueueFailed(playState))
                RimTrace("CAudioManFront::receivePackets():  Failed to notify Performance that PlayState enqueue failed!\n");
            break;
        }
        case 8: {
            s32 playState = -1;
            m_courier.dequeuePacketDataU32((u32*)&playState);
            if (!performance->onPlayingQueued(playState))
                RimTrace("CAudioManFront::receivePackets():  Failed to notify Performance that PlayState is playing queued Wave!\n");
            break;
        }
        case 9: {
            s32 playState = -1;
            m_courier.dequeuePacketDataU32((u32*)&playState);
            if (!performance->onDequeued(playState))
                RimTrace("CAudioManFront::receivePackets():  Failed to notify Perf. that PlayState (handle %u) had been dequeued!\n",
                         playState);
            break;
        }
        case 10:
            m_courier.dequeuePacketDataU32(&m_memoryUsed);
            break;
        default:
            RimTrace("CAudioManFront::receivePackets():  Unknown command ID %i encountered!\n", id);
            m_courier.dequeuePacketData(NULL, size);
            break;
        }
    }
    return TRUE;
}

// The update thread's procedure: runs the back end on every wakeup (mode 2).
// PON_TEST: args=ptr,{0|1|2|2|3} ret=void poke=0x0030ACD0:0x40850100 stub=0x000DC658:{0|1}
PON_FUNC(0x000EA2CE) void CAudioManFront::procThreadUpdate(void* context, s32 mode) {
    switch (mode) {
    case 1:
        break;
    case 2:
        if (!CAudioManBack::getInstance()->update())
            RimTrace("CAudioManFront::procThreadUpdate():  Failed to update back-end!\n");
        break;
    }
}

// PON_TEST: conv=thiscall args={0|1} ret=int use=front stub=0x000EDFBA:{0|1|1|1} out=0x000EDFBA:0:{0|1|2}
// PON_TEST: stub=0x000EA00D:{0|1}
PON_FUNC(0x000EA2FC) BOOL CAudioManFront::updateCourier(BOOL send) {
    BOOL pending = FALSE;
    if (!m_courier.update(&pending, send)) {
        RimTrace("CAudioManFront::updateCourier():  Failed to update courier!\n");
        return FALSE;
    }
    if (pending == 1 && !receivePackets()) {
        RimTrace("CAudioManFront::updateCourier():  Failed to receive packets!\n");
        return FALSE;
    }
    return TRUE;
}

// Sends what is queued, destroys the bank and the performance, shuts the
// thread, the courier and the back end down and clears the state (again 0x60
// file names, see the constructor).
// PON_TEST: conv=thiscall ret=int use=front
PON_FUNC(0x000EA349) BOOL CAudioManFront::shutdown() {
    updateCourier(TRUE);
    CSingleton<CAudioManPerformanceFront>::destroy();
    CSingleton<CAudioManBankFront>::destroy();
    updateCourier(TRUE);
    CSleeper::getInstance()->sleep(AUDIOMAN_POLL_US);
    m_thread.shutdown();
    m_courier.shutdown();
    CSingleton<CAudioManBack>::destroy();
    m_frame = 0;
    m_80 = 0.0f;
    m_memoryUsed = 0;
    u8* name = (u8*)m_filenames;
    for (u32 i = AUDIOMAN_MAX_FILENAME; i != 0; i--, name += AUDIOMAN_MAX_FILENAME)
        *name = 0;
    m_isSetup = 0;
    m_backEndReady = 0;
    return TRUE;
}

// One frame: the clock, the received packets, the bank and the performance,
// then a frame packet (system command 0) and sending.
// PON_TEST: conv=thiscall args={0|1},{0|1} ret=int use=front stub=0x000EA2FC:{0|1|1|1|1}
// PON_TEST: stub=0x000E7CDB:{0|1|1} stub=0x000EB367:{0|1|1}
PON_FUNC(0x000EA3C2) BOOL CAudioManFront::update(BOOL updateVoices, BOOL send) {
    if (!m_isSetup)
        return FALSE;
    m_frame++;
    g_np3Ticker_0030ACE4.update();
    if (!updateCourier(FALSE)) {
        RimTrace("CAudioManFront::update():  Failed to update courier!\n");
        return FALSE;
    }
    if (!CAudioManBankFront::getInstance()->update(updateVoices)) {
        RimTrace("CAudioManFront::update():  Failed to update Bank!\n");
        return FALSE;
    }
    if (!CAudioManPerformanceFront::getInstance()->update()) {
        RimTrace("CAudioManFront::update():  Failed to update Performance!\n");
        return FALSE;
    }
    m_courier.enqueuePacketBegin(AUDIOMAN_CMD_SYSTEM, 0);
    m_courier.enqueuePacketEnd();
    if (!updateCourier(send)) {
        RimTrace("CAudioManFront::update():  Failed to update courier!\n");
        return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void use=front
PON_FUNC(0x000EA45F) CAudioManFront::~CAudioManFront() {
    shutdown();
}

// Sets the courier, the back end (which loads the DSP image and the sample
// WAD), the update thread, the bank and the performance up, then waits until
// the back end reports it is ready. The sleep stub sets the ready flag.
// PON_TEST: conv=thiscall args={0x40100100|0x40100100|0xFFFFFF80} ret=int seeds=256 use=front use=config
// PON_TEST: poke=0x002EB708:{0|0x40860100|0x40860100|0x40860100} poke=0x40860104:{0|1|1|1|1}
// PON_TEST: stub=0x000EDA93:{0|1|1|1|1} stub=0x000DD2B7:{0|1|1|1|1} stub=0x000F0564:{0|1|1|1|1}
// PON_TEST: stub=0x000E85B8:{0|1|1|1|1} stub=0x000EB646:{0|1|1|1|1} execute=0x001FA1D0
// PON_TEST: out=0x000F0405:*0x4F000108:1
PON_FUNC(0x000EA4B8) BOOL CAudioManFront::setup(const CAudioManConfig* config) {
    BOOL result = FALSE;
    if (m_isSetup == 1)
        return TRUE;
    if (!CSingleton<CDiskManFront>::s_instance || !CDiskManFront::getInstance()->m_isSetup) {
        RimTrace("CAudioManFront::setup():  DiskMan must be set up first!\n");
        return FALSE;
    }
    // (&config->m_sampleWad as an address: the original tests it for NULL.)
    if ((u32)config + 0x80 == 0) {
        RimTrace("CAudioManFront::setup():  No source filename!\n");
        return FALSE;
    }
    g_np3AudioStreaming_0030B6B8 = 1;
    if (!m_courier.setup(2, config->m_courierSize, &CAudioManBack::getInstance()->m_courier)) {
        RimTrace("CAudioManFront::setup():  Failed to setup courier!\n");
    } else if (!CAudioManBack::getInstance()->setup(CAudioManBack::VERSION, config->m_sampleWad,
                                                     config->m_courierSize, config->m_numWaves,
                                                     config->m_num3DVoices, config->m_num2DMonoVoices,
                                                     config->m_num2DStereoVoices, config->m_num2DSurroundVoices,
                                                     config->m_numPlayStates, config->m_dspImage)) {
        RimTrace("CAudioManFront::setup():  Failed to set up back-end!\n");
    } else if (!m_thread.setup(procThreadUpdate, this, AUDIOMAN_THREAD_PRIORITY, AUDIOMAN_POLL_US)) {
        RimTrace("CAudioManFront::setup():  Failed to set up update thread!\n");
    } else if (!CAudioManBankFront::getInstance()->setup(config->m_numWaves, config->m_num3DVoices,
                                                         config->m_num2DMonoVoices, config->m_num2DStereoVoices,
                                                         config->m_num2DSurroundVoices)) {
        RimTrace("CAudioManFront::setup():  Failed to setup Bank!\n");
    } else if (!CAudioManPerformanceFront::getInstance()->setup(config->m_numPlayStates, config->m_spaceGains,
                                                                config->m_numSpaceGains)) {
        RimTrace("CAudioManFront::setup():  Failed to setup Performance!\n");
    } else {
        *(u32*)&m_80 = *(const u32*)&config->m_E0;
        strcpy(m_filenames[0], config->m_sampleWad);
        m_frame = 0;
        m_memoryUsed = 0;
        for (u32 i = 1; i < AUDIOMAN_MAX_SOURCES; i++)
            m_filenames[i][0] = '\0';
        m_isSetup = 1;
        result = TRUE;
    }
    g_np3AudioStreaming_0030B6B8 = 0;
    if (!result) {
        shutdown();
    } else {
        while (m_backEndReady == 0) {
            CSleeper::getInstance()->sleep(AUDIOMAN_POLL_US);
            update(FALSE, TRUE);
            CDiskManFront::getInstance()->update(TRUE);
        }
    }
    return result;
}
