// SUList.h - SU's pooled, doubly linked list template.
//
// The original header is z:/m3/code/SU/SUList.h (the __FILE__ of its node and
// block allocations, lines 111 and 602). Reconstructed from the instances that
// SX3Player.cpp emitted (0x00048606-0x000495C7); every instance has the same
// 0x20-byte layout and the same code shape. Class, member and function names
// are descriptive; the original names are unknown.
//
// A list owns a pool of nodes allocated in blocks: the first block is the list
// object itself, further blocks are chained through m_nextBlock. Free nodes are
// linked through m_next; used nodes form the list m_head..m_tail.
//
// Instances: the generic bodies below are written once (the *Body functions);
// the file that emitted an instance defines its out-of-line copy as an explicit
// specialization (PON_FUNC) that forwards to the body, and declares that
// specialization in its header before use.
#pragma once
#include <pon/pon.h>

// Global operator new with source position (SXAlloc.cpp, 0x00046D5B). MSVC 7.1
// checks the result of every new-expression for NULL; `throw()` makes clang do
// the same (it does not change the mangled name).
void* operator new(unsigned int size, const char* file, int line) throw();
// The array forms resolve to the same functions: node arrays of trivial types
// are allocated through 0x00046D5B (e.g. 0x0014008B) and freed through
// operator delete 0x0004697B (0x00048606 and the other ~SUList instances).
void* operator new[](unsigned int size, const char* file, int line) throw();
PON_REF(0x00046D5B, static_cast<void* (*)(unsigned int, const char*, int) throw()>(&::operator new[]));
PON_REF(0x0004697B, static_cast<void (*)(void*)>(&::operator delete[]));

#define SULIST_FILE "z:/m3/code/SU/SUList.h"

// Callbacks of the CRT's array helpers.
typedef void(__thiscall* SUVectorCtor)(void* object);
typedef void(__thiscall* SUVectorDtor)(void* object);
// MSVC builds `new T[n]` / `delete[] p` of a class with a constructor and
// destructor from these CRT helpers ("eh vector constructor iterator" /
// "eh vector destructor iterator"); clang inlines the loops instead, so code
// that must make the same calls spells them out.
void __stdcall SU_EhVectorConstructorIterator(void* array, unsigned int size, int count, SUVectorCtor ctor,
                                              SUVectorDtor dtor);                                   // 0x001F93BA
void __stdcall SU_EhVectorDestructorIterator(void* array, unsigned int size, int count, SUVectorDtor dtor);  // 0x001F92F8
PON_REF(0x001F93BA, &SU_EhVectorConstructorIterator);
PON_REF(0x001F92F8, &SU_EhVectorDestructorIterator);

// A node: the payload followed by the links (every instance has prev/next as
// its last two words, e.g. 0x1C-byte nodes link at +0x14/+0x18).
template <class T>
struct SUListNode {
    T m_data;
    SUListNode* m_prev;
    SUListNode* m_next;
};

// Array new/delete of nodes. MSVC: `new (__FILE__, __LINE__) Node[n]` and
// `delete[] pool`. For a node type with a constructor or destructor these
// templates are specialized to make MSVC's calls (see the iterators above).
template <class Node>
inline Node* SUList_NewNodes(int count) {
    return new (SULIST_FILE, 111) Node[count];
}
template <class Node>
inline void SUList_DeleteNodes(Node* nodes) {
    delete[] nodes;
}

template <class T>
class SUList {
public:
    typedef SUListNode<T> Node;

    // Position in a list; inserting at an iterator whose node is NULL appends.
    class Iterator {
    public:
        Node* m_node;
        SUList* m_list;

        Iterator(SUList* list) : m_node(NULL), m_list(list) {}
        Node* Insert();
        Node* InsertBody();
    };

    Node* m_pool;          // 0x00: this block's node array
    s32 m_capacity;        // 0x04: nodes allocated in this block
    Node* m_head;          // 0x08
    Node* m_tail;          // 0x0C
    s32 m_count;           // 0x10
    Node* m_free;          // 0x14: unused nodes of this block, linked through m_next
    SUList* m_nextBlock;   // 0x18: next block of nodes
    s32 m_canGrow;         // 0x1C: a block without free nodes may allocate another

