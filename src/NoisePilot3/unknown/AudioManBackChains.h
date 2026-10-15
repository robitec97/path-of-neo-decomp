// AudioManBackChains.h - the CChain<T> instances (with their link classes'
// members and NP3New / NP3Delete) the compiler emitted in CAudioManBack's file
// (AudioManBack.cpp, 0x000D8EB4-0x000DD4B4) for the back end's element types:
// CAudioManWaveBack (the bank's waves), CAudioManVoiceBack (its voice lists),
// CAudioManPlayStateBack (the performance's play states) and
// CDiskManRequestBack (the disk manager's requests).
//
// Evidence: RTTI names the four instances; their vftables (0x00292C14,
// 0x00292C54, 0x00292C94, 0x00292CD4) sit in CAudioManBack's .rdata, between
// receivePackets / downloadDSPImage's messages and updateCourier's, and every
// slot points into 0x000D8FD5-0x000DD287 or to code folded with other
// instances (operator[] 0x00014878, append 0x000F18C8, findIndex 0x0014B2B4,
// findData 0x00014536). Member names as in Chain.h (descriptive except
// compare()).
//
// Every member defined in AudioManBack.cpp is an explicit specialization,
// declared here before anything instantiates it.
#pragma once
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Chain.h"
#include "NoisePilot3/unknown/AudioManPlayStateBack.h"
#include "NoisePilot3/unknown/AudioManVoiceBack.h"
#include "NoisePilot3/unknown/AudioManWaveBack.h"
#include "NoisePilot3/unknown/DiskManRequestBack.h"
#include "NoisePilot3/unknown/Singleton.h"

// The singletons' members this file defines (declared before the classes'
// headers bind them by address).
class CAudioManBankBack;
class CAudioManPerformanceBack;
class CDiskManBack;
template <> BOOL CSingleton<CAudioManBankBack>::create();          // 0x000D92B7
template <> BOOL CSingleton<CAudioManBankBack>::destroy();         // 0x000D9281
template <> BOOL CSingleton<CAudioManPerformanceBack>::create();   // 0x000D92D2
template <> BOOL CSingleton<CAudioManPerformanceBack>::destroy();  // 0x000D929C
template <> BOOL CSingleton<CDiskManBack>::create();               // 0x000D92ED

#define NP3_BACK_CHAIN_DECLARATIONS(T)                                                       \
    template <> CChainLink<T>::~CChainLink();                                                \
    template <> void* CChainLink<T>::vectorDeletingDestructor(u32 flags);                    \
    template <> void NP3New<CChainLink<T> >(CChainLink<T> * &p, u32 count);                  \
    template <> void NP3Delete<CChainLink<T> >(CChainLink<T> * &p, BOOL array);              \
    template <> CChain<T>::CChain();                                                         \
    template <> void* CChain<T>::vectorDeletingDestructor(u32 flags);                        \
    template <> CChain<T>& CChain<T>::operator=(const CChain<T>& other);                     \
    template <> BOOL CChain<T>::operator==(const CChain<T>& other) const;                    \
    template <> BOOL CChain<T>::get(u32 index, T** out) const;                               \
    template <> T* CChain<T>::getElement(u32 index);                                         \
    template <> BOOL CChain<T>::add(const T* data, s32 before, s32* outIndex);               \
    template <> BOOL CChain<T>::remove(s32 index, T* out);                                   \
    template <> BOOL CChain<T>::move(s32 index, s32 before);                                 \
    template <> BOOL CChain<T>::swap(s32 a, s32 b);                                          \
    template <> BOOL CChain<T>::allocateLinks(u32 count);                                    \
    template <> BOOL CChain<T>::find(const T* key, CChainLink<T>** out, s32 direction, s32 start); \
    template <> BOOL CChain<T>::setup(u32 count, u32 growBy, CChain<T>::Compare less,        \
                                      CChain<T>::Compare greater);                           \
    template <> BOOL CChain<T>::shutdown();                                                  \
    template <> BOOL CChain<T>::grow();                                                      \
    template <> BOOL CChain<T>::getLink(u32 index, CChainLink<T>** out) const;               \
    template <> CChainLink<T>* CChain<T>::getLinkFast(u32 index) const;                      \
    template <> u32 CChain<T>::getCapacity() const;                                          \
    template <> s32 CChain<T>::getNext(s32 index) const;                                     \
    template <> void NP3New<CChain<T> >(CChain<T> * &p, u32 count);                          \
    template <> BOOL CChainLink<T>::setData(const T& data);                                  \
    template <> s32 CChain<T>::getFirst() const;                                             \
    template <> BOOL CChain<T>::allocLink(CChainLink<T>** out)

NP3_BACK_CHAIN_DECLARATIONS(CAudioManWaveBack);
NP3_BACK_CHAIN_DECLARATIONS(CAudioManVoiceBack);
NP3_BACK_CHAIN_DECLARATIONS(CAudioManPlayStateBack);
NP3_BACK_CHAIN_DECLARATIONS(CDiskManRequestBack);
#undef NP3_BACK_CHAIN_DECLARATIONS

// NP3Delete for classes with a virtual destructor: one folded body (0x000D8EED)
// for every such class; the kept copy lies in this file and is defined for
// CAudioManBankBack, the others are mapped in config/symbols.d (this file's and
// the other units').
template <> void NP3Delete<CAudioManBankBack>(CAudioManBankBack*& p, BOOL array);   // 0x000D8EED
