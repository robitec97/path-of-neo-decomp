// hkContactConstraint.cpp - Havok library (hkdynamics): the contact
// constraint that the quality-1 contact manager embeds (0x001B60D0-0x001B656F),
// and three folded one-line functions the library's vftables share.
//
// Library code reconstructed from the binary (no RTTI, no strings). The
// object is an hkConstraint (SX2Constraints.h: hkSerializable, the entity
// listener at +8; memory class 0x27): vftable 0x002B33C4 (slots 0x001B6540,
// 0x001829E0, 0x00182A10, 0x001B60E0, 0x001B60D0, 0x001B60E0, 0x001B60E0,
// 0x00198BF0, 0x001B60F0, 0x001B6260, 0x001B6200), listener vftable 0x002B33B4
// (0x001B6530, then three 0x001B60D0). Its constructor 0x001B6470 is called by
// 0x001B3100 (the contact manager's, part 2's range), its destructor is
// 0x001B2FC0 (likewise). It keeps the contact points (+0x34, 0x20 bytes each,
// in the order they were added), one properties entry per point (+0x90, 0x1C
// bytes, storage for four in place), a map from contact point ids to indices
// (+0x20, bytes, 0xFF = free) and the Jacobian builder's runtime data (+0x50).
// Its slot 9 builds the Jacobians with 0x0020F740 (hkJacobianBuilder.cpp).
// Names are hypotheses (docs/findings/hkJacobianBuilder.md, "0x0020F740 is NOT
// dead").
#include "havok/hkdynamics/hkdynamics.h"

// ---- the object -------------------------------------------------------------------------------
// A contact point (0x20 bytes; written by the contact manager).
struct hkContactPointData {
    u32 m_data[8];
};
PON_SIZE(hkContactPointData, 0x20);

// The per-point data the Jacobian builder reads (0x1C bytes).
struct hkContactPointProperties {
    u32 m_00;           // 0x00: cleared for a new point
    u32 m_04;           // 0x04: cleared for a new point
    u8 m_08[0x18 - 0x08];
    u16 m_coupled;      // 0x18: 1 when the previous point's is 0 (points are paired)
    u16 m_1A;
};
PON_SIZE(hkContactPointProperties, 0x1C);

struct hkContactConstraint {
    const void* const* m_vtable;           // 0x00
    u16 m_memSizeAndFlags;                 // 0x04
    s16 m_referenceCount;                  // 0x06
    const void* const* m_listenerVtable;   // 0x08
    u32 m_0C;                              // 0x0C-0x18: hkConstraint's (cleared)
    u32 m_10;
    hkSimulationIsland* m_owner;           // 0x14: the island (its hkConstraintOwner slots 2 / 3)
    u32 m_18;
    u32 m_1C;
    hkArray<u8> m_idToIndex;               // 0x20: contact point id -> index (0xFF free)
    u8 m_idStorage[8];                     // 0x2C
    hkArray<hkContactPointData> m_points;  // 0x34
    u8 m_40[0x50 - 0x40];
    u32 m_runtimeFlags;                    // 0x50: the Jacobian builder's runtime data (0x40 bytes)
    u32 m_runtime54[7];                    // 0x54
    u32 m_tangent[4];                      // 0x70: (1, 2, 3) / |(1, 2, 3)|, w as z
    u8 m_80[0x90 - 0x80];
    hkArray<hkContactPointProperties> m_properties;   // 0x90
    hkContactPointProperties m_propertyStorage[4];    // 0x9C
};
PON_OFFSET(hkContactConstraint, m_idToIndex, 0x20);
PON_OFFSET(hkContactConstraint, m_points, 0x34);
PON_OFFSET(hkContactConstraint, m_runtimeFlags, 0x50);
PON_OFFSET(hkContactConstraint, m_properties, 0x90);
PON_SIZE(hkContactConstraint, 0x10C);

// ---- data and other files' functions ------------------------------------------------------------
extern const void* const g_hkEntityListenerVftable_002B1FCC[];
PON_REF(0x002B1FCC, &g_hkEntityListenerVftable_002B1FCC);
extern const void* const g_hkContactConstraintListenerVftable_002B33B4[];
PON_REF(0x002B33B4, &g_hkContactConstraintListenerVftable_002B33B4);
extern const void* const g_hkContactConstraintVftable_002B33C4[];
PON_REF(0x002B33C4, &g_hkContactConstraintVftable_002B33C4);

