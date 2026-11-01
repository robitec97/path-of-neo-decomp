// hkUnionFind.cpp - Havok library: union-find over node indices
// (0x00206510-0x0020691C). See hkUnionFind.h.
#include "havok/hkbase/algorithm/hkUnionFind.h"

// The memory class of a group's node buffer (hkMemory::allocate).
enum { HK_MEMCLASS_UNIONFIND_GROUP = 1 };

// hkArray<T>::reserve / setSize (inline): a capacity below n grows to
// max(2 x capacity, n).
template <typename T>
static inline void hkUnionFind_reserve(hkArray<T>& a, int n) {
    int capacity = a.m_capacityAndFlags & 0x7FFFFFFF;
    if (capacity < n) {
        int doubled = capacity + capacity;
        hkArrayUtil::reserve(&a, n < doubled ? doubled : n, sizeof(T));
    }
}
template <typename T>
static inline void hkUnionFind_setSize(hkArray<T>& a, int n) {
    hkUnionFind_reserve(a, n);
    a.m_size = n;
}

// The root of node i's tree; every node on the way is made to point at it.
static inline s32 hkUnionFind_findRoot(hkArray<s32>* parents, s32 i) {
    s32 next = parents->m_data[i];
    if (next >= 0) {
        s32 root;
        do {
            root = next;
            next = parents->m_data[root];
        } while (next >= 0);
        do {
            s32* slot = &parents->m_data[i];
            i = *slot;
            *slot = root;
        } while (parents->m_data[i] >= 0);
    }
    return i;
}

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "forest": the parents array (0x4D000000 -> 8 nodes at 0x4D100000): node 0
// roots {0, 1, 2, 6} (chain 6 -> 2 -> 1 -> 0), node 3 roots {3, 4, 7}
// (7 -> 4 -> 3), node 5 is alone; some links vary per seed (1 -> 7 hangs a
// chain below a larger index).
// PON_FIXTURE forest: poke=0x4F000100:0x4D000000 poke=0x4F000104:0x4D000010
// PON_FIXTURE forest: poke=0x4D000000:0x4D100000 poke=0x4D000004:8 poke=0x4D000008:{8|0x80000010}
// PON_FIXTURE forest: poke=0x4D100000:-4 poke=0x4D100004:{0|7} poke=0x4D100008:{1|0}
// PON_FIXTURE forest: poke=0x4D10000C:-3 poke=0x4D100010:3 poke=0x4D100014:-1
// PON_FIXTURE forest: poke=0x4D100018:{2|0|1} poke=0x4D10001C:{4|3}

// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr
PON_FUNC(0x00206510) hkUnionFind::hkUnionFind(hkArray<s32>& parents, hkArray<s32>& edgeRoots) {
    m_parents = &parents;
    m_edgeRoots = &edgeRoots;
}

// Same tree (6 and 1), first root smaller (2 and 7) or larger (4 and 6),
// roots themselves (0 and 3, 5 and 5).
// PON_TEST: conv=thiscall args={0|2|4|5|6|7},{1|3|5|6|7} ret=int use=forest
PON_FUNC(0x00206530) s32 hkUnionFind::addEdge(s32 i, s32 j) {
    s32 ri = hkUnionFind_findRoot(m_parents, i);
    s32 rj = hkUnionFind_findRoot(m_parents, j);
    if (ri == rj)
        return rj;
    s32* p = m_parents->m_data;
    if (ri < rj) {
        p[ri] += p[rj];
        m_parents->m_data[rj] = ri;
    } else {
        p[rj] += p[ri];
        m_parents->m_data[ri] = rj;
    }
    return ri < rj ? ri : rj;
}

// The forest above with the edge roots (0x4D000010 -> 4 entries at 0x4D200000).
// PON_TEST: conv=thiscall ret=void use=forest
// PON_TEST: poke=0x4D000010:0x4D200000 poke=0x4D000014:{4|0|1} poke=0x4D000018:4
// PON_TEST: poke=0x4D200000:{6|0} poke=0x4D200004:{7|5} poke=0x4D200008:{3|2} poke=0x4D20000C:{1|4}
PON_FUNC(0x002065F0) void hkUnionFind::collapseTree() {
    hkArray<s32>* parents = m_parents;
    s32* data = parents->m_data;
    s32* end = data + parents->m_size;
    for (s32* p = data; p != end; p++) {
        if (*p >= 0) {
            while (m_parents->m_data[*p] >= 0)
                *p = m_parents->m_data[*p];
        }
    }
    hkArray<s32>* roots = m_edgeRoots;
    s32* q = roots->m_data;
    s32* qEnd = q + roots->m_size;
    if (q != qEnd) {
        s32* d = m_parents->m_data;
        for (; q != qEnd; q++) {
            if (d[*q] >= 0) {
                do {
                    *q = d[*q];
                    d = m_parents->m_data;
                } while (d[*q] >= 0);
            }
        }
    }
}

