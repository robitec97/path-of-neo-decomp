// XBMemory.cpp (hypothesis: Matrix\xbox\Code\General\XBMemory.cpp) - 0x00156585-0x00156699
// and 0x00156841-0x00156D4A. See XBMemory.h.
//
// Placement (observed): the unit's header std::string is 0x002D8A48 (atexit thunk
// 0x0021B68F, after XBMain.cpp's); its dynamic initializer constructs the global
// 0x0031031C (constructor 0x00156B69, destructor 0x00156B7F). Its .rdata starts
// with a block of SSE constants (0x002AC5E4-0x002AC70F; .data pointers to them at
// 0x002D8A70.. are not referenced by code) followed by the SetXboxGameRegion
// messages; XBResource.cpp's strings follow ("XBSysMemData", 0x002AC788). The
// std::map instance (0x00156585-0x00156699) sits among XBMain.cpp's functions
// (template code); its only users are this unit and the SG code at 0x0016Dxxx.
#include "unknown/XBMemory.h"

#include "SU/DkStdexcept.h"
#include "unknown/RimTrace.h"

extern "C" {
// XAPI (config/symbols.d/SF_File_SXSystem.tsv).
void* __stdcall VirtualAlloc(void* address, u32 size, DWORD type, DWORD protect);
int __stdcall VirtualFree(void* address, u32 size, DWORD type);
DWORD __stdcall XGetGameRegion(void);
DWORD __stdcall XGetLanguage(void);
}
#define MEM_COMMIT 0x1000
#define MEM_RESERVE 0x2000
#define MEM_DECOMMIT 0x4000
#define MEM_RELEASE 0x8000
#define MEM_NOZERO 0x800000
#define PAGE_READWRITE 4

// Placement new (no <new> in the freestanding build).
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}
void* operator new(unsigned int size) throw();   // 0x00046D72 (SXAlloc.cpp, untracked)
void operator delete(void* p);                   // 0x0004697B

PON_REF(0x0011608C, &XBPtrVector::_Tidy);
PON_REF(0x002C62E0, &g_throwInfo_out_of_range);

extern void* g_debugSettings_002EF594;            // debugsettings (SX2Game.cpp)
PON_REF(0x002EF594, &g_debugSettings_002EF594);
extern s32 g_gameRegion_002EEC58;                 // the platform interface's region word
PON_REF(0x002EEC58, &g_gameRegion_002EEC58);
extern s32 g_language_002EF59C;                   // the language option (WadFile.md)
PON_REF(0x002EF59C, &g_language_002EF59C);
extern s32 g_language_002EF5A0;
PON_REF(0x002EF5A0, &g_language_002EF5A0);

// `throw E(message)` as MSVC emits it (see SU_DataSet.cpp).
template <class E>
__forceinline void XBThrow(const char* message, const DkThrowInfo* info) {
    alignas(4) char textStorage[sizeof(DkString)];
    alignas(4) char objectStorage[sizeof(E)];
    DkString* text = new (textStorage) DkString(message);
    E* object = new (objectStorage) E(*text);
    _CxxThrowException(object, info);
}

PON_DATA(0x0031031C) XBMemoryMap g_xbMemoryMap;