// The destructor (part 2's range: frees the three arrays, then ~hkConstraint).
void __thiscall hkContactConstraint_dtor_001B2FC0(hkContactConstraint* self);
PON_REF(0x001B2FC0, &hkContactConstraint_dtor_001B2FC0);
// The contact constraint's Jacobian builder (hkconstraintsolver/hkJacobianBuilder.cpp, cdecl).
void hkJacobianBuilder_contact_0020F740(const void* points, int numPoints, void* properties, void* runtime,
                                        const void* in, void* out);
PON_REF(0x0020F740, &hkJacobianBuilder_contact_0020F740);

int __thiscall hkContactConstraint_allocateId_001B6290(hkArray<u8>* map, u8 index);
void* __thiscall hkContactConstraint_deletingDtor_001B6540(hkContactConstraint* self, unsigned int flags);

enum { HK_MEMCLASS_CONSTRAINT = 0x27 };

// ---- test fixtures --------------------------------------------------------------------------------
// "contact": `this` is a contact constraint with 1-4 points: the id map in
// place (ids 0-7, some free), the points and properties arrays in place
// (capacity 4 or full), the island (vftable 0x002B2FDC) as owner.
// PON_FIXTURE contact: poke=0x4F000114:0x40400100 poke=0x40400100:0x002B2FDC
// PON_FIXTURE contact: poke=0x4F000120:0x4F00012C poke=0x4F000124:{8|5|0} poke=0x4F000128:0x80000008
// PON_FIXTURE contact: poke=0x4F00012C:{0x02FF0100|0x0100FF02|0xFFFFFFFF|0x03020100} poke=0x4F000130:{0xFF03FFFF|0x0302FFFF|0xFFFFFF00}
// PON_FIXTURE contact: poke=0x4F000134:0x4D000000 poke=0x4F000138:{2|3|4|1|0} poke=0x4F00013C:{0x80000004|4|0x80000002}
// PON_FIXTURE contact: poke=0x4F000150:{0|0x10|7}
// PON_FIXTURE contact: poke=0x4F000190:{0x4F00019C|0x4F00019C|0x4D300000} poke=0x4F000194:{2|3|4|1} poke=0x4F000198:{0x80000004|4|0x80000002}
// PON_FIXTURE contact: poke=0x4F0001B4:{0|1} poke=0x4F0001D0:{0|1} poke=0x4F0001EC:{0|1} poke=0x4F000208:{0|1}

// ---- folded one-line functions ------------------------------------------------------------------

// `ret 4`: every vftable slot that ignores its one argument (hkSerializable's
// slot 4, the motions' slots 11 / 12 / 23 / 25 / 27 / 28 of the keyframed
// ones, broad phase and entity listener slots, ...).
// PON_TEST: conv=thiscall args=ptr ret=void seeds=4
PON_FUNC(0x001B60D0) void __thiscall hkIgnoreOneArgument_001B60D0(void* self, const void* argument) {
}

// `return 0` (no arguments): the contact constraint's slots 3, 5 and 6 and
// many other library slots and direct calls (CRI too).
// PON_TEST: conv=thiscall ret=int seeds=4
PON_FUNC(0x001B60E0) int __thiscall hkReturnZero_001B60E0(const void* self) {
    return 0;
}

// The contact constraint's slot 8: its type (11).
// PON_TEST: conv=thiscall ret=int seeds=4
PON_FUNC(0x001B60F0) int __thiscall hkContactConstraint_getType_001B60F0(const hkContactConstraint* self) {
    return 0xB;
}

// ---- the contact constraint ---------------------------------------------------------------------

