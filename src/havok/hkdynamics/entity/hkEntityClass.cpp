// hkEntityClass.cpp - Havok dynamics library: hkEntity's class description
// slot (0x001AFA80).
//
// The first function of the object that holds hkEntity's reflection data
// (.rdata 0x002B2D6C-: the ResponseType enum, the members collisionResponse /
// processContactCallbackDelay, "hkEntity" 0x002B2E60) and hkWorldObject's;
// the rest of its code (the construction infos' constructors 0x001AFA90 /
// 0x001AFAC0 and the entity callback utility) is reconstructed in
// src/havok/hkdynamics/entity/util/hkEntityCallbackUtil.cpp. Kept apart
// because that file's owner works on it in parallel.
#include "havok/hkdynamics/hkdynamics.h"

extern hkClass g_hkEntityClass_0037B5CC;
PON_REF(0x0037B5CC, &g_hkEntityClass_0037B5CC);

// hkEntity's slot 3 (vftable 0x002B1E30): the class description (hkClass
// "hkEntity", 0x0037B5CC).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001AFA80) const hkClass* __thiscall hkEntity_getClassType_001AFA80(const hkEntity* self) {
    return &g_hkEntityClass_0037B5CC;
}
