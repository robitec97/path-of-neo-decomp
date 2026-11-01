// hk3AxisSweep.cpp - Havok library: the 3-axis sweep broad phase
// (0x00206F90-0x0020CC1F). See hk3AxisSweep.h.
//
// Reconstructed so far: the factory, constructor, destructors and the end
// point arrays' out-of-line constructor; the 15 query/update slots and their
// helpers are not reconstructed yet (docs/findings/hk3AxisSweep.md).
#include "havok/hkcollide/broadphase/hk3AxisSweep.h"

// Placement new (MSVC tests the result before the constructor).
inline void* operator new(unsigned int, void* p) throw() {
    return p;
}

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

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "extents": the world's AABB (0x40000100 min, 0x40200100 max), w 0.
// PON_FIXTURE extents: poke=0x40000100:{0xC2C80000|0xC4FA0000} poke=0x40000104:0xC2480000
// PON_FIXTURE extents: poke=0x40000108:{0xC3480000|0x3F800000} poke=0x4000010C:0
// PON_FIXTURE extents: poke=0x40200100:{0x42C80000|0x44FA0000} poke=0x40200104:0x43960000
// PON_FIXTURE extents: poke=0x40200108:{0x43480000|0x41200000} poke=0x4020010C:0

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
