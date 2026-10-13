// SX2CharacterController.h - Z:\M3\Code\Matrix\Shared\havok\SX2CharacterController.cpp
// (0x000FC687-0x000FF0B4): the character controller of an actor (a capsule
// phantom moved through the world by penetration resolution), its point
// collectors, and the SX2Physics methods that create / move / delete it.
//
// Class names from RTTI: hkCdPointCollector, SX2AnimatedCollector,
// SX2PhantomLimbCollider, SX2CharacterPhantom, SX2PenetrationPointCollector.
// "SX2CharacterController" (the 0x60-byte object allocated with this file's
// __FILE__) follows the file name (hypothesis). Field and method names are
// descriptive unless noted. Havok library declarations beyond HavokLib.h are
// here: layouts and slots come from this file's code only.
#pragma once
#include "Matrix/Shared/havok/HavokLib.h"
#include "Matrix/Shared/havok/SX2RigidBody.h"
#include "unknown/VectorMath.h"

class SX2CharacterController;
class SX2CharacterRagdoll;

// The game's tracked operator new (SXAlloc.cpp, 0x00046D5B). Declared
// non-throwing: MSVC tests its result before running a constructor.
void* operator new(unsigned int size, const char* file, int line) throw();

// ---- Havok: collision queries ---------------------------------------------------------
// A contact delivered to a point collector: the position (w = signed distance,
// negative when penetrating), the normal, and the two collision bodies (their
// root collidables, reached through m_parent, own the objects).
struct hkCdPoint {
    hkVector4 m_position;            // 0x00 (0x0C: distance)
    hkVector4 m_normal;              // 0x10
    const hkCollidable* m_cdBodyA;   // 0x20
    const hkCollidable* m_cdBodyB;   // 0x24
};
PON_OFFSET(hkCdPoint, m_cdBodyA, 0x20);

// The root collidable of a collision body (the one with the owner).
inline const hkCollidable* hkGetRootCollidable(const hkCollidable* body) {
    while (body->m_parent)
        body = body->m_parent;
    return body;
}

// Point collector interface (RTTI vftable 0x0029EDE4). Not reference counted:
// its operator delete returns sizeof(hkCdPointCollector) bytes to memory class
// 0x1A, also for subclasses that do not declare their own (SX2AnimatedCollector).
class hkCdPointCollector {
public:
    hkCdPointCollector() : m_earlyOutDistance(3.40282346638528859812e+38f) {}
    virtual ~hkCdPointCollector();                       // inline; out-of-line copy 0x000FC6A1
    virtual void addCdPoint(const hkCdPoint& point);     // slot 1 (pure in the original)
    static void operator delete(void* p) {
        g_hkMemory_0037B1A0->deallocateChunk(p, sizeof(hkCdPointCollector), 0x1A);
    }

    f32 m_earlyOutDistance;   // 0x04
};
PON_SIZE(hkCdPointCollector, 8);
// The empty statement keeps clang from skipping the vptr store MSVC makes.
inline __attribute__((used)) hkCdPointCollector::~hkCdPointCollector() {
    ;
}

// The capsule shape (library vftable 0x002B0A00, 0x30 bytes, memory class 0x22).
class hkCapsuleShape : public hkShape {
public:
    HK_DECLARE_ALLOCATOR(0x22)
    hkCapsuleShape(const hkVector4& a, const hkVector4& b, f32 radius);   // 0x00185B00
    u32 m_08;              // 0x08: 0
    f32 m_radius;          // 0x0C
    hkVector4 m_vertexA;   // 0x10 (w = radius)
    hkVector4 m_vertexB;   // 0x20 (w = radius)
};
PON_OFFSET(hkCapsuleShape, m_vertexA, 0x10);

// Construction info of a shape phantom (0x60 bytes): constructor 0x001AD310;
// its destructor is the world-object info's (0x000FB18E), an out-of-line
// wrapper is 0x000FED71.
struct hkShapePhantomCinfo {
    hkShapePhantomCinfo();       // 0x001AD310
    ~hkShapePhantomCinfo();      // 0x000FB18E
    u32 m_00;                    // 0x00: 5 (collision filter info, hypothesis)
    hkShape* m_shape;            // 0x04
    u8 m_08[0x20 - 0x08];
    hkVector4 m_rotation[3];     // 0x20: transform columns
    hkVector4 m_translation;     // 0x50
};
PON_SIZE(hkShapePhantomCinfo, 0x60);

