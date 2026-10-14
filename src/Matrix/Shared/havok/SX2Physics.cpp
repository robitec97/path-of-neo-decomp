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

extern "C" double sin(double x);
extern "C" double cos(double x);
extern "C" double fabs(double x);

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
// A local of 0x001065FF: a word and two pointer arrays (name hypothesis).
struct hkShapeArrayLocal {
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
    void SetPosition(const hkVector4& position);            // 0x00102E41 (motion slot 19)
};
struct hkEntityByte40View {
    u8 m_00[0x40];
    u8 m_40;
};

// The motion's slot 19 (+0x4C): sets the position (hypothesis, from 0x00102E41's callers).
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
    virtual void setPosition(const hkVector4& p);            // slot 19 (+0x4C)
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
    u8 m_7C[4];

    void setInWorldSpace(hkRigidBody* bodyA, hkRigidBody* bodyB, const hkVector4& pivot,
                         const hkVector4& twistAxis, const hkVector4& planeAxis);   // 0x00102F0C
    void setPlaneMaxAngularLimit(f32 angle);   // 0x0010314E
    void setPlaneMinAngularLimit(f32 angle);   // 0x00103168
    void setConeAngularLimit(f32 angle);       // 0x00103182
};
PON_SIZE(hkRagdollConstraintCinfo, 0x80);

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

    void setInWorldSpace(hkRigidBody* bodyA, hkRigidBody* bodyB, const hkVector4& pivot,
                         const hkVector4& axis);   // 0x00103A4F
};
PON_SIZE(hkLimitedHingeConstraintCinfo, 0x80);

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
    u8 m_00[0x44];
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
PON_FUNC(0x00102E41) void hkRigidBodyPhysicsView::SetPosition(const hkVector4& position) {
    activateIfInIsland();
    hkBool b;
    if (*IsNotSimulated(&b))
        ((hkMotionSlots*)m_motion)->setPosition(position);
}

// PON_TEST: conv=thiscall args=ptr ret=bool
// PON_TEST: poke=0x4F000100:{1|1|2} poke=0x4F000104:{3|4|3} poke=0x40000100:{1|1|1} poke=0x40000104:{3|3|3}
PON_FUNC(0x00102E6D) bool SX2BodyPair::IsEqual(const SX2BodyPair& other) const {
    return m_a == other.m_a && m_b == other.m_b;
}

// ---- SX2KeyFrameObjHeaderBody ------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr
PON_FUNC(0x00102E88) SX2KeyFrameObjHeaderBody::SX2KeyFrameObjHeaderBody(const void* cinfo, void* header)
    : SX2ObjHeaderBody(cinfo, header) {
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
