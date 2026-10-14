// SX2CharacterRigidBody.h - the ragdoll of a character (SX2CharacterRigidBody.cpp,
// 0x0010A8DB-0x0010CE78): a tree of nodes over the skeleton's bones, each with
// a box or capsule body (SX2CharacterRigidBody, RTTI) joined to its parent's
// body (SX2BlendAnimationJoint while animated, SX2RagDollJoint once simulated).
//
// Class names from RTTI; SX2CharacterRagdoll and SX2RagdollNode, fields and
// methods are descriptive (hypotheses). SX2CharacterController.h includes this
// header for the ragdoll (its method names with address suffixes are kept).
#pragma once
#include <pon/pon.h>
#include "unknown/VectorMath.h"

class SX2Physics;
class SX2CharacterRigidBody;
class hkRigidBody;
struct SX2CharacterActor;
struct hkVector4;
struct hkQuaternion;

// A bone of the character's skeleton (0x7C bytes; skeleton +0x14 on).
struct SX2SkeletonBone {
    const char* m_name;     // 0x00
    u8 m_04[0x10 - 0x04];
    f32 m_rotation[9];      // 0x10: 3x3 rotation (rows)
    u8 m_34[0x74 - 0x34];
    s16 m_parent;           // 0x74: parent bone index
    u8 m_76[0x7C - 0x76];
};
PON_OFFSET(SX2SkeletonBone, m_parent, 0x74);
PON_SIZE(SX2SkeletonBone, 0x7C);

class SX2CharacterRagdoll;

// A node of the ragdoll tree (0x18 bytes). The tree is walked depth first with
// a stack of 32 nodes; the methods run on the root node.
struct SX2RagdollNode {
    s32 m_index;                    // 0x00: index into the ragdoll's bone matrices
    const SX2SkeletonBone* m_bone;  // 0x04
    SX2RagdollNode* m_child;        // 0x08: first child
    SX2RagdollNode* m_parent;       // 0x0C
    SX2RagdollNode* m_next;         // 0x10: next sibling
    SX2CharacterRigidBody* m_body;  // 0x14: NULL for bones without a body

    void RemoveFromWorld();                                                  // 0x0010AC51
    void AddToWorld(SX2Physics* physics, SX2CharacterRagdoll* ragdoll);      // 0x0010AF13
    void DriveBody(const hkVector4& position, const hkQuaternion& rotation, f32 invDeltaTime,
                   SX2CharacterRigidBody* body);                             // 0x0010B6AB (this unused)
    void Drive(SX2CharacterRagdoll* ragdoll);                                // 0x0010B843
    void ReadBack(SX2CharacterRagdoll* ragdoll);                             // 0x0010B9DD
    void Reset(SX2Physics* physics, SX2CharacterRagdoll* ragdoll);           // 0x0010BBAE
};
PON_SIZE(SX2RagdollNode, 0x18);

// The 0x318-byte ragdoll of a character (SX2CharacterController.cpp creates it).
class SX2CharacterRagdoll {
public:
    SX2CharacterRagdoll(SX2CharacterActor* actor, SX2Physics* physics);   // 0x0010C084
    ~SX2CharacterRagdoll();                                               // 0x0010B077
    void Deactivate_0010B698();                                           // leaves the world
    void Remove_0010BDDF();                                               // back to simulated joints
    void Update_0010BE05(f32 deltaTime, s32 matrices);                    // one frame with the pose

    const SX2SkeletonBone* FindBone(const char* name);                    // 0x0010ACF5
    Mat4 GetBoneMatrix(const SX2SkeletonBone* bone);                      // 0x0010AD39
    Mat4 GetMidMatrix(const SX2SkeletonBone* a, const SX2SkeletonBone* b);     // 0x0010AE26
    f32 GetBoneLength(const SX2SkeletonBone* a, const SX2SkeletonBone* b);     // 0x0010AEA1

    SX2CharacterActor* m_actor;   // 0x00
    SX2Physics* m_physics;        // 0x04
    s32 m_active;                 // 0x08: the bodies are in the world
    f32 m_invDeltaTime;           // 0x0C
    Mat4* m_matrices;             // 0x10: the pose's bone matrices (during Update)
    u32 m_14;                     // 0x14: 1 = the bodies follow the animation, 0 = simulated
    union {
        SX2RagdollNode m_nodes[32];   // 0x18: 16 bone nodes, then end nodes of leaf bones
        struct {
            u8 m_18[0x2C - 0x18];
            hkRigidBody* m_root;      // 0x2C: the root node's body (SX2CharacterController.cpp)
        };
    };
};
PON_OFFSET(SX2CharacterRagdoll, m_nodes, 0x18);
PON_SIZE(SX2CharacterRagdoll, 0x318);
