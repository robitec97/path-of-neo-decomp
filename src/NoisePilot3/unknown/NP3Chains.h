// NP3Chains.h - the template instances whose code the compiler emitted in
// NP3.cpp's range: CChain<unsigned short> (the preset ids of a resource
// manager request), CChain<CNP3ResourceManRequest> (the resource manager's
// requests), CTrain<CNP3Preset> (CNP3's presets) and CTrain<CNP3PresetData>
// (CNP3's "graveyard"), plus CChain helpers of other instances whose kept copy
// lies in this range. Every member defined in NP3.cpp is an explicit
// specialization, declared here before anything instantiates it.
//
// Evidence: RTTI names the instances (.?AV?$CChain@G@@ vftable 0x0028CFDC,
// CChain<CNP3ResourceManRequest> 0x0028D01C, CTrain<CNP3Preset> 0x0028CF44,
// CTrain<CNP3PresetData> 0x0028CF94; the vftables sit in NP3.cpp's .rdata).
// Member names as in Chain.h / Train.h (descriptive except compare()).
#pragma once
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Train.h"
#include "NoisePilot3/unknown/NP3Group.h"

class CNP3Preset;
class CNP3SampleInstance;
class CNP3ResourceManRequest;

// NoisePilot3 packs its structures to 2 bytes (CNP3Group is 0x22 bytes, its
// gain at offset 0x0A): a CChainLink<unsigned short> is 0x0E bytes (index,
// next, prev, the id), so links are 14 bytes apart. The primary template (in
// Chain.h) is laid out naturally; this specialization has its layout.
#pragma pack(push, 2)
template <>
class CChainLink<u16> {
public:
    // 0x000CDF1E: inline (NP3New's single path inlines it); `used` emits the
    // out-of-line copy the array form passes (a generated function).
    __attribute__((used)) CChainLink() : m_index(-1), m_next(NULL), m_prev(NULL) {}
    ~CChainLink() {}

    void* vectorDeletingDestructor(u32 flags);   // 0x000CB6BA
    BOOL setData(const u16& data);

    NP3_CLASS_OPERATORS

    s32 m_index;          // 0x00
    CChainLink* m_next;   // 0x04
    CChainLink* m_prev;   // 0x08
    u16 m_data;           // 0x0C
};
#pragma pack(pop)
PON_SIZE(CChainLink<u16>, 0x0E);

// The members bound in NP3.cpp (explicit specializations).
#define NP3_CHAIN_MEMBERS(T)                                                                    \
    template <> CChain<T>::CChain();                                                            \
    template <> void* CChain<T>::vectorDeletingDestructor(u32 flags);                           \
    template <> CChain<T>& CChain<T>::operator=(const CChain<T>& other);                        \
    template <> BOOL CChain<T>::operator==(const CChain<T>& other) const;                       \
    template <> BOOL CChain<T>::get(u32 index, T** out) const;                                  \
    template <> BOOL CChain<T>::add(const T* data, s32 before, s32* outIndex);                  \
    template <> BOOL CChain<T>::remove(s32 index, T* out);                                      \
    template <> BOOL CChain<T>::move(s32 index, s32 before);                                    \
    template <> BOOL CChain<T>::swap(s32 a, s32 b);                                             \
    template <> BOOL CChain<T>::allocateLinks(u32 count);                                       \
    template <> BOOL CChain<T>::find(const T* key, CChainLink<T>** out, s32 direction, s32 start); \
    template <> BOOL CChain<T>::setup(u32 count, u32 growBy, CChain<T>::Compare less,           \
                                      CChain<T>::Compare greater);                              \
    template <> BOOL CChain<T>::shutdown();                                                     \
    template <> BOOL CChain<T>::grow();                                                         \
    template <> BOOL CChain<T>::getLink(u32 index, CChainLink<T>** out) const;                  \
    template <> CChainLink<T>* CChain<T>::getLinkFast(u32 index) const;                         \
    template <> u32 CChain<T>::getCapacity() const;                                             \
    template <> s32 CChain<T>::getNext(s32 index) const;                                        \
    template <> void NP3New<CChainLink<T> >(CChainLink<T> * &p, u32 count);                     \
    template <> void NP3Delete<CChainLink<T> >(CChainLink<T> * &p, BOOL array);                 \
    template <> void NP3New<CChain<T> >(CChain<T> * &p, u32 count)

