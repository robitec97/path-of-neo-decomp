// hkNullCollisionFilter.cpp - Havok library: the null collision filter's
// class-description functions (0x00206EE0-0x00206F89).
//
// Library code reconstructed from the binary. The class is declared in Havok
// part 2's hkdynamics.h (vftables 0x002B1EBC / B8 / B0 / A8 / A4). Its class
// description (0x003969F0, "hkNullCollisionFilter", built by the static
// initializer 0x0021AED0) points at the function table 0x002B9FF4: create
// 0x00206F30, the loaded-object fix-up 0x00206EF0 and three empty slots
// 0x001D66A0. getClassType (vftable slot 3) returns the description.
// hkdynamics.h's config binds ?getClassType@hkNullCollisionFilter@@... to
// 0x00206EE0, so the definition here has its own name (bound by address).
// Names are hypotheses.
#include "havok/hkdynamics/hkdynamics.h"

extern hkClass g_hkNullCollisionFilterClass_003969F0;
PON_REF(0x003969F0, &g_hkNullCollisionFilterClass_003969F0);

// The constructor 0x00206EF0 runs on a loaded object (thiscall, returns this,
// no stores): an out-of-line constructor of Havok part 2's range.
void* __thiscall hkFinishLoadedObjectCtor_001B6570(void* self);
PON_REF(0x001B6570, &hkFinishLoadedObjectCtor_001B6570);

// Slot 3 of vftable 0x002B1EBC.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00206EE0) const hkClass* __thiscall hkNullCollisionFilter_getClassType_00206EE0(
    const hkNullCollisionFilter* self) {
    return &g_hkNullCollisionFilterClass_003969F0;
}

// The description's loaded-object fix-up (cdecl): placement construction on
// the object, NULL tested as MSVC tests a placement new.
// PON_TEST: args={0x40000100|0} ret=void
PON_FUNC(0x00206EF0) void hkNullCollisionFilter_finishLoadedObject_00206EF0(void* object) {
    if (object != NULL)
        hkFinishLoadedObjectCtor_001B6570(object);
}

// The description's create function (cdecl): a new filter (memory class 0x22,
// the inline constructor).
// PON_TEST: ret=ptr poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4C100000
PON_FUNC(0x00206F30) hkNullCollisionFilter* hkNullCollisionFilter_create_00206F30() {
    return new hkNullCollisionFilter;
}