// ---- test fixtures ------------------------------------------------------------------------
// "tree": a red-black tree of 0x18-byte nodes at 0x4B000000 (the head, nil),
// 0x4B000100 ... 0x4B000E00 (the same shape as SU_DataSet.cpp's fixture), random
// colours; "treemap": `this` is the map with that head; rotations and _Inc run.
// PON_FIXTURE tree: poke=0x4B000000:{0x4B000400|0x4B000600} poke=0x4B000004:{0x4B000100|0x4B000200}
// PON_FIXTURE tree: poke=0x4B000008:{0x4B000A00|0x4B000E00} poke=0x4B000014:0x101
// PON_FIXTURE tree: poke=0x4B000100:0x4B000200 poke=0x4B000104:0x4B000000 poke=0x4B000108:0x4B000300
// PON_FIXTURE tree: poke=0x4B000200:0x4B000400 poke=0x4B000204:0x4B000100 poke=0x4B000208:0x4B000000
// PON_FIXTURE tree: poke=0x4B000300:0x4B000700 poke=0x4B000304:0x4B000100 poke=0x4B000308:0x4B000A00
// PON_FIXTURE tree: poke=0x4B000400:0x4B000000 poke=0x4B000404:0x4B000200 poke=0x4B000408:0x4B000500
// PON_FIXTURE tree: poke=0x4B000500:0x4B000600 poke=0x4B000504:0x4B000400 poke=0x4B000508:0x4B000000
// PON_FIXTURE tree: poke=0x4B000600:0x4B000000 poke=0x4B000604:0x4B000500 poke=0x4B000608:0x4B000000
// PON_FIXTURE tree: poke=0x4B000700:0x4B000800 poke=0x4B000704:0x4B000300 poke=0x4B000708:0x4B000900
// PON_FIXTURE tree: poke=0x4B000800:0x4B000000 poke=0x4B000804:0x4B000700 poke=0x4B000808:0x4B000000
// PON_FIXTURE tree: poke=0x4B000900:0x4B000000 poke=0x4B000904:0x4B000700 poke=0x4B000908:0x4B000000
// PON_FIXTURE tree: poke=0x4B000A00:0x4B000B00 poke=0x4B000A04:0x4B000300 poke=0x4B000A08:0x4B000000
// PON_FIXTURE tree: poke=0x4B000B00:0x4B000000 poke=0x4B000B04:0x4B000A00 poke=0x4B000B08:0x4B000C00
// PON_FIXTURE tree: poke=0x4B000C00:0x4B000000 poke=0x4B000C04:0x4B000B00 poke=0x4B000C08:0x4B000E00
// PON_FIXTURE tree: poke=0x4B000E00:0x4B000000 poke=0x4B000E04:0x4B000C00 poke=0x4B000E08:0x4B000000
// PON_FIXTURE tree: poke=0x4B000E14:{0|1} poke=0x4B000114:{0|1} poke=0x4B000214:{0|1} poke=0x4B000314:{0|1}
// PON_FIXTURE tree: poke=0x4B000414:{0|1} poke=0x4B000514:{0|1} poke=0x4B000614:{0|1} poke=0x4B000714:{0|1}
// PON_FIXTURE tree: poke=0x4B000814:{0|1} poke=0x4B000914:{0|1} poke=0x4B000A14:{0|1} poke=0x4B000B14:{0|1}
// PON_FIXTURE tree: poke=0x4B000C14:{0|1}
// PON_FIXTURE treemap: use=tree poke=0x4F000104:0x4B000000 poke=0x4F000108:{0|1|12}
// PON_FIXTURE treemap: execute=0x001565C9,0x001565FF,0x00156585

// =====================================================================================
// std::map instance
// =====================================================================================
// PON_TEST: conv=thiscall ret=void seeds=256 use=treemap args={0x4B000100|0x4B000200|0x4B000300|0x4B000500|0x4B000700|0x4B000A00|0x4B000B00}
PON_FUNC(0x00156585) void XBMap::_Rrotate(XBMapNode* where) {
    XBMapNode* node = where->left;
    where->left = node->right;
    if (!node->right->isnil)
        node->right->parent = where;
    node->parent = where->parent;
    if (where == m_head->parent)
        m_head->parent = node;
    else if (where == where->parent->right)
        where->parent->right = node;
    else
        where->parent->left = node;
    node->right = where;
    where->parent = node;
}

// PON_TEST: conv=thiscall ret=void seeds=256 use=tree args={0x4B000000|0x4B000100|0x4B000200|0x4B000300|0x4B000500|0x4B000600|0x4B000800|0x4B000900|0x4B000C00|0x4B000E00}
// PON_TEST: this=0x4A000000 poke=0x4A000000:{0x4B000000|0x4B000100|0x4B000200|0x4B000400|0x4B000600|0x4B000700|0x4B000900|0x4B000B00|0x4B000E00}
PON_FUNC(0x001565C9) void XBMapIter::_Inc() {
    if (m_node->isnil)
        return;   // end() stays
    if (!m_node->right->isnil) {
        XBMapNode* node = m_node->right;   // the smallest node of the right subtree
        while (!node->left->isnil)
            node = node->left;
        m_node = node;
    } else {
        XBMapNode* parent;   // climb while coming from a right child
        while (!(parent = m_node->parent)->isnil && m_node == parent->right)
            m_node = parent;
        m_node = parent;
    }
}

