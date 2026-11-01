// hkbase.h - Havok's base library (hkbase, 0x001828B0-0x001856FF): memory,
// singletons, the serializable-object registry, hash maps, strings, streams,
// errors and the class reflection objects.
//
// Library code reconstructed from the binary. Class names come from RTTI
// (analysis/structures/rtti.json), from Havok's own strings (".\error\hkError.cpp",
// the singleton and class names in .rdata) or from the game's declarations
// (Matrix/Shared/havok/HavokLib.h, which this header extends); method and field
// names are descriptive (hypotheses) unless stated otherwise.
#pragma once
#include "Matrix/Shared/havok/HavokLib.h"
#include "Matrix/Shared/havok/SX2BaseSystem.h"

typedef __builtin_va_list hk_va_list;
#define hk_va_start(ap, last) __builtin_va_start(ap, last)
#define hk_va_end(ap) __builtin_va_end(ap)

// ---- C runtime (LIBCMT, config/symbols.tsv) -----------------------------------------------
extern "C" {
int _vsnprintf(char* buf, unsigned int n, const char* fmt, hk_va_list ap);   // 0x001FC257
int vsprintf(char* buf, const char* fmt, hk_va_list ap);                     // 0x001FACF6
char* strncpy(char* dst, const char* src, unsigned int n);                   // 0x001FA350
char* strrchr(const char* s, int c);                                         // 0x001FA320
void* memmove(void* dst, const void* src, unsigned int n);                   // 0x001FBD60
void* _aligned_malloc(unsigned int size, unsigned int align);                // 0x001FC5B4
void _aligned_free(void* p);                                                 // 0x001FC59F (config/symbols.d/hkbase.tsv)
}

// Memory classes of hkbase's own objects (the last argument of the hkMemory calls).
enum {
    HK_MEMCLASS_STRING = 0x11,       // hkString::strDup, string buffers
    HK_MEMCLASS_CLASS = 0x19,        // hkClass objects (0x00185540)
};

// ---- memory ------------------------------------------------------------------------------
// The system allocator hooks the pool takes its big blocks from (function
// pointers in .data, initially 0x00182BC0 / 0x00182BD0: _aligned_malloc /
// _aligned_free).
typedef void* (*hkSystemMallocFunc)(int nbytes, int alignment);
typedef void (*hkSystemFreeFunc)(void* p);
extern hkSystemMallocFunc g_hkSystemMalloc_002E4704;
extern hkSystemFreeFunc g_hkSystemFree_002E4708;
PON_REF(0x002E4704, &g_hkSystemMalloc_002E4704);
PON_REF(0x002E4708, &g_hkSystemFree_002E4708);
void* hkSystemMalloc(int nbytes, int alignment);   // 0x00182BC0
void hkSystemFree(void* p);                        // 0x00182BD0

// What calculateStatistics reports (layout from hkPoolMemory's slot 7).
struct hkMemoryStatistics {
    s32 m_allocated;     // 0x00: system bytes (blocks x (size + overhead))
    s32 m_used;          // 0x04: bytes in chunks handed out
    s32 m_08;            // 0x08
    s32 m_0C;            // 0x0C
    u8 m_10[8];
    s32 m_18;            // 0x18 (not written by the pool)
    s32 m_1C;            // 0x1C
};

// ---- strings (static helpers, cdecl) -----------------------------------------------------
struct hkString {
    static int vsnprintf(char* buf, int n, const char* fmt, hk_va_list ap);   // 0x00185130 (jmp)
    static int snprintf(char* buf, int n, const char* fmt, ...);              // 0x00185140
    static int sprintf(char* buf, const char* fmt, ...);                      // 0x00185160
    static int strCasecmp(const char* a, const char* b);                      // 0x00185180
    static void strNcpy(char* dst, const char* src, int n);                   // 0x00185200
    static int strLen(const char* s);                                         // 0x00185220
    static char* strRchr(const char* s, int c);                               // 0x00185240 (jmp)
    static void memCpy(void* dst, const void* src, int n);                    // 0x00185250
    static void memMove(void* dst, const void* src, int n);                   // 0x00185270 (jmp)
    static void memSet(void* dst, int c, int n);                              // 0x00185280
    static char* strDup(const char* s);                                       // 0x001852B0
};

