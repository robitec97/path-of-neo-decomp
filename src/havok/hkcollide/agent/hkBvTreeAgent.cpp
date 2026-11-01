// hkBvTreeAgent.cpp - Havok library (hkcollide): the bounding volume tree agent
// (0x001950E0-0x001975AC), see hkBvTreeAgent.h. Timers "LtBvTree",
// "StNarrowPhase" (0x002B0E48, 0x002B0E38); vftable 0x002B0E5C (symmetric) at
// the end of this object's .rdata, the base vftable 0x002B0A5C with the
// earlier object that kept its destructors.
//
// getPenetrations (0x00196B10) and staticGetPenetrations (0x00196D30) were
// compiled without optimisation: they call the out-of-line copies of hkBool's
// constructor and operator bool, the collector's early-out getter, the tree's
// collection getter, hkVector4's constructor and hkMemory::getInstance. Those
// calls are written out here.
#define HK_EMIT_BVTREE_AGENT_COPIES
#include "havok/hkcollide/agent/hkBvTreeAgent.h"

extern const char g_hkTimerBvTree_002B0E48[];       // "LtBvTree"
extern const char g_hkTimerNarrowPhase_002B0E38[];  // "StNarrowPhase"
extern const char g_hkTimerListEnd_002B0D44[];      // "lt"
PON_REF(0x002B0E48, &g_hkTimerBvTree_002B0E48);
PON_REF(0x002B0E38, &g_hkTimerNarrowPhase_002B0E38);
PON_REF(0x002B0D44, &g_hkTimerListEnd_002B0D44);

// Whether an update may keep the children while A stays in the cached box
// (set by 0x001950E0; the game switches it off), and which list update is used
// (in place, or sorted into a new list).
extern u8 g_hkBvTreeAgentUseAabbCaching_002E4780;
PON_REF(0x002E4780, &g_hkBvTreeAgentUseAabbCaching_002E4780);
extern u8 g_hkBvTreeAgentUpdateInPlace_0037B21D;
PON_REF(0x0037B21D, &g_hkBvTreeAgentUpdateInPlace_0037B21D);

// The agent that does nothing (another file).
hkCollisionAgent* hkGetNullAgent_0019CD10();
PON_REF(0x0019CD10, &hkGetNullAgent_0019CD10);

PON_REF(0x00117B81, &hkBvTreeShapeAgentView::getShapeCollection);
PON_REF(0x00195130, &hkBvTreeAgent_createChildAgent);

// Out-of-line copies of inline helpers that the unoptimised functions call.
void* __thiscall hkBool_construct_000B4CE8(void* self, bool value);
bool __thiscall hkBool_toBool_000FA317(const void* self);
hkBool* __thiscall hkCdBodyPairCollector_getEarlyOut_00192CE0(const hkCdBodyPairCollector* self, hkBool* result);
void* __thiscall hkVector4_construct_000FA33B(void* self);
hkMemory* hkMemory_getInstance_000FA31F();
PON_REF(0x000B4CE8, &hkBool_construct_000B4CE8);
PON_REF(0x000FA317, &hkBool_toBool_000FA317);
PON_REF(0x00192CE0, &hkCdBodyPairCollector_getEarlyOut_00192CE0);
PON_REF(0x000FA33B, &hkVector4_construct_000FA33B);
PON_REF(0x000FA31F, &hkMemory_getInstance_000FA31F);

// A buffer a collection may build a child shape in.
struct __attribute__((aligned(16))) hkBvTreeShapeBuffer {
    u8 m_data[256];
};

// The keys of the overlapping children: an array with room for 128.
struct hkBvTreeHits {
    hkArray<u32> m_array;
    u32 m_storage[128];
};

// The memory manager's stack area (fields +0x08 / +0x0C / +0x14, slots 9 / 10).
class hkMemoryStackView {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void* allocateStack(int nbytes);             // slot 9 (+0x24): when the area is too small
    virtual void deallocateStack(void* p, int nbytes);   // slot 10 (+0x28)

    u32 m_04;
    u8* m_stackTop;      // 0x08: the next free byte
    int m_stackLeft;     // 0x0C: bytes left
    u32 m_10;
    void* m_stackLast;   // 0x14
};
static inline hkMemoryStackView* hkMemoryStack() {
    return (hkMemoryStackView*)g_hkMemory_0037B1A0;
}

// A temporary array of partners in the memory manager's stack area
// (hkLocalArray-like; out-of-line copies 0x00195420 / 0x001954C0).
struct hkBvTreeAgentPartnerLocalArray {
    hkArray<hkBvTreeAgentPartner> m_array;   // 0x00
    void* m_localMemory;                     // 0x0C
    int m_initialCapacity;                   // 0x10
    hkBvTreeAgentPartnerLocalArray(int n);
    ~hkBvTreeAgentPartnerLocalArray();
};
PON_SIZE(hkBvTreeAgentPartnerLocalArray, 0x14);

// The keys sorted increasingly (unsigned), Havok's recursive quick sort; the
// last argument is the (empty) comparison object, passed on unread.
void hkBvTree_quickSortKeys(u32* keys, int lo, int hi, u32 less);

static inline void hkBvTree_timer(const char* name) {
    char* p = g_hkMonitorStreamCurrent_003969DC;
    *(const char**)p = name;
    *(u32*)(p + 4) = (u32)__builtin_ia32_rdtsc();
    g_hkMonitorStreamCurrent_003969DC = p + 12;
}
static inline bool hkBvTree_timerRoom() {
    return g_hkMonitorStreamCurrent_003969DC < g_hkMonitorStreamEnd_003969E0;
}