NP3_CHAIN_MEMBERS(u16);
NP3_CHAIN_MEMBERS(CNP3ResourceManRequest);
#undef NP3_CHAIN_MEMBERS

template <> u16* CChain<u16>::getElement(u32 index);   // (CNP3ResourceManRequest's is folded elsewhere)
// (CChainLink<CNP3ResourceManRequest>'s destructor and vector deleting
// destructor are declared in NP3.cpp, where the payload class is complete.)

#define NP3_TRAIN_MEMBERS(T)                                                                    \
    template <> CTrain<T>::CTrain();                                                            \
    template <> CTrain<T>::~CTrain();                                                           \
    template <> BOOL CTrain<T>::add(const T* data, s32 before, s32* outIndex);                  \
    template <> BOOL CTrain<T>::remove(s32 index, T* out);                                      \
    template <> BOOL CTrain<T>::allocateLinks(u32 count);                                       \
    template <> CTrain<T>& CTrain<T>::operator=(const CTrain<T>& other);                        \
    template <> BOOL CTrain<T>::setup(u32 count, CTrain<T>::Compare keyLess, CTrain<T>::Compare keyGreater, \
                                      CTrain<T>::Compare less, CTrain<T>::Compare greater);     \
    template <> BOOL CTrain<T>::shutdown();                                                     \
    template <> BOOL CTrain<T>::removeNode(CTrainLink<T>* node);                                \
    template <> BOOL CTrain<T>::clearNodes(CTrainLink<T>* node)

NP3_TRAIN_MEMBERS(CNP3Preset);
NP3_TRAIN_MEMBERS(CNP3PresetData);
#undef NP3_TRAIN_MEMBERS

// CTrain<CNP3PresetData>'s tree search (CTrain<CNP3Preset>'s is folded elsewhere).
template <> BOOL CTrain<CNP3PresetData>::find(const CNP3PresetData* key, CChainLink<CNP3PresetData>** out, s32 direction, s32 start);
// Tree helpers with one kept copy for every instance (the kept copies lie in
// this range; the other instances' symbols are in config/symbols.d/NP3.tsv).
template <> BOOL CTrain<CNP3Preset>::rotateRight(CTrainLink<CNP3Preset>* node, CTrainLink<CNP3Preset>** out);   // 0x000CB5D4
template <> BOOL CTrain<CNP3Preset>::rotateLeft(CTrainLink<CNP3Preset>* node, CTrainLink<CNP3Preset>** out);    // 0x000CB62C
template <> BOOL CTrain<CNP3Preset>::getPredecessor(CTrainLink<CNP3Preset>* node, CTrainLink<CNP3Preset>** out);  // 0x000CD550
template <> BOOL CTrain<CNP3Preset>::insertNode(CTrainLink<CNP3Preset>* node);                                  // 0x000CF706
template <> void NP3New<CTrainLink<CNP3Preset> >(CTrainLink<CNP3Preset>*& p, u32 count);                        // 0x000CD300

// CChain helpers of other instances whose kept copy lies here.
template <> s32 CChain<CNP3PresetData>::getLast() const;                     // 0x000CA66D
template <> BOOL CChain<CNP3PresetData>::isEmpty() const;                    // 0x000CA874
template <> BOOL CChain<CNP3Preset>::isFull() const;                         // 0x000CB494
template <> BOOL CChain<CNP3PresetData>::isFull() const;                     // 0x000CB4BB
template <> s32 CChain<CNP3SampleInstance>::getPrev(s32 index) const;        // 0x000CB4FD
