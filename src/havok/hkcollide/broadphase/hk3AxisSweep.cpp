// hk3AxisSweep.cpp - Havok library: the 3-axis sweep broad phase
// (0x00206F90-0x0020CC1F). See hk3AxisSweep.h.
//
// Semantics and open points: docs/findings/hk3AxisSweep.md.
#include "havok/hkcollide/broadphase/hk3AxisSweep.h"
#include "havok/hkdynamics/hkdynamics.h"   // hkLocalArray, hkBroadPhaseHandlePair, placement new

// The CRT's array construction / destruction helpers (stdcall).
void __stdcall eh_vector_constructor_iterator_001F93BA(void* p, u32 size, s32 count, void* ctor, void* dtor);
void __stdcall eh_vector_destructor_iterator_001F92F8(void* p, u32 size, s32 count, void* dtor);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);

// The out-of-line hkArray<T> constructor (here) and destructor (hkdynamics'
// copy 0x001A7750) the iterators get.
hkArray<hkBpEndPoint>* __thiscall hkArray_construct_00208AC0(hkArray<hkBpEndPoint>* a);
void __thiscall hkArray_destruct_001A7750(hkArray<hkBpEndPoint>* a);
PON_REF(0x001A7750, &hkArray_destruct_001A7750);

// hkArray<T>::reserve (inline): a capacity below n grows to max(2 x capacity, n).
template <typename T>
static inline void hk3AxisSweep_reserve(hkArray<T>& a, int n) {
    int capacity = a.m_capacityAndFlags & 0x7FFFFFFF;
    if (capacity < n) {
        int doubled = capacity + capacity;
        hkArrayUtil::reserve(&a, n < doubled ? doubled : n, sizeof(T));
    }
}
// hkArray<T>::expandOne (inline): room for one more, then the new element.
template <typename T>
static inline T* hk3AxisSweep_expandOne(hkArray<T>& a) {
    if (a.m_size == (a.m_capacityAndFlags & 0x7FFFFFFF))
        hkArrayUtil::reserveMore(&a, sizeof(T));
    T* e = &a.m_data[a.m_size];
    a.m_size++;
    return e;
}
// hkArray<T>::pushBackUnchecked (inline).
template <typename T>
static inline void hk3AxisSweep_pushBack(hkArray<T>& a, const T& e) {
    a.m_data[a.m_size] = e;
    a.m_size++;
}
template <typename T>
static inline void hk3AxisSweep_freeArray(hkArray<T>& a) {
    if (a.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(a.m_data, (a.m_capacityAndFlags & 0x7FFFFFFF) * sizeof(T),
                                             HK_MEMCLASS_ARRAY);
}

// The quantisation of a coordinate: (v + offset) * scale clamped to
// [0, 65532], plus 65536 so that the float's mantissa holds the 16-bit result
// (bits 7-22), with bit 0 set.
static inline u32 hk3AxisSweep_quantize(hkQuadReal v, hkQuadReal offset, hkQuadReal scale) {
    v = (v + offset) * scale;
    v = __builtin_ia32_minps(v, hkQuadSplat(65532.0f));
    v = __builtin_ia32_maxps(v, hkQuadSplat(0.0f));
    v = v + hkQuadSplat(65536.0f);
    return (((u32)((hkQuadInt)v)[0] >> 7) & 0xFFFF) | 1;
}

// The quantisation of an AABB corner (slots 1, 2, 5, 9, ...): the same
// clamped value with 65536 added, all four lanes.
static inline hkQuadReal hk3AxisSweep_quantizeQuad(hkQuadReal v, hkQuadReal offset, hkQuadReal scale) {
    v = (v + offset) * scale;
    v = __builtin_ia32_minps(v, hkQuadSplat(65532.0f));
    v = __builtin_ia32_maxps(v, hkQuadSplat(0.0f));
    return v + hkQuadSplat(65536.0f);
}
// A minimum's end point value has bit 0 clear, a maximum's set.
static inline u32 hk3AxisSweep_minValue(hkQuadReal q, int i) {
    return ((u32)((hkQuadInt)q)[i] >> 7) & 0xFFFE;
}
static inline u32 hk3AxisSweep_maxValue(hkQuadReal q, int i) {
    return (((u32)((hkQuadInt)q)[i] >> 7) & 0xFFFF) | 1;
}

// The packed y / z end point indices of a node (min_y | min_z << 16 at +0,
// max_y | max_z << 16 at +4) are read as dwords.
typedef u32 __attribute__((may_alias)) hkBpWord;
typedef float hkBpQuad __attribute__((vector_size(16), may_alias));

// Whether nodes a and b overlap in y and z: both 32-bit differences of the
// packed indices (borrow included) with the sign bits of their halves clear.
static inline bool hk3AxisSweep_overlapsYZ(const hkBpNode* a, const hkBpNode* b) {
    const hkBpWord* pa = (const hkBpWord*)a;
    const hkBpWord* pb = (const hkBpWord*)b;
    return (((pa[1] - pb[0]) | (pb[1] - pa[0])) & 0x80008000u) == 0;
}
// The same over z and x (16-bit differences; slot 5's y axis).
static inline bool hk3AxisSweep_overlapsZX(const hkBpNode* a, const hkBpNode* b) {
    u32 t = (u16)(a->max_z - b->min_z) | (u16)(b->max_z - a->min_z) | (u16)(a->max_x - b->min_x) |
            (u16)(b->max_x - a->min_x);
    return (t & 0x8000) == 0;
}
// Over x and y (slot 5's z axis).
static inline bool hk3AxisSweep_overlapsXY(const hkBpNode* a, const hkBpNode* b) {
    u32 t = (u16)(b->max_x - a->min_x) | (u16)(a->max_x - b->min_x) | (u16)(b->max_y - a->min_y) |
            (u16)(a->max_y - b->min_y);
    return (t & 0x8000) == 0;
}

// The marker a marker node's handle names (its byte offset | 1).
static inline hkBpMarker* hk3AxisSweep_marker(hkBpMarker* markers, u32 handle) {
    return (hkBpMarker*)((u8*)markers + (handle & ~1u));
}
static inline int hk3AxisSweep_indexOf(const hkArray<u16>& a, u16 v) {
    for (int i = 0; i < a.m_size; i++)
        if (a.m_data[i] == v)
            return i;
    return -1;
}
// hkArray::removeAt by copying the last element over it.
static inline void hk3AxisSweep_removeValue(hkArray<u16>& a, u16 v) {
    int i = hk3AxisSweep_indexOf(a, v);
    a.m_size--;
    a.m_data[i] = a.m_data[a.m_size];
}
static inline void hk3AxisSweep_addPair(hkArray<hkBroadPhaseHandlePair>& pairs, u32 a, u32 b) {
    hkBroadPhaseHandlePair* p = hk3AxisSweep_expandOne(pairs);
    p->m_a = (void*)a;
    p->m_b = (void*)b;
}

// A buffer on hkMemory's stack (inline, as hkLocalArray's constructor and
// destructor do it).
static inline void* hk3AxisSweep_stackAlloc(int bytes) {
    hkMemory* mem = g_hkMemory_0037B1A0;
    if (bytes > mem->m_stackFree)
        return mem->allocateStack(bytes);
    void* p = mem->m_stackCurrent;
    mem->m_stackCurrent += bytes;
    mem->m_stackFree -= bytes;
    return p;
}
static inline void hk3AxisSweep_stackFree(void* p, int bytes) {
    hkMemory* mem = g_hkMemory_0037B1A0;
    if (bytes == 0 || (p != mem->m_stackData && mem->m_stackData != 0)) {
        mem->m_stackCurrent -= bytes;
        mem->m_stackFree += bytes;
    } else {
        mem->deallocateStack(p, bytes);
    }
}

// ---- the overlap bit field of slots 1 and 3 --------------------------------------------
// A word of the bit field (the element type of the local array 0x00208C10).
struct hkBpBitWord {
    u32 m_bits;
};
static inline void hk3AxisSweep_toggle(u32* bits, u32 i) {
    bits[i >> 5] ^= 1u << (i & 31);
}
// Clears (numNodes >> 7) + 1 blocks of 128 bits (movaps).
static inline void hk3AxisSweep_clearBits(u32* bits, int numNodes) {
    hkBpQuad zero = {0.0f, 0.0f, 0.0f, 0.0f};
    hkBpQuad* p = (hkBpQuad*)bits;
    for (int i = numNodes >> 7; i >= 0; i--)
        *p++ = zero;
}
// Sets the bits of the nodes whose x intervals contain the end point at
// minIndex or start between minIndex and maxIndex. The scan starts after the
// start sentinel, or at the marker below minValue: its own bit, the objects in
// its list, minus those starting inside the marker's own interval.
// Where the x scan starts: after the start sentinel, or (with markers) after
// the minimum of the marker below minValue, whose own bit and list are
// toggled in and whose interval's minima cleared.
static inline hkBpEndPoint* hk3AxisSweep_scanStart(hk3AxisSweep* s, u32* bits, int minValue) {
    hkBpEndPoint* ep = s->axes()[0].m_data + 1;
    if (s->m_numMarkers != 0) {
        int m = minValue >> (16 - s->m_ld2NumMarkers);
        if (m > 0) {
            hkBpMarker* marker = &s->m_markers[m - 1];
            hk3AxisSweep_toggle(bits, marker->m_nodeIndex);
            const u16* o = marker->m_overlappingObjects.m_data;
            for (int i = marker->m_overlappingObjects.m_size; i > 0; i--)
                hk3AxisSweep_toggle(bits, *o++);
            const hkBpNode* mnode = &s->m_nodes.m_data[marker->m_nodeIndex];
            hkBpEndPoint* axis = s->axes()[0].m_data;
            hkBpEndPoint* end = &axis[mnode->max_x];
            for (hkBpEndPoint* q = &axis[mnode->min_x + 1]; q < end; q++)
                if (!(q->m_value & 1))
                    bits[q->m_nodeIndex >> 5] &= ~(1u << (q->m_nodeIndex & 31));
            ep = &s->axes()[0].m_data[mnode->min_x + 1];
        }
    }
    return ep;
}
// Sets the bits of the nodes whose x intervals contain the end point at
// minIndex or start between minIndex and maxIndex (slots 1 and 3).
static inline void hk3AxisSweep_findXOverlaps(hk3AxisSweep* s, u32* bits, int minValue, int minIndex, int maxIndex) {
    hkBpEndPoint* ep = hk3AxisSweep_scanStart(s, bits, minValue);
    hkBpEndPoint* end = &s->axes()[0].m_data[minIndex];
    for (; ep < end; ep++)
        hk3AxisSweep_toggle(bits, ep->m_nodeIndex);
    end = &s->axes()[0].m_data[maxIndex];
    for (ep++; ep < end; ep++)
        if (!(ep->m_value & 1))
            hk3AxisSweep_toggle(bits, ep->m_nodeIndex);
}
// Calls f(other) for every node whose bit is set and that overlaps `node` in y
// and z (eight clear bits are skipped at once).
template <typename F>
static inline void hk3AxisSweep_forEachOverlap(hk3AxisSweep* s, const u32* bits, const hkBpNode* node, F f) {
    hkBpNode* nodes = s->m_nodes.m_data;
    const u32* wordsEnd = bits + (s->m_nodes.m_size >> 5) + 1;
    for (const u32* w = bits; w < wordsEnd; w++, nodes += 32) {
        u32 word = *w;
        if (word == 0)
            continue;
        hkBpNode* n = nodes;
        do {
            if ((word & 0xFF) == 0) {
                n += 8;
                word >>= 8;
                continue;
            }
            if ((word & 1) && hk3AxisSweep_overlapsYZ(node, n))
                f(n);
            n++;
            word >>= 1;
        } while (word != 0);
    }
}

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "extents": the world's AABB (0x40000100 min, 0x40200100 max), w 0.
// PON_FIXTURE extents: poke=0x40000100:{0xC2C80000|0xC4FA0000} poke=0x40000104:0xC2480000
// PON_FIXTURE extents: poke=0x40000108:{0xC3480000|0x3F800000} poke=0x4000010C:0
// PON_FIXTURE extents: poke=0x40200100:{0x42C80000|0x44FA0000} poke=0x40200104:0x43960000
// PON_FIXTURE extents: poke=0x40200108:{0x43480000|0x41200000} poke=0x4020010C:0
// "stack": hkMemory's stack for the local arrays (16-byte aligned, room enough;
// the destructors' inline path).
// PON_FIXTURE stack: poke=0x4E000008:0x4C000000 poke=0x4E00000C:0x1000 poke=0x4E000014:0x4D000000
// "sweep": three consistent sweeps built by the constructor and addObject
// over the world (-100, -50, -200)-(100, 300, 200): this = 0x4F000100 without
// markers, 0x4F100100 and 0x4F200100 with three (x = -50, 0, 50), seven
// objects each. Their handles are shared (0x4A040000 + 0x20 j holds the same
// node index in all three; the sweeps without them have objects first, handles
// 0x4A0E0000 / 0x4A2E0000 + 0x20 i). The nodes are reordered as a
// defragmentation could leave them: the last node spans two markers (sweep 1)
// or is a marker (sweep 2). Nodes / axes / markers / marker lists at
// 0x4Ak00000-0x4Ak3xxxx (sweep k). Node and axis capacities are full, have
// room or (nodes) are below the size. Generated from a model of the code
// (gen.py / states.py in the scratch directory).
// PON_FIXTURE sweep: poke=0x4F000100:0x2BA080 poke=0x4F000104:0x10080 poke=0x4F000110:0x42C80000 poke=0x4F000120:0x42C80190 poke=0x4F000130:0x43A3D47B poke=0x4F000114:0x42480000 poke=0x4F000124:0x42480578
// PON_FIXTURE sweep: poke=0x4F000134:0x433B3BFA poke=0x4F000118:0x43480000 poke=0x4F000128:0x43480190 poke=0x4F000138:0x4323D47B poke=0x4F00011C:0x0 poke=0x4F00012C:0x0 poke=0x4F00013C:0x0
// PON_FIXTURE sweep: poke=0x4F000140:0x4A000000 poke=0x4F000144:0xB poke=0x4F000148:{3|7|11|15} poke=0x4F00014C:0x4A010000 poke=0x4F000150:0x16 poke=0x4F000154:{1|22|26} poke=0x4F000158:0x4A011000
// PON_FIXTURE sweep: poke=0x4F00015C:0x16 poke=0x4F000160:{1|22|26} poke=0x4F000164:0x4A012000 poke=0x4F000168:0x16 poke=0x4F00016C:{1|22|26} poke=0x4F000170:0x0 poke=0x4F000174:0x0
// PON_FIXTURE sweep: poke=0x4F000178:0x0 poke=0x4F00017C:0x3A800000 poke=0x4A000000:0x0 poke=0x4A000004:0x150015 poke=0x4A000008:0x150000 poke=0x4A00000C:0x0 poke=0x4A000010:0x120002
// PON_FIXTURE sweep: poke=0x4A000014:0x140003 poke=0x4A000018:0x140013 poke=0x4A00001C:0x4A0E0000 poke=0x4A000020:0x10010 poke=0x4A000024:0x20013 poke=0x4A000028:0x120010 poke=0x4A00002C:0x4A0E0020
// PON_FIXTURE sweep: poke=0x4A000030:0x90012 poke=0x4A000034:0xB0014 poke=0x4A000038:0xB0009 poke=0x4A00003C:0x4A0E0040 poke=0x4A000040:0x60004 poke=0x4A000044:0xA0007 poke=0x4A000048:0x70004
// PON_FIXTURE sweep: poke=0x4A00004C:0x4A040000 poke=0x4A000050:0x80006 poke=0x4A000054:0xD0009 poke=0x4A000058:0xC0006 poke=0x4A00005C:0x4A040020 poke=0x4A000060:0x4000D poke=0x4A000064:0x70011
// PON_FIXTURE sweep: poke=0x4A000068:0xD0008 poke=0x4A00006C:0x4A0400C0 poke=0x4A000070:0x30001 poke=0x4A000074:0x50005 poke=0x4A000078:0x11000E poke=0x4A00007C:0x4A040060 poke=0x4A000080:0xF000A
// PON_FIXTURE sweep: poke=0x4A000084:0x13000F poke=0x4A000088:0x30001 poke=0x4A00008C:0x4A040080 poke=0x4A000090:0x10000B poke=0x4A000094:0x11000E poke=0x4A000098:0x50002 poke=0x4A00009C:0x4A0400A0
// PON_FIXTURE sweep: poke=0x4A0000A0:0xC0008 poke=0x4A0000A4:0xE000C poke=0x4A0000A8:0xF000A poke=0x4A0000AC:0x4A040040 poke=0x4A010000:0x0 poke=0x4A010004:0x80CCC poke=0x4A010008:0x91332
// PON_FIXTURE sweep: poke=0x4A01000C:0x82667 poke=0x4A010010:0x43332 poke=0x4A010014:0x93333 poke=0x4A010018:0x55998 poke=0x4A01001C:0x46665 poke=0x4A010020:0x66CCA poke=0x4A010024:0x37330
// PON_FIXTURE sweep: poke=0x4A010028:0xA7FFE poke=0x4A01002C:0x37FFF poke=0x4A010030:0x58CCB poke=0x4A010034:0x69FFF poke=0x4A010038:0x7A662 poke=0x4A01003C:0xAB331 poke=0x4A010040:0x2D996
// PON_FIXTURE sweep: poke=0x4A010044:0x7D997 poke=0x4A010048:0x2E663 poke=0x4A01004C:0x1F994 poke=0x4A010050:0x1FD6D poke=0x4A010054:0xFFFD poke=0x4A011000:0x0 poke=0x4A011004:0x70750
// PON_FIXTURE sweep: poke=0x4A011008:0x115F0 poke=0x4A01100C:0x11D43 poke=0x4A011010:0x42490 poke=0x4A011014:0x72BE3 poke=0x4A011018:0x53332 poke=0x4A01101C:0x44925 poke=0x4A011020:0xA5072
// PON_FIXTURE sweep: poke=0x4A011024:0x55F15 poke=0x4A011028:0x86DB4 poke=0x4A01102C:0x97C54 poke=0x4A011030:0xA7C57 poke=0x4A011034:0x69246 poke=0x4A011038:0x9A839 poke=0x4A01103C:0x8B6D9
// PON_FIXTURE sweep: poke=0x4A011040:0x2DB6A poke=0x4A011044:0x6DB6B poke=0x4A011048:0x3F15A poke=0x4A01104C:0x2F15D poke=0x4A011050:0x3F8AD poke=0x4A011054:0xFFFD poke=0x4A012000:0x0
// PON_FIXTURE sweep: poke=0x4A012004:0x20666 poke=0x4A012008:0x21333 poke=0x4A01200C:0x71FFE poke=0x4A012010:0x63FFE poke=0x4A012014:0x75999 poke=0x4A012018:0x45FFE poke=0x4A01201C:0x66665
// PON_FIXTURE sweep: poke=0x4A012020:0x57330 poke=0x4A012024:0x37FFE poke=0x4A012028:0x47FFF poke=0x4A01202C:0x38333 poke=0x4A012030:0xA9330 poke=0x4A012034:0x59999 poke=0x4A012038:0xAB997
// PON_FIXTURE sweep: poke=0x4A01203C:0x8BFFC poke=0x4A012040:0x9C662 poke=0x4A012044:0x9D997 poke=0x4A012048:0x1DFFC poke=0x4A01204C:0x8DFFD poke=0x4A012050:0x1E663 poke=0x4A012054:0xFFFD
// PON_FIXTURE sweep: poke=0x4A0E0000:0x1 poke=0x4A0E0020:0x2 poke=0x4A0E0040:0x3 poke=0x4A040000:0x4 poke=0x4A040020:0x5 poke=0x4A040040:0xA poke=0x4A040060:0x7
// PON_FIXTURE sweep: poke=0x4A040080:0x8 poke=0x4A0400A0:0x9 poke=0x4A0400C0:0x6
// PON_FIXTURE sweep: poke=0x4F100100:0x2BA080 poke=0x4F100104:0x10080 poke=0x4F100110:0x42C80000 poke=0x4F100120:0x42C80190 poke=0x4F100130:0x43A3D47B poke=0x4F100114:0x42480000 poke=0x4F100124:0x42480578
// PON_FIXTURE sweep: poke=0x4F100134:0x433B3BFA poke=0x4F100118:0x43480000 poke=0x4F100128:0x43480190 poke=0x4F100138:0x4323D47B poke=0x4F10011C:0x0 poke=0x4F10012C:0x0 poke=0x4F10013C:0x0
// PON_FIXTURE sweep: poke=0x4F100140:0x4A100000 poke=0x4F100144:0xB poke=0x4F100148:{3|7|11|15} poke=0x4F10014C:0x4A110000 poke=0x4F100150:0x16 poke=0x4F100154:{1|22|26} poke=0x4F100158:0x4A111000
// PON_FIXTURE sweep: poke=0x4F10015C:0x10 poke=0x4F100160:{1|16|20} poke=0x4F100164:0x4A112000 poke=0x4F100168:0x10 poke=0x4F10016C:{1|16|20} poke=0x4F100170:0x3 poke=0x4F100174:0x2
// PON_FIXTURE sweep: poke=0x4F100178:0x4A120000 poke=0x4F10017C:0x3A800000 poke=0x4A100000:0x0 poke=0x4A100004:0xF000F poke=0x4A100008:0x150000 poke=0x4A10000C:0x0 poke=0x4A100010:0x0
// PON_FIXTURE sweep: poke=0x4A100014:0xF000F poke=0x4A100018:0x80005 poke=0x4A10001C:0x1 poke=0x4A100020:0x0 poke=0x4A100024:0xF000F poke=0x4A100028:0xE000D poke=0x4A10002C:0x11
// PON_FIXTURE sweep: poke=0x4A100030:0x0 poke=0x4A100034:0xF000F poke=0x4A100038:0x120011 poke=0x4A10003C:0x21 poke=0x4A100040:0x40002 poke=0x4A100044:0x80006 poke=0x4A100048:0xA0003
// PON_FIXTURE sweep: poke=0x4A10004C:0x4A040000 poke=0x4A100050:0x60004 poke=0x4A100054:0xB0009 poke=0x4A100058:0xF000B poke=0x4A10005C:0x4A040020 poke=0x4A100060:0x2000C poke=0x4A100064:0x5000E
// PON_FIXTURE sweep: poke=0x4A100068:0xC0007 poke=0x4A10006C:0x4A0400C0 poke=0x4A100070:0x10001 poke=0x4A100074:0x30003 poke=0x4A100078:0x130010 poke=0x4A10007C:0x4A040060 poke=0x4A100080:0xD000A
// PON_FIXTURE sweep: poke=0x4A100084:0xE000D poke=0x4A100088:0x20001 poke=0x4A10008C:0x4A040080 poke=0x4A100090:0x70005 poke=0x4A100094:0x90008 poke=0x4A100098:0x90004 poke=0x4A10009C:0x4A0400A0
// PON_FIXTURE sweep: poke=0x4A1000A0:0xA0007 poke=0x4A1000A4:0xC000B poke=0x4A1000A8:0x140006 poke=0x4A1000AC:0x4A040040 poke=0x4A110000:0x0 poke=0x4A110004:0x80CCC poke=0x4A110008:0x82667
// PON_FIXTURE sweep: poke=0x4A11000C:0x43332 poke=0x4A110010:0x93998 poke=0x4A110014:0x14000 poke=0x4A110018:0xA4000 poke=0x4A11001C:0x64000 poke=0x4A110020:0x14001 poke=0x4A110024:0x94667
// PON_FIXTURE sweep: poke=0x4A110028:0x44CCD poke=0x4A11002C:0x55998 poke=0x4A110030:0x65999 poke=0x4A110034:0x28000 poke=0x4A110038:0x28001 poke=0x4A11003C:0x58CCB poke=0x4A110040:0x7B996
// PON_FIXTURE sweep: poke=0x4A110044:0x3C000 poke=0x4A110048:0x3C001 poke=0x4A11004C:0x7C665 poke=0x4A110050:0xACCCB poke=0x4A110054:0xFFFD poke=0x4A111000:0x0 poke=0x4A111004:0x70750
// PON_FIXTURE sweep: poke=0x4A111008:0x42490 poke=0x4A11100C:0x72BE3 poke=0x4A111010:0x53332 poke=0x4A111014:0x941D2 poke=0x4A111018:0x44925 poke=0x4A11101C:0xA5072 poke=0x4A111020:0x95075
// PON_FIXTURE sweep: poke=0x4A111024:0x55F15 poke=0x4A111028:0x86DB4 poke=0x4A11102C:0xA7C57 poke=0x4A111030:0x69246 poke=0x4A111034:0x8B6D9 poke=0x4A111038:0x6DB6B poke=0x4A11103C:0xFFFD
// PON_FIXTURE sweep: poke=0x4A112000:0x0 poke=0x4A112004:0x71FFE poke=0x4A112008:0x63FFE poke=0x4A11200C:0x75999 poke=0x4A112010:0x45FFE poke=0x4A112014:0x66665 poke=0x4A112018:0x57330
// PON_FIXTURE sweep: poke=0x4A11201C:0x97996 poke=0x4A112020:0x47FFF poke=0x4A112024:0x98665 poke=0x4A112028:0xA9330 poke=0x4A11202C:0x59999 poke=0x4A112030:0xAB997 poke=0x4A112034:0x8BFFC
// PON_FIXTURE sweep: poke=0x4A112038:0x8DFFD poke=0x4A11203C:0xFFFD poke=0x4A120000:0x40000001 poke=0x4A120004:0x4A130000 poke=0x4A120008:{4|3} poke=0x4A12000C:0x4 poke=0x4A130000:0x9000A
// PON_FIXTURE sweep: poke=0x4A130004:0x40006 poke=0x4A120010:0x80000002 poke=0x4A120014:0x4A130100 poke=0x4A120018:{2|1} poke=0x4A12001C:0x5 poke=0x4A130100:0xA0005 poke=0x4A120020:0xC0000003
// PON_FIXTURE sweep: poke=0x4A120024:0x4A130200 poke=0x4A120028:{2|1} poke=0x4A12002C:0x2 poke=0x4A130200:0x7000A
// PON_FIXTURE sweep: poke=0x4F200100:0x2BA080 poke=0x4F200104:0x10080 poke=0x4F200110:0x42C80000 poke=0x4F200120:0x42C80190 poke=0x4F200130:0x43A3D47B poke=0x4F200114:0x42480000 poke=0x4F200124:0x42480578
// PON_FIXTURE sweep: poke=0x4F200134:0x433B3BFA poke=0x4F200118:0x43480000 poke=0x4F200128:0x43480190 poke=0x4F200138:0x4323D47B poke=0x4F20011C:0x0 poke=0x4F20012C:0x0 poke=0x4F20013C:0x0
// PON_FIXTURE sweep: poke=0x4F200140:0x4A200000 poke=0x4F200144:0xC poke=0x4F200148:{3|7|12|16} poke=0x4F20014C:0x4A210000 poke=0x4F200150:0x18 poke=0x4F200154:{1|24|28} poke=0x4F200158:0x4A211000
// PON_FIXTURE sweep: poke=0x4F20015C:0x12 poke=0x4F200160:{1|18|22} poke=0x4F200164:0x4A212000 poke=0x4F200168:0x12 poke=0x4F20016C:{1|18|22} poke=0x4F200170:0x3 poke=0x4F200174:0x2
// PON_FIXTURE sweep: poke=0x4F200178:0x4A220000 poke=0x4F20017C:0x3A800000 poke=0x4A200000:0x0 poke=0x4A200004:0x110011 poke=0x4A200008:0x170000 poke=0x4A20000C:0x0 poke=0x4A200010:0x0
// PON_FIXTURE sweep: poke=0x4A200014:0x110011 poke=0x4A200018:0x60004 poke=0x4A20001C:0x1 poke=0x4A200020:0x0 poke=0x4A200024:0x110011 poke=0x4A200028:0xB0009 poke=0x4A20002C:0x11
// PON_FIXTURE sweep: poke=0x4A200030:0xF000F poke=0x4A200034:0x100010 poke=0x4A200038:0xD000C poke=0x4A20003C:0x4A2E0000 poke=0x4A200040:0x50004 poke=0x4A200044:0x90006 poke=0x4A200048:0x80005
// PON_FIXTURE sweep: poke=0x4A20004C:0x4A040000 poke=0x4A200050:0x70005 poke=0x4A200054:0xC0008 poke=0x4A200058:0x100007 poke=0x4A20005C:0x4A040020 poke=0x4A200060:0x40009 poke=0x4A200064:0x8000B
// PON_FIXTURE sweep: poke=0x4A200068:0x160011 poke=0x4A20006C:0x4A0400C0 poke=0x4A200070:0xB000C poke=0x4A200074:0xE000E poke=0x4A200078:0x15000E poke=0x4A20007C:0x4A040060 poke=0x4A200080:0x10001
// PON_FIXTURE sweep: poke=0x4A200084:0x20003 poke=0x4A200088:0x20001 poke=0x4A20008C:0x4A040080 poke=0x4A200090:0x60007 poke=0x4A200094:0xA000A poke=0x4A200098:0xF000A poke=0x4A20009C:0x4A0400A0
// PON_FIXTURE sweep: poke=0x4A2000A0:0x30002 poke=0x4A2000A4:0xD000D poke=0x4A2000A8:0x140003 poke=0x4A2000AC:0x4A040040 poke=0x4A2000B0:0x0 poke=0x4A2000B4:0x110011 poke=0x4A2000B8:0x130012
// PON_FIXTURE sweep: poke=0x4A2000BC:0x21 poke=0x4A210000:0x0 poke=0x4A210004:0x80666 poke=0x4A210008:0x81333 poke=0x4A21000C:0xA3332 poke=0x4A210010:0x14000 poke=0x4A210014:0x44000
// PON_FIXTURE sweep: poke=0x4A210018:0x14001 poke=0x4A21001C:0x54CCA poke=0x4A210020:0x46665 poke=0x4A210024:0x28000 poke=0x4A210028:0x98000 poke=0x4A21002C:0x28001 poke=0x4A210030:0x38CCA
// PON_FIXTURE sweep: poke=0x4A210034:0x39331 poke=0x4A210038:0x79996 poke=0x4A21003C:0x99999 poke=0x4A210040:0x5A665 poke=0x4A210044:0x6B996 poke=0x4A210048:0xBC000 poke=0x4A21004C:0xBC001
// PON_FIXTURE sweep: poke=0x4A210050:0xAD997 poke=0x4A210054:0x7E663 poke=0x4A210058:0x6F997 poke=0x4A21005C:0xFFFD poke=0x4A211000:0x0 poke=0x4A211004:0x80750 poke=0x4A211008:0xA2490
// PON_FIXTURE sweep: poke=0x4A21100C:0x82493 poke=0x4A211010:0x42BE2 poke=0x4A211014:0x53A82 poke=0x4A211018:0x441D5 poke=0x4A21101C:0x95072 poke=0x4A211020:0x56665 poke=0x4A211024:0x66DB4
// PON_FIXTURE sweep: poke=0x4A211028:0x97507 poke=0x4A21102C:0x683A7 poke=0x4A211030:0x79246 poke=0x4A211034:0xAB6D9 poke=0x4A211038:0x7DB6B poke=0x4A21103C:0x3F15A poke=0x4A211040:0x3F8AD
// PON_FIXTURE sweep: poke=0x4A211044:0xFFFD poke=0x4A212000:0x0 poke=0x4A212004:0x80666 poke=0x4A212008:0x82001 poke=0x4A21200C:0xA3FFE poke=0x4A212010:0x64CCA poke=0x4A212014:0x45998
// PON_FIXTURE sweep: poke=0x4A212018:0x96CCA poke=0x4A21201C:0x57996 poke=0x4A212020:0x67FFF poke=0x4A212024:0x48CCB poke=0x4A212028:0x99331 poke=0x4A21202C:0x79FFC poke=0x4A212030:0x5A665
// PON_FIXTURE sweep: poke=0x4A212034:0xABFFF poke=0x4A212038:0x7CCCB poke=0x4A21203C:0x3F32E poke=0x4A212040:0x3F997 poke=0x4A212044:0xFFFD poke=0x4A220000:0x40000001 poke=0x4A220004:0x4A230000
// PON_FIXTURE sweep: poke=0x4A220008:{2|1} poke=0x4A22000C:0x2 poke=0x4A230000:0x4000A poke=0x4A220010:0x80000002 poke=0x4A220014:0x4A230100 poke=0x4A220018:{3|2} poke=0x4A22001C:0x6
// PON_FIXTURE sweep: poke=0x4A230100:0x90005 poke=0x4A230104:0xA poke=0x4A220020:0xC000000B poke=0x4A220024:0x4A230200 poke=0x4A220028:{3|2} poke=0x4A22002C:0x3 poke=0x4A230200:0x7000A
// PON_FIXTURE sweep: poke=0x4A230204:0x6 poke=0x4A2E0000:0x3
// "box": an AABB at 0x40100100 (some corners outside the world, a few boxes
// inverted).
// PON_FIXTURE box: poke=0x40100100:{0xC3160000|0xC2BE0000|0xC2680000|0xC1C80000|0x40A00000} poke=0x40100104:{0xC2700000|0x40A00000|0x42340000|0x42B40000} poke=0x40100108:{0xC37A0000|0xC2700000|0xC0A00000|0x42480000} poke=0x4010010C:0
// PON_FIXTURE box: poke=0x40100110:{0xC2960000|0xC2340000|0xC1000000|0x41A00000|0x42500000|0x43020000} poke=0x40100114:{0x41F00000|0x428C0000|0x43160000|0x43C80000} poke=0x40100118:{0xC1F00000|0x41A00000|0x42BE0000|0x43960000} poke=0x4010011C:0
// "box2": a second AABB at 0x40100120.
// PON_FIXTURE box2: poke=0x40100120:{0xC2F00000|0xC2B00000|0xC2500000|0xC20C0000|0xC0000000|0x41F00000} poke=0x40100124:{0xC28C0000|0x41700000|0x425C0000|0x430C0000} poke=0x40100128:{0xC3520000|0xC2F00000|0xC2200000|0x00000000|0x42700000} poke=0x4010012C:0
// PON_FIXTURE box2: poke=0x40100130:{0xC2780000|0xC2300000|0xC1200000|0x41700000|0x42400000|0x42960000|0x42DC0000} poke=0x40100134:{0x41C80000|0x42B40000|0x43200000|0x43A00000} poke=0x40100138:{0xC2480000|0x41200000|0x42340000|0x43020000|0x435C0000} poke=0x4010013C:0
// "pairs": pair arrays at 0x40200100 and 0x40300100 (full or with room).
// PON_FIXTURE pairs: poke=0x40200100:0x4B000000 poke=0x40200104:{0|3} poke=0x40200108:{3|0x10|0x80000010}
// PON_FIXTURE pairs: poke=0x40300100:0x4B100000 poke=0x40300104:{0|2} poke=0x40300108:{2|0x10}

// The end point arrays' constructor (thiscall; the eh vector iterator's argument).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00208AC0) hkArray<hkBpEndPoint>* __thiscall hkArray_construct_00208AC0(hkArray<hkBpEndPoint>* a) {
    a->m_data = 0;
    a->m_size = 0;
    a->m_capacityAndFlags = (s32)0x80000000;
    return a;
}