// ---- test fixtures --------------------------------------------------------------
// "mem": the memory manager is the pool allocator (real vftable) with a stack
// area at 0x4D500000 (large or small, the last block one of two).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_FIXTURE mem: poke=0x4E000008:0x4D500000 poke=0x4E00000C:{0x1000|0x10|0x30} poke=0x4E000014:{0|0x4D500000|0x4D500100}
// "timer": a monitor stream with room for the entries (or none).
// PON_FIXTURE timer: poke=0x003969DC:0x4C000000 poke=0x003969E0:{0x4C000100|0x4C000000|0x4C00000C}
// "tree": body A (0x40000100) holds a shape with a getAabb stub; body B
// (0x40100100) the tree 0x4B300000 whose queryAabb stub reports 0-4 keys at
// 0x4D400000 (owned or not), its collection 0x4B400000 returns children
// 0x4B100000 / 0x4B200000. Types per call 1 or 2. The input (0x40200100): the
// dispatcher 0x4E800000 (distinct stubs for the type pairs 1/2) and the filter
// 0x4C900000 (true or false per call).
// PON_FIXTURE tree: poke=0x40000100:0x4B000000 poke=0x40000104:{0x10002|7} poke=0x40000108:0x4B900000
// PON_FIXTURE tree: poke=0x4B000000:0x4A630000 poke=0x4A630014:0x0019A0A0 poke=0x4A630018:0x5A630018
// PON_FIXTURE tree: poke=0x40100100:0x4B300000 poke=0x40100104:{3|0x20001} poke=0x40100108:0x4BA00000
// PON_FIXTURE tree: poke=0x4B300000:0x4A680000 poke=0x4A680030:0x5A680030 poke=0x4B30000C:0x4B400000
// PON_FIXTURE tree: poke=0x4B400000:0x4A670000 poke=0x4A670034:0x5A630034
// PON_FIXTURE tree: poke=0x4B100000:0x4A630000 poke=0x4B200000:0x4A630000
// PON_FIXTURE tree: stub=0x0019A0A0:{1|2}/{2|1|2}/{1|2} stub=0x5A630034:{0x4B100000|0x4B200000}/{0x4B200000|0x4B100000}
// PON_FIXTURE tree: out=0x5A680030:1@0:0x4D400000 out=0x5A680030:1@4:{0|1|2|3|4} out=0x5A680030:1@8:{0x80000080|4|0x80000080}
// PON_FIXTURE tree: poke=0x4D400000:{0x30|0x10} poke=0x4D400004:{0x10|0x20} poke=0x4D400008:{0x20|0x40} poke=0x4D40000C:{0x40|0x30}
// PON_FIXTURE tree: poke=0x40200100:0x4E800000 poke=0x40200104:0x4C900000 poke=0x4C900000:0x4A660000
// PON_FIXTURE tree: poke=0x4A660000:0x5A660000 stub=0x5A660000:{0x4CA00004|0x4CA00000}/{0x4CA00000|0x4CA00004}/{0x4CA00004|0x4CA00000}
// PON_FIXTURE tree: poke=0x4CA00000:0 poke=0x4CA00004:1
// PON_FIXTURE tree: poke=0x4E800210:0x5A640000 poke=0x4E800214:0x5A640010 poke=0x4E800290:0x5A640020 poke=0x4E800294:0x5A640030
// PON_FIXTURE tree: poke=0x4E801210:0x5A640004 poke=0x4E801214:0x5A640014 poke=0x4E801290:0x5A640024 poke=0x4E801294:0x5A640034
// PON_FIXTURE tree: poke=0x4E802210:0x5A640008 poke=0x4E802214:0x5A640018 poke=0x4E802290:0x5A640028 poke=0x4E802294:0x5A640038
// PON_FIXTURE tree: poke=0x4E803210:0x5A64000C poke=0x4E803214:0x5A64001C poke=0x4E803290:0x5A64002C poke=0x4E803294:0x5A64003C
// PON_FIXTURE tree: stub=0x5A640000:0x4C200000 stub=0x5A640010:0x4C100000 stub=0x5A640020:0x4C200000 stub=0x5A640030:0x4C100000
// PON_FIXTURE tree: stub=0x0019CD10:0x4C300000 stub=0x5A690000:{0x4C100000|0x4C200000}
// "partners": the agent under test (0x4F000100) holds 0-3 partners (keys
// 0x10 / 0x20 / 0x30, agents with stub vftables or the null agent) at
// 0x4D300000 (owned or not) and a cached box.
// PON_FIXTURE partners: poke=0x4F000100:0x4A650000 poke=0x4A650000:0x5A650000 poke=0x4F000108:0x4C800000
// PON_FIXTURE partners: poke=0x4F00010C:0x4D300000 poke=0x4F000110:{0|1|3|2} poke=0x4F000114:{4|0x80000004|3|2}
// PON_FIXTURE partners: poke=0x4D300000:0x10 poke=0x4D300008:{0x4C100000|0x4C300000} poke=0x4D30000C:0x20
// PON_FIXTURE partners: poke=0x4D300014:{0x4C200000|0x4C300000} poke=0x4D300018:0x30 poke=0x4D300020:0x4C100000
// PON_FIXTURE partners: poke=0x4C100000:0x4A620000 poke=0x4C200000:0x4A620000 poke=0x4C300000:0x4A620000
// PON_FIXTURE partners: poke=0x4A620004:0x5A620004 poke=0x4A620008:0x5A620008 poke=0x4A62000C:0x5A62000C
// PON_FIXTURE partners: poke=0x4A620010:0x5A620010 poke=0x4A620014:0x5A620014 poke=0x4A62001C:0x5A62001C
// "box": the shape's box (the getAabb stub's output) and the cached box: equal,
// within or beyond the tolerance (0.1 / 0.05), NaN.
// PON_FIXTURE box: poke=0x40200108:{0x3DCCCCCD|0x3D4CCCCD}
// PON_FIXTURE box: out=0x5A630018:2@0:{0x3F800000|0x3F8CCCCD|0x40000000} out=0x5A630018:2@4:{0|0x3DCCCCCD|0}
// PON_FIXTURE box: out=0x5A630018:2@8:{0xBF800000|0xBF800000|0x7FC00000} out=0x5A630018:2@0x10:{0x40000000|0x40000000|0x40400000}
// PON_FIXTURE box: out=0x5A630018:2@0x14:{0x3F800000|0x3F99999A|0x3F800000} out=0x5A630018:2@0x18:{0|0|0x3D4CCCCD}
// PON_FIXTURE box: poke=0x4F000120:0x3F800000 poke=0x4F000124:0 poke=0x4F000128:0xBF800000 poke=0x4F00012C:{0|0x7FC00000}
// PON_FIXTURE box: poke=0x4F000130:0x40000000 poke=0x4F000134:0x3F800000 poke=0x4F000138:0 poke=0x4F00013C:{0|0x41200000}
// PON_FIXTURE box: poke=0x002E4780:{1|1|0} poke=0x0037B21D:{0|1}
// "bodyArgs": bodies built on the stack and passed on.
// PON_FIXTURE bodyArgs: deref=0x5A620004:1:16 deref=0x5A620008:1:16 deref=0x5A62000C:1:16 deref=0x5A620010:1:16 deref=0x5A62001C:1:16
// PON_FIXTURE bodyArgs: deref=0x5A640004:1:16 deref=0x5A640008:1:16 deref=0x5A64000C:1:16 deref=0x5A640014:1:16
// PON_FIXTURE bodyArgs: deref=0x5A640018:1:16 deref=0x5A64001C:1:16 deref=0x5A640024:1:16 deref=0x5A640028:1:16
// PON_FIXTURE bodyArgs: deref=0x5A64002C:1:16 deref=0x5A640034:1:16 deref=0x5A640038:1:16 deref=0x5A64003C:1:16
// PON_FIXTURE bodyArgs: deref=0x5A660000:3:16 deref=0x5A690000:1:16

// ---- small functions -----------------------------------------------------------------------
// PON_TEST: args={0|1|0x101|0x200} ret=void
PON_FUNC(0x001950E0) void hkBvTreeAgent::setUseAabbCaching(bool enable) {
    g_hkBvTreeAgentUseAabbCaching_002E4780 = enable;
}

// Slot 5: cleans up the children's agents and deletes this one.
// PON_TEST: conv=thiscall ret=void use=partners
PON_FUNC(0x001950F0) void hkBvTreeAgent::cleanup() {
    hkBvTreeAgentPartner* p = m_collisionPartners.m_data;
    hkBvTreeAgentPartner* end = p + m_collisionPartners.m_size;
    for (; p != end; p++) {
        if (p->m_agent)
            p->m_agent->cleanup();
    }
    delete this;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=tree deref=0x5A640000:0:16
// PON_TEST: poke=0x40100100:0x4B100000
PON_FUNC(0x00195130) hkCollisionAgent* hkBvTreeAgent_createChildAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                      const hkCollisionInput& input, hkContactMgr* mgr) {
    hkCollisionDispatcher* dispatcher = hkInputDispatcher(input);
    int typeA = hkShapeTypeOf(bodyA.m_shape);
    int typeB = hkShapeTypeOf(bodyB.m_shape);
    return dispatcher->m_createFuncs[typeA][typeB](bodyA, bodyB, input, mgr);
}