// PON_TEST: conv=thiscall ret=void seeds=256 use=treemap args={0x4B000100|0x4B000200|0x4B000300|0x4B000400|0x4B000700|0x4B000A00|0x4B000B00|0x4B000C00}
PON_FUNC(0x001565FF) void XBMap::_Lrotate(XBMapNode* where) {
    XBMapNode* node = where->right;
    where->right = node->left;
    if (!node->left->isnil)
        node->left->parent = where;
    node->parent = where->parent;
    if (where == m_head->parent)
        m_head->parent = node;
    else if (where == where->parent->left)
        where->parent->left = node;
    else
        where->parent->right = node;
    node->left = where;
    where->parent = node;
}

// Frees a subtree (recursively on the right, iteratively on the left).
// PON_TEST: conv=thiscall ret=void use=tree args={0x4B000000|0x4B000100|0x4B000200|0x4B000300|0x4B000400|0x4B000700}
PON_FUNC(0x00156641) void XBMap::_Erase(XBMapNode* root) {
    for (XBMapNode* node = root; !node->isnil; root = node) {
        _Erase(node->right);
        node = node->left;
        ::operator delete(root);
    }
}

// PON_TEST: conv=thiscall ret=void use=treemap
PON_FUNC(0x00156673) void XBMap::clear() {
    _Erase(m_head->parent);
    m_head->parent = m_head;
    m_size = 0;
    m_head->left = m_head;
    m_head->right = m_head;
}

// The head node: links NULL (each constructed with a null-checked placement
// new), black, not nil (the constructor sets that).
// PON_TEST: conv=thiscall ret=ptr stub=0x00046D72:{0|0x4C000000}
PON_FUNC(0x00156699) XBMapNode* XBMap::_Buynode() {
    XBMapNode* node = (XBMapNode*)::operator new(sizeof(XBMapNode));
    __asm__("" : "+r"(node));   // MSVC tests the result; clang assumes new(size) is never NULL
    if (node != NULL)
        node->left = NULL;
    node->parent = NULL;
    node->right = NULL;
    node->color = XBMAP_BLACK;
    node->isnil = 0;
    return node;
}

// The constructor's body (inline in XBMemoryMap's constructor).
// PON_TEST: conv=thiscall ret=void stub=0x00046D72:0x4C000000
PON_FUNC(0x00156841) void XBMap::_Init() {
    m_head = _Buynode();
    m_head->isnil = 1;
    m_head->parent = m_head;
    m_head->left = m_head;
    m_head->right = m_head;
    m_size = 0;
}