// Shape phantoms: slot 11 collects the penetrations of the phantom's shape.
class hkShapePhantom : public hkPhantom {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_PHANTOM)
    virtual void vf0A();
    virtual void getPenetrations(hkCdPointCollector* collector);   // slot 11 (+0x2C)
    void setPosition_001ACA30(const hkVector4& position);
};
PON_REF(0x001ACA30, &hkShapePhantom::setPosition_001ACA30);

class hkCachingShapePhantom : public hkShapePhantom {
public:
    hkCachingShapePhantom(const hkShapePhantomCinfo* info);   // 0x001AD160
    ~hkCachingShapePhantom();                                 // 0x001AD1A0
    u8 m_80[0xD0 - 0x80];
};

// A pair-type collision function of the world's dispatcher: (collidable A,
// collidable B, collision input, point collector).
typedef void (*hkGetPenetrationsFunc)(const hkCollidable* a, const hkCollidable* b, const void* input,
                                      hkCdPointCollector* collector);

// The parts of hkWorld this file uses (library methods; the dispatcher at 0xC8
// holds the pair functions by shape types at +0x218C, the collision input is
// at 0xCC).
struct hkCollisionDispatcherView {
    u8 m_00[0x218C];
    hkGetPenetrationsFunc m_getPenetrations[32 * 32];   // [typeA * 32 + typeB]
};
struct hkWorldView {
    u8 m_00[0xC8];
    hkCollisionDispatcherView* m_dispatcher;   // 0xC8
    void* m_collisionInput;                    // 0xCC
};
void __thiscall hkWorld_removePhantom_001A8D10(hkWorld* world, hkPhantom* phantom);
PON_REF(0x001A8D10, &hkWorld_removePhantom_001A8D10);
// hkEntity method 0x001A6310 (one word argument; FCFBD passes SX2Physics+0xF4).
void __thiscall hkEntity_Fn_001A6310(hkEntity* entity, u32 a1);
PON_REF(0x001A6310, &hkEntity_Fn_001A6310);
// hkArray growth (library): reserves room for at least one more element.
void hkArray_reserveMore_00184D90(void* array, int elementSize);
PON_REF(0x00184D90, &hkArray_reserveMore_00184D90);

// More of the motion than HavokLib.h declares (slot 28; two vectors read by
// the type 3/4 push of the penetration collector).
class hkMotionEx : public hkMotion {
public:
    virtual void applyAngularImpulse(const hkVector4& impulse);   // slot 28 (+0x70)
    u8 m_60[0x80 - 0x60];
    hkVector4 m_80;
    hkVector4 m_90;
};
PON_OFFSET(hkMotionEx, m_80, 0x80);

// The level's collision mesh (GamePointers +0x1BC -> +0x04): its shape and,
// per shape key, two material tables.
struct SX2LevelMesh {
    hkShape* GetShape_000F584B();     // returns m_2C (folded getter)
    u8 m_00[0x28];
    u32* m_materials;                 // 0x28
    hkShape* m_shape;                 // 0x2C
    u32* m_materials2;                // 0x30
};
PON_REF(0x000F584B, &SX2LevelMesh::GetShape_000F584B);
struct SX2LevelCollisionView {
    u8 m_00[4];
    SX2LevelMesh* m_mesh;             // 0x04
};
struct SX2GamePointersView {
    u8 m_000[0x1BC];
    SX2LevelCollisionView* m_collision;   // 0x1BC (GamePointers::collisionWorld)
};
extern SX2GamePointersView* g_gamePointersView_002EEC54;
PON_REF(0x002EEC54, &g_gamePointersView_002EEC54);

// ---- game classes (other files) ---------------------------------------------------------
// The actor fields used here (SX2Actor; see SX2ActorPhysicsView).
struct SX2CharacterAI;
struct SX2CharacterActor {
    u8 IsPlayer_000AF083();                 // this == GamePointers::playerActor (SG_Material.cpp's name)

    u8 m_000[0x16C];
    struct SX2CharacterBrain* m_brain;      // 0x16C
    void* m_170;                            // 0x170: Move skips the step correction while set in levels of type 4
    u8 m_174[0x178 - 0x174];
    SX2CharacterAI* m_ai;                   // 0x178
    u8 m_17C[0x1AC - 0x17C];
    f32 m_scale;                            // 0x1AC: capsule size factor
    u8 m_1B0[0x468 - 0x1B0];
    SX2CharacterController* m_controller;   // 0x468
    u8 m_46C[0x474 - 0x46C];
    u8 m_474;                               // 0x474
};
PON_REF(0x000AF083, &SX2CharacterActor::IsPlayer_000AF083);
PON_OFFSET(SX2CharacterActor, m_ai, 0x178);
PON_OFFSET(SX2CharacterActor, m_scale, 0x1AC);
PON_OFFSET(SX2CharacterActor, m_controller, 0x468);

