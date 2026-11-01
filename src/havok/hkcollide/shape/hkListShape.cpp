// hkListShape.cpp - Havok library (hkcollide): the list shape (0x0019C090-
// 0x0019C455 and its reflection helpers 0x0019CAB0-0x0019CBD8; vftable
// 0x002B1698, no RTTI, 0x38 bytes; type 10 "HK_SHAPE_LIST"). Slots 7-9 are
// hkShapeCollection's, 11 the folded `return 0` 0x001B60E0, 16 0x001B60D0. The
// .rdata after the transform shape's: the members "childShapes",
// "childShapeFilterInfo", the reflection function table 0x002B1788 and the
// name "hkListShape" (0x002B1768-0x002B17C4). The game builds list shapes
// (SX2Physics.cpp, which calls the info hkShapeArrayLocal).
#include "havok/hkcollide/hkShapes.h"

extern const void* const g_hkListShapeVftable_002B1698[];
PON_REF(0x002B1698, &g_hkListShapeVftable_002B1698);
// The info's destructor (the game's out-of-line copy, SX2Physics.cpp).
void __thiscall hkListShapeCinfo_destructor_00104F72(hkListShapeCinfo* self);
PON_REF(0x00104F72, &hkListShapeCinfo_destructor_00104F72);

// ---- test fixtures --------------------------------------------------------------
// "list": `this` is a list of 1-3 children (0x4B000000, 0x4B100000, 0x4B200000)
// at 0x4D000000 whose vftables have the triangle's getAabb 0x0019A160 as slot 6
// (stubbed).
// PON_FIXTURE list: poke=0x4F00010C:0x4D000000 poke=0x4F000110:{1|2|3} poke=0x4F000114:{0x80000004|4|0}
// PON_FIXTURE list: poke=0x4D000000:0x4B000000 poke=0x4D000004:{0|0x11} poke=0x4D000008:0x4B100000 poke=0x4D00000C:{0x22|0}
// PON_FIXTURE list: poke=0x4D000010:0x4B200000 poke=0x4D000014:{0x33|7}
// PON_FIXTURE list: poke=0x4B000000:0x4A600000 poke=0x4B100000:0x4A600000 poke=0x4B200000:0x4A600000 poke=0x4A600018:0x0019A160
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C

// Slot 5.
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x0019C090) s32 hkListShape::getType() {
    return HK_SHAPE_LIST;
}

// Updates from an info: the user data and, when the info has one per child,
// the filter infos. (Reflection entry 4, 0x0019CAC0.)
// PON_TEST: conv=thiscall args=ptr ret=void use=list stub=0x001999C0:this
// PON_TEST: poke=0x40000110:0x4D100000 poke=0x40000114:{1|2|3|0} poke=0x4D100000:{5|0x10} poke=0x4D100004:6 poke=0x4D100008:{7|0}
PON_FUNC(0x0019C0A0) void hkListShape::updateFromCinfo(const hkListShapeCinfo& info) {
    hkShape_setFromCinfo(this, info);
    int n = m_childInfo.m_size;
    if (info.m_childShapeFilterInfo.m_size == n) {
        for (int i = 0; i < n; i++)
            m_childInfo.m_data[i].m_collisionFilterInfo = info.m_childShapeFilterInfo.m_data[i];
    }
}

// Slot 6: the union of the children's boxes.
// PON_TEST: conv=thiscall args=ptr,float,ptr ret=void use=list seeds=100
// PON_TEST: out=0x0019A160:2@0:{0xBF800000|0x40000000|0x7FC00000|0} out=0x0019A160:2@4:{0xC0000000|0x3F800000|0x80000000}
// PON_TEST: out=0x0019A160:2@8:{0|0xC1200000|0x3F000000} out=0x0019A160:2@12:{0|0x3F800000}
// PON_TEST: out=0x0019A160:2@16:{0x3F800000|0x40400000|0x7FC00000|0x40000000} out=0x0019A160:2@20:{0x40000000|0x3F800000|0}
// PON_TEST: out=0x0019A160:2@24:{0x3F000000|0x41200000|0x40800000} out=0x0019A160:2@28:{0|0x3F800000}
PON_FUNC(0x0019C0E0) void hkListShape::getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) {
    m_childInfo.m_data[0].m_shape->getAabb(localToWorld, tolerance, out);
    for (int i = 1; i < m_childInfo.m_size; i++) {
        hkAabb childAabb;
        m_childInfo.m_data[i].m_shape->getAabb(localToWorld, tolerance, childAabb);
        out.m_min.m_quad = __builtin_ia32_minps(out.m_min.m_quad, childAabb.m_min.m_quad);
        out.m_max.m_quad = __builtin_ia32_maxps(out.m_max.m_quad, childAabb.m_max.m_quad);
    }
}

