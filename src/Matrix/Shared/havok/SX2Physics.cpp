// SX2Physics.cpp - Z:\M3\Code\Matrix\Shared\havok\SX2Physics.cpp (__FILE__
// 0x0029F7C8): the physics manager SX2Physics (GamePointers+0x1BC; other files
// call it SXCollisionWorld), its listeners, the creation of level bodies,
// constraints, shapes and projectile bodies, and the Havok header code this file
// emitted out of line (0x00102E25-0x0010A6B8).
//
// Bounds: .rdata from the per-file FLT_EPSILON / FLT_MAX / pi copies at
// 0x0029F428 (vftables of SX2KeyFrameObjHeaderBody, hkEntityActivationListener,
// hkConstraintListener, hkConvexWelderShape, SX2EntityActivationListener,
// SX2ConstraintListener, SX2Physics, SX2PhysicsError, the messages and the
// __FILE__ string) to 0x0029F843; the next triple 0x0029F844 (hkMemory's
// vftable) starts the next file, whose code begins with hkMemory's constructor
// 0x0010A6B9. See SX2Physics.h.
#include "Matrix/Shared/havok/SX2Physics.h"

#include "Matrix/Shared/havok/SX2RigidBody.h"
#include "Matrix/Shared/havok/SX2CollisionMesh.h"
#include "Matrix/Shared/havok/SX2Constraints.h"
#include "Matrix/Shared/havok/SX2CollisionFilter.h"
#include "Matrix/Shared/havok/SX2ContactEventHandler.h"
#include "Matrix/Shared/havok/SX2BaseSystem.h"
#include "unknown/RimTrace.h"
#include "unknown/GamePointers.h"
#include "Matrix/Shared/havok/SX2ObjHeaderBody.h"
#include "Matrix/Shared/havok/SX2AntiGravityRegion.h"
#include "Matrix/Shared/havok/SX2BroadPhaseBorder.h"

extern "C" double sin(double x);
extern "C" double cos(double x);
extern "C" double fabs(double x);
extern "C" int sprintf(char* buffer, const char* format, ...);

// ---- library functions and globals --------------------------------------------------------
// Havok's zero vector (library global).
extern hkVector4 g_hkZero_0037B7C0;
PON_REF(0x0037B7C0, &g_hkZero_0037B7C0);
// hkRigidBody method (library): switches the body's motion (keyframed / dynamic;
// meaning hypothesis, as SX2LevitateLaunchAction.h).
void __thiscall hkRigidBody_SetMotionMode_001AEAA0(hkEntity* body, s32 mode);
PON_REF(0x001AEAA0, &hkRigidBody_SetMotionMode_001AEAA0);

// hkVector4 / hkTransform library methods (thiscall, `this` the result).
void __thiscall hkVector4_setTransformedInversePos_001B6A20(hkVector4* out, const hkTransform* t, const hkVector4* v);
PON_REF(0x001B6A20, &hkVector4_setTransformedInversePos_001B6A20);
void __thiscall hkVector4_setRotatedInverseDir_001B6AF0(hkVector4* out, const hkTransform* t, const hkVector4* v);
PON_REF(0x001B6AF0, &hkVector4_setRotatedInverseDir_001B6AF0);
void __thiscall hkVector4_setRotatedDir_001B6AA0(hkVector4* out, const hkTransform* t, const hkVector4* v);
PON_REF(0x001B6AA0, &hkVector4_setRotatedDir_001B6AA0);
void __thiscall hkVector4_setTransformedPos_001B69D0(hkVector4* out, const hkTransform* t, const hkVector4* v);
PON_REF(0x001B69D0, &hkVector4_setTransformedPos_001B69D0);
void __thiscall hkTransform_setInverse_001B67F0(hkTransform* out, const hkTransform* t);
PON_REF(0x001B67F0, &hkTransform_setInverse_001B67F0);

// World methods (library, thiscall).
hkRigidBody* __thiscall hkWorld_getFixedRigidBody_001A6860(hkWorld* world);
PON_REF(0x001A6860, &hkWorld_getFixedRigidBody_001A6860);
void __thiscall hkWorld_removePhantom_001A8D10(hkWorld* world, hkPhantom* phantom);
PON_REF(0x001A8D10, &hkWorld_removePhantom_001A8D10);
void __thiscall hkWorld_activateIsland_001A72B0(hkWorld* world, hkSimulationIsland* island);
PON_REF(0x001A72B0, &hkWorld_activateIsland_001A72B0);

void __thiscall hkWorld_addEntity_001A9A10(hkWorld* world, hkEntity* entity);
PON_REF(0x001A9A10, &hkWorld_addEntity_001A9A10);
hkBool* __thiscall hkWorld_removeEntity_001A9F30(hkWorld* world, hkBool* result, hkEntity* entity);
PON_REF(0x001A9F30, &hkWorld_removeEntity_001A9F30);
hkBool* __thiscall hkWorld_removeConstraint_001A7010(hkWorld* world, hkBool* result, hkConstraintPhysicsView* c);
PON_REF(0x001A7010, &hkWorld_removeConstraint_001A7010);
void __thiscall hkWorld_addConstraint_001A78D0(hkWorld* world, hkConstraintPhysicsView* c);
PON_REF(0x001A78D0, &hkWorld_addConstraint_001A78D0);
void __thiscall hkWorld_addAction_001A8AE0(hkWorld* world, hkAction* action);
PON_REF(0x001A8AE0, &hkWorld_addAction_001A8AE0);
void __thiscall hkWorld_addConstraintListener_001A6440(hkWorld* world, hkConstraintListener* listener);
PON_REF(0x001A6440, &hkWorld_addConstraintListener_001A6440);
// Steps the world (library).
void __thiscall hkWorld_stepDeltaTime_001AB700(hkWorld* world, f32 deltaTime);
PON_REF(0x001AB700, &hkWorld_stepDeltaTime_001AB700);
// Activates the island of an entity (hypothesis; the flag is an hkBool by value).
void __thiscall hkWorld_activateEntityIsland_001A99E0(hkWorld* world, hkEntity* entity, hkBool flag);
PON_REF(0x001A99E0, &hkWorld_activateEntityIsland_001A99E0);
// hkEntity method run on bodies added while the level loads (meaning unknown).
void __thiscall hkEntity_Fn_001A6240(hkEntity* entity);
PON_REF(0x001A6240, &hkEntity_Fn_001A6240);
// hkArray growth (library, cdecl): room for one more element.
void hkArray_reserveMore_00184D90(void* array, int elementSize);
PON_REF(0x00184D90, &hkArray_reserveMore_00184D90);

// Game -> Havok point (SX2CharacterController.cpp).
hkVector4* GameToHavokPoint(hkVector4* result, const hkVector4* v);   // 0x000FCABB

// The folded SU_LinkList code (SU_LinkList.h): Remove 0x0012BEE9 and Clear 0x0014A9F7.
template <> void SU_LinkList<hkReferencedObject*>::Remove(SULinkNode<hkReferencedObject*>* node);
template <> void SU_LinkList<SX2BodyPair>::Remove(SULinkNode<SX2BodyPair>* node);
template <> void SU_LinkList<hkReferencedObject*>::Clear();
template <> void SU_LinkList<SX2BodyPair>::Clear();
PON_REF(0x0012BEE9, &SU_LinkList<hkReferencedObject*>::Remove);
PON_REF(0x0012BEE9, &SU_LinkList<SX2BodyPair>::Remove);
PON_REF(0x0014A9F7, &SU_LinkList<hkReferencedObject*>::Clear);
PON_REF(0x0014A9F7, &SU_LinkList<SX2BodyPair>::Clear);
// The folded tree code (LouieTree<LouieRenderObject*>::AddBlock, LouieViewport.cpp).
PON_REF(0x00148366, &SX2ShapeTree::AddBlock);

// hkArray header code (inline).
template <class T>
static inline void hkArrayPushBack(hkArray<T>& a, T v) {
    if (a.m_size == (a.m_capacityAndFlags & 0x7FFFFFFF))
        hkArray_reserveMore_00184D90(&a, sizeof(T));
    a.m_data[a.m_size] = v;
    a.m_size++;
}
template <class T>
static inline s32 hkArrayIndexOf(const hkArray<T>& a, T v) {
    for (s32 i = 0; i < a.m_size; i++) {
        if (a.m_data[i] == v)
            return i;
    }
    return -1;
}
// hkArray's copy constructor (inline): storage of exactly the source's size.
template <class T>
static inline void hkArrayCopy(hkArray<T>& dst, const hkArray<T>& src) {
    dst.m_data = NULL;
    dst.m_size = 0;
    dst.m_capacityAndFlags = 0x80000000;
    if (src.m_size > 0) {
        dst.m_data = (T*)g_hkMemory_0037B1A0->allocateChunk(src.m_size * sizeof(T), 0x12);
        dst.m_capacityAndFlags = src.m_size;
    }
    dst.m_size = src.m_size;
    T* s = src.m_data;
    for (s32 i = 0; i < dst.m_size; i++)
        dst.m_data[i] = s[i];
}
template <class T>
static inline void hkArrayFree(hkArray<T>& a) {
    if ((a.m_capacityAndFlags & 0x80000000) == 0)
        g_hkMemory_0037B1A0->deallocateChunk(a.m_data, (a.m_capacityAndFlags & 0x7FFFFFFF) * sizeof(T), 0x12);
}

// ---- local views of library objects ----------------------------------------------------------
// One broad-phase hit: +4 the handle of the collidable (collidable + 0x10).
struct hkBroadPhaseHit {
    u32 m_00;
    u8* m_handle;
};
class hkBroadPhaseQuery {
public:
    virtual void s00();
    virtual void s01();
    virtual void s02();
    virtual void s03();
    virtual void s04();
    virtual void s05();
    virtual void s06();
    virtual void s07();
    virtual void s08();
    virtual void querySingleAabb(const hkAabb* aabb, hkArray<hkBroadPhaseHit>* hits);   // slot 9 (+0x24)
};
struct hkWorldBroadPhaseView {
    u8 m_00[0xC4];
    hkBroadPhaseQuery* m_broadPhase;   // 0xC4
};
// SX2CollisionMesh's tree (the folded getter 0x000F584B: `mov eax, [ecx+0x2C]`).
SX2BvTreeShape* __thiscall SX2CollisionMesh_GetBvTree_000F584B(SX2CollisionMesh* mesh);
PON_REF(0x000F584B, &SX2CollisionMesh_GetBvTree_000F584B);
// hkGeometry (Havok header structure): vertices and 12-byte triangles.
struct hkGeometryTriangle {
    s32 m_a, m_b, m_c;
};
struct hkGeometry {
    hkArrayMember<hkVector4> m_vertices;            // 0x00
    hkArrayMember<hkGeometryTriangle> m_triangles;  // 0x0C
    ~hkGeometry();                                  // 0x00104F06 (out of line)
};
// A local of 0x001065FF, the list shape's construction info: a word and two
// arrays, the shapes first (library constructor; name hypothesis).
struct hkShapeArrayLocal {
    hkShapeArrayLocal();                // 0x0019CB40 (library)
    u32 m_00;
    hkArrayMember<hkShape*> m_shapes;   // 0x04
    hkArrayMember<void*> m_10;          // 0x10
    ~hkShapeArrayLocal();               // 0x00104F72 (out of line)
};

// An action's slot 6: its entities.
class hkActionEntities : public hkSerializable {
public:
    virtual void s05();
    virtual void getEntities(hkArray<hkEntity*>& entities);   // slot 6 (+0x18)
};

// The rigid body construction info (library constructor 0x001A6110; its
// destructor is the world-object info's 0x000FB18E, SX2BroadPhaseBorder.cpp).
struct hkRigidBodyCinfo {
    hkRigidBodyCinfo();     // 0x001A6110
    ~hkRigidBodyCinfo();    // 0x000FB18E
    u32 m_00;
    hkShape* m_shape;       // 0x04
    u8 m_08[0x20 - 0x08];
    hkVector4 m_position;   // 0x20
    u8 m_30[0x60 - 0x30];
    hkVector4 m_inertia[3]; // 0x60
    u8 m_90[0xA0 - 0x90];
    f32 m_mass;             // 0xA0
    f32 m_A4;               // 0xA4
    f32 m_A8;               // 0xA8
    f32 m_AC;               // 0xAC: 1.0 for the background (hypothesis: friction)
    f32 m_B0;               // 0xB0: 1.0 for the background (hypothesis: restitution)
    u8 m_motionType;        // 0xB4: 7 for the background
    u8 m_B5[0xC0 - 0xB5];
};
PON_OFFSET(hkRigidBodyCinfo, m_motionType, 0xB4);
PON_SIZE(hkRigidBodyCinfo, 0xC0);

// Mass properties of a solid (library: hkInertiaTensorComputer).
struct hkMassProperties {
    f32 m_volume;           // 0x00
    f32 m_mass;             // 0x04
    u8 m_08[8];
    hkVector4 m_centerOfMass;   // 0x10
    hkVector4 m_inertia[3];     // 0x20
};
PON_SIZE(hkMassProperties, 0x50);
void hkInertiaTensorComputer_computeSphereVolumeMassProperties_001BD9F0(f32 radius, f32 mass, hkMassProperties* out);
PON_REF(0x001BD9F0, &hkInertiaTensorComputer_computeSphereVolumeMassProperties_001BD9F0);
void hkInertiaTensorComputer_computeCylinderVolumeMassProperties_001BDE60(const hkVector4* a, const hkVector4* b,
                                                                          f32 radius, f32 mass,
                                                                          hkMassProperties* out);
PON_REF(0x001BDE60, &hkInertiaTensorComputer_computeCylinderVolumeMassProperties_001BDE60);
// The sector of a level object (another file; gameRimExeAI.h's name differs).
void* Obj_GetSector_000C089E(void* object);
PON_REF(0x000C089E, &Obj_GetSector_000C089E);
void hkInertiaTensorComputer_computeBoxVolumeMassProperties_001BDA80(const hkVector4* halfExtents, f32 mass,
                                                                     hkMassProperties* out);
PON_REF(0x001BDA80, &hkInertiaTensorComputer_computeBoxVolumeMassProperties_001BDA80);
// Library methods of the entity: listeners (meaning of 0x001A6440 on an entity:
// the collision listener, hypothesis) and the activation listener.
void __thiscall hkEntity_addCollisionListener_001A6440(hkEntity* entity, void* listener);
PON_REF(0x001A6440, &hkEntity_addCollisionListener_001A6440);
void __thiscall hkEntity_addActivationListener_001A6400(hkEntity* entity, SX2EntityActivationListener* listener);
PON_REF(0x001A6400, &hkEntity_addActivationListener_001A6400);

// The game's random numbers (SX3Player.h; global generator 0x002D6CD0).
class SXRandom {
public:
    u32 m_seed;
    x87 FloatRange(f32 lo, f32 hi);   // 0x00047C7D: lo..hi, unrounded in ST0
};
extern SXRandom g_sxRandom_002D6CD0;
PON_REF(0x002D6CD0, &g_sxRandom_002D6CD0);

// The projectile actors the physics adds bodies for (SX2Actor / WeaponActor;
// fields as used here).
struct SX2ProjectileStats {
    u8 m_00[4];
    char m_name[0x50];        // 0x04
    f32 m_radius;             // 0x54: 50 when unset
};
struct SX2ProjectileModel {
    u8 m_00[0xB0];
    f32 m_size[3];            // 0xB0: box size (game units)
};
struct SX2ProjectileWeapon {
    u8 m_00[0x128];
    SX2ProjectileModel* m_model;   // 0x128
};
struct SX2ProjectileActor {
    u8 m_00[0x40];
    Mat4 m_matrix;                 // 0x40
    u8 m_80[0x144 - 0x80];
    SX2ProjectileStats* m_stats;   // 0x144
    u8 m_148[0x43C - 0x148];
    SX2ProjectileWeapon* m_43C;    // 0x43C
    u8 m_440[0x46C - 0x440];
    SX2ActorBody* m_body;          // 0x46C
};

// SX2KeyframeBodyAction (SX2KeyframeBodyAction.cpp; declared there): drives a
// keyframed object body. Memory class 0x24.
class SX2KeyframeBodyAction : public hkUnaryAction {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_ACTION)
    SX2KeyframeBodyAction(hkRigidBody* body);          // 0x0010132F
    void applyAction(const void* stepInfo) override;   // 0x0010134E
};
PON_SIZE(SX2KeyframeBodyAction, 0x1C);
// Sector objects become solid (SX2Game.cpp's name, hypothesis there).
void Obj_Activate_000C3260(void* object);
PON_REF(0x000C3260, &Obj_Activate_000C3260);

// The console's output stream (library; singleton 0x0037B1A8) and its printers.
class hkConsoleOut {
public:
    virtual void s00();
    virtual class hkOstreamOut* getOut();   // slot 1
};
class hkOstreamOut;
extern hkConsoleOut* g_hkConsole_0037B1A8;
PON_REF(0x0037B1A8, &g_hkConsole_0037B1A8);
hkOstreamOut* __thiscall hkOstream_print_00184310(hkOstreamOut* out, const char* s);
PON_REF(0x00184310, &hkOstream_print_00184310);
hkOstreamOut* __thiscall hkOstream_printInt_00184360(hkOstreamOut* out, s32 v);
PON_REF(0x00184360, &hkOstream_printInt_00184360);
void hkOstream_endl_00184470(hkOstreamOut* out);
PON_REF(0x00184470, &hkOstream_endl_00184470);

// The world (library constructor, with the SDK version 0x4F4C; memory class
// 0x2A, 0x260 bytes) and its methods used by the constructor.
struct hkWorldCinfo;
hkWorld* __thiscall hkWorld_ctor_001AA8A0(hkWorld* world, const hkWorldCinfo* info, u32 version);
PON_REF(0x001AA8A0, &hkWorld_ctor_001AA8A0);
struct hkWorldDispatcherView {
    u8 m_00[0xC8];
    void* m_dispatcher;   // 0xC8: the collision dispatcher
};
class hkCollisionDispatcher;
void SX2RegisterCollisionAgents(hkCollisionDispatcher* dispatcher);   // 0x000FF0B5 (SX2CollisionAgents.cpp)
void hkAgentRegisterUtil_001BEE50(void* dispatcher);
PON_REF(0x001BEE50, &hkAgentRegisterUtil_001BEE50);
void __thiscall hkWorld_addCollisionListener_001A70D0(hkWorld* world, hkCollisionListener* listener);
PON_REF(0x001A70D0, &hkWorld_addCollisionListener_001A70D0);
void __thiscall hkWorld_addWorldPostSimulationListener_001A7090(hkWorld* world, hkWorldPostSimulationListener* l);
PON_REF(0x001A7090, &hkWorld_addWorldPostSimulationListener_001A7090);
void __thiscall hkWorld_setCollisionFilter_001AAFC0(hkWorld* world, hkCollisionFilter* filter, hkBool update);
PON_REF(0x001AAFC0, &hkWorld_setCollisionFilter_001AAFC0);
void __thiscall hkWorld_Fn_001A7150(hkWorld* world, hkBool flag);
PON_REF(0x001A7150, &hkWorld_Fn_001A7150);
// The level data the constructor reads: its box at +0xC8 / +0xD4 (game space).
struct SX2LevelBounds {
    u8 m_00[0xC8];
    struct { f32 x, y, z; } m_min;   // 0xC8
    struct { f32 x, y, z; } m_max;   // 0xD4
};
template <class T>
static inline void hkArrayInit(hkArray<T>& a) {
    a.m_data = NULL;
    a.m_size = 0;
    a.m_capacityAndFlags = 0x80000000;
}

// ---- grenades (fields as used by 0x001075F7) ------------------------------------------------------
struct SX2GrenadeTarget {
    u8 m_00[0xC];
    Vec3 m_position;             // 0x0C
};
struct SX2GrenadeBrain {
    u8 m_00[0x1B4];
    struct SX2GrenadeActor* m_target;   // 0x1B4
};
struct SX2GrenadeActor {
    u8 IsPlayer_000AF083();      // GamePointers' player
    u8 m_000[0x40];
    Mat4 m_matrix;               // 0x40
    u8 m_080[0xCC - 0x80];
    Vec3 m_position;             // 0xCC
    u8 m_0D8[0x16C - 0xD8];
    SX2GrenadeBrain* m_brain;    // 0x16C
    u8 m_170[0x3E0 - 0x170];
    SX2GrenadeTarget* m_aimTarget;   // 0x3E0: the player's target
    u8 m_3E4[0x3F8 - 0x3E4];
    SX2GrenadeActor* m_owner;    // 0x3F8: the thrower
    u8 m_3FC[0x438 - 0x3FC];
    struct SX2GrenadeState* m_grenade;   // 0x438
    u8 m_43C[0x46C - 0x43C];
    SX2ActorBody* m_body;        // 0x46C
};
PON_OFFSET(SX2GrenadeActor, m_owner, 0x3F8);
PON_REF(0x000AF083, &SX2GrenadeActor::IsPlayer_000AF083);
struct SX2GrenadeState {
    u8 m_00[0x48];
    Vec3 m_velocity;             // 0x48
    Vec3 m_target;               // 0x54
};
struct SX2GrenadeStats {
    s32 m_speed;                 // 0x00
    u8 m_04[4];
    s32 m_aimMode;               // 0x08: 0 aims along the target direction
    f32 m_forward;               // 0x0C: start ahead of the thrower (x 100)
    u8 m_10[0x44 - 0x10];
    s32 m_thrown;                // 0x44: thrown by an actor (aim at its target)
    f32 m_mass;                  // 0x48: 10 when 0
    u8 m_4C[4];
    f32 m_spin;                  // 0x50
};
// The thrown object's weapon (actor +0x144): +0x2C its id (0xF9 special).
struct SX2ProjectileWeaponIdRec {
    u8 m_00[0x2C];
    s32 m_id;
};
struct SX2ProjectileWeaponId {
    u8 m_00[0x144];
    SX2ProjectileWeaponIdRec* m_weapon;   // 0x144
};
x87 Acos_0004AE43(f32 x);       // WeaponStats.cpp: acos of x clamped to [-1, 1]
PON_REF(0x0004AE43, &Acos_0004AE43);
// A shape wrapping the grenade's sphere (library; construction info constructor
// 0x001BEC70, shape constructor 0x001BEBF0, 0x40 bytes) and a library call on the
// new body (0x001BEBD0, cdecl).
struct hkGrenadeShapeCinfo {
    hkGrenadeShapeCinfo();       // 0x001BEC70
    u8 m_00[8];
    hkShape* m_shape;            // 0x08
    f32 m_0C;                    // 0x0C: 5.5
};
class hkGrenadeShape : public hkShape {
public:
    HK_DECLARE_ALLOCATOR(0x22)
    hkGrenadeShape(const hkGrenadeShapeCinfo* cinfo);   // 0x001BEBF0
    u8 m_08[0x40 - 0x08];
};
PON_SIZE(hkGrenadeShape, 0x40);
void hkGrenadeBody_001BEBD0(hkRigidBody* body);
PON_REF(0x001BEBD0, &hkGrenadeBody_001BEBD0);
extern "C" double sqrt(double x);

// ---- Havok shapes created here (library constructors; layouts partial) ----------------------------
class hkSphereShape : public hkShape {
public:
    HK_DECLARE_ALLOCATOR(0x22)
    hkSphereShape(f32 radius);   // 0x0019ACA0
    u32 m_08;
    f32 m_radius;                // 0x0C
};
PON_SIZE(hkSphereShape, 0x10);
class hkBoxShape : public hkShape {
public:
    HK_DECLARE_ALLOCATOR(0x22)
    hkBoxShape(const hkVector4& halfExtents, f32 radius);   // 0x0019B0D0
    u32 m_08;
    f32 m_radius;                // 0x0C
    hkVector4 m_halfExtents;     // 0x10
};
PON_SIZE(hkBoxShape, 0x20);
class hkCapsuleShape : public hkShape {
public:
    HK_DECLARE_ALLOCATOR(0x22)
    hkCapsuleShape(const hkVector4& a, const hkVector4& b, f32 radius);   // 0x00185B00
    u32 m_08;
    f32 m_radius;                // 0x0C
    hkVector4 m_vertexA;         // 0x10
    hkVector4 m_vertexB;         // 0x20
};
PON_SIZE(hkCapsuleShape, 0x30);
// Vertices given by pointer, count and stride (passed by value).
struct hkStridedVertices {
    const f32* m_vertices;
    s32 m_numVertices;
    s32 m_striding;
};
class hkConvexVerticesShape : public hkShape {
public:
    HK_DECLARE_ALLOCATOR(0x22)
    hkConvexVerticesShape(hkStridedVertices vertices, const hkArray<hkVector4>& planes);   // 0x0019BD90
    u32 m_08;
    f32 m_radius;                // 0x0C
    u8 m_10[0xE0 - 0x10];
};
PON_SIZE(hkConvexVerticesShape, 0xE0);
// A shape under a transform: the construction info (library constructor) and
// the shape, of a fixed-size allocator (memory class 0x22, 0x50 bytes; its
// operator delete 0x00102EA4) that MSVC tests for NULL.
struct hkTransformShapeCinfo {
    hkTransformShapeCinfo();      // 0x0019C980
    u32 m_00;
    hkShape* m_shape;             // 0x04
    u8 m_08[8];
    hkTransform m_transform;      // 0x10
};
PON_OFFSET(hkTransformShapeCinfo, m_transform, 0x10);
class hkTransformShape : public hkShape {
public:
    static void* operator new(unsigned int) throw() { return g_hkMemory_0037B1A0->allocateChunk(0x50, 0x22); }
    static void operator delete(void* p) { g_hkMemory_0037B1A0->deallocateChunk(p, 0x50, 0x22); }
    hkTransformShape(const hkTransformShapeCinfo* cinfo);   // 0x0019C910
    u8 m_08[0x50 - 0x08];
};
PON_SIZE(hkTransformShape, 0x50);
class hkListShape : public hkShape {
public:
    HK_DECLARE_ALLOCATOR(0x22)
    hkListShape(const struct hkShapeArrayLocal* cinfo);   // 0x0019C2E0
    u8 m_08[0x38 - 0x08];
};
PON_SIZE(hkListShape, 0x38);
void hkArray_reserve_00184D20(void* array, int capacity, int elementSize);
PON_REF(0x00184D20, &hkArray_reserve_00184D20);
void __thiscall hkTransform_set4x4ColumnMajor_001B6780(hkTransform* t, const Mat4* m);
PON_REF(0x001B6780, &hkTransform_set4x4ColumnMajor_001B6780);
// Game -> Havok matrix (the next file; translation / 100, axes swapped),
// returned through the hidden result pointer.
Mat4 GameToHavokMatrix_0010A81F(const Mat4* m);
PON_REF(0x0010A81F, &GameToHavokMatrix_0010A81F);