struct SX2CharacterBrain5C {
    u8 m_00[0x98];
    s32 m_98;                               // base index into the s16 table 0x002FD2EC (stride 10)
};
struct SX2CharacterBrain {
    u8 m_00[0x5C];
    SX2CharacterBrain5C* m_5C;
};

typedef f32 (*SX2HurtFunc)(s32 type, SX2CharacterAI* ai, s32* amount);
struct SX2CharacterAI {
    void PlayEffect_00080328(s32 id, f32 a, f32 b);   // (0x63B, 20, -180) when it hurts a body (hypothesis)

    u8 m_000[0x40];
    Mat4 m_matrix;        // 0x40: the actor's matrix (row 3 = position, 0x70)
    u8 m_080[0x230 - 0x80];
    f32 m_230;            // 0x230: its sign selects the collector's gravity direction
    u8 m_234[0x250 - 0x234];
    s32 m_250;            // 0x250: -1 = no ragdoll (IsRagdollActive)
    u8 m_254[0x294 - 0x254];
    f32 m_294;            // 0x294: > 1 when the actor hurts what it hits
    u8 m_298[0x2C4 - 0x298];
    Vec3 m_capsuleA;      // 0x2C4: capsule end points in the actor's frame
    Vec3 m_capsuleB;      // 0x2D0
    u8 m_2DC[0x5F0 - 0x2DC];
    SX2HurtFunc m_hurt;   // 0x5F0
};
PON_REF(0x00080328, &SX2CharacterAI::PlayEffect_00080328);
PON_OFFSET(SX2CharacterAI, m_matrix, 0x40);
PON_OFFSET(SX2CharacterAI, m_capsuleA, 0x2C4);
PON_OFFSET(SX2CharacterAI, m_hurt, 0x5F0);

// The fields of SX2Physics used here (SX2RigidBody.h declares the class).
struct SX2PhysicsFields {
    u8 m_00[0x08];
    f32 m_08;                    // 0x08: passed to the ragdoll / controller moves
    u8 m_0C[0x10 - 0x0C];
    hkWorld* m_world;            // 0x10
    hkWorldObject* m_background; // 0x14: the level's static body (checked against)
    u8 m_18[0xF4 - 0x18];
    u32 m_F4;                    // 0xF4: argument of hkEntity 0x001A6310
};
PON_OFFSET(SX2PhysicsFields, m_background, 0x14);
PON_OFFSET(SX2PhysicsFields, m_F4, 0xF4);

// A body of type 8 (SX2RigidBody::m_type; the loaded objects' bodies, hypothesis):
// the fields the collector and the controller use.
struct SX2LoadedObject80 {
    u8 m_00[0x20];
    f32 m_flags;            // 0x20: a float holding flag bits (bit 1 tested)
};
struct SX2LoadedObject {
    u8 m_00[0x80];
    SX2LoadedObject80* m_80;
};
class SX2ObjectBody : public SX2RigidBody {
public:
    u8 m_B4[0xD8 - 0xB4];
    u32 m_touched;          // 0xD8: set while the character pushes it
    u8 m_canBreak;          // 0xDC
    u8 m_DD[3];
    f32 m_breakSpeedSq;     // 0xE0
};
PON_OFFSET(SX2ObjectBody, m_touched, 0xD8);
PON_OFFSET(SX2ObjectBody, m_breakSpeedSq, 0xE0);

// The 0x318-byte ragdoll of a character (constructor 0x0010C084, destructor
// 0x0010B077; SX2CharacterRigidBody's file). Name hypothesis.
class SX2CharacterRagdoll {
public:
    SX2CharacterRagdoll(SX2CharacterActor* actor, SX2Physics* physics);   // 0x0010C084
    ~SX2CharacterRagdoll();                                               // 0x0010B077
    void Deactivate_0010B698();
    void Remove_0010BDDF();
    void Update_0010BE05(f32 a1, s32 a2);

    u8 m_00[0x14];
    u32 m_14;               // 0x14: 0 = not active
    u8 m_18[0x2C - 0x18];
    hkRigidBody* m_root;    // 0x2C
    u8 m_30[0x318 - 0x30];
};
PON_SIZE(SX2CharacterRagdoll, 0x318);
PON_REF(0x0010B698, &SX2CharacterRagdoll::Deactivate_0010B698);
PON_REF(0x0010BDDF, &SX2CharacterRagdoll::Remove_0010BDDF);
PON_REF(0x0010BE05, &SX2CharacterRagdoll::Update_0010BE05);