// A's box in B's space, grown by the path of the cast (+0x10 of the input,
// rotated into B's space): its negative part extends the minimum, its positive
// part the maximum.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=tree use=box seeds=64
// PON_TEST: poke=0x40200110:{0x3F800000|0xBF000000|0} poke=0x40200114:{0|0x40000000|0x7FC00000}
// PON_TEST: poke=0x40200118:{0xC0400000|0x3DCCCCCD|0x80000000} poke=0x4020011C:{0|0x3F800000}
// PON_TEST: out=0x001B6AF0:ecx@0:{0x3F800000|0xBF000000|0} out=0x001B6AF0:ecx@4:{0|0x40000000|0x7FC00000}
// PON_TEST: out=0x001B6AF0:ecx@8:{0xC0400000|0x3DCCCCCD|0x80000000} out=0x001B6AF0:ecx@0xC:{0|0x3F800000|0xFF800000}
// PON_TEST: out=0x5A630018:2@0xC:{0|0x3F800000} out=0x5A630018:2@0x1C:{0|0xBF800000}
PON_FUNC(0x00195180) void hkBvTreeAgent::calcAabbLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                            const hkCollisionInput& input, hkAabb& aabbOut) {
    hkTransform aInB;
    aInB.setMulInverseMul(bodyB.getTransform(), bodyA.getTransform());
    const_cast<hkShape*>(bodyA.m_shape)->getAabb(aInB, input.m_tolerance, aabbOut);
    const hkLinearCastCollisionInput& in = (const hkLinearCastCollisionInput&)input;
    hkVector4 path;
    path.setRotatedInverseDir(hkGetRotation(bodyB.getTransform()), in.m_path);
    hkQuadReal zero = {0.0f, 0.0f, 0.0f, 0.0f};
    aabbOut.m_min.m_quad = aabbOut.m_min.m_quad + __builtin_ia32_minps(zero, path.m_quad);
    aabbOut.m_max.m_quad = aabbOut.m_max.m_quad + __builtin_ia32_maxps(zero, path.m_quad);
}

// A's box in B's space, grown by the tolerance.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=tree
PON_FUNC(0x00195200) void hkBvTreeAgent::calcAabb(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                  const hkCollisionInput& input, hkAabb& aabbOut) {
    hkTransform aInB;
    aInB.setMulInverseMul(bodyB.getTransform(), bodyA.getTransform());
    const_cast<hkShape*>(bodyA.m_shape)->getAabb(aInB, input.m_tolerance, aabbOut);
}

// Slot 7: the filter is asked again for every child; an agent is made where
// the null agent stood, told about the change otherwise, and replaced by the
// null agent for a refused child.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void use=tree use=partners use=bodyArgs seeds=96
PON_FUNC(0x00195250) void hkBvTreeAgent::vf07(int bodyA_, int bodyB_, int input_) {
    const hkCdBody& bodyA = *(const hkCdBody*)bodyA_;
    const hkCdBody& bodyB = *(const hkCdBody*)bodyB_;
    const hkCollisionInput& input = *(const hkCollisionInput*)input_;
    hkShapeCollectionAgentView* collection = ((const hkBvTreeShapeAgentView*)bodyB.m_shape)->getShapeCollectionInline();
    hkBvTreeShapeBuffer buffer;
    for (int i = 0; i < m_collisionPartners.m_size; i++) {
        hkCdBody body;
        body.m_shape = collection->getChildShape(m_collisionPartners.m_data[i].m_key, &buffer);
        body.m_parent = &bodyB;
        body.m_motion = bodyB.m_motion;
        body.m_shapeKey = m_collisionPartners.m_data[i].m_key;
        hkBool enabled;
        if (hkInputFilter(input)
                ->isCollisionEnabled(&enabled, input, bodyA, bodyB, collection, m_collisionPartners.m_data[i].m_key)
                ->m_bool) {
            hkCollisionAgent* agent = m_collisionPartners.m_data[i].m_agent;
            if (agent == hkGetNullAgent_0019CD10()) {
                hkContactMgr* mgr = m_contactMgr;
                hkCollisionDispatcher* dispatcher = hkInputDispatcher(input);
                int typeA = hkShapeTypeOf(bodyA.m_shape);
                int typeB = hkShapeTypeOf(body.m_shape);
                hkAgentCreateFunc create = dispatcher->m_createFuncs[typeA][typeB];
                hkBvTreeAgentPartner& partner = m_collisionPartners.m_data[i];
                partner.m_agent = create(bodyA, body, input, mgr);
            } else {
                agent->vf07(bodyA_, (int)&body, input_);
            }
        } else {
            hkCollisionAgent* agent = m_collisionPartners.m_data[i].m_agent;
            if (agent != hkGetNullAgent_0019CD10()) {
                agent->cleanup();
                hkBvTreeAgentPartner& partner = m_collisionPartners.m_data[i];
                partner.m_agent = hkGetNullAgent_0019CD10();
            }
        }
    }
}

// PON_TEST: args=ptr,{0|1|2},{3|5|4},int ret=void seeds=64 argmask=0x001953A0:3:0
// PON_TEST: poke=0x40000100:{0x30|5} poke=0x40000104:{0x10|0x40} poke=0x40000108:{0x20|0x10}
// PON_TEST: poke=0x4000010C:{0x40|0x20} poke=0x40000110:{0x10|0xFFFFFFFF} poke=0x40000114:{0x50|0x10}
PON_FUNC(0x001953A0) void hkBvTree_quickSortKeys(u32* keys, int lo, int hi, u32 less) {
    int i, j;
    do {
        u32 pivot = keys[(lo + hi) >> 1];
        i = lo;
        j = hi;
        do {
            while (keys[i] < pivot)
                i++;
            while (pivot < keys[j])
                j--;
            if (j < i)
                break;
            if (j != i) {
                u32 t = keys[j];
                keys[j] = keys[i];
                keys[i] = t;
            }
            j--;
            i++;
        } while (i <= j);
        if (lo < j)
            hkBvTree_quickSortKeys(keys, lo, j, less);
        lo = i;
    } while (i < hi);
}

// PON_TEST: conv=thiscall args={0|1|3|8} ret=ptr use=mem
PON_FUNC(0x00195420) hkBvTreeAgentPartnerLocalArray::hkBvTreeAgentPartnerLocalArray(int n) {
    m_array.m_data = 0;
    m_array.m_size = 0;
    m_array.m_capacityAndFlags = 0x80000000;
    hkMemoryStackView* memory = hkMemoryStack();
    int nbytes = (n * (int)sizeof(hkBvTreeAgentPartner) + 15) & ~15;
    void* p;
    if (nbytes > memory->m_stackLeft) {
        p = memory->allocateStack(nbytes);
    } else {
        p = memory->m_stackTop;
        memory->m_stackTop = (u8*)p + nbytes;
        memory->m_stackLeft -= nbytes;
    }
    m_array.m_capacityAndFlags = n | 0x80000000;
    m_initialCapacity = n;
    m_array.m_data = (hkBvTreeAgentPartner*)p;
    m_localMemory = p;
}