// Builds the empty sweep: the quantisation epsilon (bisection over 23 steps
// in x87 precision for where 1 + x quantises to 12), offsets and scale from
// the extents, node 0 with the start and end sentinels on all three axes, and
// 2^ld2NumMarkers - 1 markers spread over the x axis.
// hkArrayUtil::reserve is stubbed (the arrays keep no capacity), so every
// node is added through the real reserveMore (its allocations stubbed); the
// axes stay at the NULL storage the iterator gave them (written alike).
// PON_TEST: conv=thiscall args=0x40000100,0x40200100,{0|1|2|3} ret=ptr use=mem use=extents
// PON_TEST: execute=0x001F93BA shallow=0x00184D90
// PON_TEST: stub=0x00182EE0:0x4C000000/0x4C100000/0x4C200000/0x4C300000/0x4C400000
// PON_TEST: stub=0x00182E00:{0x4C600000|0}
PON_FUNC(0x00208FA0) hk3AxisSweep::hk3AxisSweep(const hkVector4& worldMin, const hkVector4& worldMax,
                                                 int ld2NumMarkers) {
    m_nodes.m_data = 0;
    m_nodes.m_size = 0;
    m_nodes.m_capacityAndFlags = (s32)0x80000000;
    eh_vector_constructor_iterator_001F93BA(m_axisStorage, sizeof(hkArray<hkBpEndPoint>), 3,
                                            (void*)&hkArray_construct_00208AC0, (void*)&hkArray_destruct_001A7750);
    hk3AxisSweep_reserve(m_nodes, 0x100);

    // The epsilon: bisect for the largest x with 1 + x quantising below 12
    // under the identity quantisation.
    hkQuadReal zero = hkQuadSplat(0.0f);
    hkQuadReal one = hkQuadSplat(1.0f);
    m_offsetLow.m_quad = zero;
    m_offsetHigh.m_quad = zero;
    m_scale.m_quad = one;
    f32 lo = 10.0f;
    f32 hi = 11.0f;
    for (int i = 23; i != 0; i--) {
        x87 mid = ((x87)hi + (x87)lo) * (x87)0.5f;
        f32 probe = (f32)((x87)1.0f + mid);
        if (hk3AxisSweep_quantize(hkQuadSplat(probe), zero, one) < 12)
            lo = (f32)mid;
        else
            hi = (f32)mid;
    }
    m_intersectEpsilon = (f32)(((x87)hi + (x87)lo) * (x87)0.5f - (x87)11.0f);

    // Offsets and scale: [min, max] maps to [0, 65532].
    hkQuadReal span = worldMax.m_quad - worldMin.m_quad;
    hkQuadReal inv = {(f32)((x87)1.0f / (x87)span[0]), (f32)((x87)1.0f / (x87)span[1]),
                      (f32)((x87)1.0f / (x87)span[2]), 0.0f};
    m_scale.m_quad = hkQuadSplat(65532.0f);
    m_scale.m_quad = m_scale.m_quad * inv;
    hkQuadReal negMin = hkQuadNeg(worldMin.m_quad);
    m_offsetLow.m_quad = negMin;
    m_offsetHigh.m_quad = negMin + hkQuadSplat(__builtin_bit_cast(f32, 0x37800200u)) * span;
    ((u32*)&m_scale)[3] = 0;
    ((u32*)&m_offsetLow)[3] = 0;
    ((u32*)&m_offsetHigh)[3] = 0;

    // Node 0 and the start sentinels.
    hkBpNode* node0 = hk3AxisSweep_expandOne(m_nodes);
    node0->min_z = 0;
    node0->min_y = 0;
    node0->min_x = 0;
    hkArray<hkBpEndPoint>* axis = axes();
    hk3AxisSweep_reserve(axis[0], 0x202);
    hk3AxisSweep_reserve(axis[1], 0x202);
    hk3AxisSweep_reserve(axis[2], 0x202);
    hkBpEndPoint start;
    start.m_value = 0;
    start.m_nodeIndex = 0;
    hk3AxisSweep_pushBack(axis[0], start);
    hk3AxisSweep_pushBack(axis[1], start);
    hk3AxisSweep_pushBack(axis[2], start);

    // The markers: fixed nodes spanning the y and z axes at evenly spaced x.
    m_ld2NumMarkers = ld2NumMarkers;
    m_numMarkers = (1 << ld2NumMarkers) - 1;
    m_markers = 0;
    if (m_numMarkers != 0)
        m_markers = (hkBpMarker*)g_hkMemory_0037B1A0->allocate(m_numMarkers * sizeof(hkBpMarker), 0x1C);
    for (int i = 0; i < m_numMarkers; i++) {
        // MSVC tests the placement address (clang omits that test for the
        // reserved placement new).
        hkBpMarker* marker = &m_markers[i];
        __asm__("" : "+r"(marker));
        if (marker != 0)
            new (marker) hkBpMarker;
        u16 nodeIndex = (u16)m_nodes.m_size;
        u16 value = (u16)((i + 1) << (16 - m_ld2NumMarkers));
        marker->m_nodeIndex = nodeIndex;
        marker->m_value = value;
        hkBpEndPoint e;
        e.m_value = value;
        e.m_nodeIndex = nodeIndex;
        hkBpNode* node = hk3AxisSweep_expandOne(m_nodes);
        node->min_x = (u16)axis[0].m_size;
        hk3AxisSweep_pushBack(axis[0], e);
        e.m_value |= 1;
        node->max_x = (u16)axis[0].m_size;
        hk3AxisSweep_pushBack(axis[0], e);
        node->m_handle = (u32)(i * sizeof(hkBpMarker)) | 1;
        node->min_z = 0;
        node->min_y = 0;
        node->max_z = 1;
        node->max_y = 1;
    }

    // The end sentinels.
    node0->max_x = (u16)axis[0].m_size;
    node0->max_y = (u16)axis[1].m_size;
    node0->max_z = (u16)axis[2].m_size;
    hkBpEndPoint end;
    end.m_value = 0xFFFD;
    end.m_nodeIndex = 0;
    hk3AxisSweep_pushBack(axis[0], end);
    hk3AxisSweep_pushBack(axis[1], end);
    hk3AxisSweep_pushBack(axis[2], end);
}