// The convex hull of the vertices (library, cdecl): geometry and plane equations.
void hkGeometryUtility_createConvexGeometry_001B7290(const hkStridedVertices* vertices, hkGeometry* geometry,
                                                     hkArray<hkVector4>* planes);
PON_REF(0x001B7290, &hkGeometryUtility_createConvexGeometry_001B7290);
u32 Hash_Bytes(const u8* data, s32 length);   // 0x0004C8BE (SXCamera.cpp)
PON_REF(0x0004C8BE, &Hash_Bytes);
// The folded tree lookup (SX3MaterialLibrary's Find).
PON_REF(0x000A9043, &SX2ShapeTree::Find);

typedef int hkQuadInt __attribute__((vector_size(16)));
static inline hkQuadReal AbsQuad(hkQuadReal v) {
    return (hkQuadReal)((hkQuadInt)v & (hkQuadInt){0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF});
}

// The world's active simulation islands (+0x08) and an island's entities (+0x3C).
struct hkIslandEntitiesView {
    u8 m_00[0x3C];
    hkArray<SX2RigidBody*> m_entities;   // 0x3C
};
struct hkWorldIslandsView {
    u8 m_00[0x08];
    hkArray<hkIslandEntitiesView*> m_activeIslands;   // 0x08
};
// The constraints of an entity (+0x88).
struct hkEntityConstraintArrayView {
    u8 m_00[0x88];
    hkArray<hkConstraint*> m_constraints;   // 0x88
};

// SX2FlagMovedAction (SX2FlagMovedAction.cpp; declared there): created for
// object bodies at rest. Class allocator: memory class 0x24.
class SX2FlagMovedAction : public hkUnaryAction {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_ACTION)
    SX2FlagMovedAction(SX2Physics* physics, hkRigidBody* body, f32 distance, f32 angle);   // 0x00101236
    void applyAction(const void* stepInfo) override;                                    // 0x0010129A
    hkVector4 m_position;    // 0x20
    hkVector4 m_rotation;    // 0x30
    f32 m_distance2;         // 0x40
    f32 m_cosAngle;          // 0x44
    SX2Physics* m_physics;   // 0x48
};
PON_SIZE(SX2FlagMovedAction, 0x50);

// hkConvexWelderShape (Havok header class, vftable 0x0029F510): a shape around
// a referenced child (the construction info's fields are hypotheses).
struct hkConvexWelderShapeCinfo {
    hkConvexWelderShapeCinfo();   // 0x0019A8F0 (library)
    u32 m_userData;
    hkShape* m_child;
};
class hkConvexWelderShape : public hkShape {
public:
    hkConvexWelderShape(const hkConvexWelderShapeCinfo& info);   // 0x00103CA5
    ~hkConvexWelderShape();                                      // 0x00103CF7
    u32 m_userData;    // 0x08
    hkShape* m_child;  // 0x0C
};
PON_SIZE(hkConvexWelderShape, 0x10);

// ---- local views of library objects ----------------------------------------------------------
// The motion fields used here: +0x30 the orientation (a quaternion), +0x80 the
// transform.
struct hkMotionPhysicsView {
    u8 m_00[0x30];
    hkVector4 m_rotation;         // 0x30: quaternion (x, y, z, w)
    u8 m_40[0x70 - 0x40];
    hkVector4 m_position;         // 0x70
    hkTransform m_transform;      // 0x80
};
static inline hkMotionPhysicsView* MotionOf(const hkEntity* e) {
    return (hkMotionPhysicsView*)e->m_motion;
}

// A rigid body as the inline Havok methods of this file see it: +0x40 a byte
// tested together with the world (meaning unknown).
class hkRigidBodyPhysicsView : public hkRigidBody {
public:
    hkBool* IsNotSimulated(hkBool* result) const;           // 0x00102E25 (name hypothesis)
    void SetTransform(const hkTransform& transform);        // 0x00102E41 (motion slot 19)
};
struct hkEntityByte40View {
    u8 m_00[0x40];
    u8 m_40;
};

// The motion's slot 19 (+0x4C): sets the transform (0x00102E41's callers pass one).
class hkMotionSlots : public hkReferencedObject {
public:
    virtual void s01();
    virtual void s02();
    virtual void s03();
    virtual void s04();
    virtual void s05();
    virtual s32 s06();
    virtual void s07();
    virtual void s08();
    virtual void s09();
    virtual void s10();
    virtual void s11();
    virtual void s12();
    virtual void s13();
    virtual void s14();
    virtual void s15();
    virtual void s16();
    virtual void setRotation(const hkVector4& q);            // slot 17 (+0x44)
    virtual void s18();
    virtual void setTransform(const hkTransform& t);         // slot 19 (+0x4C)
    virtual void setLinearVelocity(const hkVector4& v);      // slot 20 (+0x50)
    virtual void setAngularVelocity(const hkVector4& v);     // slot 21 (+0x54)
    virtual void getPointVelocity(const hkVector4& p, hkVector4& out);   // slot 22
    virtual void applyLinearImpulse(const hkVector4& imp);   // slot 23
    virtual void applyPointImpulse(const hkVector4& imp, const hkVector4& p);   // slot 24 (+0x60)
};

// ---- constraint construction infos (library classes; field names hypotheses) ---------------
// hkRagdollConstraint's construction info (constructor 0x001ADEF0): two bodies,
// two pivots and two pairs of axes in the bodies' spaces, then the limits.
struct hkRagdollConstraintCinfo {
    hkRagdollConstraintCinfo();            // 0x001ADEF0
    hkRigidBody* m_bodyA;                  // 0x00
    hkRigidBody* m_bodyB;                  // 0x04
    u8 m_08[8];
    hkVector4 m_pivotA;                    // 0x10
    hkVector4 m_pivotB;                    // 0x20
    hkVector4 m_planeAxisA;                // 0x30
    hkVector4 m_planeAxisB;                // 0x40
    hkVector4 m_twistAxisA;                // 0x50
    hkVector4 m_twistAxisB;                // 0x60
    f32 m_coneAngle;                       // 0x70: cos(angle)
    f32 m_planeMinAngle;                   // 0x74: sin(angle)
    f32 m_planeMaxAngle;                   // 0x78: sin(angle)
    f32 m_twistMinAngle;                   // 0x7C
    f32 m_twistMaxAngle;                   // 0x80
    f32 m_strength;                        // 0x84 (hypothesis: the angular limits' strength)
    u8 m_88[8];

    void setInWorldSpace(hkRigidBody* bodyA, hkRigidBody* bodyB, const hkVector4& pivot,
                         const hkVector4& twistAxis, const hkVector4& planeAxis);   // 0x00102F0C
    void setPlaneMaxAngularLimit(f32 angle);   // 0x0010314E
    void setPlaneMinAngularLimit(f32 angle);   // 0x00103168
    void setConeAngularLimit(f32 angle);       // 0x00103182
};
PON_SIZE(hkRagdollConstraintCinfo, 0x90);

// hkLimitedHingeConstraint's construction info (constructor 0x001AE710).
struct hkLimitedHingeConstraintCinfo {
    hkLimitedHingeConstraintCinfo();       // 0x001AE710
    hkRigidBody* m_bodyA;                  // 0x00
    hkRigidBody* m_bodyB;                  // 0x04
    u8 m_08[8];
    hkVector4 m_pivotA;                    // 0x10
    hkVector4 m_pivotB;                    // 0x20
    hkVector4 m_axisA;                     // 0x30
    hkVector4 m_axisB;                     // 0x40
    hkVector4 m_perpAxisA;                 // 0x50
    hkVector4 m_perpAxis2A;                // 0x60: axis x perp
    hkVector4 m_perpAxis2B;                // 0x70
    f32 m_minAngle;                        // 0x80
    f32 m_maxAngle;                        // 0x84
    f32 m_strength;                        // 0x88 (hypothesis)
    u8 m_8C[4];

    void setInWorldSpace(hkRigidBody* bodyA, hkRigidBody* bodyB, const hkVector4& pivot,
                         const hkVector4& axis);   // 0x00103A4F
};
PON_SIZE(hkLimitedHingeConstraintCinfo, 0x90);

// The constraint data objects' library methods (thiscall).
void __thiscall hkRagdollData_getCinfo_001AD6C0(void* data, hkRagdollConstraintCinfo* out);
PON_REF(0x001AD6C0, &hkRagdollData_getCinfo_001AD6C0);
void __thiscall hkRagdollData_setCinfo_001AD9B0(void* data, const hkRagdollConstraintCinfo* in);
PON_REF(0x001AD9B0, &hkRagdollData_setCinfo_001AD9B0);
void __thiscall hkHingeData_getCinfo_001AE080(void* data, hkLimitedHingeConstraintCinfo* out);
PON_REF(0x001AE080, &hkHingeData_getCinfo_001AE080);
void __thiscall hkHingeData_setCinfo_001AE3D0(void* data, const hkLimitedHingeConstraintCinfo* in);
PON_REF(0x001AE3D0, &hkHingeData_setCinfo_001AE3D0);
// Body setters of the construction infos (hypothesis: body A / body B).
void __thiscall hkConstraintCinfo_setBodyA_001AD460(void* cinfo, hkRigidBody* body);
PON_REF(0x001AD460, &hkConstraintCinfo_setBodyA_001AD460);
void __thiscall hkConstraintCinfo_setBodyB_001AD4B0(void* cinfo, hkRigidBody* body);
PON_REF(0x001AD4B0, &hkConstraintCinfo_setBodyB_001AD4B0);

// The descriptor of a constraint's data (constraint +0x18): the data object
// (through one more pointer) and its type: 0x64 a limited hinge, 0x65 a ragdoll.
struct hkConstraintDataRef {
    void** m_data;      // 0x00
    s32 m_type;         // 0x04
};
// The constraint fields used here (hkConstraint).
struct hkConstraintPhysicsView {
    u8 m_00[0x0C];
    hkRigidBody* m_entityA;       // 0x0C
    hkRigidBody* m_entityB;       // 0x10
    hkWorld* m_world;             // 0x14
    hkConstraintDataRef* m_data;  // 0x18
};

// ---- the world construction info ---------------------------------------------------------
struct hkWorldCinfo {
    hkWorldCinfo();            // 0x001AF730
    hkVector4 m_gravity;       // 0x00
    u8 m_10[0x10];
    hkVector4 m_broadPhaseMin; // 0x20
    hkVector4 m_broadPhaseMax; // 0x30
    u8 m_40[4];
    f32 m_solverTau;           // 0x44
    f32 m_solverDamp;          // 0x48
    s32 m_solverIterations;    // 0x4C
    void setupSolverInfo(s32 type);   // 0x0010319C
};

// ---- Havok header code ---------------------------------------------------------------------
static inline f32 Rsqrt(f32 x) {
    return __builtin_ia32_rsqrtss((hkQuadReal){x, 0.0f, 0.0f, 0.0f})[0];
}
// hkVector4::normalize3: one Newton step on rsqrtss; all four lanes scaled.
static inline hkQuadReal Normalized3(hkQuadReal v) {
    hkQuadReal sq = v * v;
    f32 len2 = sq[2] + (sq[1] + sq[0]);
    f32 r = Rsqrt(len2);
    f32 s = (0.5f * r) * (3.0f - len2 * r * r);
    return (hkQuadReal){s, s, s, s} * v;
}
#define HK_SHUF(v, a, b, c, d) __builtin_shufflevector((v), (v), a, b, c, d)

// Quaternion rotation of a direction (inline Havok code, out of line here).
struct hkVector4Rotate : public hkVector4 {
    void setRotatedDir(const hkVector4& q, const hkVector4& v);          // 0x00103875
    void setRotatedInverseDir(const hkVector4& q, const hkVector4& v);   // 0x00103947
};

// PON_TEST: conv=thiscall args=ptr ret=ptr
// PON_TEST: poke=0x4F000140:{0|1|0|1} poke=0x4F000108:{0|0|0x40000100|0x40000100}
PON_FUNC(0x00102E25) hkBool* hkRigidBodyPhysicsView::IsNotSimulated(hkBool* result) const {
    result->m_bool = !(((const hkEntityByte40View*)this)->m_40 != 0 && m_world != NULL);
    return result;
}

// PON_TEST: conv=thiscall args=ptr ret=void execute=0x00102E25
// PON_TEST: poke=0x4F000140:{0|1|1} poke=0x4F000108:{0|0|0x40000100}
// PON_TEST: poke=0x4F00013C:0x40100100 poke=0x40100100:0x40200100 poke=0x4020014C:0x0016F10B
PON_FUNC(0x00102E41) void hkRigidBodyPhysicsView::SetTransform(const hkTransform& transform) {
    activateIfInIsland();
    hkBool b;
    if (*IsNotSimulated(&b))
        ((hkMotionSlots*)m_motion)->setTransform(transform);
}

// PON_TEST: conv=thiscall args=ptr ret=bool
// PON_TEST: poke=0x4F000100:{1|1|2} poke=0x4F000104:{3|4|3} poke=0x40000100:{1|1|1} poke=0x40000104:{3|3|3}
PON_FUNC(0x00102E6D) bool SX2BodyPair::IsEqual(const SX2BodyPair& other) const {
    return m_a == other.m_a && m_b == other.m_b;
}

// ---- SX2KeyFrameObjHeaderBody ------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr
PON_FUNC(0x00102E88) SX2KeyFrameObjHeaderBody::SX2KeyFrameObjHeaderBody(const void* cinfo, u32 id)
    : SX2ObjHeaderBody(cinfo, id) {
}

// ---- out-of-line class allocators (only the unwind funclets call them) -----------------------
// Fixed-size operator delete of a 0x50-byte class of memory class 0x22 (the
// class is not identified; 0x001065FF allocates such objects).
// PON_TEST: args=ptr ret=void poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
PON_FUNC(0x00102EA4) void HavokClass22Size50_OperatorDelete(void* p) {
    g_hkMemory_0037B1A0->deallocateChunk(p, 0x50, 0x22);
}

// hkConstraint's operator delete (memory class 0x27).
// PON_TEST: args=ptr ret=void poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C poke=0x40000104:{0x100|0xFFFF}
PON_FUNC(0x00102EF2) void hkConstraint_OperatorDelete(void* p) {
    g_hkMemory_0037B1A0->deallocateChunk(p, ((hkReferencedObject*)p)->m_memSizeAndFlags, 0x27);
}
// 0x00102EB8 / 0x00102ED5: the deleting destructors of hkEntityActivationListener
// and hkConstraintListener (generated_functions.d).

// ---- constraint construction infos -----------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,ptr ret=void
// PON_TEST: deref=0x001B6AF0:0@0x50:16 deref=0x001B6AF0:0@0x60:16 deref=0x001B6AF0:0@0x30:16
PON_FUNC(0x00102F0C) void hkRagdollConstraintCinfo::setInWorldSpace(hkRigidBody* bodyA, hkRigidBody* bodyB,
                                                                   const hkVector4& pivot,
                                                                   const hkVector4& twistAxis,
                                                                   const hkVector4& planeAxis) {
    m_bodyB = bodyB;
    m_bodyA = bodyA;
    hkVector4_setTransformedInversePos_001B6A20(&m_pivotA, &MotionOf(bodyA)->m_transform, &pivot);
    hkVector4_setTransformedInversePos_001B6A20(&m_pivotB, &MotionOf(bodyB)->m_transform, &pivot);
    hkVector4_setRotatedInverseDir_001B6AF0(&m_twistAxisA, &MotionOf(bodyA)->m_transform, &twistAxis);
    m_twistAxisA.m_quad = Normalized3(m_twistAxisA.m_quad);
    hkVector4_setRotatedInverseDir_001B6AF0(&m_twistAxisB, &MotionOf(bodyB)->m_transform, &twistAxis);
    m_twistAxisB.m_quad = Normalized3(m_twistAxisB.m_quad);
    hkVector4_setRotatedInverseDir_001B6AF0(&m_planeAxisA, &MotionOf(bodyA)->m_transform, &planeAxis);
    m_planeAxisA.m_quad = Normalized3(m_planeAxisA.m_quad);
    hkVector4_setRotatedInverseDir_001B6AF0(&m_planeAxisB, &MotionOf(bodyB)->m_transform, &planeAxis);
    m_planeAxisB.m_quad = Normalized3(m_planeAxisB.m_quad);
}

// PON_TEST: conv=thiscall args=float ret=void
PON_FUNC(0x0010314E) void hkRagdollConstraintCinfo::setPlaneMaxAngularLimit(f32 angle) {
    m_planeMaxAngle = (f32)sin(angle);
}
// PON_TEST: conv=thiscall args=float ret=void
PON_FUNC(0x00103168) void hkRagdollConstraintCinfo::setPlaneMinAngularLimit(f32 angle) {
    m_planeMinAngle = (f32)sin(angle);
}
// PON_TEST: conv=thiscall args=float ret=void
PON_FUNC(0x00103182) void hkRagdollConstraintCinfo::setConeAngularLimit(f32 angle) {
    m_coneAngle = (f32)cos(angle);
}

// Solver presets 1-9: 2, 4 or 8 iterations, each soft / medium / hard (tau,
// damping). 0x00103283 is its jump table (not_functions.d).
// PON_TEST: conv=thiscall args={0|1|2|3|4|5|6|7|8|9|10|-1} ret=void
PON_FUNC(0x0010319C) void hkWorldCinfo::setupSolverInfo(s32 type) {
    switch (type) {
    case 1:
        m_solverTau = 0.3f;
        m_solverDamp = 0.9f;
        m_solverIterations = 2;
        break;
    case 2:
        m_solverTau = 0.6f;
        m_solverDamp = 1.0f;
        m_solverIterations = 2;
        break;
    case 3:
        m_solverIterations = 2;
        m_solverTau = 0.9f;
        m_solverDamp = 1.1f;
        break;
    case 4:
        m_solverTau = 0.3f;
        m_solverDamp = 0.9f;
        m_solverIterations = 4;
        break;
    case 5:
        m_solverTau = 0.6f;
        m_solverDamp = 1.0f;
        m_solverIterations = 4;
        break;
    case 6:
        m_solverIterations = 4;
        m_solverTau = 0.9f;
        m_solverDamp = 1.1f;
        break;
    case 7:
        m_solverTau = 0.3f;
        m_solverDamp = 0.9f;
        m_solverIterations = 8;
        break;
    case 8:
        m_solverTau = 0.6f;
        m_solverDamp = 1.0f;
        m_solverIterations = 8;
        break;
    case 9:
        m_solverIterations = 8;
        m_solverTau = 0.9f;
        m_solverDamp = 1.1f;
        break;
    }
}

// ---- start-up / shut-down and queries --------------------------------------------------------
// Deletes the manager, then shuts Havok's base system down (name hypothesis).
// PON_TEST: args={0|0x40000100} ret=int poke=0x40000100:0x40100100 poke=0x40100100:0x0016F10B
PON_FUNC(0x001032DB) s32 SX2Physics_Destroy(SX2Physics* physics) {
    delete physics;
    return SX2BaseSystem_Quit();
}

// The level ray query (SX3Collide.cpp's SXCollisionWorld::Sweep): the level
// mesh casts the ray through the world.
// PON_TEST: conv=thiscall args=ptr,int,int,int,int ret=void
PON_FUNC(0x001032EE) void SX2Physics::CastRay(SX2RayQuery* query, s32 a3, s32 a4, u32 maskA, u32 maskB) {
    m_levelMesh->CastRay(m_world, query, a3, a4, maskA, maskB);
}

// The kind of an object's physics record (object +0x80): 1 for record kinds
// 0 / 1, 3 and 4 as they are, 0 for the constraint kinds 0x64 / 0x65, 2 for no
// record and anything else (name hypothesis).
// PON_TEST: args={0|0x40000100} ret=int poke=0x40000104:{0|1|2|3|4|5|0x63|0x64|0x65|0x66|0xFFFFFFFF}
PON_FUNC(0x0010330F) s32 SX2PhysicsRecord_GetKind(const SX2PhysicsRecord* record) {
    if (record != NULL) {
        u32 kind = record->m_kind;
        if (kind <= 1)
            return 1;
        if (kind == 3)
            return 3;
        if (kind == 4)
            return 4;
        if (kind > 0x63 && kind <= 0x65)
            return 0;
    }
    return 2;
}

// ---- constraints between a body and the world --------------------------------------------------
// Hands the end of a constraint held by `body` to the world's fixed body: the
// pivot and axes of that end are moved from the body's space to world space.
// PON_FIXTURE cons: poke=0x40000118:0x40200100 poke=0x40200100:0x40300100 poke=0x40300100:0x40400100
// PON_FIXTURE cons: poke=0x4010013C:0x40500100
// PON_TEST: conv=thiscall args=ptr,ptr,{0|1} ret=void use=cons poke=0x40200104:{0x64|0x65|0x66}
PON_FUNC(0x00103346) void SX2Physics::ReleaseConstraintEnd(hkConstraintPhysicsView* constraint, hkRigidBody* body,
                                                         u8 isBodyA) {
    hkConstraintDataRef* ref = constraint->m_data;
    switch (ref->m_type) {
    case 0x65: {
        void* data = *ref->m_data;
        hkRagdollConstraintCinfo info;
        hkRagdollData_getCinfo_001AD6C0(data, &info);
        hkRigidBody* fixed = hkWorld_getFixedRigidBody_001A6860(m_world);
        if (isBodyA) {
            hkConstraintCinfo_setBodyA_001AD460(data, fixed);
            hkVector4_setTransformedPos_001B69D0(&info.m_pivotA, &MotionOf(body)->m_transform, &info.m_pivotA);
            hkVector4_setRotatedDir_001B6AA0(&info.m_planeAxisA, &MotionOf(body)->m_transform, &info.m_planeAxisA);
            hkVector4_setRotatedDir_001B6AA0(&info.m_twistAxisA, &MotionOf(body)->m_transform, &info.m_twistAxisA);
        } else {
            hkConstraintCinfo_setBodyB_001AD4B0(data, fixed);
            hkVector4_setTransformedPos_001B69D0(&info.m_pivotB, &MotionOf(body)->m_transform, &info.m_pivotB);
            hkVector4_setRotatedDir_001B6AA0(&info.m_planeAxisB, &MotionOf(body)->m_transform, &info.m_planeAxisB);
            hkVector4_setRotatedDir_001B6AA0(&info.m_twistAxisB, &MotionOf(body)->m_transform, &info.m_twistAxisB);
        }
        hkRagdollData_setCinfo_001AD9B0(data, &info);
        break;
    }
    case 0x64: {
        void* data = *ref->m_data;
        hkLimitedHingeConstraintCinfo info;
        hkHingeData_getCinfo_001AE080(data, &info);
        hkRigidBody* fixed = hkWorld_getFixedRigidBody_001A6860(m_world);
        if (isBodyA) {
            hkConstraintCinfo_setBodyA_001AD460(data, fixed);
            hkVector4_setTransformedPos_001B69D0(&info.m_pivotA, &MotionOf(body)->m_transform, &info.m_pivotA);
            hkVector4_setRotatedDir_001B6AA0(&info.m_axisA, &MotionOf(body)->m_transform, &info.m_axisA);
            hkVector4_setRotatedDir_001B6AA0(&info.m_perpAxisA, &MotionOf(body)->m_transform, &info.m_perpAxisA);
            hkVector4_setRotatedDir_001B6AA0(&info.m_perpAxis2A, &MotionOf(body)->m_transform, &info.m_perpAxis2A);
        } else {
            hkConstraintCinfo_setBodyB_001AD4B0(data, fixed);
            hkVector4_setTransformedPos_001B69D0(&info.m_pivotB, &MotionOf(body)->m_transform, &info.m_pivotB);
            hkVector4_setRotatedDir_001B6AA0(&info.m_axisB, &MotionOf(body)->m_transform, &info.m_axisB);
            hkVector4_setRotatedDir_001B6AA0(&info.m_perpAxis2B, &MotionOf(body)->m_transform, &info.m_perpAxis2B);
        }
        hkHingeData_setCinfo_001AE3D0(data, &info);
        break;
    }
    }
}

