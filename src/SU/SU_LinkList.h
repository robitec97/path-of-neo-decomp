// SU_LinkList.h - SU's doubly linked list template with one heap node per element.
//
// The original header is z:/m3/code/SU/SU_LinkList.h, the __FILE__ of its node
// allocation (line 333 = 0x14D; the same string also appears with other paths,
// e.g. "z:/m3/code/SU/su_linklist.h" and "..\SU\SU_LinkList.h"). Reconstructed
// from the instances emitted by MoviePlayer.cpp and RPGInterface.cpp
// (0x0003DE95-0x0003F4BC) and checked against instances elsewhere: the
// constructor 0x001397DC, Clear 0x0014A9F7, Remove 0x0012BEE9 and Find
// 0x000F924B, which identical-code folding shares between many element types.
// Class, member and function names are descriptive; the originals are unknown.
//
// Layout: a 0x10-byte list {head, tail, count, +0xC (cleared, never used by the
// instances seen)}; nodes are {next, prev, element}. The `name` argument of
// AddTail/NewNode is the list's debug name ("List_PendingMovies",
// "rpginterface"); the release build does not use it.
//
// Instances follow SUList.h: the generic bodies are written once (the *Body
// functions); a file that emitted an instance defines its out-of-line copy as an
// explicit specialization (PON_FUNC) forwarding to the body, and a file that
// calls a folded copy elsewhere declares the specialization and PON_REFs it.
#pragma once
#include <pon/pon.h>

// Global operator new with source position (SXAlloc.cpp, 0x00046D5B); `throw()`
// gives MSVC's NULL test before a constructor (same declaration as SUList.h).
void* operator new(unsigned int size, const char* file, int line) throw();
void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)

// A file whose instances were compiled with another path of this header (e.g.
// "z:/m3/code/SG/..\\SU\\SU_LinkList.h" in RimExecute.cpp) defines
// SU_LINKLIST_FILE before including it.
#ifndef SU_LINKLIST_FILE
#define SU_LINKLIST_FILE "z:/m3/code/SU/SU_LinkList.h"
#endif

template <class T>
struct SULinkNode {
    SULinkNode* m_next;
    SULinkNode* m_prev;
    T m_data;

    // User-provided so that an element type with a destructor can have its node
    // destructor emitted out of line (MSVC did not inline it, e.g. 0x0003EAB9).
    ~SULinkNode() {}
};

template <class T>
class SU_LinkList {
public:
    typedef SULinkNode<T> Node;

    Node* m_head;      // 0x00
    Node* m_tail;      // 0x04
    s32 m_count;       // 0x08
    s32 m_0C;          // 0x0C: cleared by the constructor

    // Store order of 0x001397DC: +8, +0xC, +4, +0.
    SU_LinkList() {
        m_count = 0;
        m_0C = 0;
        m_tail = NULL;
        m_head = NULL;
    }
    ~SU_LinkList() { Clear(); }

    Node* NewNode(Node* prev, Node* next, const char* name);   // allocates a node (line 333), counts it
    T* AddTail(const char* name);                              // appends a new element, returns it
    Node* AddTailValue(T value, const char* name);             // appends `value` (0x0012BEBD for CRim*)
    void DeleteNode(Node* node);                               // deletes a node, uncounts it (0x0014AA73)
    void Clear();                                              // deletes every node
    void Remove(Node* node);                                   // unlinks and deletes a node (0x0012BEE9)
    Node* Find(const T& value, Node* after);                   // node holding `value` (0x000F924B)
    Node* FindValue(T value, Node* after);                     // same, element passed by value
    s32 IndexOf(Node* node);                                   // position of a node, -1 if absent
    // Added for LouieManager.cpp (instances 0x00144F98, 0x00144FC5, 0x00144F76 for
    // LouieFile*): the element is passed by reference and stored before linking.
    Node* AddHeadRef(const T& value, const char* name);        // prepends `value`
    Node* AddTailRef(const T& value, const char* name);        // appends `value`
    T RemoveHead();                                            // unlinks and deletes the head, returns its element

    __forceinline Node* NewNodeBody(Node* prev, Node* next, const char* name);
    __forceinline T* AddTailBody(const char* name);
    __forceinline Node* AddTailValueBody(T value, const char* name);
    __forceinline void RemoveBody(Node* node);
    __forceinline void ClearBody();
    __forceinline Node* FindBody(const T& value, Node* after);
    __forceinline Node* FindValueBody(T value, Node* after);
    __forceinline s32 IndexOfBody(Node* node);
    __forceinline Node* AddHeadRefBody(const T& value, const char* name);
    __forceinline Node* AddTailRefBody(const T& value, const char* name);
    __forceinline T RemoveHeadBody();
};

