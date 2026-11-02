// hkAabbPhantom.cpp - Havok dynamics library: the AABB phantom and hkPhantom's
// out-of-line code (0x001ABBC0-0x001AC3CF).
//
// One object: its .rdata holds hkPhantom's vftable (0x002B2030), hkAabbPhantom's
// (0x002B2058), the class's member descriptions (0x002B2080), its cinfo
// function table (0x002B20A0) and the name "hkAabbPhantom" (0x002B20B8). The
// code: hkPhantom's listener notifications (inline, emitted here), the AABB
// phantom's methods, hkWorldObject's shape constructor (inline, emitted here;
// hkShapePhantom's constructor calls it), the constructors and destructors,
// the cinfo functions, then hkPhantom's listener list, destructor and broad
// phase update. hkSimpleShapePhantom's object follows (0x001AC3D0).
// Declarations: Matrix/Shared/havok/HavokLib.h and phantom/hkPhantom.h.
#include "havok/hkdynamics/phantom/hkPhantom.h"

// ---- fixtures ------------------------------------------------------------------------------------
// "mem": the memory manager (the pool's vftable: real slot addresses).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "lis": up to three overlap listeners (some NULL) with SX2BroadPhaseBorder's
// hkPhantomOverlapListener vftable 0x0029ED58 (slot 0 0x000FB00F, slot 1 the
// folded `ret 4` 0x0016F10B).
// PON_FIXTURE lis: poke=0x4F00013C:0x40300100 poke=0x4F000140:{0|1|2|3}
// PON_FIXTURE lis: poke=0x40300100:{0x40400100|0} poke=0x40300104:0x40400200 poke=0x40300108:{0|0x40400300}
// PON_FIXTURE lis: poke=0x40400100:0x0029ED58 poke=0x40400200:0x0029ED58 poke=0x40400300:0x0029ED58
// "ovl": the AABB phantom's overlapping collidables (0x40500100..; capacity
// full or not, owned or not).
// PON_FIXTURE ovl: poke=0x4F000180:0x40200100 poke=0x4F000184:{0|1|2|3}
// PON_FIXTURE ovl: poke=0x4F000188:{3|4|0x80000003|0x80000008}
// PON_FIXTURE ovl: poke=0x40200100:0x40500100 poke=0x40200104:0x40500200 poke=0x40200108:0x40500300

// ---- hkPhantom's listener notifications ------------------------------------------------------------
// Tells the overlap listeners (last first) that a collidable starts to
// overlap; returns their verdict (nonzero: do not add it), which starts as
// alreadyOverlapping != 0.
// PON_TEST: conv=thiscall args={0x40500100|0x40500200},{0|1|0x7F01|0x100} ret=int use=lis
// PON_TEST: out=0x000FB00F:0@0xC:{0|1|0|2} deref=0x000FB00F:0:9 deref=0x000FB00F:0@0xC:4
PON_FUNC(0x001ABBC0) s32 hkPhantom::fireCollidableAdded(hkCollidable* collidable, hkBool alreadyOverlapping) {
    hkCollidableAddedEvent event;
    event.m_phantom = this;
    event.m_collidable = collidable;
    event.m_alreadyOverlapping = alreadyOverlapping;
    event.m_reject = alreadyOverlapping.m_bool != 0;
    for (int i = m_overlapListeners.m_size - 1; i >= 0; i--) {
        hkPhantomOverlapListener* listener = m_overlapListeners.m_data[i];
        if (listener != NULL)
            listener->collidableAddedCallback(event);
    }
    return event.m_reject;
}

// The same for a collidable that stops overlapping (slot 1; the flag says
// whether it was in the phantom's list).
// PON_TEST: conv=thiscall args={0x40500100|0x40500200},{0|1|0x7F01|0x100} ret=void use=lis
// PON_TEST: deref=0x0016F10B:0:9
PON_FUNC(0x001ABC20) void hkPhantom::fireCollidableRemoved(hkCollidable* collidable, hkBool found) {
    hkFireCollidableRemoved(this, collidable, found);
}

// ---- hkAabbPhantom ----------------------------------------------------------------------------------
// The world object's info, then the AABB.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001ABC60) void hkAabbPhantom::getCinfo(hkAabbPhantomCinfo& info) const {
    hkWorldObject::getCinfo((hkWorldObjectCinfo&)info);
    const hkAabb& aabb = hkPhantomAabb(this);
    info.m_aabbMin = aabb.m_min;
    info.m_aabbMax = aabb.m_max;
}