// Both arrays with room or too small (reserve stubbed), 0 / 3 / 5 nodes,
// 0 or 3 edges (some reversed).
// PON_TEST: conv=thiscall args=0x40000100,{0|3|5} ret=void
// PON_TEST: poke=0x4F000100:0x4D000000 poke=0x4F000104:0x4D000010
// PON_TEST: poke=0x4D000000:0x4D100000 poke=0x4D000004:{2|0} poke=0x4D000008:{0x10|2|0x80000004}
// PON_TEST: poke=0x4D000010:0x4D200000 poke=0x4D000014:{1|0} poke=0x4D000018:{8|1|0x80000002}
// PON_TEST: poke=0x40000100:0x4D300000 poke=0x40000104:{3|0} poke=0x40000108:3
// PON_TEST: poke=0x4D300000:{0|2} poke=0x4D300004:{1|0} poke=0x4D300008:{4|1} poke=0x4D30000C:{2|3}
// PON_TEST: poke=0x4D300010:{3|2} poke=0x4D300014:{3|4}
PON_FUNC(0x00206670) void hkUnionFind::init(const hkArray<hkUnionFindEdge>& edges, s32 numNodes) {
    hkUnionFind_setSize(*m_parents, numNodes);
    for (s32 i = 0; i < numNodes; i++)
        m_parents->m_data[i] = -1;
    m_edgeRoots->m_size = 0;
    hkUnionFind_reserve(*m_edgeRoots, edges.m_size);
    hkUnionFind_setSize(*m_edgeRoots, edges.m_size);
    for (s32 i = 0; i < edges.m_size; i++) {
        const hkUnionFindEdge& e = edges.m_data[i];
        s32* slot = &m_edgeRoots->m_data[i];
        s32 a = e.m_a;
        s32 b = e.m_b;
        *slot = a < b ? addEdge(a, b) : addEdge(b, a);
    }
    collapseTree();
    m_08 = 0;
}

// Frees each group's buffer (hkMemory slot 1), then the array's storage
// unless it is not owned.
// PON_TEST: conv=thiscall ret=void use=mem poke=0x4F000100:0x4D000000 poke=0x4F000104:{0|1|3}
// PON_TEST: poke=0x4F000108:{3|0x80000003} poke=0x4D000000:0x4C000000 poke=0x4D00000C:0x4C000100
// PON_TEST: poke=0x4D000018:0x4C000200
PON_FUNC(0x00206770) hkUnionFindGroupArray::~hkUnionFindGroupArray() {
    for (int i = 0; i < m_size; i++)
        g_hkMemory_0037B1A0->deallocate(m_data[i].m_nodes);
    if (m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(m_data, (m_capacityAndFlags & 0x7FFFFFFF) * sizeof(hkUnionFindGroup),
                                             HK_MEMCLASS_ARRAY);
}

// A collapsed forest of 7 nodes: {0, 1, 2, 6}, {3}, {4, 5}; the group array
// empty or not, with or without room (reserve stubbed); the node buffers come
// from the stubbed allocate (0x00182E00).
// The two setSize(0) calls cannot grow the arrays: their capacity test
// compares a masked (non-negative) capacity with 0 (`and eax, 0x7FFFFFFF;
// jge`), so the reserve calls behind it are dead.
// PON_TEST: conv=thiscall args=0x40000100 ret=void use=mem
// PON_TEST: poke=0x4F000100:0x4D000000 poke=0x4F000104:0x4D000010
// PON_TEST: poke=0x4D000000:0x4D100000 poke=0x4D000004:{7|0} poke=0x4D000008:{8|0x80000008}
// PON_TEST: poke=0x4D100000:-4 poke=0x4D100004:0 poke=0x4D100008:0 poke=0x4D10000C:-1
// PON_TEST: poke=0x4D100010:-2 poke=0x4D100014:4 poke=0x4D100018:0
// PON_TEST: poke=0x4D000010:0x4D200000 poke=0x4D000014:{3|0} poke=0x4D000018:{4|0x80000004}
// PON_TEST: poke=0x40000100:0x4D300000 poke=0x40000104:{0|1} poke=0x40000108:{0x10|1|0x80000010}
// PON_TEST: stub=0x00182E00:0x4C000000/0x4C000100/0x4C000200
// PON_TEST: dead=0x002068D3-0x002068E8 dead=0x002068FB-0x00206910
PON_FUNC(0x00206800) void hkUnionFind::assignGroups(hkArray<hkUnionFindGroup>& groups) {
    for (s32 i = 0; i < m_parents->m_size; i++) {
        if (m_parents->m_data[i] < 0) {
            s32 n = groups.m_size + 1;
            hkUnionFind_reserve(groups, n);
            hkUnionFindGroup* g = &groups.m_data[n - 1];
            groups.m_size = n;
            s32* nodes = (s32*)g_hkMemory_0037B1A0->allocate(-m_parents->m_data[i] * 4, HK_MEMCLASS_UNIONFIND_GROUP);
            g->m_nodes = nodes;
            g->m_numNodes = -m_parents->m_data[i];
            nodes[0] = i;
            g->m_count = 1;
            m_parents->m_data[i] = groups.m_size - 1;
        } else {
            s32* data = m_parents->m_data;
            hkUnionFindGroup& g = groups.m_data[data[data[i]]];
            g.m_nodes[g.m_count] = i;
            g.m_count++;
        }
    }
    hkUnionFind_setSize(*m_parents, 0);
    hkUnionFind_setSize(*m_edgeRoots, 0);
}
