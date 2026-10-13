// Chain.h - CChain<T>, NoisePilot3's chained array list, and its element CChainLink<T>.
//
// Class name and its RTTI: ".?AV?$CChain@VCHeapRecord@@@@" (vftable 0x0029AFE4 for
// T = CHeapRecord). The only method name with direct evidence is compare() (its
// RIMTRACE messages say "CChain::compare()"); the other names are descriptive.
// The element type's name is a hypothesis: link arrays are named "CChainLinks"
// for the (compiled-out) allocation-naming hook. The header's real path is
// unknown; it sits next to Heap.cpp, the file whose CHeapRecord instance is
// reconstructed.
//
// Storage: a chain owns `m_count` links in one array; when it is full and has a
// growth step, further blocks (CChain objects with their own arrays) hang off
// m_next. Every block points to the first one (m_root), which alone keeps the
// list state: the doubly linked list of used links (head, tail, count) and the
// singly linked list of free links. Links are identified by m_index, their
// position over all blocks.
//
// Out-of-line members are defined in Heap.cpp (that is where the CHeapRecord
// instances live). Members marked "(other file)" were folded by the linker with
// identical code of another instantiation; Heap.cpp maps them with PON_REF.
#pragma once
#include <pon/pon.h>

// NoisePilot3 class-level allocation (the code of every class's operator
// new/delete is identical, so the linker kept one copy, at these addresses).
// Uses CHeap when it is set up, else the global operator new/delete.
void* NP3_ClassNew_000E6242(u32 size);
void NP3_ClassDelete_000E449A(void* p);

#define NP3_CLASS_OPERATORS                                                                  \
    static void* operator new(unsigned int size) noexcept { return NP3_ClassNew_000E6242(size); } \
    static void* operator new[](unsigned int size) noexcept { return NP3_ClassNew_000E6242(size); } \
    static void operator delete(void* p) { NP3_ClassDelete_000E449A(p); }                       \
    static void operator delete[](void* p) { NP3_ClassDelete_000E449A(p); }

// One element: list links plus the payload.
template <class T>
class CChainLink {
public:
    CChainLink() : m_index(-1), m_next(NULL), m_prev(NULL) {}
    ~CChainLink() {}   // empty; its out-of-line copy is the folded empty function 0x00023ECD

    // `delete[]` of a link array as MSVC 7.1 compiles it (compiler-generated
    // "vector deleting destructor"; clang has no equivalent, so it is written out).
    void* vectorDeletingDestructor(u32 flags);

    // m_data = data, then TRUE when m_data == data (add() fails otherwise). The
    // name is descriptive. MSVC inlined it into add() for element types whose
    // operator= / operator== are not virtual (CHeapRecord, CNP3PresetData) and
    // called an out-of-line copy for the others (ChainInstances.cpp).
    BOOL setData(const T& data);

    NP3_CLASS_OPERATORS

    s32 m_index;           // 0x00 position over all blocks of the chain
    CChainLink* m_next;    // 0x04 next in the used (or free) list
    CChainLink* m_prev;    // 0x08
    T m_data;              // 0x0C
};

template <class T>
class CChain {
public:
    // Comparator: TRUE when the relation holds (e.g. a < b).
    typedef BOOL (*Compare)(const T* a, const T* b);

    CChain();
    // The vftable's slot 0 is the compiler's vector deleting destructor
    // (vectorDeletingDestructor below); the destructor itself is inline and
    // has an out-of-line copy for `new[]`/`delete[]`.
    virtual ~CChain() { shutdown(); }
    virtual CChain& operator=(const CChain& other);                        // slot 1
    virtual BOOL operator==(const CChain& other) const;                    // slot 2
    virtual T* operator[](u32 index);                                      // slot 3 (other file): getElement(index)
    virtual BOOL get(u32 index, T** out) const;                            // slot 4
    virtual T* getElement(u32 index);                                      // slot 5
    virtual BOOL append(const T* data, s32* outIndex);                     // slot 6 (other file): add(data, -1, outIndex)
    virtual BOOL add(const T* data, s32 before, s32* outIndex);            // slot 7: insert before `before` (-1 = at the end)
    virtual BOOL remove(s32 index, T* out);                                // slot 8: -1 = everything
    virtual BOOL move(s32 index, s32 before);                              // slot 9
    virtual BOOL swap(s32 a, s32 b);                                       // slot 10
    virtual BOOL findIndex(const T* key, s32* outIndex, s32 direction, s32 start);  // slot 11 (other file)
    virtual BOOL findData(const T* key, T** out, s32 direction, s32 start);        // slot 12 (other file)
    virtual BOOL allocateLinks(u32 count);                                 // slot 13
    virtual BOOL find(const T* key, CChainLink<T>** out, s32 direction, s32 start);  // slot 14

    void* vectorDeletingDestructor(u32 flags);

    BOOL setup(u32 count, u32 growBy, Compare less, Compare greater);
    BOOL shutdown();
    BOOL grow();
    BOOL sort();
    BOOL quickSort(s32 lo, s32 hi);
    BOOL partition(s32* lo, s32* hi, s32* pivot);
    BOOL compare(s32 a, s32 b, s32* greater);
    BOOL getLink(u32 index, CChainLink<T>** out) const;
    CChainLink<T>* getLinkFast(u32 index) const;  // (other file)
    BOOL allocLink(CChainLink<T>** out);          // (other file): takes the first free link
    u32 getCapacity() const;
    s32 getNext(s32 index) const;
    s32 getPrev(s32 index) const;
    s32 getFirst() const;                         // (other file)
    s32 getLast() const;                          // (other file)
    BOOL isEmpty() const;                         // (other file)
    BOOL isFull() const;                          // (other file): no growth step and every link used
    u32 getCount() const { return m_isSetup ? m_root->m_used : 0; }

    NP3_CLASS_OPERATORS

    u32 m_isSetup;            // 0x04
    u32 m_count;              // 0x08 links in this block
    u32 m_used;               // 0x0C links in use (root block)
    CChainLink<T>* m_head;    // 0x10 first used link (root block)
    CChainLink<T>* m_tail;    // 0x14 last used link (root block)
    CChainLink<T>* m_free;    // 0x18 first free link (root block)
    u32 m_growBy;             // 0x1C links per additional block, 0 = fixed size
    CChain* m_next;           // 0x20 next block
    CChain* m_root;           // 0x24 first block
    CChainLink<T>* m_links;   // 0x28 this block's links
    Compare m_less;           // 0x2C ordering used by sort()
    Compare m_greater;        // 0x30
};

// MSVC 7.1 runtime helpers behind `new T[n]` / `delete[]` for types with a
// destructor (stdcall).
void __stdcall eh_vector_constructor_iterator_001F93BA(void* p, u32 size, s32 count, void* ctor, void* dtor);
void __stdcall eh_vector_destructor_iterator_001F92F8(void* p, u32 size, s32 count, void* dtor);

// `p = count ? new T[count] : new T`, reported to CHeap::trackAlloc, and
// `delete p` / `delete[] p` reported to CHeap::trackFree. Names are
// descriptive; each instance is an explicit specialization (Heap.cpp) because
// the array forms pass instance-specific constructor/destructor addresses.
template <class T>
void NP3New(T*& p, u32 count);
template <class T>
void NP3Delete(T*& p, BOOL array);