// The world's broad phase factory (cdecl).
// PON_TEST: args=0x40000100,0x40200100,{0|1|2|5|0x40|-1} ret=ptr use=mem stub=0x00182EE0:0x4C100000
PON_FUNC(0x0020C200) hk3AxisSweep* hk3AxisSweep::create(const hkVector4& worldMin, const hkVector4& worldMax,
                                                         int numMarkers) {
    if (numMarkers == 0)
        numMarkers = 1;
    int ld2NumMarkers = -1;
    while (numMarkers > 0) {
        numMarkers >>= 1;
        ld2NumMarkers++;
    }
    return new hk3AxisSweep(worldMin, worldMax, ld2NumMarkers);
}

// Frees the markers' arrays and the marker block, the three axes (eh vector
// iterator) and the nodes.
// "markers": up to three markers at 0x4D000000 with owned or foreign arrays.
// PON_TEST: conv=thiscall ret=void use=mem poke=0x4F000170:{0|1|3} poke=0x4F000178:{0x4D000000|0}
// PON_TEST: poke=0x4D000004:0x4C000000 poke=0x4D00000C:{4|0x80000004} poke=0x4D000014:0x4C000100
// PON_TEST: poke=0x4D00001C:{0|2} poke=0x4D000024:0x4C000200 poke=0x4D00002C:{0x80000000|8}
// PON_TEST: poke=0x4F000140:0x4C100000 poke=0x4F000148:{0x100|0x80000100}
PON_FUNC(0x0020C280) hk3AxisSweep::~hk3AxisSweep() {
    for (int i = 0; i < m_numMarkers; i++)
        hk3AxisSweep_freeArray(m_markers[i].m_overlappingObjects);
    g_hkMemory_0037B1A0->deallocate(m_markers);
    eh_vector_destructor_iterator_001F92F8(m_axisStorage, sizeof(hkArray<hkBpEndPoint>), 3,
                                           (void*)&hkArray_destruct_001A7750);
    hk3AxisSweep_freeArray(m_nodes);
}

// ---- small helpers ----------------------------------------------------------------------------
// The class's operator delete, out of line (memory class 0x1C, the size from
// +4); nothing references it.
// PON_TEST: args=0x40000100 ret=void use=mem poke=0x40000104:{0x80|0x10080|0}
PON_FUNC(0x00206F90) void hk3AxisSweep_operatorDelete_00206F90(void* p) {
    g_hkMemory_0037B1A0->deallocateChunk(p, ((hkReferencedObject*)p)->m_memSizeAndFlags, 0x1C);
}

// After two end points were inserted on every axis: every end point index at
// or above the new minimum moves up one, at or above the new maximum (as it
// was before the insertion) one more. Signed 16-bit compares (MMX in the
// original).
// PON_TEST: conv=thiscall args={0x4A000000|0x4A100000|0x40600100},{0|1|7|11},{0x4A000040|0x4A0000A0|0x4A100090|0x40500100}
// PON_TEST: ret=void use=sweep
PON_FUNC(0x00206FB0) void hk3AxisSweep::updateNodesAfterInsert(hkBpNode* nodes, int numNodes, const hkBpNode* node) {
    s16 minY = (s16)(node->min_y - 1);
    s16 minZ = (s16)(node->min_z - 1);
    s16 maxY = (s16)(node->max_y - 2);
    s16 maxZ = (s16)(node->max_z - 2);
    s16 minX = (s16)(node->min_x - 1);
    s16 maxX = (s16)(node->max_x - 2);
    for (hkBpNode* n = nodes; n < nodes + numNodes; n++) {
        n->min_y += ((s16)n->min_y > minY) + ((s16)n->min_y > maxY);
        n->min_z += ((s16)n->min_z > minZ) + ((s16)n->min_z > maxZ);
        n->max_y += ((s16)n->max_y > minY) + ((s16)n->max_y > maxY);
        n->max_z += ((s16)n->max_z > minZ) + ((s16)n->max_z > maxZ);
        n->min_x += ((s16)n->min_x > minX) + ((s16)n->min_x > maxX);
        n->max_x += ((s16)n->max_x > minX) + ((s16)n->max_x > maxX);
    }
}

// After an object's end points were removed: indices above its minimum move
// down one, above its maximum one more.
// PON_TEST: conv=thiscall args={0x4A000000|0x4A100000|0x40600100},{0|1|7|11},{0x4A000040|0x4A0000A0|0x4A100090|0x40500100}
// PON_TEST: ret=void use=sweep
PON_FUNC(0x002070B0) void hk3AxisSweep::updateNodesAfterRemove(hkBpNode* nodes, int numNodes, const hkBpNode* node) {
    s16 minY = (s16)node->min_y;
    s16 minZ = (s16)node->min_z;
    s16 maxY = (s16)node->max_y;
    s16 maxZ = (s16)node->max_z;
    s16 minX = (s16)node->min_x;
    s16 maxX = (s16)node->max_x;
    for (hkBpNode* n = nodes; n < nodes + numNodes; n++) {
        n->min_y -= ((s16)n->min_y > minY) + ((s16)n->min_y > maxY);
        n->min_z -= ((s16)n->min_z > minZ) + ((s16)n->min_z > maxZ);
        n->max_y -= ((s16)n->max_y > minY) + ((s16)n->max_y > maxY);
        n->max_z -= ((s16)n->max_z > minZ) + ((s16)n->max_z > maxZ);
        n->min_x -= ((s16)n->min_x > minX) + ((s16)n->min_x > maxX);
        n->max_x -= ((s16)n->max_x > minX) + ((s16)n->max_x > maxX);
    }
}

// The first end point at or after `begin` whose value is not below `value`:
// a binary search while more than 16 end points remain, then a linear scan
// (thiscall on the axis, which it does not use).
// PON_TEST: conv=thiscall args={0x4A110000|0x4A110004|0x4A110020},{0x4A110054|0x4A110058|0x4A110030|0x4A110010},{0|1|9000|16384|16385|32000|50000|65533}
// PON_TEST: ret=ptr use=sweep
PON_FUNC(0x002071B0) hkBpEndPoint* __thiscall hkBpAxis_lowerBound_002071B0(const hkArray<hkBpEndPoint>* axis, hkBpEndPoint* begin,
                                                                       hkBpEndPoint* end, u16 value) {
    int bytes = (int)((u8*)end - (u8*)begin);
    while ((bytes & ~3) > 0x40) {
        hkBpEndPoint* mid = (hkBpEndPoint*)((u8*)begin + (bytes >> 3) * 4);
        if (mid->m_value < value)
            begin = mid;
        else
            end = mid;
        bytes = (int)((u8*)end - (u8*)begin);
    }
    while (begin->m_value < value)
        begin++;
    return begin;
}

// Removes an object's two end points (minIndex < maxIndex) from an axis.
// PON_TEST: conv=thiscall this={0x4F00014C|0x4F100158|0x4F200164} args={1|2|5|9},{3|6|12|15} ret=void use=sweep
PON_FUNC(0x00207290) void __thiscall hkBpAxis_remove_00207290(hkArray<hkBpEndPoint>* axis, int minIndex, int maxIndex) {
    hkBpEndPoint* p = &axis->m_data[minIndex];
    hkBpEndPoint* end = &axis->m_data[maxIndex - 1];
    for (; p < end; p++)
        p[0] = p[1];
    axis->m_size -= 2;
    end = &axis->m_data[axis->m_size];
    for (; p < end; p++)
        p[0] = p[2];
}

// Slot 13: the size of an AABB cache that can hold every object (three array
// headers, six end points per node except the markers: the sentinels' and
// the objects').
// PON_TEST: conv=thiscall ret=int poke=0x4F000144:{1|5|0x100} poke=0x4F000170:{0|1|3}
PON_FUNC(0x002072F0) int hk3AxisSweep::getAabbCacheSize() const {
    return (m_nodes.m_size - m_numMarkers) * 24 + 0x24;
}

// A node's AABB from its end point values: value / scale (x87; z with the
// reciprocal rounded to float first), minus the offset, for both corners.
// PON_TEST: conv=thiscall this={0x4F000100|0x4F100100|0x4F200100} args={0x4A000040|0x4A000090|0x4A100050|0x4A2000A0|0x4A000000},0x40200100
// PON_TEST: ret=void use=sweep poke=0x4F000130:{0x43A3D47B|0x3F9D70A4|0x3BE56042|0x4640E6B7}
// PON_TEST: poke=0x4F000134:{0x433B3BFA|0x3F9D70A4|0x4640E6B7} poke=0x4F000138:{0x4323D47B|0x3BE56042|0x3F9D70A4}
// PON_TEST: poke=0x4F000110:{0x42C80000|0xC2C80001|0x3DCCCCCD} poke=0x4F00011C:{0|0x3F800000}
PON_FUNC(0x00207310) void hk3AxisSweep::getAabbFromNode(const hkBpNode* node, hkAabb& aabb) const {
    const hkArray<hkBpEndPoint>* axis = axes();
    x87 invX = (x87)1.0f / (x87)m_scale.m_quad[0];
    x87 invY = (x87)1.0f / (x87)m_scale.m_quad[1];
    f32 invZ = (f32)((x87)1.0f / (x87)m_scale.m_quad[2]);
    hkQuadReal mn = {(f32)((x87)(s32)axis[0].m_data[node->min_x].m_value * invX),
                     (f32)((x87)(s32)axis[1].m_data[node->min_y].m_value * invY),
                     (f32)((x87)(s32)axis[2].m_data[node->min_z].m_value * (x87)invZ), 0.0f};
    hkQuadReal mx = {(f32)((x87)(s32)axis[0].m_data[node->max_x].m_value * invX),
                     (f32)((x87)(s32)axis[1].m_data[node->max_y].m_value * invY),
                     (f32)((x87)(s32)axis[2].m_data[node->max_z].m_value * (x87)invZ), 0.0f};
    aabb.m_min.m_quad = mn - m_offsetLow.m_quad;
    aabb.m_max.m_quad = mx - m_offsetLow.m_quad;
}

// Slot 11: shifts the broad phase's world (the objects by -shift, slot 10),
// then the offsets by the shift slot 10 achieved; returns that shift negated.
// PON_TEST: conv=thiscall this={0x4F000100|0x4F100100} args=0x40100100,0x40400100,0x40200100 ret=void use=sweep use=box
// PON_TEST: out=0x00208930:1@0:float out=0x00208930:1@4:float out=0x00208930:1@8:float out=0x00208930:1@12:float
// PON_TEST: poke=0x4F000130:{0x43A3D47B|0x3F9D70A4|0x3BE56042} poke=0x4F000138:{0x4323D47B|0x4640E6B7}
PON_FUNC(0x00207410) void hk3AxisSweep::shiftBroadPhase(const hkVector4& shift, hkVector4& effectiveShift,
                                                        hkArray<hkBpHandle*>& objectsEnteringBorder) {
    hkVector4 negShift;
    negShift.m_quad = hkQuadNeg(shift.m_quad);
    hkVector4 effective;
    shiftAllObjects(negShift, effective, objectsEnteringBorder);
    m_offsetLow.m_quad = m_offsetLow.m_quad + effective.m_quad;
    hkQuadReal inv = {(f32)((x87)1.0f / (x87)m_scale.m_quad[0]), (f32)((x87)1.0f / (x87)m_scale.m_quad[1]),
                      (f32)((x87)1.0f / (x87)m_scale.m_quad[2]), 0.0f};
    m_offsetHigh.m_quad = m_offsetLow.m_quad + inv;
    effectiveShift.m_quad = hkQuadNeg(effective.m_quad);
}

// Inserts an object's two end points into an axis, the maximum first (the
// end points above it move up two), then the minimum (those between move up
// one); writes their indices. `nodes` is not used.
// PON_TEST: conv=thiscall this={0x4F00014C|0x4F100158|0x4F200164|0x4F000158} ret=void use=sweep
// PON_TEST: args=0x4A000000,{7|11},{0|16384|16386|30000|65532},{1|16385|30001|65533},0x40400100,0x40400104
PON_FUNC(0x00208270) void __thiscall hkBpAxis_insert_00208270(hkArray<hkBpEndPoint>* axis, const hkBpNode* nodes,
                                                              int nodeIndex, int minValue, int maxValue,
                                                              u16* minIndexOut, u16* maxIndexOut) {
    int n = axis->m_size + 2;
    hk3AxisSweep_reserve(*axis, n);
    hkBpEndPoint* p = &axis->m_data[n - 3];
    axis->m_size = n;
    u16 maxV = (u16)maxValue;
    while (maxV <= p->m_value) {
        p[2] = p[0];
        p--;
    }
    p[2].m_value = maxV;
    p[2].m_nodeIndex = (u16)nodeIndex;
    *maxIndexOut = (u16)(p - axis->m_data + 2);
    u16 minV = (u16)minValue;
    while (minV < p->m_value) {
        p[1] = p[0];
        p--;
    }
    p[1].m_nodeIndex = (u16)nodeIndex;
    p[1].m_value = minV;
    *minIndexOut = (u16)(p - axis->m_data + 1);
}