    SUList() {
        m_pool = NULL;
        m_nextBlock = NULL;
        Clear();
    }
    ~SUList();

    void Clear();
    void AllocNodes(Node** out, s32 count);   // allocates `count` linked nodes (line 111)
    void AddBlock(s32 count);                 // adds free nodes, chaining a new block (line 602) if needed
    Node* GetFreeNode();
    void ReleaseAll();                        // returns every used node to the free list
    s32 GetTotalCount();                      // used nodes of this block and the chained ones (recursive;
                                              // instances in Overlays.cpp, e.g. 0x000F6A20)
    Node* GetAt(u32 index);                   // the index-th node from the head, NULL past the end (0x000F9233)
    // Added for DialogMan.cpp (instances 0x001487EB, 0x00148F14, 0x0014879D, 0x00148943).
    void RemoveNode(Node* node);              // unlinks a node and puts it on the free list
    BOOL RemoveAt(u32 index);                 // RemoveNode(GetAt(index)) (inline walk)
    s32 GetTotalCapacity();                   // nodes allocated in this block and the chained ones
    bool IsFull();                            // cannot grow and every node is used

    // Appends a node and returns it.
    Node* Append() {
        Iterator it(this);
        return it.Insert();
    }

    // Generic bodies of the out-of-line members (see the file comment).
    __forceinline void DestroyBody();
    __forceinline void ClearBody();
    __forceinline void AllocNodesBody(Node** out, s32 count);
    __forceinline void AddBlockBody(s32 count);
    __forceinline Node* GetFreeNodeBody();
    __forceinline void ReleaseAllBody();
    __forceinline s32 GetTotalCountBody();
    __forceinline Node* GetAtBody(u32 index);
    __forceinline void RemoveNodeBody(Node* node);
    __forceinline BOOL RemoveAtBody(u32 index);
    __forceinline s32 GetTotalCapacityBody();
    __forceinline bool IsFullBody();
};

template <class T>
void SUList<T>::DestroyBody() {
    if (m_pool)
        SUList_DeleteNodes(m_pool);
    if (m_nextBlock)
        delete m_nextBlock;
}

template <class T>
void SUList<T>::ClearBody() {
    if (m_pool)
        SUList_DeleteNodes(m_pool);
    if (m_nextBlock)
        delete m_nextBlock;
    m_pool = NULL;
    m_nextBlock = NULL;
    m_capacity = 0;
    m_head = NULL;
    m_count = 0;
    m_free = NULL;
    m_tail = NULL;
    m_canGrow = 1;
}

template <class T>
void SUList<T>::AllocNodesBody(Node** out, s32 count) {
    Node* nodes = SUList_NewNodes<Node>(count);
    *out = nodes;
    for (s32 i = 0; i < count; i++) {
        nodes[i].m_next = i == count - 1 ? NULL : &nodes[i + 1];
        nodes[i].m_prev = i == 0 ? NULL : &nodes[i - 1];
    }
    m_capacity += count;
}

template <class T>
void SUList<T>::AddBlockBody(s32 count) {
    if (m_pool == NULL) {
        if (count != 0) {
            AllocNodes(&m_pool, count);
            m_free = m_pool;
            m_canGrow = 1;
        }
    } else if (m_nextBlock != NULL) {
        m_nextBlock->m_canGrow = 1;
        m_nextBlock->AddBlock(count);
    } else {
        SUList* block = new (SULIST_FILE, 602) SUList;
        m_nextBlock = block;
        if (count != 0) {
            block->AllocNodes(&block->m_pool, count);
            block->m_free = block->m_pool;
            block->m_canGrow = 0;
        }
        m_nextBlock->m_canGrow = m_canGrow;
    }
}

template <class T>
typename SUList<T>::Node* SUList<T>::GetFreeNodeBody() {
    SUList* block = this;
    for (;;) {
        if (block->m_free != NULL) {
            Node* node = block->m_free;
            block->m_free = node->m_next;
            node->m_next = NULL;
            node->m_prev = NULL;
            return node;
        }
        if (block->m_nextBlock != NULL) {
            block = block->m_nextBlock;
            continue;
        }
        if (!block->m_canGrow)
            return NULL;
        block->AddBlock(10);
        block->m_canGrow = 1;
    }
}

