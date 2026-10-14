// SX2Physics.h - the game's physics manager (RTTI SX2Physics, vftable 0x0029F560;
// Z:\M3\Code\Matrix\Shared\havok\SX2Physics.cpp, 0x00102E25-0x0010A6B8) and the
// small classes of that file: SX2EntityActivationListener (0x0029F53C),
// SX2ConstraintListener (0x0029F54C), SX2KeyFrameObjHeaderBody (0x0029F454),
// the Havok header code it emitted, and the SU list / tree instances it uses.
//
// The physics manager lives at GamePointers+0x1BC. Methods and fields are named
// descriptively (hypotheses) unless a string or RTTI gives the name; names other
// files already use (RemoveRigidBody_00104304, ...) are kept.
//
// This header is included by SX2RigidBody.h (the other havok files see the
// class through it); only pointers to SX2RigidBody.h's types are used here.
#pragma once
#include "Matrix/Shared/havok/HavokLib.h"

#ifndef SU_LINKLIST_FILE
#define SU_LINKLIST_FILE "z:\\m3\\code\\matrix\\shared\\havok\\../../../SU/SU_LinkList.h"
#define SX2PHYSICS_OWNS_LINKLIST_FILE 1
#endif
#include "SU/SU_LinkList.h"
#include "unknown/SUTree.h"

struct SX2ActorPhysicsView;
class SX2Physics;
class SX2PhysicsError;
SX2Physics* SX2Physics_Create(void* level);   // 0x0010A5F9
s32 SX2Physics_Destroy(SX2Physics* physics);  // 0x001032DB
class SX2CollisionMesh;
class SX2CollisionFilter;
class SX2ContactEventHandler;
class hkConstraint;
class hkPhantom;

// ---- Havok header code ------------------------------------------------------------------
// The two words of a body pair (the list at SX2Physics+0xE4).
struct SX2BodyPair {
    hkRigidBody* m_a;
    hkRigidBody* m_b;
    SX2BodyPair() : m_a(NULL), m_b(NULL) {}
    bool IsEqual(const SX2BodyPair& other) const;   // 0x00102E6D
};
// The list's comparison (0x00103864, cdecl, out of line).
BOOL operator==(const SX2BodyPair& a, const SX2BodyPair& b);

// An hkArray member: the inline hkArray destructor returns owned storage
// (capacity word >= 0) to memory class 0x12.
template <class T>
struct hkArrayMember : public hkArray<T> {
    ~hkArrayMember() {
        if ((this->m_capacityAndFlags & 0x80000000) == 0)
            g_hkMemory_0037B1A0->deallocateChunk(this->m_data, (this->m_capacityAndFlags & 0x7FFFFFFF) * sizeof(T),
                                                 0x12);
    }
};

// ---- the tree of SX2Physics+0xB4 ----------------------------------------------------------
// SUTree.h's template part for an unsigned key: nodes {SUTreeNode, key, payload}
// (0x18 bytes, as LouieTree<LouieRenderObject*>, whose AddBlock 0x00148366 the
// linker folded with this instance's), blocks of m_growBy nodes, an overflow
// tree at +0x14. The payload is a reference-counted Havok object (shapes cached
// by a hash of their parameters; see SX2Physics.cpp).
struct SX2ShapeTreeNode {
    SUTreeNode m_link;               // 0x00
    u32 m_key;                       // 0x10
    hkReferencedObject* m_shape;     // 0x14
};
struct SX2ShapeTree {
    SX2ShapeTreeNode* m_pool;        // 0x00
    s32 m_capacity;                  // 0x04
    SX2ShapeTreeNode* m_root;        // 0x08
    s32 m_count;                     // 0x0C
    SX2ShapeTreeNode* m_free;        // 0x10
    SX2ShapeTree* m_next;            // 0x14: overflow tree
    s32 m_canGrow;                   // 0x18
    s32 m_growBy;                    // 0x1C: 10

