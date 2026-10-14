// LouieTree.h - the SUTree.h template part as the Louie code instantiates it
// (int keys): trees of pooled nodes {SUTreeNode, key, payload}, allocated in
// blocks of m_growBy with `new[]` at z:/m3/code/SU/SUTree.h line 950, an
// overflow tree (line 0x2A6) chained at +0x14, a free list through `right`.
// Instances: LouieTextSource.cpp (texts, groups), LouieViewport.cpp (render
// objects by depth). The generic bodies are written once (the *Body functions);
// each file defines its instances as explicit specializations (PON_FUNC) and
// declares / PON_REFs folded copies elsewhere. Names are descriptive.
#pragma once
#include <pon/pon.h>

#include "SU/SUList.h"
#include "unknown/SUTree.h"

#define SUTREE_FILE "z:/m3/code/SU/SUTree.h"

// In-order iterator over one of the trees (LouieManager.h's LouieTreeIterator).
struct LouieTextIter {
    SUTreeNode* m_node;
    void* m_tree;

    void Begin();                      // 0x0013C5D0
    void Next(s32 a1);                 // 0x0013FFAC
    // Added for LouieKeyframe.cpp.
    void Last();                       // 0x0013FF94: the last (rightmost) node
    void Remove();                     // 0x001406E7: steps on, then removes the node it was at
};

// The SUTree.h template part for an int key: nodes {SUTreeNode, key, payload}.
template <class T>
struct LouieTreeNode {
    SUTreeNode m_link;                 // 0x00
    s32 m_key;                         // 0x10
    T m_data;                          // 0x14
};

template <class T>
struct LouieTree {
    typedef LouieTreeNode<T> Node;

    Node* m_pool;                      // 0x00: this block's nodes
    s32 m_capacity;                    // 0x04
    Node* m_root;                      // 0x08
    s32 m_count;                       // 0x0C
    Node* m_free;                      // 0x10: free nodes, linked through m_link.right
    LouieTree* m_next;                 // 0x14: overflow tree
    s32 m_canGrow;                     // 0x18
    s32 m_growBy;                      // 0x1C: 10

    // Inline in the original (MSVC emitted the stores and the out-of-line Clear);
    // the render-object tree has an out-of-line constructor with a debug name.
    LouieTree() {
        m_pool = NULL;
        m_next = NULL;
        m_growBy = 10;
        Clear();
    }
    LouieTree(const char* name, s32 growBy);
    ~LouieTree() { Clear(); }

    void Clear();                                  // 0x0013A8B8 texts / 0x0013C10A groups (LouieFile.cpp area)
    s32 GetTotalCount();                           // 0x000A8DC3 (folded)
    LouieTextIter* Find(LouieTextIter* result, s32 key);   // 0x000F7E2F (folded)
    void Insert(Node* node, s32 key);              // 0x0014769E (folded for both node types)
    void AllocNodes(Node** out, s32 count);        // texts 0x0014780A, groups 0x00147B2B
    void AddBlock(s32 count);                      // texts 0x001479A8, groups 0x00147DD0
    void Grow(s32 count);                          // texts 0x001479C9, groups 0x00147DF1
    Node* GetFreeNode();                           // texts 0x00147AD6, groups 0x00147E85
    void ReleaseAll();                             // render objects 0x001483A3

    __forceinline void ClearBody();
};

PON_REF(0x0013C5D0, &LouieTextIter::Begin);
PON_REF(0x0013FFAC, &LouieTextIter::Next);
PON_REF(0x0011786C, &SUTreeBase::InsertFixup);

template <class T>
inline void LouieTreeInsertBody(LouieTree<T>* tree, LouieTreeNode<T>* node, s32 key) {
    node->m_link.parent = NULL;
    node->m_link.right = NULL;
    node->m_link.left = NULL;
    node->m_link.colour = SUTREE_RED;
    node->m_key = key;
    SUTreeNode* parent = NULL;
    SUTreeNode* cur = (SUTreeNode*)tree->m_root;
    if (cur == NULL) {
        tree->m_root = node;
    } else {
        BOOL left;
        do {
            left = FALSE;
            parent = cur;
            if (key < ((LouieTreeNode<T>*)cur)->m_key) {
                cur = cur->left;
                left = TRUE;
            } else {
                cur = cur->right;
            }
        } while (cur != NULL);
        if (left)
            parent->left = &node->m_link;
        else
            parent->right = &node->m_link;
    }
    node->m_link.parent = parent;
    ((SUTreeBase*)tree)->InsertFixup(&node->m_link);
}

template <class T>
inline void LouieTreeAllocBody(LouieTree<T>* tree, LouieTreeNode<T>** out, s32 count, SUVectorCtor ctor,
                               SUVectorDtor dtor) {
    typedef LouieTreeNode<T> Node;
    s32* block = (s32*)operator new(count * sizeof(Node) + 4, SUTREE_FILE, 950);
    Node* nodes;
    if (block == NULL) {
        nodes = NULL;
    } else {
        nodes = (Node*)(block + 1);
        *block = count;
        SU_EhVectorConstructorIterator(nodes, sizeof(Node), count, ctor, dtor);
    }
    *out = nodes;
    for (s32 i = 0; i < count; i++) {
        if (i == count - 1)
            nodes[i].m_link.right = NULL;
        else
            nodes[i].m_link.right = &nodes[i + 1].m_link;
        if (i == 0)
            nodes[i].m_link.parent = NULL;
        else
            nodes[i].m_link.parent = &nodes[i - 1].m_link;
    }
    tree->m_capacity += count;
}

template <class T>
inline void LouieTreeAddBlockBody(LouieTree<T>* tree, s32 count) {
    if (count != 0) {
        tree->AllocNodes(&tree->m_pool, count);
        tree->m_canGrow = 0;
        tree->m_free = tree->m_pool;
    }
}

template <class T>
inline void LouieTreeGrowBody(LouieTree<T>* tree, s32 count) {
    if (tree->m_pool == NULL) {
        tree->AddBlock(count);
    } else if (tree->m_next != NULL) {
        tree->m_next->Grow(count);
    } else {
        LouieTree<T>* next = new (SUTREE_FILE, 0x2A6) LouieTree<T>;
        tree->m_next = next;
        next->AddBlock(count);
        tree->m_next->m_canGrow = 1;
    }
}

template <class T>
inline LouieTreeNode<T>* LouieTreeGetFreeNodeBody(LouieTree<T>* tree) {
    for (;;) {
        if (tree->m_free != NULL) {
            LouieTreeNode<T>* node = tree->m_free;
            tree->m_free = (LouieTreeNode<T>*)node->m_link.right;
            node->m_link.parent = NULL;
            node->m_link.right = NULL;
            node->m_link.left = NULL;
            return node;
        }
        if (tree->m_next != NULL) {
            tree = tree->m_next;
        } else {
            if (tree->m_canGrow == 0)
                return NULL;
            tree->Grow(tree->m_growBy);
            tree->m_canGrow = 1;
        }
    }
}

// Frees the blocks (trivial nodes) and empties the tree (0x00148321).
template <class T>
void LouieTree<T>::ClearBody() {
    if (m_pool != NULL)
        operator delete(m_pool);
    LouieTree* next = m_next;
    if (next != NULL) {
        next->Clear();
        operator delete(next);
    }
    m_pool = NULL;
    m_next = NULL;
    m_capacity = 0;
    m_count = 0;
    m_free = NULL;
    m_root = NULL;
    m_canGrow = 1;
}