// ---- this file -------------------------------------------------------------------------
// Collects the velocity of the first animated (keyframed) body it touches.
class SX2AnimatedCollector : public hkCdPointCollector {
public:
    SX2AnimatedCollector();                          // 0x000FC6A8
    ~SX2AnimatedCollector();                         // 0x000FC6A1 (folded)
    void addCdPoint(const hkCdPoint& point) override;   // 0x000FC6BE

    u32 m_normalY;                     // 0x08: the contact normal's y (bit copy)
    u8 m_0C[4];
    hkVector4 m_position;              // 0x10
    hkVector4 m_20;
    hkVector4 m_velocity;              // 0x30: point velocity minus its normal part
    hkVector4 m_normalPart;            // 0x40
    hkWorldObject* m_body;             // 0x50: body of the last contact
};
PON_OFFSET(SX2AnimatedCollector, m_velocity, 0x30);
PON_OFFSET(SX2AnimatedCollector, m_body, 0x50);
PON_SIZE(SX2AnimatedCollector, 0x60);

class SX2PhantomLimbCollider : public hkCdPointCollector {
public:
    SX2PhantomLimbCollider();                        // 0x000FC76F
    ~SX2PhantomLimbCollider();                       // 0x000FC6A1 (folded)
    void addCdPoint(const hkCdPoint& point) override;   // 0x000FC789
    static void operator delete(void* p) {
        g_hkMemory_0037B1A0->deallocateChunk(p, sizeof(SX2PhantomLimbCollider), 0x1A);
    }
    u8 m_08;                           // 0x08: 1
};
PON_SIZE(SX2PhantomLimbCollider, 0xC);

// The result of a controller move (0x38 bytes, copied member-wise by 0x000FC9E3):
// what the penetration collector saw of floors (m_up * normal.y > 0.6068) and
// walls (> -0.707). Materials come from the level mesh's tables for level
// triangles, else from the body (SX2RigidBody slot 21).
struct SX2CharacterMoveResult {
    u8 m_hitWall;           // 0x00
    u8 m_onGround;          // 0x01
    u8 m_02[2];
    u32 m_floorMaterial;    // 0x04: level mesh table +0x28, or the body's
    u32 m_wallMaterial;     // 0x08
    u32 m_floorMaterial2;   // 0x0C: level mesh table +0x30
    u32 m_wallMaterial2;    // 0x10
    Vec3 m_wallNormal;      // 0x14 (game space)
    Vec3 m_floorNormal;     // 0x20 (game space)
    Vec3 m_wallPosition;    // 0x2C (game space)
    SX2CharacterMoveResult& operator=(const SX2CharacterMoveResult& other);   // 0x000FC9E3
};
PON_SIZE(SX2CharacterMoveResult, 0x38);

class SX2PenetrationPointCollector : public hkCdPointCollector {
public:
    SX2PenetrationPointCollector();                     // 0x000FD740
    ~SX2PenetrationPointCollector();                    // 0x000FE41F
    void addCdPoint(const hkCdPoint& point) override;   // 0x000FD7D9
    static void operator delete(void* p) {
        g_hkMemory_0037B1A0->deallocateChunk(p, sizeof(SX2PenetrationPointCollector), 0x1A);
    }
    void Reset(f32 up);              // 0x000FC7C6
    void KeepDeepest();              // 0x000FC839
    void ClearBodies();              // 0x000FE27E: arrays 0x88-0xA0
    void ClearContacts();            // 0x000FE334: arrays 0xAC-0xD0