// The world object's info, then the AABB if a coordinate (x, y, z) moved by
// more than 1e-4 (a NaN difference does not count); the broad phase is
// updated then.
// The info (0x40000100): the AABB equal to the phantom's (0x4F000160), off by
// 0.5 in x of the minimum, by 2 in z of the maximum, in w only, by NaN, or
// within the tolerance.
// PON_FIXTURE box: poke=0x4F000160:0x3F800000 poke=0x4F000164:0x40000000 poke=0x4F000168:0x40400000 poke=0x4F00016C:0
// PON_FIXTURE box: poke=0x4F000170:0x40800000 poke=0x4F000174:0x40A00000 poke=0x4F000178:0x40C00000 poke=0x4F00017C:0
// PON_TEST: conv=thiscall args=0x40000100 ret=void use=box
// PON_TEST: poke=0x40000120:{0x3F800000|0x3FC00000|0x3F800000|0x3F800000|0x7FC00000|0x3F800000|0x3F800347}
// PON_TEST: poke=0x40000124:0x40000000 poke=0x40000128:0x40400000 poke=0x4000012C:{0|0|0|0x41200000|0}
// PON_TEST: poke=0x40000130:0x40800000 poke=0x40000134:0x40A00000
// PON_TEST: poke=0x40000138:{0x40C00000|0x40C00000|0x41000000|0x40C00000|0x40C00000|0x40C00000|0x40C00010}
// PON_TEST: poke=0x4000013C:{0|0|0|0x41200000|0}
PON_FUNC(0x001ABC90) void hkAabbPhantom::updateFromCinfo(const hkAabbPhantomCinfo& info) {
    setFromCinfo((const hkWorldObjectCinfo&)info);
    hkAabb& aabb = hkPhantomAabb(this);
    hkQuadReal eps = hkQuadSplat(1e-4f);
    if ((hkQuadSignMask((hkQuadReal)(eps < hkQuadAbs(aabb.m_min.m_quad - info.m_aabbMin.m_quad))) & 7) != 0 ||
        (hkQuadSignMask((hkQuadReal)(eps < hkQuadAbs(aabb.m_max.m_quad - info.m_aabbMax.m_quad))) & 7) != 0) {
        aabb.m_min = info.m_aabbMin;
        aabb.m_max = info.m_aabbMax;
        updateBroadPhase(aabb);
    }
}

// A new AABB (the broad phase follows).
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001ABD20) void hkAabbPhantom::setAabb(const hkAabb& aabb) {
    hkAabb& own = hkPhantomAabb(this);
    own = aabb;
    updateBroadPhase(own);
}

// Slot 8: the listeners hear of it (whether it was in the list); the last
// entry takes its place.
// PON_TEST: conv=thiscall args={0x40500100|0x40500200|0x40500300|0x40500400} ret=void use=ovl
PON_FUNC(0x001ABD40) void hkAabbPhantom::removeOverlappingCollidable(hkCollidable* collidable) {
    int index = hkArray_indexOf(m_overlappingCollidables, collidable);
    fireCollidableRemoved(collidable, hkBool(index >= 0));
    if (index >= 0)
        hkArray_removeAt(m_overlappingCollidables, index);
}

// Slot 6: the AABB.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001ABDB0) void hkAabbPhantom::calcAabb(hkAabb& aabb) {
    aabb = hkPhantomAabb(this);
}

// Slot 7: when the flag (a byte) is set, the collidable may be in the list
// already; it is added unless it is or a listener rejects it.
// PON_TEST: conv=thiscall args={0x40500100|0x40500200|0x40500300|0x40500400},{0|1|0x7F01|0x100} ret=void
// PON_TEST: use=ovl use=mem stub=0x001ABBC0:{0|0|1|0|0|2}
PON_FUNC(0x001ABDD0) void hkAabbPhantom::addOverlappingCollidable(hkCollidable* collidable, int a2) {
    hkBool found(false);
    if ((u8)a2 != 0) {
        for (int i = 0; i < m_overlappingCollidables.m_size; i++) {
            if (m_overlappingCollidables.m_data[i] == collidable) {
                found.m_bool = true;
                break;
            }
        }
    }
    if (fireCollidableAdded(collidable, found) == 0 && !found.m_bool)
        hkArray_pushBack(m_overlappingCollidables, collidable);
}

// ---- hkWorldObject's shape constructor (inline; this out-of-line copy is
// what hkShapePhantom's constructor calls) -------------------------------------------------------
// The shape (if any) gains a reference.
// PON_TEST: conv=thiscall args={0|0x40000100},{2|1} ret=ptr
PON_FUNC(0x001ABE70) hkWorldObject::hkWorldObject(const hkShape* shape, s32 type)
    : hkWorldObject(shape, type, hkInlined()) {
}