// Slot 10.
// PON_TEST: conv=thiscall ret=int use=list
PON_FUNC(0x0019C160) s32 hkListShape::getNumChildShapes() const {
    return m_childInfo.m_size;
}

// Slot 12: the next index, -1 after the last.
// PON_TEST: conv=thiscall args={0|1|2|3|-1} ret=int use=list
PON_FUNC(0x0019C170) u32 hkListShape::getNextKey(u32 key) {
    s32 next = (s32)key + 1;
    return next < m_childInfo.m_size ? (u32)next : (u32)-1;
}

// Slot 13: the child itself (no buffer needed).
// PON_TEST: conv=thiscall args={0|1|2},ptr ret=ptr use=list
PON_FUNC(0x0019C190) hkShape* hkListShape::getChildShapeInBuffer(u32 key, void*) {
    return m_childInfo.m_data[key].m_shape;
}

// Slot 14.
// PON_TEST: conv=thiscall args={0|1|2} ret=int use=list
PON_FUNC(0x0019C1A0) u32 hkListShape::getCollisionFilterInfo(u32 key) const {
    return m_childInfo.m_data[key].m_collisionFilterInfo;
}

// Slot 15.
// PON_TEST: conv=thiscall args={0|1|2} ret=ptr use=list
PON_FUNC(0x0019C1B0) hkShape* hkListShape::getChildShape(u32 key) {
    return m_childInfo.m_data[key].m_shape;
}

// The info: the user data, the children and their filter infos. (Reflection
// entry 3, 0x0019CAB0.)
// PON_TEST: conv=thiscall args=ptr ret=void use=list stub=0x001999D0:this
// PON_TEST: poke=0x40000104:0x4D200000 poke=0x4000010C:{4|0|0x80000002} poke=0x40000110:0x4D300000 poke=0x40000118:{4|1}
PON_FUNC(0x0019C1C0) void hkListShape::getCinfo(hkListShapeCinfo& info) const {
    hkShape_getCinfo(this, info);
    info.m_childShapes.m_size = 0;
    int n = m_childInfo.m_size;
    hkArraySetSizeS(info.m_childShapes, n);
    hkArraySetSizeS(info.m_childShapeFilterInfo, n);
    for (int i = 0; i < n; i++) {
        info.m_childShapes.m_data[i] = m_childInfo.m_data[i].m_shape;
        info.m_childShapeFilterInfo.m_data[i] = m_childInfo.m_data[i].m_collisionFilterInfo;
    }
}

// Sets the children (each referenced; a NULL entry is skipped) with their
// filter infos (0 without).
// PON_TEST: conv=thiscall args=ptr,{0|1|2|3|5},{0|0x40200100} ret=void use=list stub=0x00184D20:{0}
// PON_TEST: poke=0x40000100:{0x4B000000|0} poke=0x40000104:0x4B100000 poke=0x40000108:{0x4B200000|0} poke=0x4000010C:0x4B000000
// PON_TEST: poke=0x40000110:0x4B100000 poke=0x40200100:{5|0} poke=0x40200104:6 poke=0x40200108:7 poke=0x4020010C:8
// PON_TEST: poke=0x40200110:9 poke=0x4B000006:{1|0x7FFF} poke=0x4B100006:3 poke=0x4B200006:1
PON_FUNC(0x0019C260) void hkListShape::setShapes(hkShape** shapes, int numShapes, const u32* filterInfo) {
    hkArraySetSizeS(m_childInfo, numShapes);
    for (int i = 0; i < numShapes; i++) {
        if (shapes[i]) {
            m_childInfo.m_data[i].m_shape = shapes[i];
            m_childInfo.m_data[i].m_collisionFilterInfo = filterInfo ? filterInfo[i] : 0;
            shapes[i]->addReference();
        }
    }
}

// The game's constructor (from an info; the filter infos are used when there is
// one per child).
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x40000100:{0|4} poke=0x40000104:0x4D200000 poke=0x40000108:{0|2|3}
// PON_TEST: poke=0x40000110:0x4D300000 poke=0x40000114:{0|2|3}
PON_FUNC(0x0019C2E0) hkListShape::hkListShape(const hkListShapeCinfo* info) {
    m_userData = info->m_userData;
    m_childInfo.m_data = m_childInfoStorage;
    m_childInfo.m_size = 0;
    m_childInfo.m_capacityAndFlags = (s32)0x80000004;
    int n = info->m_childShapes.m_size;
    const u32* filterInfo = info->m_childShapeFilterInfo.m_size == n ? info->m_childShapeFilterInfo.m_data : NULL;
    setShapes(info->m_childShapes.m_data, n, filterInfo);
}