// PON_TEST: conv=thiscall ret=void use=mem poke=0x4F000110:{0|1|3|8} poke=0x4F00010C:{0x4D500000|0x4D500100}
// PON_TEST: poke=0x4F000108:{0x80000003|3|0x10}
PON_FUNC(0x001954C0) hkBvTreeAgentPartnerLocalArray::~hkBvTreeAgentPartnerLocalArray() {
    int nbytes = (m_initialCapacity * (int)sizeof(hkBvTreeAgentPartner) + 15) & ~15;
    hkMemoryStackView* memory = hkMemoryStack();
    if (nbytes != 0 && (m_localMemory == memory->m_stackLast || memory->m_stackLast == 0)) {
        memory->deallocateStack(m_localMemory, nbytes);
    } else {
        memory->m_stackTop -= nbytes;
        memory->m_stackLeft += nbytes;
    }
    if ((s32)m_array.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(m_array.m_data,
                                             (m_array.m_capacityAndFlags & 0x7FFFFFFF) * sizeof(hkBvTreeAgentPartner),
                                             HK_MEMCLASS_ARRAY);
}
// 0x00195570 is the out-of-line copy of the inline constructor:
// config/generated_functions.d/hkBvTreeAgent.tsv.

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem
PON_FUNC(0x001955C0) hkCollisionAgent* hkBvTreeAgent::createAgent(const hkCdBody&, const hkCdBody&,
                                                                  const hkCollisionInput&, hkContactMgr* mgr) {
    return new hkBvTreeAgent(mgr);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void
PON_FUNC(0x00195620) void hkSymmetricAgent<hkBvTreeAgent>::vf07(int bodyA, int bodyB, int input) {
    hkBvTreeAgent::vf07(bodyB, bodyA, input);
}

// ---- the children list -----------------------------------------------------------------------
// The new child `key` (body is the child body to fill): an agent through
// createFunc where the filter accepts the pair, else the null agent.
static inline hkCollisionAgent* hkBvTree_newChildAgent(u32 key, const u32* keyRef,
                                                      hkShapeCollectionAgentView* collection, hkCdBody& body,
                                                      const hkCdBody& bodyA, const hkCollisionInput& input,
                                                      hkAgentCreateFunc createFunc, hkContactMgr* mgr,
                                                      hkBvTreeShapeBuffer& buffer) {
    body.m_shape = collection->getChildShape(key, &buffer);
    body.m_shapeKey = key;
    hkBool enabled;
    if (hkInputFilter(input)->isCollisionEnabled(&enabled, input, bodyA, body, collection, *keyRef)->m_bool)
        return createFunc(bodyA, body, input, mgr);
    return hkGetNullAgent_0019CD10();
}

// Update in place (hits in any order): partners whose key is not among the
// hits are cleaned up and removed, then a partner is inserted for every hit
// without one, at the hit's index.
static inline void hkBvTree_updateInPlace(hkBvTreeAgent* agent, hkBvTreeHits& hits,
                                          hkShapeCollectionAgentView* collection, hkCdBody& body,
                                          const hkCdBody& bodyA, const hkCollisionInput& input,
                                          hkAgentCreateFunc createFunc, hkBvTreeShapeBuffer& buffer) {
    hkContactMgr* mgr = agent->m_contactMgr;
    hkArray<hkBvTreeAgentPartner>& partners = agent->m_collisionPartners;
    hkBvTreeAgentPartner* p = partners.m_data;
    hkBvTreeAgentPartner* end = p + partners.m_size;
    u32* hitsBegin = hits.m_array.m_data;
    u32* hitsEnd = hitsBegin + hits.m_array.m_size;
    u32* h = hitsBegin;
    for (; p != end; p++) {
        if (h != hitsEnd && p->m_key == *h) {
            h++;
            continue;
        }
        u32* f = hitsBegin;
        for (; f != hitsEnd; f++) {
            if (p->m_key == *f)
                break;
        }
        if (f != hitsEnd) {
            h = f + 1;
            continue;
        }
        h = f;
        p->m_agent->cleanup();
        partners.m_size--;
        int index = (int)(p - partners.m_data);
        for (int i = index; i < partners.m_size; i++)
            partners.m_data[i] = partners.m_data[i + 1];
        p--;
        end--;
        hitsBegin = hits.m_array.m_data;
    }
    if (hits.m_array.m_size == partners.m_size)
        return;
    p = partners.m_data;
    end = p + partners.m_size;
    hitsBegin = hits.m_array.m_data;
    hitsEnd = hitsBegin + hits.m_array.m_size;
    for (h = hitsBegin; h != hitsEnd; h++, p++) {
        if (p != end && p->m_key == *h)
            continue;
        int index = (int)(h - hitsBegin);
        int size = partners.m_size;
        int newSize = size + 1;
        int moveCount = size - index;
        int capacity = partners.m_capacityAndFlags & 0x7FFFFFFF;
        if (capacity < newSize) {
            int doubled = capacity + capacity;
            hkArrayUtil::reserve(&partners, newSize < doubled ? doubled : newSize, sizeof(hkBvTreeAgentPartner));
        }
        hkBvTreeAgentPartner* slot = partners.m_data + index;
        for (int k = moveCount; k > 0; k--)
            slot[k] = slot[k - 1];
        partners.m_size = newSize;
        slot = partners.m_data + index;
        hkCollisionAgent* child = hkBvTree_newChildAgent(*h, h, collection, body, bodyA, input, createFunc, mgr, buffer);
        slot->m_agent = child;
        slot->m_key = *h;
        p = slot;
        end = partners.m_data + partners.m_size;
        hitsBegin = hits.m_array.m_data;
    }
}

// Sorted update: the hits are sorted and merged with the (sorted) partners
// into a temporary list (kept partners, new agents, old ones cleaned up),
// which then replaces the partners.
static inline void hkBvTree_updateSorted(hkBvTreeAgent* agent, hkBvTreeHits& hits,
                                         hkShapeCollectionAgentView* collection, hkCdBody& body,
                                         const hkCdBody& bodyA, const hkCollisionInput& input,
                                         hkAgentCreateFunc createFunc, hkBvTreeShapeBuffer& buffer) {
    int n = hits.m_array.m_size;
    if (n > 1)
        hkBvTree_quickSortKeys(hits.m_array.m_data, 0, n - 1, 0);
    hkContactMgr* mgr = agent->m_contactMgr;
    hkBvTreeAgentPartner* old = agent->m_collisionPartners.m_data;
    hkBvTreeAgentPartner* oldEnd = old + agent->m_collisionPartners.m_size;
    u32* h = hits.m_array.m_data;
    u32* hitsEnd = h + n;
    hkBvTreeAgentPartnerLocalArray newPartners(n);
    int capacity = newPartners.m_array.m_capacityAndFlags & 0x7FFFFFFF;
    if (capacity < n) {
        int doubled = capacity + capacity;
        hkArrayUtil::reserve(&newPartners.m_array, n < doubled ? doubled : n, sizeof(hkBvTreeAgentPartner));
    }
    newPartners.m_array.m_size = n;
    hkBvTreeAgentPartner* q = newPartners.m_array.m_data;
    while (old != oldEnd) {
        if (h == hitsEnd) {
            for (; old != oldEnd; old++) {
                if (old->m_agent)
                    old->m_agent->cleanup();
            }
            break;
        }
        u32 key = *h;
        if (key == old->m_key) {
            *q = *old;
            q++;
            old++;
            h++;
        } else if (key < old->m_key) {
            hkCollisionAgent* child = hkBvTree_newChildAgent(key, h, collection, body, bodyA, input, createFunc, mgr, buffer);
            q->m_agent = child;
            q->m_key = *h;
            q++;
            h++;
        } else {
            if (old->m_agent)
                old->m_agent->cleanup();
            old++;
        }
    }
    for (; h != hitsEnd; h++, q++) {
        hkCollisionAgent* child = hkBvTree_newChildAgent(*h, h, collection, body, bodyA, input, createFunc, mgr, buffer);
        q->m_agent = child;
        q->m_key = *h;
    }
    hkArray<hkBvTreeAgentPartner>& partners = agent->m_collisionPartners;
    int count = newPartners.m_array.m_size;
    u32 flags = partners.m_capacityAndFlags;
    if ((int)(flags & 0x7FFFFFFF) < count) {
        if ((s32)flags >= 0)
            g_hkMemory_0037B1A0->deallocateChunk(partners.m_data, (flags & 0x7FFFFFFF) * sizeof(hkBvTreeAgentPartner),
                                                 HK_MEMCLASS_ARRAY);
        partners.m_data = (hkBvTreeAgentPartner*)g_hkMemory_0037B1A0->allocateChunk(
            count * sizeof(hkBvTreeAgentPartner), HK_MEMCLASS_ARRAY);
        partners.m_capacityAndFlags = count;
    }
    hkBvTreeAgentPartner* dst = partners.m_data;
    partners.m_size = count;
    hkBvTreeAgentPartner* src = newPartners.m_array.m_data;
    for (int i = count; i > 0; i--)
        *dst++ = *src++;
}

static inline void hkBvTree_freeHits(hkBvTreeHits& hits) {
    if ((s32)hits.m_array.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(hits.m_array.m_data, (hits.m_array.m_capacityAndFlags & 0x7FFFFFFF) * 4,
                                             HK_MEMCLASS_ARRAY);
}

// PON_FIXTURE update: use=tree use=partners use=box use=mem seeds=192 argmask=0x001953A0:3:0xFF
// PON_FIXTURE update: deref=0x5A680030:0:0x20 deref=0x5A690000:1:16 deref=0x5A660000:3:16
// PON_FIXTURE update: stub=0x00195420:this out=0x00195420:ecx@0:0x4D600000 out=0x00195420:ecx@8:{0x80000004|0x80000001}
// PON_FIXTURE update: poke=0x4D600000:0x11 poke=0x4D60000C:0x22

// The children list for queries at the current positions (bodyB is the tree):
// with caching on, nothing changes while A's box stays within half the
// tolerance of the cached one on every axis.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,0x5A690000 ret=void use=update
PON_FUNC(0x00195640) void hkBvTreeAgent::prepareCollisionPartnersProcess(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                       const hkCollisionInput& input,
                                                                       hkAgentCreateFunc createFunc) {
    hkTransform aInB;
    aInB.setMulInverseMul(bodyB.getTransform(), bodyA.getTransform());
    f32 halfTolerance = (f32)((x87)input.m_tolerance * g_hkHalfF_0027EADC);
    hkAabb aabb;
    const_cast<hkShape*>(bodyA.m_shape)->getAabb(aInB, (f32)((x87)halfTolerance + input.m_tolerance), aabb);
    if (g_hkBvTreeAgentUseAabbCaching_002E4780) {
        hkQuadReal tolerance = hkQuadSplat(halfTolerance);
        hkQuadReal maxDiff = hkQuadAbs(m_cachedAabb.m_max.m_quad - aabb.m_max.m_quad);
        if ((hkQuadSignMask((hkQuadReal)(tolerance < maxDiff)) & 7) == 0) {
            hkQuadReal minDiff = hkQuadAbs(m_cachedAabb.m_min.m_quad - aabb.m_min.m_quad);
            if ((hkQuadSignMask((hkQuadReal)(tolerance < minDiff)) & 7) == 0)
                return;
        }
    }
    m_cachedAabb.m_min.m_quad = aabb.m_min.m_quad;
    m_cachedAabb.m_max.m_quad = aabb.m_max.m_quad;
    hkBvTreeHits hits;
    hits.m_array.m_data = hits.m_storage;
    hits.m_array.m_size = 0;
    hits.m_array.m_capacityAndFlags = 0x80000080;
    hkBvTreeShapeAgentView* tree = (hkBvTreeShapeAgentView*)bodyB.m_shape;
    tree->queryAabb(aabb, hits.m_array);
    hkShapeCollectionAgentView* collection = tree->getShapeCollectionInline();
    hkBvTreeShapeBuffer buffer;
    hkCdBody body;
    body.m_parent = &bodyB;
    body.m_motion = bodyB.m_motion;
    if (g_hkBvTreeAgentUpdateInPlace_0037B21D)
        hkBvTree_updateInPlace(this, hits, collection, body, bodyA, input, createFunc, buffer);
    else
        hkBvTree_updateSorted(this, hits, collection, body, bodyA, input, createFunc, buffer);
    hkBvTree_freeHits(hits);
}

// The children list for a linear cast: A's box grown along the path, always
// rebuilt (the hits are sorted first). The child bodies take A's motion and A
// as their parent (as in the original).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,0x5A690000 ret=void use=update stub=0x00195180:0
// PON_TEST: out=0x00195180:3@0:{0x3F800000|0} out=0x00195180:3@4:{0|0x40000000} out=0x00195180:3@0x10:{0x40000000|0x41200000}
PON_FUNC(0x00195D30) void hkBvTreeAgent::prepareCollisionPartnersLinearCast(const hkCdBody& bodyA,
                                                                          const hkCdBody& bodyB,
                                                                          const hkCollisionInput& input,
                                                                          hkAgentCreateFunc createFunc) {
    hkAabb aabb;
    calcAabbLinearCast(bodyA, bodyB, input, aabb);
    m_cachedAabb.m_min.m_quad = aabb.m_min.m_quad;
    m_cachedAabb.m_max.m_quad = aabb.m_max.m_quad;
    hkBvTreeHits hits;
    hits.m_array.m_data = hits.m_storage;
    hits.m_array.m_size = 0;
    hits.m_array.m_capacityAndFlags = 0x80000080;
    hkBvTreeShapeAgentView* tree = (hkBvTreeShapeAgentView*)bodyB.m_shape;
    tree->queryAabb(aabb, hits.m_array);
    int n = hits.m_array.m_size;
    hkShapeCollectionAgentView* collection = tree->getShapeCollectionInline();
    if (n > 1)
        hkBvTree_quickSortKeys(hits.m_array.m_data, 0, n - 1, 0);
    hkBvTreeShapeBuffer buffer;
    hkCdBody body;
    body.m_motion = bodyA.m_motion;
    body.m_parent = &bodyA;
    if (g_hkBvTreeAgentUpdateInPlace_0037B21D)
        hkBvTree_updateInPlace(this, hits, collection, body, bodyA, input, createFunc, buffer);
    else
        hkBvTree_updateSorted(this, hits, collection, body, bodyA, input, createFunc, buffer);
    hkBvTree_freeHits(hits);
}

// ---- the agent's queries ---------------------------------------------------------------------
// The partners' agents after an update, each with its child of the tree.
// PON_FIXTURE query: use=timer use=tree use=partners use=bodyArgs seeds=96

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=query
PON_FUNC(0x001963B0) void hkBvTreeAgent::processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                          const hkCollisionInput& input,
                                                          hkProcessCollisionOutput& result) {
    hkMonitorTimer(g_hkTimerBvTree_002B0E48);
    prepareCollisionPartnersProcess(bodyA, bodyB, input, hkBvTreeAgent_createChildAgent);
    hkBvTreeAgentPartner* p = m_collisionPartners.m_data;
    hkBvTreeAgentPartner* end = p + m_collisionPartners.m_size;
    hkCdBody body;
    body.m_motion = bodyB.m_motion;
    body.m_parent = &bodyB;
    hkMonitorTimer(g_hkTimerNarrowPhase_002B0E38);
    hkShapeCollectionAgentView* collection = ((const hkBvTreeShapeAgentView*)bodyB.m_shape)->getShapeCollectionInline();
    hkBvTreeShapeBuffer buffer;
    for (; p != end; p++) {
        body.m_shape = collection->getChildShape(p->m_key, &buffer);
        body.m_shapeKey = p->m_key;
        p->m_agent->processCollision(bodyA, body, input, result);
    }
    hkMonitorTimer(g_hkTimerListEnd_002B0D44);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|ptr} ret=void use=query
PON_FUNC(0x001964D0) void hkBvTreeAgent::linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                    const hkCollisionInput& input, hkCdPointCollector& collector,
                                                    hkCdPointCollector* startCollector) {
    hkMonitorTimer(g_hkTimerBvTree_002B0E48);
    prepareCollisionPartnersLinearCast(bodyA, bodyB, input, hkBvTreeAgent_createChildAgent);
    hkMonitorTimer(g_hkTimerNarrowPhase_002B0E38);
    hkBvTreeAgentPartner* p = m_collisionPartners.m_data;
    hkBvTreeAgentPartner* end = p + m_collisionPartners.m_size;
    hkCdBody body;
    body.m_motion = bodyB.m_motion;
    body.m_parent = &bodyB;
    hkShapeCollectionAgentView* collection = ((const hkBvTreeShapeAgentView*)bodyB.m_shape)->getShapeCollectionInline();
    hkBvTreeShapeBuffer buffer;
    for (; p != end; p++) {
        body.m_shape = collection->getChildShape(p->m_key, &buffer);
        body.m_shapeKey = p->m_key;
        p->m_agent->linearCast(bodyA, body, input, collector, startCollector);
    }
    hkMonitorTimer(g_hkTimerListEnd_002B0D44);
}

// The children whose boxes overlap A's swept box, through the dispatcher.
// PON_TEST: args=ptr,ptr,ptr,ptr,{0|ptr} ret=void use=timer use=tree use=bodyArgs use=mem seeds=96 stub=0x00195180:0
PON_FUNC(0x001965E0) void hkBvTreeAgent::staticLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                          const hkCollisionInput& input, hkCdPointCollector& collector,
                                                          hkCdPointCollector* startCollector) {
    hkMonitorTimer(g_hkTimerBvTree_002B0E48);
    hkAabb aabb;
    calcAabbLinearCast(bodyA, bodyB, input, aabb);
    hkBvTreeShapeAgentView* tree = (hkBvTreeShapeAgentView*)bodyB.m_shape;
    hkBvTreeHits hits;
    hits.m_array.m_data = hits.m_storage;
    hits.m_array.m_size = 0;
    hits.m_array.m_capacityAndFlags = 0x80000080;
    tree->queryAabb(aabb, hits.m_array);
    hkMonitorTimer(g_hkTimerNarrowPhase_002B0E38);
    int typeA = hkShapeTypeOf(bodyA.m_shape);
    u32* h = hits.m_array.m_data;
    u32* hitsEnd = h + hits.m_array.m_size;
    hkShapeCollectionAgentView* collection = tree->getShapeCollectionInline();
    hkCdBody body;
    body.m_parent = &bodyB;
    body.m_motion = bodyB.m_motion;
    hkBvTreeShapeBuffer buffer;
    for (; h != hitsEnd; h++) {
        hkBool enabled;
        if (hkInputFilter(input)->isCollisionEnabled(&enabled, input, bodyA, bodyB, collection, *h)->m_bool) {
            body.m_shape = collection->getChildShape(*h, &buffer);
            body.m_shapeKey = *h;
            int typeB = hkShapeTypeOf(body.m_shape);
            hkInputDispatcher(input)->m_linearCastFuncs[typeA][typeB](bodyA, body, input, collector, startCollector);
        }
    }
    hkMonitorTimer(g_hkTimerListEnd_002B0D44);
    hkBvTree_freeHits(hits);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=query
PON_FUNC(0x001967D0) void hkBvTreeAgent::getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                          const hkCollisionInput& input,
                                                          hkCdPointCollector& collector) {
    hkMonitorTimer(g_hkTimerBvTree_002B0E48);
    prepareCollisionPartnersProcess(bodyA, bodyB, input, hkBvTreeAgent_createChildAgent);
    hkMonitorTimer(g_hkTimerNarrowPhase_002B0E38);
    hkBvTreeAgentPartner* p = m_collisionPartners.m_data;
    hkBvTreeAgentPartner* end = p + m_collisionPartners.m_size;
    hkCdBody body;
    body.m_motion = bodyB.m_motion;
    body.m_parent = &bodyB;
    hkShapeCollectionAgentView* collection = ((const hkBvTreeShapeAgentView*)bodyB.m_shape)->getShapeCollectionInline();
    hkBvTreeShapeBuffer buffer;
    for (; p != end; p++) {
        body.m_shape = collection->getChildShape(p->m_key, &buffer);
        body.m_shapeKey = p->m_key;
        p->m_agent->getClosestPoints(bodyA, body, input, collector);
    }
    hkMonitorTimer(g_hkTimerListEnd_002B0D44);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=timer use=tree use=box use=bodyArgs use=mem seeds=96
PON_FUNC(0x001968E0) void hkBvTreeAgent::staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                const hkCollisionInput& input,
                                                                hkCdPointCollector& collector) {
    hkMonitorTimer(g_hkTimerBvTree_002B0E48);
    hkTransform aInB;
    aInB.setMulInverseMul(bodyB.getTransform(), bodyA.getTransform());
    hkAabb aabb;
    const_cast<hkShape*>(bodyA.m_shape)->getAabb(aInB, input.m_tolerance, aabb);
    hkBvTreeShapeAgentView* tree = (hkBvTreeShapeAgentView*)bodyB.m_shape;
    hkBvTreeHits hits;
    hits.m_array.m_data = hits.m_storage;
    hits.m_array.m_size = 0;
    hits.m_array.m_capacityAndFlags = 0x80000080;
    tree->queryAabb(aabb, hits.m_array);
    hkMonitorTimer(g_hkTimerNarrowPhase_002B0E38);
    int typeA = hkShapeTypeOf(bodyA.m_shape);
    u32* h = hits.m_array.m_data;
    u32* hitsEnd = h + hits.m_array.m_size;
    hkCdBody body;
    body.m_parent = &bodyB;
    body.m_motion = bodyB.m_motion;
    hkShapeCollectionAgentView* collection = tree->getShapeCollectionInline();
    hkBvTreeShapeBuffer buffer;
    for (; h != hitsEnd; h++) {
        hkBool enabled;
        if (hkInputFilter(input)->isCollisionEnabled(&enabled, input, bodyA, bodyB, collection, *h)->m_bool) {
            body.m_shape = collection->getChildShape(*h, &buffer);
            body.m_shapeKey = *h;
            int typeB = hkShapeTypeOf(body.m_shape);
            hkInputDispatcher(input)->m_getClosestPointsFuncs[typeA][typeB](bodyA, body, input, collector);
        }
    }
    hkMonitorTimer(g_hkTimerListEnd_002B0D44);
    hkBvTree_freeHits(hits);
}