// Slot 7: the AABBs of all nodes (markers and the sentinel node included).
// PON_TEST: conv=thiscall this={0x4F000100|0x4F100100|0x4F200100} args=0x40200100 ret=void use=sweep
// PON_TEST: poke=0x40200100:0x4B000000 poke=0x40200104:{0|5} poke=0x40200108:{0|11|0x80000020} execute=0x00207310
PON_FUNC(0x00208310) void hk3AxisSweep::getAllAabbs(hkArray<hkAabb>& aabbs) const {
    if ((aabbs.m_capacityAndFlags & 0x7FFFFFFF) < m_nodes.m_size)
        hkArrayUtil::reserve(&aabbs, m_nodes.m_size, sizeof(hkAabb));
    aabbs.m_size = m_nodes.m_size;
    for (int i = 0; i < m_nodes.m_size; i++)
        getAabbFromNode(&m_nodes.m_data[i], aabbs.m_data[i]);
}

// Slot 8: one object's AABB.
// PON_TEST: conv=thiscall this={0x4F000100|0x4F100100} args={0x4A040000|0x4A0400C0|0x4A040040},0x40400100 ret=void use=sweep
PON_FUNC(0x00208380) void hk3AxisSweep::getAabb(const hkBpHandle* object, hkAabb& aabb) const {
    getAabbFromNode(&m_nodes.m_data[object->m_nodeIndex], aabb);
}

// ---- sorts ---------------------------------------------------------------------------------
// The comparison object the quicksorts get by value (empty: one byte, its
// other bytes stale; config/callee_types.d compares the low byte).
struct hkBpSortLess {
    u8 m_unused;
};
static inline u16 hk3AxisSweep_sortKey(const hkBpEndPoint& e) {
    return e.m_value;
}
static inline u16 hk3AxisSweep_sortKey(const u16& v) {
    return v;
}
// Quicksort (Havok's hkAlgorithm::quickSortRecursive): pivot the middle
// element, the second recursion as a loop; unsigned 16-bit keys.
template <typename T, void (*Self)(T*, int, int, hkBpSortLess)>
static inline void hk3AxisSweep_quickSort(T* data, int lo, int hi, hkBpSortLess less) {
    for (;;) {
        int i = lo;
        int j = hi;
        T pivot = data[(lo + hi) >> 1];
        do {
            while (hk3AxisSweep_sortKey(data[i]) < hk3AxisSweep_sortKey(pivot))
                i++;
            while (hk3AxisSweep_sortKey(pivot) < hk3AxisSweep_sortKey(data[j]))
                j--;
            if (i <= j) {
                if (i != j) {
                    T t = data[i];
                    data[i] = data[j];
                    data[j] = t;
                }
                i++;
                j--;
            }
        } while (i <= j);
        if (lo < j)
            Self(data, lo, j, less);
        if (i >= hi)
            return;
        lo = i;
    }
}
void hkBpEndPoint_quickSort_00207210(hkBpEndPoint* data, int lo, int hi, hkBpSortLess less);
void hkBpU16_quickSort_002074B0(u16* data, int lo, int hi, hkBpSortLess less);
void hkBpEndPoint_quickSort_00207540(hkBpEndPoint* data, int lo, int hi, hkBpSortLess less);
void hkBpEndPoint_quickSort_002075C0(hkBpEndPoint* data, int lo, int hi, hkBpSortLess less);

// "sortdata": end points / u16 values at 0x40000100 (keys repeat, some above 0x7FFF).
// PON_FIXTURE sortdata: poke=0x40000100:{0x00050010|0x00018000} poke=0x40000104:{0x00020003|0x0007FFFF}
// PON_FIXTURE sortdata: poke=0x40000108:{0x00030010|0x00040000} poke=0x4000010C:{0x0009FFFF|0x00010003}
// PON_FIXTURE sortdata: poke=0x40000110:{0x00060002|0x00020010} poke=0x40000114:{0x00088000|0x00030001}
// PON_FIXTURE sortdata: poke=0x40000118:{0x00010007|0x00050003} poke=0x4000011C:{0x00040010|0x00060000}

// PON_TEST: args=0x40000100,{0|0|2|1},{7|7|5|1|3},int ret=void use=sortdata
PON_FUNC(0x00207210) void hkBpEndPoint_quickSort_00207210(hkBpEndPoint* data, int lo, int hi, hkBpSortLess less) {
    hk3AxisSweep_quickSort<hkBpEndPoint, hkBpEndPoint_quickSort_00207210>(data, lo, hi, less);
}
// PON_TEST: args=0x40000100,{0|0|2|1},{15|15|9|1|6},int ret=void use=sortdata
PON_FUNC(0x002074B0) void hkBpU16_quickSort_002074B0(u16* data, int lo, int hi, hkBpSortLess less) {
    hk3AxisSweep_quickSort<u16, hkBpU16_quickSort_002074B0>(data, lo, hi, less);
}
// PON_TEST: args=0x40000100,{0|0|2|1},{7|7|5|1|3},int ret=void use=sortdata
PON_FUNC(0x00207540) void hkBpEndPoint_quickSort_00207540(hkBpEndPoint* data, int lo, int hi, hkBpSortLess less) {
    hk3AxisSweep_quickSort<hkBpEndPoint, hkBpEndPoint_quickSort_00207540>(data, lo, hi, less);
}
// PON_TEST: args=0x40000100,{0|0|2|1},{7|7|5|1|3},int ret=void use=sortdata
PON_FUNC(0x002075C0) void hkBpEndPoint_quickSort_002075C0(hkBpEndPoint* data, int lo, int hi, hkBpSortLess less) {
    hk3AxisSweep_quickSort<hkBpEndPoint, hkBpEndPoint_quickSort_002075C0>(data, lo, hi, less);
}

// The node field of an end point, by axis and minimum / maximum (.data).
PON_DATA(0x002EA40C) s32 g_hkBpNodeFieldOffsets[3][2] = {{8, 0xA}, {0, 4}, {2, 6}};
static inline void hk3AxisSweep_setNodeField(hkBpNode* nodes, const hkBpEndPoint* e, int axisIndex, int index) {
    *(u16*)((u8*)nodes + e->m_nodeIndex * 16 + g_hkBpNodeFieldOffsets[axisIndex][e->m_value & 1]) = (u16)index;
}

// ---- the local arrays -------------------------------------------------------------------
// PON_FIXTURE stackv: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C poke=0x4E000008:0x4D000000
// PON_FIXTURE stackv: poke=0x4E00000C:{0|0x10|0x40|0x400} poke=0x4E000014:{0|0x4D000000|0xFFFFFFFF}
// PON_FIXTURE local: poke=0x4F00010C:{0x4D000000|0x4D000100} poke=0x4F000110:{0|1|3|8} poke=0x4F000108:{0x80000008|8|0}

// PON_TEST: conv=thiscall args={0|1|3|8|0x20} ret=ptr use=stackv
template <> PON_FUNC(0x00208C10) hkLocalArray<hkBpBitWord>::hkLocalArray(int n) {
    hkLocalArray_construct(this, n, (n * 4 + 15) & ~15);
}
// PON_TEST: conv=thiscall ret=void use=stackv use=local
template <> PON_FUNC(0x00208CA0) hkLocalArray<hkBpBitWord>::~hkLocalArray() {
    hkLocalArray_destruct(this, (m_initialCapacity * 4 + 15) & ~15);
}

// End points (slots 2 and 4's lists, the active list of 0x0020A200; castRay
// keeps its fractions in one too: same code, folded).
// PON_TEST: conv=thiscall args={0|1|3|8|0x20} ret=ptr use=stackv
template <> PON_FUNC(0x00208AE0) hkLocalArray<hkBpEndPoint>::hkLocalArray(int n) {
    hkLocalArray_construct(this, n, (n * 4 + 15) & ~15);
}
// PON_TEST: conv=thiscall ret=void use=stackv use=local
template <> PON_FUNC(0x00208B70) hkLocalArray<hkBpEndPoint>::~hkLocalArray() {
    hkLocalArray_destruct(this, (m_initialCapacity * 4 + 15) & ~15);
}
// One byte per node (the casts' containment flags).
struct hkBpCastByte {
    u8 m_bits;
};
// PON_TEST: conv=thiscall args={0|1|3|8|0x20|0x31} ret=ptr use=stackv
template <> PON_FUNC(0x00208E70) hkLocalArray<hkBpCastByte>::hkLocalArray(int n) {
    hkLocalArray_construct(this, n, (n + 15) & ~15);
}
// PON_TEST: conv=thiscall ret=void use=stackv use=local
template <> PON_FUNC(0x00208F00) hkLocalArray<hkBpCastByte>::~hkLocalArray() {
    hkLocalArray_destruct(this, (m_initialCapacity + 15) & ~15);
}

// Nodes (slot 6's copy).
// PON_TEST: conv=thiscall args={0|1|3|8|0x20} ret=ptr use=stackv
template <> PON_FUNC(0x00208D40) hkLocalArray<hkBpNode>::hkLocalArray(int n) {
    hkLocalArray_construct(this, n, (n * 16 + 15) & ~15);
}
// PON_TEST: conv=thiscall ret=void use=stackv use=local
template <> PON_FUNC(0x00208DD0) hkLocalArray<hkBpNode>::~hkLocalArray() {
    hkLocalArray_destruct(this, (m_initialCapacity * 16 + 15) & ~15);
}

// ---- adding and removing objects ------------------------------------------------------------
// Slot 1: quantises the AABB, inserts the object's end points on the three
// axes and reports the objects it overlaps: pairs for objects, its node index
// in the list of a marker it overlaps.
// PON_TEST: conv=thiscall this={0x4F000100|0x4F100100|0x4F200100} args=0x4A0F0000,0x40100100,0x40200100 ret=void seeds=96
// PON_TEST: use=mem use=stack use=sweep use=box use=pairs
// PON_TEST: shallow=0x00208270 execute=0x00206FB0 execute=0x00208C10 execute=0x00208CA0
PON_FUNC(0x00209740) void hk3AxisSweep::addObject(hkBpHandle* object, const hkAabb& aabb,
                                                  hkArray<hkBroadPhaseHandlePair>& newPairs) {
    hkQuadReal qmin = hk3AxisSweep_quantizeQuad(aabb.m_min.m_quad, m_offsetLow.m_quad, m_scale.m_quad);
    hkQuadReal qmax = hk3AxisSweep_quantizeQuad(aabb.m_max.m_quad, m_offsetHigh.m_quad, m_scale.m_quad);
    u32 minX = hk3AxisSweep_minValue(qmin, 0);
    u32 minY = hk3AxisSweep_minValue(qmin, 1);
    u32 minZ = hk3AxisSweep_minValue(qmin, 2);
    u32 maxX = hk3AxisSweep_maxValue(qmax, 0);
    u32 maxY = hk3AxisSweep_maxValue(qmax, 1);
    u32 maxZ = hk3AxisSweep_maxValue(qmax, 2);

    int nodeIndex = m_nodes.m_size;
    hkBpNode* node = hk3AxisSweep_expandOne(m_nodes);
    hkBpNode* nodes = m_nodes.m_data;
    hkArray<hkBpEndPoint>* axis = axes();
    hkBpAxis_insert_00208270(&axis[0], nodes, nodeIndex, minX, maxX, &node->min_x, &node->max_x);
    hkBpAxis_insert_00208270(&axis[1], nodes, nodeIndex, minY, maxY, &node->min_y, &node->max_y);
    hkBpAxis_insert_00208270(&axis[2], nodes, nodeIndex, minZ, maxZ, &node->min_z, &node->max_z);
    updateNodesAfterInsert(nodes, nodeIndex, node);
    node->m_handle = (u32)object;
    object->m_nodeIndex = nodeIndex;

    int numNodes = m_nodes.m_size;
    hkLocalArray<hkBpBitWord> local((numNodes >> 5) + 4);
    u32* bits = (u32*)local.m_data;
    int maxIndex = node->max_x;
    int minIndex = node->min_x;
    hk3AxisSweep_clearBits(bits, numNodes);
    hk3AxisSweep_findXOverlaps(this, bits, minX, minIndex, maxIndex);
    hk3AxisSweep_forEachOverlap(this, bits, node, [&](const hkBpNode* other) {
        u32 h = other->m_handle;
        if (!(h & 1))
            hk3AxisSweep_addPair(newPairs, (u32)object, h);
        else
            *hk3AxisSweep_expandOne(hk3AxisSweep_marker(m_markers, h)->m_overlappingObjects) = (u16)nodeIndex;
    });
}

// Slot 3: reports the object's overlaps (pairs out; its index leaves the
// markers' lists), removes its end points and moves the last node into its
// place (renumbering that node's end points, handle or marker and its
// entries in the markers' lists).
// PON_TEST: conv=thiscall this={0x4F000100|0x4F100100|0x4F200100} ret=void seeds=128
// PON_TEST: args={0x4A040000|0x4A040020|0x4A040040|0x4A040060|0x4A040080|0x4A0400A0|0x4A0400C0},0x40200100
// PON_TEST: use=mem use=stack use=sweep use=pairs
// PON_TEST: execute=0x00208C10 execute=0x00208CA0 execute=0x00207290 execute=0x002070B0
PON_FUNC(0x00209C40) void hk3AxisSweep::removeObject(hkBpHandle* object, hkArray<hkBroadPhaseHandlePair>& delPairs) {
    int numNodes = m_nodes.m_size;
    u32 nodeIndex = object->m_nodeIndex;
    hkBpNode* node = &m_nodes.m_data[nodeIndex];
    {
        hkLocalArray<hkBpBitWord> local((numNodes >> 5) + 4);
        u32* bits = (u32*)local.m_data;
        int maxIndex = node->max_x;
        int minIndex = node->min_x;
        int minValue = axes()[0].m_data[minIndex].m_value;
        hk3AxisSweep_clearBits(bits, numNodes);
        hk3AxisSweep_findXOverlaps(this, bits, minValue, minIndex, maxIndex);
        hk3AxisSweep_forEachOverlap(this, bits, node, [&](const hkBpNode* other) {
            u32 h = other->m_handle;
            if (!(h & 1))
                hk3AxisSweep_addPair(delPairs, (u32)object, h);
            else
                hk3AxisSweep_removeValue(hk3AxisSweep_marker(m_markers, h)->m_overlappingObjects, (u16)nodeIndex);
        });
    }
    hkBpNode* nodes = m_nodes.m_data;
    hkArray<hkBpEndPoint>* axis = axes();
    hkBpAxis_remove_00207290(&axis[0], node->min_x, node->max_x);
    hkBpAxis_remove_00207290(&axis[1], node->min_y, node->max_y);
    hkBpAxis_remove_00207290(&axis[2], node->min_z, node->max_z);
    updateNodesAfterRemove(nodes, numNodes, node);

    int last = numNodes - 1;
    if (nodeIndex < (u32)last) {
        *node = m_nodes.m_data[last];
        axis[0].m_data[node->min_x].m_nodeIndex = (u16)nodeIndex;
        axis[0].m_data[node->max_x].m_nodeIndex = (u16)nodeIndex;
        if (!(node->m_handle & 1)) {
            axis[1].m_data[node->min_y].m_nodeIndex = (u16)nodeIndex;
            axis[1].m_data[node->max_y].m_nodeIndex = (u16)nodeIndex;
            axis[2].m_data[node->min_z].m_nodeIndex = (u16)nodeIndex;
            axis[2].m_data[node->max_z].m_nodeIndex = (u16)nodeIndex;
            ((hkBpHandle*)node->m_handle)->m_nodeIndex = nodeIndex;
        } else {
            hk3AxisSweep_marker(m_markers, node->m_handle)->m_nodeIndex = (u16)nodeIndex;
        }
        // The moved object's entries in the lists of the markers it overlaps.
        if (m_numMarkers != 0 && !(node->m_handle & 1)) {
            u16 minIdx = node->min_x;
            hkBpEndPoint* x = axis[0].m_data;
            u32 shift = (u16)(16 - (u16)m_ld2NumMarkers);
            int first = x[minIdx].m_value >> shift;
            if (first > 0) {
                u16 m = m_markers[first - 1].m_nodeIndex;
                if (m_nodes.m_data[m].max_x > minIdx)
                    first--;
            }
            int lastMarker = (x[node->max_x].m_value >> shift) - 1;
            for (int i = first; i <= lastMarker; i++) {
                hkArray<u16>& list = m_markers[i].m_overlappingObjects;
                list.m_data[hk3AxisSweep_indexOf(list, (u16)last)] = (u16)nodeIndex;
            }
        }
    }
    hk3AxisSweep_reserve(m_nodes, last);
    m_nodes.m_size = last;
}