// The reverse: the end held by the world becomes `body`'s again, its pivot and
// axes moved into the body's space.
// PON_TEST: conv=thiscall args=ptr,ptr,{0|1} ret=void use=cons poke=0x40200104:{0x64|0x65|0x66}
PON_FUNC(0x00103514) void SX2Physics::AttachConstraintEnd(hkConstraintPhysicsView* constraint, hkRigidBody* body,
                                                        u8 isBodyA) {
    hkConstraintDataRef* ref = constraint->m_data;
    hkTransform inv;
    hkTransform_setInverse_001B67F0(&inv, &MotionOf(body)->m_transform);
    switch (ref->m_type) {
    case 0x65: {
        void* data = *ref->m_data;
        hkRagdollConstraintCinfo info;
        hkRagdollData_getCinfo_001AD6C0(data, &info);
        if (isBodyA) {
            hkConstraintCinfo_setBodyA_001AD460(data, body);
            hkVector4_setTransformedPos_001B69D0(&info.m_pivotA, &inv, &info.m_pivotA);
            hkVector4_setRotatedDir_001B6AA0(&info.m_planeAxisA, &inv, &info.m_planeAxisA);
            hkVector4_setRotatedDir_001B6AA0(&info.m_twistAxisA, &inv, &info.m_twistAxisA);
        } else {
            hkConstraintCinfo_setBodyB_001AD4B0(data, body);
            hkVector4_setTransformedPos_001B69D0(&info.m_pivotB, &inv, &info.m_pivotB);
            hkVector4_setRotatedDir_001B6AA0(&info.m_planeAxisB, &inv, &info.m_planeAxisB);
            hkVector4_setRotatedDir_001B6AA0(&info.m_twistAxisB, &inv, &info.m_twistAxisB);
        }
        hkRagdollData_setCinfo_001AD9B0(data, &info);
        break;
    }
    case 0x64: {
        void* data = *ref->m_data;
        hkLimitedHingeConstraintCinfo info;
        hkHingeData_getCinfo_001AE080(data, &info);
        if (isBodyA) {
            hkConstraintCinfo_setBodyA_001AD460(data, body);
            hkVector4_setTransformedPos_001B69D0(&info.m_pivotA, &inv, &info.m_pivotA);
            hkVector4_setRotatedDir_001B6AA0(&info.m_axisA, &inv, &info.m_axisA);
            hkVector4_setRotatedDir_001B6AA0(&info.m_perpAxisA, &inv, &info.m_perpAxisA);
            hkVector4_setRotatedDir_001B6AA0(&info.m_perpAxis2A, &inv, &info.m_perpAxis2A);
        } else {
            hkConstraintCinfo_setBodyB_001AD4B0(data, body);
            hkVector4_setTransformedPos_001B69D0(&info.m_pivotB, &inv, &info.m_pivotB);
            hkVector4_setRotatedDir_001B6AA0(&info.m_axisB, &inv, &info.m_axisB);
            hkVector4_setRotatedDir_001B6AA0(&info.m_perpAxis2B, &inv, &info.m_perpAxis2B);
        }
        hkHingeData_setCinfo_001AE3D0(data, &info);
        break;
    }
    }
}

// ---- object bodies ---------------------------------------------------------------------------
// Freezes (keyframes, stops) or releases an object's body; a released body's
// inactive island is activated. Called on the manager; uses the manager through
// GamePointers (name hypothesis).
// PON_FIXTURE objbody: poke=0x40000180:{0|0x40100100|0x40100100|0x40100100|0x40100100|0x40100100|0x40100100}
// PON_FIXTURE objbody: poke=0x40100100:{0x40200100|0|0xFFFFFFFF|0xFFFFFFFE|0x40200100|0x40200100}
// PON_FIXTURE objbody: poke=0x40200104:0x40300100 poke=0x40300154:{0x40400100|0|0x40400100}
// PON_FIXTURE objbody: poke=0x40400100:0x40500100 poke=0x4050011C:0x000187A3 stub=0x000187A3:{0|1|2|2|1}
// PON_FIXTURE objbody: poke=0x4030013C:0x40600100 poke=0x40600100:0x40700100 poke=0x40700150:0x0016F10B
// PON_FIXTURE objbody: poke=0x40700154:0x0016F10B poke=0x40300144:{0|0x40800100|0x40800100}
// PON_FIXTURE objbody: poke=0x40800129:{0|1|0|0} poke=0x002EEC54:0x40900100 poke=0x409002BC:0x40A00100
// PON_TEST: conv=thiscall args=ptr,{0|1} ret=void use=objbody seeds=96
PON_FUNC(0x001036DC) void SX2Physics::SetObjectFrozen(SX2PhysicsObject* object, u8 frozen) {
    SX2PhysicsHandle* handle = object->m_record != NULL ? object->m_record->m_handle : NULL;
    if (handle == NULL || handle == (SX2PhysicsHandle*)-1 || handle == (SX2PhysicsHandle*)-2)
        return;
    hkRigidBody* body = handle->m_body;
    SX2BodyStateObject* state = ((SX2BodyStateView*)body)->m_state;
    if (state != NULL) {
        s32 s = state->GetState();
        if (frozen) {
            if (s != 2) {
                hkRigidBody_SetMotionMode_001AEAA0(body, 2);
                body->setLinearVelocity(g_hkZero_0037B7C0);
                body->setAngularVelocity(g_hkZero_0037B7C0);
            }
        } else if (s != 1) {
            hkRigidBody_SetMotionMode_001AEAA0(body, 1);
        }
    } else {
        hkRigidBody_SetMotionMode_001AEAA0(body, 1);
    }
    if (!frozen) {
        hkSimulationIsland* island = body->m_island;
        if (island != NULL && ((hkIslandActiveView*)island)->m_active == 0)
            hkWorld_activateIsland_001A72B0(((SX2Physics*)g_gamePointers->collisionWorld)->m_world, island);
    }
}

// PON_TEST: conv=thiscall args={0|0x40000100} ret=void poke=0x40000106:{1|2} poke=0x40000100:0x40100100 poke=0x40100100:0x0016F10B
PON_FUNC(0x00103792) void SX2Physics::RemovePhantom(hkPhantom* phantom) {
    if (phantom != NULL) {
        hkWorld_removePhantom_001A8D10(m_world, phantom);
        phantom->removeReference();
    }
}

// ---- listeners -------------------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x40000100:0x40100100 poke=0x40100118:0x0016F10B
PON_FUNC(0x001037BB) void SX2EntityActivationListener::entityDeactivatedCallback(hkEntity* entity) {
    ((SX2RigidBody*)entity)->vf06(m_physics);
}

// ---- the shape tree ------------------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,int ret=void execute=0x0011786C
// PON_TEST: poke=0x4F000108:{0|0x40100100|0x40100100|0x40100100}
// PON_TEST: poke=0x40100110:{5|0x80000000|1} poke=0x40100100:{0|0x40200100} poke=0x40100104:{0|0x40300100}
PON_FUNC(0x001037D1) void SX2ShapeTree::Insert(SX2ShapeTreeNode* node, u32 key) {
    node->m_link.parent = NULL;
    node->m_link.right = NULL;
    node->m_link.left = NULL;
    node->m_link.colour = SUTREE_RED;
    node->m_key = key;
    SUTreeNode* parent = NULL;
    SUTreeNode* cur = (SUTreeNode*)m_root;
    if (cur != NULL) {
        BOOL left;
        do {
            left = FALSE;
            parent = cur;
            if (key < ((SX2ShapeTreeNode*)cur)->m_key) {
                cur = cur->left;
                left = TRUE;
            } else {
                cur = cur->right;
            }
        } while (cur != NULL);
        if (parent == NULL)
            m_root = node;
        else if (left)
            parent->left = &node->m_link;
        else
            parent->right = &node->m_link;
    } else {
        m_root = node;
    }
    node->m_link.parent = parent;
    ((SUTreeBase*)this)->InsertFixup(&node->m_link);
}

// ---- the list instances ------------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr
template <> PON_FUNC(0x00103839) SU_LinkList<hkReferencedObject*>::Node* SU_LinkList<hkReferencedObject*>::NewNode(
    Node* prev, Node* next, const char* name) {
    return NewNodeBody(prev, next, name);
}

// PON_TEST: args=ptr,ptr ret=int execute=0x00102E6D
// PON_TEST: poke=0x40000100:{1|1|2} poke=0x40000104:{3|4|3} poke=0x40100100:{1|1|1} poke=0x40100104:{3|3|3}
PON_FUNC(0x00103864) BOOL operator==(const SX2BodyPair& a, const SX2BodyPair& b) {
    return a.IsEqual(b);
}

// ---- quaternion rotation (Havok header code) ----------------------------------------------------
// this = q v q*: (2w^2 - 1) v + 2 (q.v) q + 2w (q x v), lane by lane as SSE.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void
PON_FUNC(0x00103875) void hkVector4Rotate::setRotatedDir(const hkVector4& q, const hkVector4& v) {
    hkQuadReal vq = v.m_quad;
    f32 w = q.m_quad[3];
    f32 c0 = w * w * 2.0f - 1.0f;
    m_quad = (hkQuadReal){c0, c0, c0, c0} * vq;
    hkQuadReal qv = q.m_quad;
    qv[3] = 0.0f;
    f32 w2 = w * 2.0f;
    hkQuadReal p = qv * vq;
    volatile f32 dot = p[2] + (p[1] + p[0]);
    f32 d2 = dot * 2.0f;
    hkQuadReal cross = HK_SHUF(qv, 1, 2, 0, 3) * HK_SHUF(vq, 2, 0, 1, 3) -
                       HK_SHUF(qv, 2, 0, 1, 3) * HK_SHUF(vq, 1, 2, 0, 3);
    m_quad = m_quad + (hkQuadReal){d2, d2, d2, d2} * qv + (hkQuadReal){w2, w2, w2, w2} * cross;
}

// The inverse rotation (the conjugate: -w for the cross term).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void
PON_FUNC(0x00103947) void hkVector4Rotate::setRotatedInverseDir(const hkVector4& q, const hkVector4& v) {
    hkQuadReal vq = v.m_quad;
    f32 w = q.m_quad[3];
    f32 c0 = w * w * 2.0f - 1.0f;
    m_quad = (hkQuadReal){c0, c0, c0, c0} * vq;
    hkQuadReal qv = q.m_quad;
    qv[3] = 0.0f;
    hkQuadReal p = qv * vq;
    f32 w2 = (0.0f - w) * 2.0f;
    volatile f32 dot = p[2] + (p[1] + p[0]);
    f32 d2 = dot * 2.0f;
    hkQuadReal cross = HK_SHUF(qv, 1, 2, 0, 3) * HK_SHUF(vq, 2, 0, 1, 3) -
                       HK_SHUF(qv, 2, 0, 1, 3) * HK_SHUF(vq, 1, 2, 0, 3);
    m_quad = m_quad + (hkQuadReal){d2, d2, d2, d2} * qv + (hkQuadReal){w2, w2, w2, w2} * cross;
}

// 0x00103A22 is SX2KeyFrameObjHeaderBody's deleting destructor
// (generated_functions.d). Without a vftable store (empty body): a jump to
// ~SX2ObjHeaderBody.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00103A4A) SX2KeyFrameObjHeaderBody::~SX2KeyFrameObjHeaderBody() {
}

// The hinge axis is normalized and kept in both bodies' spaces; a perpendicular
// axis is built from the two components of largest magnitude (the smallest
// becomes 0), normalized, crossed with the axis and kept in A's space and,
// through world space, in B's.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void execute=0x00103875 execute=0x00103947
// PON_TEST: deref=0x001B6A20:0@0x30:16 deref=0x001B6A20:0@0x40:16
PON_FUNC(0x00103A4F) void hkLimitedHingeConstraintCinfo::setInWorldSpace(hkRigidBody* bodyA, hkRigidBody* bodyB,
                                                                         const hkVector4& pivot,
                                                                         const hkVector4& axis) {
    m_bodyB = bodyB;
    m_bodyA = bodyA;
    hkVector4 n;
    n.m_quad = Normalized3(axis.m_quad);
    ((hkVector4Rotate*)&m_axisA)->setRotatedInverseDir(MotionOf(bodyA)->m_rotation, n);
    ((hkVector4Rotate*)&m_axisB)->setRotatedInverseDir(MotionOf(m_bodyB)->m_rotation, n);
    hkVector4_setTransformedInversePos_001B6A20(&m_pivotA, &MotionOf(bodyA)->m_transform, &pivot);
    hkVector4_setTransformedInversePos_001B6A20(&m_pivotB, &MotionOf(m_bodyB)->m_transform, &pivot);

    s32 k1 = 1;
    s32 k2 = 2;
    s32 smallest = 0;
    f32 ax = (f32)fabs(m_axisA.m_quad[0]);
    f32 ay = (f32)fabs(m_axisA.m_quad[1]);
    f32 az = (f32)fabs(m_axisA.m_quad[2]);
    f32 m;
    s32 a, b;
    if (!(ax <= ay)) {
        m = ay;
        a = 0;
        smallest = 1;
    } else {
        m = ax;
        a = k1;
    }
    if (m > az) {
        b = smallest;
        smallest = 2;
    } else {
        b = k2;
    }
    m_perpAxisA.m_quad[smallest] = 0.0f;
    m_perpAxisA.m_quad[a] = m_axisA.m_quad[b];
    m_perpAxisA.m_quad[b] = 0.0f - m_axisA.m_quad[a];
    m_perpAxisA.m_quad = Normalized3(m_perpAxisA.m_quad);

    hkQuadReal p = m_perpAxisA.m_quad;
    hkQuadReal x = m_axisA.m_quad;
    m_perpAxis2A.m_quad = HK_SHUF(x, 1, 2, 0, 3) * HK_SHUF(p, 2, 0, 1, 3) -
                          HK_SHUF(x, 2, 0, 1, 3) * HK_SHUF(p, 1, 2, 0, 3);
    hkVector4Rotate world;
    world.setRotatedDir(MotionOf(m_bodyA)->m_rotation, m_perpAxis2A);
    ((hkVector4Rotate*)&m_perpAxis2B)->setRotatedInverseDir(MotionOf(m_bodyB)->m_rotation, world);
}

// ---- hkConvexWelderShape (Havok header class; vftable 0x0029F510) --------------------------------
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x40000104:0x40100100 poke=0x40100106:{1|7}
PON_FUNC(0x00103CA5) hkConvexWelderShape::hkConvexWelderShape(const hkConvexWelderShapeCinfo& info) {
    m_userData = info.m_userData;
    m_child = info.m_child;
    m_child->addReference();
}
// 0x00103CCF is its deleting destructor (generated_functions.d).

// PON_TEST: conv=thiscall ret=void poke=0x4F00010C:0x40100100 poke=0x40100106:{1|2} poke=0x40100100:0x40200100
// PON_TEST: poke=0x40200100:0x0016F10B
PON_FUNC(0x00103CF7) hkConvexWelderShape::~hkConvexWelderShape() {
    m_child->removeReference();
}

// ---- anti-gravity regions ------------------------------------------------------------------------
// The level's anti-gravity regions (created by 0x00108BAE, no bound check).
PON_DATA(0x0030BF20) hkPhantom* g_antiGravityRegions[17];
PON_DATA(0x0030BF64) s32 g_numAntiGravityRegions;

// Removes every region from the world (static; through GamePointers).
// PON_TEST: ret=void poke=0x002EEC54:0x40900100 poke=0x409002BC:0x40A00100 poke=0x0030BF64:{0|1|3}
// PON_TEST: poke=0x0030BF20:{0x40000100|0} poke=0x0030BF24:0x40100100 poke=0x0030BF28:{0|0x40200100}
PON_FUNC(0x00103D3E) void SX2Physics_RemoveAntiGravityRegions() {
    for (s32 i = 0; i < g_numAntiGravityRegions; i++) {
        if (g_antiGravityRegions[i] != NULL) {
            ((SX2Physics*)g_gamePointers->collisionWorld)->RemovePhantom(g_antiGravityRegions[i]);
            g_antiGravityRegions[i] = NULL;
        }
    }
    g_numAntiGravityRegions = 0;
}

// ---- impulses ------------------------------------------------------------------------------------
// Applies an impulse (game units) at a point to an object's body (no test of
// the -1 / -2 handles).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void poke=0x40000180:{0|0x40300100}
// PON_TEST: poke=0x40300100:0x40400100 poke=0x40400104:0x40500100 poke=0x4050013C:0x40600100
// PON_TEST: poke=0x40600100:0x40700100 poke=0x40700160:0x0016F111
PON_FUNC(0x00103D7E) void SX2Physics::ApplyImpulse(SX2PhysicsObject* object, const Vec3* point, const Vec3* impulse) {
    if (object->m_record == NULL)
        return;
    hkRigidBody* body = object->m_record->m_handle->m_body;
    hkVector4 in;
    in.m_quad = (hkQuadReal){impulse->x, impulse->y, impulse->z, 0.0f};
    hkVector4 hkImpulse;
    GameToHavokPoint(&hkImpulse, &in);
    in.m_quad = (hkQuadReal){point->x, point->y, point->z, 0.0f};
    hkVector4 hkPoint;
    GameToHavokPoint(&hkPoint, &in);
    body->activateIfInIsland();
    ((hkMotionSlots*)body->m_motion)->applyPointImpulse(hkImpulse, hkPoint);
}

// ---- adding bodies --------------------------------------------------------------------------------
// Adds a body to the world. While the level loads, constraints waiting for this
// body (m_8C / m_98 / m_A4) are re-attached and added. Bodies added while
// loading (or forced) get a library call (0x001A6240) and their object's record
// flag 2 becomes 8 as well; a dynamic object body at rest gets an
// SX2FlagMovedAction (0.05, 5 degrees).
// PON_FIXTURE add: poke=0x4F0001B0:{0|1|1} poke=0x4F00018C:0x40400100 poke=0x4F000190:{0|1|2}
// PON_FIXTURE add: poke=0x4F000198:0x40500100 poke=0x4F0001A4:0x40600100
// PON_FIXTURE add: poke=0x40400100:{0x40000100|0x40B00100} poke=0x40400104:0x40000100
// PON_FIXTURE add: poke=0x40500100:0x40700100 poke=0x40500104:0x40710100 poke=0x40600100:{0|1|0}
// PON_FIXTURE add: poke=0x40600101:{1|0} poke=0x40700118:0x40720100 poke=0x40720100:0x40730100
// PON_FIXTURE add: poke=0x40730100:{0x1234|0|0x1234} poke=0x40700114:{0|0x40740100} poke=0x40700110:{0x40000100|0x40B00100}
// PON_FIXTURE add: poke=0x40700106:{1|2} poke=0x40700100:0x40750100 poke=0x40750100:0x0016F10B
// PON_FIXTURE add: poke=0x40000144:{0|0x40760100} poke=0x40710118:0x40720100 poke=0x40710110:0x40B00100
// PON_FIXTURE add: poke=0x40710106:1 poke=0x40710114:0 poke=0x40710100:0x40750100
// PON_FIXTURE body: poke=0x40000100:0x40800100 poke=0x40800130:0x000187A3 stub=0x000187A3:{0|0x40900100|0x40900100}
// PON_FIXTURE body: poke=0x40900180:0x40910100 poke=0x40910120:{0x40000000|0x40400000|0x41400000}
// PON_FIXTURE body: poke=0x4000013C:0x40A00100 poke=0x40A00100:0x40A10100 poke=0x40A10118:0x00018760
// PON_FIXTURE body: stub=0x00018760:{7|6|1|1} poke=0x40A00140:{0|0x3C000000|0x3F800000}
// PON_FIXTURE body: poke=0x40A00144:0 poke=0x40A00148:{0|0x3C800000} poke=0x40A0014C:0x7FC00000
// PON_FIXTURE body: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E100000
// PON_FIXTURE body: poke=0x4E100006:{1|2} poke=0x4E100000:0x4E200100 poke=0x4E200100:0x0016F10B
// PON_TEST: conv=thiscall args=ptr,ptr,{0|1} ret=void use=add,body seeds=128
// PON_TEST: deref=0x00103514:ecx@0x28:4
PON_FUNC(0x00103E37) void SX2Physics::AddBody(SX2RigidBody* body, u8* reattached, u8 force) {
    hkWorld_addEntity_001A9A10(m_world, body);
    if (m_B0) {
        u8* flags = m_A4.m_data;
        hkConstraintPhysicsView** cons = m_98.m_data;
        for (hkRigidBody** b = m_8C.m_data; b != m_8C.m_data + m_8C.m_size; b++, cons++, flags++) {
            if (*b != body)
                continue;
            if ((*cons)->m_data->m_data != NULL) {
                if ((*cons)->m_world != NULL) {
                    hkBool removed;
                    hkWorld_removeConstraint_001A7010(m_world, &removed, *cons);
                }
                hkConstraintPhysicsView* c = *cons;
                bool hadIsland = c->m_entityB->m_island != NULL;
                __asm__ volatile("" ::"r"(hadIsland));   // read on both paths, as the original
                if (*flags == 0) {
                    if (*b != c->m_entityB)
                        AttachConstraintEnd(c, *b, 0);
                } else {
                    AttachConstraintEnd(c, *b, *flags);
                    if (!hadIsland)
                        ReleaseConstraintEnd(*cons, (*cons)->m_entityB, 0);
                }
                hkWorld_addConstraint_001A78D0(m_world, *cons);
            }
            ((hkReferencedObject*)*cons)->removeReference();
            *cons = NULL;
            *reattached = 1;
        }
    }
    if (force || m_loading) {
        hkEntity_Fn_001A6240(body);
        SX2PhysicsObject* object = (SX2PhysicsObject*)body->GetLoadedObject();
        if (object != NULL && ((s32)object->m_record->m_flags & 2) != 0)
            object->m_record->m_flags = (f32)((s32)object->m_record->m_flags | 8);
    }
    if (body->GetLoadedObject() != NULL && body->m_motion->getType() != 7 && body->m_motion->getType() != 6) {
        hkQuadReal v = body->m_motion->m_linearVelocity.m_quad;
        hkQuadReal sq = v * v;
        volatile f32 len2 = sq[2] + (sq[1] + sq[0]);
        if (0.01f > len2) {
            ((SX2ObjHeaderBody*)body)->m_D4 = 0;
            SX2FlagMovedAction* action = new SX2FlagMovedAction(this, body, 0.05f, 5.0f);
            hkWorld_addAction_001A8AE0(m_world, action);
            action->removeReference();
        }
    }
}

// ---- deferred removal ------------------------------------------------------------------------------
// Removes the queued bodies from the world and releases them.
// PON_TEST: conv=thiscall ret=void poke=0x4F000144:0x40000100 poke=0x4F000148:{0|1|3}
// PON_TEST: poke=0x40000100:0x40100100 poke=0x40000104:0x40200100 poke=0x40000108:0x40300100
// PON_TEST: poke=0x40100144:{0|1} poke=0x40200144:{1|0} poke=0x40300144:1 poke=0x40100106:{1|2}
// PON_TEST: poke=0x40200106:1 poke=0x40300106:2 poke=0x40100100:0x40400100 poke=0x40200100:0x40400100
// PON_TEST: poke=0x40300100:0x40400100 poke=0x40400100:0x0016F10B
PON_FUNC(0x00104072) void SX2Physics::FlushRemovedBodies() {
    for (hkRigidBody** b = m_removeBodies.m_data; b != m_removeBodies.m_data + m_removeBodies.m_size; b++) {
        if ((*b)->m_island != NULL) {
            hkBool removed;
            hkWorld_removeEntity_001A9F30(m_world, &removed, *b);
        }
        (*b)->removeReference();
    }
    m_removeBodies.m_size = 0;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F00015C:0x40000100 poke=0x4F000160:{0|1|3}
PON_FUNC(0x001040BD) void SX2Physics::FlushRemovedConstraints() {
    for (hkConstraint** c = m_removeConstraints.m_data; c != m_removeConstraints.m_data + m_removeConstraints.m_size;
         c++) {
        hkBool removed;
        hkWorld_removeConstraint_001A7010(m_world, &removed, (hkConstraintPhysicsView*)*c);
    }
    m_removeConstraints.m_size = 0;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000174:0x40000100 poke=0x4F000178:{0|1|3}
PON_FUNC(0x001040EE) void SX2Physics::FlushRemovedActions() {
    for (hkAction** a = m_removeActions.m_data; a != m_removeActions.m_data + m_removeActions.m_size; a++)
        m_world->removeAction_001A6A50(*a);
    m_removeActions.m_size = 0;
}

// ---- listeners (out-of-line destructors, constructor) -------------------------------------------
// 0x00104118 / 0x00104176 are the deleting destructors (generated_functions.d).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00104134) SX2EntityActivationListener::~SX2EntityActivationListener() {
}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x0010413B) SX2ConstraintListener::SX2ConstraintListener(SX2Physics* physics) {
    m_physics = physics;
    hkWorld_addConstraintListener_001A6440(physics->m_world, this);
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00104192) SX2ConstraintListener::~SX2ConstraintListener() {
}

// ---- the shape tree ----------------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40000100} poke=0x4F000114:{0|0x40100100|0}
// PON_TEST: poke=0x40100100:0 poke=0x40100114:0
PON_FUNC(0x00104199) void SX2ShapeTree::Clear() {
    if (m_pool != NULL)
        operator delete(m_pool);
    SX2ShapeTree* next = m_next;
    if (next != NULL) {
        next->Clear();
        operator delete(next);
    }
    m_pool = NULL;
    m_next = NULL;
    m_capacity = 0;
    m_count = 0;
    m_free = NULL;
    m_root = NULL;
    m_canGrow = 1;
}

// ---- the list instances ----------------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr poke=0x4F000104:{0|0x40100100} stub=0x00103839:0x40200100
template <> PON_FUNC(0x001041DE) SULinkNode<hkReferencedObject*>* SU_LinkList<hkReferencedObject*>::AddTailValue(
    hkReferencedObject* value, const char* name) {
    return AddTailValueBody(value, name);
}