    SX2ShapeTree() {
        m_pool = NULL;
        m_next = NULL;
        m_growBy = 10;
        Clear();
    }
    ~SX2ShapeTree() { Clear(); }
    void Clear();                                      // 0x00104199
    SX2ShapeTreeNode* Find(u32 key);                   // 0x000A9043 (folded, SX3MaterialLibrary.cpp)
    void Insert(SX2ShapeTreeNode* node, u32 key);      // 0x001037D1
    void AddBlock(s32 count);                          // 0x00148366 (folded, LouieViewport.cpp)
    void Grow(s32 count);                              // 0x001044FB
    SX2ShapeTreeNode* GetFreeNode();                   // 0x001058C9
};
PON_SIZE(SX2ShapeTree, 0x20);

// ---- listeners --------------------------------------------------------------------------
class hkEntityActivationListener {
public:
    virtual ~hkEntityActivationListener() { ; }
    virtual void entityDeactivatedCallback(hkEntity* entity);   // slot 1 (pure)
    virtual void entityActivatedCallback(hkEntity* entity);     // slot 2 (pure)
};

// Deactivation (slot 1) calls the body's slot 6 with the manager; activation is
// the library's empty 0x0016F10B (0x00103AE4.. no override).
class SX2EntityActivationListener : public hkEntityActivationListener {
public:
    SX2EntityActivationListener(SX2Physics* physics) : m_physics(physics) {}
    ~SX2EntityActivationListener();                              // 0x00104134
    void entityDeactivatedCallback(hkEntity* entity) override;   // 0x001037BB
    SX2Physics* m_physics;   // 0x04
};

class hkConstraintListener {
public:
    virtual ~hkConstraintListener() { ; }
    virtual void constraintAddedCallback(hkConstraint* constraint);     // slot 1 (pure)
    virtual void constraintRemovedCallback(hkConstraint* constraint);   // slot 2 (pure)
    virtual void constraintBrokenCallback(void* event);                 // slot 3 (pure)
};

// Registered with the world by its constructor (0x001A6440); slot 3 hands
// broken constraints to the manager (0x001055D6).
class SX2ConstraintListener : public hkConstraintListener {
public:
    SX2ConstraintListener(SX2Physics* physics);                  // 0x0010413B
    ~SX2ConstraintListener();                                    // 0x00104192
    void constraintBrokenCallback(void* event) override;         // 0x001058A3
    SX2Physics* m_physics;   // 0x04
};

