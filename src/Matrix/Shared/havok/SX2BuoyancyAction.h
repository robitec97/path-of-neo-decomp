// SX2BuoyancyAction.h - floats a rigid body on a water plane (RTTI
// SX2BuoyancyAction: hkUnaryAction; vftables 0x0029ED98, at +8 0x0029ED84).
//
// Every step the body's box shapes (or its single shape) are cut by the plane:
// the submerged part's volume and centroid come from the polyhedral mass
// properties algorithm (projection, face and volume integrals over the faces
// of the clipped box, the box being a static half-edge structure), and an
// upward force proportional to the submerged fraction, less a velocity drag,
// is applied at the centroid; the velocities are damped. Method names are
// descriptive (hypotheses); the integral steps follow the algorithm's usual
// names.
#pragma once
#include "Matrix/Shared/havok/HavokLib.h"

class SX2BuoyancyAction : public hkUnaryAction {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_ACTION)

    SX2BuoyancyAction(hkRigidBody* body);              // 0x000FB71C
    ~SX2BuoyancyAction();                              // 0x000FBE11 (jmp ~hkUnaryAction)
    void applyAction(const void* stepInfo) override;   // 0x000FC67B

    // The integral steps (thiscall; `this` is not used: the state is static).
    void computeProjectionIntegrals(s32 count, const hkVector4* verts);                       // 0x000FB8A5
    void computeFaceIntegrals(s32 count, const hkVector4* plane, const hkVector4* verts);     // 0x000FBB10
    void addFace(s32 count, const hkVector4* plane, const hkVector4* verts);                  // 0x000FBC68
    // out = (centroid * 0.5 / volume... see the .cpp, volume); plane in box space.
    void computeSubmergedVolume(hkVector4* out, const hkVector4* plane, const hkVector4* corners,
                                f32 fullVolume);                                              // 0x000FBE16
    void applyBuoyancyToBox(const hkVector4* plane, const hkTransform* transform, hkShape* shape,
                            const hkTransform* shapeTransform);                               // 0x000FC350
    void applyBuoyancy(const hkVector4& plane);                                               // 0x000FC535

    hkRigidBody* m_body;     // 0x1C: the entity again
    hkVector4 m_plane;       // 0x20: water plane (normal, offset); set by the creator
    f32 m_invVolume;         // 0x30: 1 / the volume of the body's boxes
};
PON_OFFSET(SX2BuoyancyAction, m_body, 0x1C);
PON_OFFSET(SX2BuoyancyAction, m_plane, 0x20);
PON_OFFSET(SX2BuoyancyAction, m_invVolume, 0x30);