// Removes the point with this id: its properties entry (the later ones move
// down; the moved-into entry is no longer coupled), the last point, the id
// (ids of later points renumbered), and tells the island the solver space it
// no longer needs (one row and the pair coupling when two points were left).
// PON_TEST: conv=thiscall args={0|1|2|3|4|5|6|7} ret=void use=contact seeds=96
// PON_TEST: deref=0x001AFE90:1:16
PON_FUNC(0x001B6100) void __thiscall hkContactConstraint_removeContactPoint_001B6100(hkContactConstraint* self,
                                                                                    u16 id) {
    u8* slot = &self->m_idToIndex.m_data[id];
    int index = *slot;
    *slot = 0xFF;
    int n = self->m_properties.m_size;
    hkConstraintInfo info;
    info.m_data[0] = 0;
    info.m_data[1] = 0;
    info.m_data[2] = 0;
    info.m_data[3] = 0;
    if (n == 2) {
        info.m_data[2] = 4;
        info.m_data[1] = 0x20;
        info.m_data[3] = 1;
    }
    n--;
    for (int i = index; i < n; i++)
        self->m_properties.m_data[i] = self->m_properties.m_data[i + 1];
    self->m_properties.m_data[index].m_coupled = 0;
    self->m_properties.m_size = n;
    self->m_points.m_size--;
    for (int i = self->m_idToIndex.m_size - 1; i >= 0; i--) {
        u8* p = &self->m_idToIndex.m_data[i];
        if (*p != 0xFF && *p > index)
            (*p)--;
    }
    info.m_data[1] += 0x30;
    info.m_data[2] += 4;
    info.m_data[3] += 1;
    self->m_owner->removeConstraintInfo((hkConstraint*)self, info);
    self->m_runtimeFlags |= 5;
}

// Slot 10: the solver space for the points (Jacobian bytes, schema bytes,
// rows; the pair coupling from two points on).
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000194:{0|1|2|3|4|-1}
PON_FUNC(0x001B6200) void __thiscall hkContactConstraint_getConstraintInfo_001B6200(const hkContactConstraint* self,
                                                                                    hkConstraintInfo& info) {
    info.m_data[0] = 0;
    info.m_data[1] = 0;
    info.m_data[3] = 0;
    info.m_data[2] = 0x18;
    int n = self->m_properties.m_size;
    info.m_data[0] = n * 0x30 + 0x80;
    int rows = n + 2;
    int bytes = rows * 0x30;
    int schema = n * 4 + 0x2C;
    info.m_data[1] = bytes;
    info.m_data[2] = schema;
    info.m_data[3] = rows;
    if (n >= 2) {
        info.m_data[1] = bytes + 0x20;
        info.m_data[2] = schema + 4;
        info.m_data[3] = rows + 1;
    }
}

// Slot 9: the Jacobians of the points (the builder's input and output).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void
PON_FUNC(0x001B6260) void __thiscall hkContactConstraint_buildJacobian_001B6260(hkContactConstraint* self,
                                                                               const void* in, void* out) {
    hkJacobianBuilder_contact_0020F740(self->m_points.m_data, self->m_points.m_size, self->m_properties.m_data,
                                       &self->m_runtimeFlags, in, out);
}

// A new id for a point index: the last free (0xFF) slot of the map, else a
// new one at the end.
// PON_TEST: conv=thiscall this=0x4F000120 args={0|1|3|7} ret=int seeds=96 poke=0x4F000120:0x4F00012C
// PON_TEST: poke=0x4F000124:{8|8|5|0|2} poke=0x4F000128:{0x80000008|0x80000008|8}
// PON_TEST: poke=0x4F00012C:{0x03020100|0x02FF0100|0xFFFFFFFF} poke=0x4F000130:{0x07060504|0xFF03FFFF|0x0302FFFF}
// PON_TEST: out=0x00184D90:0@0:{0x4D200000}
PON_FUNC(0x001B6290) int __thiscall hkContactConstraint_allocateId_001B6290(hkArray<u8>* map, u8 index) {
    for (int i = map->m_size - 1; i >= 0; i--) {
        if (map->m_data[i] == 0xFF) {
            map->m_data[i] = index;
            return i;
        }
    }
    hkArray_pushBack(*map, index);
    return map->m_size - 1;
}

