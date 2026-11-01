// Heap.cpp - NoisePilot3's heap (CHeap) and the CChain<CHeapRecord> /
// CTrain<CHeapRecord> template instances it uses (0x000EE28E-0x000F0242,
// between Courier.cpp's CCourier and CHeapBase's file).
// See Heap.h, Chain.h and Train.h for the data layout and what is known and
// what is hypothesis. The generic CChain/CTrain members come first (see the note
// there), then CHeap and the CHeapRecord specializations, each part in link order.
#include "Heap.h"

#include <pon/crt.h>

#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"

#define HEAP_CPP "Z:\\M3\\Code\\NoisePilot3\\Engine\\Extras\\Common\\Source\\Heap\\Heap.cpp"

inline void* operator new(unsigned int, void* p) noexcept {
    return p;
}

// ---- other translation units -------------------------------------------------------
PON_REF(0x000E6242, &NP3_ClassNew_000E6242);
PON_REF(0x000E449A, &NP3_ClassDelete_000E449A);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);

// Rounds up / down to a multiple of align (unsigned). The NoisePilot3 copy of the
// round-down helper was folded with SX3Heap.cpp's identical one.
u32 AlignUpU32(u32 value, u32 align);
PON_REF(0x00170432, &AlignUpU32);
u32 AlignDownU32_00047480(u32 value, u32 align);
PON_REF(0x00047480, &AlignDownU32_00047480);

// Names an allocation for a memory tracker; empty in this build. The linker
// folded it with every other empty function, which is also where the link
// classes' empty destructors went: the array forms pass this address as their
// destructor. (Only one PON_REF per address and object registers.)
void NP3_NameAllocation_00023ECD(const void* p, const char* name);
PON_REF(0x00023ECD, &NP3_NameAllocation_00023ECD);

// Constructors and destructors the array forms pass to the runtime iterators,
// by address (C++ cannot take a constructor's address).
extern "C" void CChainLink_HeapRecord_Ctor_000EF7C2();
PON_REF(0x000EF7C2, &CChainLink_HeapRecord_Ctor_000EF7C2);
extern "C" void CTrainLink_Ctor_000E694E();   // folded with another instance's
PON_REF(0x000E694E, &CTrainLink_Ctor_000E694E);
extern "C" void CChain_HeapRecord_Ctor_000EE35B();
PON_REF(0x000EE35B, &CChain_HeapRecord_Ctor_000EE35B);
extern "C" void CChain_HeapRecord_Dtor_000EF6B1();
PON_REF(0x000EF6B1, &CChain_HeapRecord_Dtor_000EF6B1);

PON_REF(0x000EED2B, &CHeap::trackFree);   // same code as CHeap::trackAlloc

PON_REF(0x000F0380, &CCriticalSection::setup);
PON_REF(0x000F0325, &CCriticalSection::shutdown);
PON_REF(0x000F032D, &CCriticalSection::enter);
PON_REF(0x000F034F, &CCriticalSection::leave);
// The constructor and destructor are mapped in config/symbols.d/Heap.tsv.

PON_DATA(0x0030ACF4) CHeap* CHeap::s_heap;

// ---- test fixtures -------------------------------------------------------------------
// `this` is 0x4F000100. "chain": a CChain<CHeapRecord> that is its own root, with
// four links at 0x4E000000 (stride 0x14) listed 0 -> 1 -> 2 -> 3 ("links");
// comparators are the real ones (execute "cmps" to run them).
// PON_FIXTURE cmps: execute=0x000EE28E,0x000EE2A1,0x000EE2B4,0x000EE2C5
// PON_FIXTURE chain: poke=0x4F000100:0x0029AFE4 poke=0x4F000104:{0|1|1|1|1} poke=0x4F000108:4 poke=0x4F00010C:{0|4|4|1}
// PON_FIXTURE chain: poke=0x4F000110:{0x4E000000|0x4E000000|0x4E000014|0} poke=0x4F000114:{0x4E00003C|0x4E00003C|0x4E000000|0}
// PON_FIXTURE chain: poke=0x4F000118:{0|0x4E000050} poke=0x4F00011C:{0|2} poke=0x4F000120:0 poke=0x4F000124:0x4F000100
// PON_FIXTURE chain: poke=0x4F000128:0x4E000000 poke=0x4F00012C:0x000EE2B4 poke=0x4F000130:0x000EE2C5 use=links
// PON_FIXTURE links: poke=0x4E000000:0 poke=0x4E000004:0x4E000014 poke=0x4E000008:0 poke=0x4E00000C:{0x2000|0x3000|0x1000} poke=0x4E000010:0x10
// PON_FIXTURE links: poke=0x4E000014:1 poke=0x4E000018:0x4E000028 poke=0x4E00001C:0x4E000000 poke=0x4E000020:{0x3000|0x1010|0x2000} poke=0x4E000024:0x20
// PON_FIXTURE links: poke=0x4E000028:2 poke=0x4E00002C:0x4E00003C poke=0x4E000030:0x4E000014 poke=0x4E000034:{0x1000|0x2010|0x4000} poke=0x4E000038:0x30
// PON_FIXTURE links: poke=0x4E00003C:3 poke=0x4E000040:0 poke=0x4E000044:0x4E000028 poke=0x4E000048:{0x1000|0x2050|0x4000} poke=0x4E00004C:0x40
// "train": the chain as a CTrain (vftable, tree state) whose tree (nodes at
// 0x4D000000, stride 0x10, node i for link i) is a search tree by size: node 1
// (0x20) is the root, node 0 (0x10) its left child with optional children 5
// (0x08) and 6 (0x18), node 2 (0x30) its optional right child with optional
// children 4 (0x28) and 3 (0x40).
// PON_FIXTURE train: use=chain poke=0x4F000100:0x0029B554 poke=0x4F000134:{0|1|1|1} poke=0x4F000138:{0|1}
// PON_FIXTURE train: poke=0x4F00013C:{0x4D000010|0x4D000010|0x4D000020|0} poke=0x4F000140:0x4D000000
// PON_FIXTURE train: poke=0x4F000144:0x000EE28E poke=0x4F000148:0x000EE2A1 use=nodes
// PON_FIXTURE nodes: poke=0x4D000000:0x4D000010 poke=0x4D000004:{0|0x4D000050} poke=0x4D000008:{0|0x4D000060} poke=0x4D00000C:0x4E000000
// PON_FIXTURE nodes: poke=0x4D000010:0 poke=0x4D000014:0x4D000000 poke=0x4D000018:{0x4D000020|0x4D000020|0} poke=0x4D00001C:0x4E000014
// PON_FIXTURE nodes: poke=0x4D000020:0x4D000010 poke=0x4D000024:{0|0x4D000040} poke=0x4D000028:{0x4D000030|0} poke=0x4D00002C:0x4E000028
// PON_FIXTURE nodes: poke=0x4D000030:0x4D000020 poke=0x4D000034:0 poke=0x4D000038:0 poke=0x4D00003C:0x4E00003C
// PON_FIXTURE nodes: poke=0x4D000040:0x4D000020 poke=0x4D000044:0 poke=0x4D000048:0 poke=0x4D00004C:0x4E000050
// PON_FIXTURE nodes: poke=0x4D000050:0x4D000000 poke=0x4D000054:0 poke=0x4D000058:0 poke=0x4D00005C:0x4E000064
// PON_FIXTURE nodes: poke=0x4D000060:0x4D000000 poke=0x4D000064:0 poke=0x4D000068:0 poke=0x4D00006C:0x4E000078
// PON_FIXTURE nodes: poke=0x4E000050:4 poke=0x4E00005C:0x5000 poke=0x4E000060:0x28 poke=0x4E000064:5 poke=0x4E000070:0x6000
// PON_FIXTURE nodes: poke=0x4E000074:0x08 poke=0x4E000078:6 poke=0x4E000084:0x7000 poke=0x4E000088:0x18
// "heap": a set-up CHeap whose hole train (0x4C000000) has CTrain's vftable, so its
// virtual calls reach the original methods.
// PON_FIXTURE heap: poke=0x4F000100:0x0029AFA8 poke=0x4F000104:{0|1|1|1} poke=0x4F000108:{0|1} poke=0x4F00010C:{4|0x40}
// PON_FIXTURE heap: poke=0x4F000110:0x4B000000 poke=0x4F000114:0x4B00FFFF poke=0x4F000118:{0x100|0x10000}
// PON_FIXTURE heap: poke=0x4F00011C:{0|0x80|0xFF00} poke=0x4F000120:{4|8} poke=0x4F000124:{0|4|8}
// PON_FIXTURE heap: poke=0x4F000128:0x4C000000 poke=0x4C000000:0x0029B554 poke=0x4F00012C:{0|1}
// PON_FIXTURE heap: poke=0x4F000134:{0|1} poke=0x4F000154:{0|0x100} poke=0x4F000158:{0|2|8}
// "other": a second chain at 0x4F800100 (links at 0x4E800000) like "chain".
// PON_FIXTURE other: poke=0x4F800100:0x0029AFE4 poke=0x4F800104:{1|1|1|0} poke=0x4F800108:4 poke=0x4F80010C:{4|4|4|3}
// PON_FIXTURE other: poke=0x4F800110:0x4E800000 poke=0x4F800114:0x4E80003C poke=0x4F800118:0 poke=0x4F80011C:{0|0|0|2}
// PON_FIXTURE other: poke=0x4F800120:0 poke=0x4F800124:0x4F800100 poke=0x4F800128:0x4E800000
// PON_FIXTURE other: poke=0x4F80012C:0x000EE2B4 poke=0x4F800130:0x000EE2C5
// PON_FIXTURE other: poke=0x4E800000:0 poke=0x4E800004:0x4E800014 poke=0x4E800008:0 poke=0x4E80000C:{0x1000|0x1000|0x3000}
// PON_FIXTURE other: poke=0x4E800014:1 poke=0x4E800018:0x4E800028 poke=0x4E80001C:0x4E800000 poke=0x4E800020:{0x2000|0x1010}
// PON_FIXTURE other: poke=0x4E800028:2 poke=0x4E80002C:0x4E80003C poke=0x4E800030:0x4E800014 poke=0x4E800034:{0x1000|0x2010}
// PON_FIXTURE other: poke=0x4E80003C:3 poke=0x4E800040:0 poke=0x4E800044:0x4E800028 poke=0x4E800048:{0x4000|0x2050}
// "heap2": a second set-up heap (0x4F800100) that is not coalesced (capture() and
// getIsAllocationPossible() retry after coalescing) and never fails for good, so
// its retry loops end; tests pick it or "heap" through `this` / s_heap.
// PON_FIXTURE heap2: poke=0x4F800100:0x0029AFA8 poke=0x4F800104:1 poke=0x4F800108:0 poke=0x4F80010C:{4|0x40}
// PON_FIXTURE heap2: poke=0x4F800110:0x4B000000 poke=0x4F800114:0x4B00FFFF poke=0x4F800118:0x10000 poke=0x4F80011C:0
// PON_FIXTURE heap2: poke=0x4F800120:8 poke=0x4F800124:0 poke=0x4F800128:0x4C000000 poke=0x4F80012C:0
// PON_FIXTURE heap2: poke=0x4F800134:1 poke=0x4F800154:0 poke=0x4F800158:0
// "instance": CHeap::s_heap is the heap at `this` (execute "getinst" to get it back).
// PON_FIXTURE instance: poke=0x0030ACF4:{0|0x4F000100|0x4F000100|0x4F000100}
// PON_FIXTURE getinst: execute=0x000EED20,0x000EE4AE