// 0x001ABED0 is hkPhantom's scalar deleting destructor (memory class 0x2C;
// config/generated_functions.d).

// ---- hkAabbPhantom's construction --------------------------------------------------------------------
// A phantom without a shape (collidable type 2), its AABB and collision
// filter info from the info; the info's properties are not used.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x001ABF00) hkAabbPhantom::hkAabbPhantom(const hkAabbPhantomCinfo* info) : hkPhantom(NULL, 2, hkInlined()) {
    hkArray_init(m_overlappingCollidables);
    hkAabb& aabb = hkPhantomAabb(this);
    aabb.m_min = info->m_aabbMin;
    aabb.m_max = info->m_aabbMax;
    m_collidable.m_collisionFilterInfo = info->m_00;
}

// Frees the overlap list, then ~hkPhantom.
// PON_TEST: conv=thiscall ret=void use=mem poke=0x4F000180:0x40200100 poke=0x4F000188:{0|4|0x80000004|0x7FFFFFFF}
PON_FUNC(0x001ABF90) hkAabbPhantom::~hkAabbPhantom() {
    hkArray_free(m_overlappingCollidables);
}

// 0x001AC010 is the scalar deleting destructor (config/generated_functions.d).

// ---- the cinfo functions (hkClass function table 0x002B20A0) -----------------------------------------
// getCinfoFunc.
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001AC040) void hkAabbPhantom_getCinfoFunc(const void* object, void* info) {
    ((const hkAabbPhantom*)object)->getCinfo(*(hkAabbPhantomCinfo*)info);
}

// updateFromCinfoFunc.
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001AC050) void hkAabbPhantom_updateFromCinfoFunc(void* object, const void* info) {
    ((hkAabbPhantom*)object)->updateFromCinfo(*(const hkAabbPhantomCinfo*)info);
}

// Slot 3: the class description (hkClass "hkAabbPhantom", 0x0037B4B4).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001AC060) const hkClass* hkAabbPhantom::getClassType() {
    return &g_hkAabbPhantomClass_0037B4B4;
}

// createFunc: a new phantom (memory class 0x2C, 0x90 bytes; not NULL-tested).
// PON_TEST: args=ptr ret=ptr use=mem stub=0x00182EE0:0x4E200100
PON_FUNC(0x001AC070) void* hkAabbPhantom_createFunc(const void* info) {
    return new hkAabbPhantom((const hkAabbPhantomCinfo*)info);
}

// The info's constructor (out-of-line copy): hkPhantomCinfo's, then an empty
// AABB at the origin. initCinfoFunc inlines it.
static inline void hkAabbPhantomCinfo_init(hkAabbPhantomCinfo* info) {
    hkPhantomCinfo_construct_001B32A0(info);
    hkQuadReal zero = {0.0f, 0.0f, 0.0f, 0.0f};
    info->m_aabbMin.m_quad = zero;
    info->m_aabbMax.m_quad = zero;
}
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001AC0D0) hkAabbPhantomCinfo::hkAabbPhantomCinfo() {
    hkAabbPhantomCinfo_init(this);
}

// initCinfoFunc: constructs the info in place (MSVC tests the pointer).
// PON_TEST: args={0|ptr} ret=void
PON_FUNC(0x001AC0F0) void hkAabbPhantom_initCinfoFunc(void* info) {
    if (info != NULL)
        hkAabbPhantomCinfo_init((hkAabbPhantomCinfo*)info);
}

// ---- hkPhantom ---------------------------------------------------------------------------------------
// Drops the NULL entries of the overlap listener list (a listener removed
// during a callback leaves one), keeping the order. /GL convention: the
// list in EAX (config/custom_conventions.d).
// The list 0x40000100 (data 0x40300100), NULLs at the start, the end, in
// a row.
// PON_TEST: args=0x40000100 ret=void poke=0x40000100:0x40300100 poke=0x40000104:{0|1|2|4|5}
// PON_TEST: poke=0x40300100:{0|0x1111|0} poke=0x40300104:{0|0x2222|0x2222} poke=0x40300108:{0x3333|0}
// PON_TEST: poke=0x4030010C:{0|0x4444} poke=0x40300110:{0x5555|0|0}
PON_FUNC(0x001AC160) void hkPhantom_removeNullOverlapListeners_001AC160(hkArray<hkPhantomOverlapListener*>* listeners) {
    for (int i = listeners->m_size - 1; i >= 0; i--) {
        if (listeners->m_data[i] == NULL) {
            listeners->m_size--;
            for (int j = i; j < listeners->m_size; j++)
                listeners->m_data[j] = listeners->m_data[j + 1];
        }
    }
}