// PON_TEST: conv=thiscall args=ptr,{0|0x40200100} ret=ptr execute=0x00103864 execute=0x00102E6D
// PON_TEST: poke=0x4F000100:{0|0x40100100|0x40100100} poke=0x40200100:{0|0x40100100} poke=0x40100100:{0|0x40300100}
// PON_TEST: poke=0x40100108:{1|1|5} poke=0x4010010C:{2|2|2} poke=0x40300108:1 poke=0x4030010C:2
// PON_TEST: poke=0x40000100:{1|5|1} poke=0x40000104:2
template <> PON_FUNC(0x0010420A) SULinkNode<SX2BodyPair>* SU_LinkList<SX2BodyPair>::Find(const SX2BodyPair& value,
                                                                                        Node* after) {
    return FindBody(value, after);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr stub=0x00046D5B:{0x40300000|0x40300100|0}
template <> PON_FUNC(0x0010423E) SULinkNode<SX2BodyPair>* SU_LinkList<SX2BodyPair>::NewNode(Node* prev, Node* next,
                                                                                           const char* name) {
    return NewNodeBody(prev, next, name);
}

// After a step: the queued constraints, actions and bodies go, then every active
// body of the world's active islands copies its state to the game (slot 5) and
// runs slot 16.
// PON_FIXTURE flush: poke=0x4F000110:0x40000100 poke=0x4000010C:{0|1|2} poke=0x40000108:0x40100100
// PON_FIXTURE flush: poke=0x40100100:0x40200100 poke=0x40100104:0x40210100 poke=0x40200140:{0|2|1}
// PON_FIXTURE flush: poke=0x4020013C:0x40300100 poke=0x40210140:1 poke=0x4021013C:0x40310100
// PON_FIXTURE flush: poke=0x40300100:0x40400100 poke=0x40300104:0x40410100 poke=0x40310100:0x40400100
// PON_FIXTURE flush: poke=0x40400100:0x40500100 poke=0x40410100:0x40500100
// PON_FIXTURE flush: poke=0x40500114:0x00023ECD poke=0x40500140:0x00023ECD
// PON_FIXTURE flush: stub=0x001A61F0:0x40600100 poke=0x40600100:{0|1|1}
// PON_TEST: conv=thiscall ret=void use=flush seeds=96
PON_FUNC(0x00104279) void SX2Physics::UpdateActiveBodies() {
    FlushRemovedConstraints();
    FlushRemovedActions();
    FlushRemovedBodies();
    hkWorldIslandsView* world = (hkWorldIslandsView*)m_world;
    hkArray<hkIslandEntitiesView*>* islands = &world->m_activeIslands;
    u32 numIslands = world->m_activeIslands.m_size;
    for (u32 i = 0; i < numIslands; i++) {
        hkArray<SX2RigidBody*>* entities = &islands->m_data[i]->m_entities;
        u32 n = entities->m_size;
        for (u32 j = 0; j < n; j++) {
            SX2RigidBody* e = entities->m_data[j];
            hkBool active;
            if (*e->isActive_001A61F0(&active)) {
                e->vf05();
                e->vf10();
            }
        }
    }
}

// Queues an actor's body for removal: the body leaves the actor list (+0xD4)
// and the actor forgets it (+0x46C / +0x468).
// PON_FIXTURE arr: stub=0x00184D90:0 poke=0x4F00014C:{0|2|0x80000004} poke=0x4F000148:{0|2|1}
// PON_FIXTURE arr: poke=0x4F000144:0x40700100
// PON_TEST: conv=thiscall args=ptr ret=void use=arr poke=0x400001AC:{0|1} poke=0x400001C0:0x40100100
PON_FUNC(0x00104304) void SX2Physics::RemoveRigidBody_00104304(hkRigidBody* body) {
    SX2ActorBody* actorBody = (SX2ActorBody*)body;
    hkArrayPushBack(m_removeBodies, body);
    if (actorBody->m_AC)
        m_28--;
    m_D4.Remove((SULinkNode<hkReferencedObject*>*)actorBody->m_C4);
    actorBody->m_actor->m_body = NULL;
    actorBody->m_actor->m_468 = 0;
    actorBody->m_actor = NULL;
}

// Queues a broken constraint for removal (SX2Constraints.cpp).
// PON_TEST: conv=thiscall args=ptr ret=void stub=0x00184D90:0 poke=0x4F000164:{0|2|0x80000004} poke=0x4F000160:{0|2|1}
// PON_TEST: poke=0x4F00015C:0x40700100
PON_FUNC(0x00104370) void SX2Physics::RemoveConstraint(hkConstraint* constraint) {
    hkArrayPushBack(m_removeConstraints, constraint);
}

// Queues an action for removal once (SX2FlagMovedAction fires).
// PON_TEST: conv=thiscall args=ptr ret=void stub=0x00184D90:0 poke=0x4F00017C:{0|3|0x80000004} poke=0x4F000178:{0|2|1|-1}
// PON_TEST: poke=0x4F000174:0x40700100 poke=0x40700104:{0x40000100|0}
PON_FUNC(0x0010439E) void SX2Physics::ActionFired(hkAction* action) {
    if (hkArrayIndexOf(m_removeActions, action) == -1)
        hkArrayPushBack(m_removeActions, action);
}

// Removes a level object's body: at once when forced (handle -1), else only
// when every constraint of the body is of type 11 (handle -2).
// PON_FIXTURE lobj: poke=0x40000180:{0|0x40100100|0x40100100|0x40100100|0x40100100}
// PON_FIXTURE lobj: poke=0x40100100:{0x40200100|0|0xFFFFFFFF|0xFFFFFFFE|0x40200100|0x40200100}
// PON_FIXTURE lobj: poke=0x40200104:0x40300100 poke=0x4030018C:{0|1|2} poke=0x40300188:0x40400100
// PON_FIXTURE lobj: poke=0x40400100:{0|0x40500100} poke=0x40400104:0x40500100 poke=0x40500100:0x40600100
// PON_FIXTURE lobj: poke=0x40600120:0x00018760 stub=0x00018760:{11|11|3}
// PON_TEST: conv=thiscall args=ptr,{0|1|0x100} ret=void use=lobj,arr seeds=96 stub=0x0010420A:0x40800100
PON_FUNC(0x001043ED) void SX2Physics::RemoveLoadedObject_001043ED(void* objectPtr, s32 force) {
    SX2PhysicsObject* object = (SX2PhysicsObject*)objectPtr;
    if (object->m_record == NULL)
        return;
    SX2PhysicsHandle* handle = object->m_record->m_handle;
    if (handle == NULL || handle == (SX2PhysicsHandle*)-1 || handle == (SX2PhysicsHandle*)-2)
        return;
    hkRigidBody* body = handle->m_body;
    if ((u8)force) {
        hkArrayPushBack(m_removeBodies, body);
        m_E4.Remove(m_E4.Find(*(SX2BodyPair*)handle, NULL));
        object->m_record->m_handle = (SX2PhysicsHandle*)-1;
        return;
    }
    hkEntityConstraintArrayView* view = (hkEntityConstraintArrayView*)body;
    for (s32 i = 0; i < view->m_constraints.m_size; i++) {
        hkConstraint* c = view->m_constraints.m_data[i];
        if (c != NULL && c->getType() != 11)
            return;
    }
    hkArrayPushBack(m_removeBodies, body);
    m_E4.Remove(m_E4.Find(*(SX2BodyPair*)handle, NULL));
    object->m_record->m_handle = (SX2PhysicsHandle*)-2;
}

// PON_TEST: conv=thiscall args=int ret=void stub=0x00046D5B:{0x40300000|0} stub=0x00148366:0
// PON_TEST: poke=0x4F000100:{0|0x40100100|0x40100100} poke=0x4F000114:{0|0x40200100|0}
// PON_TEST: poke=0x40200100:0x40400100 poke=0x40200114:0
PON_FUNC(0x001044FB) void SX2ShapeTree::Grow(s32 count) {
    if (m_pool == NULL) {
        AddBlock(count);
    } else if (m_next != NULL) {
        m_next->Grow(count);
    } else {
        SX2ShapeTree* next = new ("z:/m3/code/SU/SUTree.h", 0x2A6) SX2ShapeTree;
        m_next = next;
        next->AddBlock(count);
        m_next->m_canGrow = 1;
    }
}

// Out-of-line hkArray destructor (1-byte elements) for the unwinding of frames
// holding such arrays.
// PON_TEST: conv=thiscall ret=void poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: poke=0x4F000108:{0|4|0x80000004|0x10|-1}
PON_FUNC(0x0010458F) void __thiscall hkArray_Destructor1(hkArray<u8>* array) {
    if (array->m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(array->m_data, array->m_capacityAndFlags & 0x7FFFFFFF, 0x12);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:{0|0x40100100} stub=0x0010423E:0x40200100
template <> PON_FUNC(0x001045B0) SX2BodyPair* SU_LinkList<SX2BodyPair>::AddTail(const char* name) {
    return AddTailBody(name);
}

// ---- destruction ---------------------------------------------------------------------------------
// In-order iterator over a tree (LouieTree.h's LouieTextIter; Begin 0x0013C5D0,
// Next 0x0013FFAC, folded code shared by every tree instance).
struct SX2ShapeTreeIter {
    SX2ShapeTreeNode* m_node;
    SX2ShapeTree* m_tree;
    void Begin();
    void Next(s32 a1);
};
PON_REF(0x0013C5D0, &SX2ShapeTreeIter::Begin);
PON_REF(0x0013FFAC, &SX2ShapeTreeIter::Next);

// Releases everything the manager holds: regions, queued removals, the world,
// the bodies of the object list (+0xE4: the body, else the first word) and the
// actor list (+0xD4), the cached shapes, the waiting constraints, listeners,
// the collision filter and the level mesh.
// PON_FIXTURE dtor: poke=0x002EEC54:0x40900100 poke=0x409002BC:0x40A00100 poke=0x0030BF64:0
// PON_FIXTURE dtor: poke=0x4F000110:0x40000100 poke=0x40000106:{1|2} poke=0x40000100:0x40010100
// PON_FIXTURE dtor: poke=0x40010100:0x0016F10B poke=0x4F0001E4:{0|0x40100100} poke=0x40100100:{0x40100200|0}
// PON_FIXTURE dtor: poke=0x40100108:0x40020100 poke=0x4010010C:{0|0x40030100} poke=0x40100200:0
// PON_FIXTURE dtor: poke=0x40100208:{0|0x40020100} poke=0x4010020C:0 poke=0x40020106:{1|2|3}
// PON_FIXTURE dtor: poke=0x40030106:1 poke=0x40020100:0x40010100 poke=0x40030100:0x40010100
// PON_FIXTURE dtor: poke=0x4F0001D4:{0|0x40200100} poke=0x40200100:0 poke=0x40200108:0x40040100
// PON_FIXTURE dtor: poke=0x40040106:{1|2} poke=0x40040100:0x40010100
// PON_FIXTURE dtor: stub=0x0013C5D0:0 out=0x0013C5D0:ecx@0:{0|0x40300100}
// PON_FIXTURE dtor: poke=0x40300114:0x40050100 poke=0x40050106:{1|2} poke=0x40050100:0x40010100
// PON_FIXTURE dtor: out=0x0013FFAC:ecx@0:{0|0|0x40300100}
// PON_FIXTURE dtor: poke=0x4F000198:0x40400100 poke=0x4F00019C:{0|2} poke=0x40400100:0x40060100
// PON_FIXTURE dtor: poke=0x40400104:0x40070100 poke=0x40060106:{1|2} poke=0x40070106:1
// PON_FIXTURE dtor: poke=0x40060100:0x40010100 poke=0x40070100:0x40010100
// PON_FIXTURE dtor: poke=0x4F000120:{0|0x40500100} poke=0x40500104:0x40010100
// PON_FIXTURE dtor: poke=0x4F0001F4:{0|0x40510100} poke=0x40510100:0x40010100
// PON_FIXTURE dtor: poke=0x4F000124:{0|0x40520100} poke=0x40520100:0x40010100
// PON_FIXTURE dtor: poke=0x4F00011C:0x40530100 poke=0x40530106:{1|2} poke=0x40530100:0x40010100
// PON_FIXTURE dtor: poke=0x4F000104:0x40540100 poke=0x40540106:{1|2} poke=0x40540100:0x40010100
// PON_FIXTURE dtor: poke=0x4054012C:0x40550100 poke=0x40550106:{1|2} poke=0x40550100:0x40010100
// PON_FIXTURE dtor: poke=0x4F000114:{0|0x40560100} poke=0x40560106:{1|2} poke=0x40560100:0x40010100
// PON_FIXTURE dtor: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_FIXTURE dtor: poke=0x4F000230:{0|0x80000000|4} poke=0x4F000224:{0|0x80000000|4}
// PON_FIXTURE dtor: poke=0x4F000218:{0|0x80000000|4} poke=0x4F00020C:{0|0x80000000|4}
// PON_FIXTURE dtor: poke=0x4F000200:{0|0x80000000|4} poke=0x4F0001AC:{0|0x80000000|4}
// PON_FIXTURE dtor: poke=0x4F0001A0:{0|0x80000000|4} poke=0x4F000194:{0|0x80000000|4}
// PON_FIXTURE dtor: poke=0x4F000188:{0|0x80000000|4} poke=0x4F00017C:{0|0x80000000|4}
// PON_FIXTURE dtor: poke=0x4F000170:{0|0x80000000|4} poke=0x4F000164:{0|0x80000000|4}
// PON_FIXTURE dtor: poke=0x4F000158:{0|0x80000000|4} poke=0x4F00014C:{0|0x80000000|4}
// PON_FIXTURE dtor: poke=0x4F000140:{0|0x80000000|4} poke=0x4F000134:{0|0x80000000|4}
// PON_TEST: conv=thiscall ret=void use=dtor seeds=96
PON_FUNC(0x001045D8) SX2Physics::~SX2Physics() {
    SX2Physics_RemoveAntiGravityRegions();
    FlushRemovedConstraints();
    FlushRemovedBodies();
    FlushRemovedActions();
    ((hkReferencedObject*)m_world)->removeReference();
    m_world = NULL;
    for (SULinkNode<SX2BodyPair>* n = m_E4.m_head; n != NULL;) {
        SULinkNode<SX2BodyPair>* node = n;
        n = n->m_next;
        hkRigidBody* body = node->m_data.m_b;
        if (body != NULL || (body = node->m_data.m_a) != NULL)
            body->removeReference();
    }
    for (SULinkNode<hkReferencedObject*>* n = m_D4.m_head; n != NULL;) {
        SULinkNode<hkReferencedObject*>* node = n;
        n = n->m_next;
        node->m_data->removeReference();
    }
    m_28 = 0;
    SX2ShapeTreeIter it;
    it.m_node = NULL;
    it.m_tree = &m_shapes;
    for (it.Begin(); it.m_node != NULL; it.Next(0))
        it.m_node->m_shape->removeReference();
    for (hkConstraintPhysicsView** c = m_98.m_data; c != m_98.m_data + m_98.m_size; c++)
        ((hkReferencedObject*)*c)->removeReference();
    if (m_contacts != NULL)
        delete m_contacts;
    if (m_activationListener != NULL)
        delete m_activationListener;
    if (m_constraintListener != NULL)
        delete m_constraintListener;
    m_filter->removeReference();
    ((hkReferencedObject*)m_levelMesh->m_bvTree)->removeReference();
    m_levelMesh->removeReference();
    if (m_14 != NULL)
        m_14->removeReference();
    m_E4.Clear();
    // The members follow (reverse order): arrays, the lists (Clear), the tree (Clear).
}
// 0x0010590F is its deleting destructor (generated_functions.d).

// ---- queries ---------------------------------------------------------------------------------
// Counts the bodies in the box a-b (game space) whose object kind is selected
// by `mask` (bit 0: kind 0, 1: kind 1000, 2: kind 3, 3: kind 4, 4: kind 100;
// mask 0 counts every kind listed); the level background (+0x14) counts once
// when one of its triangles in the box has a material without flag 0x400000.
// Types 3 / 4 never count.
// PON_FIXTURE query: poke=0x4F000110:{0|0x40400100|0x40400100|0x40400100} poke=0x404001C4:0x40410100
// PON_FIXTURE query: poke=0x40410100:0x40420100 poke=0x40420124:0x00182EE0
// PON_FIXTURE query: out=0x00182EE0:1@0:0x40430100 out=0x00182EE0:1@4:{0|2|3} out=0x00182EE0:1@8:{0x80000000|4|3}
// PON_FIXTURE query: poke=0x40430104:{0|0x40000110|0x40010110} poke=0x4043010C:0x40010110 poke=0x40430114:0x40020110
// PON_FIXTURE query: poke=0x40000118:{1|2} poke=0x40000120:0x40440100 poke=0x40010118:1 poke=0x40010120:0x40450100
// PON_FIXTURE query: poke=0x40020118:1 poke=0x40020120:0x40460100 poke=0x404401A0:{0|3|4|7}
// PON_FIXTURE query: poke=0x404501A0:8 poke=0x404601A0:8 poke=0x4F000114:{0|0x40440100|0x40450100}
// PON_FIXTURE query: poke=0x40440100:0x40470100 poke=0x40450100:0x40470100 poke=0x40460100:0x40470100
// PON_FIXTURE query: poke=0x40470130:0x000187A3 stub=0x000187A3:{0|0x40480100|0x40490100}
// PON_FIXTURE query: poke=0x40480180:0x404A0100 poke=0x40490180:{0|0x404B0100} poke=0x404A0104:{0|1000|3|4|100|7}
// PON_FIXTURE query: poke=0x404B0104:{4|100|0} poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_FIXTURE query: poke=0x4F000104:0x404C0100 poke=0x404C012C:0x404D0100 poke=0x404D010C:0x404E0100
// PON_FIXTURE query: poke=0x404D0100:0x404F0100 poke=0x404F0130:0x00182EE0 poke=0x404E0128:0x40500100
// PON_FIXTURE query: stub=0x000AB993:0x40510100 poke=0x40510150:{0|0x400000|0x400000} execute=0x000F584B
// PON_TEST: conv=thiscall args=ptr,ptr,{0|1|2|4|8|0x10|0x1F} ret=int use=query seeds=128
PON_FUNC(0x00104A1D) s32 SX2Physics::CountObjectsInBox(const Vec3* a, const Vec3* b, u32 mask) {
    hkVector4 in;
    hkVector4 tmp;
    hkAabb aabb;
    in.m_quad = (hkQuadReal){a->x, a->y, a->z, 0.0f};
    aabb.m_min = *GameToHavokPoint(&tmp, &in);
    in.m_quad = (hkQuadReal){b->x, b->y, b->z, 0.0f};
    hkVector4 tmp2;
    aabb.m_max = *GameToHavokPoint(&tmp2, &in);
    hkArrayMember<hkBroadPhaseHit> hits;
    hits.m_data = NULL;
    hits.m_size = 0;
    hits.m_capacityAndFlags = 0x80000000;
    s32 count = 0;
    if (m_world != NULL) {
        ((hkWorldBroadPhaseView*)m_world)->m_broadPhase->querySingleAabb(&aabb, &hits);
        s32 n = hits.m_size;
        for (s32 i = 0; i < n; i++) {
            u8* handle = hits.m_data[i].m_handle;
            hkCollidable* collidable = handle != NULL ? (hkCollidable*)(handle - 0x10) : NULL;
            SX2RigidBody* body = collidable->m_type == 1 ? (SX2RigidBody*)collidable->m_owner : NULL;
            if (body == NULL || body->m_type == 3 || body->m_type == 4)
                continue;
            if (body == (SX2RigidBody*)m_14) {
                SX2CollisionMesh* mesh = (SX2CollisionMesh*)SX2CollisionMesh_GetBvTree_000F584B(m_levelMesh)->m_childShape;
                hkArrayMember<u32> keys;
                keys.m_data = NULL;
                keys.m_size = 0;
                keys.m_capacityAndFlags = 0x80000000;
                SX2CollisionMesh_GetBvTree_000F584B(m_levelMesh)->queryAabb(aabb, keys);
                s32 nkeys = keys.m_size;
                for (s32 j = 0; j < nkeys; j++) {
                    u32 group, index;
                    SX2MaterialGroup* m = SX2DecodeMaterial_000AB993(mesh->m_materials[keys.m_data[j]], &group, &index, NULL);
                    if ((m->m_flags & 0x400000) == 0) {
                        count++;
                        break;
                    }
                }
                continue;
            }
            SX2PhysicsObject* object = (SX2PhysicsObject*)body->GetLoadedObject();
            if (object == NULL || object->m_record == NULL)
                continue;
            u32 kind = object->m_record->m_kind;
            u32 bit;
            if (kind == 0)
                bit = mask & 1;
            else if (kind == 1000)
                bit = mask & 2;
            else if (kind == 3)
                bit = mask & 4;
            else if (kind == 4)
                bit = mask & 8;
            else if (kind == 100)
                bit = mask & 0x10;
            else
                continue;
            if (bit != 0 || mask == 0)
                count++;
        }
    }
    return count;
}

// The same for a sphere (centre in game space, radius in game units) through
// its box; the distance test compares the squared Havok-space distance with the
// squared unscaled radius (original quirk: the radius is scaled for the box only).
// PON_TEST: conv=thiscall args=float,float,float,float,{0|1|2|4|8|0x10|0x1F} ret=int use=query seeds=128
// PON_TEST: poke=0x40440170:{0|0x3F800000} poke=0x4044013C:0x40440100 poke=0x4045013C:0x40450100
// PON_TEST: poke=0x4046013C:0x40460100 poke=0x40450170:0x7FC00000
PON_FUNC(0x00104CD8) s32 SX2Physics::CountObjectsInSphere(Vec3 centre, f32 radius, u32 mask) {
    f32 r = radius * 0.01f;
    hkVector4 in;
    in.m_quad = (hkQuadReal){centre.x, centre.y, centre.z, 0.0f};
    hkVector4 c;
    GameToHavokPoint(&c, &in);
    hkQuadReal rv = (hkQuadReal){r, r, r, 0.0f};
    hkAabb aabb;
    aabb.m_min.m_quad = c.m_quad - rv;
    aabb.m_max.m_quad = c.m_quad + rv;
    hkArrayMember<hkBroadPhaseHit> hits;
    hits.m_data = NULL;
    hits.m_size = 0;
    hits.m_capacityAndFlags = 0x80000000;
    s32 count = 0;
    if (m_world != NULL) {
        ((hkWorldBroadPhaseView*)m_world)->m_broadPhase->querySingleAabb(&aabb, &hits);
        s32 n = hits.m_size;
        if (n > 0) {
            f32 r2 = radius * radius;
            for (s32 i = 0; i < n; i++) {
                u8* handle = hits.m_data[i].m_handle;
                hkCollidable* collidable = handle != NULL ? (hkCollidable*)(handle - 0x10) : NULL;
                SX2RigidBody* body = collidable->m_type == 1 ? (SX2RigidBody*)collidable->m_owner : NULL;
                if (body == NULL || body->m_type == 3 || body->m_type == 4)
                    continue;
                hkQuadReal d = MotionOf(body)->m_position.m_quad - c.m_quad;
                hkQuadReal sq = d * d;
                volatile f32 len2 = sq[2] + (sq[1] + sq[0]);
                if (!(r2 >= len2))
                    continue;
                SX2PhysicsObject* object = (SX2PhysicsObject*)body->GetLoadedObject();
                if (object == NULL || object->m_record == NULL)
                    continue;
                u32 kind = object->m_record->m_kind;
                u32 bit;
                if (kind == 0)
                    bit = mask & 1;
                else if (kind == 1000)
                    bit = mask & 2;
                else if (kind == 3)
                    bit = mask & 4;
                else if (kind == 4)
                    bit = mask & 8;
                else if (kind == 100)
                    bit = mask & 0x10;
                else
                    continue;
                if (bit != 0 || mask == 0)
                    count++;
            }
        }
    }
    return count;
}

// Out-of-line destructors of two Havok header structures used as locals
// (0x00106087 and 0x001065FF; inline in the original but emitted here).
// PON_TEST: conv=thiscall ret=void poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: poke=0x4F000108:{0|4|0x80000004|-1} poke=0x4F000114:{0|3|0x80000004|-1}
PON_FUNC(0x00104F06) hkGeometry::~hkGeometry() {
}
// PON_TEST: conv=thiscall ret=void poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: poke=0x4F00010C:{0|4|0x80000004|-1} poke=0x4F000118:{0|3|0x80000004|-1}
PON_FUNC(0x00104F72) hkShapeArrayLocal::~hkShapeArrayLocal() {
}

// Removes the oldest projectile body (the first actor-list body flagged +0xAC).
// PON_TEST: conv=thiscall ret=void poke=0x4F0001D4:{0|0x40000100} poke=0x40000100:{0|0x40000200}
// PON_TEST: poke=0x40000108:0x40100100 poke=0x40000208:0x40200100 poke=0x401001AC:{0|1} poke=0x402001AC:{1|0}
PON_FUNC(0x00104FDC) void SX2Physics::RemoveOldestProjectile() {
    for (SULinkNode<hkReferencedObject*>* n = m_D4.m_head; n != NULL;) {
        SX2RigidBody* body = (SX2RigidBody*)n->m_data;
        n = n->m_next;
        if (body->m_AC) {
            RemoveRigidBody_00104304(body);
            return;
        }
    }
}

// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4000056C:{0|0x40100100}
PON_FUNC(0x00105000) void SX2Physics::RemoveActorBody_00105000(SX2ActorPhysicsView* actor) {
    if (actor->m_body != NULL)
        RemoveRigidBody_00104304(actor->m_body);
}

// ---- pending objects ---------------------------------------------------------------------------
// The objects queued since the last step go into the world: bodies (m_2C, m_38
// forced), constraints (m_50: an end whose body is not in the world yet waits in
// m_8C / m_98 / m_A4, held by the world meanwhile; the constraint is added when
// one end is a body of the world other than the background, and that body's
// island is activated), actions (m_68: their entities are activated; m_80).
// When a waiting constraint was re-attached, the waiting arrays are compacted.
// PON_FIXTURE pend: poke=0x4F000234:{0|1} poke=0x4F00012C:0x40000100 poke=0x4F000130:{0|2|101}
// PON_FIXTURE pend: poke=0x4F000138:0x40010100 poke=0x4F00013C:{0|1}
// PON_FIXTURE pend: poke=0x4F000150:0x40020100 poke=0x4F000154:{0|1|2|3}
// PON_FIXTURE pend: poke=0x40020100:0x40100100 poke=0x40020104:0x40110100 poke=0x40020108:0x40120100
// PON_FIXTURE pend: poke=0x4010010C:0x40200100 poke=0x40100110:0x40210100 poke=0x40110110:0x40200100
// PON_FIXTURE pend: poke=0x4011010C:0x40220100 poke=0x4012010C:0x40230100 poke=0x40120110:0x40230100
// PON_FIXTURE pend: poke=0x40200144:{0|1|1|0} poke=0x40210144:{0|0|1|1} poke=0x40220144:1 poke=0x40230144:{1|0}
// PON_FIXTURE pend: poke=0x4F000114:{0|0x40210100|0x40200100} stub=0x001A6860:{0x40220100|0}
// PON_FIXTURE pend: poke=0x4F000168:0x40030100 poke=0x4F00016C:{0|1|2}
// PON_FIXTURE pend: poke=0x40030100:0x40300100 poke=0x40030104:0x40310100 poke=0x40300106:{1|2}
// PON_FIXTURE pend: poke=0x40310106:1 poke=0x40300100:0x40320100 poke=0x40310100:0x40320100
// PON_FIXTURE pend: poke=0x40320100:0x0016F10B poke=0x40320118:0x00102E41
// PON_FIXTURE pend: out=0x00102E41:0@0:0x40330100 out=0x00102E41:0@4:{0|2} out=0x00102E41:0@8:{-1|4}
// PON_FIXTURE pend: poke=0x4F000180:0x40040100 poke=0x4F000184:{0|1|2}
// PON_FIXTURE pend: poke=0x40040100:0x40300100 poke=0x40040104:0x40310100
// PON_FIXTURE pend: poke=0x4F0001B0:{0|1|1} poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_FIXTURE pend: poke=0x4F00018C:0x40400100 poke=0x4F000190:{0|3|2} poke=0x4F000194:{0|0x80000004|3}
// PON_FIXTURE pend: poke=0x4F000198:0x40410100 poke=0x4F00019C:{0|3|2} poke=0x4F0001A0:{0|0x80000004|3}
// PON_FIXTURE pend: poke=0x4F0001A4:0x40420100 poke=0x4F0001A8:{0|3|2} poke=0x4F0001AC:{0|0x80000004|3}
// PON_FIXTURE pend: poke=0x40410100:{0|0x40100100} poke=0x40410104:0x40110100 poke=0x40410108:{0x40120100|0}
// PON_FIXTURE pend: stub=0x00182EE0:0x40500100 stub=0x00184D90:0
// The out= write of AddBody's flag is a dword over the original's byte local
// [ebp-0xE]; it overlaps the saved SEH head, so that head starts at 0.
// PON_TEST: conv=thiscall ret=void use=pend seeds=128
// PON_TEST: out=0x00103E37:1@0:{0|1|1} poke=0x7E000000:0
PON_FUNC(0x00105017) void SX2Physics::AddPendingObjects() {
    u8 reattached = 0;
    if (m_loading && m_2C.m_size > 100)
        RimTrace("This level has more than 100 rigid bodies on load, possibly this is expected but more than "
                 "likely physics objects are incorrectly setup, get someone to VDB this level with you\n.");
    for (SX2RigidBody** b = m_2C.m_data; b != m_2C.m_data + m_2C.m_size; b++)
        AddBody(*b, &reattached, 0);
    m_2C.m_size = 0;
    for (SX2RigidBody** b = m_38.m_data; b != m_38.m_data + m_38.m_size; b++)
        AddBody(*b, &reattached, 1);
    m_38.m_size = 0;

    for (hkConstraintPhysicsView** it = m_50.m_data; it != m_50.m_data + m_50.m_size; it++) {
        hkRigidBody* a = (*it)->m_entityA;
        bool hasA = a->m_island != NULL;
        hkRigidBody* b = (*it)->m_entityB;
        bool hasB = b->m_island != NULL;
        if (!hasA) {
            ((hkReferencedObject*)*it)->addReference();
            hkArrayPushBack<hkRigidBody*>(m_8C, a);
            hkArrayPushBack(m_98, *it);
            hkArrayPushBack<u8>(m_A4, 1);
            ReleaseConstraintEnd(*it, a, 1);
        }
        if (!hasB) {
            ((hkReferencedObject*)*it)->addReference();
            hkArrayPushBack<hkRigidBody*>(m_8C, b);
            hkArrayPushBack(m_98, *it);
            hkArrayPushBack<u8>(m_A4, 0);
            if (!hasA)
                continue;
            ReleaseConstraintEnd(*it, b, 0);
        }
        if ((hasA && a != (hkRigidBody*)m_14) || (hasB && b != (hkRigidBody*)m_14)) {
            hkConstraintPhysicsView* c = *it;
            hkWorld_addConstraint_001A78D0(m_world, c);
            hkRigidBody* e;
            if (a == (hkRigidBody*)m_14 || a == hkWorld_getFixedRigidBody_001A6860(m_world))
                e = c->m_entityB;
            else
                e = c->m_entityA;
            hkWorld_activateEntityIsland_001A99E0(m_world, e, hkBool(true));
        }
    }
    m_50.m_size = 0;

    for (hkAction** a = m_68.m_data; a != m_68.m_data + m_68.m_size; a++) {
        hkWorld_addAction_001A8AE0(m_world, *a);
        hkArrayMember<hkEntity*> entities;
        entities.m_data = NULL;
        entities.m_size = 0;
        entities.m_capacityAndFlags = 0x80000000;
        ((hkActionEntities*)*a)->getEntities(entities);
        for (hkEntity** e = entities.m_data; e != entities.m_data + entities.m_size; e++)
            (*e)->activate_001A6210();
        (*a)->removeReference();
    }
    m_68.m_size = 0;
    for (hkAction** a = m_80.m_data; a != m_80.m_data + m_80.m_size; a++) {
        hkWorld_addAction_001A8AE0(m_world, *a);
        (*a)->removeReference();
    }
    m_80.m_size = 0;

    if (m_B0 && reattached) {
        hkArrayMember<hkConstraintPhysicsView*> cons;
        hkArrayCopy(cons, m_98);
        hkArrayMember<hkRigidBody*> bodies;
        hkArrayCopy(bodies, m_8C);
        hkArrayMember<u8> flags;
        hkArrayCopy(flags, m_A4);
        u8* flag = flags.m_data;
        m_98.m_size = 0;
        m_8C.m_size = 0;
        m_A4.m_size = 0;
        hkConstraintPhysicsView** end = cons.m_data + cons.m_size;
        for (hkConstraintPhysicsView** c = cons.m_data; c != end; c++, flag++) {
            if (*c == NULL)
                continue;
            hkArrayPushBack(m_98, *c);
            hkArrayPushBack(m_8C, bodies.m_data[c - cons.m_data]);
            hkArrayPushBack(m_A4, *flag);
        }
        m_B0 = 0;
    }
}

// A constraint broke: its object entry (+0xE4) goes, the object's handle becomes
// -1, the list's reference is released, and the constraint leaves the waiting
// arrays (each waiting entry's reference released). False when the entry is
// not in the list.
// PON_FIXTURE broken: stub=0x0010420A:{0|0x40800100|0x40800100} poke=0x40000100:0x40700100
// PON_FIXTURE broken: poke=0x40700118:0x40710100 poke=0x40700106:{1|2|3} poke=0x40700100:0x40720100
// PON_FIXTURE broken: poke=0x40720100:0x0016F10B poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_FIXTURE broken: poke=0x4F00018C:0x40400100 poke=0x4F000190:{0|3|2} poke=0x4F000194:{0|0x80000004|3}
// PON_FIXTURE broken: poke=0x4F000198:0x40410100 poke=0x4F00019C:{0|3|2} poke=0x4F0001A0:{0|0x80000004|3}
// PON_FIXTURE broken: poke=0x4F0001A4:0x40420100 poke=0x4F0001A8:{0|3|2} poke=0x4F0001AC:{0|0x80000004|3}
// PON_FIXTURE broken: poke=0x40410100:{0x40700100|0x40100100} poke=0x40410104:0x40700100 poke=0x40410108:0x40120100
// PON_FIXTURE broken: stub=0x00182EE0:0x40500100 stub=0x00184D90:0
// PON_TEST: conv=thiscall args=ptr ret=bool use=broken seeds=96
PON_FUNC(0x001055D6) bool SX2Physics::OnConstraintBroken(SX2BodyPair* entry) {
    SULinkNode<SX2BodyPair>* node = m_E4.Find(*entry, NULL);
    if (node == NULL)
        return false;
    hkConstraintPhysicsView* c = (hkConstraintPhysicsView*)entry->m_a;
    *(s32*)c->m_data = -1;
    m_E4.Remove(node);
    ((hkReferencedObject*)c)->removeReference();
    hkArrayMember<hkConstraintPhysicsView*> cons;
    hkArrayCopy(cons, m_98);
    hkArrayMember<hkRigidBody*> bodies;
    hkArrayCopy(bodies, m_8C);
    hkArrayMember<u8> flags;
    hkArrayCopy(flags, m_A4);
    m_98.m_size = 0;
    m_8C.m_size = 0;
    m_A4.m_size = 0;
    for (s32 i = 0; i < cons.m_size; i++) {
        if (cons.m_data[i] == c) {
            ((hkReferencedObject*)cons.m_data[i])->removeReference();
        } else {
            hkArrayPushBack(m_98, cons.m_data[i]);
            hkArrayPushBack(m_8C, bodies.m_data[i]);
            hkArrayPushBack(m_A4, flags.m_data[i]);
        }
    }
    return true;
}

// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000104:0x40100100 poke=0x401001B0:{0|1|0|0}
// PON_TEST: poke=0x40000118:{0x40200100|0x40200100|0|0x40200100} poke=0x40200100:{0x40300100|0x40300100|0x40300100|0}
PON_FUNC(0x001058A3) void SX2ConstraintListener::constraintBrokenCallback(void* event) {
    SX2Physics* physics = m_physics;
    if (physics->m_B0)
        return;
    hkConstraintPhysicsView* c = (hkConstraintPhysicsView*)event;
    if (c->m_data != NULL && c->m_data->m_data != NULL)
        physics->OnConstraintBroken((SX2BodyPair*)c->m_data->m_data);
}

// PON_TEST: conv=thiscall ret=ptr out=0x001044FB:ecx@0x10:0x40300100
// PON_TEST: poke=0x4F000110:{0|0x40000100|0|0} poke=0x4F000114:{0|0|0x40100100|0} poke=0x4F000118:{0|1|1|1}
// PON_TEST: poke=0x40000104:0x40000200 poke=0x40100110:{0|0x40200100} poke=0x40100114:0 poke=0x40100118:0
PON_FUNC(0x001058C9) SX2ShapeTreeNode* SX2ShapeTree::GetFreeNode() {
    SX2ShapeTree* tree = this;
    for (;;) {
        if (tree->m_free != NULL) {
            SX2ShapeTreeNode* node = tree->m_free;
            tree->m_free = (SX2ShapeTreeNode*)node->m_link.right;
            node->m_link.parent = NULL;
            node->m_link.right = NULL;
            node->m_link.left = NULL;
            return node;
        }
        if (tree->m_next != NULL) {
            tree = tree->m_next;
        } else {
            if (tree->m_canGrow == 0)
                return NULL;
            tree->Grow(tree->m_growBy);
            tree->m_canGrow = 1;
        }
    }
}

// One frame: the step time, then pending objects, the world step, the active bodies.
// PON_TEST: conv=thiscall args=float ret=void poke=0x4F000110:{0|0x40000100}
PON_FUNC(0x0010592B) void SX2Physics::Step(f32 deltaTime) {
    m_08 = deltaTime;
    m_0C = 1.0f / deltaTime;
    if (m_world != NULL) {
        AddPendingObjects();
        hkWorld_stepDeltaTime_001AB700(m_world, m_08);
        UpdateActiveBodies();
    }
}

// ---- shapes ----------------------------------------------------------------------------------------
// Shapes are shared through the tree at +0xB4, keyed by a hash of their
// parameters in millimetres (each kind adds its own constant to one word).
// PON_FIXTURE shape: stub=0x000A9043:{0|0x40700100|0} poke=0x40700114:0x40710100
// PON_FIXTURE shape: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E100000
// PON_FIXTURE shape: stub=0x001058C9:0x40720100
// PON_FIXTURE objdef: poke=0x4000016C:0x40100100 poke=0x40100170:{0x3F800000|0xC1200000|0x42C80000}
// PON_FIXTURE objdef: poke=0x40100174:{0x40000000|0x3F000000|0} poke=0x40100178:{0x40400000|0x41200000|0x3DCCCCCD}
// PON_FIXTURE objdef: poke=0x4010017C:{0x40800000|0x41200000|0x42C80001} poke=0x40100180:{0x40A00000|0x3F000001|0x40000000}
// PON_FIXTURE objdef: poke=0x40100184:{0x40C00000|0x41A00000|0x3DCCCCCD}
// PON_FIXTURE objdef: out=0x000FCABB:0@0:{0x3F800000|0xBF800000|0x3C23D70A} out=0x000FCABB:0@4:{0x3F000000|0x40000000|0}
// PON_FIXTURE objdef: out=0x000FCABB:0@8:{0x3E800000|0x3E800001|0x7FC00000|0x40400000|0xC0A00000}

// A sphere from an object's box: radius half the smallest extent.
// PON_TEST: conv=thiscall args=ptr ret=ptr use=shape,objdef seeds=96
PON_FUNC(0x0010596F) hkShape* SX2Physics::GetObjectSphereShape(SX2PhysicsObjectDef* object) {
    SX2ObjectDef* def = object->m_def;
    hkVector4 in;
    hkVector4 lo;
    in.m_quad = (hkQuadReal){def->m_min.x, def->m_min.y, def->m_min.z, 0.0f};
    GameToHavokPoint(&lo, &in);
    hkVector4 hi;
    in.m_quad = (hkQuadReal){def->m_max.x, def->m_max.y, def->m_max.z, 0.0f};
    GameToHavokPoint(&hi, &in);
    f32 a = (f32)fabs((double)((x87)hi.m_quad[0] - (x87)lo.m_quad[0]));
    f32 b = (f32)fabs((double)((x87)hi.m_quad[1] - (x87)lo.m_quad[1]));
    f32 c = (f32)fabs((double)((x87)hi.m_quad[2] - (x87)lo.m_quad[2]));
    f32 m = b > a ? a : b;
    f32 size;
    if (c > m)
        size = b > a ? a : b;
    else
        size = c;
    s32 key = (s32)(size * 1000.0f + 1179.0f);
    u32 hash = Hash_Bytes((const u8*)&key, 4);
    SX2ShapeTreeNode* found = m_shapes.Find(hash);
    if (found != NULL)
        return (hkShape*)found->m_shape;
    hkShape* shape = new hkSphereShape(size * 0.5f);
    SX2ShapeTreeNode* node = m_shapes.GetFreeNode();
    m_shapes.m_count++;
    node->m_shape = shape;
    m_shapes.Insert(node, hash);
    return shape;
}

// A sphere of a diameter in game units.
// PON_TEST: conv=thiscall args=float ret=ptr use=shape
PON_FUNC(0x00105B50) hkShape* SX2Physics::GetSphereShape(f32 diameter) {
    diameter = diameter * 0.01f;
    s32 key = (s32)(diameter * 1000.0f + 1179.0f);
    u32 hash = Hash_Bytes((const u8*)&key, 4);
    SX2ShapeTreeNode* found = m_shapes.Find(hash);
    if (found != NULL)
        return (hkShape*)found->m_shape;
    hkShape* shape = new hkSphereShape(diameter * 0.5f);
    SX2ShapeTreeNode* node = m_shapes.GetFreeNode();
    m_shapes.m_count++;
    node->m_shape = shape;
    m_shapes.Insert(node, hash);
    return shape;
}

// A box (flag set; half extents scaled to leave a 0.05 convex radius, x and y
// swapped: original quirk) or a capsule along x (length x, radius half the
// larger of y and z) from three extents.
// PON_TEST: conv=thiscall args=ptr,{0|1} ret=ptr use=shape seeds=96
// PON_TEST: poke=0x40000100:{0x3F800000|0x40000000|0x3E99999A} poke=0x40000104:{0x3F000000|0x40400000|0}
// PON_TEST: poke=0x40000108:{0x40000000|0x3F000000|0x7FC00000} poke=0x4000010C:{0|0x3F800000}
PON_FUNC(0x00105C18) hkShape* SX2Physics::GetBoxOrCapsuleShape(const hkVector4* extents, u8 box) {
    f32 x = extents->m_quad[0];
    f32 y = extents->m_quad[1];
    f32 z = extents->m_quad[2];
    s32 key[3];
    key[0] = (s32)(x * 1000.0f);
    key[1] = (s32)(y * 1000.0f);
    key[2] = (s32)(z * 1000.0f);
    if (box)
        key[0] += 0x243;
    else
        key[1] += 0x3D3;
    u32 hash = Hash_Bytes((const u8*)key, 12);
    SX2ShapeTreeNode* found = m_shapes.Find(hash);
    hkShape* shape;
    if (found != NULL)
        return (hkShape*)found->m_shape;
    if (box) {
        hkQuadReal v = extents->m_quad;
        hkQuadReal sq = v * v;
        volatile f32 len = __builtin_ia32_sqrtss((hkQuadReal){sq[2] + (sq[1] + sq[0]), 0.0f, 0.0f, 0.0f})[0];
        f32 f = (1.0f - 0.05f / len) * 0.5f;
        hkVector4 halfExtents;
        halfExtents.m_quad = (hkQuadReal){f, f, f, f} * (hkQuadReal){extents->m_quad[1], extents->m_quad[0],
                                                                    extents->m_quad[2], 0.0f};
        shape = new hkBoxShape(halfExtents, 0.05f);
    } else {
        f32 r = z > y ? z : y;
        r = r * 0.5f;
        hkVector4 a;
        a.m_quad = (hkQuadReal){x - r, 0.0f, 0.0f, 0.0f};
        hkVector4 b;
        b.m_quad = (hkQuadReal){r - x, 0.0f, 0.0f, 0.0f};
        shape = new hkCapsuleShape(a, b, r);
    }
    SX2ShapeTreeNode* node = m_shapes.GetFreeNode();
    m_shapes.m_count++;
    node->m_shape = shape;
    m_shapes.Insert(node, hash);
    return shape;
}

// A box from an object's box: half the extents, at least 0.07, less a 0.04
// convex radius.
// PON_TEST: conv=thiscall args=ptr ret=ptr use=shape,objdef seeds=96
PON_FUNC(0x00105E77) hkShape* SX2Physics::GetObjectBoxShape(SX2PhysicsObjectDef* object) {
    SX2ObjectDef* def = object->m_def;
    hkVector4 in;
    hkVector4 lo;
    in.m_quad = (hkQuadReal){def->m_min.x, def->m_min.y, def->m_min.z, 0.0f};
    GameToHavokPoint(&lo, &in);
    hkVector4 hi;
    in.m_quad = (hkQuadReal){def->m_max.x, def->m_max.y, def->m_max.z, 0.0f};
    GameToHavokPoint(&hi, &in);
    hkQuadReal ext = AbsQuad(hi.m_quad - lo.m_quad);
    s32 key[3];
    key[0] = (s32)(ext[0] * 1000.0f) + 0x243;
    key[1] = (s32)(ext[1] * 1000.0f);
    key[2] = (s32)(ext[2] * 1000.0f);
    u32 hash = Hash_Bytes((const u8*)key, 12);
    hkQuadReal minHalf = (hkQuadReal){0.07f, 0.07f, 0.07f, 0.0f};
    hkVector4 half;
    half.m_quad = __builtin_ia32_maxps((hkQuadReal){0.5f, 0.5f, 0.5f, 0.5f} * ext, minHalf);
    SX2ShapeTreeNode* found = m_shapes.Find(hash);
    if (found != NULL)
        return (hkShape*)found->m_shape;
    half.m_quad = half.m_quad - (hkQuadReal){0.04f, 0.04f, 0.04f, 0.0f};
    hkShape* shape = new hkBoxShape(half, 0.04f);
    SX2ShapeTreeNode* node = m_shapes.GetFreeNode();
    m_shapes.m_count++;
    node->m_shape = shape;
    m_shapes.Insert(node, hash);
    return shape;
}

// A cylinder (along y) from an object's box as the convex hull of 20 points:
// radius half the smaller of the x / z extents, height the y extent. The first
// sine of each step takes the unrounded angle, the others the float one.
// PON_TEST: conv=thiscall args=ptr ret=ptr use=shape,objdef seeds=64
// PON_TEST: stub=0x001FA0A4:f{0|0.5|-0.25} stub=0x001F9FF4:f{1|0.75|-0.5} deref=0x0019BD90:0:240
// PON_TEST: out=0x001B7290:2@0:0x40600100 out=0x001B7290:2@8:{0x80000000|4}
PON_FUNC(0x00106087) hkShape* SX2Physics::GetObjectCylinderShape(SX2PhysicsObjectDef* object) {
    SX2ObjectDef* def = object->m_def;
    hkVector4 in;
    hkVector4 lo;
    in.m_quad = (hkQuadReal){def->m_min.x, def->m_min.y, def->m_min.z, 0.0f};
    GameToHavokPoint(&lo, &in);
    hkVector4 hi;
    in.m_quad = (hkQuadReal){def->m_max.x, def->m_max.y, def->m_max.z, 0.0f};
    GameToHavokPoint(&hi, &in);
    f32 a = (f32)fabs((double)((x87)hi.m_quad[0] - (x87)lo.m_quad[0]));
    f32 b = (f32)fabs((double)((x87)hi.m_quad[1] - (x87)lo.m_quad[1]));
    f32 c = (f32)fabs((double)((x87)hi.m_quad[2] - (x87)lo.m_quad[2]));
    f32 r = (c > a ? a : c) * 0.5f;
    f32 h = b * 0.5f;
    s32 key[2];
    key[0] = (s32)(a * 1000.0f) + 0x437;
    key[1] = (s32)(b * 1000.0f);
    u32 hash = Hash_Bytes((const u8*)key, 8);
    SX2ShapeTree* tree = &m_shapes;
    SX2ShapeTreeNode* found = tree->Find(hash);
    if (found != NULL)
        return (hkShape*)found->m_shape;
    f32 nh = 0.0f - h;
    f32 points[10][6];
    for (s32 i = 0; i < 10; i++) {
        x87 t = (x87)i * (x87)0x1.41B328p-1f;
        f32 tf = (f32)t;
        points[i][1] = nh;
        points[i][0] = (f32)((x87)sin((double)t) * r);
        points[i][4] = h;
        points[i][2] = (f32)((x87)cos((double)tf) * r);
        points[i][3] = (f32)((x87)sin((double)tf) * r);
        points[i][5] = (f32)((x87)cos((double)tf) * r);
    }
    hkGeometry geometry;
    geometry.m_vertices.m_data = NULL;
    geometry.m_vertices.m_size = 0;
    geometry.m_vertices.m_capacityAndFlags = 0x80000000;
    geometry.m_triangles.m_data = NULL;
    geometry.m_triangles.m_size = 0;
    geometry.m_triangles.m_capacityAndFlags = 0x80000000;
    hkArrayMember<hkVector4> planes;
    planes.m_data = NULL;
    planes.m_size = 0;
    planes.m_capacityAndFlags = 0x80000000;
    hkStridedVertices verts;
    verts.m_vertices = &points[0][0];
    verts.m_numVertices = 20;
    verts.m_striding = 12;
    hkGeometryUtility_createConvexGeometry_001B7290(&verts, &geometry, &planes);
    hkConvexVerticesShape* shape = new hkConvexVerticesShape(verts, planes);
    shape->m_radius = 0.02f;
    SX2ShapeTreeNode* node = tree->GetFreeNode();
    tree->m_count++;
    node->m_shape = shape;
    tree->Insert(node, hash);
    return shape;
}

// A capsule (along y) from an object's box: radius half the smaller of the x /
// z extents, half-length half the y extent less the radius (0.05 with a message
// when that is not positive).
// PON_TEST: conv=thiscall args=ptr ret=ptr use=shape,objdef seeds=96
PON_FUNC(0x001063D6) hkShape* SX2Physics::GetObjectCapsuleShape(SX2PhysicsObjectDef* object) {
    SX2ObjectDef* def = object->m_def;
    hkVector4 in;
    hkVector4 lo;
    in.m_quad = (hkQuadReal){def->m_min.x, def->m_min.y, def->m_min.z, 0.0f};
    GameToHavokPoint(&lo, &in);
    hkVector4 hi;
    in.m_quad = (hkQuadReal){def->m_max.x, def->m_max.y, def->m_max.z, 0.0f};
    GameToHavokPoint(&hi, &in);
    hkQuadReal ext = AbsQuad(hi.m_quad - lo.m_quad);
    f32 m = ext[2] > ext[0] ? ext[0] : ext[2];
    f32 r = m * 0.5f;
    f32 h = ext[1] * 0.5f - r;
    if (h <= 0.0f) {
        RimTrace("Height of capsule ends up invalid (<=0.0f) for %s, setting to 0.05f.\n", object->m_def->m_name);
        h = 0.05f;
    }
    s32 key[2];
    key[0] = (s32)(r * 100.0f) + 0x3D3;
    key[1] = (s32)(h * 1000.0f);
    u32 hash = Hash_Bytes((const u8*)key, 8);
    SX2ShapeTreeNode* found = m_shapes.Find(hash);
    if (found != NULL)
        return (hkShape*)found->m_shape;
    hkVector4 top;
    top.m_quad = (hkQuadReal){0.0f, h, 0.0f, 0.0f};
    hkVector4 bottom;
    bottom.m_quad = (hkQuadReal){0.0f, 0.0f - h, 0.0f, 0.0f};
    hkShape* shape = new hkCapsuleShape(top, bottom, r);
    SX2ShapeTreeNode* node = m_shapes.GetFreeNode();
    m_shapes.m_count++;
    node->m_shape = shape;
    m_shapes.Insert(node, hash);
    return shape;
}

// A group of objects (kind 4 members of the group list) as one list shape of
// transform shapes, relative to the object; a single member's transform shape
// is used directly. Each member's matrix becomes its packed placement times the
// object's matrix first; the members' boxes are copied into the object's
// definition on the way (original quirk: the object's box ends up the last
// member's).
// PON_FIXTURE group: poke=0x40000180:0x40010100 poke=0x40010128:{0|0x40100000|0x40100000} poke=0x40100058:0x1234
// PON_FIXTURE group: poke=0x40100080:0x40110100 poke=0x40110104:{4|4|3} poke=0x4011012C:{0|0x40200000}
// PON_FIXTURE group: poke=0x40200080:{0x40210100|0} poke=0x40210104:4 poke=0x4021012C:0
// PON_FIXTURE group: poke=0x40100064:0x40120100 poke=0x40200064:0x40220100 poke=0x4010006C:0x40130100
// PON_FIXTURE group: poke=0x4020006C:0x40230100 poke=0x4000016C:0x40030100
// PON_FIXTURE group: execute=0x0010330F stub=0x000A9043:{0|0|0x40700100} poke=0x40700114:0x40710100
// PON_FIXTURE group: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:{0x4E100000|0|0x4E200000}
// PON_FIXTURE group: out=0x0019CB40:ecx@4:0x40400100 out=0x0019CB40:ecx@8:0 out=0x0019CB40:ecx@0xC:{0|8}
// PON_FIXTURE group: poke=0x40400100:0x40410100 poke=0x40400104:0x40420100 poke=0x40410106:{1|2} poke=0x40420106:1
// PON_FIXTURE group: poke=0x40410100:0x40430100 poke=0x40420100:0x40430100 poke=0x40430100:0x0016F10B
// PON_FIXTURE group: stub=0x001058C9:0x40720100 stub=0x00184D90:0 stub=0x00184D20:0
// PON_FIXTURE group: poke=0x4E100006:{1|2} poke=0x4E100000:0x40430100 poke=0x4E200006:1 poke=0x4E200000:0x40430100
// PON_TEST: conv=thiscall args=ptr ret=ptr use=group seeds=96 deref=0x0010A81F:1@0x30:12 deref=0x001116DA:0:12
PON_FUNC(0x001065FF) hkShape* SX2Physics::GetGroupShape(SX2PhysicsObject* object) {
    SX2PhysicsRecord* rec = object->m_record;
    SX2ShapeTree* tree = &m_shapes;
    SX2ShapeTreeNode* found = tree->Find(rec->m_group->m_58);
    if (found != NULL)
        return (hkShape*)found->m_shape;
    s32 n = 0;
    for (SX2PhysicsObject* o = rec->m_group; o != NULL;) {
        SX2PhysicsRecord* r = o->m_record;
        if (r == NULL)
            break;
        if (SX2PhysicsRecord_GetKind(r) == 4) {
            Mat4 placement;
            placement.SetPacked((const Mat4Packed*)(o->m_64 + 4));
            ((Mat4*)o)->SetProduct(&placement, (const Mat4*)object);
            n++;
        }
        o = r->m_next;
    }
    hkShapeArrayLocal shapes;
    s32 cap = shapes.m_shapes.m_capacityAndFlags & 0x7FFFFFFF;
    if (cap < n) {
        cap = cap + cap;
        hkArray_reserve_00184D20(&shapes.m_shapes, n >= cap ? n : cap, 4);
    }
    SX2ObjectDef* def = object->m_def;
    Vec3 centre;
    centre.x = (def->m_min.x + def->m_max.x) * 0.5f;
    centre.y = (def->m_min.y + def->m_max.y) * 0.5f;
    centre.z = (def->m_min.z + def->m_max.z) * 0.5f;
    Mat4 om(*(const Mat4*)object);
    Vec3 rotated;
    Mat4_RotateVector(&centre, &rotated, &om);
    om.m[12] = om.m[12] + rotated.x;
    om.m[13] = om.m[13] + rotated.y;
    om.m[14] = om.m[14] + rotated.z;
    Mat4 inv = GameToHavokMatrix_0010A81F(&om);
    inv.Invert();
    hkTransformShapeCinfo cinfo;
    for (SX2PhysicsObject* o = object->m_record->m_group; o != NULL;) {
        SX2PhysicsRecord* r = o->m_record;
        if (r == NULL)
            break;
        if (SX2PhysicsRecord_GetKind(r) == 4) {
            def->m_min = o->m_def->m_min;
            def->m_max = o->m_def->m_max;
            centre.x = (def->m_min.x + def->m_max.x) * 0.5f;
            centre.y = (def->m_min.y + def->m_max.y) * 0.5f;
            centre.z = (def->m_min.z + def->m_max.z) * 0.5f;
            Mat4 m(*(const Mat4*)o);
            Mat4_RotateVector(&centre, &rotated, &m);
            m.m[12] = m.m[12] + rotated.x;
            m.m[13] = m.m[13] + rotated.y;
            m.m[14] = m.m[14] + rotated.z;
            Mat4 hm = GameToHavokMatrix_0010A81F(&m);
            Mat4 rel;
            rel.SetProduct(&hm, &inv);
            hkTransform_set4x4ColumnMajor_001B6780(&cinfo.m_transform, &rel);
            cinfo.m_shape = GetObjectShape(o);
            hkTransformShape* ts = new hkTransformShape(&cinfo);
            hkArrayPushBack<hkShape*>(shapes.m_shapes, ts);
        }
        o = r->m_next;
    }
    hkShape* shape;
    if (shapes.m_shapes.m_size > 1) {
        shape = new hkListShape(&shapes);
        for (s32 i = 0; i < shapes.m_shapes.m_size; i++)
            shapes.m_shapes.m_data[i]->removeReference();
    } else {
        shape = shapes.m_shapes.m_data[0];
    }
    SX2ShapeTreeNode* node = tree->GetFreeNode();
    tree->m_count++;
    node->m_shape = shape;
    tree->Insert(node, object->m_record->m_group->m_58);
    return shape;
}

// The shape of an object by its record's shape type.
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x40000180:0x40100100
// PON_TEST: poke=0x40100124:{0|0x3F800000|0x40000000|0x40400000|0x40800000|0x40A00000|0x40C00000|0xBF800000|0x40A66666}
PON_FUNC(0x00108E8A) hkShape* SX2Physics::GetObjectShape(SX2PhysicsObject* object) {
    switch ((s32)object->m_record->m_shapeType) {
    case 0:
        return GetObjectBoxShape(object);
    case 1:
        return GetObjectSphereShape(object);
    case 2:
        return GetObjectCylinderShape(object);
    case 3:
        return GetObjectCapsuleShape(object);
    case 5:
        return GetGroupShape(object);
    }
    return NULL;
}

// Creates (caches) an object's shape at load time; the failure message is
// formatted into a local buffer and never printed.
// PON_TEST: conv=thiscall args=ptr ret=void stub=0x00108E8A:{0|0x40100100} poke=0x4000016C:0x40200100
PON_FUNC(0x00108ED7) void SX2Physics::PreRegisterObjectShape(SX2PhysicsObject* object) {
    if (GetObjectShape(object) == NULL) {
        char message[200];
        sprintf(message, "Collision could not be pre-registered for object: %s\n", object->m_def->m_name);
    }
}

// ---- level bodies ------------------------------------------------------------------------------
// An anti-gravity region: the box centre +- |extents| (Havok space), layer 11.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: poke=0x0030BF64:{0|3} out=0x000FCABB:0@0:{0x3F800000|0xBF800000} out=0x000FCABB:0@4:{0x40000000|0xC0000000}
// PON_TEST: out=0x000FCABB:0@8:{0x3E800000|0xBE800000} deref=0x000FA698:0:0x40
PON_FUNC(0x00108BAE) void SX2Physics::AddAntiGravityRegion(const Vec3* centre, const Vec3* extents) {
    hkAabbPhantomCinfo info;
    hkVector4 in;
    in.m_quad = (hkQuadReal){centre->x, centre->y, centre->z, 0.0f};
    hkVector4 c;
    GameToHavokPoint(&c, &in);
    in.m_quad = (hkQuadReal){extents->x, extents->y, extents->z, 0.0f};
    hkVector4 tmp;
    hkQuadReal e = AbsQuad(GameToHavokPoint(&tmp, &in)->m_quad);
    info.m_aabbMin.m_quad = c.m_quad - e;
    info.m_aabbMax.m_quad = c.m_quad + e;
    info.m_00 = 11;
    SX2AntiGravityRegion* region = new SX2AntiGravityRegion(&info);
    g_antiGravityRegions[g_numAntiGravityRegions] = region;
    m_world->addPhantom_001A8BE0(region);
    g_numAntiGravityRegions++;
}

// The level's collision mesh and, when it has triangles, the background body
// (SX2WorldBackground, motion type 7) on a welded copy of its tree.
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: stub=0x00182EE0:{0x4E100000|0x4E200000|0x4E300000} poke=0x4E10000C:{0|5} poke=0x4E200006:{1|2}
// PON_TEST: poke=0x4E200000:0x40430100 poke=0x40430100:0x0016F10B stub=0x000F584B:0x40700100
// PON_TEST: deref=0x0010CF6E:0@4:4 deref=0x0010CF6E:0@0x20:16 deref=0x0010CF6E:0@0xAC:9 deref=0x00103CA5:0@4:4
PON_FUNC(0x00108D06) void SX2Physics::CreateLevelMesh(SX2CollisionMeshSource* source) {
    m_levelMesh = new SX2CollisionMesh(source);
    hkRigidBodyCinfo info;
    info.m_shape = (hkShape*)SX2CollisionMesh_GetBvTree_000F584B(m_levelMesh);
    info.m_position.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    info.m_motionType = 7;
    info.m_AC = 1.0f;
    info.m_B0 = 1.0f;
    hkConvexWelderShapeCinfo wc;
    wc.m_child = (hkShape*)SX2CollisionMesh_GetBvTree_000F584B(m_levelMesh);
    hkConvexWelderShape* welder = new hkConvexWelderShape(wc);
    info.m_shape = welder;
    if (m_levelMesh->m_numTriangles != 0) {
        SX2WorldBackground* body = new SX2WorldBackground(&info, m_levelMesh);
        m_14 = body;
        hkWorld_addEntity_001A9A10(m_world, body);
    } else {
        m_14 = NULL;
    }
    welder->removeReference();
}

// ---- projectile bodies -------------------------------------------------------------------------
// The common test set-up: the actor (arg 0x40000100), its stats / weapon /
// model, the allocator, a body whose motion has a fake vftable.
// PON_FIXTURE proj: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E100000
// PON_FIXTURE proj: poke=0x4E10003C:0x4E200000 poke=0x4E200000:0x4E300000 poke=0x4E300050:0x0016F10B
// PON_FIXTURE proj: poke=0x4E300054:0x0016F10B stub=0x000FA134:0x4E100000 stub=0x00047C7D:f{0.5|0.75|1}
// PON_FIXTURE proj: out=0x000FCABB:0@0:{0x3F800000|0xBF800000} out=0x000FCABB:0@4:{0x40000000|0xC0400000}
// PON_FIXTURE proj: out=0x000FCABB:0@8:{0x3E800000|0xBE800000} out=0x000FCABB:0@0xC:0
// PON_FIXTURE proj: out=0x0010A81F:0@0x30:{0x3F800000|0x40000000} out=0x0010A81F:0@0x34:0x40400000
// PON_FIXTURE proj: out=0x0010A81F:0@0x38:{0x40800000|0xC0800000} stub=0x00184D90:0 stub=0x001041DE:0x40800100
// PON_FIXTURE proj: deref=0x000FA134:0@0:0xC0 deref=0x001BDA80:0:16 deref=0x00111D73:0:12 deref=0x0010A81F:1@0x30:12
// PON_FIXTURE proj: deref=0x0016F10B:0:16

// A body for a projectile (a weapon dropped or thrown; name hypothesis): a box
// from the weapon model's size or the stats radius (50 when unset; logged),
// mass 10, motion type 4, raised by its half height (the offset is added to the
// matrix unrotated: original quirk), random spin.
// PON_TEST: conv=thiscall args=ptr ret=void use=proj seeds=96
// PON_TEST: poke=0x4000056C:{0|0|0|0x40900100} poke=0x4000047C:{0|0x40100100|0x40100100}
// PON_TEST: poke=0x40100228:{0|0x40110100} poke=0x401101B0:0x41200000 poke=0x401101B4:0x40A00000
// PON_TEST: poke=0x401101B8:0x40000000 poke=0x40000184:0x40120100 poke=0x40120154:{0|0x41000000}
PON_FUNC(0x00106A5B) void SX2Physics::AddProjectileBody(SX2ProjectileActor* actor) {
    if (actor->m_body != NULL)
        return;
    hkVector4 velocity;
    velocity.m_quad[1] = (f32)(g_sxRandom_002D6CD0.FloatRange(0.5f, 1.0f) + 1.0f);
    velocity.m_quad[0] = 0.0f;
    velocity.m_quad[2] = 0.0f;
    velocity.m_quad[3] = 0.0f;
    SX2ProjectileWeapon* weapon = actor->m_43C;
    f32 sx, sy, sz;
    if (weapon != NULL && weapon->m_model != NULL) {
        velocity.m_quad[0] = 0.0f;
        velocity.m_quad[1] = (f32)(g_sxRandom_002D6CD0.FloatRange(0.5f, 1.0f) + 1.0f);
        velocity.m_quad[2] = 0.0f;
        SX2ProjectileModel* model = weapon->m_model;
        sy = model->m_size[1];
        sx = model->m_size[0];
        sz = model->m_size[2];
    } else {
        velocity.m_quad[0] = (f32)(g_sxRandom_002D6CD0.FloatRange(0.5f, 1.0f) + 1.0f);
        velocity.m_quad[1] = (f32)(g_sxRandom_002D6CD0.FloatRange(0.5f, 1.0f) + 1.0f);
        velocity.m_quad[2] = (f32)(g_sxRandom_002D6CD0.FloatRange(0.5f, 1.0f) + 1.0f);
        if (actor->m_stats->m_radius == 0.0f)
            actor->m_stats->m_radius = 50.0f;
        SX2ProjectileStats* stats = actor->m_stats;
        f32 r = stats->m_radius;
        sx = r;
        sy = r;
        sz = r;
        RimTrace("adding physics to %s with %f radius\n", stats->m_name, (double)stats->m_radius);
    }
    hkVector4 in;
    in.m_quad = (hkQuadReal){sx, sy, sz, 0.0f};
    hkVector4 tmp;
    hkVector4 ext;
    ext.m_quad = AbsQuad(GameToHavokPoint(&tmp, &in)->m_quad);
    Vec3 offset;
    offset.y = ext.m_quad[1];
    in.m_quad = (hkQuadReal){ext.m_quad[1], ext.m_quad[0], ext.m_quad[2], 0.0f};
    offset.x = 0.0f;
    offset.z = 0.0f;
    hkShape* shape = GetBoxOrCapsuleShape(&in, 1);
    hkMassProperties mass;
    mass.m_volume = 0.0f;
    mass.m_mass = 0.0f;
    mass.m_centerOfMass.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    mass.m_inertia[0].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    mass.m_inertia[1].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    mass.m_inertia[2].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    ext.m_quad = (hkQuadReal){0.5f, 0.5f, 0.5f, 0.5f} * ext.m_quad;
    hkInertiaTensorComputer_computeBoxVolumeMassProperties_001BDA80(&ext, 10.0f, &mass);
    hkRigidBodyCinfo info;
    info.m_inertia[0] = mass.m_inertia[0];
    info.m_inertia[1] = mass.m_inertia[1];
    info.m_inertia[2] = mass.m_inertia[2];
    info.m_shape = shape;
    info.m_mass = 10.0f;
    info.m_motionType = 4;
    info.m_AC = 1.0f;
    info.m_B0 = 1.0f;
    Mat4 m(actor->m_matrix);
    if (weapon != NULL && weapon->m_model != NULL)
        m.m[13] = m.m[13] + sy;
    Vec3 rotated;
    m.RotateVector(&offset, &rotated);
    m.m[12] = m.m[12] + offset.x;
    m.m[13] = offset.y + m.m[13];
    m.m[14] = m.m[14] + offset.z;
    Mat4 hm = GameToHavokMatrix_0010A81F(&m);
    hkVector4 pos;
    pos.m_quad = (hkQuadReal){hm.m[12], hm.m[13], hm.m[14], 0.0f};
    info.m_position = pos;
    SX2ActorBody* body = new SX2ActorBody(&info);
    actor->m_body = body;
    hkTransform t;
    hkTransform_set4x4ColumnMajor_001B6780(&t, &hm);
    ((hkRigidBodyPhysicsView*)body)->SetTransform(t);
    hkArrayPushBack<SX2RigidBody*>(m_2C, body);
    body->m_actor = (SX2ActorPhysicsView*)actor;
    body->m_offset = offset;
    hkEntity_addCollisionListener_001A6440(body, m_contacts);
    hkEntity_addActivationListener_001A6400(body, m_activationListener);
    body->setLinearVelocity(velocity);
    hkVector4 spin;
    f32 c = (f32)g_sxRandom_002D6CD0.FloatRange(0.2f, 1.0f);
    f32 b = (f32)g_sxRandom_002D6CD0.FloatRange(0.2f, 1.0f);
    f32 a = (f32)g_sxRandom_002D6CD0.FloatRange(0.2f, 1.0f);
    spin.m_quad = (hkQuadReal){a, b, c, 0.0f};
    body->setAngularVelocity(spin);
    body->m_C4 = (u32)m_D4.AddTailValue(body, "actorBodies");
}

// A body for a spent shell (name hypothesis): a capsule of 10 x 40 x 20 game
// units, mass 10, motion type 5, flagged as a projectile (+0xAC, counted in
// +0x28; the oldest goes beyond 128), optionally thrown with a random velocity
// and spin in the actor's frame.
// PON_TEST: conv=thiscall args=ptr,{0|1} ret=void use=proj seeds=96 poke=0x4F000128:{0|0x7F|0x80|0x90}
PON_FUNC(0x00107034) void SX2Physics::AddShellBody(SX2ProjectileActor* actor, u8 throwIt) {
    if (m_28 >= 0x80)
        RemoveOldestProjectile();
    hkVector4 in;
    in.m_quad = (hkQuadReal){10.0f, 40.0f, 20.0f, 0.0f};
    hkVector4 tmp;
    hkQuadReal ext = AbsQuad(GameToHavokPoint(&tmp, &in)->m_quad);
    Vec3 offset;
    offset.y = ext[1];
    f32 hy = ext[1] * 0.5f;
    f32 hx = ext[0] * 0.5f;
    f32 hz = ext[2] * 0.5f;
    offset.x = 0.0f;
    offset.z = 0.0f;
    in.m_quad = (hkQuadReal){hx, hy, hz, 0.0f};
    hkShape* shape = GetBoxOrCapsuleShape(&in, 0);
    hkMassProperties mass;
    mass.m_centerOfMass.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    mass.m_inertia[0].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    mass.m_inertia[1].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    mass.m_inertia[2].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    mass.m_volume = 0.0f;
    mass.m_mass = 0.0f;
    f32 r;
    if (hx > (hy > hz ? hy : hz))
        r = hx;
    else
        r = hy > hz ? hy : hz;
    r = r * 0.25f;
    f32 mz = hz > r ? hz : r;
    f32 my = hy > r ? hy : r;
    f32 mx = hx > r ? hx : r;
    hkVector4 half;
    half.m_quad = (hkQuadReal){mx, my, mz, 0.0f};
    hkInertiaTensorComputer_computeBoxVolumeMassProperties_001BDA80(&half, 10.0f, &mass);
    hkRigidBodyCinfo info;
    info.m_inertia[0] = mass.m_inertia[0];
    info.m_inertia[1] = mass.m_inertia[1];
    info.m_inertia[2] = mass.m_inertia[2];
    info.m_mass = 10.0f;
    info.m_shape = shape;
    info.m_motionType = 5;
    info.m_AC = 1.0f;
    info.m_B0 = 1.0f;
    Mat4 m(actor->m_matrix);
    Vec3 rotated;
    m.RotateVector(&offset, &rotated);
    m.m[12] = m.m[12] + offset.x;
    m.m[13] = m.m[13] + offset.y;
    m.m[14] = m.m[14] + offset.z;
    Mat4 hm = GameToHavokMatrix_0010A81F(&m);
    hkVector4 pos;
    pos.m_quad = (hkQuadReal){hm.m[12], hm.m[13], hm.m[14], 0.0f};
    info.m_position = pos;
    SX2ActorBody* body = new SX2ActorBody(&info);
    body->m_AC = 1;
    actor->m_body = body;
    hkTransform t;
    hkTransform_set4x4ColumnMajor_001B6780(&t, &hm);
    ((hkRigidBodyPhysicsView*)body)->SetTransform(t);
    if (throwIt) {
        Vec3 v;
        v.z = (f32)g_sxRandom_002D6CD0.FloatRange(0.5f, 1.0f);
        v.y = (f32)(g_sxRandom_002D6CD0.FloatRange(0.5f, 1.0f) + 1.5f);
        v.x = (f32)g_sxRandom_002D6CD0.FloatRange(0.5f, 1.0f);
        m.RotateVector(&v, &v);
        hkVector4 velocity;
        velocity.m_quad = (hkQuadReal){v.x, v.y, v.z, 0.0f};
        body->setLinearVelocity(velocity);
        Vec3 w;
        w.z = (f32)g_sxRandom_002D6CD0.FloatRange(0.5f, 1.0f);
        w.y = (f32)g_sxRandom_002D6CD0.FloatRange(0.5f, 1.0f);
        w.x = (f32)g_sxRandom_002D6CD0.FloatRange(0.5f, 1.0f);
        m.RotateVector(&w, &w);
        hkVector4 spin;
        spin.m_quad = (hkQuadReal){w.x, w.y, w.z, 0.0f};
        body->setAngularVelocity(spin);
    }
    hkArrayPushBack<SX2RigidBody*>(m_2C, body);
    body->m_actor = (SX2ActorPhysicsView*)actor;
    body->m_offset = offset;
    hkEntity_addCollisionListener_001A6440(body, m_contacts);
    hkEntity_addActivationListener_001A6400(body, m_activationListener);
    body->m_C4 = (u32)m_D4.AddTailValue(body, "actorBodies");
    m_28++;
}

// ---- object bodies (enable / disable) ---------------------------------------------------------
// Switches an object's body on (queued for the world: m_2C, or m_38 when not
// forced; a body queued in the other list moves over) or off (removed, kept
// for later: handle -2). A body created for the first time with a keyframed
// definition (+0x64 -> +0x4C) gets an SX2KeyframeBodyAction (m_68 and the
// object activated when flag 4 of +0x52 is set, else m_80); a body already in
// the world is only activated (forced).
// PON_FIXTURE enable: poke=0x40000180:{0|0x40100100|0x40100100|0x40100100|0x40100100}
// PON_FIXTURE enable: poke=0x40100100:{0x40200100|0|0xFFFFFFFF|0xFFFFFFFE|0x40200100|0x40200100}
// PON_FIXTURE enable: poke=0x40200104:{0x40300100|0x40300100|0|0x40300100} poke=0x40300144:{0|0|1}
// PON_FIXTURE enable: poke=0x4F00012C:0x40400100 poke=0x4F000130:{0|1|2} poke=0x4F000134:{8|1}
// PON_FIXTURE enable: poke=0x4F000138:0x40410100 poke=0x4F00013C:{0|1|2} poke=0x4F000140:{8|2}
// PON_FIXTURE enable: poke=0x40400100:{0x40300100|7} poke=0x40400104:0x40300100 poke=0x40410100:{9|0x40300100}
// PON_FIXTURE enable: poke=0x40410104:{0x40300100|5}
// PON_FIXTURE enable: poke=0x40000164:{0|0x40500100} poke=0x4050014C:{0|1} poke=0x40000150:{0|0x40000}
// PON_FIXTURE enable: poke=0x4030013C:0x40600100 poke=0x40600100:0x40610100 poke=0x40610118:0x000187A3
// PON_FIXTURE enable: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E100000
// PON_FIXTURE enable: stub=0x00184D90:0 poke=0x4F00016C:0 poke=0x4F000170:0 poke=0x4F000184:0
// PON_FIXTURE enable: poke=0x4F000188:0 poke=0x4F000168:0x40420100 poke=0x4F000180:0x40430100
// PON_FIXTURE enable: out=0x00108F0E:0@0x80:0x40100100
// PON_TEST: conv=thiscall args=ptr,{0|1},{0|1} ret=void use=enable seeds=256
PON_FUNC(0x00109657) void SX2Physics::EnableObject(SX2PhysicsObject* object, u8 enable, u8 force) {
    if (object->m_record == NULL)
        return;
    SX2PhysicsHandle* handle = object->m_record->m_handle;
    if (handle == NULL || handle == (SX2PhysicsHandle*)-1)
        return;
    if (!enable) {
        RemoveLoadedObject_001043ED(object, 0);
        return;
    }
    if (handle == (SX2PhysicsHandle*)-2)
        CreateObjectBody(object, 0);
    SX2RigidBody* body = (SX2RigidBody*)object->m_record->m_handle->m_body;
    if (body == NULL)
        return;
    if (body->m_island != NULL) {
        if (force)
            body->activate_001A6210();
        return;
    }
    hkArray<SX2RigidBody*>* list;
    if (force) {
        s32 i = hkArrayIndexOf<SX2RigidBody*>(m_38, body);
        if (i != -1) {
            m_38.m_size--;
            m_38.m_data[i] = m_38.m_data[m_38.m_size];
            hkArrayPushBack<SX2RigidBody*>(m_2C, body);
            return;
        }
        list = &m_2C;
    } else {
        s32 i = hkArrayIndexOf<SX2RigidBody*>(m_2C, body);
        if (i != -1) {
            m_2C.m_size--;
            m_2C.m_data[i] = m_2C.m_data[m_2C.m_size];
            hkArrayPushBack<SX2RigidBody*>(m_38, body);
            return;
        }
        list = &m_38;
    }
    if (hkArrayIndexOf<SX2RigidBody*>(*list, body) != -1)
        return;
    hkArrayPushBack<SX2RigidBody*>(*list, body);
    if (object->m_keyframes != NULL && object->m_keyframes->m_4C != 0) {
        body->m_motion->getType();
        hkAction* action = new SX2KeyframeBodyAction(body);
        if (object->m_flags52 & 4) {
            hkArrayPushBack(m_68, action);
            Obj_Activate_000C3260(object);
        } else {
            hkArrayPushBack(m_80, action);
        }
    }
    m_B0 = 1;
}

// ---- creation ----------------------------------------------------------------------------------
// Starts Havok's base system and creates the manager (tracked new, line 0xF6).
// PON_TEST: args=ptr ret=ptr stub=0x00046D5B:{0x40300000|0}
PON_FUNC(0x0010A5F9) SX2Physics* SX2Physics_Create(void* level) {
    SX2BaseSystem_Init();
    return new ("Z:\\M3\\Code\\Matrix\\Shared\\havok\\SX2Physics.cpp", 0xF6) SX2Physics(level);
}

// ---- SX2PhysicsError (vftable 0x0029F814) ----------------------------------------------------
// The error handler: every message is enabled (slot 5) and printed through the
// console's output stream (slots 2 and 3, one function): parts 1, 3, 4, 5
// separated by " : ". Written as free thiscall functions (hkError's virtual
// slots are not declared here); slot 0 is ~hkReferencedObject's deleting
// destructor 0x000FADB7 (folded, SX2BaseSystem.cpp).
// PON_TEST: conv=thiscall args=ptr,int ret=ptr
PON_FUNC(0x0010A642) hkBool* __thiscall SX2PhysicsError_IsEnabled(SX2PhysicsError* self, hkBool* result, s32 id) {
    result->m_bool = 1;
    return result;
}

// PON_TEST: conv=thiscall args=ptr,int,ptr,ptr,int ret=void poke=0x0037B1A8:0x40500100
// PON_TEST: poke=0x40500100:0x40510100 poke=0x40510104:0x000187A3 stub=0x000187A3:0x40520100
// PON_TEST: stub=0x00184310:0x40520100 stub=0x00184360:0x40530100
PON_FUNC(0x0010A64C) void __thiscall SX2PhysicsError_Message(SX2PhysicsError* self, const char* type, s32 id,
                                                             const char* text, const char* file, s32 line) {
    hkOstream_endl_00184470(hkOstream_printInt_00184360(
        hkOstream_print_00184310(
            hkOstream_print_00184310(
                hkOstream_print_00184310(
                    hkOstream_print_00184310(
                        hkOstream_print_00184310(hkOstream_print_00184310(g_hkConsole_0037B1A8->getOut(), type), " : "),
                        text),
                    " : "),
                file),
            " : "),
        line));
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0010A6AA) SX2PhysicsError::SX2PhysicsError() {
}

// The manager: a world over the level's box (+0xC8 / +0xD4, game space) widened
// by 20, 8 solver iterations (hard), gravity -10; the collision agents, the
// contact handler, the activation and constraint listeners, the collision
// filter and the broad-phase border; then the level mesh, the level's objects
// and the first pending objects while m_loading is set.
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: stub=0x00182EE0:{0x4E100000|0x4E200000|0x4E300000} stub=0x00046D5B:{0x40500100|0|0x40500100}
// PON_TEST: poke=0x4E2000C8:0x40600100 poke=0x4E3000C8:0x40600100 poke=0x4E100006:{1|2} poke=0x4E200006:1
// PON_TEST: poke=0x4E300006:{2|1} poke=0x4E100000:0x40720100 poke=0x4E200000:0x40720100 poke=0x4E300000:0x40720100
// PON_TEST: poke=0x40720100:0x0016F10B
// PON_TEST: out=0x000FCABB:0@0:{0x3F800000|0xBF800000} out=0x000FCABB:0@4:{0x40000000|0x7FC00000}
// PON_TEST: out=0x000FCABB:0@8:{0xC0000000|0x41000000} out=0x000FCABB:0@0xC:0 deref=0x001AA8A0:0@0:16 deref=0x001AA8A0:0@0x20:32
// PON_TEST: poke=0x4F000134:{0|4|0x10|0x80000000} stub=0x00104199:0
PON_FUNC(0x0010A138) SX2Physics::SX2Physics(void* level) {
    m_levelMesh = NULL;
    m_14 = NULL;
    m_level = level;
    m_28 = 0;
    hkArrayInit(m_2C);
    hkArrayInit(m_38);
    hkArrayInit(m_removeBodies);
    hkArrayInit(m_50);
    hkArrayInit(m_removeConstraints);
    hkArrayInit(m_68);
    hkArrayInit(m_removeActions);
    hkArrayInit(m_80);
    hkArrayInit(m_8C);
    hkArrayInit(m_98);
    hkArrayInit(m_A4);
    m_B0 = 0;
    hkArrayInit(m_F8);
    hkArrayInit(m_104);
    hkArrayInit(m_110);
    hkArrayInit(m_11C);
    hkArrayInit(m_128);
    m_loading = 0;
    RimTrace("Init physics\n");
    m_08 = 1.0f / 30.0f;
    m_0C = 29.999998f;
    hkWorldCinfo info;
    SX2LevelBounds* bounds = (SX2LevelBounds*)level;
    hkVector4 lo;
    lo.m_quad = (hkQuadReal){bounds->m_min.x, bounds->m_min.y, bounds->m_min.z, 0.0f};
    hkVector4 hi;
    hi.m_quad = (hkQuadReal){bounds->m_max.x, bounds->m_max.y, bounds->m_max.z, 0.0f};
    hkQuadReal margin = (hkQuadReal){20.0f, 20.0f, 20.0f, 0.0f};
    hkVector4 tmp;
    hkQuadReal a = GameToHavokPoint(&tmp, &lo)->m_quad;
    hkVector4 tmp2;
    hkQuadReal b = GameToHavokPoint(&tmp2, &hi)->m_quad;
    info.m_broadPhaseMin.m_quad = __builtin_ia32_minps(a, b) - margin;
    info.m_broadPhaseMax.m_quad = __builtin_ia32_maxps(a, b) + margin;
    info.setupSolverInfo(8);
    info.m_gravity.m_quad = (hkQuadReal){0.0f, -10.0f, 0.0f, 0.0f};
    hkWorld* world = (hkWorld*)g_hkMemory_0037B1A0->allocateChunk(0x260, 0x2A);
    ((hkReferencedObject*)world)->m_memSizeAndFlags = 0x260;
    m_world = hkWorld_ctor_001AA8A0(world, &info, 0x4F4C);
    SX2RegisterCollisionAgents((hkCollisionDispatcher*)((hkWorldDispatcherView*)m_world)->m_dispatcher);
    hkAgentRegisterUtil_001BEE50(((hkWorldDispatcherView*)m_world)->m_dispatcher);
    m_contacts = new ("Z:\\M3\\Code\\Matrix\\Shared\\havok\\SX2Physics.cpp", 0x139) SX2ContactEventHandler(this);
    hkWorld_addCollisionListener_001A70D0(m_world, m_contacts);
    hkWorld_addWorldPostSimulationListener_001A7090(
        m_world, m_contacts != NULL ? (hkWorldPostSimulationListener*)m_contacts : NULL);
    m_activationListener =
        new ("Z:\\M3\\Code\\Matrix\\Shared\\havok\\SX2Physics.cpp", 0x13E) SX2EntityActivationListener(this);
    m_constraintListener =
        new ("Z:\\M3\\Code\\Matrix\\Shared\\havok\\SX2Physics.cpp", 0x141) SX2ConstraintListener(this);
    m_filter = new SX2CollisionFilter();
    hkWorld_setCollisionFilter_001AAFC0(m_world, m_filter, hkBool(false));
    SX2BroadPhaseBorder* border = new SX2BroadPhaseBorder(this);
    border->removeReference();
    hkWorld_Fn_001A7150(m_world, hkBool(false));
    s32 cap = m_removeConstraints.m_capacityAndFlags & 0x7FFFFFFF;
    if (cap < 0x10) {
        cap = cap + cap;
        if (cap <= 0x10)
            cap = 0x10;
        hkArray_reserve_00184D20(&m_removeConstraints, cap, 4);
    }
    m_loading = 1;
    CreateLevelMesh((SX2CollisionMeshSource*)level);
    CreateLevelObjects(level);
    AddPendingObjects();
    m_loading = 0;
    RimTrace("finished initializing physics\n");
}

// The level's objects at start-up: every record's handle is cleared and the
// kinds counted (kind 2 objects lose flag 0x10 of +0x51); then, if any, every
// kind 2 object first bakes the placements of its group (kinds 3 / 4, walked
// depth first) relative to itself, and gets its body now (record +0x0C < 0.5)
// or later (shape cached, handle -2); then kind 0 objects get their
// constraints.
// PON_FIXTURE lvl: poke=0x4000014C:{0|1|2} poke=0x4000019C:0x40100100 poke=0x40100130:{0|2|1}
// PON_FIXTURE lvl: poke=0x40100168:0x40200000 poke=0x40100220:{0|1} poke=0x40100258:0x40210000
// PON_FIXTURE lvl: poke=0x40200080:{0x40300100|0} poke=0x40200110:0x40310100 poke=0x40210080:0x40320100
// PON_FIXTURE lvl: poke=0x40300104:{2|0x64|4} poke=0x40310104:{3|0x64|2|1|4} poke=0x40320104:{2|3|0x65}
// PON_FIXTURE lvl: poke=0x4030010C:{0|0x3F800000} poke=0x4031010C:0x3E800000 poke=0x40300128:{0|0x40200090}
// PON_FIXTURE lvl: poke=0x40200110:0x40310100 poke=0x4031012C:0 poke=0x40310128:0
// PON_FIXTURE lvl: poke=0x40200064:0x40400100 poke=0x402000F4:0x40410100 poke=0x40320128:0
// PON_TEST: conv=thiscall args=ptr ret=void use=lvl seeds=96 execute=0x0010330F
PON_FUNC(0x00109ED5) void SX2Physics::CreateLevelObjects(void* levelPtr) {
    SX2Level* level = (SX2Level*)levelPtr;
    s32 nKind2 = 0;
    s32 nKind0 = 0;
    s32 nOther = 0;
    for (s32 s = 0; s < level->m_numSectors; s++) {
        SX2LevelSector* sector = &level->m_sectors[s];
        for (s32 i = 0; i < sector->m_numObjects; i++) {
            SX2PhysicsObject* object = &sector->m_objects[i];
            if (object->m_record == NULL)
                continue;
            object->m_record->m_handle = NULL;
            SX2PhysicsRecord* rec = object->m_record;
            if (SX2PhysicsRecord_GetKind(rec) == 2) {
                object->m_50[1] &= ~0x10;
                nKind2++;
            } else if (SX2PhysicsRecord_GetKind(rec) == 0) {
                nKind0++;
            } else {
                nOther++;
            }
        }
    }
    if (nOther + nKind0 + nKind2 != 0) {
        for (s32 s = 0; s < level->m_numSectors; s++) {
            SX2LevelSector* sector = &level->m_sectors[s];
            for (s32 i = 0; i < sector->m_numObjects; i++) {
                SX2PhysicsObject* object = &sector->m_objects[i];
                if (object->m_record == NULL || SX2PhysicsRecord_GetKind(object->m_record) != 2)
                    continue;
                SX2PhysicsObject* stack[64];
                stack[0] = object;
                s32 sp = 1;
                do {
                    sp--;
                    SX2PhysicsObject* o = stack[sp];
                    Mat4 inv(*(const Mat4*)o);
                    inv.Invert();
                    for (SX2PhysicsObject* g = o->m_record->m_group; g != NULL;) {
                        SX2PhysicsRecord* r = g->m_record;
                        if (r == NULL)
                            break;
                        s32 kind = SX2PhysicsRecord_GetKind(r);
                        if (kind == 3 || kind == 4) {
                            Mat4 placement;
                            placement.SetPacked((const Mat4Packed*)(g->m_64 + 4));
                            placement.SetProduct((const Mat4*)g, &inv);
                            ((Mat4Packed*)(g->m_64 + 4))->Set(&placement);
                            stack[sp++] = g;
                        }
                        g = r->m_next;
                    }
                } while (sp != 0);
                if (0.5f > object->m_record->m_0C) {
                    CreateObjectBody(object, 1);
                } else {
                    PreRegisterObjectShape(object);
                    object->m_record->m_handle = (SX2PhysicsHandle*)-2;
                }
            }
        }
    }
    if (nKind0 != 0) {
        for (s32 s = 0; s < level->m_numSectors; s++) {
            SX2LevelSector* sector = &level->m_sectors[s];
            for (s32 i = 0; i < sector->m_numObjects; i++) {
                SX2PhysicsObject* object = &sector->m_objects[i];
                if (object->m_record != NULL && SX2PhysicsRecord_GetKind(object->m_record) == 0)
                    CreateConstraint(object);
            }
        }
    }
}

// A level object's body: shape from its record, mass properties of the shape
// kind (sphere, cylinder, else a box with no side below a quarter of the
// largest), mass at least 1 (static, motion type 7, when the record's mass is
// not above 0.1), placed at the object's box centre; small objects (a side
// under 0.55 and all under 2) get flag 8 of +0x52. The body is keyed by the
// object's sector / index and owned through an entry of the object list
// ("Cooky"); an object active at start-up (record +0x0C < 0.5) is queued (m_2C
// when `active`, else m_38) with its keyframe action.
// PON_FIXTURE obody: poke=0x40000180:0x40100100 poke=0x4000016C:0x40200100 poke=0x40200170:{0x3F800000|0}
// PON_FIXTURE obody: poke=0x4020017C:{0x40400000|0x3F000000} poke=0x40100108:{0x40000000|0x3D000000|0}
// PON_FIXTURE obody: poke=0x40100124:{0|0x3F800000|0x40000000|0x40400000} poke=0x4010010C:{0|0x3F800000}
// PON_FIXTURE obody: out=0x000FCABB:0@0:{0x3F000000|0xBF000000|0x40800000} out=0x000FCABB:0@4:{0x3E800000|0x40400000}
// PON_FIXTURE obody: out=0x000FCABB:0@8:{0x3D000000|0xC0000000} out=0x000FCABB:0@0xC:0
// PON_FIXTURE obody: stub=0x001045B0:0x40300108 poke=0x002EEC54:0x40900100 poke=0x4090023C:0x40910100
// PON_FIXTURE obody: poke=0x4091019C:0x40920000 stub=0x000C089E:0x40920F00 poke=0x40920F68:0x40000000
// PON_FIXTURE obody: poke=0x40000064:{0|0x40500100} poke=0x4050014C:{0|1} poke=0x40000050:{0|0x40000}
// PON_FIXTURE obody: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E100000
// PON_FIXTURE obody: stub=0x00184D90:0 poke=0x40100120:{0x40000000|0|0x40000000}
// PON_FIXTURE obody: poke=0x4F00016C:{0|1} poke=0x4F000170:{1|8} poke=0x4F000184:{0|1} poke=0x4F000188:{1|8}
// PON_FIXTURE obody: deref=0x00102E88:0@0x20:16 deref=0x00102E88:0@0x60:0x40 deref=0x00102E88:0@0xA0:4
// PON_FIXTURE obody: deref=0x00102E88:0@0xB4:1 deref=0x0010D060:0@0x20:16 deref=0x0010D060:0@0x60:0x40
// PON_FIXTURE obody: deref=0x0010D060:0@0xA0:4 deref=0x0010D060:0@0xAC:9 deref=0x0010A81F:1@0x30:12
// PON_TEST: conv=thiscall args=ptr,{0|1} ret=ptr use=obody seeds=128 stub=0x00108E8A:0x40600100
PON_FUNC(0x00108F0E) SX2ObjHeaderBody* SX2Physics::CreateObjectBody(SX2PhysicsObject* object, u8 active) {
    SX2PhysicsRecord* rec = object->m_record;
    hkRigidBodyCinfo info;
    SX2BodyPair* entry = m_E4.AddTail("Cooky");
    SX2ObjectDef* def = object->m_def;
    Vec3 centre;
    centre.x = (def->m_max.x + def->m_min.x) * 0.5f;
    centre.y = (def->m_min.y + def->m_max.y) * 0.5f;
    centre.z = (def->m_min.z + def->m_max.z) * 0.5f;
    hkVector4 in;
    in.m_quad = (hkQuadReal){def->m_min.x, def->m_min.y, def->m_min.z, 0.0f};
    hkVector4 lo;
    GameToHavokPoint(&lo, &in);
    in.m_quad = (hkQuadReal){def->m_max.x, def->m_max.y, def->m_max.z, 0.0f};
    hkVector4 hi;
    GameToHavokPoint(&hi, &in);
    f32 ex = (f32)fabs((double)((x87)hi.m_quad[0] - (x87)lo.m_quad[0]));
    f32 ey = (f32)fabs((double)((x87)hi.m_quad[1] - (x87)lo.m_quad[1]));
    f32 ez = (f32)fabs((double)((x87)hi.m_quad[2] - (x87)lo.m_quad[2]));
    f32 hx = (f32)((x87)ex * 0.5f);
    f32 hy = (f32)((x87)ey * 0.5f);
    f32 hz = (f32)((x87)ez * 0.5f);
    if ((0.55f > ex || 0.55f > ey || 0.55f > ez) && 2.0f > ex && 2.0f > ey && 2.0f > ez)
        object->m_flags52 |= 8;
    hkShape* shape = GetObjectShape(object);
    f32 mass = rec->m_mass;
    if (1.0f > mass)
        mass = 1.0f;
    hkMassProperties props;
    props.m_centerOfMass.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    props.m_inertia[0].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    props.m_inertia[1].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    props.m_inertia[2].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    props.m_volume = 0.0f;
    props.m_mass = 0.0f;
    f32 r;
    if (hx > (hy > hz ? hy : hz))
        r = hx;
    else
        r = hy > hz ? hy : hz;
    r = r * 0.25f;
    f32 mz = hz > r ? hz : r;
    f32 my = hy > r ? hy : r;
    f32 mx = hx > r ? hx : r;
    hkVector4 half;
    half.m_quad = (hkQuadReal){mx, my, mz, 0.0f};
    switch ((s32)rec->m_shapeType) {
    case 1:
        info.m_A4 = 0.0f;
        info.m_A8 = 0.0f;
        hkInertiaTensorComputer_computeSphereVolumeMassProperties_001BD9F0(mx, mass, &props);
        break;
    case 2: {
        hkVector4 a;
        a.m_quad = (hkQuadReal){0.0f - mx, 0.0f, 0.0f, 0.0f};
        hkVector4 b;
        b.m_quad = (hkQuadReal){mx, 0.0f, 0.0f, 0.0f};
        hkInertiaTensorComputer_computeCylinderVolumeMassProperties_001BDE60(&a, &b, my, mass, &props);
        break;
    }
    default:
        hkInertiaTensorComputer_computeBoxVolumeMassProperties_001BDA80(&half, mass, &props);
        break;
    }
    info.m_inertia[0] = props.m_inertia[0];
    info.m_inertia[1] = props.m_inertia[1];
    info.m_inertia[2] = props.m_inertia[2];
    info.m_shape = shape;
    if (rec->m_mass > 0.1f) {
        info.m_motionType = 5;
        info.m_mass = mass;
    } else {
        info.m_motionType = 7;
        info.m_mass = 0.0f;
    }
    info.m_AC = 0.5f;
    info.m_B0 = 0.2f;
    Mat4 om(*(const Mat4*)object);
    Vec3 rotated;
    Mat4_RotateVector(&centre, &rotated, &om);
    om.m[12] = om.m[12] + rotated.x;
    om.m[13] = om.m[13] + rotated.y;
    om.m[14] = om.m[14] + rotated.z;
    Mat4 hm = GameToHavokMatrix_0010A81F(&om);
    hkVector4 pos;
    pos.m_quad = (hkQuadReal){hm.m[12], hm.m[13], hm.m[14], 0.0f};
    info.m_position = pos;
    SX2LevelSector* sector = (SX2LevelSector*)Obj_GetSector_000C089E(object);
    SX2Level* level = *(SX2Level**)((u8*)g_gamePointers + 0x13C);
    s32 sectorIndex = (s32)((u8*)sector - (u8*)level->m_sectors) / 0xF0;
    s32 objectIndex = (s32)((u8*)object - (u8*)sector->m_objects) / 0x90;
    u32 id = (u32)(((objectIndex & 0x1FFF) + (sectorIndex << 13)) << 10);
    SX2ObjHeaderBody* body;
    if (object->m_keyframes != NULL && object->m_keyframes->m_4C != 0) {
        info.m_motionType = 6;
        body = new SX2KeyFrameObjHeaderBody(&info, id);
    } else {
        body = new SX2ObjHeaderBody(&info, id);
    }
    body->m_centre = centre;
    body->m_object = (SX2ObjHeaderObject*)object;
    hkTransform t;
    hkTransform_set4x4ColumnMajor_001B6780(&t, &hm);
    ((hkRigidBodyPhysicsView*)body)->SetTransform(t);
    entry->m_b = body;
    rec->m_handle = (SX2PhysicsHandle*)entry;
    body->m_entry = entry;
    if (0.5f > object->m_record->m_0C) {
        RimTrace("active physics object at startup: %s\n", object->m_def->m_name);
        hkArray<SX2RigidBody*>* list = active ? &m_2C : &m_38;
        hkArrayPushBack<SX2RigidBody*>(*list, body);
        if (object->m_keyframes != NULL && object->m_keyframes->m_4C != 0) {
            hkAction* action = new SX2KeyframeBodyAction(body);
            if (object->m_flags52 & 4) {
                hkArrayPushBack(m_68, action);
                Obj_Activate_000C3260(object);
            } else {
                hkArrayPushBack(m_80, action);
            }
        }
    }
    if ((s32)object->m_record->m_flags & 2)
        hkEntity_addActivationListener_001A6400(body, m_activationListener);
    hkEntity_addCollisionListener_001A6440(body, m_contacts);
    return body;
}

// ---- constraints of level objects --------------------------------------------------------------
// A joint object (kind 0): between the body of the first kind 2 object of its
// group and the body of its +0x68 object (else the level background); bodies
// still waiting (handle -2) are created now, with a message. Record +4 picks a
// ragdoll joint (0x65: twist limits from +8, cone from +0xC passed in degrees
// to a cosine, original quirk) or a limited hinge (0x64: limits +8 / +0xC
// within -180..180); +0x10 the strength (at least 0.1, 10 x strength / summed
// inverse masses); +0x14 the break threshold (below 0.1 unbreakable, 1e10 and
// 0x3FFFFFFF breaks; else at least 1 / summed inverse masses and 16 breaks).
// An unknown kind writes through NULL (original bug).
// PON_FIXTURE joint: poke=0x40000180:0x40100100 poke=0x40100128:{0|0x40200000|0x40200000}
// PON_FIXTURE joint: poke=0x40200080:{0x40210100|0} poke=0x40210100:{0x40220100|0xFFFFFFFE}
// PON_FIXTURE joint: poke=0x40210104:{2|3} poke=0x4021012C:0 poke=0x40220104:0x40230100
// PON_FIXTURE joint: poke=0x40000168:{0|0x40300000|0x40300000} poke=0x40300080:{0x40310100|0x40310100|0}
// PON_FIXTURE joint: poke=0x40310100:{0x40320100|0xFFFFFFFE|0} poke=0x40320104:0x40330100
// PON_FIXTURE joint: poke=0x4F000114:0x40340100 poke=0x4023013C:0x40350100 poke=0x4033013C:0x40360100
// PON_FIXTURE joint: poke=0x4034013C:0x40370100 poke=0x4035012C:0x3F000000 poke=0x4036012C:0x3E800000
// PON_FIXTURE joint: poke=0x4037012C:0x3F800000 poke=0x4020006C:0x40380100 poke=0x4030006C:0x40390100
// PON_FIXTURE joint: poke=0x40100104:{0x64|0x65|0x65|0x64} poke=0x40100108:{0x42200000|0xC2C80000|0|0x7FC00000|0xC3480000}
// PON_FIXTURE joint: poke=0x4010010C:{0x43480000|0xC3200000|0|0x41000000|0x43960000}
// PON_FIXTURE joint: poke=0x40100110:{0x3F800000|0x3D000000|0x7FC00000}
// PON_FIXTURE joint: poke=0x40100114:{0x3D000000|0x3F000000|0x40A00000|0xC0000000}
// PON_FIXTURE joint: stub=0x001045B0:0x40400108 poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_FIXTURE joint: stub=0x00182EE0:0x4E100000 stub=0x00184D90:0 poke=0x4F000158:0
// PON_FIXTURE joint: stub=0x001FA0A4:f{0.5|-0.25} stub=0x001F9FF4:f{1|0.75} execute=0x0010330F
// PON_FIXTURE joint: deref=0x00100CF7:0@0x74:0x14 deref=0x00100D52:0@0x80:12 deref=0x00102F0C:2:16
// PON_FIXTURE joint: deref=0x00102F0C:3:16 deref=0x00102F0C:4:16 deref=0x00103A4F:2:16 deref=0x00103A4F:3:16
// PON_FIXTURE joint: out=0x0010A81F:0@0x10:0x3F800000 out=0x0010A81F:0@0x20:0x40000000 out=0x0010A81F:0@0x30:0x40400000
// PON_TEST: conv=thiscall args=ptr ret=void use=joint seeds=160 stub=0x00103182:0
PON_FUNC(0x0010989A) void SX2Physics::CreateConstraint(SX2PhysicsObject* object) {
    hkRigidBody* bodyA = NULL;
    for (SX2PhysicsObject* o = object->m_record->m_group; o != NULL;) {
        SX2PhysicsRecord* r = o->m_record;
        if (r == NULL)
            break;
        if (r->m_handle == (SX2PhysicsHandle*)-2) {
            CreateObjectBody(o, 1);
            RimTrace("Inactive Rigidbody: %s is inactive and involved in a constraint. For the moment this can't be "
                     "defer loaded.\n",
                     o->m_def->m_name);
        }
        if (SX2PhysicsRecord_GetKind(r) == 2) {
            bodyA = r->m_handle->m_body;
            break;
        }
        o = r->m_next;
    }
    hkRigidBody* bodyB = (hkRigidBody*)m_14;
    SX2PhysicsObject* other = object->m_68;
    if (other != NULL) {
        SX2PhysicsHandle* handle;
        SX2PhysicsRecord* r = other->m_record;
        if (r != NULL) {
            if (r->m_handle == (SX2PhysicsHandle*)-2) {
                CreateObjectBody(other, 1);
                RimTrace("Inactive Rigidbody: %s is inactive and involved in a constraint. For the moment this "
                         "can't be defer loaded.\n",
                         object->m_68->m_def->m_name);
            }
            handle = r->m_handle;
        } else {
            handle = NULL;
        }
        if (handle == NULL)
            return;
        bodyB = handle->m_body;
    }
    Mat4 om(*(const Mat4*)object);
    Mat4 hm = GameToHavokMatrix_0010A81F(&om);
    hkVector4 pivot;
    pivot.m_quad = (hkQuadReal){hm.m[12], hm.m[13], hm.m[14], 0.0f};
    hkVector4 axis1;
    axis1.m_quad = (hkQuadReal){hm.m[4], hm.m[5], hm.m[6], 0.0f};
    hkVector4 axis2;
    axis2.m_quad = (hkQuadReal){hm.m[8], hm.m[9], hm.m[10], 0.0f};
    SX2BodyPair* entry = m_E4.AddTail("Cooky");
    SX2PhysicsRecord* rec = object->m_record;
    hkConstraint* c;
    switch (rec->m_kind) {
    case 0x65: {
        hkRagdollConstraintCinfo info;
        info.setInWorldSpace(bodyB, bodyA, pivot, axis1, axis2);
        f32 twist;
        if (80.0f > (f32)fabs(rec->m_mass))
            twist = (f32)fabs(rec->m_mass);
        else
            twist = 80.0f;
        if (twist == 0.0f)
            twist = 80.0f;
        info.m_twistMinAngle = twist * -0.017453279f;
        info.m_twistMaxAngle = twist * 0.017453279f;
        info.m_planeMinAngle = (f32)sin(-1.5533417463302612);
        info.m_planeMaxAngle = (f32)sin(1.5533417463302612);
        f32 cone;
        if (150.0f > (f32)fabs(rec->m_0C))
            cone = (f32)fabs(rec->m_0C);
        else
            cone = 150.0f;
        if (cone == 0.0f)
            cone = 150.0f;
        if (!(cone > 10.0f))
            cone = 10.0f;
        info.setConeAngularLimit(0.0f - cone);
        f32 strength = rec->m_10 > 0.1f ? rec->m_10 : 0.1f;
        f32 invB = bodyB->m_motion->m_inertiaAndMassInv.m_quad[3];
        f32 invA = bodyA->m_motion->m_inertiaAndMassInv.m_quad[3];
        info.m_strength = (f32)((x87)fabs(-10.0) * strength / ((x87)invA + invB));
        SX2BreakableBallSocket* joint = new SX2BreakableBallSocket(&info, this);
        c = joint;
        f32 threshold;
        if (0.1f > rec->m_14) {
            threshold = 1.0e10f;
            joint->m_breaksLeft = 0x3FFFFFFF;
        } else {
            joint->m_breaksLeft = 0x10;
            if ((f32)fabs(rec->m_14) > 1.0f)
                threshold = (f32)fabs(rec->m_14);
            else
                threshold = 1.0f;
            threshold = threshold / (bodyA->m_motion->m_inertiaAndMassInv.m_quad[3] +
                                     bodyB->m_motion->m_inertiaAndMassInv.m_quad[3]);
        }
        joint->m_breakImpulse = threshold;
        joint->m_EC = 0;
        break;
    }
    case 0x64: {
        hkLimitedHingeConstraintCinfo info;
        info.setInWorldSpace(bodyB, bodyA, pivot, axis1);
        f32 lo = 0.0f > rec->m_mass ? rec->m_mass : 0.0f;
        f32 minAngle;
        if (lo > -180.0f)
            minAngle = 0.0f > rec->m_mass ? rec->m_mass : 0.0f;
        else
            minAngle = -180.0f;
        f32 hi = rec->m_0C > 0.0f ? rec->m_0C : 0.0f;
        f32 maxAngle;
        if (180.0f > hi)
            maxAngle = rec->m_0C > 0.0f ? rec->m_0C : 0.0f;
        else
            maxAngle = 180.0f;
        f32 strength = rec->m_10 > 0.1f ? rec->m_10 : 0.1f;
        f32 invB = bodyB->m_motion->m_inertiaAndMassInv.m_quad[3];
        f32 invA = bodyA->m_motion->m_inertiaAndMassInv.m_quad[3];
        info.m_strength = (f32)((x87)fabs(-10.0) * strength / ((x87)invA + invB));
        info.m_minAngle = minAngle * 0.017453279f;
        info.m_maxAngle = maxAngle * 0.017453279f;
        SX2BreakableHinge* joint = new SX2BreakableHinge(&info, this);
        c = joint;
        f32 threshold;
        if (0.1f > rec->m_14) {
            threshold = 1.0e10f;
            joint->m_breaksLeft = 0x3FFFFFFF;
        } else {
            joint->m_breaksLeft = 0x10;
            if ((f32)fabs(rec->m_14) > 1.0f)
                threshold = (f32)fabs(rec->m_14);
            else
                threshold = 1.0f;
            threshold = threshold / (bodyA->m_motion->m_inertiaAndMassInv.m_quad[3] +
                                     bodyB->m_motion->m_inertiaAndMassInv.m_quad[3]);
        }
        joint->m_breakImpulse = threshold;
        joint->m_EC = 0;
        break;
    }
    default:
        c = NULL;
        break;
    }
    entry->m_b = NULL;
    entry->m_a = (hkRigidBody*)c;
    rec->m_handle = (SX2PhysicsHandle*)entry;
    ((hkConstraintPhysicsView*)c)->m_data = (hkConstraintDataRef*)object->m_record;
    hkArrayPushBack(m_50, (hkConstraintPhysicsView*)c);
}

// A thrown grenade (name hypothesis): a sphere of the model's x size in a
// wrapping shape (5.5), mass 10 (or the stats' mass), motion type 5, started
// ahead of the thrower's matrix and thrown at the thrower's target (the player's
// aim target, an AI's brain target; else straight ahead): with a clear flat
// throw the launch angle is half the arc cosine of g d / v^2; when the target is
// out of reach or more than 1 m higher / lower, a steeper angle (half the height
// difference in decimetres, 1..45 degrees) and the speed for it. Aim mode 0
// turns the throw towards the target direction. The velocity also goes to the
// grenade state (+0x48, target +0x54).
// PON_FIXTURE gren: poke=0x4F000128:{0|0x80} poke=0x40100100:0x41200000 poke=0x40100104:0x41000000
// PON_FIXTURE gren: poke=0x401001B0:{0x40A00000|0x41200000} poke=0x401001B4:0x40000000 poke=0x401001B8:0x40400000
// PON_FIXTURE gren: poke=0x40200100:{20|5|40} poke=0x40200108:{0|1} poke=0x4020010C:{0x3F800000|0}
// PON_FIXTURE gren: poke=0x40200144:{0|1|1} poke=0x40200148:{0|0x40A00000} poke=0x40200150:{0x3F800000|0}
// PON_FIXTURE gren: poke=0x400001CC:0 poke=0x400001D0:0 poke=0x400001D4:0 poke=0x400004F8:0x40300000
// PON_FIXTURE gren: stub=0x000AF083:{1|0|0|1} poke=0x403003E0:{0x40400000|0} poke=0x4040000C:{0x43C80000|0x41200000}
// PON_FIXTURE gren: poke=0x40400010:{0x43480000|0xC3480000|0x41200000} poke=0x40400014:{0x44160000|0x3F800000}
// PON_FIXTURE gren: poke=0x4030016C:0x40500000 poke=0x405001B4:{0x40600000|0} poke=0x406000CC:0x43C80000
// PON_FIXTURE gren: poke=0x406000D0:{0x43480000|0} poke=0x406000D4:0x44160000 poke=0x40000538:0x40700000
// PON_FIXTURE gren: out=0x000FCABB:0@0:{0x3E000000|0xBE000000|0x3C000000|0x40000000} out=0x000FCABB:0@4:{0x3E800000|0x3F800000|0x3C000000}
// PON_FIXTURE gren: out=0x000FCABB:0@8:{0x3D000000|0x3F800000|0x3E800000}
// PON_FIXTURE gren: stub=0x001F91A8:f{2|0.5|100} stub=0x001FA0A4:f{0.5|0.25} stub=0x0004AE43:f{0.5|1}
// PON_FIXTURE gren: stub=0x00023E46:f{1} poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_FIXTURE gren: stub=0x00182EE0:0x4E100000 poke=0x4E100006:{1|2} poke=0x4E10003C:0x4E200000
// PON_FIXTURE gren: poke=0x4E100000:0x4E400000 poke=0x4E400000:0x0016F10B
// PON_FIXTURE gren: poke=0x4E200000:0x4E300000 poke=0x4E300050:0x0016F10B poke=0x4E300054:0x0016F10B
// PON_FIXTURE gren: stub=0x00184D90:0 stub=0x001041DE:0x40800100 deref=0x0016F10B:0:16
// PON_FIXTURE gren: deref=0x00111D73:0:12 deref=0x0010A81F:1@0x30:12 deref=0x000FA134:0@0:0xC0
// 0x00107B99 cannot run: the steep throw needs height = |dy| / 100 > 1, so the
// angle min(|dy| / 10, 90) / 2 is above 5 and never below 1.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void use=gren seeds=192 dead=0x00107B99-0x00107B9E
PON_FUNC(0x001075F7) void SX2Physics::AddGrenadeBody(SX2GrenadeActor* actor, SX2ProjectileModel* model,
                                                     SX2GrenadeStats* stats) {
    if (m_28 >= 0x80)
        RemoveOldestProjectile();
    f32 mass = 10.0f;
    if (stats->m_mass != 0.0f)
        mass = stats->m_mass;
    f32 sizeX = model->m_size[0];
    hkVector4 in;
    in.m_quad = (hkQuadReal){model->m_size[0], model->m_size[1], model->m_size[2], 0.0f};
    hkVector4 hv;
    GameToHavokPoint(&hv, &in);
    f32 ax = (f32)fabs(hv.m_quad[0]);
    f32 ay = (f32)fabs(hv.m_quad[1]);
    f32 az = (f32)fabs(hv.m_quad[2]);
    Vec3 offset;
    offset.x = 0.0f;
    offset.z = 0.0f;
    f32 hx = (f32)((x87)ax * 0.5f);
    f32 hz = az * 0.5f;
    offset.y = ay;
    f32 hy = ay * 0.5f;
    hkShape* sphere = GetSphereShape(sizeX);
    hkGrenadeShapeCinfo sc;
    sc.m_shape = sphere;
    sc.m_0C = 5.5f;
    hkGrenadeShape* shape = new hkGrenadeShape(&sc);
    hkMassProperties props;
    props.m_volume = 0.0f;
    props.m_mass = 0.0f;
    props.m_centerOfMass.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    props.m_inertia[0].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    props.m_inertia[1].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    props.m_inertia[2].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    f32 r;
    if (hx > (hy > hz ? hy : hz))
        r = hx;
    else
        r = hy > hz ? hy : hz;
    r = r * 0.25f;
    f32 radius = hx;
    if (!(hx > r))
        radius = r;
    hkInertiaTensorComputer_computeSphereVolumeMassProperties_001BD9F0(radius, mass, &props);
    hkRigidBodyCinfo info;
    info.m_A4 = 1.0f;
    info.m_A8 = 10.0f;
    bool thrown = stats->m_thrown != 0;
    info.m_inertia[0] = props.m_inertia[0];
    info.m_inertia[1] = props.m_inertia[1];
    info.m_inertia[2] = props.m_inertia[2];
    info.m_mass = mass;
    info.m_AC = 0.6f;
    info.m_B0 = 0.3f;
    f32 forward = stats->m_forward * 100.0f;
    f32 speed = (f32)stats->m_speed;
    Vec3 pos = actor->m_position;
    Vec3 ahead;
    ahead.x = 0.0f;
    ahead.y = 0.0f;
    ahead.z = 0.0f - forward;
    info.m_shape = shape;
    info.m_motionType = 5;
    actor->m_owner->m_matrix.RotateVector(&ahead, &ahead);
    Vec3 target;
    target.x = ahead.x + pos.x;
    target.y = ahead.y + pos.y;
    target.z = ahead.z + pos.z;
    if (thrown) {
        if (actor->m_owner->IsPlayer_000AF083()) {
            SX2GrenadeTarget** slot = &actor->m_owner->m_aimTarget;
            if (slot != NULL && *slot != NULL)
                target = (*slot)->m_position;
        } else {
            SX2GrenadeActor* t = actor->m_owner->m_brain->m_target;
            if (t != NULL)
                target = t->m_position;
        }
    }
    f32 dy = target.y - pos.y;
    f32 dz = target.z - pos.z;
    f32 dx = target.x - pos.x;
    f32 horiz2 = dx * dx + dz * dz;
    f32 dist = (f32)((x87)sqrt((double)horiz2) * 0.01f);
    if (thrown && !actor->m_owner->IsPlayer_000AF083()) {
        dist = dist - 2.0f;
        if (1.0f > dist)
            dist = 1.0f;
        if (speed > dist)
            speed = dist;
    }
    f32 gd = (f32)((x87)fabs(-10.0) * dist);
    f32 speed2 = speed * speed;
    f32 height = (f32)((x87)fabs((double)dy) * 0.01f);
    f32 angle;
    if (thrown && (gd > speed2 || height > 1.0f)) {
        if (height > 1.0f) {
            f32 steep = (f32)((x87)fabs((double)dy) * 0.1f);
            steep = steep > 90.0f ? 90.0f : steep;
            steep = steep * 0.5f;
            if (1.0f > steep)
                steep = 1.0f;
            angle = steep;
            x87 twice = (x87)steep * 0.017453292f;
            twice = twice + twice;
            f32 twiceF = (f32)twice;
            f32 base = (f32)sqrt((double)((x87)gd / (x87)sin((double)twice)));
            if (dy > 0.0f)
                speed = (f32)((x87)sqrt((double)((x87)height / (x87)sin((double)twiceF))) + base);
            else
                speed = (f32)((x87)base - (x87)sqrt((double)((x87)height / (x87)sin((double)twiceF))));
            goto aimed;
        }
        x87 root = sqrt((double)gd);
        speed = (f32)(root + root);
        angle = (f32)(Acos_0004AE43(gd / (speed * speed)) * 0.5f * 57.295776f);
    } else {
        angle = (f32)(Acos_0004AE43(gd / speed2) * 0.5f * 57.295776f);
    }
aimed:
    Mat4 om(actor->m_owner->m_matrix);
    Vec3 dir;
    if (stats->m_aimMode == 0) {
        dir.x = dx;
        dir.y = dy;
        dir.z = dz;
        dir.Normalize_00023E46();
        Mat4 m1;
        Mat4_FromDirection(&dir, &m1);
        Mat4 m2;
        Mat4_FromEuler(&m2, 0.0f, 1.5707964f, 0.0f);
        Mat4 m3;
        Mat4_Multiply3x3(&m2, &m1, &m3);
        dir.x = 0.0f - m3.m[2];
        dir.y = m3.m[6];
        dir.z = m3.m[10];
    }
    Mat4 m2;
    Mat4_FromEuler(&m2, angle * 0.017453292f, 1.5707964f, 0.0f);
    Mat4 rot;
    Mat4_Multiply3x3(&m2, &om, &rot);
    f32 fx, fz;
    if (stats->m_aimMode == 0) {
        fx = 0.0f - dir.x;
        fz = 0.0f - dir.z;
        rot.m[8] = fx;
        rot.m[10] = fz;
    } else {
        fz = rot.m[10];
        fx = rot.m[8];
    }
    f32 fy = rot.m[9];
    Vec3 velocity;
    velocity.x = 0.0f - fx * speed;
    velocity.y = 0.0f - fy * speed;
    velocity.z = 0.0f - fz * speed;
    actor->m_grenade->m_velocity.z = velocity.z;
    actor->m_grenade->m_velocity.x = velocity.x;
    actor->m_grenade->m_velocity.y = velocity.y;
    actor->m_grenade->m_target = target;
    Mat4 am(actor->m_matrix);
    Vec3 rotated;
    am.RotateVector(&offset, &rotated);
    am.m[12] = am.m[12] + offset.x;
    am.m[13] = am.m[13] + offset.y;
    am.m[14] = am.m[14] + offset.z;
    Mat4 hm = GameToHavokMatrix_0010A81F(&am);
    hkVector4 hpos;
    hpos.m_quad = (hkQuadReal){hm.m[12], hm.m[13], hm.m[14], 0.0f};
    info.m_position = hpos;
    SX2ActorBody* body = new SX2ActorBody(&info);
    body->m_AC = 1;
    actor->m_body = body;
    hkGrenadeBody_001BEBD0(body);
    shape->removeReference();
    hkTransform t;
    hkTransform_set4x4ColumnMajor_001B6780(&t, &hm);
    ((hkRigidBodyPhysicsView*)body)->SetTransform(t);
    hkVector4 v4;
    v4.m_quad = (hkQuadReal){velocity.x, velocity.y, velocity.z, 0.0f};
    body->setLinearVelocity(v4);
    Vec3 spin;
    spin.x = stats->m_spin;
    spin.y = 0.0f;
    spin.z = 0.0f;
    rot.RotateVector(&spin, &spin);
    hkVector4 s4;
    s4.m_quad = (hkQuadReal){spin.x, spin.y, spin.z, 0.0f};
    body->setAngularVelocity(s4);
    hkArrayPushBack<SX2RigidBody*>(m_2C, body);
    body->m_actor = (SX2ActorPhysicsView*)actor;
    body->m_offset = offset;
    hkEntity_addCollisionListener_001A6440(body, m_contacts);
    hkEntity_addActivationListener_001A6400(body, m_activationListener);
    body->m_C4 = (u32)m_D4.AddTailValue(body, "actorBodies");
    m_28++;
}

// A thrown object with a box body (WeaponStats.cpp calls it AddBullet; name
// hypothesis): as the grenade (0x001075F7) but a box from the model's size
// (x / y swapped, mass from the box), motion type 4, friction-like factors 0.8
// / 0.4, an AI thrower aims 100 units higher, and weapon 0xF9 skips the steep
// angle limits and keeps the target's height in aim mode 0.
// PON_FIXTURE thrw: poke=0x40000244:0x40800000 poke=0x4080002C:{0xF9|3} poke=0x40200100:{20|5|40|1|0}
// PON_FIXTURE thrw: poke=0x40400010:{0x43480000|0xC4FA0000|0x41200000|0x447A0000} deref=0x001BDA80:0:16
// 0x001085EC cannot run (as in the grenade): height > 1 means |dy| > 100, so the
// limited angle min(|dy| / 10, 90) / 2 is above 5 and never below 1.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void use=gren,thrw seeds=192 dead=0x001085EC-0x001085F1
// PON_TEST: stub=0x00105C18:0x40810100
PON_FUNC(0x00108143) void SX2Physics::AddThrownObjectBody(SX2GrenadeActor* actor, SX2ProjectileModel* model,
                                                          SX2GrenadeStats* stats) {
    if (m_28 >= 0x80)
        RemoveOldestProjectile();
    f32 mass = 10.0f;
    if (stats->m_mass != 0.0f)
        mass = stats->m_mass;
    hkVector4 in;
    in.m_quad = (hkQuadReal){model->m_size[0], model->m_size[1], model->m_size[2], 0.0f};
    hkVector4 ext;
    GameToHavokPoint(&ext, &in);
    ext.m_quad[0] = (f32)fabs(ext.m_quad[0]);
    ext.m_quad[1] = (f32)fabs(ext.m_quad[1]);
    ext.m_quad[2] = (f32)fabs(ext.m_quad[2]);
    Vec3 offset;
    offset.y = ext.m_quad[1];
    in.m_quad = (hkQuadReal){ext.m_quad[1], ext.m_quad[0], ext.m_quad[2], 0.0f};
    offset.x = 0.0f;
    offset.z = 0.0f;
    hkShape* shape = GetBoxOrCapsuleShape(&in, 1);
    hkMassProperties props;
    props.m_volume = 0.0f;
    props.m_mass = 0.0f;
    props.m_centerOfMass.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    props.m_inertia[0].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    props.m_inertia[1].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    props.m_inertia[2].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    ext.m_quad = (hkQuadReal){0.5f, 0.5f, 0.5f, 0.5f} * ext.m_quad;
    hkInertiaTensorComputer_computeBoxVolumeMassProperties_001BDA80(&ext, mass, &props);
    hkRigidBodyCinfo info;
    info.m_inertia[0] = props.m_inertia[0];
    info.m_inertia[1] = props.m_inertia[1];
    info.m_inertia[2] = props.m_inertia[2];
    info.m_shape = shape;
    bool thrown = stats->m_thrown != 0;
    f32 forward = stats->m_forward * 100.0f;
    info.m_mass = mass;
    info.m_AC = 0.8f;
    info.m_B0 = 0.4f;
    f32 speed = (f32)stats->m_speed;
    Vec3 pos = actor->m_position;
    Vec3 ahead;
    ahead.x = 0.0f;
    ahead.y = 0.0f;
    ahead.z = 0.0f - forward;
    info.m_motionType = 4;
    actor->m_owner->m_matrix.RotateVector(&ahead, &ahead);
    Vec3 target;
    target.x = ahead.x + pos.x;
    target.y = ahead.y + pos.y;
    target.z = ahead.z + pos.z;
    if (thrown) {
        if (actor->m_owner->IsPlayer_000AF083()) {
            SX2GrenadeTarget** slot = &actor->m_owner->m_aimTarget;
            if (slot != NULL && *slot != NULL)
                target = (*slot)->m_position;
        } else {
            SX2GrenadeActor* t = actor->m_owner->m_brain->m_target;
            f32 y;
            if (t != NULL) {
                target.x = t->m_position.x;
                y = t->m_position.y;
                target.z = t->m_position.z;
            } else {
                y = target.y;
            }
            target.y = y + 100.0f;
        }
    }
    f32 dy = target.y - pos.y;
    f32 dz = target.z - pos.z;
    f32 dx = target.x - pos.x;
    f32 horiz2 = dx * dx + dz * dz;
    f32 dist = (f32)((x87)sqrt((double)horiz2) * 0.01f);
    f32 gd = (f32)((x87)fabs(-10.0) * dist);
    f32 speed2 = speed * speed;
    f32 height = (f32)((x87)fabs((double)dy) * 0.01f);
    f32 angle;
    if (thrown && (gd > speed2 || height > 1.0f)) {
        if (height > 1.0f) {
            f32 steep = (f32)((x87)fabs((double)dy) * 0.1f);
            if (((SX2ProjectileWeaponId*)actor)->m_weapon->m_id != 0xF9) {
                steep = steep > 90.0f ? 90.0f : steep;
                steep = steep * 0.5f;
                if (1.0f > steep)
                    steep = 1.0f;
            }
            angle = steep;
            x87 twice = (x87)steep * 0.017453292f;
            twice = twice + twice;
            f32 twiceF = (f32)twice;
            f32 base = (f32)sqrt((double)((x87)gd / (x87)sin((double)twice)));
            if (dy > 0.0f)
                speed = (f32)((x87)sqrt((double)((x87)height / (x87)sin((double)twiceF))) + base);
            else
                speed = (f32)((x87)base - (x87)sqrt((double)((x87)height / (x87)sin((double)twiceF))));
            goto aimed;
        }
        x87 root = sqrt((double)gd);
        speed = (f32)(root + root);
        angle = (f32)(Acos_0004AE43(gd / (speed * speed)) * 0.5f * 57.295776f);
    } else {
        angle = (f32)(Acos_0004AE43(gd / speed2) * 0.5f * 57.295776f);
    }
aimed:
    Mat4 om(actor->m_owner->m_matrix);
    Vec3 dir;
    if (stats->m_aimMode == 0) {
        dir.x = dx;
        dir.y = dy;
        dir.z = dz;
        dir.Normalize_00023E46();
        Mat4 m1;
        Mat4_FromDirection(&dir, &m1);
        Mat4 m2;
        Mat4_FromEuler(&m2, 0.0f, 1.5707964f, 0.0f);
        Mat4 m3;
        Mat4_Multiply3x3(&m2, &m1, &m3);
        dir.x = 0.0f - m3.m[2];
        dir.y = m3.m[6];
        dir.z = m3.m[10];
    }
    Mat4 m2;
    Mat4_FromEuler(&m2, angle * 0.017453292f, 1.5707964f, 0.0f);
    Mat4 rot;
    Mat4_Multiply3x3(&m2, &om, &rot);
    f32 fx, fy, fz;
    if (stats->m_aimMode == 0) {
        fx = 0.0f - dir.x;
        rot.m[8] = fx;
        if (((SX2ProjectileWeaponId*)actor)->m_weapon->m_id == 0xF9) {
            fy = dir.y;
            rot.m[9] = fy;
        } else {
            fy = rot.m[9];
        }
        fz = 0.0f - dir.z;
        rot.m[10] = fz;
    } else {
        fz = rot.m[10];
        fy = rot.m[9];
        fx = rot.m[8];
    }
    Vec3 velocity;
    velocity.x = 0.0f - fx * speed;
    velocity.y = 0.0f - fy * speed;
    velocity.z = 0.0f - fz * speed;
    actor->m_grenade->m_velocity.z = velocity.z;
    actor->m_grenade->m_velocity.x = velocity.x;
    actor->m_grenade->m_velocity.y = velocity.y;
    actor->m_grenade->m_target = target;
    Mat4 am(actor->m_matrix);
    Vec3 rotated;
    am.RotateVector(&offset, &rotated);
    am.m[12] = am.m[12] + offset.x;
    am.m[13] = am.m[13] + offset.y;
    am.m[14] = am.m[14] + offset.z;
    Mat4 hm = GameToHavokMatrix_0010A81F(&am);
    hkVector4 hpos;
    hpos.m_quad = (hkQuadReal){hm.m[12], hm.m[13], hm.m[14], 0.0f};
    info.m_position = hpos;
    SX2ActorBody* body = new SX2ActorBody(&info);
    body->m_AC = 1;
    actor->m_body = body;
    hkTransform t;
    hkTransform_set4x4ColumnMajor_001B6780(&t, &hm);
    ((hkRigidBodyPhysicsView*)body)->SetTransform(t);
    hkArrayPushBack<SX2RigidBody*>(m_2C, body);
    body->m_actor = (SX2ActorPhysicsView*)actor;
    body->m_offset = offset;
    hkEntity_addCollisionListener_001A6440(body, m_contacts);
    hkEntity_addActivationListener_001A6400(body, m_activationListener);
    hkVector4 v4;
    v4.m_quad = (hkQuadReal){velocity.x, velocity.y, velocity.z, 0.0f};
    body->setLinearVelocity(v4);
    Vec3 spin;
    spin.x = stats->m_spin;
    spin.y = 0.0f;
    spin.z = 0.0f;
    rot.RotateVector(&spin, &spin);
    hkVector4 s4;
    s4.m_quad = (hkQuadReal){spin.x, spin.y, spin.z, 0.0f};
    body->setAngularVelocity(s4);
    body->m_C4 = (u32)m_D4.AddTailValue(body, "actorBodies");
    m_28++;
}