// ---- hash map --------------------------------------------------------------------------
// Pointer-size keys to pointer-size values: open addressing with linear probing
// (hash: (key >> 4) * 0x9E3779B1, masked), key 0 marks a free slot. One block
// (memory class 0x12) holds the m_hashMod + 1 keys, then as many values. An
// iterator is a slot index; m_hashMod + 1 is the end. Name hypothesis.
class hkPointerMap {
public:
    hkPointerMap();                       // 0x00185030
    ~hkPointerMap();                      // 0x00185070
    int getIterator() const;              // 0x00184E00
    u32 getValue(int it) const;           // 0x00184E20
    void setValue(int it, u32 value);     // 0x00184E40
    int getNext(int it) const;            // 0x00184E60
    hkBool isValid(int it) const;         // 0x00184E90
    void insert(u32 key, u32 value);      // 0x00184EB0
    int findKey(u32 key) const;           // 0x00184F30
    void remove(int it);                  // 0x00184F70
    void resizeTable(int capacity);       // 0x00185090

    u32* m_elem;        // 0x00: keys, then values
    s32 m_numElems;     // 0x04
    s32 m_hashMod;      // 0x08: capacity - 1 (a power of two minus one)
};
PON_SIZE(hkPointerMap, 0xC);

static inline u32 hkPointerMap_hash(u32 key, u32 mod) {
    return ((key >> 4) * 0x9E3779B1u) & mod;
}

// ---- hkArray storage ---------------------------------------------------------------------
// Reallocation helpers of hkArray<T> (cdecl; memory class 0x12): reserve exactly
// `capacity` elements; reserve room for one more (double, at least 1).
struct hkArrayUtil {
    static void reserve(void* array, int capacity, int elementSize);   // 0x00184D20
    static void reserveMore(void* array, int elementSize);             // 0x00184D90
};

// ---- class reflection ----------------------------------------------------------------------
// hkClass (string "hkClass"; vftable 0x002B0624): a static description of a
// serializable class. Constructed at start-up by the library's initializers.
class hkClass;

// ---- stack traces ------------------------------------------------------------------------
// Walks the caller's EBP chain (x86 frames) for the error handler's stack
// traces (vftable 0x002B0654; src/havok/hkbase/hkStackTracer.cpp).
class hkStackTracer : public hkReferencedObject {
public:
    typedef void (*PrintFunc)(const char* line, void* context);
    hkStackTracer();                                                                // 0x00185620
    ~hkStackTracer();                                                               // the folded 0x001835D0
    void dumpStackTrace(const u32* trace, int depth, PrintFunc func, void* context);   // 0x00185570
    int getStackTrace(u32* trace, int maxDepth);                                    // 0x001855E0
};

// ---- the folded empty destructor ------------------------------------------------------
// 0x001835D0: `vptr = hkBaseObject's vftable` (the destructor of every class
// whose own destructor is empty; called, never inlined, in the library).
// Declarations of such destructors are bound to it in config/symbols.d.
void __thiscall hkBaseObject_emptyDestructor_001835D0(hkBaseObject* self);

// ---- singletons -----------------------------------------------------------------------------
// One node per singleton (static data): the creation function, the next node
// and where the instance pointer lives. hkBaseSystem walks the list
// (head 0x0037B1B8) in dependency order (a creation function returning NULL
// is retried after the others).
struct hkSingletonInitNode {
    hkReferencedObject* (*m_createFunc)();   // 0x00
    hkSingletonInitNode* m_next;             // 0x04
    hkReferencedObject** m_value;            // 0x08
};