// (Unoptimised in the original, see the top of the file.) Stops once the
// collector asks for an early out.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=query
// PON_TEST: stub=0x000FA317:{0|1|1}/{1|0|1} stub=0x00192CE0:{0x4CA00000|0x4CA00004} stub=0x00117B81:0x4B400000
PON_FUNC(0x00196B10) void hkBvTreeAgent::getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                         const hkCollisionInput& input,
                                                         hkCdBodyPairCollector& collector) {
    hkBool room;
    hkBool_construct_000B4CE8(&room, hkBvTree_timerRoom());
    if (hkBool_toBool_000FA317(&room))
        hkBvTree_timer(g_hkTimerBvTree_002B0E48);
    prepareCollisionPartnersProcess(bodyA, bodyB, input, hkBvTreeAgent_createChildAgent);
    hkBool room2;
    hkBool_construct_000B4CE8(&room2, hkBvTree_timerRoom());
    if (hkBool_toBool_000FA317(&room2))
        hkBvTree_timer(g_hkTimerNarrowPhase_002B0E38);
    hkBvTreeAgentPartner* p = m_collisionPartners.m_data;
    hkBvTreeAgentPartner* end = p + m_collisionPartners.m_size;
    hkCdBody body;
    body.m_parent = &bodyB;
    body.m_motion = bodyB.m_motion;
    hkShapeCollectionAgentView* collection = ((const hkBvTreeShapeAgentView*)bodyB.m_shape)->getShapeCollection();
    hkBvTreeShapeBuffer buffer;
    for (; p != end; p++) {
        const hkShape* child = collection->getChildShape(p->m_key, &buffer);
        u32 key = p->m_key;
        body.m_shape = child;
        body.m_shapeKey = key;
        p->m_agent->getPenetrations(bodyA, body, input, collector);
        hkBool earlyOut;
        if (hkBool_toBool_000FA317(hkCdBodyPairCollector_getEarlyOut_00192CE0(&collector, &earlyOut)))
            break;
    }
    hkBool room3;
    hkBool_construct_000B4CE8(&room3, hkBvTree_timerRoom());
    if (hkBool_toBool_000FA317(&room3))
        hkBvTree_timer(g_hkTimerListEnd_002B0D44);
}

