// Train.h - CTrain<T>: a CChain<T> whose elements are also kept in a binary
// search tree ("train"), ordered by a second pair of comparators.
//
// Class name and base from RTTI (".?AV?$CTrain@VCHeapRecord@@@@", base
// CChain<CHeapRecord>, vftable 0x0029B554). "Train" in CHeap's messages
// ("Failed to balance Train!"); tree node arrays are named "CTrainLinks".
// Method and member names are descriptive. The tree is not self-balancing:
// insertNode() flags it when it gets too deep and balance() rebuilds it
// (Day-Stout-Warren: flatten to a vine, then compress).
#pragma once
#include "Chain.h"

// One tree node per chain link (same index).
template <class T>
class CTrainLink {
public:
    CTrainLink() : m_parent(NULL), m_left(NULL), m_right(NULL), m_link(NULL) {}
    ~CTrainLink() {}

    NP3_CLASS_OPERATORS

    CTrainLink* m_parent;    // 0x00
    CTrainLink* m_left;      // 0x04 smaller keys
    CTrainLink* m_right;     // 0x08 larger keys
    CChainLink<T>* m_link;   // 0x0C the element this node orders
};

template <class T>
class CTrain : public CChain<T> {
public:
    typedef typename CChain<T>::Compare Compare;

    CTrain();
    virtual ~CTrain();
    virtual BOOL add(const T* data, s32 before, s32* outIndex);                      // slot 7
    virtual BOOL remove(s32 index, T* out);                                          // slot 8
    virtual BOOL allocateLinks(u32 count);                                           // slot 13
    virtual BOOL find(const T* key, CChainLink<T>** out, s32 direction, s32 start);  // slot 14: tree search
    virtual CTrain& operator=(const CTrain& other);                                  // slot 15

    BOOL setup(u32 count, Compare keyLess, Compare keyGreater, Compare less, Compare greater);
    BOOL shutdown();
    BOOL balance();
    BOOL update(s32 index);   // re-sorts one element after its key changed
    BOOL findBestFit(const T* key, s32* outIndex);
    s32 getLargest();
    BOOL getRightmost(CTrainLink<T>* node, CTrainLink<T>** out);
    BOOL getPredecessor(CTrainLink<T>* node, CTrainLink<T>** out);
    BOOL removeNode(CTrainLink<T>* node);
    BOOL clearNodes(CTrainLink<T>* node);
    BOOL insertNode(CTrainLink<T>* node);                         // (other file)
    BOOL rotateRight(CTrainLink<T>* node, CTrainLink<T>** out);   // (other file)
    BOOL rotateLeft(CTrainLink<T>* node, CTrainLink<T>** out);    // (other file)

    u32 m_trainSetup;            // 0x34
    u32 m_unbalanced;            // 0x38 set by insertNode() when the tree is too deep
    CTrainLink<T>* m_treeRoot;   // 0x3C
    CTrainLink<T>* m_nodes;      // 0x40 one node per link
    Compare m_keyLess;           // 0x44 tree ordering
    Compare m_keyGreater;        // 0x48
};