// As observed in the instance at 0x00138B45: only the tail node goes back to
// the free list (the other used nodes stay allocated but unreachable until
// Clear()).
template <class T>
void SUList<T>::ReleaseAllBody() {
    if (m_tail != NULL) {
        m_tail->m_next = m_free;
        m_free = m_tail;
        m_tail = NULL;
        m_head = NULL;
        m_count = 0;
    }
}

// Only the blocks' own counts: the recursion follows m_nextBlock.
template <class T>
s32 SUList<T>::GetTotalCountBody() {
    s32 count = m_count;
    if (m_nextBlock != NULL)
        count += m_nextBlock->GetTotalCount();
    return count;
}

template <class T>
typename SUList<T>::Node* SUList<T>::GetAtBody(u32 index) {
    Node* node = m_head;
    for (; index != 0; index--) {
        if (node != NULL)
            node = node->m_next;
    }
    return node;
}

// The node goes to the head of the free list (0x001487EB).
template <class T>
void SUList<T>::RemoveNodeBody(Node* node) {
    if (node->m_prev != NULL)
        node->m_prev->m_next = node->m_next;
    if (node->m_next != NULL)
        node->m_next->m_prev = node->m_prev;
    if (node == m_head) {
        m_head = m_head->m_next;
        if (m_head == NULL)
            m_tail = NULL;
    } else if (node == m_tail) {
        m_tail = m_tail->m_prev;
    }
    node->m_prev = NULL;
    node->m_next = m_free;
    if (m_free != NULL)
        m_free->m_prev = node;
    m_count--;
    m_free = node;
}

template <class T>
BOOL SUList<T>::RemoveAtBody(u32 index) {
    Node* node = m_head;
    for (; index != 0; index--) {
        if (node != NULL)
            node = node->m_next;
    }
    RemoveNode(node);
    return TRUE;
}

template <class T>
s32 SUList<T>::GetTotalCapacityBody() {
    s32 capacity = m_capacity;
    if (m_nextBlock != NULL)
        capacity += m_nextBlock->GetTotalCapacity();
    return capacity;
}

template <class T>
bool SUList<T>::IsFullBody() {
    if (m_canGrow)
        return false;
    return GetTotalCount() == GetTotalCapacity();
}

// Inserts a new node before m_node (at the end when m_node is NULL; an empty
// list's first node also becomes the iterator's node).
template <class T>
typename SUList<T>::Node* SUList<T>::Iterator::InsertBody() {
    Node* node = m_list->GetFreeNode();
    if (m_node == NULL) {
        SUList* list = m_list;
        if (list->m_head == NULL)
            m_node = node;
        if (list->m_tail != NULL) {
            list->m_tail->m_next = node;
            node->m_prev = m_list->m_tail;
            m_list->m_tail = node;
            m_list->m_count++;
            return node;
        }
        list->m_tail = node;
        m_list->m_head = node;
    } else {
        node->m_prev = m_node->m_prev;
        if (m_node->m_prev != NULL)
            m_node->m_prev->m_next = node;
        m_node->m_prev = node;
        node->m_next = m_node;
        if (m_list->m_head == m_node)
            m_list->m_head = node;
    }
    m_list->m_count++;
    return node;
}

// Generic out-of-line members (instances without a PON_FUNC specialization).
template <class T>
SUList<T>::~SUList() {
    DestroyBody();
}
template <class T>
void SUList<T>::Clear() {
    ClearBody();
}
template <class T>
void SUList<T>::AllocNodes(Node** out, s32 count) {
    AllocNodesBody(out, count);
}
template <class T>
void SUList<T>::AddBlock(s32 count) {
    AddBlockBody(count);
}
template <class T>
typename SUList<T>::Node* SUList<T>::GetFreeNode() {
    return GetFreeNodeBody();
}
template <class T>
void SUList<T>::ReleaseAll() {
    ReleaseAllBody();
}
template <class T>
typename SUList<T>::Node* SUList<T>::Iterator::Insert() {
    return InsertBody();
}