// (Unoptimised in the original.)
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=timer use=tree use=bodyArgs seeds=96
// PON_TEST: stub=0x000FA317:{0|1|1}/{1|0|1} stub=0x00192CE0:{0x4CA00000|0x4CA00004} stub=0x000FA31F:0x4E000000
// PON_TEST: stub=0x00117B81:0x4B400000
// PON_TEST: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
PON_FUNC(0x00196D30) void hkBvTreeAgent::staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                               const hkCollisionInput& input,
                                                               hkCdBodyPairCollector& collector) {
    hkBool room;
    hkBool_construct_000B4CE8(&room, hkBvTree_timerRoom());
    if (hkBool_toBool_000FA317(&room))
        hkBvTree_timer(g_hkTimerBvTree_002B0E48);
    hkAabb aabb;
    hkVector4_construct_000FA33B(&aabb);
    calcAabb(bodyA, bodyB, input, aabb);
    hkBvTreeShapeAgentView* tree = (hkBvTreeShapeAgentView*)bodyB.m_shape;
    hkBvTreeHits hits;
    hits.m_array.m_data = hits.m_storage;
    hits.m_array.m_size = 0;
    hits.m_array.m_capacityAndFlags = 0x80000080;
    tree->queryAabb(aabb, hits.m_array);
    hkBool room2;
    hkBool_construct_000B4CE8(&room2, hkBvTree_timerRoom());
    if (hkBool_toBool_000FA317(&room2))
        hkBvTree_timer(g_hkTimerNarrowPhase_002B0E38);
    int typeA = hkShapeTypeOf(bodyA.m_shape);
    u32* h = hits.m_array.m_data;
    u32* hitsEnd = h + hits.m_array.m_size;
    hkCdBody body;
    body.m_parent = &bodyB;
    body.m_motion = bodyB.m_motion;
    hkShapeCollectionAgentView* collection = tree->getShapeCollection();
    hkBvTreeShapeBuffer buffer;
    for (; h != hitsEnd; h++) {
        hkBool enabled;
        if (!hkBool_toBool_000FA317(
                hkInputFilter(input)->isCollisionEnabled(&enabled, input, bodyA, bodyB, collection, *h)))
            continue;
        const hkShape* child = collection->getChildShape(*h, &buffer);
        u32 key = *h;
        body.m_shape = child;
        body.m_shapeKey = key;
        int typeB = hkShapeTypeOf(child);
        hkAgentGetPenetrationsFunc func = hkInputDispatcher(input)->m_getPenetrationsFuncs[typeA][typeB];
        func(bodyA, body, input, collector);
        hkBool earlyOut;
        if (hkBool_toBool_000FA317(hkCdBodyPairCollector_getEarlyOut_00192CE0(&collector, &earlyOut)))
            break;
    }
    hkBool room3;
    hkBool_construct_000B4CE8(&room3, hkBvTree_timerRoom());
    if (hkBool_toBool_000FA317(&room3))
        hkBvTree_timer(g_hkTimerListEnd_002B0D44);
    if (!(hits.m_array.m_capacityAndFlags & 0x80000000)) {
        int capacity = hits.m_array.m_capacityAndFlags & 0x7FFFFFFF;
        u32* data = hits.m_array.m_data;
        hkMemory* memory = hkMemory_getInstance_000FA31F();
        memory->deallocateChunk(data, capacity * 4, HK_MEMCLASS_ARRAY);
    }
}