// ---- game objects as the manager sees them ----------------------------------------------------
// The physics handle of a level object: -1 / -2 mark objects without a body
// (hypothesis: not created yet / removed); otherwise +4 is the body.
struct SX2PhysicsHandle {
    u32 m_00;
    hkRigidBody* m_body;       // 0x04
};
// The record an object keeps at +0x80: the handle, then the kind (0 / 1 bodies,
// 3, 4, 0x64 / 0x65 constraints; see SX2PhysicsRecord_GetKind).
struct SX2PhysicsRecord {
    SX2PhysicsHandle* m_handle;   // 0x00
    u32 m_kind;                   // 0x04
    f32 m_mass;                   // 0x08: mass (not above 0.1: static)
    f32 m_0C;                     // 0x0C: < 0.5: the body is created at start-up
    f32 m_10;                     // 0x10
    f32 m_14;                     // 0x14
    u8 m_18[0x20 - 0x18];
    f32 m_flags;                  // 0x20: bit flags kept in a float (2: ..., 8: added while loading)
    f32 m_shapeType;              // 0x24: 0 box, 1 sphere, 2 cylinder, 3 capsule, 5 group (a float)
    // (joints: +8 / +0xC limits in degrees, +0x10 strength, +0x14 break threshold)
    struct SX2PhysicsObject* m_group;   // 0x28: first object of the object's group
    struct SX2PhysicsObject* m_next;    // 0x2C: next object of the group
};
s32 SX2PhysicsRecord_GetKind(const SX2PhysicsRecord* record);   // 0x0010330F
// An object's definition (object +0x6C): +4 the name, +0x70 / +0x7C the
// bounding box in game space.
struct SX2ObjectDef {
    u8 m_00[4];
    char m_name[0x6C];            // 0x04
    struct { f32 x, y, z; } m_min;   // 0x70
    struct { f32 x, y, z; } m_max;   // 0x7C
};
// A level object (only the fields the manager uses).
struct SX2ObjectKeyframes {
    u8 m_00[0x4C];
    s32 m_4C;                     // 0x4C: keyframed when set
};
struct SX2PhysicsObject {
    u8 m_00[0x50];                // 0x00: the object's matrix (a Mat4)
    u8 m_50[2];
    u8 m_flags52;                 // 0x52: bit 2: activated with its keyframe action
    u8 m_53[0x58 - 0x53];
    u32 m_58;                     // 0x58: key of the group's shape (on the group's first object)
    u8 m_5C[0x64 - 0x5C];
    union {
        u8* m_64;                     // 0x64: +4 a packed matrix (relative placement)
        SX2ObjectKeyframes* m_keyframes;
    };
    struct SX2PhysicsObject* m_68;    // 0x68: a joint's other object
    SX2ObjectDef* m_def;          // 0x6C
    u8 m_70[0x80 - 0x70];
    SX2PhysicsRecord* m_record;   // 0x80
    u8 m_84[0x90 - 0x84];
};
PON_SIZE(SX2PhysicsObject, 0x90);
typedef SX2PhysicsObject SX2PhysicsObjectDef;
// The level's sectors (0xF0 bytes each) and their objects (0x90 bytes each).
struct SX2LevelSector {
    u8 m_00[0x30];
    s32 m_numObjects;               // 0x30
    u8 m_34[0x68 - 0x34];
    SX2PhysicsObject* m_objects;    // 0x68
    u8 m_6C[0xF0 - 0x6C];
};
PON_SIZE(SX2LevelSector, 0xF0);
struct SX2Level {
    u8 m_00[0x4C];
    s32 m_numSectors;               // 0x4C
    u8 m_50[0x9C - 0x50];
    SX2LevelSector* m_sectors;      // 0x9C
};
// The state object of a body (body +0x54; SX2KeyframeBodyAction tests state 2).
class SX2BodyStateObject {
public:
    virtual void s00();
    virtual void s01();
    virtual void s02();
    virtual void s03();
    virtual void s04();
    virtual void s05();
    virtual void s06();
    virtual s32 GetState();   // slot 7 (+0x1C): 1 dynamic, 2 frozen (hypothesis)
};
struct SX2BodyStateView {
    u8 m_00[0x54];
    SX2BodyStateObject* m_state;   // 0x54
};
// The simulation island's active byte (+0x29).
struct hkIslandActiveView {
    u8 m_00[0x29];
    u8 m_active;
};
struct hkConstraintPhysicsView;

// ---- SX2Physics -------------------------------------------------------------------------------
class SX2Physics {
public:
    SX2Physics(void* level);                                   // 0x0010A138
    virtual ~SX2Physics();                                     // 0x001045D8 (deleting 0x0010590F)

