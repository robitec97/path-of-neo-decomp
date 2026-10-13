// SUTree.h - the non-template part of a red-black tree (0x001177CE-0x00117B52).
//
// What is known (observed):
//   * Six functions between SUString.cpp (ends 0x001177CD) and the
//     SF_Serialiser.cpp stream code (from 0x00117B53) maintain a red-black tree
//     whose nodes start {left, right, parent, colour} (colour: 0 red, 1 black,
//     a 32-bit field) and whose tree object holds the root at +0x08, a node
//     count at +0x0C and a free-node list at +0x10.
//   * They are called from template code in other files: insertions keyed by
//     u32 (0x001037D1), u16 (0x0013C565) and s32 (0x0014769E) link a new node
//     (key at +0x10) and call InsertFixup; 0x000A9061 / 0x001406E7 call Remove;
//     the iterator step 0x0013FFAC calls Next. Those templates allocate 0x18-byte
//     nodes and 0x20-byte overflow trees with "z:/m3/code/SU/SUTree.h" as file
//     name (e.g. 0x0013FFC9, 0x001044FB).
// Hypothesis: SUTree.h declares a non-template base class whose members are
// defined in SU\SUTree.cpp, which the linker placed after SUString.cpp
// (case-insensitive alphabetical order SU_DataSet, SUString, SUTree). The file
// name, the class names and all member names are descriptive.
#pragma once
#include <pon/pon.h>

enum SUTreeColour {
    SUTREE_RED = 0,
    SUTREE_BLACK = 1,
};

struct SUTreeNode {
    SUTreeNode* left;     // 0x00
    SUTreeNode* right;    // 0x04: also the "next" link of the free list
    SUTreeNode* parent;   // 0x08: also the "previous" link of the free list
    s32 colour;           // 0x0C: SUTreeColour
    // 0x10: key and payload (template part)

    SUTreeNode* Next();   // 0x00117848: in-order successor, NULL after the last node
};
PON_OFFSET(SUTreeNode, colour, 0x0C);

class SUTreeBase {
public:
    void RotateLeft(SUTreeNode* x);    // 0x001177CE
    void RotateRight(SUTreeNode* x);   // 0x0011780A
    void InsertFixup(SUTreeNode* x);   // 0x0011786C: after linking a new red leaf
    void RemoveFixup(SUTreeNode* x);   // 0x00117933
    void Remove(SUTreeNode* z);        // 0x00117A8D: unlinks z and puts it on the free list

    void* m_pool;          // 0x00: (hypothesis) node block of this tree
    s32 m_capacity;        // 0x04: (hypothesis) nodes allocated (0x0013FFC9 adds to it)
    SUTreeNode* m_root;    // 0x08
    s32 m_count;           // 0x0C
    SUTreeNode* m_free;    // 0x10: free nodes, linked through right/parent
};
PON_OFFSET(SUTreeBase, m_root, 0x08);
PON_OFFSET(SUTreeBase, m_count, 0x0C);
PON_OFFSET(SUTreeBase, m_free, 0x10);