// ---- the symmetric agent (the tree is A) ------------------------------------------------------
// PON_FIXTURE flip: deref=0x00196B10:3:5 deref=0x00196B10:3@8:4 deref=0x00196D30:3:5 deref=0x00196D30:3@8:4
// PON_FIXTURE flip: deref=0x001967D0:3:0x0C deref=0x001968E0:3:0x0C
// PON_FIXTURE flip: deref=0x001964D0:2:0x28 deref=0x001964D0:3:8 deref=0x001964D0:3@0x10:0x14
// PON_FIXTURE flip: deref=0x001964D0:4:8 deref=0x001964D0:4@0x10:0x14
// PON_FIXTURE flip: deref=0x001965E0:2:0x28 deref=0x001965E0:3:8 deref=0x001965E0:3@0x10:0x14
// PON_FIXTURE flip: deref=0x001965E0:4:8 deref=0x001965E0:4@0x10:0x14

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=flip
PON_FUNC(0x00197110) void hkSymmetricAgent<hkBvTreeAgent>::getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                           const hkCollisionInput& input,
                                                                           hkCdBodyPairCollector& collector) {
    hkSymmetricAgentFlipBodyCollector flip(collector);
    hkBvTreeAgent::getPenetrations(bodyB, bodyA, input, flip.collector());
}