    void RemoveRigidBody_00104304(hkRigidBody* body);       // queues the body (array at +0x44)
    void RemoveLoadedObject_001043ED(void* object, s32 a2);
    void RemoveActorBody_00105000(SX2ActorPhysicsView* actor);   // its m_body, if any
    // The level ray query (SX3Collide.cpp's SXCollisionWorld::Sweep).
    void CastRay(struct SX2RayQuery* query, s32 a3, s32 a4, u32 maskA, u32 maskB);   // 0x001032EE
    // Moves the end of a constraint held by `body` to the world (0x00103346) or
    // back to the body (0x00103514).
    void ReleaseConstraintEnd(hkConstraintPhysicsView* constraint, hkRigidBody* body, u8 isBodyA);
    void AttachConstraintEnd(hkConstraintPhysicsView* constraint, hkRigidBody* body, u8 isBodyA);
    void SetObjectFrozen(SX2PhysicsObject* object, u8 frozen);   // 0x001036DC
    void RemovePhantom(hkPhantom* phantom);                      // 0x00103792
    void ApplyImpulse(SX2PhysicsObject* object, const struct Vec3* point, const struct Vec3* impulse);   // 0x00103D7E
    void AddBody(class SX2RigidBody* body, u8* reattached, u8 force);   // 0x00103E37
    void FlushRemovedBodies();         // 0x00104072
    void FlushRemovedConstraints();    // 0x001040BD
    void FlushRemovedActions();        // 0x001040EE
    void UpdateActiveBodies();         // 0x00104279
    void RemoveConstraint(hkConstraint* constraint);   // 0x00104370
    void ActionFired(class hkAction* action);          // 0x0010439E
    s32 CountObjectsInBox(const struct Vec3* a, const struct Vec3* b, u32 mask);   // 0x00104A1D
    s32 CountObjectsInSphere(struct Vec3 centre, f32 radius, u32 mask);           // 0x00104CD8
    void RemoveOldestProjectile();                     // 0x00104FDC
    void AddPendingObjects();                          // 0x00105017
    bool OnConstraintBroken(SX2BodyPair* entry);       // 0x001055D6
    void Step(f32 deltaTime);                          // 0x0010592B
    hkShape* GetObjectSphereShape(SX2PhysicsObject* object);      // 0x0010596F
    hkShape* GetSphereShape(f32 diameter);                        // 0x00105B50
    hkShape* GetBoxOrCapsuleShape(const hkVector4* extents, u8 box);   // 0x00105C18
    hkShape* GetObjectBoxShape(SX2PhysicsObject* object);         // 0x00105E77
    hkShape* GetObjectCylinderShape(SX2PhysicsObject* object);    // 0x00106087
    hkShape* GetObjectCapsuleShape(SX2PhysicsObject* object);     // 0x001063D6
    hkShape* GetGroupShape(SX2PhysicsObject* object);             // 0x001065FF
    hkShape* GetObjectShape(SX2PhysicsObject* object);            // 0x00108E8A
    void PreRegisterObjectShape(SX2PhysicsObject* object);        // 0x00108ED7
    void AddAntiGravityRegion(const struct Vec3* centre, const struct Vec3* extents);   // 0x00108BAE
    void CreateLevelMesh(struct SX2CollisionMeshSource* source);  // 0x00108D06
    void AddProjectileBody(struct SX2ProjectileActor* actor);     // 0x00106A5B
    void AddShellBody(struct SX2ProjectileActor* actor, u8 throwIt);   // 0x00107034
    void AddGrenadeBody(struct SX2GrenadeActor* actor, struct SX2ProjectileModel* model,
                        struct SX2GrenadeStats* stats);                // 0x001075F7
    void AddThrownObjectBody(struct SX2GrenadeActor* actor, struct SX2ProjectileModel* model,
                             struct SX2GrenadeStats* stats);           // 0x00108143
    // Ragdoll bodies (SX2CharacterRigidBody.cpp): a box (or capsule) body of a
    // bone, placed at the game matrix; the second also clears two motion
    // factors and adds the contact handler.
    class SX2CharacterRigidBody* CreateRagdollBody(f32 mass, const struct Vec3* size, const struct Mat4* matrix,
                                                   const struct SX2JointLimits* limits, s32 bodyType, u32 owner,
                                                   s32 part, u8 box);   // 0x0010BE64
    class SX2CharacterRigidBody* AddRagdollBody(f32 mass, const struct Vec3* size, const struct Mat4* matrix,
                                                const struct SX2JointLimits* limits, s32 bodyType, u32 owner,
                                                s32 part, u8 box);      // 0x0010C035
    // Space warp phantoms (SX2SimpleSpaceWarp.cpp; SoGlo's SpaceWarps.cpp calls them).
    void RemoveWarpPhantom(class hkPhantom* phantom);                              // 0x0010F31C
    void UpdateWarpPhantom(void* warp, class SX2SimpleSpaceWarp* phantom, const struct Mat4* m);   // 0x0010F4B1
    class SX2SimpleSpaceWarp* CreateBoxWarpPhantom(void* warp, const struct Mat4* m, const struct Vec3* halfExtents,
                                                   s32 useOverlaps);            // 0x0010F891
    class SX2SimpleSpaceWarp* CreateSphereWarpPhantom(void* warp, const struct Mat4* m, f32 radius,
                                                      s32 useOverlaps);         // 0x0010FB2E
    class SX2ObjHeaderBody* CreateObjectBody(SX2PhysicsObject* object, u8 active);   // 0x00108F0E
    void EnableObject(SX2PhysicsObject* object, u8 enable, u8 force);   // 0x00109657
    void CreateLevelObjects(void* level);                         // 0x00109ED5
    void CreateConstraint(SX2PhysicsObject* object);              // 0x0010989A