// Adds an overlap listener (hkArray::pushBack).
// PON_TEST: conv=thiscall args=ptr ret=void use=mem poke=0x4F00013C:0x40300100 poke=0x4F000140:{0|1|3}
// PON_TEST: poke=0x4F000144:{1|3|4|0x80000003}
PON_FUNC(0x001AC1A0) void hkPhantom::addPhantomOverlapListener_001AC1A0(hkPhantomOverlapListener* listener) {
    hkArray_pushBack(m_overlapListeners, listener);
}

// Tells the phantom listeners (last first; NULL entries skipped), frees both
// listener lists, then ~hkWorldObject.
// The listeners use the island vftable 0x002B2FDC (slot 0 pops one word).
// PON_TEST: conv=thiscall ret=void use=mem poke=0x4F000148:0x40300100 poke=0x4F00014C:{0|1|2|3}
// PON_TEST: poke=0x4F000150:{0|3|0x80000003} poke=0x4F000144:{0x80000000|2|0x7FFFFFFF} poke=0x4F00013C:0x40800100
// PON_TEST: poke=0x40300100:{0x40400100|0} poke=0x40300104:0x40400200 poke=0x40300108:{0|0x40400300}
// PON_TEST: poke=0x40400100:0x002B2FDC poke=0x40400200:0x002B2FDC poke=0x40400300:0x002B2FDC
PON_FUNC(0x001AC1E0) hkPhantom::~hkPhantom() {
    for (int i = m_phantomListeners.m_size - 1; i >= 0; i--) {
        hkPhantomListener* listener = m_phantomListeners.m_data[i];
        if (listener != NULL)
            listener->phantomDeletedCallback(this);
    }
    hkArray_free(m_phantomListeners);
    hkArray_free(m_overlapListeners);
}

// In a world: moves the phantom's broad phase entry to the AABB; the pairs
// that start or stop overlapping (sorted) go to the world's broad phase
// dispatcher, then NULL overlap listeners are dropped. The local pair lists
// hold half the world's broad phase query size.
// The world 0x40000100: broad phase 0x40400100 (the 3-axis sweep's vftable),
// dispatcher 0x40500100, collision filter (SX2CollisionFilter's CC vftable)
// or none. The local lists' constructor stub gives data 0x40600100 and a size.
// The phantom's collidable (phantom + 0xC) is NULL only for phantom
// 0xFFFFFFF4: the NULL handle (0x001AC306-0x001AC30D) is dead.
// PON_FIXTURE bpw: poke=0x400001C4:0x40400100 poke=0x40400100:0x002BA080 poke=0x40000238:{0x10|0x40}
// PON_FIXTURE bpw: poke=0x40000138:0x40500100 poke=0x400001D0:{0x40700100|0x40700100|0}
// PON_FIXTURE bpw: poke=0x40700108:0x0029EFCC
// PON_TEST: conv=thiscall args=ptr ret=void use=bpw poke=0x4F000108:{0x40000100|0x40000100|0x40000100|0}
// PON_TEST: out=0x001A7D60:ecx@0:{0x40600100} out=0x001A7D60:ecx@4:{0|1|0|2|0|0|3}
// PON_TEST: dead=0x001AC306-0x001AC30D
PON_FUNC(0x001AC2A0) void hkPhantom::updateBroadPhase(const hkAabb& aabb) {
    if (m_world != NULL) {
        hkLocalArray<hkBroadPhaseHandlePair> newPairs(m_world->m_broadPhaseHalfQuerySize);
        hkLocalArray<hkBroadPhaseHandlePair> delPairs(m_world->m_broadPhaseHalfQuerySize);
        void* handle = hkBroadPhaseHandleOf(&m_collidable);
        m_world->m_broadPhase->updateAabbs(&handle, &aabb, 1, newPairs, delPairs);
        if (newPairs.m_size != 0 || delPairs.m_size != 0) {
            hkBroadPhaseHandlePair_sort_00206C30(newPairs.m_data, newPairs.m_size);
            hkBroadPhaseHandlePair_sort_00206C30(delPairs.m_data, delPairs.m_size);
            m_world->m_broadPhaseDispatcher->addPairs(newPairs.m_data, newPairs.m_size, delPairs.m_data,
                                                      delPairs.m_size, hkCcFilter(m_world->m_collisionFilter));
            hkPhantom_removeNullOverlapListeners_001AC160(&m_overlapListeners);
        }
    }
}