// The node has no constructor of its own: only the element is constructed
// (after MSVC's NULL test of new's result); the links are assigned afterwards,
// without a NULL test. The empty asm keeps clang from dropping the NULL test
// because of the stores that follow (as KEEP_NULL_CHECK in SU_DataSet.cpp).
template <class T>
typename SU_LinkList<T>::Node* SU_LinkList<T>::NewNodeBody(Node* prev, Node* next, const char*) {
    Node* node = new (SU_LINKLIST_FILE, 333) Node;
    __asm__ volatile("" ::: "memory");
    node->m_prev = prev;
    node->m_next = next;
    m_count++;
    return node;
}

template <class T>
T* SU_LinkList<T>::AddTailBody(const char* name) {
    Node* node = NewNode(m_tail, NULL, name);
    if (m_tail != NULL)
        m_tail->m_next = node;
    else
        m_head = node;
    m_tail = node;
    return &node->m_data;
}

// The element is stored before the node is linked (0x0012BEBD).
template <class T>
typename SU_LinkList<T>::Node* SU_LinkList<T>::AddTailValueBody(T value, const char* name) {
    Node* node = NewNode(m_tail, NULL, name);
    node->m_data = value;
    if (m_tail != NULL)
        m_tail->m_next = node;
    else
        m_head = node;
    m_tail = node;
    return node;
}

// Unlinks the node, then DeleteNode (0x0012BEE9).
template <class T>
void SU_LinkList<T>::RemoveBody(Node* node) {
    if (node == m_head)
        m_head = node->m_next;
    else
        node->m_prev->m_next = node->m_next;
    if (node == m_tail)
        m_tail = node->m_prev;
    else
        node->m_next->m_prev = node->m_prev;
    DeleteNode(node);
}

template <class T>
void SU_LinkList<T>::ClearBody() {
    Node* node = m_head;
    while (node != NULL) {
        Node* next = node->m_next;
        delete node;
        node = next;
    }
    m_count = 0;
    m_tail = NULL;
    m_head = NULL;
}

// Starts after `after` (at the head when NULL); compares with T's operator==
// (the folded instance 0x000F924B compares the first word: Overlays.cpp).
template <class T>
typename SU_LinkList<T>::Node* SU_LinkList<T>::FindBody(const T& value, Node* after) {
    Node* node = after != NULL ? after->m_next : m_head;
    while (node != NULL) {
        if (node->m_data == value)
            return node;
        node = node->m_next;
    }
    return NULL;
}

// Starts after `after` (at the head when NULL).
template <class T>
typename SU_LinkList<T>::Node* SU_LinkList<T>::FindValueBody(T value, Node* after) {
    Node* node = after != NULL ? after->m_next : m_head;
    while (node != NULL && node->m_data != value)
        node = node->m_next;
    return node;
}

template <class T>
s32 SU_LinkList<T>::IndexOfBody(Node* node) {
    s32 index = 0;
    for (Node* n = m_head; n != NULL; n = n->m_next) {
        if (n == node)
            return index;
        index++;
    }
    return -1;
}

// NewNode(NULL, head), element, then the links (0x00144F98).
template <class T>
typename SU_LinkList<T>::Node* SU_LinkList<T>::AddHeadRefBody(const T& value, const char* name) {
    Node* node = NewNode(NULL, m_head, name);
    node->m_data = value;
    if (m_head != NULL)
        m_head->m_prev = node;
    else
        m_tail = node;
    m_head = node;
    return node;
}

// NewNode(tail, NULL), element, then the links (0x00144FC5).
template <class T>
typename SU_LinkList<T>::Node* SU_LinkList<T>::AddTailRefBody(const T& value, const char* name) {
    Node* node = NewNode(m_tail, NULL, name);
    node->m_data = value;
    if (m_tail != NULL)
        m_tail->m_next = node;
    else
        m_head = node;
    m_tail = node;
    return node;
}

// The caller checks that the list is not empty (0x00144F76).
template <class T>
T SU_LinkList<T>::RemoveHeadBody() {
    Node* node = m_head;
    Node* next = node->m_next;
    T value = node->m_data;
    m_head = next;
    if (next != NULL)
        next->m_prev = NULL;
    else
        m_tail = NULL;
    DeleteNode(node);
    return value;
}