// Releases the children and the owned storage, then hkSerializable's
// destructor inline (unregisters a named object).
// PON_TEST: conv=thiscall ret=void use=list use=mem poke=0x4F000104:{0x0038|0x8038}
// PON_TEST: poke=0x4B000006:{1|2} poke=0x4B100006:{1|3} poke=0x4B200006:1 poke=0x4A600000:0x5B630000
PON_FUNC(0x0019C370) void __thiscall hkListShape_destructor(hkListShape* self) {
    hkSetVftable(self, g_hkListShapeVftable_002B1698);
    for (int i = 0; i < self->m_childInfo.m_size; i++)
        self->m_childInfo.m_data[i].m_shape->removeReference();
    if (self->m_childInfo.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(self->m_childInfo.m_data,
                                             (self->m_childInfo.m_capacityAndFlags & 0x7FFFFFFF) << 3,
                                             HK_MEMCLASS_ARRAY);
    hkSetVftable(self, g_hkSerializableVftable_0029EF2C);
    if (self->m_memSizeAndFlags & 0x8000) {
        self->m_memSizeAndFlags &= 0x7FFF;
        self->vf02(0);
    }
    hkSetVftable(self, g_hkBaseObjectVftable_0029EAFC);
}

// Slot 0: the destructor, then the shape class operator delete (memory class
// 0x22, size from +4) when flag & 1.
// PON_TEST: conv=thiscall args={0|1} ret=ptr use=mem poke=0x4F000104:{0x38|0x8038}
PON_FUNC(0x0019C430) hkListShape* __thiscall hkListShape_deletingDtor(hkListShape* self, u32 flags) {
    hkListShape_destructor(self);
    if (flags & 1)
        hkShape::operator delete(self);
    return self;
}

// ---- reflection (the function table 0x002B1788; cdecl) ---------------------------------------
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x0019CAB0) void hkListShape_getCinfoFunc(const hkListShape* shape, hkListShapeCinfo* info) {
    shape->getCinfo(*info);
}

// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x0019CAC0) void hkListShape_updateFromCinfoFunc(hkListShape* shape, const hkListShapeCinfo* info) {
    shape->updateFromCinfo(*info);
}

// Slot 3: the class description.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0019CAD0) const hkClass* hkListShape::getClassType() {
    return &g_hkListShapeClass_0037B3B0;
}

// Entry 0: a new list shape from an info.
// PON_TEST: args=ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x0019CAE0) hkShape* hkListShape_create(const hkListShapeCinfo* info) {
    return new hkListShape(info);
}

// The default info: no children (arrays empty, not owning storage).
// PON_TEST: conv=thiscall ret=ptr stub=0x00199F50:this
PON_FUNC(0x0019CB40) hkListShapeCinfo::hkListShapeCinfo() {
    m_childShapes.m_data = NULL;
    m_childShapes.m_size = 0;
    m_childShapes.m_capacityAndFlags = (s32)0x80000000;
    m_childShapeFilterInfo.m_data = NULL;
    m_childShapeFilterInfo.m_size = 0;
    m_childShapeFilterInfo.m_capacityAndFlags = (s32)0x80000000;
}

// Entry 1: builds a default info in place (the constructor inline).
// PON_TEST: args={0|0x40000100} ret=void stub=0x00199F50:this
PON_FUNC(0x0019CB70) void hkListShapeCinfo_construct(void* where) {
    if (where) {
        hkListShapeCinfo* info = (hkListShapeCinfo*)new (where) hkShapeCinfo2;
        info->m_childShapes.m_data = NULL;
        info->m_childShapes.m_size = 0;
        info->m_childShapes.m_capacityAndFlags = (s32)0x80000000;
        info->m_childShapeFilterInfo.m_data = NULL;
        info->m_childShapeFilterInfo.m_size = 0;
        info->m_childShapeFilterInfo.m_capacityAndFlags = (s32)0x80000000;
    }
}

// Entry 2: destroys an info (a jump to the game's out-of-line destructor).
// PON_TEST: args=ptr ret=void
PON_FUNC(0x0019CBD0) void hkListShapeCinfo_destruct(void* info) {
    hkListShapeCinfo_destructor_00104F72((hkListShapeCinfo*)info);
}
