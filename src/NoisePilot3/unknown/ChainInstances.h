// ChainInstances.h - the CChain<T> instances (and their link classes) for seven
// element types whose code the linker placed at the start of .text
// (0x000116EC-0x00016F5C, ChainInstances.cpp): CDiskManRequestFront,
// CDiskManFrontFile, CNP3Preset, CNP3PresetData, CNP3SampleInstance,
// CNP3PresetInstance and CNP3SequenceInstance.
//
// Evidence: RTTI names the seven CChain<T> instances and their vftables
// (0x0027EAF4, 0x0027EB44, 0x0027EB84, 0x0027EBC4, 0x0027EC04, 0x0027EC44,
// 0x0027EC84), which sit in .rdata right after the data of the first level
// script (0x0027EAB0 "SaveGameVariables"); every vftable slot points into this
// block or to code folded with other instances. The functions are compiler-
// emitted template instances (COMDATs), so this "translation unit" is a
// hypothesis of convenience: the instances were most likely emitted for the game
// code that first used them (the first object of the link, a level script).
//
// The CNP3* element classes (NoisePilot3's preset/instance classes, code around
// 0x000D1486-0x000D7C6B) are not reconstructed yet: the views below declare
// only their size and the members these instances call. Class names and bases
// from RTTI; member names are descriptive.
#pragma once
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Chain.h"
#include "NoisePilot3/unknown/DiskManFront.h"
#include "NoisePilot3/unknown/DiskManRequestFront.h"
#include "NoisePilot3/unknown/HeapBase.h"

// ---- element classes (minimal views) ---------------------------------------------------

// RTTI: base CHeapBase, vftable 0x0028EEAC (scalar deleting destructor 0x000D40AC,
// operator= 0x000D40C8, operator== 0x000D352C).
class CNP3Preset : public CHeapBase {
public:
    CNP3Preset();                                                     // 0x000D3496
    virtual ~CNP3Preset();                                            // 0x000D3F9D
    virtual CNP3Preset& operator=(const CNP3Preset& other);           // slot 1
    virtual BOOL operator==(const CNP3Preset& other);                 // slot 2

    u8 m_body[0xC0 - 4];
};
PON_SIZE(CNP3Preset, 0xC0);

// No vftable (not in RTTI). The key is the first halfword: operator== is inline
// (CChain<CNP3PresetData>::find and operator== compare it directly).
class CNP3PresetData {
public:
    CNP3PresetData();                                                 // 0x000D1486
    ~CNP3PresetData();                                                // 0x000D18B8 (jmp 0x000D180F)
    CNP3PresetData& operator=(const CNP3PresetData& other);           // 0x000D18BD
    BOOL operator==(const CNP3PresetData& other) const { return m_id == other.m_id; }

    u16 m_id;          // 0x00
    u8 m_body[0x0E];   // 0x02
};
PON_SIZE(CNP3PresetData, 0x10);

// RTTI: base CHeapBase, vftable 0x0028E804 with 25 slots (slot 24 is _purecall).
// The derived instance classes append operator= (slot 25) and operator== (slot
// 26, 0x000EB872, one folded body for all three).
class CNP3Instance : public CHeapBase {
public:
    virtual ~CNP3Instance();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void vf17();
    virtual void vf18();
    virtual void vf19();
    virtual void vf20();
    virtual void vf21();
    virtual void vf22();
    virtual void vf23();
    virtual void vf24();
};

// RTTI: base CNP3Instance, vftable 0x00290C2C (33 slots).
class CNP3SampleInstance : public CNP3Instance {
public:
    CNP3SampleInstance();                                                     // 0x000D6678
    virtual ~CNP3SampleInstance();                                            // 0x000D73BC
    virtual CNP3SampleInstance& operator=(const CNP3SampleInstance& other);   // slot 25 (0x000D66DE)
    virtual BOOL operator==(const CNP3SampleInstance& other);                 // slot 26

    u8 m_body[0x94 - 4];
};
PON_SIZE(CNP3SampleInstance, 0x94);

// RTTI: base CNP3Instance, vftable 0x0028F194 (30 slots).
class CNP3PresetInstance : public CNP3Instance {
public:
    CNP3PresetInstance();                                                     // 0x000D41F7
    virtual ~CNP3PresetInstance();                                            // 0x000D4FC3
    virtual CNP3PresetInstance& operator=(const CNP3PresetInstance& other);   // slot 25 (0x000D4244)
    virtual BOOL operator==(const CNP3PresetInstance& other);                 // slot 26

    u8 m_body[0xF4 - 4];
};
PON_SIZE(CNP3PresetInstance, 0xF4);

// RTTI: base CNP3Instance, vftable 0x00291A0C (30 slots).
class CNP3SequenceInstance : public CNP3Instance {
public:
    CNP3SequenceInstance();                                                       // 0x000D7760
    virtual ~CNP3SequenceInstance();                                              // 0x000D7C6B
    virtual CNP3SequenceInstance& operator=(const CNP3SequenceInstance& other);   // slot 25 (0x000D7793)
    virtual BOOL operator==(const CNP3SequenceInstance& other);                   // slot 26

    u8 m_body[0x88 - 4];
};
PON_SIZE(CNP3SequenceInstance, 0x88);

// ---- the instances ------------------------------------------------------------------------
// Every member these instances define is an explicit specialization (declared
// here, before anything instantiates it; defined in ChainInstances.cpp).
#define NP3_CHAIN_INSTANCE_DECLARATIONS(T)                                                   \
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
    template <> void NP3New<CChain<T> >(CChain<T> * &p, u32 count)

NP3_CHAIN_INSTANCE_DECLARATIONS(CDiskManRequestFront);
NP3_CHAIN_INSTANCE_DECLARATIONS(CDiskManFrontFile);
NP3_CHAIN_INSTANCE_DECLARATIONS(CNP3Preset);
NP3_CHAIN_INSTANCE_DECLARATIONS(CNP3PresetData);
NP3_CHAIN_INSTANCE_DECLARATIONS(CNP3SampleInstance);
NP3_CHAIN_INSTANCE_DECLARATIONS(CNP3PresetInstance);
NP3_CHAIN_INSTANCE_DECLARATIONS(CNP3SequenceInstance);

// Members whose code the linker folded across instances: each is defined once,
// for the instance in whose part of the block the kept copy lies; the other
// instances' symbols are mapped in config/symbols.d/ChainInstances.tsv.
template <> BOOL CChain<CDiskManRequestFront>::allocLink(CChainLink<CDiskManRequestFront>** out);   // 0x00015BAC
template <> s32 CChain<CNP3PresetData>::getFirst() const;                                             // 0x00013833
template <> CNP3SequenceInstance* CChain<CNP3SequenceInstance>::operator[](u32 index);              // 0x00014878
template <> BOOL CChain<CNP3PresetInstance>::findData(const CNP3PresetInstance* key, CNP3PresetInstance** out,
                                                      s32 direction, s32 start);                    // 0x00014536
template <> BOOL CChainLink<CDiskManFrontFile>::setData(const CDiskManFrontFile& data);              // 0x00015ECE
template <> BOOL CChainLink<CNP3SampleInstance>::setData(const CNP3SampleInstance& data);            // 0x000167A5
