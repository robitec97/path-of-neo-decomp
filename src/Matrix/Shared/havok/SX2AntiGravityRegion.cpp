// SX2AntiGravityRegion.cpp - anti-gravity regions (0x000FA698-0x000FA7D1).
//
// No __FILE__ string: the file name follows the class (hypothesis). Its .rdata
// is the per-file copy of pi at 0x0029EAC4 followed by the class's vftable; the
// next file (SX2BaseSystem.cpp) starts with the hkBaseObject vftable. The bodies
// get or lose their SX2AntiGravityAction through SX2AntiGravityAction.cpp.
#include "Matrix/Shared/havok/SX2AntiGravityRegion.h"

// ---- test fixtures --------------------------------------------------------------
// "coll": a collidable (argument 0x40000100) owned by a rigid body (0x40100100)
// or by something else, whose motion (0x40200100) has a real vftable; its type
// (slot 6) comes from the stub.
// PON_FIXTURE coll: poke=0x40000118:{1|1|1|2|0} poke=0x40000120:{0x40100100|0x40100100|0}
// PON_FIXTURE coll: poke=0x4010013C:0x40200100 poke=0x40200100:0x002B2620 stub=0x001ACCA0:{2|7|6|6|0|1}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x000FA698) SX2AntiGravityRegion::SX2AntiGravityRegion(const hkAabbPhantomCinfo* info) : hkAabbPhantom(info) {
    ;
}

// A body enters the region.
// PON_TEST: conv=thiscall args=ptr,int ret=void use=coll
PON_FUNC(0x000FA6B0) void SX2AntiGravityRegion::addOverlappingCollidable(hkCollidable* collidable, int) {
    hkRigidBody* body = hkGetRigidBody(collidable);
    if (body && body->m_motion->getType() != 7 && body->m_motion->getType() != 6)
        SX2AntiGravityAction::AddToBody(body);
}

// A body leaves the region.
// PON_TEST: conv=thiscall args=ptr ret=void use=coll
PON_FUNC(0x000FA6EB) void SX2AntiGravityRegion::removeOverlappingCollidable(hkCollidable* collidable) {
    hkRigidBody* body = hkGetRigidBody(collidable);
    if (body && body->m_motion->getType() != 7 && body->m_motion->getType() != 6)
        SX2AntiGravityAction::RemoveFromBody(body);
}

// Releases every body still inside, then ~hkAabbPhantom. The motion's getType
// (0x001ACCA0, `mov eax, 2; ret`) takes no argument; the harness counts the
// register the original pushed before the loop as one (library body unknown to
// it), hence the argmask.
// PON_TEST: conv=thiscall ret=void seeds=96 argmask=0x001ACCA0:0:0 poke=0x4F000180:0x4E000000 poke=0x4F000184:{0|1|2|3}
// PON_TEST: poke=0x4E000000:0x40000100 poke=0x4E000004:0x40400100 poke=0x4E000008:0x40000100
// PON_TEST: poke=0x40400118:{2|1} poke=0x40400120:0x40100100 use=coll
PON_FUNC(0x000FA726) SX2AntiGravityRegion::~SX2AntiGravityRegion() {
    for (s32 i = 0; i < m_overlappingCollidables.m_size; i++) {
        hkRigidBody* body = hkGetRigidBody(m_overlappingCollidables.m_data[i]);
        if (body && body->m_motion->getType() != 7 && body->m_motion->getType() != 6)
            SX2AntiGravityAction::RemoveFromBody(body);
    }
}
// 0x000FA7AA is the scalar deleting destructor (config/generated_functions.d).
