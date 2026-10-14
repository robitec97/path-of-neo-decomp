// SX2WorldBackground.h - the level background body (RTTI SX2WorldBackground,
// vftable 0x0029FAFC), defined with SX2RigidBody's own code (0x0010CE79 on).
// The body of the level's collision mesh (body type 1, motion type 7). Slot
// names descriptive.
#pragma once
#include "Matrix/Shared/havok/SX2RigidBody.h"

class SX2CollisionMesh;
struct SX2MaterialGroup;
struct SX2SurfaceMaterial;

class SX2WorldBackground : public SX2RigidBody {
public:
    SX2WorldBackground(const void* cinfo, SX2CollisionMesh* mesh);   // 0x0010CF6E
    void vf05() override;                         // 0x00023ECD (empty, folded)
    SX2ActorPhysicsView* GetActor() override;     // 0x000187A3: NULL (folded)
    void* GetLoadedObject() override;             // 0x0010CFA0: the material group of the last triangle decoded
    void vf0D(s32 triangle) override;             // 0x0010CFAE: decodes a triangle's material
    s32 vf0E() override;                          // 0x0010CFA7: the mesh

    SX2CollisionMesh* m_mesh;           // 0xB4
    SX2MaterialGroup* m_group;          // 0xB8
    SX2SurfaceMaterial* m_material;     // 0xBC
};
PON_SIZE(SX2WorldBackground, 0xC0);