// ---- updating AABBs ---------------------------------------------------------------------------
// Slot 5: moves every object's end points to their new values one position
// at a time (insertion sort), axis by axis: minimum down, maximum up, maximum
// down, minimum up. A minimum passing a maximum downwards or a maximum passing
// a minimum upwards starts an overlap on that axis (a new pair if the nodes
// overlap on the other two axes; on x a marker gets the object in its list);
// the opposite moves end one.
// PON_TEST: conv=thiscall this={0x4F000100|0x4F100100|0x4F200100} args=0x40000100,0x40100100,{0|1|2|2},0x40200100,0x40300100
// PON_TEST: ret=void seeds=192 use=sweep use=box use=box2 use=pairs
// PON_TEST: poke=0x40000100:{0x4A040000|0x4A040020|0x4A040040|0x4A040060|0x4A040080|0x4A0400A0|0x4A0400C0}
// PON_TEST: poke=0x40000104:{0x4A040000|0x4A040020|0x4A040040|0x4A040060|0x4A040080|0x4A0400A0|0x4A0400C0}
PON_FUNC(0x00207640) void hk3AxisSweep::updateAabbs(hkBpHandle** objects, const hkAabb* aabbs, int numObjects,
                                                    hkArray<hkBroadPhaseHandlePair>& newPairs,
                                                    hkArray<hkBroadPhaseHandlePair>& delPairs) {
    for (hkBpHandle** o = objects; o < objects + numObjects; o++, aabbs++) {
        hkQuadReal qmin = hk3AxisSweep_quantizeQuad(aabbs->m_min.m_quad, m_offsetLow.m_quad, m_scale.m_quad);
        hkQuadReal qmax = hk3AxisSweep_quantizeQuad(aabbs->m_max.m_quad, m_offsetHigh.m_quad, m_scale.m_quad);
        int minX = hk3AxisSweep_minValue(qmin, 0);
        int minY = hk3AxisSweep_minValue(qmin, 1);
        int minZ = hk3AxisSweep_minValue(qmin, 2);
        int maxX = hk3AxisSweep_maxValue(qmax, 0);
        int maxY = hk3AxisSweep_maxValue(qmax, 1);
        int maxZ = hk3AxisSweep_maxValue(qmax, 2);
        u32 nodeIndex = (*o)->m_nodeIndex;
        hkBpNode* nodes = m_nodes.m_data;
        hkBpNode* node = &nodes[nodeIndex];
        hkArray<hkBpEndPoint>* axis = axes();

        // x: the minimum down.
        {
            int idx = node->min_x;
            hkBpEndPoint* ep = &axis[0].m_data[idx];
            int prev = ep[-1].m_value;
            if (minX < prev) {
                do {
                    u16 otherIndex = ep[-1].m_nodeIndex;
                    hkBpNode* other = &nodes[otherIndex];
                    ep[0].m_value = (u16)prev;
                    ep[0].m_nodeIndex = otherIndex;
                    if (prev & 1) {
                        other->max_x = (u16)idx;
                        if (hk3AxisSweep_overlapsYZ(node, other)) {
                            u32 h = other->m_handle;
                            if (!(h & 1))
                                hk3AxisSweep_addPair(newPairs, node->m_handle, other->m_handle);
                            else
                                *hk3AxisSweep_expandOne(hk3AxisSweep_marker(m_markers, h)->m_overlappingObjects) =
                                    (u16)nodeIndex;
                        }
                    } else {
                        other->min_x = (u16)idx;
                    }
                    ep--;
                    idx--;
                    ep[0].m_nodeIndex = (u16)nodeIndex;
                    node->min_x = (u16)idx;
                    prev = ep[-1].m_value;
                } while (minX < prev);
            }
            ep[0].m_value = (u16)minX;
        }
        // x: the maximum up.
        {
            hkBpEndPoint* ep = &axis[0].m_data[node->max_x] + 1;
            int next = ep->m_value;
            if (maxX > next) {
                do {
                    node->max_x++;
                    hkBpNode* other = &nodes[ep->m_nodeIndex];
                    ep[-1] = ep[0];
                    ep[0].m_nodeIndex = (u16)nodeIndex;
                    if (next & 1) {
                        other->max_x--;
                    } else {
                        other->min_x--;
                        if (hk3AxisSweep_overlapsYZ(node, other)) {
                            u32 h = other->m_handle;
                            if (!(h & 1))
                                hk3AxisSweep_addPair(newPairs, node->m_handle, other->m_handle);
                            else
                                *hk3AxisSweep_expandOne(hk3AxisSweep_marker(m_markers, h)->m_overlappingObjects) =
                                    (u16)nodeIndex;
                        }
                    }
                    next = ep[1].m_value;
                    ep++;
                } while (maxX > next);
            }
        }
        // x: the maximum down.
        {
            hkBpEndPoint* ep = &axes()[0].m_data[node->max_x];
            int prev = ep[-1].m_value;
            if (maxX < prev) {
                do {
                    ep--;
                    node->max_x--;
                    hkBpNode* other = &nodes[ep->m_nodeIndex];
                    ep[1] = ep[0];
                    ep[0].m_nodeIndex = (u16)nodeIndex;
                    if (prev & 1) {
                        other->max_x++;
                    } else {
                        other->min_x++;
                        if (hk3AxisSweep_overlapsYZ(node, other)) {
                            u32 h = other->m_handle;
                            if (!(h & 1))
                                hk3AxisSweep_addPair(delPairs, node->m_handle, other->m_handle);
                            else
                                hk3AxisSweep_removeValue(hk3AxisSweep_marker(m_markers, h)->m_overlappingObjects,
                                                         (u16)nodeIndex);
                        }
                    }
                    prev = ep[-1].m_value;
                } while (maxX < prev);
            }
            ep[0].m_value = (u16)maxX;
        }
        // x: the minimum up.
        {
            hkBpEndPoint* ep = &axes()[0].m_data[node->min_x];
            int next = ep[1].m_value;
            if (minX > next) {
                do {
                    ep++;
                    node->min_x++;
                    hkBpNode* other = &nodes[ep->m_nodeIndex];
                    ep[-1] = ep[0];
                    ep[0].m_nodeIndex = (u16)nodeIndex;
                    if (next & 1) {
                        other->max_x--;
                        if (hk3AxisSweep_overlapsYZ(node, other)) {
                            u32 h = other->m_handle;
                            if (!(h & 1))
                                hk3AxisSweep_addPair(delPairs, node->m_handle, other->m_handle);
                            else
                                hk3AxisSweep_removeValue(hk3AxisSweep_marker(m_markers, h)->m_overlappingObjects,
                                                         (u16)nodeIndex);
                        }
                    } else {
                        other->min_x--;
                    }
                    next = ep[1].m_value;
                } while (minX > next);
            }
            ep[0].m_value = (u16)minX;
        }

        // y (markers have no end points on y and z).
        {
            int idx = node->min_y;
            hkBpEndPoint* ep = &axes()[1].m_data[idx];
            int prev = ep[-1].m_value;
            if (minY < prev) {
                do {
                    u16 otherIndex = ep[-1].m_nodeIndex;
                    hkBpNode* other = &nodes[otherIndex];
                    ep[0].m_nodeIndex = otherIndex;
                    ep[0].m_value = (u16)prev;
                    if (prev & 1) {
                        other->max_y = (u16)idx;
                        if (hk3AxisSweep_overlapsZX(node, other))
                            hk3AxisSweep_addPair(newPairs, node->m_handle, other->m_handle);
                    } else {
                        other->min_y = (u16)idx;
                    }
                    ep--;
                    idx--;
                    ep[0].m_nodeIndex = (u16)nodeIndex;
                    node->min_y = (u16)idx;
                    prev = ep[-1].m_value;
                } while (minY < prev);
            }
            ep[0].m_value = (u16)minY;
        }
        {
            hkBpEndPoint* ep = &axes()[1].m_data[node->max_y] + 1;
            int next = ep->m_value;
            if (maxY > next) {
                do {
                    node->max_y++;
                    hkBpNode* other = &nodes[ep->m_nodeIndex];
                    ep[-1] = ep[0];
                    ep[0].m_nodeIndex = (u16)nodeIndex;
                    if (next & 1) {
                        other->max_y--;
                    } else {
                        other->min_y--;
                        if (hk3AxisSweep_overlapsZX(node, other))
                            hk3AxisSweep_addPair(newPairs, node->m_handle, other->m_handle);
                    }
                    next = ep[1].m_value;
                    ep++;
                } while (maxY > next);
            }
        }
        {
            hkBpEndPoint* ep = &axes()[1].m_data[node->max_y];
            int prev = ep[-1].m_value;
            if (maxY < prev) {
                do {
                    ep--;
                    node->max_y--;
                    hkBpNode* other = &nodes[ep->m_nodeIndex];
                    ep[1] = ep[0];
                    ep[0].m_nodeIndex = (u16)nodeIndex;
                    if (prev & 1) {
                        other->max_y++;
                    } else {
                        other->min_y++;
                        if (hk3AxisSweep_overlapsZX(node, other))
                            hk3AxisSweep_addPair(delPairs, node->m_handle, other->m_handle);
                    }
                    prev = ep[-1].m_value;
                } while (maxY < prev);
            }
            ep[0].m_value = (u16)maxY;
        }
        {
            hkBpEndPoint* ep = &axes()[1].m_data[node->min_y];
            int next = ep[1].m_value;
            if (minY > next) {
                do {
                    ep++;
                    node->min_y++;
                    hkBpNode* other = &nodes[ep->m_nodeIndex];
                    ep[-1] = ep[0];
                    ep[0].m_nodeIndex = (u16)nodeIndex;
                    if (next & 1) {
                        other->max_y--;
                        if (hk3AxisSweep_overlapsZX(node, other))
                            hk3AxisSweep_addPair(delPairs, node->m_handle, other->m_handle);
                    } else {
                        other->min_y--;
                    }
                    next = ep[1].m_value;
                } while (minY > next);
            }
            ep[0].m_value = (u16)minY;
        }

        // z.
        {
            int idx = node->min_z;
            hkBpEndPoint* ep = &axes()[2].m_data[idx];
            int prev = ep[-1].m_value;
            if (minZ < prev) {
                do {
                    u16 otherIndex = ep[-1].m_nodeIndex;
                    hkBpNode* other = &nodes[otherIndex];
                    ep[0].m_nodeIndex = otherIndex;
                    ep[0].m_value = (u16)prev;
                    if (prev & 1) {
                        other->max_z = (u16)idx;
                        if (hk3AxisSweep_overlapsXY(node, other))
                            hk3AxisSweep_addPair(newPairs, node->m_handle, other->m_handle);
                    } else {
                        other->min_z = (u16)idx;
                    }
                    ep--;
                    idx--;
                    ep[0].m_nodeIndex = (u16)nodeIndex;
                    node->min_z = (u16)idx;
                    prev = ep[-1].m_value;
                } while (minZ < prev);
            }
            ep[0].m_value = (u16)minZ;
        }
        {
            hkBpEndPoint* ep = &axes()[2].m_data[node->max_z] + 1;
            int next = ep->m_value;
            if (maxZ > next) {
                do {
                    node->max_z++;
                    hkBpNode* other = &nodes[ep->m_nodeIndex];
                    ep[-1] = ep[0];
                    ep[0].m_nodeIndex = (u16)nodeIndex;
                    if (next & 1) {
                        other->max_z--;
                    } else {
                        other->min_z--;
                        if (hk3AxisSweep_overlapsXY(node, other))
                            hk3AxisSweep_addPair(newPairs, node->m_handle, other->m_handle);
                    }
                    next = ep[1].m_value;
                    ep++;
                } while (maxZ > next);
            }
        }
        {
            hkBpEndPoint* ep = &axes()[2].m_data[node->max_z];
            int prev = ep[-1].m_value;
            if (maxZ < prev) {
                do {
                    ep--;
                    node->max_z--;
                    hkBpNode* other = &nodes[ep->m_nodeIndex];
                    ep[1] = ep[0];
                    ep[0].m_nodeIndex = (u16)nodeIndex;
                    if (prev & 1) {
                        other->max_z++;
                    } else {
                        other->min_z++;
                        if (hk3AxisSweep_overlapsXY(node, other))
                            hk3AxisSweep_addPair(delPairs, node->m_handle, other->m_handle);
                    }
                    prev = ep[-1].m_value;
                } while (maxZ < prev);
            }
            ep[0].m_value = (u16)maxZ;
        }
        {
            hkBpEndPoint* ep = &axes()[2].m_data[node->min_z];
            int next = ep[1].m_value;
            if (minZ > next) {
                do {
                    ep++;
                    node->min_z++;
                    hkBpNode* other = &nodes[ep->m_nodeIndex];
                    ep[-1] = ep[0];
                    ep[0].m_nodeIndex = (u16)nodeIndex;
                    if (next & 1) {
                        other->max_z--;
                        if (hk3AxisSweep_overlapsXY(node, other))
                            hk3AxisSweep_addPair(delPairs, node->m_handle, other->m_handle);
                    } else {
                        other->min_z--;
                    }
                    next = ep[1].m_value;
                } while (minZ > next);
            }
            ep[0].m_value = (u16)minZ;
        }
    }
}

// The query of slots 9 and 14: the bits of the nodes overlapping the AABB in
// x (end point scan from the marker below it), and in `q` the y / z end point
// indices the AABB's values would get (binary searches).
static inline void hk3AxisSweep_queryBits(hk3AxisSweep* s, const hkAabb& aabb, u32* bits, hkBpNode& q) {
    hkQuadReal qmin = hk3AxisSweep_quantizeQuad(aabb.m_min.m_quad, s->m_offsetLow.m_quad, s->m_scale.m_quad);
    hkQuadReal qmax = hk3AxisSweep_quantizeQuad(aabb.m_max.m_quad, s->m_offsetHigh.m_quad, s->m_scale.m_quad);
    u32 minX = hk3AxisSweep_minValue(qmin, 0);
    u32 minY = hk3AxisSweep_minValue(qmin, 1);
    u32 minZ = hk3AxisSweep_minValue(qmin, 2);
    u32 maxX = hk3AxisSweep_maxValue(qmax, 0);
    u32 maxY = hk3AxisSweep_maxValue(qmax, 1);
    u32 maxZ = hk3AxisSweep_maxValue(qmax, 2);

    hkBpEndPoint* ep = hk3AxisSweep_scanStart(s, bits, minX);
    for (; ep->m_value < minX; ep++)
        hk3AxisSweep_toggle(bits, ep->m_nodeIndex);
    for (; ep->m_value < maxX; ep++)
        if (!(ep->m_value & 1))
            hk3AxisSweep_toggle(bits, ep->m_nodeIndex);

    const hkArray<hkBpEndPoint>* axis = s->axes();
    {
        hkBpEndPoint* data = axis[1].m_data;
        hkBpEndPoint* end = &data[axis[1].m_size - 2];
        q.min_y = (u16)(hkBpAxis_lowerBound_002071B0(&axis[1], data + 1, end, (u16)minY) - data);
        q.max_y = (u16)(hkBpAxis_lowerBound_002071B0(&axis[1], data + 1, end, (u16)maxY) - 1 - data);
    }
    {
        hkBpEndPoint* data = axis[2].m_data;
        hkBpEndPoint* end = &data[axis[2].m_size - 2];
        q.min_z = (u16)(hkBpAxis_lowerBound_002071B0(&axis[2], data + 1, end, (u16)minZ) - data);
        q.max_z = (u16)(hkBpAxis_lowerBound_002071B0(&axis[2], data + 1, end, (u16)maxZ) - 1 - data);
    }

}

// ---- queries ---------------------------------------------------------------------------------
// Slot 9: the objects overlapping an AABB, as pairs (NULL, handle). x by
// scanning the end points (from a marker), y and z by comparing with the
// end point indices the AABB's values would get (binary searches); markers
// are not reported.
// "stackq": the stack has room or not (allocateStack, slot 9 of hkMemory's
// vftable, gives 0x4C800000); the buffer is freed inline or through slot 10.
// PON_FIXTURE stackq: poke=0x4E000008:0x4C000000 poke=0x4E00000C:{0x1000|0x1000|0x8} poke=0x4E000014:{0x4D000000|0|0x4C000000}
// PON_FIXTURE stackq: stub=0x00182C40:0x4C800000
// PON_TEST: conv=thiscall this={0x4F000100|0x4F100100|0x4F200100} args=0x40100100,0x40200100 ret=void seeds=256
// PON_TEST: use=mem use=stackq use=sweep use=box execute=0x002071B0
// PON_TEST: poke=0x40200100:0x4B000000 poke=0x40200104:{0|3} poke=0x40200108:{3|0x10}
PON_FUNC(0x002083A0) void hk3AxisSweep::querySingleAabb(const hkAabb& aabb, hkArray<hkBroadPhaseHandlePair>& pairs) const {
    hk3AxisSweep* self = const_cast<hk3AxisSweep*>(this);
    int numNodes = m_nodes.m_size;
    int bytes = (((numNodes >> 5) + 4) * 4 + 15) & ~15;
    u32* bits = (u32*)hk3AxisSweep_stackAlloc(bytes);
    hk3AxisSweep_clearBits(bits, numNodes);

    hkBpNode q;
    hk3AxisSweep_queryBits(self, aabb, bits, q);

    const hkBpNode* nodes = m_nodes.m_data;
    const u32* wordsEnd = bits + (m_nodes.m_size >> 5) + 1;
    for (const u32* w = bits; w < wordsEnd; w++, nodes += 32) {
        u32 word = *w;
        if (word == 0)
            continue;
        const hkBpNode* n = nodes;
        do {
            if (word & 0xF) {
                for (int b = 0; b < 4; b++) {
                    if ((word & (1u << b)) && hk3AxisSweep_overlapsYZ(&q, &n[b]) && !(n[b].m_handle & 1))
                        hk3AxisSweep_addPair(pairs, 0, n[b].m_handle);
                }
            }
            word >>= 4;
            n += 4;
        } while (word != 0);
    }
    hk3AxisSweep_stackFree(bits, bytes);
}