    SX2CollisionMesh* m_levelMesh;        // 0x04: the level's collision mesh (SX2CollisionMesh.cpp)
    f32 m_08;                             // 0x08
    f32 m_0C;                             // 0x0C: 30.0
    hkWorld* m_world;                     // 0x10
    hkReferencedObject* m_14;             // 0x14
    void* m_level;                        // 0x18: constructor argument (+0xC8 the level's box)
    SX2CollisionFilter* m_filter;         // 0x1C
    SX2ContactEventHandler* m_contacts;   // 0x20
    SX2ConstraintListener* m_constraintListener;   // 0x24
    s32 m_28;                             // 0x28: projectile bodies (at most 0x80)
    hkArrayMember<class SX2RigidBody*> m_2C;    // 0x2C: bodies to add
    hkArrayMember<class SX2RigidBody*> m_38;    // 0x38: bodies to add (forced, see AddBody)
    hkArrayMember<hkRigidBody*> m_removeBodies; // 0x44: bodies to remove (0x00104304)
    hkArrayMember<hkConstraintPhysicsView*> m_50;   // 0x50: constraints to add
    hkArrayMember<hkConstraint*> m_removeConstraints;   // 0x5C: broken constraints to remove
    hkArrayMember<class hkAction*> m_68;        // 0x68: actions to add (their entities activated)
    hkArrayMember<class hkAction*> m_removeActions;     // 0x74: actions to remove
    hkArrayMember<class hkAction*> m_80;        // 0x80: actions to add
    // Constraints waiting for a body while the level loads (parallel arrays):
    hkArrayMember<hkRigidBody*> m_8C;                   // 0x8C: the body
    hkArrayMember<hkConstraintPhysicsView*> m_98;       // 0x98: the constraint (referenced)
    hkArrayMember<u8> m_A4;                             // 0xA4: the body is its body A
    u8 m_B0;                              // 0xB0
    u8 m_B1[3];
    SX2ShapeTree m_shapes;                // 0xB4
    SU_LinkList<hkReferencedObject*> m_D4;   // 0xD4
    SU_LinkList<SX2BodyPair> m_E4;        // 0xE4
    SX2EntityActivationListener* m_activationListener;   // 0xF4
    hkArrayMember<hkVector4> m_F8;              // 0xF8
    hkArrayMember<hkVector4> m_104;             // 0x104
    hkArrayMember<hkVector4> m_110;             // 0x110
    hkArrayMember<void*> m_11C;                 // 0x11C
    hkArrayMember<void*> m_128;                 // 0x128
    u8 m_loading;                         // 0x134: set while the constructor loads the level
    u8 m_135[3];
};
PON_OFFSET(SX2Physics, m_world, 0x10);
PON_OFFSET(SX2Physics, m_28, 0x28);
PON_OFFSET(SX2Physics, m_A4, 0xA4);
PON_OFFSET(SX2Physics, m_removeConstraints, 0x5C);
PON_OFFSET(SX2Physics, m_removeActions, 0x74);
PON_OFFSET(SX2Physics, m_shapes, 0xB4);
PON_OFFSET(SX2Physics, m_D4, 0xD4);
PON_OFFSET(SX2Physics, m_activationListener, 0xF4);
PON_OFFSET(SX2Physics, m_loading, 0x134);
PON_SIZE(SX2Physics, 0x138);
PON_REF(0x00104304, &SX2Physics::RemoveRigidBody_00104304);
PON_REF(0x001043ED, &SX2Physics::RemoveLoadedObject_001043ED);
PON_REF(0x00105000, &SX2Physics::RemoveActorBody_00105000);

#ifdef SX2PHYSICS_OWNS_LINKLIST_FILE
#undef SU_LINKLIST_FILE
#undef SX2PHYSICS_OWNS_LINKLIST_FILE
#endif
