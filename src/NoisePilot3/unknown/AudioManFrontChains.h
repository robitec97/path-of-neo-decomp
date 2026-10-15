// AudioManFrontChains.h - the CChain<T> / CTrain<T> template instances of the
// audio manager's front end, emitted in CAudioManBankFront's file
// (AudioManBankFront.cpp, 0x000E4077-0x000E9736): CChain<CAudioManWaveFront>
// and CTrain<CAudioManWaveFront> (the bank's waves), CChain<CAudioManVoiceFront>
// (its four voice lists), CChain<CAudioManWaveFrontCallback> (its load
// callbacks), CChain<CAudioManPlayStateFront> and CChain<CAudioManPlayStateThief>
// (the performance's lists).
//
// Evidence: RTTI names the instances; their vftables sit in the bank file's
// .rdata (0x00297B2C, 0x00297B6C, 0x00297BAC, 0x002984DC, 0x00298524,
// 0x00298564). Every member defined in AudioManBankFront.cpp is an explicit
// specialization, declared here before anything instantiates it; members whose
// code the linker folded with other instances' are bound to those addresses in
// config/symbols.d/AudioManBankFront.tsv. Member names as in Chain.h / Train.h.
#pragma once
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Train.h"
#include "NoisePilot3/unknown/AudioManPlayStateFront.h"
#include "NoisePilot3/unknown/AudioManVoiceFront.h"
#include "NoisePilot3/unknown/AudioManWaveFront.h"

#define NP3_FRONT_CHAIN_DECLARATIONS(T)                                                       \
    template <> void* CChainLink<T>::vectorDeletingDestructor(u32 flags);                     \
    template <> void NP3New<CChainLink<T> >(CChainLink<T> * &p, u32 count);                   \
    template <> void NP3Delete<CChainLink<T> >(CChainLink<T> * &p, BOOL array);               \
    template <> CChain<T>::CChain();                                                          \
    template <> void* CChain<T>::vectorDeletingDestructor(u32 flags);                         \
    template <> CChain<T>& CChain<T>::operator=(const CChain<T>& other);                      \
    template <> BOOL CChain<T>::operator==(const CChain<T>& other) const;                     \
    template <> BOOL CChain<T>::get(u32 index, T** out) const;                                \
    template <> BOOL CChain<T>::add(const T* data, s32 before, s32* outIndex);                \
    template <> BOOL CChain<T>::remove(s32 index, T* out);                                    \
    template <> BOOL CChain<T>::move(s32 index, s32 before);                                  \
    template <> BOOL CChain<T>::swap(s32 a, s32 b);                                           \
    template <> BOOL CChain<T>::allocateLinks(u32 count);                                     \
    template <> BOOL CChain<T>::find(const T* key, CChainLink<T>** out, s32 direction, s32 start); \
    template <> BOOL CChain<T>::setup(u32 count, u32 growBy, CChain<T>::Compare less,         \
                                      CChain<T>::Compare greater);                            \
    template <> BOOL CChain<T>::shutdown();                                                   \
    template <> BOOL CChain<T>::grow();                                                       \
    template <> BOOL CChain<T>::getLink(u32 index, CChainLink<T>** out) const;                \
    template <> u32 CChain<T>::getCapacity() const;                                           \
    template <> s32 CChain<T>::getNext(s32 index) const;                                      \
    template <> void NP3New<CChain<T> >(CChain<T> * &p, u32 count)

NP3_FRONT_CHAIN_DECLARATIONS(CAudioManWaveFront);
NP3_FRONT_CHAIN_DECLARATIONS(CAudioManVoiceFront);
NP3_FRONT_CHAIN_DECLARATIONS(CAudioManWaveFrontCallback);
NP3_FRONT_CHAIN_DECLARATIONS(CAudioManPlayStateFront);
NP3_FRONT_CHAIN_DECLARATIONS(CAudioManPlayStateThief);
#undef NP3_FRONT_CHAIN_DECLARATIONS