// (The callee is cdecl and its argument reads are not followed by the harness:
// the words above the four arguments are masked except the collector's.)
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=flip argmask=0x00196D30:5:0xFF
// PON_TEST: argmask=0x00196D30:7:0 argmask=0x00196D30:8:0 argmask=0x00196D30:9:0
PON_FUNC(0x00197170) void hkSymmetricAgent<hkBvTreeAgent>::staticGetPenetrations(const hkCdBody& bodyA,
                                                                                 const hkCdBody& bodyB,
                                                                                 const hkCollisionInput& input,
                                                                                 hkCdBodyPairCollector& collector) {
    hkSymmetricAgentFlipBodyCollector flip(collector);
    hkBvTreeAgent::staticGetPenetrations(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=flip
PON_FUNC(0x001971D0) void hkSymmetricAgent<hkBvTreeAgent>::getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                            const hkCollisionInput& input,
                                                                            hkCdPointCollector& collector) {
    hkSymmetricAgentFlipCollector flip(collector);
    hkBvTreeAgent::getClosestPoints(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=flip
// PON_TEST: argmask=0x001968E0:7:0 argmask=0x001968E0:8:0 argmask=0x001968E0:9:0
PON_FUNC(0x00197230) void hkSymmetricAgent<hkBvTreeAgent>::staticGetClosestPoints(const hkCdBody& bodyA,
                                                                                  const hkCdBody& bodyB,
                                                                                  const hkCollisionInput& input,
                                                                                  hkCdPointCollector& collector) {
    hkSymmetricAgentFlipCollector flip(collector);
    hkBvTreeAgent::staticGetClosestPoints(bodyB, bodyA, input, flip.collector());
}

// B moves along the negated path; the collectors flip the points back.
// PON_TEST: args=ptr,ptr,ptr,ptr,{0|ptr} ret=void use=flip
PON_FUNC(0x00197290) void hkSymmetricAgent<hkBvTreeAgent>::staticLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                            const hkCollisionInput& input,
                                                                            hkCdPointCollector& collector,
                                                                            hkCdPointCollector* startCollector) {
    const hkLinearCastCollisionInput& in = (const hkLinearCastCollisionInput&)input;
    hkLinearCastCollisionInput flipped;
    flipped.m_00[0] = in.m_00[0];
    flipped.m_00[1] = in.m_00[1];
    flipped.m_00[2] = in.m_00[2];
    flipped.m_00[3] = in.m_00[3];
    flipped.m_20 = in.m_20;
    flipped.m_24 = in.m_24;
    flipped.m_path.m_quad = hkQuadNeg(in.m_path.m_quad);
    hkSymmetricAgentFlipCastCollector flip(in.m_path, collector);
    if (startCollector) {
        hkSymmetricAgentFlipCastCollector startFlip(in.m_path, *startCollector);
        hkBvTreeAgent::staticLinearCast(bodyB, bodyA, (const hkCollisionInput&)flipped, flip.collector(),
                                        &startFlip.collector());
    } else {
        hkBvTreeAgent::staticLinearCast(bodyB, bodyA, (const hkCollisionInput&)flipped, flip.collector(), NULL);
    }
}

// The base agent's points with their normals negated.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void seeds=128
// PON_TEST: poke=0x40300100:0x4D000000 poke=0x4D000000:0x4D100000 poke=0x4D000004:{0|1|2}
// PON_TEST: out=0x001963B0:*0x4D000004:{1|2|3|4} poke=0x4D100010:0x3F800000 poke=0x4D100044:0xBF000000
// PON_TEST: poke=0x4D100078:0x7FC00000 poke=0x4D1000A8:0x80000000
PON_FUNC(0x00197390) void hkSymmetricAgent<hkBvTreeAgent>::processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                            const hkCollisionInput& input,
                                                                            hkProcessCollisionOutput& result) {
    int first = result.m_contactPoints->m_size;
    hkBvTreeAgent::processCollision(bodyB, bodyA, input, result);
    hkFlipNewContactNormalsB(result, first);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|ptr} ret=void use=flip
PON_FUNC(0x001973F0) void hkSymmetricAgent<hkBvTreeAgent>::linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                      const hkCollisionInput& input,
                                                                      hkCdPointCollector& collector,
                                                                      hkCdPointCollector* startCollector) {
    const hkLinearCastCollisionInput& in = (const hkLinearCastCollisionInput&)input;
    hkLinearCastCollisionInput flipped;
    flipped.m_00[0] = in.m_00[0];
    flipped.m_00[1] = in.m_00[1];
    flipped.m_00[2] = in.m_00[2];
    flipped.m_00[3] = in.m_00[3];
    flipped.m_20 = in.m_20;
    flipped.m_24 = in.m_24;
    flipped.m_path.m_quad = hkQuadNeg(in.m_path.m_quad);
    hkSymmetricAgentFlipCastCollector flip(in.m_path, collector);
    if (startCollector) {
        hkSymmetricAgentFlipCastCollector startFlip(in.m_path, *startCollector);
        hkBvTreeAgent::linearCast(bodyB, bodyA, (const hkCollisionInput&)flipped, flip.collector(),
                                  &startFlip.collector());
    } else {
        hkBvTreeAgent::linearCast(bodyB, bodyA, (const hkCollisionInput&)flipped, flip.collector(), NULL);
    }
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem
PON_FUNC(0x001974E0) hkCollisionAgent* hkSymmetricAgent<hkBvTreeAgent>::createAgent(const hkCdBody&, const hkCdBody&,
                                                                                    const hkCollisionInput&,
                                                                                    hkContactMgr* mgr) {
    return new hkSymmetricAgent<hkBvTreeAgent>(mgr);
}

// A bounding volume tree against any shape (symmetric), and any shape against one.
// PON_TEST: args=ptr ret=void deref=0x00197970:0:0x10
PON_FUNC(0x00197540) void hkBvTreeAgent::registerAgent(hkCollisionDispatcher* dispatcher) {
    hkCollisionAgentFuncs f;
    f.m_createFunc = hkSymmetricAgent<hkBvTreeAgent>::createAgent;
    f.m_getPenetrationsFunc = hkSymmetricAgent<hkBvTreeAgent>::staticGetPenetrations;
    f.m_getClosestPointsFunc = hkSymmetricAgent<hkBvTreeAgent>::staticGetClosestPoints;
    f.m_linearCastFunc = hkSymmetricAgent<hkBvTreeAgent>::staticLinearCast;
    dispatcher->registerCollisionAgent(&f, HK_SHAPE_BV_TREE, HK_SHAPE_ALL);
    f.m_createFunc = createAgent;
    f.m_getPenetrationsFunc = staticGetPenetrations;
    f.m_getClosestPointsFunc = staticGetClosestPoints;
    f.m_linearCastFunc = staticLinearCast;
    dispatcher->registerCollisionAgent(&f, HK_SHAPE_ALL, HK_SHAPE_BV_TREE);
}
