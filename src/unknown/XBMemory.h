// XBMemory.h - Xbox memory helpers of the unit after XBMain.cpp (0x00156585-0x00156D4A,
// file name a hypothesis: Matrix\xbox\Code\General\XBMemory.cpp, after the header
// "../Code/General/XBMemory.h" named by the SG code that news an "XBStaticMemory").
//
// Names: XBBlockPool (XBBufferAllocator.cpp's name), XBStaticMemory (allocation name
// in 0x0016D2D3), SetXboxGameRegion (its messages); the rest descriptive.
#pragma once
#include <pon/pon.h>

// ---- a std::map<u32, u32> instance (VC7.1 Dinkumware _Tree) ---------------------------
enum { XBMAP_RED = 0, XBMAP_BLACK = 1 };

struct XBMapNode {
    XBMapNode* left;        // 0x00
    XBMapNode* parent;      // 0x04
    XBMapNode* right;       // 0x08
    u32 key;                // 0x0C
    u32 value;              // 0x10 (the SG code stores an XBStaticMemory* here, hypothesis)
    char color;             // 0x14
    char isnil;             // 0x15: 1 for the head node
};
PON_SIZE(XBMapNode, 0x18);

struct XBMapIter {
    XBMapNode* m_node;
    void _Inc();                                                   // 0x001565C9
};

class XBMap {
public:
    XBMap() { _Init(); }
    void _Init();                                                  // 0x00156841
    ~XBMap();                                                      // 0x00156B3E
    void _Rrotate(XBMapNode* where);                               // 0x00156585
    void _Lrotate(XBMapNode* where);                               // 0x001565FF
    void _Erase(XBMapNode* root);                                  // 0x00156641
    void clear();                                                  // 0x00156673
    XBMapNode* _Buynode();                                         // 0x00156699
    XBMapIter* erase(XBMapIter* ret, XBMapIter where);             // 0x00156866
    XBMapIter* erase(XBMapIter* ret, XBMapIter first, XBMapIter last);   // 0x00156AEB

    u8 m_alval;             // 0x00: comparator / allocator (empty)
    XBMapNode* m_head;      // 0x04
    u32 m_size;             // 0x08
};
PON_SIZE(XBMap, 0xC);

// The global at 0x0031031C (0x14 bytes): two words and the map; the SG code at
// 0x0016D0B3-0x0016D37F keeps its static memory blocks in it.
struct XBMemoryMap {
    s32 m_00;
    s32 m_04;
    XBMap m_map;            // 0x08

    XBMemoryMap();                                                 // 0x00156B69
    ~XBMemoryMap();                                                // 0x00156B7F
};
PON_SIZE(XBMemoryMap, 0x14);

// ---- XBBlockPool (0x20 bytes): fixed-size blocks in a reserved range ---------------------
class XBBlockPool {
public:
    XBBlockPool();                                                 // 0x00156B87
    ~XBBlockPool();                                                // 0x00156C37
    void Reset();                                                  // 0x00156B8D
    void* Alloc_00156BAE();                                        // 0x00156BAE (XBBufferAllocator.cpp's name)

    u8* m_base;             // 0x00: reserved address range
    u32 m_limit;            // 0x04: bytes that may be used
    u32 m_committed;        // 0x08: bytes committed (page multiple)
    u32 m_used;             // 0x0C
    u32 m_blockSize;        // 0x10
    s32 m_count;            // 0x14: blocks handed out
    void** m_free;          // 0x18: free list (first word links)
    s32 m_freeCount;        // 0x1C
};
PON_SIZE(XBBlockPool, 0x20);

// ---- XBStaticMemory (0x20 bytes) ---------------------------------------------------------------
// A std::vector of pointers (VC7.1: allocator byte, first, last, end); its _Tidy is
// the shared pointer-vector instance 0x0011608C (SU_DataSet.cpp).
struct XBPtrVector {
    u8 m_alval;             // 0x00
    void** m_first;         // 0x04
    void** m_last;          // 0x08
    void** m_end;           // 0x0C
    void _Tidy();           // 0x0011608C
    XBPtrVector() : m_first(NULL), m_last(NULL), m_end(NULL) {}
    ~XBPtrVector() { _Tidy(); }
};
PON_SIZE(XBPtrVector, 0x10);

class XBStaticMemory {
public:
    XBStaticMemory(u32 size);                                      // 0x00156C6E
    ~XBStaticMemory();                                             // 0x00156C4F
    void Reset();                                                  // 0x00156C1E

    XBPtrVector m_blocks;   // 0x00
    u8* m_base;             // 0x10: reserved range
    s32 m_14;               // 0x14
    u32 m_size;             // 0x18
    s32 m_1C;               // 0x1C
};
PON_SIZE(XBStaticMemory, 0x20);

bool XB_HasDebugSettings();                                        // 0x00156CA4
void SetXboxGameRegion();                                          // 0x00156CB0
void SetXboxLanguage();                                            // 0x00156CF7