// ---- casts --------------------------------------------------------------------------------------
// Slot 12: casts rays from one start point. A byte per node holds, in its low
// nibble, whether the start lies inside the node's interval on x, y, z (bits
// 0-2; 0x11 / 0x22 / 0x44 toggled per end point at or below the start's value,
// scanning from the nearer end of the axis) and in its high nibble the same
// for the current point of the ray. Nodes containing the start are reported
// to every cast's collector first; then each ray walks the end points in the
// order the ray crosses them (the axis with the smallest crossing parameter
// next), reporting a node when the ray enters it on all three axes, until the
// parameter passes the fraction its collector has returned. Axes the ray does
// not move along (relative to 2^-23 of the position) are never stepped.
// "rays": the input at 0x40000100: the start, 1 or 2 casts, destinations at
// 0x40000140 (stride 0x10 or 0x20), the sweep's axes or sweep 1's as the cache;
// collectors at 0x40100100 / 0x40100140 (vftable 0x40500100: slot 1 the world
// ray caster's 0x00206D10, stubbed).
// PON_FIXTURE rays: poke=0x40000100:{0xC2BE0000|0xC2200000|0x41200000|0x42700000|0x43020000} poke=0x40000104:{0xC1F00000|0x42700000|0x43160000} poke=0x40000108:{0xC3160000|0x00000000|0x42F00000|0xC2700000} poke=0x4000010C:0
// PON_FIXTURE rays: poke=0x40000110:{1|2|2} poke=0x40000114:0x40000140 poke=0x40000118:{0x10|0x20} poke=0x4000011C:{0|0|0x4F10014C}
// PON_FIXTURE rays: poke=0x40000140:{0xC2B40000|0xC2200000|0x41F00000|0x42C60000|0xC2F00000} poke=0x40000144:{0xC1F00000|0x41200000|0x437A0000} poke=0x40000148:{0xC33E0000|0x00000000|0x43160000} poke=0x4000014C:0
// PON_FIXTURE rays: poke=0x40000150:{0xC2700000|0x42200000|0x41200000} poke=0x40000154:{0x42700000|0xC2340000|0x438C0000} poke=0x40000158:{0xC2700000|0x42C80000|0x00000000} poke=0x4000015C:0
// PON_FIXTURE rays: poke=0x40000160:{0x41A00000|0xC2A00000} poke=0x40000164:{0x00000000|0x43480000} poke=0x40000168:{0x41F00000|0xC32A0000} poke=0x4000016C:0
// PON_FIXTURE rays: poke=0x40100100:0x40500100 poke=0x40100140:0x40500100 poke=0x40500104:0x00206D10
// "rays2": four more inputs at 0x40000180-0x40000300 starting inside sweep 0's
// nodes 4, 5, 6 and 7 (one or two casts to the same destinations).
// PON_FIXTURE rays2: poke=0x40000180:0xC2200000 poke=0x40000184:0x41C80000 poke=0x40000188:0xC1C80000 poke=0x4000018C:0 poke=0x40000190:{1|2} poke=0x40000194:0x40000140 poke=0x40000198:0x10 poke=0x4000019C:0
// PON_FIXTURE rays2: poke=0x40000200:0x00000000 poke=0x40000204:0x428C0000 poke=0x40000208:0x41200000 poke=0x4000020C:0 poke=0x40000210:{1|2} poke=0x40000214:0x40000140 poke=0x40000218:0x10 poke=0x4000021C:0
// PON_FIXTURE rays2: poke=0x40000280:0x00000000 poke=0x40000284:0x43480000 poke=0x40000288:0xC28C0000 poke=0x4000028C:0 poke=0x40000290:{1|2} poke=0x40000294:0x40000140 poke=0x40000298:0x10 poke=0x4000029C:0
// PON_FIXTURE rays2: poke=0x40000300:0x42480000 poke=0x40000304:0xC1A00000 poke=0x40000308:0xC2C80000 poke=0x4000030C:0 poke=0x40000310:{1|2} poke=0x40000314:0x40000140 poke=0x40000318:0x10 poke=0x4000031C:0
// PON_TEST: conv=thiscall this={0x4F000100|0x4F100100|0x4F200100} ret=void seeds=192
// PON_TEST: args={0x40000100|0x40000100|0x40000180|0x40000200|0x40000280|0x40000300},0x40100100,{0|0x40}
// PON_TEST: use=mem use=stack use=sweep use=rays use=rays2 stub=0x00206D10:f{0.25|0.6|1|1.5|0.1|0.9}
// PON_TEST: execute=0x00208E70 execute=0x00208F00 execute=0x00208AE0 execute=0x00208B70
PON_FUNC(0x0020AFD0) void hk3AxisSweep::castRay(const hkBpCastRayInput& input, hkBpCastCollector* collectors,
                                                int collectorStriding) const {
    hkQuadReal q = (input.m_from.m_quad + m_offsetLow.m_quad) * m_scale.m_quad;
    q = __builtin_ia32_minps(q, hkQuadSplat(65531.0f));
    q = __builtin_ia32_maxps(q, hkQuadSplat(0.0f));
    q = q + hkQuadSplat(65536.0f);
    // The start's end point values; the slots become the walk's steps (bytes).
    s32 steps[3];
    steps[0] = ((u32)((hkQuadInt)q)[0] >> 7) & 0xFFFF;
    steps[1] = ((u32)((hkQuadInt)q)[1] >> 7) & 0xFFFF;
    steps[2] = ((u32)((hkQuadInt)q)[2] >> 7) & 0xFFFF;

    int numNodes = m_nodes.m_size;
    hkLocalArray<hkBpCastByte> byteLocal(numNodes + 16);
    u8* bytes = (u8*)byteLocal.m_data;
    {
        hkBpQuad zero = {0.0f, 0.0f, 0.0f, 0.0f};
        hkBpQuad* p = (hkBpQuad*)bytes;
        for (int i = numNodes >> 4; i >= 0; i--)
            *p++ = zero;
    }

    const hkArray<hkBpEndPoint>* arrays = input.m_aabbCacheInfo;
    if (arrays == 0)
        arrays = axes();
    hkBpEndPoint* cursor[3];
    u32 mask = 0x11;
    for (int k = 0; k < 3; k++, mask <<= 1) {
        int size = arrays[k].m_size;
        hkBpEndPoint* data = arrays[k].m_data;
        u32 v = (u32)steps[k];
        hkBpEndPoint* p;
        if (v < data[size >> 1].m_value) {
            hkBpEndPoint* end = data + size - 4;
            p = data + 1;
            while (p < end && !(p[3].m_value > v)) {
                bytes[p[0].m_nodeIndex] ^= (u8)mask;
                bytes[p[1].m_nodeIndex] ^= (u8)mask;
                bytes[p[2].m_nodeIndex] ^= (u8)mask;
                bytes[p[3].m_nodeIndex] ^= (u8)mask;
                p += 4;
            }
            while (p->m_value <= v) {
                bytes[p->m_nodeIndex] ^= (u8)mask;
                p++;
            }
        } else {
            hkBpEndPoint* lo = data + 4;
            p = data + size - 2;
            while (p >= lo && p[-3].m_value > v) {
                bytes[p[0].m_nodeIndex] ^= (u8)mask;
                bytes[p[-1].m_nodeIndex] ^= (u8)mask;
                bytes[p[-2].m_nodeIndex] ^= (u8)mask;
                bytes[p[-3].m_nodeIndex] ^= (u8)mask;
                p -= 4;
            }
            while (p->m_value > v) {
                bytes[p->m_nodeIndex] ^= (u8)mask;
                p--;
            }
            p++;
        }
        cursor[k] = p;
    }

    hkLocalArray<hkBpEndPoint> fracLocal(input.m_numCasts);
    f32* fractions = (f32*)fracLocal.m_data;
    fracLocal.m_size = input.m_numCasts;
    for (int i = 0; i < input.m_numCasts; i++)
        fractions[i] = 1.0f;

    // The nodes containing the start (0x77): every cast's collector.
    {
        const hkBpNode* nodes = m_nodes.m_data;
        const u8* end = bytes + (m_nodes.m_size >> 2) * 4 + 4;
        for (const u8* p = bytes; p < end;) {
            if (((((const hkBpWord*)p)[0] + 0x01010101u) & 0x08080808u) == 0) {
                if (((((const hkBpWord*)p)[1] + 0x01010101u) & 0x08080808u) == 0) {
                    if (((((const hkBpWord*)p)[2] + 0x01010101u) & 0x08080808u) == 0) {
                        nodes += 12;
                        p += 12;
                    } else {
                        nodes += 8;
                        p += 8;
                    }
                } else {
                    nodes += 4;
                    p += 4;
                }
                continue;
            }
            for (int b = 0; b < 4; b++) {
                if (p[b] == 0x77 && !(nodes[b].m_handle & 1)) {
                    hkBpCastCollector* c = collectors;
                    for (int i = 0; i < input.m_numCasts; i++) {
                        x87 f = c->addBroadPhaseHandle((const void*)nodes[b].m_handle, i);
                        f32 frac = fractions[i];
                        fractions[i] = ((x87)frac < f) ? frac : (f32)f;
                        c = (hkBpCastCollector*)((u8*)c + collectorStriding);
                    }
                }
            }
            nodes += 4;
            p += 4;
        }
    }
    bytes[0] = 0x88;   // the sentinel node: never entered

    hkBpCastCollector* c = collectors;
    for (int i = 0; i < input.m_numCasts; i++) {
        hkBpEndPoint* cur[3] = {cursor[0], cursor[1], cursor[2]};
        f32 frac = fractions[i];
        hkVector4 to;
        to.m_quad = ((const hkVector4*)(input.m_toBase + input.m_toStriding * i))->m_quad;
        hkVector4 dir;
        dir.m_quad = to.m_quad - input.m_from.m_quad;
        f32 inv[3];
        f32 offs[3];
        for (int k = 0; k < 3; k++) {
            f32 scale = m_scale.m_quad[k];
            x87 d = (x87)dir.m_quad[k] * (x87)scale;
            f32 dq = (f32)d;
            x87 ad = __builtin_fabsl(d);
            f32 qf = (f32)(((x87)m_offsetLow.m_quad[k] + (x87)input.m_from.m_quad[k]) * (x87)scale);
            x87 b = ((x87)to.m_quad[k] + (x87)m_offsetLow.m_quad[k]) * (x87)scale;
            const x87 eps = (x87)1.1920928955078125e-07f;
            if (!(ad < (x87)qf * eps) && !(ad < eps * b)) {
                steps[k] = 4;
                x87 iv = (x87)1.0f / (x87)dq;
                if (dq < 0.0f) {
                    cur[k]--;
                    steps[k] = -4;
                }
                inv[k] = (f32)iv;
                offs[k] = (f32)(((x87)qf - (x87)m_intersectEpsilon) * iv);
            } else {
                inv[k] = 0.0f;
                offs[k] = -2.0f;
            }
        }
        f32 t[3];
        for (int k = 0; k < 3; k++)
            t[k] = (f32)((x87)(s32)cur[k]->m_value * (x87)inv[k] - (x87)offs[k]);

        for (;;) {
            int axis;
            if (t[0] < t[1])
                axis = t[0] < t[2] ? 0 : 2;
            else
                axis = t[1] < t[2] ? 1 : 2;
            if (t[axis] > frac)
                break;
            u8 bit = (u8)(0x10 << axis);
            for (;;) {
                hkBpEndPoint* ep = cur[axis];
                u32 n = ep->m_nodeIndex;
                u8 v = bytes[n] ^ bit;
                bytes[n] = v;
                if (v >= 0x70) {
                    if (n == 0) {
                        t[axis] = 2.0f;
                        break;
                    }
                    u32 h = m_nodes.m_data[n].m_handle;
                    if (!(h & 1)) {
                        x87 f = c->addBroadPhaseHandle((const void*)h, i);
                        if (!((x87)frac < f))
                            frac = (f32)f;
                    }
                }
                hkBpEndPoint* next = (hkBpEndPoint*)((u8*)ep + steps[axis]);
                cur[axis] = next;
                if (ep->m_value != next->m_value) {
                    t[axis] = (f32)((x87)(s32)next->m_value * (x87)inv[axis] - (x87)offs[axis]);
                    break;
                }
            }
        }
        // The next ray starts again from the start's flags.
        if (i < input.m_numCasts - 1) {
            hkBpWord* w = (hkBpWord*)bytes;
            hkBpWord* wordsEnd = (hkBpWord*)(bytes + (numNodes >> 2) * 4 + 4);
            for (; w < wordsEnd; w += 2) {
                u32 a = w[0] & 0x0F0F0F0Fu;
                u32 b = w[1] & 0x0F0F0F0Fu;
                w[0] = a | (a << 4);
                w[1] = b | (b << 4);
            }
        }
        c = (hkBpCastCollector*)((u8*)c + collectorStriding);
    }
}

// ---- batches -------------------------------------------------------------------------------------
// Merges an axis's sorted old end points with the sorted new ones appended
// after them (numNew at oldSize), from a copy of the old ones; every end point
// that moves gets its index written into its node (equal values: the new one
// first).
// "lists": an axis at 0x40600100 (data 0x40610000): six old end points (start
// sentinel ... end sentinel) and four new ones, both sorted (new values equal
// to old ones, below all, and above the end sentinel); nodes of sweep 0.
// PON_FIXTURE lists: poke=0x40600100:0x40610000 poke=0x40600104:10 poke=0x40600108:0x40
// PON_FIXTURE lists: poke=0x40610000:0 poke=0x40610004:{0x10100|0x10102} poke=0x40610008:{0x20301|0x20302}
// PON_FIXTURE lists: poke=0x4061000C:0x30500 poke=0x40610010:{0x10701|0x10501} poke=0x40610014:0xFFFD
// PON_FIXTURE lists: poke=0x40610018:{0x40002|0x40100|0x40400} poke=0x4061001C:{0x50401|0x50501}
// PON_FIXTURE lists: poke=0x40610020:{0x40701|0x40800} poke=0x40610024:{0x5FFFD|0x5FFFF|0x50900}
// PON_TEST: conv=thiscall this=0x40600100 args=0x4A000000,6,{4|4|2|1|0},{0|1|2} ret=void
// PON_TEST: use=sweep use=lists use=stack use=mem execute=0x00208AE0 execute=0x00208B70
PON_FUNC(0x00209420) void __thiscall hkBpAxis_merge_00209420(hkArray<hkBpEndPoint>* axis, hkBpNode* nodes, int oldSize,
                                                             int numNew, int axisIndex) {
    hkLocalArray<hkBpEndPoint> old(oldSize);
    old.m_size = oldSize;
    for (int i = 0; i < oldSize; i++)
        old.m_data[i] = axis->m_data[i];
    hkBpEndPoint* a = old.m_data + 1;
    hkBpEndPoint* aEnd = old.m_data + oldSize;
    hkBpEndPoint* b = axis->m_data + oldSize;
    hkBpEndPoint* bEnd = axis->m_data + oldSize + numNew;
    hkBpEndPoint* dst = axis->m_data + 1;
    u16 bv = b->m_value;
    while (a->m_value < bv) {
        a++;
        dst++;
    }
    if (a < aEnd) {
        u16 av = a->m_value;
        do {
            if (b >= bEnd) {
                while (a < aEnd) {
                    *dst = *a++;
                    hk3AxisSweep_setNodeField(nodes, dst, axisIndex, (int)(dst - axis->m_data));
                    dst++;
                }
                break;
            }
            if (av < bv) {
                do {
                    if (a >= aEnd)
                        break;
                    *dst = *a++;
                    hk3AxisSweep_setNodeField(nodes, dst, axisIndex, (int)(dst - axis->m_data));
                    dst++;
                } while (a->m_value < b->m_value);
            }
            bv = b->m_value;
            av = a->m_value;
            if (!(av < bv)) {
                do {
                    if (b >= bEnd)
                        break;
                    *dst = *b++;
                    hk3AxisSweep_setNodeField(nodes, dst, axisIndex, (int)(dst - axis->m_data));
                    dst++;
                    bv = b->m_value;
                    av = a->m_value;
                } while (av >= bv);
            }
        } while (a < aEnd);
    }
    while (b < bEnd) {
        *dst = *b++;
        hk3AxisSweep_setNodeField(nodes, dst, axisIndex, (int)(dst - axis->m_data));
        dst++;
    }
}

// Removes the end points at the (sorted) indices `removed` from an axis,
// renumbering the nodes of the others through `remap` and writing the new
// indices of those that move into their nodes.
// "removal": end point indices to remove at 0x40700100 (data 0x40710000,
// unsorted) and a remap of sweep 0's node indices at 0x40800100.
// PON_FIXTURE removal: poke=0x40700100:0x40710000 poke=0x40700104:{1|2|3|4} poke=0x40710000:{0x00030006|0x00010004}
// PON_FIXTURE removal: poke=0x40710004:{0x00080002|0x00070005} poke=0x40800100:0x40810000
// PON_FIXTURE removal: poke=0x40810000:0x00020000 poke=0x40810004:0x00030001 poke=0x40810008:{0x00050004|0x00040005}
// PON_TEST: conv=thiscall this=0x40600100 args=0x4A000000,0x40700100,{0|1|2},0x40800100 ret=void
// PON_TEST: use=sweep use=lists use=removal execute=0x002074B0 poke=0x40600108:{0x40|8|0x80000004}
PON_FUNC(0x00209600) void __thiscall hkBpAxis_compact_00209600(hkArray<hkBpEndPoint>* axis, hkBpNode* nodes,
                                                               hkArray<u16>* removed, int axisIndex,
                                                               const hkArray<u16>* remap) {
    hkBpSortLess less;
    less.m_unused = 0;
    if (removed->m_size > 1)
        hkBpU16_quickSort_002074B0(removed->m_data, 0, removed->m_size - 1, less);
    int numRemoved = removed->m_size;
    int dst = removed->m_data[0];
    int size = axis->m_size;
    int k = 1;
    int i = 1;
    for (; i < dst; i++) {
        hkBpEndPoint* e = &axis->m_data[i];
        e->m_nodeIndex = remap->m_data[e->m_nodeIndex];
    }
    while (i < size) {
        int next;
        if (k < numRemoved)
            next = removed->m_data[k++];
        else
            next = size;
        for (i++; i < next; i++) {
            axis->m_data[dst] = axis->m_data[i];
            hkBpEndPoint* e = &axis->m_data[dst];
            e->m_nodeIndex = remap->m_data[e->m_nodeIndex];
            hk3AxisSweep_setNodeField(nodes, e, axisIndex, dst);
            dst++;
        }
    }
    hk3AxisSweep_reserve(*axis, dst);
    axis->m_size = dst;
}

