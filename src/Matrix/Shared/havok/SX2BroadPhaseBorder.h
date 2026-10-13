// SX2BroadPhaseBorder.h - six AABB phantoms along the faces of the world's
// broad phase (RTTI SX2BroadPhaseBorder: hkReferencedObject,
// hkWorldDeletionListener at +8, hkPhantomOverlapListener at +0xC; vftables
// 0x0029ED70, 0x0029ED64, 0x0029ED58). Whatever touches them has left the
// playable world: loaded objects and actor bodies are removed, actors in a
// phantom are killed, and the rest is reported.
#pragma once
#include "Matrix/Shared/havok/SX2RigidBody.h"

// The property key on a phantom that holds its actor (hypothesis: the
// character controller's phantom).
enum { SX2_PHANTOM_ACTOR_PROPERTY = 0x55C585 };

class SX2BroadPhaseBorder : public hkReferencedObject,
                            public hkWorldDeletionListener,
                            public hkPhantomOverlapListener {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_BORDER)

    SX2BroadPhaseBorder(SX2Physics* physics);                                      // 0x000FB1B3
    ~SX2BroadPhaseBorder();                                                        // 0x000FB6E2
    void worldDeletedCallback(hkWorld* world) override;                            // 0x000FAFDF
    void collidableAddedCallback(const hkCollidableAddedEvent& event) override;    // 0x000FB00F
    void collidableRemovedCallback(const hkCollidableAddedEvent& event) override;  // 0x0016F10B (empty)

    SX2Physics* m_physics;   // 0x10
};
PON_OFFSET(SX2BroadPhaseBorder, m_physics, 0x10);
PON_SIZE(SX2BroadPhaseBorder, 0x14);
