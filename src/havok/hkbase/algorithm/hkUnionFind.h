// hkUnionFind.h - Havok library: union-find over node indices (src/havok/hkbase/algorithm/hkUnionFind.cpp,
// 0x00206510-0x0020691C).
//
// Used by the island splitting of hkdynamics (0x001A8E30): the nodes are an
// island's entities, the edges its constraints and contacts. A node's entry
// in the parents array is its parent's index, or minus the size of its tree
// for a root; trees are joined under the smaller root index. Class, method
// and field names are hypotheses (the code has no strings).
#pragma once
#include "havok/hkbase/hkbase.h"

// One edge between two nodes (8 bytes).
struct hkUnionFindEdge {
    s32 m_a;
    s32 m_b;
};

// One group of connected nodes, as assignGroups builds it: the node indices
// in a buffer from hkMemory::allocate (memory class 1), its final size and how
// many have been added.
struct hkUnionFindGroup {
    s32* m_nodes;     // 0x00
    s32 m_numNodes;   // 0x04
    s32 m_count;      // 0x08
};
PON_SIZE(hkUnionFindGroup, 0xC);

// An array of groups that frees each group's buffer, then its own storage
// (out-of-line destructor 0x00206770).
struct hkUnionFindGroupArray : public hkArray<hkUnionFindGroup> {
    ~hkUnionFindGroupArray();   // 0x00206770
};
PON_SIZE(hkUnionFindGroupArray, 0xC);

class hkUnionFind {
public:
    hkUnionFind(hkArray<s32>& parents, hkArray<s32>& edgeRoots);   // 0x00206510
    // Joins the trees of i and j (path compression on both); returns the root.
    s32 addEdge(s32 i, s32 j);                                         // 0x00206530
    // Points every node and every edge root directly at its tree's root.
    void collapseTree();                                               // 0x002065F0
    // numNodes single-node trees, then every edge joined; edgeRoots[k] is the
    // root of edge k.
    void init(const hkArray<hkUnionFindEdge>& edges, s32 numNodes);    // 0x00206670
    // Appends one group per tree (roots in index order), then empties both arrays.
    void assignGroups(hkArray<hkUnionFindGroup>& groups);              // 0x00206800

    hkArray<s32>* m_parents;     // 0x00
    hkArray<s32>* m_edgeRoots;   // 0x04
    s32 m_08;                    // 0x08: cleared by init
};