// For each object of a batch in x order: sweeps the x axis up to its minimum,
// keeping the minima passed (flag 2) and removing objects whose maximum
// passed, reports the kept ones that overlap it in y and z and the objects
// starting inside its x interval; then keeps its own minimum without the flag
// (objects of the batch are not reported twice).
// "minima": objects of the sweeps in an order whose x minima ascend in all
// three (H4 < H0 < H1 < H3: nodes 8, 4, 5, 7), shuffled: the sort orders them.
// PON_FIXTURE minima: poke=0x40000100:0x00040002 poke=0x40000104:0x00080001 poke=0x40000108:0x00070004
// PON_FIXTURE minima: poke=0x4000010C:0x00050003
// The active list's constructor is stubbed: its storage at 0x4C400000, room
// for one or 256 entries (the reserveMore path).
// PON_TEST: conv=thiscall this={0x4F000100|0x4F100100|0x4F200100} args=0x40000100,{1|2|4|4},0x40200100,{0|1} ret=void
// PON_TEST: seeds=192 use=mem use=stack use=sweep use=pairs use=minima execute=0x00207210
// PON_TEST: out=0x00208AE0:ecx@0:0x4C400000 out=0x00208AE0:ecx@4:0 out=0x00208AE0:ecx@8:{0x80000001|0x80000100}
PON_FUNC(0x0020A200) void hk3AxisSweep::reportBatchOverlaps(hkBpEndPoint* minima, int numObjects,
                                                            hkArray<hkBroadPhaseHandlePair>* pairs, u8 add) {
    if (numObjects > 1) {
        hkBpSortLess less;
        less.m_unused = 0;
        hkBpEndPoint_quickSort_00207210(minima, 0, numObjects - 1, less);
    }
    hkLocalArray<hkBpEndPoint> active(0x100);
    int pos = 1;
    for (int j = 0; j < numObjects; j++) {
        u16 nodeIndex = minima[j].m_nodeIndex;
        hkBpNode* node = &m_nodes.m_data[nodeIndex];
        hkBpEndPoint own = axes()[0].m_data[node->min_x];
        if (pos != node->min_x) {
            do {
                hkBpEndPoint e = axes()[0].m_data[pos];
                if (!(e.m_value & 1)) {
                    e.m_value |= 2;
                    *hk3AxisSweep_expandOne(active) = e;
                } else {
                    hkBpEndPoint* data = active.m_data;
                    hkBpEndPoint* a = data;
                    while (a->m_nodeIndex != e.m_nodeIndex)
                        a++;
                    active.m_size--;
                    data[a - data] = data[active.m_size];
                }
                pos++;
            } while (pos != node->min_x);
        }
        u32 handle = node->m_handle;
        auto report = [&](const hkBpNode* other) {
            u32 h = other->m_handle;
            if (!(h & 1)) {
                hk3AxisSweep_addPair(*pairs, handle, h);
            } else {
                hkArray<u16>& list = hk3AxisSweep_marker(m_markers, h)->m_overlappingObjects;
                if (add)
                    *hk3AxisSweep_expandOne(list) = nodeIndex;
                else
                    hk3AxisSweep_removeValue(list, nodeIndex);
            }
        };
        int numActive = active.m_size;
        for (int i = 0; i < numActive; i++) {
            if (active.m_data[i].m_value & 2) {
                const hkBpNode* other = &m_nodes.m_data[active.m_data[i].m_nodeIndex];
                if (hk3AxisSweep_overlapsYZ(node, other))
                    report(other);
            }
        }
        pos++;
        for (int k = pos; k < node->max_x; k++) {
            const hkBpEndPoint* e = &axes()[0].m_data[k];
            if (!(e->m_value & 1)) {
                const hkBpNode* other = &m_nodes.m_data[e->m_nodeIndex];
                if (hk3AxisSweep_overlapsYZ(node, other))
                    report(other);
            }
        }
        own.m_value &= ~2;
        *hk3AxisSweep_expandOne(active) = own;
    }
}

// Slot 2: appends the objects' nodes and end points, sorts the new end points
// of each axis and merges them in, moves the markers' y / z maxima (the end
// sentinels) and reports the new overlaps.
// "batch": new handles at 0x40000200 (0x4A0F0000 + 0x20 i) in an array at
// 0x40000100, their AABBs (from the box lists) in an array at 0x40100100.
// PON_FIXTURE batch: poke=0x40000100:0x40000200 poke=0x40000104:{1|2|3} poke=0x40000108:3
// PON_FIXTURE batch: poke=0x40000200:0x4A0F0000 poke=0x40000204:0x4A0F0020 poke=0x40000208:0x4A0F0040
// PON_FIXTURE batch: poke=0x40100100:0x40110000 poke=0x40100104:{3|3|0} poke=0x40100108:3
// PON_FIXTURE batch: poke=0x40110000:{0xC2BE0000|0xC2680000} poke=0x40110004:{0xC2200000|0x42700000} poke=0x40110008:{0xC3160000|0x41200000} poke=0x40110020:{0xC1F00000|0x41F00000} poke=0x40110024:{0xC2200000|0x42700000} poke=0x40110028:{0xC3160000|0x41200000} poke=0x40110040:{0xC3160000|0x42200000} poke=0x40110044:{0xC2200000|0x42700000} poke=0x40110048:{0xC3160000|0x41200000}
// PON_FIXTURE batch: poke=0x40110010:{0xC2200000|0x41A00000} poke=0x40110014:{0x42C80000|0x437A0000} poke=0x40110018:{0xC2700000|0x432A0000} poke=0x40110030:{0x00000000|0x42B40000} poke=0x40110034:{0x42C80000|0x437A0000} poke=0x40110038:{0xC2700000|0x432A0000} poke=0x40110050:{0xC2A00000|0x43020000} poke=0x40110054:{0x42C80000|0x437A0000} poke=0x40110058:{0xC2700000|0x432A0000}
// PON_FIXTURE batch: poke=0x4011000C:0 poke=0x4011001C:0 poke=0x4011002C:0 poke=0x4011003C:0 poke=0x4011004C:0 poke=0x4011005C:0
// PON_TEST: conv=thiscall this={0x4F000100|0x4F100100|0x4F200100} args=0x40000100,0x40100100,0x40200100 ret=void
// PON_TEST: seeds=96 use=mem use=stack use=sweep use=pairs use=batch deref=0x0020A200:0:12
// PON_TEST: execute=0x00207540 execute=0x00209420 execute=0x00208AE0 execute=0x00208B70
PON_FUNC(0x0020C360) void hk3AxisSweep::addObjectBatch(const hkArray<hkBpHandle*>& objects, const hkArray<hkAabb>& aabbs,
                                                       hkArray<hkBroadPhaseHandlePair>& newPairs) {
    if (aabbs.m_size < 1)
        return;
    int oldNodes = m_nodes.m_size;
    int n = objects.m_size;
    {
        int size = m_nodes.m_size + n;
        hk3AxisSweep_reserve(m_nodes, size);
        m_nodes.m_size = size;
    }
    hkArray<hkBpEndPoint>* axis = axes();
    int oldSize[3] = {axis[0].m_size, axis[1].m_size, axis[2].m_size};
    hkBpEndPoint* tail[3];
    for (int k = 0; k < 3; k++) {
        int size = axis[k].m_size;
        hk3AxisSweep_reserve(axis[k], size + n * 2);
        axis[k].m_size = size + n * 2;
        tail[k] = &axis[k].m_data[size];
    }
    for (int i = 0; i < n; i++) {
        const hkAabb& aabb = aabbs.m_data[i];
        hkQuadReal qmin = hk3AxisSweep_quantizeQuad(aabb.m_min.m_quad, m_offsetLow.m_quad, m_scale.m_quad);
        hkQuadReal qmax = hk3AxisSweep_quantizeQuad(aabb.m_max.m_quad, m_offsetHigh.m_quad, m_scale.m_quad);
        int nodeIndex = oldNodes + i;
        hkBpHandle* h = objects.m_data[i];
        m_nodes.m_data[nodeIndex].m_handle = (u32)h;
        h->m_nodeIndex = nodeIndex;
        for (int k = 0; k < 3; k++) {
            tail[k][2 * i].m_value = (u16)hk3AxisSweep_minValue(qmin, k);
            tail[k][2 * i].m_nodeIndex = (u16)nodeIndex;
            tail[k][2 * i + 1].m_value = (u16)hk3AxisSweep_maxValue(qmax, k);
            tail[k][2 * i + 1].m_nodeIndex = (u16)nodeIndex;
        }
    }
    hkBpNode* nodes = m_nodes.m_data;
    int numNew = n * 2;
    for (int k = 0; k < 3; k++) {
        hkBpSortLess less;
        less.m_unused = 0;
        if (numNew > 1)
            hkBpEndPoint_quickSort_00207540(tail[k], 0, numNew - 1, less);
    }
    for (int k = 0; k < 3; k++)
        hkBpAxis_merge_00209420(&axis[k], nodes, oldSize[k], numNew, k);
    if (m_numMarkers != 0) {
        for (int i = 0; i < m_numMarkers; i++) {
            hkBpNode* mnode = &m_nodes.m_data[m_markers[i].m_nodeIndex];
            mnode->max_y += (u16)numNew;
            mnode->max_z += (u16)numNew;
        }
    }
    hkLocalArray<hkBpEndPoint> minima(n);
    minima.m_size = n;
    for (int i = 0; i < n; i++) {
        minima.m_data[i].m_nodeIndex = (u16)(oldNodes + i);
        minima.m_data[i].m_value = m_nodes.m_data[oldNodes + i].min_x;
    }
    reportBatchOverlaps(minima.m_data, n, &newPairs, 1);
}

// Slot 4: reports the objects' overlaps (pairs out, marker lists), marks
// their nodes (a local's address as handle), compacts the nodes by moving
// nodes from the end into the holes (remap: old index -> new), removes the
// end points and renumbers the markers' lists.
// The objects H1, H5, H2 (one to three) of the sweeps; axis capacities with
// room (the compaction is executed).
// PON_FIXTURE rbatch: poke=0x40000100:0x40000200 poke=0x40000104:{1|2|3} poke=0x40000200:0x4A040020
// PON_FIXTURE rbatch: poke=0x40000204:0x4A0400A0 poke=0x40000208:0x4A040040
// PON_FIXTURE rbatch: poke=0x4F000154:0x40 poke=0x4F000160:0x40 poke=0x4F00016C:0x40 poke=0x4F100154:0x40
// PON_FIXTURE rbatch: poke=0x4F100160:0x40 poke=0x4F10016C:0x40 poke=0x4F200154:0x40 poke=0x4F200160:0x40 poke=0x4F20016C:0x40
// PON_TEST: conv=thiscall this={0x4F000100|0x4F100100|0x4F200100} args=0x40000100,0x40200100 ret=void
// PON_TEST: seeds=96 use=mem use=stack use=sweep use=pairs use=rbatch deref=0x0020A200:0:12
// PON_TEST: execute=0x00208AE0 execute=0x00208B70 execute=0x001BA680 execute=0x001BA710 execute=0x00209600
PON_FUNC(0x0020C820) void hk3AxisSweep::removeObjectBatch(const hkArray<hkBpHandle*>& objects,
                                                          hkArray<hkBroadPhaseHandlePair>& delPairs) {
    int numNodes = m_nodes.m_size;
    int n = objects.m_size;
    {
        hkLocalArray<hkBpEndPoint> minima(n);
        minima.m_size = n;
        for (int i = 0; i < n; i++) {
            hkBpHandle* h = objects.m_data[i];
            minima.m_data[i].m_nodeIndex = (u16)h->m_nodeIndex;
            minima.m_data[i].m_value = m_nodes.m_data[h->m_nodeIndex].min_x;
        }
        reportBatchOverlaps(minima.m_data, n, &delPairs, 0);
    }
    int numRemoved = n * 2;
    hkLocalArray<u16> rx(numRemoved);
    hkLocalArray<u16> ry(numRemoved);
    hkLocalArray<u16> rz(numRemoved);
    rx.m_size = numRemoved;
    ry.m_size = numRemoved;
    rz.m_size = numRemoved;
    u32 removedMark;
    u32 mark = (u32)&removedMark;
    for (int i = 0; i < n; i++) {
        hkBpNode* node = &m_nodes.m_data[objects.m_data[i]->m_nodeIndex];
        rx.m_data[2 * i] = node->min_x;
        rx.m_data[2 * i + 1] = node->max_x;
        ry.m_data[2 * i] = node->min_y;
        ry.m_data[2 * i + 1] = node->max_y;
        rz.m_data[2 * i] = node->min_z;
        rz.m_data[2 * i + 1] = node->max_z;
        node->m_handle = mark;
        objects.m_data[i]->m_nodeIndex = 0;
    }
    hkLocalArray<u16> remap(numNodes);
    remap.m_size = numNodes;
    int last = numNodes - 1;
    for (int i = 0; i <= last;) {
        hkBpNode* tailNode = &m_nodes.m_data[last];
        if (tailNode->m_handle == mark) {
            last--;
            continue;
        }
        hkBpNode* cur = &m_nodes.m_data[i];
        if (cur->m_handle == mark) {
            *cur = *tailNode;
            remap.m_data[last] = (u16)i;
            u32 h = cur->m_handle;
            if (!(h & 1))
                ((hkBpHandle*)h)->m_nodeIndex = i;
            else
                hk3AxisSweep_marker(m_markers, h)->m_nodeIndex = (u16)i;
            last--;
        } else {
            remap.m_data[i] = (u16)i;
            i++;
        }
    }
    hk3AxisSweep_reserve(m_nodes, last + 1);
    m_nodes.m_size = last + 1;
    hkArray<hkBpEndPoint>* axis = axes();
    hkBpAxis_compact_00209600(&axis[0], m_nodes.m_data, &rx, 0, &remap);
    hkBpAxis_compact_00209600(&axis[1], m_nodes.m_data, &ry, 1, &remap);
    hkBpAxis_compact_00209600(&axis[2], m_nodes.m_data, &rz, 2, &remap);
    if (m_numMarkers != 0) {
        for (int j = 0; j < m_numMarkers; j++) {
            hkBpMarker* m = &m_markers[j];
            hkBpNode* mnode = &m_nodes.m_data[m->m_nodeIndex];
            mnode->max_y -= (u16)numRemoved;
            mnode->max_z -= (u16)numRemoved;
            for (int k = 0; k < m->m_overlappingObjects.m_size; k++)
                m->m_overlappingObjects.m_data[k] = remap.m_data[m->m_overlappingObjects.m_data[k]];
        }
    }
}

// ---- maintenance ---------------------------------------------------------------------------------
// x87 rounding to the nearest integer (fistp; the port: rint).
static inline s32 hk3AxisSweep_roundToInt(f32 f) {
#ifdef PON_PORT
    return (s32)__builtin_rintf(f);
#else
    s32 r;
    __asm__("fistpl %0" : "=m"(r) : "t"((x87)f) : "st");
    return r;
#endif
}

// Slot 10: moves every object by `shift` in end point units (rounded to even
// values, so minima stay even), clamping at the world's border: the handles
// of nodes clamped there are reported (markers included). The shift achieved
// comes back in effectiveShift (w as given).
// "shift": a shift at 0x40500100 (small, odd in units, or past the border).
// PON_FIXTURE shift: poke=0x40500100:{0x00000000|0x3B83126F|0xC06CCCCD|0x4144CCCD|0xC3160000|0x432A0000} poke=0x40500104:{0x00000000|0x3FC00000|0xC1A00000|0x43C80000} poke=0x40500108:{0x00000000|0xBF666666|0x42053333|0xC3FA0000} poke=0x4050010C:{0|0x3F800000}
// PON_TEST: conv=thiscall this={0x4F000100|0x4F100100|0x4F200100} args=0x40500100,0x40400100,0x40200100 ret=void
// PON_TEST: seeds=128 use=sweep use=pairs use=shift
PON_FUNC(0x00208930) void hk3AxisSweep::shiftAllObjects(const hkVector4& shift, hkVector4& effectiveShift,
                                                        hkArray<hkBpHandle*>& objectsEnteringBorder) {
    hkVector4 s;
    s.m_quad = shift.m_quad;
    s32 ishift[3];
    for (int k = 0; k < 3; k++) {
        f32 f = (f32)((x87)s.m_quad[k] * (x87)m_scale.m_quad[k]);
        s32 i = hk3AxisSweep_roundToInt(f) & ~1;
        ishift[k] = i;
        s.m_quad[k] = (f32)((x87)i / (x87)m_scale.m_quad[k]);
    }
    effectiveShift.m_quad = s.m_quad;
    hkArray<hkBpEndPoint>* axis = axes();
    for (int k = 0; k < 3; k++) {
        s32 d = ishift[k];
        for (int i = 1; i < axis[k].m_size - 1; i++) {
            hkBpEndPoint* e = &axis[k].m_data[i];
            int v = e->m_value;
            if (v <= 1 || v >= 0xFFFC)
                continue;
            int nv = d + v;
            if (nv < 0) {
                nv = v & 1;
                *hk3AxisSweep_expandOne(objectsEnteringBorder) = (hkBpHandle*)m_nodes.m_data[e->m_nodeIndex].m_handle;
            } else if (nv >= 0xFFFC) {
                nv = (v & 1) | 0xFFFC;
                *hk3AxisSweep_expandOne(objectsEnteringBorder) = (hkBpHandle*)m_nodes.m_data[e->m_nodeIndex].m_handle;
            }
            e->m_value = (u16)nv;
        }
    }
}