// Unlinks the node, rebalances the red-black tree, frees the node and returns
// its successor. Erasing end() throws out_of_range.
// PON_TEST: conv=thiscall ret=ptr seeds=1024 use=treemap
// PON_TEST: args=ptr,{0x4B000000|0x4B000100|0x4B000200|0x4B000300|0x4B000400|0x4B000500|0x4B000600|0x4B000700|0x4B000800|0x4B000900|0x4B000A00|0x4B000B00|0x4B000C00|0x4B000E00}
PON_FUNC(0x00156866) XBMapIter* XBMap::erase(XBMapIter* ret, XBMapIter where) {
    XBMapNode* erased = where.m_node;
    if (erased->isnil)
        XBThrow<std::out_of_range>("invalid map/set<T> iterator", &g_throwInfo_out_of_range);
    where._Inc();

    XBMapNode* fix;          // the node taking the erased node's place
    XBMapNode* fixParent;
    XBMapNode* node = erased;
    if (node->left->isnil)
        fix = node->right;
    else if (node->right->isnil)
        fix = node->left;
    else {
        node = where.m_node;     // two children: splice in the successor
        fix = node->right;
    }

    if (node == erased) {        // at most one child
        fixParent = erased->parent;
        if (!fix->isnil)
            fix->parent = fixParent;
        if (m_head->parent == erased)
            m_head->parent = fix;
        else if (fixParent->left == erased)
            fixParent->left = fix;
        else
            fixParent->right = fix;
        if (m_head->left == erased) {
            XBMapNode* min = fixParent;
            if (!fix->isnil)
                for (min = fix; !min->left->isnil; min = min->left) {}
            m_head->left = min;
        }
        if (m_head->right == erased) {
            XBMapNode* max = fixParent;
            if (!fix->isnil)
                for (max = fix; !max->right->isnil; max = max->right) {}
            m_head->right = max;
        }
    } else {                     // the successor takes the erased node's place
        erased->left->parent = node;
        node->left = erased->left;
        if (node == erased->right)
            fixParent = node;
        else {
            fixParent = node->parent;
            if (!fix->isnil)
                fix->parent = fixParent;
            fixParent->left = fix;
            node->right = erased->right;
            erased->right->parent = node;
        }
        if (m_head->parent == erased)
            m_head->parent = node;
        else if (erased->parent->left == erased)
            erased->parent->left = node;
        else
            erased->parent->right = node;
        node->parent = erased->parent;
        char color = node->color;
        node->color = erased->color;
        erased->color = color;
    }

    if (erased->color == XBMAP_BLACK) {   // a black node is gone: rebalance
        for (; fix != m_head->parent && fix->color == XBMAP_BLACK; fix = fixParent, fixParent = fix->parent) {
            if (fix == fixParent->left) {
                XBMapNode* sibling = fixParent->right;
                if (sibling->color == XBMAP_RED) {
                    sibling->color = XBMAP_BLACK;
                    fixParent->color = XBMAP_RED;
                    _Lrotate(fixParent);
                    sibling = fixParent->right;
                }
                if (sibling->isnil) {
                    // (cannot happen in a valid tree) climb
                } else if (sibling->left->color == XBMAP_BLACK && sibling->right->color == XBMAP_BLACK) {
                    sibling->color = XBMAP_RED;
                } else {
                    if (sibling->right->color == XBMAP_BLACK) {
                        sibling->left->color = XBMAP_BLACK;
                        sibling->color = XBMAP_RED;
                        _Rrotate(sibling);
                        sibling = fixParent->right;
                    }
                    sibling->color = fixParent->color;
                    fixParent->color = XBMAP_BLACK;
                    sibling->right->color = XBMAP_BLACK;
                    _Lrotate(fixParent);
                    break;
                }
            } else {
                XBMapNode* sibling = fixParent->left;
                if (sibling->color == XBMAP_RED) {
                    sibling->color = XBMAP_BLACK;
                    fixParent->color = XBMAP_RED;
                    _Rrotate(fixParent);
                    sibling = fixParent->left;
                }
                if (sibling->isnil) {
                    // (cannot happen in a valid tree) climb
                } else if (sibling->right->color == XBMAP_BLACK && sibling->left->color == XBMAP_BLACK) {
                    sibling->color = XBMAP_RED;
                } else {
                    if (sibling->left->color == XBMAP_BLACK) {
                        sibling->right->color = XBMAP_BLACK;
                        sibling->color = XBMAP_RED;
                        _Lrotate(sibling);
                        sibling = fixParent->left;
                    }
                    sibling->color = fixParent->color;
                    fixParent->color = XBMAP_BLACK;
                    sibling->left->color = XBMAP_BLACK;
                    _Rrotate(fixParent);
                    break;
                }
            }
        }
        fix->color = XBMAP_BLACK;
    }

    ::operator delete(erased);
    if (0 < m_size)
        --m_size;
    *ret = where;
    return ret;
}

// erase(first, last): the whole tree at once when it is [begin, end).
// (erase(where) and clear() are stubbed: run as callees, the original's
// __EH_prolog frame of erase traps in the emulator.)
// PON_TEST: conv=thiscall ret=ptr seeds=256 use=treemap
// PON_TEST: args=ptr,{0x4B000400|0x4B000600|0x4B000700|0x4B000E00},{0x4B000000|0x4B000000|0x4B000A00|0x4B000A00}
PON_FUNC(0x00156AEB) XBMapIter* XBMap::erase(XBMapIter* ret, XBMapIter first, XBMapIter last) {
    if (first.m_node == m_head->left && last.m_node == m_head) {
        clear();
        ret->m_node = m_head->left;
        return ret;
    }
    while (first.m_node != last.m_node) {
        XBMapIter where = first;
        first._Inc();
        XBMapIter tmp;
        erase(&tmp, where);
    }
    ret->m_node = first.m_node;
    return ret;
}

// PON_TEST: conv=thiscall ret=void use=treemap
PON_FUNC(0x00156B3E) XBMap::~XBMap() {
    XBMapIter tmp;
    XBMapIter first = {m_head->left};
    XBMapIter last = {m_head};
    erase(&tmp, first, last);
    ::operator delete(m_head);
    m_head = NULL;
    m_size = 0;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00156B69) XBMemoryMap::XBMemoryMap() {
    m_00 = 0;
    m_04 = 0;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00156B7F) XBMemoryMap::~XBMemoryMap() {}

// =====================================================================================
// XBBlockPool
// =====================================================================================
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00156B87) XBBlockPool::XBBlockPool() {
    m_base = NULL;
}

