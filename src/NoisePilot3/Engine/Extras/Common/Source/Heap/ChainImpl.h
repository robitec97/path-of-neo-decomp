// ChainImpl.h - the code of the CChain<T> members, written once for every
// element type T, for translation units that bind CChain<T> instances to their
// original addresses with explicit specializations (one PON_FUNC per address):
//
//   template <> PON_FUNC(0x00011D6C) BOOL CChain<CDiskManRequestFront>::remove(s32 index, CDiskManRequestFront* out) {
//       return NP3ChainImpl::remove(this, index, out);
//   }
//
// The helpers are forced inline, so each specialization holds the whole body,
// as each MSVC instance does; calls to other members stay calls (members bound
// elsewhere are non-inline specializations or PON_REFs). The bodies follow
// Heap.cpp's CChain<CHeapRecord> instance (the first one reconstructed; see
// Chain.h for the data layout) with the inlining MSVC chose for the instances in
// ChainInstances.cpp: isEmpty() is inlined (getCount() == 0), CChainLink's
// destructor and setData() are called out of line. Element comparisons and
// copies go through pointers so that clang keeps them virtual where the
// element's operator= / operator== are virtual (MSVC did not devirtualize them).
#pragma once
#include "Chain.h"
#include "Heap.h"

// Names an allocation for a memory tracker; empty in this build (folded with
// every other empty function at 0x00023ECD; Heap.cpp binds it).
void NP3_NameAllocation_00023ECD(const void* p, const char* name);

// Whether MSVC inlined CChainLink<T>::setData() into CChain<T>::add() (it did
// for element types whose operator= / operator== are not virtual).
template <class T>
struct NP3ChainInlineSetData {
    enum { value = 0 };
};