// Slot 6: reorders the nodes by their x minimum (node 0 stays first) and
// renumbers handles, markers, marker lists and end points.
// PON_TEST: conv=thiscall this={0x4F000100|0x4F100100|0x4F200100} ret=void use=mem use=stack use=sweep
// PON_TEST: execute=0x00208D40 execute=0x00208DD0 execute=0x00208AE0 execute=0x00208B70 execute=0x001A8060
// PON_TEST: execute=0x001A7E90 execute=0x002075C0
PON_FUNC(0x0020AD90) void hk3AxisSweep::defragment() {
    int n = m_nodes.m_size;
    hkLocalArray<hkBpNode> copy(n);
    copy.m_size = n;
    hkLocalArray<hkBpEndPoint> order(n);
    order.m_size = n;
    hkLocalArray<hkWorldObject*> remapLocal(n);
    remapLocal.m_size = n;
    for (int i = 0; i < m_nodes.m_size; i++) {
        copy.m_data[i] = m_nodes.m_data[i];
        order.m_data[i].m_value = axes()[0].m_data[m_nodes.m_data[i].min_x].m_value;
        order.m_data[i].m_nodeIndex = (u16)i;
    }
    if (order.m_size - 1 > 1) {
        hkBpSortLess less;
        less.m_unused = 0;
        hkBpEndPoint_quickSort_002075C0(order.m_data + 1, 0, order.m_size - 2, less);
    }
    s32* remap = (s32*)remapLocal.m_data;
    for (int i = 0; i < m_nodes.m_size; i++) {
        int old = order.m_data[i].m_nodeIndex;
        remap[old] = i;
        m_nodes.m_data[i] = copy.m_data[old];
    }
    for (int i = 1; i < m_nodes.m_size; i++) {
        u32 h = m_nodes.m_data[i].m_handle;
        if (!(h & 1))
            ((hkBpHandle*)h)->m_nodeIndex = i;
        else
            hk3AxisSweep_marker(m_markers, h)->m_nodeIndex = (u16)i;
    }
    for (int j = 0; j < m_numMarkers; j++) {
        hkArray<u16>& list = m_markers[j].m_overlappingObjects;
        for (int k = list.m_size - 1; k >= 0; k--)
            list.m_data[k] = (u16)remap[list.m_data[k]];
    }
    hkArray<hkBpEndPoint>* axis = axes();
    for (int k = 0; k < 3; k++) {
        hkBpEndPoint* data = axis[k].m_data;
        for (int i = 0; i < axis[k].m_size; i++)
            data[i].m_nodeIndex = (u16)remap[data[i].m_nodeIndex];
    }
}

// Slot 14: the AABB cache of an AABB: the end points (sorted, between a start
// value 0 and an end value 0xFFFC) of the objects overlapping it.
// The stack has room for the found nodes but not always for the bit field.
// PON_TEST: conv=thiscall this={0x4F000100|0x4F100100|0x4F200100} args=0x40100100,0x40600100 ret=void seeds=128
// PON_TEST: use=mem use=stackq use=sweep use=box execute=0x002071B0 execute=0x00207540
// PON_TEST: execute=0x00208AE0 execute=0x00208B70 poke=0x4E00000C:{0x1000|0x32}
PON_FUNC(0x0020A600) void hk3AxisSweep::calcAabbCache(const hkAabb& aabb, hkBpAabbCache* cache) const {
    hk3AxisSweep* self = const_cast<hk3AxisSweep*>(this);
    hkLocalArray<hkBpEndPoint> foundLocal(m_nodes.m_size);
    const hkBpNode** found = (const hkBpNode**)foundLocal.m_data;
    int numNodes = m_nodes.m_size;
    int bytes = (((numNodes >> 5) + 4) * 4 + 15) & ~15;
    u32* bits = (u32*)hk3AxisSweep_stackAlloc(bytes);
    hk3AxisSweep_clearBits(bits, numNodes);
    hkBpNode q;
    hk3AxisSweep_queryBits(self, aabb, bits, q);

    const hkBpNode* nodes = m_nodes.m_data;
    const u32* wordsEnd = bits + (m_nodes.m_size >> 5) + 1;
    for (const u32* w = bits; w < wordsEnd; w++, nodes += 32) {
        u32 word = *w;
        if (word == 0)
            continue;
        const hkBpNode* n = nodes;
        do {
            if (word & 0xF) {
                for (int b = 0; b < 4; b++) {
                    if ((word & (1u << b)) && hk3AxisSweep_overlapsYZ(&q, &n[b]) && !(n[b].m_handle & 1))
                        found[foundLocal.m_size++] = &n[b];
                }
            }
            word >>= 4;
            n += 4;
        } while (word != 0);
    }
    hk3AxisSweep_stackFree(bits, bytes);

    int count = foundLocal.m_size;
    int capacity = count * 2 + 2;
    hkBpEndPoint* storage = cache->m_storage;
    // The arrays' in-place constructors (MSVC tests the address).
    for (int k = 0; k < 3; k++) {
        hkArray<hkBpEndPoint>* a = &cache->m_axis[k];
        __asm__("" : "+r"(a));
        if (a != 0) {
            a->m_data = storage + capacity * k;
            a->m_size = 0;
            a->m_capacityAndFlags = capacity | (s32)0x80000000;
        }
    }
    hkBpEndPoint start;
    start.m_value = 0;
    start.m_nodeIndex = 0;
    for (int k = 0; k < 3; k++)
        hk3AxisSweep_pushBack(cache->m_axis[k], start);
    const hkArray<hkBpEndPoint>* axis = axes();
    for (int i = 0; i < count; i++) {
        const hkBpNode* n = found[i];
        hk3AxisSweep_pushBack(cache->m_axis[0], axis[0].m_data[n->min_x]);
        hk3AxisSweep_pushBack(cache->m_axis[0], axis[0].m_data[n->max_x]);
        hk3AxisSweep_pushBack(cache->m_axis[1], axis[1].m_data[n->min_y]);
        hk3AxisSweep_pushBack(cache->m_axis[1], axis[1].m_data[n->max_y]);
        hk3AxisSweep_pushBack(cache->m_axis[2], axis[2].m_data[n->min_z]);
        hk3AxisSweep_pushBack(cache->m_axis[2], axis[2].m_data[n->max_z]);
    }
    for (int k = 0; k < 3; k++) {
        hkArray<hkBpEndPoint>& a = cache->m_axis[k];
        hkBpSortLess less;
        less.m_unused = 0;
        if (a.m_size - 1 > 1)
            hkBpEndPoint_quickSort_00207540(a.m_data + 1, 0, a.m_size - 2, less);
    }
    hkBpEndPoint end;
    end.m_value = 0xFFFC;
    end.m_nodeIndex = 0;
    for (int k = 0; k < 3; k++)
        hk3AxisSweep_pushBack(cache->m_axis[k], end);
}

// The cast's choice of the axis whose next crossing comes first.
static inline int hk3AxisSweep_firstAxis(const f32* t) {
    if (t[0] < t[1])
        return t[0] < t[2] ? 0 : 2;
    return t[1] < t[2] ? 1 : 2;
}

// Slot 15: sweeps a box from `from` to `to`. A byte per node holds whether
// the start box overlaps the node on x, y, z (bits 0-2: end points at or
// below the box's lower value, then minima up to its upper value, or the
// same from the other end of the axis). Nodes overlapping it on all three
// are reported first (cast index 0); then the box's leading faces enter
// nodes (reported when all three bits are set) and its trailing faces leave
// them, crossing by crossing in parameter order, until the parameter passes
// the fraction the collector returned. For a negative (or zero) direction
// the faces and cursors swap.
// "boxcast": the input at 0x40000100 (start, end, half extents, the axes or
// sweep 1's as the cache); the collector at 0x40100100 (vftable 0x40500100,
// slot 1 the world ray caster's 0x00206D10, stubbed).
// PON_FIXTURE boxcast: poke=0x40000100:{0xC2BE0000|0xC2200000|0x41200000|0x42700000|0x43020000} poke=0x40000104:{0xC1F00000|0x42700000|0x43160000} poke=0x40000108:{0xC3160000|0x00000000|0x42F00000|0xC2700000} poke=0x4000010C:0
// PON_FIXTURE boxcast: poke=0x40000110:{0xC2B40000|0xC2200000|0x41F00000|0x42C60000|0xC2F00000} poke=0x40000114:{0xC1F00000|0x41200000|0x437A0000|0x42700000} poke=0x40000118:{0xC33E0000|0x00000000|0x43160000|0xC2700000} poke=0x4000011C:0
// PON_FIXTURE boxcast: poke=0x40000120:{0x00000000|0x3F000000|0x40A00000|0x41A00000|0x42700000} poke=0x40000124:{0x00000000|0x40000000|0x41700000|0x42A00000} poke=0x40000128:{0x00000000|0x3F800000|0x41F00000|0x42B40000} poke=0x4000012C:0
// PON_FIXTURE boxcast: poke=0x40000130:{0|0|0x4F10014C} poke=0x40100100:0x40500100 poke=0x40500104:0x00206D10
// PON_TEST: conv=thiscall this={0x4F000100|0x4F100100|0x4F200100} args=0x40000100,0x40100100 ret=void seeds=320
// PON_TEST: use=mem use=stack use=sweep use=boxcast stub=0x00206D10:f{0.25|0.6|1|1.5|0.1|0.9}
// PON_TEST: execute=0x00208E70 execute=0x00208F00
PON_FUNC(0x0020B8F0) void hk3AxisSweep::castAabb(const hkBpCastAabbInput& input, hkBpCastCollector& collector) const {
    f32 lo[3];
    f32 hi[3];
    u32 L[3];
    u32 H[3];
    {
        hkQuadReal l = input.m_from.m_quad - input.m_halfExtents.m_quad;
        hkQuadReal h = input.m_from.m_quad + input.m_halfExtents.m_quad;
        hkQuadReal ql = (l + m_offsetLow.m_quad) * m_scale.m_quad;
        ql = __builtin_ia32_minps(ql, hkQuadSplat(65531.0f));
        ql = __builtin_ia32_maxps(ql, hkQuadSplat(0.0f));
        ql = ql + hkQuadSplat(65536.0f);
        hkQuadReal qh = (h + m_offsetLow.m_quad) * m_scale.m_quad;
        qh = __builtin_ia32_minps(qh, hkQuadSplat(65531.0f));
        qh = __builtin_ia32_maxps(qh, hkQuadSplat(0.0f));
        qh = qh + hkQuadSplat(65536.0f);
        for (int k = 0; k < 3; k++) {
            lo[k] = l[k];
            hi[k] = h[k];
            L[k] = ((u32)((hkQuadInt)ql)[k] >> 7) & 0xFFFF;
            H[k] = ((u32)((hkQuadInt)qh)[k] >> 7) & 0xFFFF;
        }
    }

    int numNodes = m_nodes.m_size;
    hkLocalArray<hkBpCastByte> byteLocal(numNodes + 16);
    u8* bytes = (u8*)byteLocal.m_data;
    {
        hkBpQuad zero = {0.0f, 0.0f, 0.0f, 0.0f};
        hkBpQuad* p = (hkBpQuad*)bytes;
        for (int i = numNodes >> 4; i >= 0; i--)
            *p++ = zero;
    }

    const hkArray<hkBpEndPoint>* arrays = input.m_aabbCacheInfo;
    if (arrays == 0)
        arrays = axes();
    hkBpEndPoint* curLo[3];
    hkBpEndPoint* curHi[3];
    u32 mask = 1;
    for (int k = 0; k < 3; k++, mask <<= 1) {
        int size = arrays[k].m_size;
        hkBpEndPoint* data = arrays[k].m_data;
        u32 v = L[k];
        u32 vh = H[k];
        hkBpEndPoint* p;
        if (v < data[size >> 1].m_value) {
            hkBpEndPoint* end = data + size - 4;
            p = data + 1;
            while (p < end && !(p[3].m_value > v)) {
                bytes[p[0].m_nodeIndex] ^= (u8)mask;
                bytes[p[1].m_nodeIndex] ^= (u8)mask;
                bytes[p[2].m_nodeIndex] ^= (u8)mask;
                bytes[p[3].m_nodeIndex] ^= (u8)mask;
                p += 4;
            }
            while (p->m_value <= v) {
                bytes[p->m_nodeIndex] ^= (u8)mask;
                p++;
            }
            curLo[k] = p;
            while (p->m_value <= vh) {
                bytes[p->m_nodeIndex] ^= (u8)(((p->m_value & 1) - 1) & mask);
                p++;
            }
            curHi[k] = p;
        } else {
            hkBpEndPoint* lo4 = data + 4;
            p = data + size - 2;
            while (p >= lo4 && p[-3].m_value > vh) {
                bytes[p[0].m_nodeIndex] ^= (u8)mask;
                bytes[p[-1].m_nodeIndex] ^= (u8)mask;
                bytes[p[-2].m_nodeIndex] ^= (u8)mask;
                bytes[p[-3].m_nodeIndex] ^= (u8)mask;
                p -= 4;
            }
            while (p->m_value > vh) {
                bytes[p->m_nodeIndex] ^= (u8)mask;
                p--;
            }
            curHi[k] = p + 1;
            while (p->m_value > v) {
                bytes[p->m_nodeIndex] ^= (u8)(-(p->m_value & 1) & mask);
                p--;
            }
            curLo[k] = p + 1;
        }
    }

    // The nodes the start box overlaps.
    f32 frac = 1.0f;
    {
        const u8* end = bytes + (m_nodes.m_size >> 2) * 4 + 4;
        const hkBpNode* nodes = m_nodes.m_data;
        for (const u8* p = bytes; p < end; p += 4, nodes += 4) {
            if (((((const hkBpWord*)p)[0] + 0x01010101u) & 0x08080808u) == 0)
                continue;
            for (int b = 0; b < 4; b++) {
                if (p[b] == 7 && !(nodes[b].m_handle & 1)) {
                    x87 f = collector.addBroadPhaseHandle((const void*)nodes[b].m_handle, 0);
                    if (!((x87)frac < f))
                        frac = (f32)f;
                }
            }
        }
    }

    hkVector4 dir;
    dir.m_quad = input.m_to.m_quad - input.m_from.m_quad;
    f32 inv[3];
    f32 offLo[3];
    f32 offHi[3];
    s32 step[3];
    u8 flagLo[3];
    u8 flagHi[3];
    for (int k = 0; k < 3; k++) {
        f32 scale = m_scale.m_quad[k];
        x87 d = (x87)dir.m_quad[k] * (x87)scale;
        f32 dq = (f32)d;
        x87 ad = __builtin_fabsl(d);
        if (dq > 0.0f) {
            step[k] = 4;
            flagLo[k] = 0;
            flagHi[k] = 1;
        } else {
            step[k] = -4;
            hkBpEndPoint* c = curLo[k];
            curLo[k] = curHi[k] - 1;
            curHi[k] = c - 1;
            f32 t = lo[k];
            lo[k] = hi[k];
            hi[k] = t;
            flagLo[k] = 1;
            flagHi[k] = 0;
        }
        const x87 eps = (x87)1.1920928955078125e-07f;
        x87 a = ((x87)lo[k] + (x87)m_offsetLow.m_quad[k]) * (x87)scale;
        f32 bf = (f32)(((x87)input.m_to.m_quad[k] + (x87)m_offsetLow.m_quad[k]) * (x87)scale);
        if (!(ad < eps * a) && !(ad < (x87)bf * eps)) {
            x87 iv = (x87)1.0f / (x87)dq;
            inv[k] = (f32)iv;
            offLo[k] = (f32)((((x87)lo[k] + (x87)m_offsetLow.m_quad[k]) * (x87)scale - (x87)m_intersectEpsilon) * iv);
            offHi[k] = (f32)((((x87)hi[k] + (x87)m_offsetLow.m_quad[k]) * (x87)scale - (x87)m_intersectEpsilon) * iv);
        } else {
            inv[k] = 0.0f;
            offLo[k] = -2.0f;
            offHi[k] = -2.0f;
        }
    }
    f32 tLo[3];
    f32 tHi[3];
    for (int k = 0; k < 3; k++)
        tLo[k] = (f32)((x87)(s32)curLo[k]->m_value * (x87)inv[k] - (x87)offLo[k]);
    bytes[0] = 8;   // the sentinel node
    for (int k = 0; k < 3; k++)
        tHi[k] = (f32)((x87)(s32)curHi[k]->m_value * (x87)inv[k] - (x87)offHi[k]);

    int iLo = hk3AxisSweep_firstAxis(tLo);
    int iHi = hk3AxisSweep_firstAxis(tHi);
    for (;;) {
        if (tHi[iHi] < tLo[iLo]) {
            // A leading face enters (reported when inside on all three axes).
            if (tHi[iHi] > frac)
                break;
            for (;;) {
                hkBpEndPoint* ep = curHi[iHi];
                u8 bit = (u8)(((ep->m_value & 1) ^ flagHi[iHi]) << iHi);
                u32 n = ep->m_nodeIndex;
                u8 v = bytes[n] ^ bit;
                bytes[n] = v;
                if (v >= 7) {
                    if (n == 0) {
                        tHi[iHi] = 2.0f;
                        break;
                    }
                    u32 h = m_nodes.m_data[n].m_handle;
                    if (!(h & 1)) {
                        x87 f = collector.addBroadPhaseHandle((const void*)h, 0);
                        if (!((x87)frac < f))
                            frac = (f32)f;
                    }
                }
                hkBpEndPoint* next = (hkBpEndPoint*)((u8*)ep + step[iHi]);
                curHi[iHi] = next;
                if (ep->m_value != next->m_value) {
                    tHi[iHi] = (f32)((x87)(s32)next->m_value * (x87)inv[iHi] - (x87)offHi[iHi]);
                    break;
                }
            }
            iHi = hk3AxisSweep_firstAxis(tHi);
        } else {
            // A trailing face leaves.
            if (tLo[iLo] > frac)
                break;
            u8 flag = flagLo[iLo];
            for (;;) {
                hkBpEndPoint* ep = curLo[iLo];
                u8 bit = (u8)(((ep->m_value & 1) ^ flag) << iLo);
                u32 n = ep->m_nodeIndex;
                u8 v = bytes[n] ^ bit;
                bytes[n] = v;
                if (v > 8) {
                    tLo[iLo] = 2.0f;
                    break;
                }
                hkBpEndPoint* next = (hkBpEndPoint*)((u8*)ep + step[iLo]);
                curLo[iLo] = next;
                if (ep->m_value != next->m_value) {
                    tLo[iLo] = (f32)((x87)(s32)next->m_value * (x87)inv[iLo] - (x87)offLo[iLo]);
                    break;
                }
            }
            iLo = hk3AxisSweep_firstAxis(tLo);
        }
    }
}