// Forgets every block and decommits (the size passed is one block's).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00156B8D) void XBBlockPool::Reset() {
    m_used = 0;
    m_committed = 0;
    m_free = NULL;
    m_count = 0;
    m_freeCount = 0;
    VirtualFree(m_base, m_blockSize, MEM_DECOMMIT);
}

// A block from the free list, else the next one (committing pages as needed);
// NULL past the limit.
// PON_TEST: conv=thiscall ret=ptr poke=0x4F000100:0x48000000 poke=0x4F000104:{0x10000|0x2000}
// PON_TEST: poke=0x4F000108:{0|0x1000|0x2000} poke=0x4F00010C:{0|0x0FC0|0x1FC0} poke=0x4F000110:{0x40|0x80}
// PON_TEST: poke=0x4F000118:{0|0|0x40000000} poke=0x4F00011C:{1|2} poke=0x40000000:0x40000100
PON_FUNC(0x00156BAE) void* XBBlockPool::Alloc_00156BAE() {
    void** block = m_free;
    if (block != NULL) {
        m_count++;
        m_free = (void**)*block;
        if (--m_freeCount == 0) m_free = NULL;
        return block;
    }
    u32 end = m_blockSize + m_used;
    if (end > m_limit) return NULL;
    if (end > m_committed) {
        u32 commit = (end + 0xFFF) & ~0xFFF;
        VirtualAlloc(m_base + m_committed, commit - m_committed, MEM_COMMIT | MEM_NOZERO, PAGE_READWRITE);
        m_committed = commit;
    }
    void* p = m_base + m_used;
    m_count++;
    m_used = m_blockSize + m_used;
    return p;
}

// =====================================================================================
// XBStaticMemory
// =====================================================================================
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00156C1E) void XBStaticMemory::Reset() {
    m_1C = 0;
    m_14 = 0;
    VirtualFree(m_base, m_size, MEM_DECOMMIT);
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00156C37) XBBlockPool::~XBBlockPool() {
    Reset();
    VirtualFree(m_base, 0, MEM_RELEASE);
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00156C4F) XBStaticMemory::~XBStaticMemory() {
    Reset();
    VirtualFree(m_base, 0, MEM_RELEASE);
}

// Reserves `size` bytes of address space.
// PON_TEST: conv=thiscall args=int ret=ptr
PON_FUNC(0x00156C6E) XBStaticMemory::XBStaticMemory(u32 size) {
    m_base = (u8*)VirtualAlloc(NULL, size, MEM_RESERVE, PAGE_READWRITE);
    m_size = size;
    m_1C = 0;
    m_14 = 0;
}

// =====================================================================================
// PON_TEST: conv=cdecl ret=bool poke=0x002EF594:{0|0x40000000}
PON_FUNC(0x00156CA4) bool XB_HasDebugSettings() {
    return g_debugSettings_002EF594 != NULL;
}

// The game's region code from the console's: 1 North America, 7 Japan, 4 Europe.
// PON_TEST: conv=cdecl ret=void stub=0x0017E471:{0|1|2|3|4|5}
PON_FUNC(0x00156CB0) void SetXboxGameRegion() {
    switch (XGetGameRegion()) {
    case 1:
        g_gameRegion_002EEC58 = 1;
        RimTrace("SetXboxGameRegion() - Set to North America\n");
        break;
    case 2:
        g_gameRegion_002EEC58 = 7;
        RimTrace("SetXboxGameRegion() - Set to Japan\n");
        break;
    case 4:
        g_gameRegion_002EEC58 = 4;
        RimTrace("SetXboxGameRegion() - Set to Europe\n");
        break;
    }
}

// The game language from the console's (only in Europe): English 0, French 1,
// Spanish 3, German 4, Italian 5.
// PON_TEST: conv=cdecl ret=void stub=0x0017E499:{0|1|2|3|4|5|6|7} stub=0x0017E471:{1|2|4|4|4|8}
PON_FUNC(0x00156CF7) void SetXboxLanguage() {
    DWORD language = XGetLanguage();
    s32 game = 0;
    DWORD region = XGetGameRegion();
    if (region == 1) {
        game = 0;
    } else if (region == 4) {
        switch (language) {
        case 1: game = 0; break;
        case 3: game = 4; break;
        case 4: game = 1; break;
        case 5: game = 3; break;
        case 6: game = 5; break;
        default: game = 0; break;
        }
    } else if (region == 2) {
        game = 0;
    }
    g_language_002EF59C = game;
    g_language_002EF5A0 = game;
}