namespace NP3ChainImpl {

#define NP3_CHAIN_INLINE inline __attribute__((always_inline))

// *a == *b through pointers (keeps a virtual operator== virtual).
template <class T>
NP3_CHAIN_INLINE BOOL equal(T* a, const T* b) {
    return *a == *b;
}

// ---- CChainLink<T> ----------------------------------------------------------------

template <class T>
NP3_CHAIN_INLINE BOOL linkSetData(CChainLink<T>* link, const T& data) {
    T* d = &link->m_data;
    *d = data;
    return *d == data;
}

// `delete[]` of a link array (flags & 2) or `delete` of one link (flags & 1 frees).
template <class T>
NP3_CHAIN_INLINE void* linkVectorDeletingDestructor(CChainLink<T>* self, u32 flags, void* dtor) {
    if (flags & 2) {
        u32* cookie = (u32*)self - 1;
        eh_vector_destructor_iterator_001F92F8(self, sizeof(*self), *cookie, dtor);
        if (flags & 1)
            CChainLink<T>::operator delete[](cookie);
        return cookie;
    }
    self->~CChainLink();
    if (flags & 1)
        CChainLink<T>::operator delete(self);
    return self;
}

// ---- NP3New / NP3Delete --------------------------------------------------------

// `p = count ? new T[count] : new T` as MSVC 7.1 compiled it: the array form
// stores the count in front of the elements and constructs them through the
// runtime's eh vector constructor iterator (ctor/dtor passed by address).
template <class T>
NP3_CHAIN_INLINE void np3New(T*& p, u32 count, void* ctor, void* dtor) {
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

template <class T>
NP3_CHAIN_INLINE void np3DeleteLinks(CChainLink<T>*& p, BOOL array) {
    if (p) {
        if (!array)
            delete p;
        else
            p->vectorDeletingDestructor(3);
        CHeap::trackFree(p);
        p = NULL;
    }
}

// ---- CChain<T> -----------------------------------------------------------------

template <class T>
NP3_CHAIN_INLINE void construct(CChain<T>* self) {
    self->m_isSetup = 0;
    self->m_links = NULL;
    self->m_count = 0;
    self->m_used = 0;
    self->m_head = NULL;
    self->m_tail = NULL;
    self->m_free = NULL;
    self->m_growBy = 0;
    self->m_next = NULL;
    self->m_root = NULL;
    self->m_less = NULL;
    self->m_greater = NULL;
}

// `delete[]` of a chain array (flags & 2) or `delete` of one chain; the
// destructor is inlined in the second case.
template <class T>
NP3_CHAIN_INLINE void* vectorDeletingDestructor(CChain<T>* self, u32 flags, void* dtor) {
    if (flags & 2) {
        u32* cookie = (u32*)self - 1;
        eh_vector_destructor_iterator_001F92F8(self, sizeof(*self), *cookie, dtor);
        if (flags & 1)
            CChain<T>::operator delete[](cookie);
        return cookie;
    }
    self->CChain<T>::~CChain();
    if (flags & 1)
        CChain<T>::operator delete(self);
    return self;
}

template <class T>
NP3_CHAIN_INLINE BOOL shutdown(CChain<T>* self) {
    NP3Delete(self->m_next, FALSE);
    NP3Delete(self->m_links, TRUE);
    self->m_count = 0;
    self->m_used = 0;
    self->m_head = NULL;
    self->m_tail = NULL;
    self->m_free = NULL;
    self->m_growBy = 0;
    self->m_root = NULL;
    self->m_less = NULL;
    self->m_greater = NULL;
    self->m_isSetup = 0;
    return TRUE;
}

// Link `index`, counted over this block and the ones after it.
template <class T>
NP3_CHAIN_INLINE BOOL getLink(const CChain<T>* self, u32 index, CChainLink<T>** out) {
    if (index < self->m_count) {
        *out = &self->m_links[index];
        return TRUE;
    }
    if (self->m_next && self->m_next->getLink(index - self->m_count, out))
        return TRUE;
    return FALSE;
}

// The same without the out-parameter (NULL when out of range), iteratively.
template <class T>
NP3_CHAIN_INLINE CChainLink<T>* getLinkFast(const CChain<T>* self, u32 index) {
    const CChain<T>* chain = self;
    while (index >= chain->m_count) {
        index -= chain->m_count;
        chain = chain->m_next;
        if (!chain)
            return NULL;
    }
    return &chain->m_links[index];
}

template <class T>
NP3_CHAIN_INLINE BOOL get(const CChain<T>* self, u32 index, T** out) {
    CChainLink<T>* link = NULL;
    if (self->m_isSetup && self->getLink(index, &link)) {
        *out = &link->m_data;
        return TRUE;
    }
    return FALSE;
}

template <class T>
NP3_CHAIN_INLINE T* getElement(CChain<T>* self, u32 index) {
    return &self->getLinkFast(index)->m_data;
}

// Moves link `index` (all used links for -1) to the free list; copies the
// element to *out first.
template <class T>
NP3_CHAIN_INLINE BOOL remove(CChain<T>* self, s32 index, T* out) {
    if (!self->m_isSetup)
        return FALSE;
    if (index == -1) {
        if (self->getCount() != 0) {
            self->m_root->m_tail->m_next = self->m_root->m_free;
            if (self->m_root->m_free)
                self->m_root->m_free->m_prev = self->m_root->m_tail;
            self->m_root->m_free = self->m_root->m_head;
            self->m_root->m_head = NULL;
            self->m_root->m_tail = NULL;
            self->m_root->m_used = 0;
        }
        return TRUE;
    }
    CChainLink<T>* link = NULL;
    if (!self->getLink(index, &link))
        return FALSE;
    if (out)
        *out = link->m_data;
    if (self->m_root->m_head == link) {
        if (link->m_next)
            link->m_next->m_prev = NULL;
        self->m_root->m_head = self->m_root->m_head->m_next;
    }
    if (self->m_root->m_tail == link) {
        if (link->m_prev)
            link->m_prev->m_next = NULL;
        self->m_root->m_tail = self->m_root->m_tail->m_prev;
    }
    if (link->m_prev)
        link->m_prev->m_next = link->m_next;
    if (link->m_next)
        link->m_next->m_prev = link->m_prev;
    link->m_prev = NULL;
    if (self->m_root->m_free == NULL) {
        link->m_next = NULL;
    } else {
        link->m_next = self->m_root->m_free;
        self->m_root->m_free->m_prev = link;
    }
    self->m_root->m_free = link;
    self->m_root->m_used--;
    return TRUE;
}

// Moves link `index` in front of link `before` (-1 = to the end).
template <class T>
NP3_CHAIN_INLINE BOOL move(CChain<T>* self, s32 index, s32 before) {
    CChainLink<T>* link = NULL;
    CChainLink<T>* target = NULL;
    if (!self->m_isSetup)
        return FALSE;
    if (index == before || self->m_root->m_head == self->m_root->m_tail)
        return TRUE;
    if (!self->getLink(index, &link))
        return FALSE;
    if (link->m_next && link->m_next->m_index == before)
        return TRUE;
    if (before != -1 && !self->getLink(before, &target))
        return FALSE;
    if (self->m_root->m_head == link) {
        self->m_root->m_head->m_next->m_prev = NULL;
        self->m_root->m_head = self->m_root->m_head->m_next;
    }
    if (self->m_root->m_tail == link) {
        self->m_root->m_tail->m_prev->m_next = NULL;
        self->m_root->m_tail = self->m_root->m_tail->m_prev;
    }
    if (link->m_prev)
        link->m_prev->m_next = link->m_next;
    if (link->m_next)
        link->m_next->m_prev = link->m_prev;
    if (before == -1) {
        link->m_prev = self->m_root->m_tail;
        link->m_next = NULL;
        self->m_root->m_tail->m_next = link;
        self->m_root->m_tail = link;
    } else {
        link->m_prev = target->m_prev;
        link->m_next = target;
        if (target->m_prev)
            target->m_prev->m_next = link;
        target->m_prev = link;
        if (target == self->m_root->m_head)
            self->m_root->m_head = link;
    }
    return TRUE;
}

// Exchanges the list positions of links a and b.
template <class T>
NP3_CHAIN_INLINE BOOL swap(CChain<T>* self, s32 a, s32 b) {
    CChainLink<T>* la = NULL;
    CChainLink<T>* lb = NULL;
    if (!self->m_isSetup)
        return FALSE;
    if (a == b || self->m_root->m_head == self->m_root->m_tail)
        return TRUE;
    if (!self->getLink(a, &la) || !self->getLink(b, &lb))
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
    CChainLink<T>* head = self->m_root->m_head;
    if (head == la)
        self->m_root->m_head = lb;
    else if (head == lb)
        self->m_root->m_head = la;
    CChainLink<T>* tail = self->m_root->m_tail;
    if (tail == la)
        self->m_root->m_tail = lb;
    else if (tail == lb)
        self->m_root->m_tail = la;
    return TRUE;
}

// Linear search from link `start` (-1: from the head, or the tail when
// direction != 1) for an element equal to *key.
template <class T>
NP3_CHAIN_INLINE BOOL find(CChain<T>* self, const T* key, CChainLink<T>** out, s32 direction, s32 start) {
    CChainLink<T>* link = NULL;
    *out = NULL;
    if (self->getCount() == 0)
        return TRUE;
    if (start == -1) {
        link = direction == 1 ? self->m_root->m_head : self->m_root->m_tail;
    } else if (!self->getLink(start, &link)) {
        return FALSE;
    }
    if (direction == 1) {
        while (link && !equal(&link->m_data, key))
            link = link->m_next;
    } else {
        while (link && !equal(&link->m_data, key))
            link = link->m_prev;
    }
    *out = link;
    return TRUE;
}

// The element found by find() (NULL when there is none).
template <class T>
NP3_CHAIN_INLINE BOOL findData(CChain<T>* self, const T* key, T** out, s32 direction, s32 start) {
    CChainLink<T>* link = NULL;
    if (!self->m_isSetup || !self->find(key, &link, direction, start))
        return FALSE;
    if (link)
        *out = &link->m_data;
    else
        *out = NULL;
    return TRUE;
}

template <class T>
NP3_CHAIN_INLINE BOOL equals(const CChain<T>* self, const CChain<T>& other) {
    if (self->m_isSetup != other.m_isSetup || self->getCount() != other.getCount())
        return FALSE;
    u32 otherCapacity = other.getCapacity();
    if (self->getCapacity() != otherCapacity || self->m_growBy != other.m_growBy)
        return FALSE;
    CChainLink<T>* la = NULL;
    CChainLink<T>* lb = NULL;
    s32 i = self->getFirst();
    s32 j = other.getFirst();
    while (i != -1) {
        if (j == -1)
            return TRUE;
        if (!self->getLink(i, &la) || !other.getLink(j, &lb) || !equal(&la->m_data, &lb->m_data))
            return FALSE;
        i = self->getNext(i);
        j = other.getNext(j);
    }
    return TRUE;
}

template <class T>
NP3_CHAIN_INLINE u32 getCapacity(const CChain<T>* self) {
    if (!self->m_next)
        return self->m_count;
    return self->m_next->getCapacity() + self->m_count;
}

template <class T>
NP3_CHAIN_INLINE s32 getFirst(const CChain<T>* self) {
    if (self->m_isSetup && self->m_root->m_head)
        return self->m_root->m_head->m_index;
    return -1;
}

template <class T>
NP3_CHAIN_INLINE s32 getNext(const CChain<T>* self, s32 index) {
    CChainLink<T>* link = NULL;
    if (self->m_isSetup && self->getLink(index, &link) && link->m_next)
        return link->m_next->m_index;
    return -1;
}

template <class T>
NP3_CHAIN_INLINE BOOL allocateLinks(CChain<T>* self, u32 count) {
    BOOL possible = FALSE;
    CHeap::getIsAllocationPossible(count * sizeof(CChainLink<T>) + 4, &possible);
    if (!possible)
        return FALSE;
    NP3New(self->m_links, count);
    if (!CHeap::s_heap || !CHeap::getInstance()->m_isSetup)
        NP3_NameAllocation_00023ECD(self->m_links, "CChainLinks");
    return TRUE;
}

// Takes the first free link (its neighbours' links to it are cleared).
template <class T>
NP3_CHAIN_INLINE BOOL allocLink(CChain<T>* self, CChainLink<T>** out) {
    if (!self->m_root->m_free)
        return FALSE;
    *out = self->m_root->m_free;
    self->m_root->m_free = self->m_root->m_free->m_next;
    if (self->m_root->m_free)
        self->m_root->m_free->m_prev = NULL;
    (*out)->m_next = NULL;
    return TRUE;
}

template <class T>
NP3_CHAIN_INLINE BOOL setup(CChain<T>* self, u32 count, u32 growBy, typename CChain<T>::Compare less,
                            typename CChain<T>::Compare greater) {
    if (self->m_isSetup == 1)
        return TRUE;
    if (count > 0xFFFFFFFFu || count > 0xFFFFFFFFu - growBy)
        return FALSE;
    if (!self->allocateLinks(count)) {
        self->shutdown();
        return FALSE;
    }
    self->m_count = count;
    self->m_used = 0;
    for (u32 i = 0; i < count; i++) {
        CChainLink<T>* link = &self->m_links[i];
        link->m_index = i;
        link->m_next = i == count - 1 ? NULL : &self->m_links[i + 1];
        link->m_prev = i == 0 ? NULL : &self->m_links[i - 1];
    }
    self->m_head = NULL;
    self->m_tail = NULL;
    self->m_next = NULL;
    self->m_free = self->m_links;
    self->m_less = less;
    self->m_growBy = growBy;
    self->m_root = self;
    self->m_greater = greater;
    self->m_isSetup = 1;
    return TRUE;
}

template <class T>
NP3_CHAIN_INLINE CChain<T>& assign(CChain<T>* self, const CChain<T>& other) {
    if (self != &other) {
        self->shutdown();
        if (other.m_isSetup == 1 &&
            self->setup(other.getCapacity(), other.m_growBy, other.m_less, other.m_greater) == 1) {
            for (s32 i = other.getFirst(); i != -1; i = other.getNext(i)) {
                T* data = NULL;
                if (other.get(i, &data) == 1)
                    self->append(data, NULL);
            }
        }
    }
    return *self;
}

// Takes a free link (growing the chain if needed), copies *data into it and
// links it in front of `before` (-1 = at the end).
template <class T>
NP3_CHAIN_INLINE BOOL add(CChain<T>* self, const T* data, s32 before, s32* outIndex) {
    CChainLink<T>* link = NULL;
    if (!self->m_isSetup || !self->grow() || !self->allocLink(&link))
        return FALSE;
    BOOL copied;
    if constexpr (NP3ChainInlineSetData<T>::value)
        copied = linkSetData(link, *data);
    else
        copied = link->setData(*data);
    if (!copied) {
        if (self->m_root->m_free == NULL) {
            link->m_next = NULL;
        } else {
            link->m_next = self->m_root->m_free;
            self->m_root->m_free->m_prev = link;
        }
        self->m_root->m_free = link;
        return FALSE;
    }
    if (outIndex)
        *outIndex = link->m_index;
    if (before == -1) {
        if (self->m_root->m_tail == NULL) {
            self->m_root->m_head = link;
        } else {
            link->m_prev = self->m_root->m_tail;
            self->m_root->m_tail->m_next = link;
        }
        self->m_root->m_tail = link;
    } else {
        CChainLink<T>* target = NULL;
        if (!self->getLink(before, &target))
            return FALSE;
        link->m_prev = target->m_prev;
        link->m_next = target;
        if (target->m_prev)
            target->m_prev->m_next = link;
        target->m_prev = link;
        if (self->m_root->m_head == NULL) {
            self->m_root->m_head = link;
            self->m_root->m_tail = link;
        } else if (target == self->m_root->m_head) {
            self->m_root->m_head = link;
        }
    }
    self->m_root->m_used++;
    return TRUE;
}

// Makes sure a free link exists: when every block is full, appends a block of
// m_growBy links (numbered after the last block's) whose links become the free list.
template <class T>
NP3_CHAIN_INLINE BOOL grow(CChain<T>* self) {
    CChain<T>* chain = self;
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
        CHeap::getIsAllocationPossible(sizeof(CChain<T>), &possible);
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

#undef NP3_CHAIN_INLINE

}  // namespace NP3ChainImpl