// ==== CChain<T> / CTrain<T> members ====================================================
// Defined before anything instantiates CChain<CHeapRecord>: clang ignores attributes
// (PON_FUNC) on out-of-line template members defined after the class was instantiated.

// PON_TEST: conv=thiscall ret=ptr
template <class T> PON_FUNC(0x000EE35B) CChain<T>::CChain() {
    m_isSetup = 0;
    m_links = NULL;
    m_count = 0;
    m_used = 0;
    m_head = NULL;
    m_tail = NULL;
    m_free = NULL;
    m_growBy = 0;
    m_next = NULL;
    m_root = NULL;
    m_less = NULL;
    m_greater = NULL;
}

// Link `index`, counted over this block and the ones after it.
// PON_TEST: conv=thiscall args={0|3|4|5|9|-1},ptr ret=int use=chain
// PON_TEST: poke=0x4F000120:{0|0x4F800100|0x4F800100} poke=0x4F800108:{2|8} poke=0x4F800128:0x4E800000
template <class T> PON_FUNC(0x000EE38A) BOOL CChain<T>::getLink(u32 index, CChainLink<T>** out) const {
    if (index < m_count) {
        *out = &m_links[index];
        return TRUE;
    }
    if (m_next && m_next->getLink(index - m_count, out))
        return TRUE;
    return FALSE;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int use=nodes poke=0x40000108:{0|0x4D000020|0x4D000030}
template <class T> PON_FUNC(0x000EE3C5) BOOL CTrain<T>::getRightmost(CTrainLink<T>* node, CTrainLink<T>** out) {
    while (node->m_right)
        node = node->m_right;
    *out = node;
    return TRUE;
}

// In-order predecessor.
// PON_TEST: conv=thiscall args={0x4D000000|0x4D000010|0x4D000020|0x4D000030},ptr ret=int use=nodes seeds=128
// PON_TEST: poke=0x4D000004:{0|0|0x4D000030} poke=0x4D000000:{0x4D000010|0x4D000020|0} execute=0x000EE3C5
template <class T> PON_FUNC(0x000EE3E0) BOOL CTrain<T>::getPredecessor(CTrainLink<T>* node, CTrainLink<T>** out) {
    if (node->m_left)
        return getRightmost(node->m_left, out);
    for (;;) {
        CTrainLink<T>* parent = node->m_parent;
        if (!parent) {
            *out = NULL;
            break;
        }
        if (node == parent->m_right) {
            *out = parent;
            break;
        }
        node = parent;
    }
    return TRUE;
}

// *greater = the index of the greater of elements a and b (by the chain's
// comparators), -1 when they are equal.
// PON_TEST: conv=thiscall args={0|1|2|3},{0|1|2|3},ptr ret=int seeds=128 use=chain use=cmps
// PON_TEST: stub=0x000EE527:{0|1|1|1|1} out=0x000EE527:1:{0x4E00000C|0x4E000020|0x4E000034|0x4E000048}
template <class T> PON_FUNC(0x000EE41D) BOOL CChain<T>::compare(s32 a, s32 b, s32* greater) {
    T* ea = NULL;
    T* eb = NULL;
    if (a == b) {
        *greater = -1;
        return TRUE;
    }
    if (!get(a, &ea)) {
        RimTrace("CChain::compare():  Failed to get element A!\n");
        return FALSE;
    }
    if (!get(b, &eb)) {
        RimTrace("CChain::compare():  Failed to get element B!\n");
        return FALSE;
    }
    if (m_greater(ea, eb) == 1)
        *greater = a;
    else if (m_less(ea, eb) == 1)
        *greater = b;
    else
        *greater = -1;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|2|4|-1},ptr ret=int use=chain execute=0x000EE38A
template <class T> PON_FUNC(0x000EE527) BOOL CChain<T>::get(u32 index, T** out) const {
    CChainLink<T>* link = NULL;
    if (m_isSetup && getLink(index, &link)) {
        *out = &link->m_data;
        return TRUE;
    }
    return FALSE;
}

// PON_TEST: conv=thiscall args=int ret=ptr
template <class T> PON_FUNC(0x000EE55B) T* CChain<T>::getElement(u32 index) {
    return &getLinkFast(index)->m_data;
}

// Moves link `index` (all used links for -1) to the free list; copies the
// element to *out first.
// PON_TEST: conv=thiscall args={-1|0|1|2|3|-1},{0|0x40100100|0x4E000014} ret=int seeds=256 use=chain
// PON_TEST: execute=0x000CA874,0x000EE38A
template <class T> PON_FUNC(0x000EE56A) BOOL CChain<T>::remove(s32 index, T* out) {
    if (!m_isSetup)
        return FALSE;
    if (index == -1) {
        if (!isEmpty()) {
            m_root->m_tail->m_next = m_root->m_free;
            if (m_root->m_free)
                m_root->m_free->m_prev = m_root->m_tail;
            m_root->m_free = m_root->m_head;
            m_root->m_head = NULL;
            m_root->m_tail = NULL;
            m_root->m_used = 0;
        }
        return TRUE;
    }
    CChainLink<T>* link = NULL;
    if (!getLink(index, &link))
        return FALSE;
    if (out)
        *out = link->m_data;
    if (m_root->m_head == link) {
        if (link->m_next)
            link->m_next->m_prev = NULL;
        m_root->m_head = m_root->m_head->m_next;
    }
    if (m_root->m_tail == link) {
        if (link->m_prev)
            link->m_prev->m_next = NULL;
        m_root->m_tail = m_root->m_tail->m_prev;
    }
    if (link->m_prev)
        link->m_prev->m_next = link->m_next;
    if (link->m_next)
        link->m_next->m_prev = link->m_prev;
    link->m_prev = NULL;
    if (m_root->m_free == NULL) {
        link->m_next = NULL;
    } else {
        link->m_next = m_root->m_free;
        m_root->m_free->m_prev = link;
    }
    m_root->m_free = link;
    m_root->m_used--;
    return TRUE;
}

// Moves link `index` in front of link `before` (-1 = to the end).
// PON_TEST: conv=thiscall args={0|1|2|3},{-1|0|1|2|3|7} ret=int seeds=256 use=chain execute=0x000EE38A
template <class T> PON_FUNC(0x000EE6A5) BOOL CChain<T>::move(s32 index, s32 before) {
    CChainLink<T>* link = NULL;
    CChainLink<T>* target = NULL;
    if (!m_isSetup)
        return FALSE;
    if (index == before || m_root->m_head == m_root->m_tail)
        return TRUE;
    if (!getLink(index, &link))
        return FALSE;
    if (link->m_next && link->m_next->m_index == before)
        return TRUE;
    if (before != -1 && !getLink(before, &target))
        return FALSE;
    if (m_root->m_head == link) {
        m_root->m_head->m_next->m_prev = NULL;
        m_root->m_head = m_root->m_head->m_next;
    }
    if (m_root->m_tail == link) {
        m_root->m_tail->m_prev->m_next = NULL;
        m_root->m_tail = m_root->m_tail->m_prev;
    }
    if (link->m_prev)
        link->m_prev->m_next = link->m_next;
    if (link->m_next)
        link->m_next->m_prev = link->m_prev;
    if (before == -1) {
        link->m_prev = m_root->m_tail;
        link->m_next = NULL;
        m_root->m_tail->m_next = link;
        m_root->m_tail = link;
    } else {
        link->m_prev = target->m_prev;
        link->m_next = target;
        if (target->m_prev)
            target->m_prev->m_next = link;
        target->m_prev = link;
        if (target == m_root->m_head)
            m_root->m_head = link;
    }
    return TRUE;
}

// Exchanges the list positions of links a and b.
// PON_TEST: conv=thiscall args={0|1|2|3},{0|1|2|3|7} ret=int seeds=256 use=chain execute=0x000EE38A
template <class T> PON_FUNC(0x000EE7EB) BOOL CChain<T>::swap(s32 a, s32 b) {
    CChainLink<T>* la = NULL;
    CChainLink<T>* lb = NULL;
    if (!m_isSetup)
        return FALSE;
    if (a == b || m_root->m_head == m_root->m_tail)
        return TRUE;
    if (!getLink(a, &la) || !getLink(b, &lb))
        return FALSE;
    CChainLink<T>* aNext = la->m_next;
    CChainLink<T>* aPrev = la->m_prev;
    if (la == lb->m_next) {
        la->m_next = lb;
    } else {
        la->m_next = lb->m_next;
        if (lb->m_next)
            lb->m_next->m_prev = la;
    }
    if (la == lb->m_prev) {
        la->m_prev = lb;
    } else {
        la->m_prev = lb->m_prev;
        if (lb->m_prev)
            lb->m_prev->m_next = la;
    }
    if (lb == aNext) {
        lb->m_next = la;
    } else {
        lb->m_next = aNext;
        if (aNext)
            aNext->m_prev = lb;
    }
    if (lb == aPrev) {
        lb->m_prev = la;
    } else {
        lb->m_prev = aPrev;
        if (aPrev)
            aPrev->m_next = lb;
    }
    CChainLink<T>* head = m_root->m_head;
    if (head == la)
        m_root->m_head = lb;
    else if (head == lb)
        m_root->m_head = la;
    CChainLink<T>* tail = m_root->m_tail;
    if (tail == la)
        m_root->m_tail = lb;
    else if (tail == lb)
        m_root->m_tail = la;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|2|3|9} ret=int use=chain execute=0x000EE38A
template <class T> PON_FUNC(0x000EE912) s32 CChain<T>::getNext(s32 index) const {
    CChainLink<T>* link = NULL;
    if (m_isSetup && getLink(index, &link) && link->m_next)
        return link->m_next->m_index;
    return -1;
}

// PON_TEST: conv=thiscall args={0|1|2|3|9} ret=int use=chain execute=0x000EE38A
template <class T> PON_FUNC(0x000EE945) s32 CChain<T>::getPrev(s32 index) const {
    CChainLink<T>* link = NULL;
    if (m_isSetup && getLink(index, &link) && link->m_prev)
        return link->m_prev->m_index;
    return -1;
}

// Linear search from link `start` (-1: from the head, or the tail when
// direction != 1) for an element equal to *key.
// PON_TEST: conv=thiscall args=ptr,ptr,{1|0|-1},{-1|-1|0|2|9} ret=int seeds=256 use=chain
// PON_TEST: poke=0x40000100:{0x1000|0x2000|0x4000|0x2050|0x5000} execute=0x000CA874,0x000EE38A
template <class T> PON_FUNC(0x000EE978) BOOL CChain<T>::find(const T* key, CChainLink<T>** out, s32 direction, s32 start) {
    CChainLink<T>* link = NULL;
    *out = NULL;
    if (isEmpty())
        return TRUE;
    if (start == -1) {
        link = direction == 1 ? m_root->m_head : m_root->m_tail;
    } else if (!getLink(start, &link)) {
        return FALSE;
    }
    if (direction == 1) {
        while (link && !(link->m_data == *key))
            link = link->m_next;
    } else {
        while (link && !(link->m_data == *key))
            link = link->m_prev;
    }
    *out = link;
    return TRUE;
}

// Index of the element with the greatest key, -1 when the tree is empty.
// PON_TEST: conv=thiscall ret=int use=train execute=0x000EE3C5
template <class T> PON_FUNC(0x000EEA0C) s32 CTrain<T>::getLargest() {
    if (m_trainSetup && m_treeRoot) {
        CTrainLink<T>* node;
        getRightmost(m_treeRoot, &node);
        return node->m_link->m_index;
    }
    return -1;
}

// Best fit: the element with the smallest key not less than *key (exact match
// preferred); *outIndex = -1 when there is none.
// PON_TEST: conv=thiscall args=ptr,ptr ret=int seeds=256 use=train use=cmps execute=0x000CA874
// PON_TEST: poke=0x40000104:{0|0x10|0x11|0x40|0x41|0x80|0x81}
template <class T> PON_FUNC(0x000EEA36) BOOL CTrain<T>::findBestFit(const T* key, s32* outIndex) {
    CTrainLink<T>* best = NULL;
    if (!m_trainSetup)
        return FALSE;
    *outIndex = -1;
    if (this->isEmpty())
        return TRUE;
    CTrainLink<T>* node = m_treeRoot;
    if (!node)
        return TRUE;
    for (;;) {
        T* data = &node->m_link->m_data;
        if (m_keyGreater(data, key) == 1) {
            best = node;
            node = node->m_left;
        } else if (m_keyLess(data, key) == 1) {
            node = node->m_right;
        } else {
            break;
        }
        if (!node) {
            node = best;
            break;
        }
    }
    if (node)
        *outIndex = node->m_link->m_index;
    return TRUE;
}

// Unlinks a node from the tree; a node with two children is replaced by its
// in-order predecessor.
// PON_TEST: conv=thiscall args={0x4D000000|0x4D000010|0x4D000020|0x4D000030|0x4D000040|0x4D000050} ret=int seeds=256 use=train
// PON_TEST: poke=0x4D000014:{0x4D000000|0|0x4D000000} execute=0x000EE3E0,0x000EE3C5
template <class T> PON_FUNC(0x000EEAB1) BOOL CTrain<T>::removeNode(CTrainLink<T>* node) {
    CTrainLink<T>* child;
    if (node->m_left == NULL) {
        if (node->m_right == NULL) {
            if (node == m_treeRoot)
                m_treeRoot = NULL;
            else if (node == node->m_parent->m_left)
                node->m_parent->m_left = NULL;
            else
                node->m_parent->m_right = NULL;
            node->m_parent = NULL;
            return TRUE;
        }
        child = node->m_right;
    } else if (node->m_right != NULL) {
        CTrainLink<T>* pred = NULL;
        getPredecessor(node, &pred);
        removeNode(pred);
        if (node->m_left)
            node->m_left->m_parent = pred;
        if (node->m_right)
            node->m_right->m_parent = pred;
        if (node->m_parent) {
            if (node == node->m_parent->m_left)
                node->m_parent->m_left = pred;
            else
                node->m_parent->m_right = pred;
        }
        pred->m_parent = node->m_parent;
        pred->m_left = node->m_left;
        pred->m_right = node->m_right;
        if (node == m_treeRoot)
            m_treeRoot = pred;
        else
            node->m_parent = NULL;
        node->m_left = NULL;
        node->m_right = NULL;
        return TRUE;
    } else {
        child = node->m_left;
    }
    if (node == m_treeRoot) {
        child->m_parent = NULL;
        m_treeRoot = child;
    } else {
        if (node == node->m_parent->m_left)
            node->m_parent->m_left = child;
        else
            node->m_parent->m_right = child;
        child->m_parent = node->m_parent;
    }
    node->m_left = NULL;
    node->m_right = NULL;
    node->m_parent = NULL;
    return TRUE;
}

// One partition step over [*lo, *hi] around the element at *lo; links are
// swapped in the list, so *lo/*hi follow the swapped boundary links.
// The order and the list neighbours come from stubs (compare() writes the
// index of the greater element), so that every case of the boundary
// bookkeeping after a swap is reached.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=int seeds=512 use=chain
// PON_TEST: poke=0x40000100:{0|1|0|2} poke=0x40100100:{3|2|3|0} out=0x000EE41D:2:{-1|0|1|2|3}
// PON_TEST: stub=0x000EE912:{-1|0|1|2|3} stub=0x000EE945:{-1|0|1|2|3} poke=0x4F000104:1
template <class T> PON_FUNC(0x000EEB94) BOOL CChain<T>::partition(s32* pLo, s32* pHi, s32* pPivot) {
    s32 greater = -1;
    BOOL crossed = FALSE;
    s32 lo = *pLo;
    s32 hi = *pHi;
    s32 pivot = lo;
    while (!crossed) {
        while (!crossed) {
            compare(lo, pivot, &greater);
            if (greater == lo && greater != -1)
                break;
            lo = getNext(lo);
            crossed = lo == getNext(hi);
        }
        while (!crossed) {
            compare(hi, pivot, &greater);
            if (greater == pivot && greater != -1)
                break;
            hi = getPrev(hi);
            crossed = hi == getPrev(lo);
        }
        if (crossed)
            break;
        swap(lo, hi);
        if (*pLo == lo)
            *pLo = hi;
        else if (*pLo == hi)
            *pLo = lo;
        if (*pHi == hi)
            *pHi = lo;
        else if (*pHi == lo)
            *pHi = hi;
        // The two links changed places: so do the indices, then both move on.
        s32 swapped = lo;
        lo = hi;
        hi = swapped;
        lo = getNext(lo);
        crossed = lo == getNext(hi);
        if (!crossed) {
            hi = getPrev(hi);
            crossed = hi == getPrev(lo);
        }
    }
    if (pivot != hi) {
        swap(pivot, hi);
        if (*pLo == pivot)
            *pLo = hi;
        else if (*pLo == hi)
            *pLo = pivot;
        if (*pHi == pivot)
            *pHi = hi;
        else if (*pHi == hi)
            *pHi = pivot;
    }
    *pPivot = pivot;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=int seeds=256 use=chain use=other
// PON_TEST: execute=0x000EEFA7,0x00013833,0x000EE38A,0x000EE912 argmask=0x000EEFA7:0:0 argmask=0x000EEFA7:1:0
// (argmask: the harness counts the original's register saves `push esi` / `push edi`,
// scheduled after the first body instruction, as arguments of the first getCapacity() call.)
template <class T> PON_FUNC(0x000EEED3) BOOL CChain<T>::operator==(const CChain& other) const {
    if (m_isSetup != other.m_isSetup || getCount() != other.getCount())
        return FALSE;
    u32 otherCapacity = other.getCapacity();
    if (getCapacity() != otherCapacity || m_growBy != other.m_growBy)
        return FALSE;
    CChainLink<T>* la = NULL;
    CChainLink<T>* lb = NULL;
    s32 i = getFirst();
    s32 j = other.getFirst();
    while (i != -1) {
        if (j == -1)
            return TRUE;
        if (!getLink(i, &la) || !other.getLink(j, &lb) || !(la->m_data == lb->m_data))
            return FALSE;
        i = getNext(i);
        j = other.getNext(j);
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000108:{0|4|0x10} poke=0x4F000120:{0|0x4F800100}
template <class T> PON_FUNC(0x000EEFA7) u32 CChain<T>::getCapacity() const {
    if (!m_next)
        return m_count;
    return m_next->getCapacity() + m_count;
}

// Day-Stout-Warren: rotate right until the tree is a vine (right spine), then
// compress it with left rotations.
// The test uses the complete 7-node tree with a matching count (the real
// rotations then stay inside it) and a zeroed NULL node. A chain that is not set
// up counts 0 elements, so the compression runs ~2^31 rotations (a timeout in
// both versions): such seeds are kept rare.
// PON_TEST: conv=thiscall ret=int seeds=256 use=train execute=0x000CB5D4,0x000CB62C stub=0x000CA874:{0|0|1}
// PON_TEST: poke=0x4F000124:0x4F000100 poke=0x4F00010C:7 poke=0x4F00013C:0x4D000010
// PON_TEST: poke=0x4D000004:0x4D000050 poke=0x4D000008:0x4D000060 poke=0x4D000018:0x4D000020
// PON_TEST: poke=0x4D000024:0x4D000040 poke=0x4D000028:0x4D000030
// PON_TEST: poke=0x00000000:0 poke=0x00000004:0 poke=0x00000008:0 poke=0x0000000C:0
// PON_TEST: poke=0x4F000104:{0|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1}
template <class T> PON_FUNC(0x000EEFC0) BOOL CTrain<T>::balance() {
    CTrainLink<T>* node;
    if (!m_trainSetup)
        return FALSE;
    if (this->isEmpty() == 1 || !m_unbalanced)
        return TRUE;
    for (node = m_treeRoot; node;) {
        if (node->m_left)
            rotateRight(node, &node);
        else
            node = node->m_right;
    }
    u32 n = this->getCount() - 1;
    for (u32 m = n >> 1; m != 0; m = n >> 1) {
        node = m_treeRoot;
        for (u32 k = m; k != 0; k--) {
            rotateLeft(node, &node);
            node = node->m_right;
        }
        n -= m + 1;
    }
    m_unbalanced = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=int use=train
template <class T> PON_FUNC(0x000EF068) BOOL CTrain<T>::update(s32 index) {
    if (!m_trainSetup)
        return FALSE;
    CTrainLink<T>* node = &m_nodes[index];
    removeNode(node);
    insertNode(node);
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|2},{0|2|3} ret=int seeds=256 use=chain
// PON_TEST: out=0x000EEB94:2:{0|1|2|3} stub=0x000EE912:{-1|1|2|3} stub=0x000EE945:{-1|0|1|2}
template <class T> PON_FUNC(0x000EF098) BOOL CChain<T>::quickSort(s32 lo, s32 hi) {
    s32 pivot = -1;
    if (lo != hi) {
        partition(&lo, &hi, &pivot);
        s32 p = pivot;
        s32 before = getPrev(p);
        if (before != -1 && p != lo && lo != before)
            quickSort(lo, before);
        s32 after = getNext(p);
        if (after != -1 && p != hi && after != hi)
            quickSort(after, hi);
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=chain
template <class T> PON_FUNC(0x000EF17B) BOOL CChain<T>::sort() {
    if (!m_isSetup)
        return FALSE;
    s32 last = getLast();
    s32 first = getFirst();
    return quickSort(first, last);
}

// PON_TEST: conv=thiscall ret=int use=chain
template <class T> PON_FUNC(0x000EF66F) BOOL CChain<T>::shutdown() {
    NP3Delete(m_next, FALSE);
    NP3Delete(m_links, TRUE);
    m_count = 0;
    m_used = 0;
    m_head = NULL;
    m_tail = NULL;
    m_free = NULL;
    m_growBy = 0;
    m_root = NULL;
    m_less = NULL;
    m_greater = NULL;
    m_isSetup = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|4|0x100} ret=int use=instance use=getinst poke=0x4F000104:{0|1}
// PON_TEST: stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
template <class T> PON_FUNC(0x000EF6BC) BOOL CChain<T>::allocateLinks(u32 count) {
    BOOL possible = FALSE;
    CHeap::getIsAllocationPossible(count * sizeof(CChainLink<T>) + 4, &possible);
    if (!possible)
        return FALSE;
    NP3New(m_links, count);
    if (!CHeap::s_heap || !CHeap::getInstance()->m_isSetup)
        NP3_NameAllocation_00023ECD(m_links, "CChainLinks");
    return TRUE;
}

// PON_TEST: conv=thiscall ret=ptr
template <class T> PON_FUNC(0x000EF7D6) CTrain<T>::CTrain() {
    m_trainSetup = 0;
    m_nodes = NULL;
    m_keyLess = NULL;
    m_keyGreater = NULL;
    m_treeRoot = NULL;
}

// Tree search by key, then by identity (start address).
// PON_TEST: conv=thiscall args=ptr,ptr,int,int ret=int seeds=256 use=train execute=0x000CA874,0x000EE2A1
// PON_TEST: poke=0x40000100:{0x1000|0x2000|0x2010|0x2050|0x5000} poke=0x40000104:{0x10|0x40|0x80}
template <class T> PON_FUNC(0x000EF7F9) BOOL CTrain<T>::find(const T* key, CChainLink<T>** out, s32 direction, s32 start) {
    *out = NULL;
    if (!this->isEmpty()) {
        CTrainLink<T>* node = m_treeRoot;
        while (node) {
            T* data = &node->m_link->m_data;
            if (m_keyGreater(key, data) == 1)
                node = node->m_right;
            else if (*data == *key)
                break;
            else
                node = node->m_left;
        }
        if (node)
            *out = node->m_link;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={-1|0|1|2|3},{0|0x40100100} ret=int use=train stub=0x000EEAB1:{0|1|1}
template <class T> PON_FUNC(0x000EF856) BOOL CTrain<T>::remove(s32 index, T* out) {
    if (!m_trainSetup)
        return FALSE;
    if (index == -1) {
        clearNodes(m_treeRoot);
    } else {
        CTrainLink<T>* node = &m_nodes[index];
        if (!removeNode(node))
            return FALSE;
        node->m_link = NULL;
    }
    return CChain<T>::remove(index, out) != 0;
}

// PON_TEST: conv=thiscall args={0x4D000000|0x4D000010|0x4D000020} ret=int use=train
template <class T> PON_FUNC(0x000EF8A9) BOOL CTrain<T>::clearNodes(CTrainLink<T>* node) {
    if (node->m_left) {
        clearNodes(node->m_left);
        node->m_left = NULL;
    }
    if (node->m_right) {
        clearNodes(node->m_right);
        node->m_right = NULL;
    }
    if (node == m_treeRoot)
        m_treeRoot = NULL;
    else
        node->m_parent = NULL;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=train
template <class T> PON_FUNC(0x000EF8EB) BOOL CTrain<T>::shutdown() {
    CChain<T>::shutdown();
    NP3Delete(m_nodes, TRUE);
    m_unbalanced = 0;
    m_keyLess = NULL;
    m_keyGreater = NULL;
    m_treeRoot = NULL;
    m_trainSetup = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|1|4|0x100} ret=int use=instance use=getinst poke=0x4F000104:{0|1}
// PON_TEST: stub=0x000EF6BC:{0|1|1} stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
template <class T> PON_FUNC(0x000EF914) BOOL CTrain<T>::allocateLinks(u32 count) {
    if (!CChain<T>::allocateLinks(count))
        return FALSE;
    BOOL possible = FALSE;
    CHeap::getIsAllocationPossible(count * sizeof(CTrainLink<T>) + 4, &possible);
    if (!possible)
        return FALSE;
    NP3New(m_nodes, count);
    if (!CHeap::s_heap || !CHeap::getInstance()->m_isSetup)
        NP3_NameAllocation_00023ECD(m_nodes, "CTrainLinks");
    return TRUE;
}

// PON_TEST: conv=thiscall args={1|2|4|-1},{0|2|-2},ptr,ptr ret=int use=chain poke=0x4F000104:{0|0|1}
// PON_TEST: stub=0x000EF6BC:{0|1|1}
template <class T> PON_FUNC(0x000EFA1B) BOOL CChain<T>::setup(u32 count, u32 growBy, Compare less, Compare greater) {
    if (m_isSetup == 1)
        return TRUE;
    if (count > 0xFFFFFFFFu || count > 0xFFFFFFFFu - growBy)
        return FALSE;
    if (!allocateLinks(count)) {
        shutdown();
        return FALSE;
    }
    m_count = count;
    m_used = 0;
    for (u32 i = 0; i < count; i++) {
        CChainLink<T>* link = &m_links[i];
        link->m_index = i;
        link->m_next = i == count - 1 ? NULL : &m_links[i + 1];
        link->m_prev = i == 0 ? NULL : &m_links[i - 1];
    }
    m_head = NULL;
    m_tail = NULL;
    m_next = NULL;
    m_free = m_links;
    m_less = less;
    m_growBy = growBy;
    m_root = this;
    m_greater = greater;
    m_isSetup = 1;
    return TRUE;
}

// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=ptr use=other execute=0x00013833,0x000EE912,0x000EE38A
// PON_TEST: poke=0x4F800104:{0|1|1} stub=0x000EFA1B:{0|1|1} execute=0x000EE527 poke=0x4F800100:0x0029AFE4
// PON_TEST: poke=0x4F000100:0x0029AFE4 argmask=0x00013833:0:0
// (argmask: the harness counts the original's `push edi`, a register save right
// before the getFirst() call, as an argument of that call.)
template <class T> PON_FUNC(0x000EFBE9) CChain<T>& CChain<T>::operator=(const CChain& other) {
    if (this != &other) {
        shutdown();
        if (other.m_isSetup == 1 && setup(other.getCapacity(), other.m_growBy, other.m_less, other.m_greater) == 1) {
            for (s32 i = other.getFirst(); i != -1; i = other.getNext(i)) {
                T* data = NULL;
                if (other.get(i, &data) == 1)
                    append(data, NULL);
            }
        }
    }
    return *this;
}

// PON_TEST: conv=thiscall args={1|4},ptr,ptr,ptr,ptr ret=int poke=0x4F000134:{0|0|1} stub=0x000EFA1B:{0|1|1}
template <class T> PON_FUNC(0x000EFC63) BOOL CTrain<T>::setup(u32 count, Compare keyLess, Compare keyGreater, Compare less, Compare greater) {
    BOOL result = FALSE;
    if (m_trainSetup == 1)
        return TRUE;
    if (!CChain<T>::setup(count, 0, less, greater)) {
        shutdown();
    } else {
        m_unbalanced = 0;
        m_treeRoot = NULL;
        m_keyLess = keyLess;
        m_keyGreater = keyGreater;
        m_trainSetup = 1;
        result = TRUE;
    }
    return result;
}

// 0x000EFCD9: bound to its address as a compiled template member, with its test
// (config/generated_functions.d/StaticInitializers.tsv). With PON_FUNC here clang
// also put the deleting destructor (??_G, 0x000EFCBD) into this PON section, and
// the port bound that copy to 0x000EFCD9 and nothing to 0x000EFCBD (changed for
// the port, 2026-11-01).
template <class T> CTrain<T>::~CTrain() {
    shutdown();
}

// Takes a free link (growing the chain if needed), copies *data into it and
// links it in front of `before` (-1 = at the end).
// PON_TEST: conv=thiscall args={0x40000100|0x4E000060},{-1|-1|0|2|3|9},{0|0x40200100} ret=int seeds=256 use=chain
// PON_TEST: poke=0x4E000060:0x1111 poke=0x4E000064:0x2222
// PON_TEST: stub=0x000EFFE6:{0|1|1|1} stub=0x00015BAC:{0|1|1|1} out=0x00015BAC:0:{0x4E000050|0x4E000050|0x4E000054}
// PON_TEST: execute=0x000EE38A poke=0x4E000050:4 poke=0x4E000054:{0|0x4E000014} poke=0x4E000058:{0|0x4E000028}
template <class T> PON_FUNC(0x000EFEBD) BOOL CChain<T>::add(const T* data, s32 before, s32* outIndex) {
    CChainLink<T>* link = NULL;
    if (!m_isSetup || !grow() || !allocLink(&link))
        return FALSE;
    link->m_data = *data;
    if (!(link->m_data == *data)) {
        if (m_root->m_free == NULL) {
            link->m_next = NULL;
        } else {
            link->m_next = m_root->m_free;
            m_root->m_free->m_prev = link;
        }
        m_root->m_free = link;
        return FALSE;
    }
    if (outIndex)
        *outIndex = link->m_index;
    if (before == -1) {
        if (m_root->m_tail == NULL) {
            m_root->m_head = link;
        } else {
            link->m_prev = m_root->m_tail;
            m_root->m_tail->m_next = link;
        }
        m_root->m_tail = link;
    } else {
        CChainLink<T>* target = NULL;
        if (!getLink(before, &target))
            return FALSE;
        link->m_prev = target->m_prev;
        link->m_next = target;
        if (target->m_prev)
            target->m_prev->m_next = link;
        target->m_prev = link;
        if (m_root->m_head == NULL) {
            m_root->m_head = link;
            m_root->m_tail = link;
        } else if (target == m_root->m_head) {
            m_root->m_head = link;
        }
    }
    m_root->m_used++;
    return TRUE;
}

// Makes sure a free link exists: when every block is full, appends a block of
// m_growBy links (numbered after the last block's) whose links become the free list.
// PON_TEST: conv=thiscall ret=int seeds=256 use=chain poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F00010C:{4|4|3|6} poke=0x4F00011C:{0|2|2|2} poke=0x4F000120:{0|0|0x4F800100}
// PON_TEST: execute=0x000EEFA7 stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
// PON_TEST: out=0x000F00DB:0:0x4F900100 stub=0x000EFA1B:{0|1|1} poke=0x4F80011C:{0|2}
// PON_TEST: poke=0x4F800104:1 poke=0x4F800108:2 poke=0x4F80010C:2 poke=0x4F800124:0x4F000100 poke=0x4F800120:0
// PON_TEST: poke=0x4F900108:{0|2} poke=0x4F900128:0x4E900000
template <class T> PON_FUNC(0x000EFFE6) BOOL CChain<T>::grow() {
    CChain* chain = this;
    while (chain->m_root->getCount() == chain->m_root->getCapacity()) {
        if (chain->m_growBy == 0)
            return FALSE;
        if (chain->m_next) {
            chain = chain->m_next;
            continue;
        }
        if (chain->m_root->getCapacity() > 0xFFFFFFFFu - chain->m_growBy)
            return FALSE;
        BOOL possible = FALSE;
        CHeap::getIsAllocationPossible(sizeof(CChain), &possible);
        if (!possible)
            return FALSE;
        NP3New(chain->m_next, 0);
        if (!chain->m_next->setup(chain->m_growBy, chain->m_growBy, NULL, NULL)) {
            NP3Delete(chain->m_next, FALSE);
            return TRUE;
        }
        s32 base = chain->m_links[chain->m_count - 1].m_index + 1;
        for (u32 i = 0; i < chain->m_next->m_count; i++)
            chain->m_next->m_links[i].m_index = base + i;
        chain->m_next->m_used = 0;
        chain->m_next->m_head = NULL;
        chain->m_next->m_tail = NULL;
        chain->m_next->m_free = NULL;
        chain->m_next->m_root = chain->m_root;
        chain->m_root->m_free = chain->m_next->m_links;
        return TRUE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=ptr poke=0x4F800134:{0|1|1} stub=0x000EFC63:{0|1|1}
// PON_TEST: execute=0x000EEFA7 poke=0x4F800120:0 poke=0x4F800108:{1|4}
template <class T> PON_FUNC(0x000F0170) CTrain<T>& CTrain<T>::operator=(const CTrain& other) {
    if (this != &other) {
        shutdown();
        CChain<T>::operator=(other);
        if (other.m_trainSetup == 1 &&
            setup(other.getCapacity(), other.m_keyLess, other.m_keyGreater, other.m_less, other.m_greater) == 1)
            m_unbalanced = other.m_unbalanced;
    }
    return *this;
}

// PON_TEST: conv=thiscall args=ptr,{-1|0|2},{0|0x40200100} ret=int use=train
// PON_TEST: stub=0x000EFEBD:{0|1|1|1} out=0x000EFEBD:2:{0|1|3|9} execute=0x000EE38A stub=0x000CF706:{0|1|1}
template <class T> PON_FUNC(0x000F01BE) BOOL CTrain<T>::add(const T* data, s32 before, s32* outIndex) {
    BOOL result = FALSE;
    s32 index = -1;
    CChainLink<T>* link = NULL;
    if (!m_trainSetup || !CChain<T>::add(data, before, &index))
        return FALSE;
    if (this->getLink(index, &link)) {
        CTrainLink<T>* node = &m_nodes[index];
        node->m_link = link;
        if (insertNode(node)) {
            result = TRUE;
            if (outIndex)
                *outIndex = index;
            return result;
        }
    }
    this->remove(index, NULL);
    return result;
}

// ==== CHeap and the CHeapRecord instances' explicit specializations ======================
PON_SIZE(CChainLink<CHeapRecord>, 0x14);
PON_SIZE(CTrainLink<CHeapRecord>, 0x10);
PON_SIZE(CChain<CHeapRecord>, 0x34);
PON_SIZE(CTrain<CHeapRecord>, 0x4C);
PON_OFFSET(CChain<CHeapRecord>, m_root, 0x24);
PON_OFFSET(CChain<CHeapRecord>, m_greater, 0x30);
PON_OFFSET(CTrain<CHeapRecord>, m_keyGreater, 0x48);

// Template members whose CHeapRecord instance the linker folded with another
// instance's identical code.
PON_REF(0x0001B635, &CChain<CHeapRecord>::getLinkFast);
PON_REF(0x00015BAC, &CChain<CHeapRecord>::allocLink);
PON_REF(0x00013833, &CChain<CHeapRecord>::getFirst);
PON_REF(0x000CA66D, &CChain<CHeapRecord>::getLast);
PON_REF(0x000CA874, &CChain<CHeapRecord>::isEmpty);
PON_REF(0x000CF706, &CTrain<CHeapRecord>::insertNode);
PON_REF(0x000CB5D4, &CTrain<CHeapRecord>::rotateRight);
PON_REF(0x000CB62C, &CTrain<CHeapRecord>::rotateLeft);
PON_REF(0x000D8EED, &NP3Delete<CChain<CHeapRecord> >);
// NP3Delete<CTrain<CHeapRecord> > is the same code (0x000D8EED): config/symbols.d/Heap.tsv.
PON_REF(0x000F0F5A, &NP3Delete<CTrainLink<CHeapRecord> >);

// ---- hole comparators (CTrain ordering by size, CChain ordering by address) ----------
// PON_TEST: args=ptr,ptr ret=int poke=0x40000104:{0|1|0x80000000} poke=0x40100104:{0|1|0x80000000}
PON_FUNC(0x000EE28E) BOOL CompareHoleSizeLess(const CHeapRecord* a, const CHeapRecord* b) {
    return a->m_size < b->m_size;
}

// PON_TEST: args=ptr,ptr ret=int poke=0x40000104:{0|1|0x80000000} poke=0x40100104:{0|1|0x80000000}
PON_FUNC(0x000EE2A1) BOOL CompareHoleSizeGreater(const CHeapRecord* a, const CHeapRecord* b) {
    return b->m_size < a->m_size;
}

// PON_TEST: args=ptr,ptr ret=int poke=0x40000100:{0|1|0x80000000} poke=0x40100100:{0|1|0x80000000}
PON_FUNC(0x000EE2B4) BOOL CompareHoleStartLess(const CHeapRecord* a, const CHeapRecord* b) {
    return a->m_start < b->m_start;
}

// PON_TEST: args=ptr,ptr ret=int poke=0x40000100:{0|1|0x80000000} poke=0x40100100:{0|1|0x80000000}
PON_FUNC(0x000EE2C5) BOOL CompareHoleStartGreater(const CHeapRecord* a, const CHeapRecord* b) {
    return b->m_start < a->m_start;
}

// ---- CHeap construction ----------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000EE2D6) CHeap::CHeap() {
    m_isSetup = 0;
    m_shutdownPending = 0;
    m_align = 0;
    m_pool = NULL;
    m_poolLast = NULL;
    m_capacity = 0;
    m_used = 0;
    m_maxAllocs = 0;
    m_allocCount = 0;
    m_peakUsed = 0;
    m_peakAllocs = 0;
    m_coalesced = 1;
}

// PON_TEST: conv=thiscall ret=void poke=0x0030ACF4:{0|0x4F000100}
PON_FUNC(0x000EE315) CHeap::~CHeap() {
    RimTrace("CHeap::~CHeap():  Heap has been destroyed!\n");
    s_heap = NULL;
}

// ---- CHeap singleton -------------------------------------------------------------------
// PON_TEST: ret=int poke=0x0030ACF4:{0|0|0x4F000100} stub=0x00046AC8:{0|0x40000100|0x40000100}
PON_FUNC(0x000EE4AE) BOOL CHeap::create() {
    if (s_heap == NULL) {
        void* mem = SXAlloc_Alloc(sizeof(CHeap), "NP3 Heap Object", 1, HEAP_CPP, 411);
        s_heap = mem ? new (mem) CHeap : NULL;
    }
    return TRUE;
}

// PON_TEST: ret=ptr poke=0x0030ACF4:{0|0x4F000100}
PON_FUNC(0x000EED20) CHeap* CHeap::getInstance() {
    create();
    return s_heap;
}

// Allocation tracking hook (also used for frees); its body is compiled out.
// PON_TEST: args=ptr,int ret=int use=instance use=getinst poke=0x4F000104:{0|1}
PON_FUNC(0x000EED2B) BOOL CHeap::trackAlloc(void* p, u32 size) {
    if (s_heap && getInstance()->m_isSetup) {
    }
    return TRUE;
}

// ---- CHeap holes ---------------------------------------------------------------------------
// Inserts a free block in address order, merging it with the holes that end at
// its start and begin at its end.
// PON_TEST: conv=thiscall args={0x4B001000|0x4B002000|0x4B003000},{0x40|0x1000} ret=int seeds=512 use=heap
// PON_TEST: stub=0x000CA874:{0|0|1} stub=0x00014878:{0x40000100|0x40100100|0x40200100}
// PON_TEST: argmask=0x000CA874:0:0 argmask=0x000CA874:1:0 argmask=0x000CA874:2:0
// PON_TEST: poke=0x40000100:{0x4B000000|0x4B000FC0|0x4B002000} poke=0x40000104:{0x40|0x1000}
// PON_TEST: poke=0x40100100:{0x4B003000|0x4B002000|0x4B001040} poke=0x40100104:{0x40|0x1000}
// PON_TEST: poke=0x40200100:{0x4B004000|0x4B001000} poke=0x40200104:{0x40|0x1000}
// PON_TEST: stub=0x00013833:{0|1|-1} stub=0x000EE912:{1|2|-1|-1} stub=0x000EE945:{0|-1|1} stub=0x000CA66D:{2|-1}
// (argmask: the harness counts the original's register saves, pushed after the
// first body instruction, as arguments of the isEmpty() call.)
PON_FUNC(0x000EED47) BOOL CHeap::addHole(u32 start, u32 size) {
    CTrain<CHeapRecord>* holes = m_holes;
    CHeapRecord hole;
    hole.m_start = start;
    hole.m_size = size;
    s32 next = -1;
    if (!holes->isEmpty()) {
        s32 i;
        for (i = holes->getFirst(); i != -1; i = m_holes->getNext(i)) {
            if ((*m_holes)[i]->m_start > hole.m_start)
                break;
        }
        next = i;
        s32 prev = next == -1 ? m_holes->getLast() : m_holes->getPrev(next);
        while (prev != -1) {
            CHeapRecord* before = (*m_holes)[prev];
            if (before->m_start + before->m_size != hole.m_start)
                break;
            hole.m_start = before->m_start;
            hole.m_size += before->m_size;
            m_holes->remove(prev, NULL);
            prev = next == -1 ? m_holes->getLast() : m_holes->getPrev(next);
        }
        while (next != -1) {
            CHeapRecord* after = (*m_holes)[next];
            if (hole.m_start + hole.m_size != after->m_start)
                break;
            hole.m_size += after->m_size;
            s32 following = m_holes->getNext(next);
            m_holes->remove(next, NULL);
            next = following;
        }
    }
    if (!m_holes->add(&hole, next, NULL)) {
        RimTrace("CHeap::addHole():  Failed to add new hole to list!\n");
        return FALSE;
    }
    return TRUE;
}

// Takes the best-fitting hole of at least `size` bytes out of the train.
// PON_TEST: conv=thiscall args={0x40|0x1000},ptr ret=int use=heap
// PON_TEST: stub=0x000EEA36:{0|1|1|1} out=0x000EEA36:1:{-1|0|2}
PON_FUNC(0x000EEE62) BOOL CHeap::removeHole(u32 size, CHeapRecord* out) {
    CHeapRecord key;
    s32 index = -1;
    key.m_size = size;
    if (!m_holes->findBestFit(&key, &index)) {
        RimTrace("CHeap::removeHole():  Failed to find best-fit hole!\n");
        return FALSE;
    }
    if (index == -1) {
        RimTrace("CHeap::removeHole():  Could not find large enough hole for %u bytes!\n", size);
        return FALSE;
    }
    if (!m_holes->remove(index, out)) {
        RimTrace("CHeap::removeHole():  Failed to remove best-fit hole!\n");
        return FALSE;
    }
    return TRUE;
}

// ---- CHeap release -----------------------------------------------------------------------------
// PON_TEST: conv=thiscall args={0x4B000040|0x4B001000} ret=int use=heap stub=0x000EED47:{0|1|1}
// PON_TEST: poke=0x4B000000:{0x80|0x40} poke=0x4B000FC0:0x40
PON_FUNC(0x000EF117) BOOL CHeap::release(void* p) {
    BOOL result = FALSE;
    if (!m_isSetup)
        return FALSE;
    m_cs.enter();
    u32* block = (u32*)((u8*)p - m_align);
    u32 size = *block;
    if (addHole((u32)block, size)) {
        m_used -= size;
        m_allocCount--;
        result = TRUE;
    } else {
        RimTrace("CHeap::release():  Could not add hole for removed allocation!\n");
    }
    m_cs.leave();
    if (m_shutdownPending == 1)
        shutdown();
    return result;
}

// PON_TEST: args={0|0x40000100},int,int,int,int ret=void use=instance execute=0x000EED20,0x000EE4AE
// PON_TEST: poke=0x4F000104:{0|1|1} stub=0x000EF117:{0|1}
PON_FUNC(0x000EF1A1) void NP3_HeapDelete(void* p, int a2, int a3, int a4, int a5) {
    CHeap* heap;
    if (!CHeap::s_heap || !(heap = CHeap::getInstance())->m_isSetup) {
        operator delete(p);
        return;
    }
    if (p && !heap->release(p))
        RimTrace("HEAP:  Heap is corrupted!\n");
}

// ---- CHeap coalescing ------------------------------------------------------------------------
// Sorts the holes by address and merges neighbours that touch.
// PON_TEST: conv=thiscall ret=int seeds=256 use=heap poke=0x4F00012C:{0|0|0|1}
// PON_TEST: stub=0x000EF17B:{0|1|1|1} stub=0x00013833:{-1|0|0} stub=0x000EE912:{1|1|-1|2|-1}
// PON_TEST: stub=0x00014878:{0x40000100|0x40100100|0x40200100} stub=0x000EF068:{0|1|1} stub=0x000EF856:{0|1|1|1}
// PON_TEST: poke=0x40000100:{0x4B000000|0x4B001000} poke=0x40000104:{0x40|0x1000}
// PON_TEST: poke=0x40100100:{0x4B000040|0x4B002000} poke=0x40100104:{0x40|0x1000}
// PON_TEST: poke=0x40200100:{0x4B000080|0x4B001040} poke=0x40200104:{0x40|0x1000}
PON_FUNC(0x000EF1E2) BOOL CHeap::coalesce() {
    BOOL result = FALSE;
    BOOL ok = TRUE;
    if (!m_isSetup)
        return FALSE;
    if (m_coalesced == 1)
        return TRUE;
    RimTrace("CHeap::coalesce():  Coalescing...\n");
    m_cs.enter();
    if (!m_holes->sort()) {
        RimTrace("CHeap::coalesce():  Failed to sort holes!\n");
    } else {
        for (s32 i = m_holes->getFirst(); i != -1; i = m_holes->getNext(i)) {
            CHeapRecord* hole = (*m_holes)[i];
            u32 size = hole->m_size;
            for (s32 j = m_holes->getNext(i); j != -1; j = m_holes->getNext(i)) {
                CHeapRecord* next = (*m_holes)[j];
                if (hole->m_start + hole->m_size != next->m_start)
                    break;
                u32 nextSize = next->m_size;
                if (!m_holes->remove(j, NULL)) {
                    RimTrace("CHeap::coalesce():  Failed to remove hole!\n");
                    ok = FALSE;
                    break;
                }
                hole->m_size += nextSize;
            }
            if (!ok)
                goto leave;
            if (hole->m_size != size && !m_holes->update(i)) {
                RimTrace("CHeap::coalesce():  Failed to relocate combined hole in tree!\n");
                goto leave;
            }
        }
        m_holes->balance();
        m_coalesced = 1;
        result = TRUE;
    }
leave:
    m_cs.leave();
    return result;
}

// ---- CHeap allocation --------------------------------------------------------------------------
// Takes `size` bytes (plus an `align`-byte header holding the total) from the
// best-fitting hole; on failure, coalesces once and retries.
// PON_TEST: conv=thiscall this={0x4F000100|0x4F800100} args={0|0x10|0x40|0x100|0xFFFFFFC0},ptr ret=int seeds=256
// PON_TEST: use=heap use=heap2 poke=0x4F00012C:1 stub=0x00170432:{0x10|0x40|0x100|0xFFFFFF00}
// PON_TEST: stub=0x000EEE62:{0|1|1|1} out=0x000EEE62:1:{0x4B000000|0x4B001000}
// PON_TEST: out=0x000EEE62:1@4:{0x50|0x80|0x1000} stub=0x000EED47:{0|1|1}
PON_FUNC(0x000EF31B) BOOL CHeap::capture(u32 size, void** out) {
    BOOL result = FALSE;
    CHeapRecord hole;
    if (!m_isSetup)
        return FALSE;
    *out = NULL;
    m_cs.enter();
    for (;;) {
        u32 align = m_align;
        u32 total = AlignUpU32(size, align) + align;
        u32 available = m_capacity - m_used;
        if (total > available) {
            RimTrace("CHeap::capture():  Out of memory!  Requested %i bytes, but only %i bytes free!\n", total,
                     available);
        } else if (m_allocCount >= m_maxAllocs) {
            RimTrace("CHeap::capture():  Out of allocations!\n");
        } else if (!removeHole(total, &hole)) {
            RimTrace("CHeap::capture():  Failed to retrieve hole for allocation!\n");
        } else if (hole.m_size != total && !addHole(hole.m_start + total, hole.m_size - total)) {
            addHole(hole.m_start, hole.m_size);
            RimTrace("CHeap::capture():  Failed to add leftover hole!\n");
        } else {
            m_used += total;
            *out = (void*)(m_align + hole.m_start);
            *(u32*)hole.m_start = total;
            m_allocCount++;
            if (m_used > m_peakUsed)
                m_peakUsed = m_used;
            if (m_allocCount > m_peakAllocs)
                m_peakAllocs = m_allocCount;
            result = TRUE;
            break;
        }
        if (m_coalesced == 1)
            break;
        coalesce();
    }
    m_cs.leave();
    return result;
}

// Whether `size` bytes could be captured now (coalescing once if not); TRUE
// when NoisePilot3 has no heap.
// PON_TEST: args={0x10|0x40|0x1000},ptr ret=int seeds=256 use=heap use=heap2 use=getinst poke=0x4F00012C:1
// PON_TEST: poke=0x0030ACF4:{0|0x4F000100|0x4F800100|0x4F800100} execute=0x00170432
// PON_TEST: stub=0x000CA874:{0|0|1} stub=0x000EEA0C:{0|1} stub=0x00014878:{0x40200100|0x40300100}
// PON_TEST: poke=0x40200104:{0x40|0x80} poke=0x40300104:0x2000
PON_FUNC(0x000EF426) BOOL CHeap::getIsAllocationPossible(u32 size, BOOL* possible) {
    if (!s_heap) {
        *possible = TRUE;
        return TRUE;
    }
    CHeap* heap = getInstance();
    if (!heap->m_isSetup) {
        *possible = TRUE;
        return TRUE;
    }
    BOOL done = FALSE;
    BOOL ok = FALSE;
    for (;;) {
        heap->m_cs.enter();
        u32 align = heap->m_align;
        u32 total = AlignUpU32(size, align) + align;
        if (heap->m_allocCount >= heap->m_maxAllocs) {
            RimTrace("CHeap::getIsAllocationPossible():  Out of allocations (%i/%i)!\n", heap->m_allocCount,
                     heap->m_maxAllocs);
        } else if (total > heap->m_capacity - heap->m_used) {
            RimTrace("CHeap::getIsAllocationPossible():  Not enough memory (%i/%i)!\n", total,
                     heap->m_capacity - heap->m_used);
        } else {
            CTrain<CHeapRecord>* holes = heap->m_holes;
            if (holes->isEmpty() == 1) {
                RimTrace("CHeap::getIsAllocationPossible():  No holes left!\n");
            } else {
                u32 largest = (*holes)[holes->getLargest()]->m_size;
                if (largest < total) {
                    RimTrace("CHeap::getIsAllocationPossible():  Last hole (size %u) not large enough for allocation "
                             "(size %u)!\n",
                             largest, total);
                } else {
                    ok = TRUE;
                    done = TRUE;
                }
            }
        }
        heap->m_cs.leave();
        if (done || heap->m_coalesced == 1)
            break;
        heap->coalesce();
    }
    *possible = ok;
    return TRUE;
}

// ---- link arrays -------------------------------------------------------------------------------
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
template <> PON_FUNC(0x000EF52E) void* CChainLink<CHeapRecord>::vectorDeletingDestructor(u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)this - 1;
        eh_vector_destructor_iterator_001F92F8(this, sizeof(*this), *cookie, (void*)&NP3_NameAllocation_00023ECD);
        if (flags & 1)
            operator delete[](cookie);
        return cookie;
    }
    if (flags & 1)
        operator delete(this);
    return this;
}

// PON_TEST: args=ptr,{0|1} ret=void poke=0x40000100:{0|0x40800100} use=instance use=getinst
template <> PON_FUNC(0x000EF572) void NP3Delete<CChainLink<CHeapRecord> >(CChainLink<CHeapRecord>*& p, BOOL array) {
    if (p) {
        if (!array)
            delete p;
        else
            p->vectorDeletingDestructor(3);
        CHeap::trackFree(p);
        p = NULL;
    }
}

// PON_TEST: args={0|1|0x40},int,int,int,int ret=ptr use=instance use=getinst poke=0x4F000104:{0|1|1}
// PON_TEST: stub=0x000EF31B:{0|1|1} out=0x000EF31B:1
PON_FUNC(0x000EF5A1) void* NP3_HeapNew(u32 size, int a2, int a3, int a4, int a5) {
    void* p = NULL;
    CHeap* heap;
    if (!CHeap::s_heap || !(heap = CHeap::getInstance())->m_isSetup)
        return operator new(size);
    if (size == 0)
        size = 1;
    if (!heap->capture(size, &p)) {
        RimTrace("HEAP:  Out of memory!\n");
        return NULL;
    }
    return p;
}

// Coalesces when the train holds at least half the records, then rebalances it.
// PON_TEST: conv=thiscall ret=int use=heap poke=0x4C000004:{0|1} poke=0x4C000024:0x4C000000
// PON_TEST: poke=0x4C00000C:{0|1|2|4|8} stub=0x000EF1E2:{0|1|1} stub=0x000EEFC0:{0|1|1}
PON_FUNC(0x000EF5FB) BOOL CHeap::update() {
    if (!m_isSetup)
        return FALSE;
    if (m_holes->getCount() >= m_maxAllocs >> 1 && !coalesce()) {
        RimTrace("CHeap::update():  Failed to coalesce!\n");
        return FALSE;
    }
    BOOL result = FALSE;
    m_cs.enter();
    if (m_holes->balance())
        result = TRUE;
    else
        RimTrace("CHeap::update():  Failed to balance Train!\n");
    m_cs.leave();
    return result;
}

// `p = count ? new T[count] : new T` as MSVC 7.1 compiled it: the array form
// stores the count in front of the elements and constructs them through the
// runtime's eh vector constructor iterator.
template <class T>
inline void NP3NewImpl(T*& p, u32 count, void* ctor, void* dtor) {
    u32 bytes = count ? count * sizeof(T) : sizeof(T);
    if (count == 0) {
        p = new T;
    } else {
        u32* block = (u32*)T::operator new[](count * sizeof(T) + 4);
        T* array = NULL;
        if (block) {
            *block = count;
            array = (T*)(block + 1);
            eh_vector_constructor_iterator_001F93BA(array, sizeof(T), count, ctor, dtor);
        }
        p = array;
    }
    CHeap::trackAlloc(p, bytes);
}

// The harness counts the original's `push edi` (a register save scheduled after
// the first body instruction) as a second argument of 0x000E6242: argmask hides it.
// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100} argmask=0x000E6242:1:0
template <> PON_FUNC(0x000EF722) void NP3New<CChainLink<CHeapRecord> >(CChainLink<CHeapRecord>*& p, u32 count) {
    NP3NewImpl(p, count, (void*)&CChainLink_HeapRecord_Ctor_000EF7C2, (void*)&NP3_NameAllocation_00023ECD);
}

// The harness counts the original's `push edi` (a register save scheduled after
// the first body instruction) as a second argument of 0x000E6242: argmask hides it.
// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100} argmask=0x000E6242:1:0
template <> PON_FUNC(0x000EF982) void NP3New<CTrainLink<CHeapRecord> >(CTrainLink<CHeapRecord>*& p, u32 count) {
    NP3NewImpl(p, count, (void*)&CTrainLink_Ctor_000E694E, (void*)&NP3_NameAllocation_00023ECD);
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4} poke=0x4F000100:0x0029AFE4
template <> PON_FUNC(0x000EFAD9) void* CChain<CHeapRecord>::vectorDeletingDestructor(u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)this - 1;
        eh_vector_destructor_iterator_001F92F8(this, sizeof(*this), *cookie,
                                               (void*)&CChain_HeapRecord_Dtor_000EF6B1);
        if (flags & 1)
            operator delete[](cookie);
        return cookie;
    }
    this->CChain::~CChain();
    if (flags & 1)
        operator delete(this);
    return this;
}

// ---- CHeap shutdown ----------------------------------------------------------------------------------
// Frees the pool once no allocation is outstanding (otherwise the last
// release() does it), then destroys and frees the heap object itself.
// PON_TEST: conv=thiscall ret=int use=heap poke=0x4F000124:{0|0|1} poke=0x4F000110:{0|0x4B000000}
PON_FUNC(0x000EFB2A) BOOL CHeap::shutdown() {
    if (m_allocCount != 0) {
        m_shutdownPending = 1;
        if (m_used != 0)
            RimTrace("CHeap::shutdown():  Possible leak of %i bytes found!\n", m_used);
        return TRUE;
    }
    if (m_pool) {
        SXAlloc_Free(m_pool, 1);
        m_pool = NULL;
    }
    m_poolLast = NULL;
    if (m_cs.m_isSetup == 1)
        m_cs.shutdown();
    if (m_isSetup == 1) {
        if (m_used != 0)
            RimTrace("CHeap::shutdown():  Leak of %i bytes found!\n", m_used);
        else
            RimTrace("CHeap::shutdown():  No Heap leaks detected!\n");
    }
    m_align = 0;
    m_capacity = 0;
    m_used = 0;
    m_maxAllocs = 0;
    m_allocCount = 0;
    m_peakUsed = 0;
    m_peakAllocs = 0;
    m_isSetup = 0;
    m_holes->shutdown();
    NP3Delete(m_holes, FALSE);
    this->~CHeap();
    SXAlloc_Free(this, 1);
    return TRUE;
}

// ---- CHeap setup --------------------------------------------------------------------------------------
// The pool holds the allocations; the hole records (one CChainLink and one
// CTrainLink per possible allocation) are allocated separately but counted
// against `size`.
// PON_TEST: conv=thiscall args={0|0x100|0x100|0x1000|0x10000},{0|1|4|4|0x100},{0|4|0x40|0x40} ret=int seeds=256
// PON_TEST: poke=0x4F000100:0x0029AFA8 poke=0x4F000104:{0|0|0|1} poke=0x4F000134:0
// PON_TEST: stub=0x000F0380:{0|1|1|1} stub=0x000E6242:{0|0x40800100|0x40800100}
// PON_TEST: stub=0x000EFC63:{0|1|1|1} stub=0x00046AC8:{0|0x40900000|0x40900000}
// PON_TEST: execute=0x00047480,0x00170432 stub=0x000EED47:{0|1|1}
PON_FUNC(0x000EFD17) BOOL CHeap::setup(u32 size, u32 count, u32 align) {
    BOOL result = FALSE;
    const char* error;
    if (m_isSetup == 1)
        return TRUE;
    if (align < 4) {
        RimTrace("CHeap::setup():  Align factor must be %i or greater!\n", 4);
        return FALSE;
    }
    if (size == 0) {
        RimTrace("CHeap::setup():  Cannot setup Heap for 0 bytes!\n");
        return FALSE;
    }
    if (count == 0) {
        RimTrace("CHeap::setup():  Cannot setup Heap for 0 allocations!\n");
        return FALSE;
    }
    if (!m_cs.setup()) {
        error = "CHeap::setup():  Could not setup critical section!\n";
    } else {
        m_align = align;
        m_maxAllocs = count;
        m_capacity = size;
        m_coalesced = 1;
        u32 recordBytes = count * (sizeof(CChainLink<CHeapRecord>) + sizeof(CTrainLink<CHeapRecord>));
        if (recordBytes >= size) {
            error = "CHeap::setup():  Pool too small for recordkeeping!\n";
        } else {
            m_capacity = size - recordBytes;
            m_holes = new CTrain<CHeapRecord>;
            NP3_NameAllocation_00023ECD(m_holes, "CHeap Hole Tree");
            if (!m_holes->setup(count, CompareHoleSizeLess, CompareHoleSizeGreater, CompareHoleStartLess,
                                CompareHoleStartGreater)) {
                error = "CHeap::setup():  Failed to setup record list!\n";
            } else {
                u8* pool = (u8*)SXAlloc_Alloc(m_capacity, "NP3 Heap", 1, HEAP_CPP, 560);
                if (pool == NULL) {
                    error = "CHeap::setup():  Could not allocate memory pool!\n";
                } else {
                    m_pool = pool;
                    m_poolLast = pool + m_capacity - 1;
                    memset(pool, 0, m_capacity);
                    m_used = 0;
                    m_allocCount = 0;
                    u32 a = m_align;
                    m_capacity = AlignDownU32_00047480(m_capacity, a);
                    if (m_capacity <= a) {
                        error = "CHeap::setup():  After space for recordkeeping, pool is too small for even 1 "
                                "allocation!\n";
                    } else if (!addHole(AlignUpU32((u32)pool, a), m_capacity)) {
                        error = "CHeap::setup():  Could not add initial hole!\n";
                    } else {
                        m_peakUsed = 0;
                        m_peakAllocs = 0;
                        m_shutdownPending = 0;
                        m_isSetup = 1;
                        return TRUE;
                    }
                }
            }
        }
    }
    RimTrace(error);
    shutdown();
    return result;
}

// The harness counts the original's `push edi` (a register save scheduled after
// the first body instruction) as a second argument of 0x000E6242: argmask hides it.
// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100} argmask=0x000E6242:1:0
template <> PON_FUNC(0x000F00DB) void NP3New<CChain<CHeapRecord> >(CChain<CHeapRecord>*& p, u32 count) {
    NP3NewImpl(p, count, (void*)&CChain_HeapRecord_Ctor_000EE35B, (void*)&CChain_HeapRecord_Dtor_000EF6B1);
}

// Every member of the CHeapRecord instances is emitted here (the generated
// functions in config/generated_functions.d/Heap.tsv are validated from them).
template class CChainLink<CHeapRecord>;
template class CChain<CHeapRecord>;
template class CTrain<CHeapRecord>;