// The link destructors whose code is here (CAudioManWaveFrontCallback's is the
// folded empty one, bound elsewhere).
template <> CChainLink<CAudioManWaveFront>::~CChainLink();          // 0x000E44C6
template <> CChainLink<CAudioManVoiceFront>::~CChainLink();         // 0x000E44CE
template <> CChainLink<CAudioManPlayStateFront>::~CChainLink();     // 0x000E4584
template <> CChainLink<CAudioManPlayStateThief>::~CChainLink();     // 0x000E458C
template <> CChainLink<CAudioManWaveFrontCallback>::~CChainLink();  // 0x0001B356 (the folded empty one)

// getElement / getLinkFast, where they are not folded with other instances'.
template <> CAudioManWaveFront* CChain<CAudioManWaveFront>::getElement(u32 index);                    // 0x000E4AF7
template <> CChainLink<CAudioManWaveFront>* CChain<CAudioManWaveFront>::getLinkFast(u32 index) const;  // 0x000E4B06
template <> CAudioManVoiceFront* CChain<CAudioManVoiceFront>::getElement(u32 index);                  // 0x000E4FD4 (folded)
template <> CAudioManPlayStateFront* CChain<CAudioManPlayStateFront>::getElement(u32 index);          // 0x000E6C10
template <> CChainLink<CAudioManPlayStateFront>* CChain<CAudioManPlayStateFront>::getLinkFast(u32 index) const;   // 0x000E6C1F
template <> CAudioManPlayStateThief* CChain<CAudioManPlayStateThief>::getElement(u32 index);          // 0x000E7340
template <> CChainLink<CAudioManPlayStateThief>* CChain<CAudioManPlayStateThief>::getLinkFast(u32 index) const;   // 0x000E734F

// isFull, out of line where the bank calls it.
template <> BOOL CChain<CAudioManWaveFront>::isFull() const;        // 0x000E4A9C
template <> BOOL CChain<CAudioManVoiceFront>::isFull() const;       // 0x000E42E6

// CTrain<CAudioManWaveFront> (the bank's waves, ordered by wave id).
template <> CTrain<CAudioManWaveFront>::CTrain();
template <> CTrain<CAudioManWaveFront>::~CTrain();
template <> BOOL CTrain<CAudioManWaveFront>::add(const CAudioManWaveFront* data, s32 before, s32* outIndex);
template <> BOOL CTrain<CAudioManWaveFront>::remove(s32 index, CAudioManWaveFront* out);
template <> BOOL CTrain<CAudioManWaveFront>::allocateLinks(u32 count);
template <> BOOL CTrain<CAudioManWaveFront>::find(const CAudioManWaveFront* key, CChainLink<CAudioManWaveFront>** out,
                                                  s32 direction, s32 start);
template <> CTrain<CAudioManWaveFront>& CTrain<CAudioManWaveFront>::operator=(const CTrain<CAudioManWaveFront>& other);
template <> BOOL CTrain<CAudioManWaveFront>::setup(u32 count, CTrain<CAudioManWaveFront>::Compare keyLess,
                                                   CTrain<CAudioManWaveFront>::Compare keyGreater,
                                                   CTrain<CAudioManWaveFront>::Compare less,
                                                   CTrain<CAudioManWaveFront>::Compare greater);
template <> BOOL CTrain<CAudioManWaveFront>::shutdown();
template <> BOOL CTrain<CAudioManWaveFront>::removeNode(CTrainLink<CAudioManWaveFront>* node);
template <> BOOL CTrain<CAudioManWaveFront>::clearNodes(CTrainLink<CAudioManWaveFront>* node);
template <> void NP3New<CTrainLink<CAudioManWaveFront> >(CTrainLink<CAudioManWaveFront>*& p, u32 count);

// The index the next added wave will get, growing the list when it is full
// and may grow (-1 when there is none). Descriptive name; a CChain member not
// in Chain.h (as NP3.cpp's 0x000CF513), bound as a free function.
s32 __thiscall CChain_AudioManWaveFront_GetFreeIndex_000E881A(CChain<CAudioManWaveFront>* chain);   // 0x000E881A
// `delete[]` of a CTrainLink array: one folded body for every 16-byte link
// type with an empty destructor (DiskManBack.cpp binds it as
// CChainLink<CDiskManCacheSlot*>'s); the kept copy is in the bank's range.
void* __thiscall CTrainLink_VectorDeletingDestructor_000E5953(void* self, u32 flags);   // 0x000E5953