// Adds a point at the end: tells the island the solver space it needs, grows
// the points, inserts a properties entry at the point's index (cleared;
// coupled to an uncoupled previous point) and returns the point's id. The
// point and its properties are returned through the arguments.
// PON_TEST: conv=thiscall args=ptr,ptr ret=int use=contact seeds=96
// PON_TEST: deref=0x001AFE40:1:16 out=0x00184D20:0@0:{0x4D100000}
PON_FUNC(0x001B62F0) int __thiscall hkContactConstraint_addContactPoint_001B62F0(hkContactConstraint* self,
                                                                                hkContactPointData** pointOut,
                                                                                hkContactPointProperties** propertiesOut) {
    int n = self->m_properties.m_size;
    hkConstraintInfo info;
    info.m_data[0] = n * 0x30 + 0xB0;
    int bytes = 0;
    int schema = 0;
    int rows = 0;
    if (n == 1) {
        schema = 4;
        bytes = 0x20;
        rows = n;
    }
    info.m_data[1] = bytes + 0x30;
    info.m_data[2] = schema + 4;
    info.m_data[3] = rows + 1;
    self->m_owner->addConstraintInfo((hkConstraint*)self, info);
    self->m_runtimeFlags |= 6;

    int index = self->m_points.m_size;
    hkArray_setSize(self->m_points, index + 1);
    hkContactPointData* point = &self->m_points.m_data[index];

    int count = self->m_properties.m_size;
    int newCount = count + 1;
    int move = count - index;
    int cap = self->m_properties.m_capacityAndFlags & 0x7FFFFFFF;
    if (cap < newCount) {
        cap += cap;
        if (newCount >= cap)
            cap = newCount;
        hkArrayUtil::reserve(&self->m_properties, cap, sizeof(hkContactPointProperties));
    }
    hkContactPointProperties* entries = self->m_properties.m_data + index;
    for (int i = move - 1; i >= 0; i--)
        entries[i + 1] = entries[i];
    self->m_properties.m_size = newCount;
    hkContactPointProperties* p = self->m_properties.m_data + index;
    p->m_00 = 0;
    p->m_04 = 0;
    p->m_coupled = 0;
    if (index > 0 && p[-1].m_coupled == 0)
        p->m_coupled = 1;
    *pointOut = point;
    *propertiesOut = p;
    return hkContactConstraint_allocateId_001B6290(&self->m_idToIndex, (u8)index);
}

// The constructor (inline hkConstraint part: reference count, the entity
// listener's vftable, cleared fields): empty arrays with their in-place
// storage, the runtime data with the initial tangent.
// PON_TEST: conv=thiscall ret=ptr seeds=8
PON_FUNC(0x001B6470) hkContactConstraint* __thiscall hkContactConstraint_ctor_001B6470(hkContactConstraint* self) {
    self->m_referenceCount = 1;
    self->m_listenerVtable = g_hkEntityListenerVftable_002B1FCC;
    self->m_vtable = g_hkContactConstraintVftable_002B33C4;
    self->m_listenerVtable = g_hkContactConstraintListenerVftable_002B33B4;
    self->m_owner = NULL;
    self->m_10 = 0;
    self->m_0C = 0;
    self->m_18 = 0;
    self->m_idToIndex.m_size = 0;
    self->m_idToIndex.m_capacityAndFlags = (s32)0x80000008;
    self->m_idToIndex.m_data = self->m_idStorage;
    self->m_points.m_data = NULL;
    self->m_points.m_size = 0;
    self->m_points.m_capacityAndFlags = (s32)0x80000000;
    self->m_runtimeFlags = 0;
    for (int i = 0; i < 7; i++)
        self->m_runtime54[i] = 0;
    self->m_tangent[0] = 0x3E88D677;   // 0.267
    self->m_tangent[1] = 0x3F08D677;   // 0.534
    self->m_tangent[2] = 0x3F4D41B3;   // 0.802
    self->m_tangent[3] = 0x3F4D41B3;
    self->m_properties.m_size = 0;
    self->m_properties.m_capacityAndFlags = (s32)0x80000004;
    self->m_properties.m_data = self->m_propertyStorage;
    for (int i = 0; i < 4; i++) {
        self->m_propertyStorage[i].m_00 = 0;
        self->m_propertyStorage[i].m_04 = 0;
    }
    return self;
}

// Slot 0 of the listener vftable 0x002B33B4: the adjustor thunk to the
// deleting destructor (this - 8).
// PON_TEST: conv=thiscall this=0x4F000108 args={0|1} ret=ptr
PON_FUNC(0x001B6530) void* __thiscall hkContactConstraint_listenerDeletingDtor_001B6530(void* listener,
                                                                                       unsigned int flags) {
    return hkContactConstraint_deletingDtor_001B6540((hkContactConstraint*)((u8*)listener - 8), flags);
}

// Slot 0: the destructor, then the constraint's operator delete (memory class 0x27).
// PON_TEST: conv=thiscall args={0|1} ret=ptr poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: poke=0x4F000104:{0x10C|0x810C}
PON_FUNC(0x001B6540) void* __thiscall hkContactConstraint_deletingDtor_001B6540(hkContactConstraint* self,
                                                                               unsigned int flags) {
    hkContactConstraint_dtor_001B2FC0(self);
    if (flags & 1)
        g_hkMemory_0037B1A0->deallocateChunk(self, self->m_memSizeAndFlags, HK_MEMCLASS_CONSTRAINT);
    return self;
}