    u8 m_08[0x10 - 0x08];
    hkVector4 m_animatedVelocity;    // 0x10: velocity of the floor body under the character
    hkVector4 m_deepestNormal;       // 0x20
    hkVector4 m_normal;              // 0x30
    f32 m_speed;                     // 0x40: move length per time (Step)
    u8 m_44[0x50 - 0x44];
    hkVector4 m_displacement;        // 0x50
    u8 m_moving;                     // 0x60: the query is part of a move (Step)
    u8 m_61[3];
    f32 m_prevDepth;                 // 0x64: the previous query's m_maxDepth (scaled when the normal is bent)
    f32 m_maxDepth;                  // 0x68: deepest penetration of this query
    f32 m_prevFloorDepth;            // 0x6C: the previous query's m_floorDepth
    f32 m_floorDepth;                // 0x70: deepest floor contact (-1 after Reset)
    f32 m_floorUp;                   // 0x74: largest m_up * normal.y of the floor contacts
    SX2CharacterMoveResult* m_result;   // 0x78
    u8 m_pushes;                     // 0x7C: bodies of types 3 and 4 are pushed while set
    u8 m_7D[3];
    f32 m_up;                        // 0x80: +1 or -1
    u8 m_hit;                        // 0x84
    u8 m_fastBody;                   // 0x85
    u8 m_86[2];
    hkArray<hkRigidBody*> m_bodies;          // 0x88: dynamic bodies touched
    hkArray<hkVector4> m_bodyPoints;         // 0x94
    hkArray<hkVector4> m_bodyVelocities;     // 0xA0
    hkArray<hkRigidBody*> m_keyframed;       // 0xAC: keyframed bodies touched
    hkArray<hkVector4> m_positions;          // 0xB8
    hkArray<hkVector4> m_velocities;         // 0xC4
    hkArray<hkVector4> m_normals;            // 0xD0
};
PON_OFFSET(SX2PenetrationPointCollector, m_displacement, 0x50);
PON_OFFSET(SX2PenetrationPointCollector, m_result, 0x78);
PON_OFFSET(SX2PenetrationPointCollector, m_bodies, 0x88);
PON_OFFSET(SX2PenetrationPointCollector, m_normals, 0xD0);
PON_SIZE(SX2PenetrationPointCollector, 0xE0);

class SX2CharacterPhantom : public hkCachingShapePhantom {
public:
    SX2CharacterPhantom(const hkShapePhantomCinfo* info);   // 0x000FC864
    ~SX2CharacterPhantom();                                 // 0x000FCB7E
};
PON_SIZE(SX2CharacterPhantom, 0xD0);

class SX2CharacterController {
public:
    SX2CharacterController(SX2CharacterActor* actor, SX2Physics* physics);   // 0x000FEFF0
    ~SX2CharacterController();                                             // 0x000FCBA5

    void Init(const Mat4* matrix);                    // 0x000FED76
    void SetCapsuleTop(f32 extra);                    // 0x000FC929
    void SetPhantomPosition(const Mat4* matrix);      // 0x000FC95D
    void RemovePhantom();                             // 0x000FC99B
    bool IsRagdollIdle();                             // 0x000FC9BB
    x87 SetupCapsule(f32 radius);                     // 0x000FCBD8: a float, returned in ST0
    void SetPositionFromActor();                      // 0x000FCF5A
    void HurtTouchedBodies();                         // 0x000FCFBD
    bool ResolvePenetrations(hkVector4* move, const hkVector4* position, bool moving,
                             const hkVector4* displacement);   // 0x000FD163
    void GetRagdollPosition(Vec3* out);               // 0x000FD6C0
    bool Step(const hkVector4* from, const hkVector4* to, hkVector4* out);   // 0x000FE5A5
    SX2CharacterMoveResult* Move(SX2CharacterMoveResult* result, f32 dt, Mat4* matrix);   // 0x000FE9E3

    u32 m_00;                        // 0x00: not used here
    f32 m_04;                        // 0x04: 0.5
    u8 m_08[0x10 - 0x08];
    hkVector4 m_position;            // 0x10: Havok space
    hkVector4 m_velocity;            // 0x20
    f32 m_30;                        // 0x30: 400
    f32 m_34;                        // 0x34: 0.9
    hkCapsuleShape* m_capsule;       // 0x38
    SX2CharacterPhantom* m_phantom;  // 0x3C
    SX2CharacterRagdoll* m_ragdoll;  // 0x40
    SX2CharacterActor* m_actor;      // 0x44
    SX2Physics* m_physics;           // 0x48
    u8 m_4C[0x60 - 0x4C];            // allocated with 0x60 bytes; not used here
};
PON_OFFSET(SX2CharacterController, m_position, 0x10);
PON_OFFSET(SX2CharacterController, m_capsule, 0x38);
PON_OFFSET(SX2CharacterController, m_physics, 0x48);
PON_SIZE(SX2CharacterController, 0x60);

// Coordinate conversions between the game (centimetres?) and Havok (x/z
// swapped, one axis negated, scaled by 100 / 0.01). They return the vector by
// value (through the result pointer, returned in EAX).
hkVector4* HavokToGamePoint(hkVector4* result, const hkVector4* v);       // 0x000FCA6A
hkVector4* GameToHavokPoint(hkVector4* result, const hkVector4* v);       // 0x000FCABB
hkVector4* HavokToGameDirection(hkVector4* result, const hkVector4* v);   // 0x000FE23F
