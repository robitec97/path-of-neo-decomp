// SX2CharacterRigidBody.cpp - the ragdoll of a character (0x0010A8DB-0x0010CE78).
//
// The file has no __FILE__ string. Its .rdata is Havok's per-file constant
// triple at 0x0029F944 (0x0010A8DB reads its pi), the vftables of
// SX2CharacterRigidBody (0x0029F97C), SX2BlendAnimationJoint (0x0029F9EC, +8
// 0x0029F9D8) and SX2RagDollJoint (0x0029FA30, +8 0x0029FA1C) and the joint
// limit constants; the bone names ("S_RFoot".."S_Root", 0x0029F884-) precede
// the triple. .data: the bone table 0x002D6D50 and the impulse scale
// 0x002D6EA4. The file name follows its first RTTI class (hypothesis).
//
// Also here: out-of-line copies of Havok header code (hkMath::acos, quaternion
// methods, hkRigidBody::setRotation, the ball-and-socket construction info).
#include "Matrix/Shared/havok/SX2CharacterRigidBody.h"
#include "Matrix/Shared/havok/SX2PhysicsLib.h"
#include "Matrix/Shared/havok/SX2RigidBody.h"
#include "Matrix/Shared/havok/SX2Constraints.h"

extern "C" int strcmp(const char* a, const char* b);
extern "C" int _stricmp(const char* a, const char* b);
extern "C" double sqrt(double x);

// ---- library / other files ------------------------------------------------------------------
x87 Fabsf_00023E35(f32 x);       // fabs of a float, returned in ST0
PON_REF(0x00023E35, &Fabsf_00023E35);
x87 Ms_Acosf_00023E24(f32 x);    // acos of a float, returned in ST0
PON_REF(0x00023E24, &Ms_Acosf_00023E24);
x87 Sinf_00027554(f32 x);
PON_REF(0x00027554, &Sinf_00027554);
x87 Cosf_00027543(f32 x);
PON_REF(0x00027543, &Cosf_00027543);
// Out-of-line copies of inline Havok methods in other files (the original calls them).
hkSimdReal* __thiscall hkSimdReal_ctor_000FA325(hkSimdReal* self, f32 x);   // SX2AntiGravityAction.cpp
PON_REF(0x000FA325, &hkSimdReal_ctor_000FA325);
void __thiscall hkRigidBody_setLinearVelocity_000FB6FA(hkRigidBody* body, const hkVector4* v);    // SX2BuoyancyAction.cpp
PON_REF(0x000FB6FA, &hkRigidBody_setLinearVelocity_000FB6FA);
void __thiscall hkRigidBody_setAngularVelocity_000FB70B(hkRigidBody* body, const hkVector4* v);   // SX2BuoyancyAction.cpp
PON_REF(0x000FB70B, &hkRigidBody_setAngularVelocity_000FB70B);
hkTransform* __thiscall hkTransform_Assign_0010188B(hkTransform* self, const hkTransform* other);   // SX2LevitateSystemController.cpp
PON_REF(0x0010188B, &hkTransform_Assign_0010188B);
// Library: the motion type (1 dynamic, 6 keyframed: Havok 2's hkMotion::MotionType values).
void __thiscall hkRigidBody_setMotionType_001AF260(hkRigidBody* body, s32 type);
PON_REF(0x001AF260, &hkRigidBody_setMotionType_001AF260);
struct hkQuaternion;
void __thiscall hkQuaternion_setRotation_001B6BA0(hkQuaternion* q, const hkTransform* rotation);
PON_REF(0x001B6BA0, &hkQuaternion_setRotation_001B6BA0);
// The game matrix of a Havok transform (SX2ActorBody.cpp).
void HavokTransformToMat4(Mat4* out, const hkTransform* transform);   // 0x000FA10A

#define HK_SPLAT(s) __builtin_shufflevector((s).m_real, (s).m_real, 0, 0, 0, 0)
// Storage for an hkSimdReal built by the out-of-line constructor.
struct hkSimdRealSlot {
    hkQuadReal m_real;
};
static inline f32 Bits(u32 v) {
    return __builtin_bit_cast(f32, v);
}

// ---- Havok header code ------------------------------------------------------------------------
struct hkQuaternion {
    hkVector4 m_vec;
    void normalize();                                                    // 0x0010A923
    void setMulInverse(const hkQuaternion& q0, const hkQuaternion& q1);  // 0x0010A9A1: q0 * q1^-1
    x87 getAngle() const;                                                // 0x0010AA8F
    void getAxis(hkVector4& axis) const;                                 // 0x0010AAA7
};

// hkMath::acos: 0 / pi outside [-1, 1] (pi from this file's constant triple).
// PON_TEST: args=float ret=double
// PON_TEST: stub=0x00023E35:f{0.5|1|2|-0.25} stub=0x00023E24:f{1.25|0.5}
PON_FUNC(0x0010A8DB) x87 hkMath_acos(f32 r) {
    if (Fabsf_00023E35(r) >= 1.0) {
        r = r > 0.0f ? 0.0f : 3.14159274f;
        return r;
    }
    return Ms_Acosf_00023E24(r);
}

// hkVector4::normalize4 on the quaternion: one Newton step on rsqrtss of the
// four-lane length.
// PON_TEST: conv=thiscall ret=void
// PON_TEST: poke=0x4F000100:{0x3F800000|0x3F000000|0} poke=0x4F000104:{0x40000000|0xBF000000}
// PON_TEST: poke=0x4F000108:{0|0x3E800000} poke=0x4F00010C:{0x3F800000|0x3F3504F3}
PON_FUNC(0x0010A923) void hkQuaternion::normalize() {
    hkQuadReal v = m_vec.m_quad;
    hkQuadReal sq = v * v;
    f32 len2 = (sq[0] + sq[2]) + (sq[1] + sq[3]);
    f32 r = Rsqrt(len2);
    f32 s = (0.5f * r) * (3.0f - len2 * r * r);
    m_vec.m_quad = (hkQuadReal){s, s, s, s} * v;
}

// this = q0 * q1^-1: xyz = q1 x q0 - w0 q1 + w1 q0 (all four lanes, as SSE),
// then w = q0 . q1 (four lanes).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void execute=0x000FA325
// PON_TEST: poke=0x40000100:{0x3F800000|0x3F000000} poke=0x40000104:{0x40000000|0xBF000000}
// PON_TEST: poke=0x40000108:{0x3E800000|0x40400000} poke=0x4000010C:{0x3F800000|0x3F3504F3}
// PON_TEST: poke=0x40100100:{0x3F000000|0xBF800000} poke=0x40100104:{0x3E800000|0x41200000}
// PON_TEST: poke=0x40100108:{0x40000000|0xBF000000} poke=0x4010010C:{0x3F3504F3|0xBF800000}
PON_FUNC(0x0010A9A1) void hkQuaternion::setMulInverse(const hkQuaternion& q0, const hkQuaternion& q1) {
    hkQuadReal a = q0.m_vec.m_quad;
    hkQuadReal b = q1.m_vec.m_quad;
    hkQuadReal c = HK_SHUF(b, 1, 2, 0, 3) * HK_SHUF(a, 2, 0, 1, 3) - HK_SHUF(b, 2, 0, 1, 3) * HK_SHUF(a, 1, 2, 0, 3);
    m_vec.m_quad = c;
    hkSimdRealSlot s;
    hkSimdReal_ctor_000FA325((hkSimdReal*)&s, 0.0f - q0.m_vec.m_quad[3]);
    c = c + HK_SPLAT(s) * q1.m_vec.m_quad;
    m_vec.m_quad = c;
    hkSimdReal_ctor_000FA325((hkSimdReal*)&s, q1.m_vec.m_quad[3]);
    c = c + HK_SPLAT(s) * q0.m_vec.m_quad;
    m_vec.m_quad = c;
    hkQuadReal p = q0.m_vec.m_quad * q1.m_vec.m_quad;
    m_vec.m_quad[3] = (p[0] + p[2]) + (p[1] + p[3]);
}

// The rotation angle: 2 acos(|w|).
// PON_TEST: conv=thiscall ret=double execute=0x0010A8DB
// PON_TEST: poke=0x4F00010C:{0x3F800000|0x3F3504F3|0xBF000000|0x3F800001}
// PON_TEST: stub=0x00023E35:f{0.5|1|0.70710677|1.0000001} stub=0x00023E24:f{1.0471976|0.7853982}
PON_FUNC(0x0010AA8F) x87 hkQuaternion::getAngle() const {
    x87 a = hkMath_acos((f32)Fabsf_00023E35(m_vec.m_quad[3]));
    return a + a;
}

// The rotation axis: xyz normalized (all four lanes scaled), negated when w < 0.
// PON_TEST: conv=thiscall args=ptr ret=void
// PON_TEST: poke=0x4F000100:{0x3F800000|0x3F000000|0} poke=0x4F000104:{0x40000000|0xBF000000}
// PON_TEST: poke=0x4F000108:{0|0x3E800000} poke=0x4F00010C:{0x3F800000|0xBF3504F3|0x7FC00000}
PON_FUNC(0x0010AAA7) void hkQuaternion::getAxis(hkVector4& axis) const {
    hkQuadReal v = m_vec.m_quad;
    axis.m_quad = v;
    axis.m_quad = Normalized3(v);
    if (0.0f > m_vec.m_quad[3])
        axis.m_quad = -axis.m_quad;
}

// hkRigidBody::setRotation (inline Havok code): motion slot 17 while the body
// is not simulated (see 0x00102E25).
// PON_TEST: conv=thiscall args=ptr ret=void execute=0x00102E25
// PON_TEST: poke=0x4F000140:{0|1|1} poke=0x4F000108:{0|0|0x40000100}
// PON_TEST: poke=0x4F00013C:0x40100100 poke=0x40100100:0x40200100 poke=0x40200144:0x0016F10B
PON_FUNC(0x0010AB4B) void hkRigidBodyPhysicsView::SetRotation(const hkVector4& q) {
    activateIfInIsland();
    hkBool b;
    if (*IsNotSimulated(&b))
        ((hkMotionSlots*)m_motion)->setRotation(q);
}

// A game matrix as a Havok transform.
// PON_TEST: args=ptr,ptr ret=void deref=0x001B6780:0:64
PON_FUNC(0x0010AB77) void GameMatrixToTransform(const Mat4* m, hkTransform* t) {
    Mat4 h = GameToHavokMatrix_0010A81F(m);
    hkTransform_set4x4ColumnMajor_001B6780(t, &h);
}

// ---- joints -----------------------------------------------------------------------------------
// hkBallAndSocketConstraint's construction info (library constructor 0x001AF840).
struct hkBallAndSocketConstraintCinfo {
    hkBallAndSocketConstraintCinfo();   // 0x001AF840
    hkRigidBody* m_bodyA;               // 0x00
    hkRigidBody* m_bodyB;               // 0x04
    u8 m_08[8];
    hkVector4 m_pivotA;                 // 0x10
    hkVector4 m_pivotB;                 // 0x20
    // Havok header code: the pivot in both bodies' spaces.
    void setInWorldSpace(hkRigidBody* bodyA, hkRigidBody* bodyB, const hkVector4& pivot);   // 0x0010AB99
};
PON_SIZE(hkBallAndSocketConstraintCinfo, 0x30);

class hkBallAndSocketConstraint : public hkRigidConstraint {
public:
    hkBallAndSocketConstraint(const hkBallAndSocketConstraintCinfo& cinfo);   // 0x001AF9F0 (library)
    u8 m_0C[0x60 - 0x0C];
};
PON_SIZE(hkBallAndSocketConstraint, 0x60);

// The limits of a bone's joint (0x1C bytes, radians): the cone between min and
// max (centred by rotating the body), twist, plane and the strength. The
// constructors live in SX2JointLimits; the body keeps the plain data.
struct SX2JointLimitsData {
    f32 m_coneMin;      // 0x00
    f32 m_coneMax;      // 0x04
    f32 m_twistMin;     // 0x08
    f32 m_twistMax;     // 0x0C
    f32 m_planeMin;     // 0x10
    f32 m_planeMax;     // 0x14
    f32 m_strength;     // 0x18
};
PON_SIZE(SX2JointLimitsData, 0x1C);
struct SX2JointLimits : public SX2JointLimitsData {
    SX2JointLimits();   // 0x0010ABDA: the defaults
    SX2JointLimits(f32 coneMin, f32 coneMax, f32 twistMin, f32 twistMax, f32 planeMin, f32 planeMax,
                   f32 strength) {
        m_coneMin = coneMin;
        m_coneMax = coneMax;
        m_twistMin = twistMin;
        m_twistMax = twistMax;
        m_planeMin = planeMin;
        m_planeMax = planeMax;
        m_strength = strength;
    }
};
PON_SIZE(SX2JointLimits, 0x1C);

// The body of a ragdoll bone (RTTI SX2CharacterRigidBody, vftable 0x0029F97C,
// 0x130 bytes, body type 2). Slot 7 keeps the largest impulse it is given, slot
// 9 applies it (times the mass; y at least the horizontal length).
class SX2CharacterRigidBody : public SX2RigidBody {
public:
    SX2CharacterRigidBody(const void* cinfo, s32 type, const SX2JointLimits* limits, s32 bodyType, u32 owner,
                          s32 part);         // 0x0010B148
    ~SX2CharacterRigidBody();                // 0x0010B27A
    void vf05() override;                    // 0x00023ECD (empty, folded)
    void vf07(s32 impulse, s32 b) override;  // 0x0010B1CC
    void vf09(s32 a) override;               // 0x0010B285
    SX2ActorPhysicsView* GetActor() override;    // 0x000187A3: NULL (folded)
    void* GetLoadedObject() override;            // 0x000187A3: NULL (folded)
    s32 vf13() override;                     // 0x0010B1BE: m_owner
    s32 vf14() override;                     // 0x0010B1C5: m_part

    hkConstraint* m_constraint;     // 0xB4: the joint to the parent bone's body
    u8 m_B8[0xC0 - 0xB8];
    hkVector4 m_impulse;            // 0xC0
    f32 m_D0;                       // 0xD0: the body centre's offset along the bone (z), game units
    SX2JointLimitsData m_limits;    // 0xD4
    s32 m_bodyType;                 // 0xF0: m_type again when the ragdoll is simulated
    u8 m_F4[0x100 - 0xF4];
    hkVector4 m_velocity;           // 0x100: the last driven velocities
    hkVector4 m_angularVelocity;    // 0x110
    u32 m_owner;                    // 0x120: the actor's model +0x44
    s32 m_part;                     // 0x124: the bone's type in the bone table
    u8 m_128[0x130 - 0x128];
};
PON_OFFSET(SX2CharacterRigidBody, m_impulse, 0xC0);
PON_OFFSET(SX2CharacterRigidBody, m_limits, 0xD4);
PON_OFFSET(SX2CharacterRigidBody, m_velocity, 0x100);
PON_OFFSET(SX2CharacterRigidBody, m_part, 0x124);
PON_SIZE(SX2CharacterRigidBody, 0x130);

struct SX2BlendAnimationJointCinfo : public hkBallAndSocketConstraintCinfo {
    SX2BlendAnimationJointCinfo(hkRigidBody* bodyA, hkRigidBody* bodyB, const hkVector4& pivot);   // 0x0010AC2F
};

// The joint while the ragdoll follows the animation (RTTI SX2BlendAnimationJoint,
// 0x60 bytes): a ball and socket at the bone's start.
class SX2BlendAnimationJoint : public hkBallAndSocketConstraint {
public:
    SX2BlendAnimationJoint(SX2CharacterRigidBody* bodyA, hkRigidBody* bodyB, const hkVector4& pivot);   // 0x0010B337
    ~SX2BlendAnimationJoint();   // 0x0010B3C0
};
PON_SIZE(SX2BlendAnimationJoint, 0x60);

struct SX2RagDollJointCinfo : public hkRagdollConstraintCinfo {
    SX2RagDollJointCinfo(SX2CharacterRigidBody* bodyA, hkRigidBody* bodyB, const hkVector4& pivot);   // 0x0010B3D2
};

// The joint of a simulated ragdoll (RTTI SX2RagDollJoint, 0xE0 bytes): a ragdoll
// constraint with the body's limits.
class SX2RagDollJoint : public hkRagdollConstraint {
public:
    SX2RagDollJoint(SX2CharacterRigidBody* bodyA, hkRigidBody* bodyB, const hkVector4& pivot);   // 0x0010B5F7
    ~SX2RagDollJoint();   // 0x0010B686
};
PON_SIZE(SX2RagDollJoint, 0xE0);

// ---- the character fields the ragdoll uses (views; hypotheses) ------------------------------
struct SX2RagdollSkeleton {
    s32 m_count;                    // 0x00
    u8 m_04[0x14 - 0x04];
    SX2SkeletonBone m_bones[1];     // 0x14
};
struct SX2RagdollAI {
    u8 m_000[0x250];
    s32 m_250;                      // 0x250: negative while the actor is down (impulses apply)
    u8 m_254[0x5F8 - 0x254];
    u8 m_5F8;                       // 0x5F8: bit 7 set while the ragdoll moves the bones
    u8 m_5F9[0x6EC - 0x5F9];
    SX2RagdollSkeleton* m_skeleton; // 0x6EC
};
struct SX2RagdollPoseData {
    u8 m_00[0x20];
    const Vec3* m_positions;        // 0x20: bone positions (game space)
};
struct SX2RagdollPose {
    u8 m_00[0x40];
    SX2RagdollPoseData* m_40;
};
struct SX2RagdollModel {
    u8 m_00[0x44];
    u32 m_44;                       // 0x44: given to the bodies (slot 19)
    SX2RagdollPose* m_48;           // 0x48
};
struct SX2RagdollActor {
    u8 m_000[0x40];
    Mat4 m_matrix;                  // 0x40
    u8 m_080[0xCC - 0x80];
    Vec3 m_position;                // 0xCC
    u8 m_0D8[0x114 - 0xD8];
    f32 m_impulse[3];               // 0x114: a pending hit (cleared once applied)
    u8 m_120[0x144 - 0x120];
    SX2RagdollModel* m_model;       // 0x144
    u8 m_148[0x178 - 0x148];
    SX2RagdollAI* m_ai;             // 0x178
};
PON_OFFSET(SX2RagdollActor, m_model, 0x144);
PON_OFFSET(SX2RagdollActor, m_ai, 0x178);
static inline SX2RagdollActor* ActorOf(const SX2CharacterRagdoll* ragdoll) {
    return (SX2RagdollActor*)ragdoll->m_actor;
}

// The bones that get bodies: the type selects the body's size, mass and joint
// limits; the end bone gives the length (S_Head has none).
struct SX2RagdollBoneDef {
    s32 m_type;
    const char* m_name;
    const char* m_endName;
};
PON_DATA(0x002D6D50) SX2RagdollBoneDef g_ragdollBones[16] = {
    {0, "S_Root", "S_Pelvis"},       {1, "S_LThigh", "S_LKnee"},      {2, "S_LKnee", "S_LFoot"},
    {3, "S_Pelvis", "S_Stomach"},    {4, "S_Stomach", "S_Chest"},     {5, "S_Chest", "S_Neck"},
    {6, "S_LShoulder", "S_LUpperArm"}, {7, "S_LUpperArm", "S_LElbow"}, {8, "S_LElbow", "S_LHand"},
    {9, "S_RShoulder", "S_RUpperArm"}, {10, "S_RUpperArm", "S_RElbow"}, {11, "S_RElbow", "S_RHand"},
    {12, "S_Neck", "S_Head"},        {13, "S_RThigh", "S_RKnee"},     {14, "S_RKnee", "S_RFoot"},
    {15, "S_Head", 0},
};
// The scale of a pending hit when the simulated ragdoll takes it over.
PON_DATA(0x002D6EA4) f32 g_ragdollImpulseScale = 1000000.0f;

// ---- out-of-line construction-info code ------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void
// PON_TEST: poke=0x4000013C:0x40300100 poke=0x4010013C:0x40400100
// PON_TEST: deref=0x001B6A20:1:64 deref=0x001B6A20:2:16
PON_FUNC(0x0010AB99) void hkBallAndSocketConstraintCinfo::setInWorldSpace(hkRigidBody* bodyA, hkRigidBody* bodyB,
                                                                          const hkVector4& pivot) {
    m_bodyA = bodyA;
    m_bodyB = bodyB;
    hkVector4_setTransformedInversePos_001B6A20(&m_pivotA, &MotionOf(bodyA)->m_transform, &pivot);
    hkVector4_setTransformedInversePos_001B6A20(&m_pivotB, &MotionOf(bodyB)->m_transform, &pivot);
}

// The default limits: cone +-10 degrees, twist -5 / -5, plane +-20, strength 7.5.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0010ABDA) SX2JointLimits::SX2JointLimits() {
    m_coneMin = Bits(0xBE32B8DD);
    m_coneMax = Bits(0x3E32B8DD);
    m_twistMin = Bits(0xBDB2B8DD);
    m_twistMax = Bits(0xBDB2B8DD);
    m_planeMin = Bits(0xBEB2B8DD);
    m_planeMax = Bits(0x3EB2B8DD);
    m_strength = 7.5f;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr
PON_FUNC(0x0010AC2F) SX2BlendAnimationJointCinfo::SX2BlendAnimationJointCinfo(hkRigidBody* bodyA, hkRigidBody* bodyB,
                                                                              const hkVector4& pivot) {
    setInWorldSpace(bodyA, bodyB, pivot);
}

// ---- the ragdoll tree ------------------------------------------------------------------------
// Takes the bodies out of the world: first the joints (only of bones whose
// parent has a body), then the bodies.
// A tree of three nodes: the root (this, index 0), A (0x40100100, index 1) and
// B (0x40200100, index 2) under it; bodies 0x40000100 (root), 0x40300100 or
// 0x40C00100 (A), 0x40400100 (B); joints 0x40600100 / 0x40700100 / 0x40800100.
// PON_FIXTURE tree: poke=0x4F000100:0 poke=0x4F000108:{0x40100100|0} poke=0x4F00010C:0 poke=0x4F000110:0
// PON_FIXTURE tree: poke=0x4F000114:{0x40000100|0} poke=0x40100100:1 poke=0x40100108:0 poke=0x4010010C:0x4F000100
// PON_FIXTURE tree: poke=0x40100110:{0x40200100|0} poke=0x40100114:{0x40300100|0x40C00100} poke=0x40200100:2
// PON_FIXTURE tree: poke=0x40200108:0 poke=0x4020010C:0x4F000100 poke=0x40200110:0 poke=0x40200114:{0|0x40400100}
// PON_FIXTURE tree: poke=0x403001B4:{0x40600100|0} poke=0x404001B4:{0x40700100|0} poke=0x400001B4:0x40800100
// PON_FIXTURE tree: poke=0x40C001B4:0x40600100
// PON_TEST: conv=thiscall ret=void use=tree
// PON_TEST: poke=0x40000108:0x40500100 poke=0x40300108:0x40500100 poke=0x40400108:{0|0x40500100}
// PON_TEST: poke=0x40C00108:0x40500100
PON_FUNC(0x0010AC51) void SX2RagdollNode::RemoveFromWorld() {
    SX2RagdollNode* stack[32];
    s32 n = 0;
    stack[n++] = this;
    do {
        SX2RagdollNode* node = stack[--n];
        SX2CharacterRigidBody* body = node->m_body;
        if (body != NULL && node->m_parent != NULL && node->m_parent->m_body != NULL && body->m_constraint != NULL) {
            hkBool r;
            hkWorld_removeConstraint_001A7010(body->m_world, &r, (hkConstraintPhysicsView*)body->m_constraint);
        }
        for (SX2RagdollNode* c = node->m_child; c != NULL; c = c->m_next)
            stack[n++] = c;
    } while (n != 0);
    stack[n++] = this;
    do {
        SX2RagdollNode* node = stack[--n];
        SX2CharacterRigidBody* body = node->m_body;
        if (body != NULL) {
            hkBool r;
            hkWorld_removeEntity_001A9F30(body->m_world, &r, body);
        }
        for (SX2RagdollNode* c = node->m_child; c != NULL; c = c->m_next)
            stack[n++] = c;
    } while (n != 0);
}

// The skeleton bone of a name (case-insensitive), NULL if none.
// (Names: "S_Neck" 0x0029F8F8, "S_Chest" 0x0029F900, "S_Pelvis" 0x0029F930,
// "S_Root" 0x0029F93C; "s_neck" in the arena.)
// PON_TEST: conv=thiscall args={0x0029F8F8|0x0029F900|0x0029F93C|0x0029F930} ret=ptr execute=0x001FC68A
// PON_TEST: poke=0x4F000100:0x40100100 poke=0x40100278:0x40200100 poke=0x402007EC:0x40300100
// PON_TEST: poke=0x40300100:{0|1|3|3} poke=0x40300114:{0x0029F93C|0x0029F930} poke=0x40300190:0x0029F900
// PON_TEST: poke=0x4030020C:0x40500100 poke=0x40500100:0x656E5F73 poke=0x40500104:0x00006B63
PON_FUNC(0x0010ACF5) const SX2SkeletonBone* SX2CharacterRagdoll::FindBone(const char* name) {
    SX2RagdollSkeleton* skeleton = ActorOf(this)->m_ai->m_skeleton;
    s32 count = skeleton->m_count;
    const SX2SkeletonBone* bone = skeleton->m_bones;
    for (s32 i = 0; i < count; i++, bone++) {
        if (_stricmp(bone->m_name, name) == 0)
            return bone;
    }
    return NULL;
}

// The game matrix of a bone: its rotation and the pose's position.
// PON_FIXTURE bones: poke=0x4F000100:0x40500100 poke=0x40500278:0x40600100 poke=0x406007EC:0x40700100
// PON_FIXTURE bones: poke=0x40500244:0x40800100 poke=0x40800148:0x40900100 poke=0x40900140:0x40A00100
// PON_FIXTURE bones: poke=0x40A00120:0x40B00100 poke=0x40B00100:{0x3F800000|0x41200000} poke=0x40B00104:0x40000000
// PON_FIXTURE bones: poke=0x40B00108:0xC0400000 poke=0x40B0010C:0x42C80000 poke=0x40B00110:{0x3F000000|0xC2480000}
// PON_FIXTURE bones: poke=0x40B00114:0x41A00000 poke=0x40B00118:0x3E800000 poke=0x40B0011C:0x40A00000
// PON_FIXTURE bones: poke=0x40B00120:0x447A0000
// PON_TEST: conv=thiscall args=ptr,{0x40700114|0x40700190|0x4070020C} ret=ptr use=bones execute=0x0011012B
PON_FUNC(0x0010AD39) Mat4 SX2CharacterRagdoll::GetBoneMatrix(const SX2SkeletonBone* bone) {
    SX2RagdollActor* actor = ActorOf(this);
    s32 index = ((s32)((const u8*)bone - (const u8*)actor->m_ai->m_skeleton) - 0x14) / 0x7C;
    SX2RagdollPoseData* pose = actor->m_model->m_48->m_40;
    Mat4 m;
    m.m[0] = bone->m_rotation[0];
    m.m[1] = bone->m_rotation[1];
    m.m[2] = bone->m_rotation[2];
    m.m[3] = 0.0f;
    m.m[4] = bone->m_rotation[3];
    m.m[5] = bone->m_rotation[4];
    m.m[6] = bone->m_rotation[5];
    m.m[7] = 0.0f;
    m.m[8] = bone->m_rotation[6];
    m.m[9] = bone->m_rotation[7];
    m.m[10] = bone->m_rotation[8];
    m.m[11] = 0.0f;
    m.m[12] = pose->m_positions[index].x;
    m.m[13] = pose->m_positions[index].y;
    m.m[14] = pose->m_positions[index].z;
    m.m[15] = 1.0f;
    return Mat4(m);
}

// The matrix of bone a at the middle between the two bones.
// PON_TEST: conv=thiscall args=ptr,{0x40700114|0x40700190},{0x40700190|0x4070020C} ret=ptr use=bones
// PON_TEST: execute=0x0011012B execute=0x0010AD39
PON_FUNC(0x0010AE26) Mat4 SX2CharacterRagdoll::GetMidMatrix(const SX2SkeletonBone* a, const SX2SkeletonBone* b) {
    Mat4 ma = GetBoneMatrix(a);
    Mat4 mb = GetBoneMatrix(b);
    ma.m[12] = (ma.m[12] + mb.m[12]) * 0.5f;
    ma.m[13] = (ma.m[13] + mb.m[13]) * 0.5f;
    ma.m[14] = (ma.m[14] + mb.m[14]) * 0.5f;
    return Mat4(ma);
}

// The distance from bone a to bone b along a's z axis.
// PON_TEST: conv=thiscall args={0x40700114|0x40700190},{0x40700190|0x4070020C} ret=float use=bones
// PON_TEST: execute=0x0011012B execute=0x0010AD39 execute=0x00111763
PON_FUNC(0x0010AEA1) f32 SX2CharacterRagdoll::GetBoneLength(const SX2SkeletonBone* a, const SX2SkeletonBone* b) {
    Mat4 ma = GetBoneMatrix(a);
    Mat4 mb = GetBoneMatrix(b);
    Vec3 d;
    d.x = mb.m[12] - ma.m[12];
    d.y = mb.m[13] - ma.m[13];
    d.z = mb.m[14] - ma.m[14];
    Vec3 out;
    Mat4_InvRotateVector(&d, &out, &ma);
    return out.z;
}

// Puts the bodies into the world at the pose (keyframed, with their last
// driven velocities), then the joints of bones whose parent has a body.
// The pose: three matrices at 0x40900100 (index 0, 1, 2).
// PON_FIXTURE pose: poke=0x40900120:{0x3F800000|0} poke=0x40900124:{0|0x3F000000} poke=0x40900128:0x3F800000
// PON_FIXTURE pose: poke=0x40900130:{0x41200000|0xC2C80000} poke=0x40900134:0x42480000 poke=0x40900138:0x3F800000
// PON_FIXTURE pose: poke=0x40900160:0x3F800000 poke=0x40900164:0x3F800000 poke=0x40900168:0
// PON_FIXTURE pose: poke=0x40900170:0x40A00000 poke=0x40900174:0xC1200000 poke=0x40900178:0x42C80000
// PON_FIXTURE pose: poke=0x409001A0:0 poke=0x409001A4:0xBF800000 poke=0x409001A8:0x3F800000
// PON_FIXTURE pose: poke=0x409001B0:0x3F800000 poke=0x409001B4:0x3F800000 poke=0x409001B8:0x3F800000
// PON_FIXTURE pose: poke=0x400001D0:{0x40A00000|0} poke=0x403001D0:0x41200000 poke=0x40C001D0:0xC0A00000
// PON_FIXTURE pose: poke=0x404001D0:0xBF800000
// PON_TEST: conv=thiscall args=0x41000100,0x41100100 ret=void use=tree,pose
// PON_TEST: poke=0x41000110:0x40500100 poke=0x41100110:0x40900100
// PON_TEST: execute=0x0011012B execute=0x0010AB77 deref=0x0010AB77:0:64 deref=0x00102E41:0:64
PON_FUNC(0x0010AF13) void SX2RagdollNode::AddToWorld(SX2Physics* physics, SX2CharacterRagdoll* ragdoll) {
    hkWorld* world = physics->m_world;
    SX2RagdollNode* stack[32];
    s32 n = 0;
    stack[n++] = this;
    do {
        SX2RagdollNode* node = stack[--n];
        if (node->m_body != NULL) {
            hkWorld_addEntity_001A9A10(world, node->m_body);
            Mat4 m(ragdoll->m_matrices[node->m_index]);
            f32* d = &node->m_body->m_D0;
            m.m[12] = *d * m.m[8] + m.m[12];
            m.m[13] = *d * m.m[9] + m.m[13];
            m.m[14] = *d * m.m[10] + m.m[14];
            hkTransform t;
            GameMatrixToTransform(&m, &t);
            hkRigidBody_setMotionType_001AF260(node->m_body, 6);
            ((hkRigidBodyPhysicsView*)node->m_body)->SetTransform(t);
            hkRigidBody_setLinearVelocity_000FB6FA(node->m_body, &node->m_body->m_velocity);
            hkRigidBody_setAngularVelocity_000FB70B(node->m_body, &node->m_body->m_angularVelocity);
        }
        for (SX2RagdollNode* c = node->m_child; c != NULL; c = c->m_next)
            stack[n++] = c;
    } while (n != 0);
    stack[n++] = this;
    do {
        SX2RagdollNode* node = stack[--n];
        SX2CharacterRigidBody* body = node->m_body;
        if (body != NULL && node->m_parent != NULL && node->m_parent->m_body != NULL && body->m_constraint != NULL)
            hkWorld_addConstraint_001A78D0(world, (hkConstraintPhysicsView*)body->m_constraint);
        for (SX2RagdollNode* c = node->m_child; c != NULL; c = c->m_next)
            stack[n++] = c;
    } while (n != 0);
}

// Releases the ragdoll: every body gets its own type back, the joints (of
// bones whose parent has a body) and the bodies are released, the bodies
// leaving the world first.
// PON_TEST: conv=thiscall ret=void
// PON_TEST: poke=0x40600106:{1|2} poke=0x40700106:{1|3} poke=0x40000106:{1|2} poke=0x40300106:{1|2}
// PON_TEST: poke=0x40400106:1 poke=0x40C00106:1
// PON_TEST: poke=0x4F000118:0 poke=0x4F000120:{0x40100100|0} poke=0x4F000124:0 poke=0x4F000128:0
// PON_TEST: poke=0x4F00012C:{0x40000100|0} poke=0x40100108:0 poke=0x4010010C:0x4F000118
// PON_TEST: poke=0x40100110:{0x40200100|0} poke=0x40100114:{0x40300100|0x40C00100} poke=0x40200108:0
// PON_TEST: poke=0x4020010C:0x4F000118 poke=0x40200110:0 poke=0x40200114:{0|0x40400100}
// PON_TEST: poke=0x401001F0:7 poke=0x403001F0:3 poke=0x404001F0:4 poke=0x400001F0:3 poke=0x40C001F0:5
// PON_TEST: poke=0x40000108:{0x40500100|0} poke=0x40300108:{0|0x40500100} poke=0x40400108:0x40500100
// PON_TEST: poke=0x40C00108:0x40500100
// PON_TEST: poke=0x403001B4:{0x40600100|0} poke=0x404001B4:{0x40700100|0} poke=0x400001B4:0x40800100
// PON_TEST: poke=0x40C001B4:0x40600100 poke=0x40600100:0x4E100000 poke=0x40700100:0x4E100000
// PON_TEST: poke=0x40000100:0x4E100000 poke=0x40300100:0x4E100000 poke=0x40400100:0x4E100000
// PON_TEST: poke=0x40C00100:0x4E100000 poke=0x4E100000:0x0016F10B
PON_FUNC(0x0010B077) SX2CharacterRagdoll::~SX2CharacterRagdoll() {
    SX2RagdollNode* stack[32];
    s32 n = 0;
    stack[n++] = &m_nodes[0];
    do {
        SX2RagdollNode* node = stack[--n];
        if (node->m_body != NULL) {
            node->m_body->m_type = node->m_body->m_bodyType;
            if (node->m_parent != NULL && node->m_parent->m_body != NULL) {
                hkConstraint* c = node->m_body->m_constraint;
                if (c != NULL)
                    c->removeReference();
            }
        }
        for (SX2RagdollNode* c = node->m_child; c != NULL; c = c->m_next)
            stack[n++] = c;
    } while (n != 0);
    stack[n++] = &m_nodes[0];
    do {
        SX2RagdollNode* node = stack[--n];
        SX2CharacterRigidBody* body = node->m_body;
        if (body != NULL) {
            if (body->m_world != NULL) {
                hkBool r;
                hkWorld_removeEntity_001A9F30(body->m_world, &r, body);
            }
            node->m_body->removeReference();
        }
        for (SX2RagdollNode* c = node->m_child; c != NULL; c = c->m_next)
            stack[n++] = c;
    } while (n != 0);
}

// ---- SX2CharacterRigidBody ------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,{2|7},ptr,{3|4},int,{0|5} ret=ptr
PON_FUNC(0x0010B148) SX2CharacterRigidBody::SX2CharacterRigidBody(const void* cinfo, s32 type,
                                                                  const SX2JointLimits* limits, s32 bodyType,
                                                                  u32 owner, s32 part)
    : SX2RigidBody(cinfo, type) {
    m_impulse.m_quad[0] = 0.0f;
    m_impulse.m_quad[1] = 0.0f;
    m_impulse.m_quad[2] = 0.0f;
    m_impulse.m_quad[3] = 0.0f;
    m_limits = *limits;
    m_constraint = NULL;
    m_bodyType = bodyType;
    m_owner = owner;
    m_part = part;
    m_D0 = 0.0f;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x0010B1BE) s32 SX2CharacterRigidBody::vf13() {
    return m_owner;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x0010B1C5) s32 SX2CharacterRigidBody::vf14() {
    return m_part;
}

// Keeps the impulse whose xyz length is larger.
// PON_TEST: conv=thiscall args=ptr,int ret=void
// PON_TEST: poke=0x40000100:{0x3F800000|0x41200000|0} poke=0x40000104:{0x40000000|0xC0000000}
// PON_TEST: poke=0x40000108:{0|0x3F800000} poke=0x4000010C:{0x7FC00000|0x3F800000}
// PON_TEST: poke=0x4F0001C0:{0x40400000|0|0xC1000000} poke=0x4F0001C4:{0|0x3F000000} poke=0x4F0001C8:{0x40000000|0}
PON_FUNC(0x0010B1CC) void SX2CharacterRigidBody::vf07(s32 impulse, s32 b) {
    const hkVector4* v = (const hkVector4*)impulse;
    hkQuadReal q = v->m_quad;
    hkQuadReal sa = q * q;
    f32 la = sa[2] + (sa[1] + sa[0]);
    hkQuadReal sb = m_impulse.m_quad * m_impulse.m_quad;
    f32 lb = sb[2] + (sb[1] + sb[0]);
    if (la > lb)
        m_impulse.m_quad = q;
}

// The empty statement keeps clang's vftable store (MSVC stores it too).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0010B27A) SX2CharacterRigidBody::~SX2CharacterRigidBody() {
    ;
}

// Applies the kept impulse times the mass (y raised to the horizontal length
// when that is larger) and clears it.
// PON_TEST: conv=thiscall args=int ret=void execute=0x000FA368 execute=0x000FA33E
// PON_TEST: poke=0x4F0001C0:{0x40400000|0|0xC1000000} poke=0x4F0001C4:{0|0x40C00000|0xC0000000}
// PON_TEST: poke=0x4F0001C8:{0x40800000|0} poke=0x4F00013C:0x40100100 poke=0x4010012C:{0x3DCCCCCD|0}
// PON_TEST: poke=0x40100100:0x4E100000 poke=0x4E10005C:0x0016F10B stub=0x001F91A8:f{5|2.5|0}
// PON_TEST: deref=0x0016F10B:0:16
PON_FUNC(0x0010B285) void SX2CharacterRigidBody::vf09(s32 a) {
    f32 h = (f32)sqrt((double)(m_impulse.m_quad[0] * m_impulse.m_quad[0] + m_impulse.m_quad[2] * m_impulse.m_quad[2]));
    if (h > m_impulse.m_quad[1])
        m_impulse.m_quad[1] = h;
    x87 mass = getMass();
    m_impulse.m_quad[0] = (f32)(mass * m_impulse.m_quad[0]);
    m_impulse.m_quad[1] = (f32)(mass * m_impulse.m_quad[1]);
    m_impulse.m_quad[2] = (f32)(mass * m_impulse.m_quad[2]);
    activateIfInIsland();
    m_motion->applyLinearImpulse(m_impulse);
    m_impulse.m_quad[0] = 0.0f;
    m_impulse.m_quad[1] = 0.0f;
    m_impulse.m_quad[2] = 0.0f;
    m_impulse.m_quad[3] = 0.0f;
}

// ---- the joints -------------------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr execute=0x0010AC2F execute=0x0010AB99
// PON_TEST: poke=0x4000013C:0x40300100 poke=0x4010013C:0x40400100 deref=0x001AF9F0:0:48
PON_FUNC(0x0010B337) SX2BlendAnimationJoint::SX2BlendAnimationJoint(SX2CharacterRigidBody* bodyA, hkRigidBody* bodyB,
                                                                    const hkVector4& pivot)
    : hkBallAndSocketConstraint(SX2BlendAnimationJointCinfo(bodyA, bodyB, pivot)) {
    bodyA->m_constraint = this;
}

// The deleting destructor seen from the hkEntityListener part (+8, slot 0 of the
// vftable 0x0029F9D8): MSVC's adjustor thunk `??_ESX2BlendAnimationJoint@@W7AEPAXI@Z`,
// `sub ecx, 8` and a jump to the deleting destructor 0x0010B395. Written out for
// the port, where clang's own thunk is not emitted as a function (added
// 2026-11-01 with src/unknown/StaticInitializers.cpp; the generated row of this
// address in config/generated_functions.d/SX2CharacterRigidBody.tsv is superseded).
void* __thiscall SX2BlendAnimationJoint_DeletingDtor_0010B395(SX2BlendAnimationJoint* joint, u32 flags);
PON_REF(0x0010B395, &SX2BlendAnimationJoint_DeletingDtor_0010B395);
// PON_TEST: conv=thiscall args={0|1} ret=ptr stub=0x0010B395:this
PON_FUNC(0x0010B38D) void* __thiscall SX2BlendAnimationJoint_ListenerDeletingDtor(void* listener, u32 flags) {
    return SX2BlendAnimationJoint_DeletingDtor_0010B395((SX2BlendAnimationJoint*)((u8*)listener - 8), flags);
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0010B3C0) SX2BlendAnimationJoint::~SX2BlendAnimationJoint() {
    ;
}

// The ragdoll joint of a bone: body A is turned (about z) to the middle of its
// cone for the axes, which are taken from its rotation, then put back; the
// limits come from the body (cone half the range, the angles passed as given).
// PON_FIXTURE rdj: poke=0x4000013C:0x40300100 poke=0x403001B0:{0x3F800000|0} poke=0x403001C0:{0x42C80000|0x3F000000}
// PON_FIXTURE rdj: poke=0x40300130:{0|0x3F3504F3} poke=0x40300134:0 poke=0x40300138:{0|0x3F3504F3}
// PON_FIXTURE rdj: poke=0x4030013C:0x3F800000 poke=0x400001D0:{0x41200000|0xC0A00000|0}
// PON_FIXTURE rdj: poke=0x400001D4:{0xBE32B8DD|0xBF1C61C2} poke=0x400001D8:{0x3E32B8DD|0x3F1C61C2|0xBDB2B8DD}
// PON_FIXTURE rdj: poke=0x400001DC:0xBDB2B8DD poke=0x400001E0:0x3DB2B8DD poke=0x400001E4:{0xBEB2B8DD|0}
// PON_FIXTURE rdj: poke=0x400001E8:{0x3EB2B8DD|0x3FB2B8DD} poke=0x400001EC:{0x40F00000|0x42340000}
// PON_FIXTURE rdj: stub=0x00027554:f{0|0.5|-0.25} stub=0x00027543:f{1|0.8660254037844386|0.968}
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr use=rdj execute=0x0010188B execute=0x001017D9
// PON_TEST: execute=0x00110192 execute=0x00110252 execute=0x001B6710 execute=0x001B6780 execute=0x00103875
// PON_TEST: deref=0x00102E41:0:64 deref=0x00102F0C:3:16 deref=0x00102F0C:4:16
PON_FUNC(0x0010B3D2) SX2RagDollJointCinfo::SX2RagDollJointCinfo(SX2CharacterRigidBody* bodyA, hkRigidBody* bodyB,
                                                                const hkVector4& pivot) {
    f32 angle = (f32)(((x87)bodyA->m_limits.m_coneMin + bodyA->m_limits.m_coneMax) * 0.5f);
    hkTransform saved;
    hkTransform_Assign_0010188B(&saved, &MotionOf(bodyA)->m_transform);
    Mat4 rot;
    rot.SetIdentity();
    f32 s = (f32)Sinf_00027554(angle);
    x87 c = Cosf_00027543(angle);
    rot.m[0] = (f32)c;
    rot.m[1] = s;
    rot.m[4] = -s;
    rot.m[5] = (f32)c;
    f32* d = &bodyA->m_D0;
    rot.m[12] = (f32)((c * *d - *d) * 0.01f);
    rot.m[13] = (f32)((x87)s * *d * 0.01f);
    Mat4 cur;
    saved.get4x4ColumnMajor_001B6710(cur.m);
    Mat4 turned;
    turned.SetProduct(&rot, &cur);
    hkTransform t = saved;
    hkTransform_set4x4ColumnMajor_001B6780(&t, &turned);
    ((hkRigidBodyPhysicsView*)bodyA)->SetTransform(t);
    const hkVector4* q = &MotionOf(bodyA)->m_rotation;
    hkVector4Rotate twist;
    twist.m_quad = (hkQuadReal){1.0f, 0.0f, 0.0f, 0.0f};
    twist.setRotatedDir(*q, twist);
    hkVector4Rotate plane;
    plane.m_quad = (hkQuadReal){0.0f, 0.0f, 1.0f, 0.0f};
    plane.setRotatedDir(*q, plane);
    setInWorldSpace(bodyA, bodyB, pivot, twist, plane);
    m_strength = bodyA->m_limits.m_strength;
    setConeAngularLimit((bodyA->m_limits.m_coneMax - bodyA->m_limits.m_coneMin) * 0.5f);
    setPlaneMinAngularLimit(bodyA->m_limits.m_planeMin);
    setPlaneMaxAngularLimit(bodyA->m_limits.m_planeMax);
    m_twistMinAngle = bodyA->m_limits.m_twistMin;
    m_twistMaxAngle = bodyA->m_limits.m_twistMax;
    ((hkRigidBodyPhysicsView*)bodyA)->SetTransform(saved);
}

static inline const void* CinfoAddress(const hkRagdollConstraintCinfo& cinfo) {
    return &cinfo;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr
PON_FUNC(0x0010B5F7) SX2RagDollJoint::SX2RagDollJoint(SX2CharacterRigidBody* bodyA, hkRigidBody* bodyB,
                                                      const hkVector4& pivot)
    : hkRagdollConstraint(CinfoAddress(SX2RagDollJointCinfo(bodyA, bodyB, pivot))) {
    bodyA->m_constraint = this;
}

// The deleting destructor seen from the hkEntityListener part (+8, slot 0 of the
// vftable 0x0029FA1C): the adjustor thunk `??_ESX2RagDollJoint@@W7AEPAXI@Z`
// (`sub ecx, 8`, jump to 0x0010B65B), written out for the port as above.
void* __thiscall SX2RagDollJoint_DeletingDtor_0010B65B(SX2RagDollJoint* joint, u32 flags);
PON_REF(0x0010B65B, &SX2RagDollJoint_DeletingDtor_0010B65B);
// PON_TEST: conv=thiscall args={0|1} ret=ptr stub=0x0010B65B:this
PON_FUNC(0x0010B653) void* __thiscall SX2RagDollJoint_ListenerDeletingDtor(void* listener, u32 flags) {
    return SX2RagDollJoint_DeletingDtor_0010B65B((SX2RagDollJoint*)((u8*)listener - 8), flags);
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0010B686) SX2RagDollJoint::~SX2RagDollJoint() {
    ;
}

// ---- the ragdoll ------------------------------------------------------------------------------
// The bodies and joints leave the world (once).
// PON_TEST: conv=thiscall ret=void poke=0x4F000108:{0|1|2}
PON_FUNC(0x0010B698) void SX2CharacterRagdoll::Deactivate_0010B698() {
    if (m_active == 1) {
        m_active = 0;
        m_nodes[0].RemoveFromWorld();
    }
}

// Drives a body to the pose (hard keyframe): the velocity to reach the position
// in one step and the angular velocity of the rotation still to go (the body's
// rotation is flipped to the target's hemisphere first; none below 0.001 rad).
// The velocities are kept in the body.
// PON_FIXTURE drive: poke=0x4030013C:0x40400100 poke=0x40400100:0x4E100000 poke=0x4E100044:0x0016F10B
// PON_FIXTURE drive: poke=0x4E100050:0x0016F10B poke=0x4E100054:0x0016F10B poke=0x40300140:{0|1} poke=0x40300108:0x40500100
// PON_FIXTURE drive: poke=0x40400170:{0x41200000|0xC0000000} poke=0x40400174:0x3F800000 poke=0x40400178:{0|0x42C80000}
// PON_FIXTURE drive: poke=0x40400130:{0x3B449BA6|0x3F3504F3|0} poke=0x40400134:0 poke=0x40400138:0
// PON_FIXTURE drive: poke=0x4040013C:{0x3F7FFFED|0x3F3504F3|0xBF3504F3}
// (A rotation (0, 0, 0, 1) against the body's (0.003, 0, 0, 0.9999955) is a
// turn of 0.006: between the threshold and ten times it.)
// PON_TEST: conv=thiscall args=ptr,ptr,{0x41F00000|0x42700000},0x40300100 ret=void use=drive seeds=128
// PON_TEST: poke=0x40000100:{0x41300000|0} poke=0x40000104:0x40000000 poke=0x40000108:0xC0400000
// PON_TEST: poke=0x40100100:{0|0x3F000000} poke=0x40100104:0 poke=0x40100108:0
// PON_TEST: poke=0x4010010C:{0x3F800000|0x3F3504F3}
// PON_TEST: execute=0x000FA325 execute=0x0010A9A1 execute=0x0010A923 execute=0x0010AA8F execute=0x0010A8DB
// PON_TEST: execute=0x0010AAA7 execute=0x0010AB4B execute=0x00102E25
// PON_TEST: deref=0x0016F10B:0:16
PON_FUNC(0x0010B6AB) void SX2RagdollNode::DriveBody(const hkVector4& position, const hkQuaternion& rotation,
                                                    f32 invDeltaTime, SX2CharacterRigidBody* body) {
    hkSimdRealSlot g;
    hkSimdReal_ctor_000FA325((hkSimdReal*)&g, invDeltaTime);
    hkVector4 velocity;
    velocity.m_quad = HK_SPLAT(g) * (position.m_quad - MotionOf(body)->m_position.m_quad);
    body->activateIfInIsland();
    body->m_motion->setLinearVelocity(velocity);
    hkQuaternion q;
    q.m_vec = MotionOf(body)->m_rotation;
    const hkQuadReal& r = rotation.m_vec.m_quad;
    f32 dot = ((r[1] * q.m_vec.m_quad[1] + r[2] * q.m_vec.m_quad[2]) + r[3] * q.m_vec.m_quad[3]) +
              r[0] * q.m_vec.m_quad[0];
    if (0.0f > dot) {
        f32 k = -1.0f;
        __asm__("" : "+x"(k));   // a real multiply: NaN signs stay as they are
        q.m_vec.m_quad = (hkQuadReal){q.m_vec.m_quad[0] * k, q.m_vec.m_quad[1] * k, q.m_vec.m_quad[2] * k,
                                      q.m_vec.m_quad[3] * k};
        ((hkRigidBodyPhysicsView*)body)->SetRotation(q.m_vec);
    }
    hkQuaternion diff;
    diff.setMulInverse(rotation, q);
    diff.normalize();
    x87 angle = diff.getAngle();
    f32 angleF = (f32)angle;
    hkVector4 spin;
    if ((x87)0.001f > angle) {
        spin.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    } else {
        diff.getAxis(spin);
        hkSimdRealSlot w;
        hkSimdReal_ctor_000FA325((hkSimdReal*)&w, angleF * invDeltaTime);
        spin.m_quad = HK_SPLAT(w) * spin.m_quad;
    }
    body->activateIfInIsland();
    body->m_motion->setAngularVelocity(spin);
    body->m_velocity = velocity;
    body->m_angularVelocity = spin;
}

// Drives every body to the pose (bones of the pose's matrices, the body centre
// moved along the bone). The current game matrix of each body is computed and
// not used; every step sets the root's body (not the bone's) keyframed.
// PON_FIXTURE rag: poke=0x41100100:0x41200100 poke=0x41200278:0x41300100 poke=0x4110010C:{0x41F00000|0x3D088889}
// PON_FIXTURE rag: poke=0x41100110:0x40900100
// PON_TEST: conv=thiscall args=0x41100100 ret=void use=tree,pose,rag
// PON_TEST: poke=0x40000114:0x40D00100 poke=0x40300114:0x40D00100 poke=0x40C00114:0x40D00100 poke=0x40400114:0x40D00100
// PON_TEST: execute=0x0011012B execute=0x0010AB77 deref=0x0010AB77:0:64 deref=0x001B6BA0:0:64
// PON_TEST: deref=0x0010B6AB:0:16
PON_FUNC(0x0010B843) void SX2RagdollNode::Drive(SX2CharacterRagdoll* ragdoll) {
    SX2RagdollNode* stack[32];
    s32 n = 0;
    stack[n++] = this;
    do {
        SX2RagdollNode* node = stack[--n];
        if (node->m_body != NULL) {
            Mat4 m(ragdoll->m_matrices[node->m_index]);
            f32* d = &node->m_body->m_D0;
            m.m[12] = *d * m.m[8] + m.m[12];
            m.m[13] = *d * m.m[9] + m.m[13];
            m.m[14] = *d * m.m[10] + m.m[14];
            Mat4 cur;
            HavokTransformToMat4(&cur, (const hkTransform*)(node->m_body->m_collidable.m_motion + 0x20));
            cur.m[12] = cur.m[12] - node->m_body->m_D0 * cur.m[8];
            cur.m[13] = cur.m[13] - node->m_body->m_D0 * cur.m[9];
            cur.m[14] = cur.m[14] - node->m_body->m_D0 * cur.m[10];
            ActorOf(ragdoll)->m_ai->m_5F8 |= 0x80;
            hkTransform t;
            GameMatrixToTransform(&m, &t);
            hkVector4 position = t.m_translation;
            hkQuaternion q;
            hkQuaternion_setRotation_001B6BA0(&q, &t);
            hkRigidBody_setMotionType_001AF260(m_body, 6);
            DriveBody(position, q, ragdoll->m_invDeltaTime, node->m_body);
        }
        for (SX2RagdollNode* c = node->m_child; c != NULL; c = c->m_next)
            stack[n++] = c;
    } while (n != 0);
}

// The bodies back into the pose: each body's game matrix (centre moved back
// along the bone) becomes its bone matrix and the body dynamic; a pending hit
// of the actor (scaled, x and z doubled) is applied to the bodies of part 0
// while the actor is down, once.
// PON_TEST: conv=thiscall args=0x41100100 ret=void use=tree,pose,rag
// PON_TEST: poke=0x41100110:{0x40900100|0x40900100|0}
// PON_TEST: poke=0x40000114:0x40D00100 poke=0x40300114:0x40D00100 poke=0x40C00114:0x40D00100 poke=0x40400114:0x40D00100
// PON_TEST: poke=0x40000224:{0|1} poke=0x40300224:0 poke=0x40C00224:{0|3} poke=0x40400224:0
// PON_TEST: poke=0x41200214:{0x3F800000|0} poke=0x41200218:0x40000000 poke=0x4120021C:{0xC0400000|0x3E800000}
// PON_TEST: poke=0x41300350:{0xFFFFFFFF|0|0x80000000} poke=0x4000013C:0x40E00100 poke=0x4030013C:0x40E00100
// PON_TEST: poke=0x40C0013C:0x40E00100 poke=0x4040013C:0x40E00100 poke=0x40E00100:0x4E100000 poke=0x4E10006C:0x0016F10B
// PON_TEST: out=0x000FA10A:0:{0x3F800000|0x41200000} out=0x000FA10A:0@0x20:{0x3F000000|0xC0000000}
// PON_TEST: out=0x000FA10A:0@0x24:0x3F800000 out=0x000FA10A:0@0x28:{0|0xBF800000} out=0x000FA10A:0@0x30:0x42C80000
// PON_TEST: out=0x000FA10A:0@0x34:{0x41200000|0xC1A00000} out=0x000FA10A:0@0x38:0x40400000
// PON_TEST: deref=0x001101ED:0:64 deref=0x000FCABB:1:16
PON_FUNC(0x0010B9DD) void SX2RagdollNode::ReadBack(SX2CharacterRagdoll* ragdoll) {
    if (ragdoll->m_matrices == NULL)
        return;
    SX2RagdollNode* stack[32];
    s32 n = 0;
    stack[n++] = this;
    do {
        SX2RagdollNode* node = stack[--n];
        if (node->m_body != NULL) {
            Mat4 cur;
            HavokTransformToMat4(&cur, (const hkTransform*)(node->m_body->m_collidable.m_motion + 0x20));
            cur.m[12] = cur.m[12] - node->m_body->m_D0 * cur.m[8];
            cur.m[13] = cur.m[13] - node->m_body->m_D0 * cur.m[9];
            cur.m[14] = cur.m[14] - node->m_body->m_D0 * cur.m[10];
            ragdoll->m_matrices[node->m_index] = cur;
            hkRigidBody_setMotionType_001AF260(node->m_body, 1);
            SX2RagdollActor* actor = ActorOf(ragdoll);
            if (node->m_body->m_part == 0 && actor->m_ai->m_250 < 0) {
                f32 scale = g_ragdollImpulseScale;
                hkVector4 hit;
                hit.m_quad[2] = scale * actor->m_impulse[2] * 2.0f;
                hit.m_quad[0] = scale * actor->m_impulse[0] * 2.0f;
                hit.m_quad[1] = scale * actor->m_impulse[1];
                hit.m_quad[3] = 0.0f;
                hkVector4 h;
                GameToHavokPoint(&h, &hit);
                SX2CharacterRigidBody* body = node->m_body;
                body->activateIfInIsland();
                body->m_motion->applyForce(h);
                ActorOf(ragdoll)->m_impulse[0] = 0.0f;
                ActorOf(ragdoll)->m_impulse[1] = 0.0f;
                ActorOf(ragdoll)->m_impulse[2] = 0.0f;
            }
            ActorOf(ragdoll)->m_ai->m_5F8 |= 0x80;
        }
        for (SX2RagdollNode* c = node->m_child; c != NULL; c = c->m_next)
            stack[n++] = c;
    } while (n != 0);
}

// The rag fixture's actor (0x41200100) as GetBoneMatrix reads it: skeleton
// 0x41400100 (bones at +0x14), model 0x41500100 -> 0x41600100 -> 0x41700100,
// positions 0x41800100.
// PON_FIXTURE bones2: poke=0x413007EC:0x41400100 poke=0x41200244:0x41500100 poke=0x41500148:0x41600100
// PON_FIXTURE bones2: poke=0x41600140:0x41700100 poke=0x41700120:0x41800100 poke=0x41800100:0x41200000
// PON_FIXTURE bones2: poke=0x41800104:{0x40000000|0xC2C80000} poke=0x41800108:0xC0400000 poke=0x40D00104:0x41400114
// PON_FIXTURE bones2: poke=0x41400124:0x3F800000 poke=0x41400134:0x3F800000 poke=0x41400144:{0x3F800000|0x3F000000}
// Lets the ragdoll go: every body back at its skeleton bone (dynamic), its own
// type back, the last driven velocities (y + 1) applied, and every joint
// replaced by a ragdoll joint at the old pivot; then the bodies are read back
// into a local pose (the ragdoll keeps a pointer to it: original quirk).
// PON_TEST: conv=thiscall args=ptr,0x41100100 ret=void use=tree,pose,rag,bones2
// PON_TEST: poke=0x40000114:0x40D00100 poke=0x40300114:0x40D00100 poke=0x40C00114:0x40D00100 poke=0x40400114:0x40D00100
// PON_TEST: poke=0x401001F0:7 poke=0x403001F0:3 poke=0x404001F0:4 poke=0x400001F0:3 poke=0x40C001F0:5
// PON_TEST: poke=0x40600110:0x40000100 poke=0x4060010C:{0x40300100|0x40C00100} poke=0x40600120:{0x3F800000|0}
// PON_TEST: poke=0x40600124:0x40000000 poke=0x40600128:0xC0000000 poke=0x40700110:0x40000100
// PON_TEST: poke=0x4070010C:0x40400100 poke=0x40600106:{1|2} poke=0x40700106:{1|3}
// PON_TEST: poke=0x40600100:0x4E100000 poke=0x40700100:0x4E100000 poke=0x4E100000:0x0016F10B
// PON_TEST: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:{0x4E200100|0x4E300100}
// PON_TEST: poke=0x4030013C:0x40E00100 poke=0x40C0013C:0x40E00100 poke=0x4040013C:0x40E00100
// PON_TEST: poke=0x40E001B0:0x3F800000
// PON_TEST: execute=0x0010AD39 execute=0x0011012B execute=0x001101ED execute=0x0010AB77
// PON_TEST: deref=0x00102E41:0:64 deref=0x001B69D0:1:16 deref=0x0010B5F7:2:16 out=0x001B69D0:ecx:{0x3F800000|0x41200000}
// PON_TEST: out=0x001B69D0:ecx@4:0x40000000 out=0x001B69D0:ecx@8:{0|0xC0800000} out=0x001B69D0:ecx@0xC:0
PON_FUNC(0x0010BBAE) void SX2RagdollNode::Reset(SX2Physics* physics, SX2CharacterRagdoll* ragdoll) {
    SX2RagdollNode* stack[32];
    s32 n = 0;
    stack[n++] = this;
    do {
        SX2RagdollNode* node = stack[--n];
        if (node->m_body != NULL) {
            Mat4 m;
            m = ragdoll->GetBoneMatrix(node->m_bone);
            f32* d = &node->m_body->m_D0;
            m.m[12] = *d * m.m[8] + m.m[12];
            m.m[13] = *d * m.m[9] + m.m[13];
            m.m[14] = *d * m.m[10] + m.m[14];
            hkTransform t;
            GameMatrixToTransform(&m, &t);
            hkRigidBody_setMotionType_001AF260(node->m_body, 1);
            ((hkRigidBodyPhysicsView*)node->m_body)->SetTransform(t);
        }
        for (SX2RagdollNode* c = node->m_child; c != NULL; c = c->m_next)
            stack[n++] = c;
    } while (n != 0);
    stack[n++] = this;
    do {
        SX2RagdollNode* node = stack[--n];
        if (node->m_body != NULL) {
            node->m_body->m_type = node->m_body->m_bodyType;
            node->m_body->m_velocity.m_quad[1] = node->m_body->m_velocity.m_quad[1] + 1.0f;
            hkRigidBody_setLinearVelocity_000FB6FA(node->m_body, &node->m_body->m_velocity);
            hkRigidBody_setAngularVelocity_000FB70B(node->m_body, &node->m_body->m_angularVelocity);
            if (node->m_parent != NULL && node->m_parent->m_body != NULL) {
                hkConstraintPhysicsView* joint = (hkConstraintPhysicsView*)node->m_body->m_constraint;
                if (joint != NULL) {
                    hkRigidBody* bodyA = joint->m_entityA;
                    hkRigidBody* bodyB = joint->m_entityB;
                    hkVector4 local = *(const hkVector4*)((const u8*)joint + 0x20);
                    hkVector4 pivot;
                    hkVector4_setTransformedPos_001B69D0(&pivot, &MotionOf(bodyA)->m_transform, &local);
                    ((hkConstraint*)joint)->removeReference();
                    node->m_body->m_constraint =
                        new SX2RagDollJoint((SX2CharacterRigidBody*)bodyA, bodyB, pivot);
                }
            }
        }
        for (SX2RagdollNode* c = node->m_child; c != NULL; c = c->m_next)
            stack[n++] = c;
    } while (n != 0);
    // 64 matrices (0x1000 bytes at ebp-0x1190 in the original's 0x1188-byte
    // frame), though node indices stay below 32.
    Mat4 pose[64];
    ragdoll->m_matrices = pose;
    ReadBack(ragdoll);
}

// Lets the ragdoll go (once): out of the world first if it is in, then reset.
// PON_TEST: conv=thiscall ret=void poke=0x4F000114:{0|1|1} poke=0x4F000108:{0|1|0}
PON_FUNC(0x0010BDDF) void SX2CharacterRagdoll::Remove_0010BDDF() {
    if (m_14 != 0) {
        if (m_active != 0)
            Deactivate_0010B698();
        m_14 = 0;
        m_nodes[0].Reset(m_physics, this);
    }
}

// One frame: the pose's matrices for the step (into the world first if
// needed), then the bodies follow the pose (driven) or the pose follows the
// bodies (simulated).
// PON_TEST: conv=thiscall args={0x3D088889|0x3C888889|0},int ret=void
// PON_TEST: poke=0x4F000108:{0|1} poke=0x4F000114:{0|1|2}
PON_FUNC(0x0010BE05) void SX2CharacterRagdoll::Update_0010BE05(f32 deltaTime, s32 matrices) {
    m_matrices = (Mat4*)matrices;
    m_invDeltaTime = 1.0f / deltaTime;
    if (m_active == 0)
        m_nodes[0].AddToWorld(m_physics, this);
    m_active = 1;
    switch (m_14) {
    case 0:
        m_nodes[0].ReadBack(this);
        break;
    case 1:
        m_nodes[0].Drive(this);
        break;
    }
    m_matrices = NULL;
}

// ---- ragdoll bodies (SX2Physics methods) ------------------------------------------------------
typedef int hkQuadInt __attribute__((vector_size(16)));
static inline hkQuadReal AbsQuad(hkQuadReal v) {
    return (hkQuadReal)((hkQuadInt)v & (hkQuadInt){0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF});
}

// A bone's body: a box (or capsule) of the size (game units, halved and
// converted), mass properties of the box, motion type 5, body type 2, centred
// half the length along the bone, placed at the game matrix.
// PON_TEST: conv=thiscall args={0x41700000|0x40700000},ptr,ptr,ptr,{3|4},int,{0|5},{0|1} ret=ptr
// PON_TEST: poke=0x40100100:{0x41F00000|0x42340000} poke=0x40100104:{0x41F00000|0x42700000}
// PON_TEST: poke=0x40100108:{0x42480000|0xC1200000|0} poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: stub=0x00182EE0:0x4E200100 stub=0x00105C18:{0x4E300100|0x4E400100}
// PON_TEST: execute=0x001A6110 execute=0x000FCABB deref=0x00105C18:0:16 deref=0x001BDA80:0:16
// PON_TEST: deref=0x0010B148:0:0xC0 out=0x001BDA80:2@0x20:{0x3F800000|0x40000000}
// PON_TEST: out=0x001BDA80:2@0x34:{0x3F000000|0} out=0x001BDA80:2@0x48:0x40400000
PON_FUNC(0x0010BE64) SX2CharacterRigidBody* SX2Physics::CreateRagdollBody(f32 mass, const Vec3* size, const Mat4* matrix,
                                                                         const SX2JointLimits* limits, s32 bodyType,
                                                                         u32 owner, s32 part, u8 box) {
    hkRigidBodyCinfo info;
    hkVector4 half;
    half.m_quad = (hkQuadReal){size->x * 0.5f, size->y * 0.5f, size->z * 0.5f, 0.0f};
    hkVector4 h;
    hkVector4 extents;
    extents.m_quad = AbsQuad(GameToHavokPoint(&h, &half)->m_quad);
    hkShape* shape = GetBoxOrCapsuleShape(&extents, box);
    info.m_mass = mass;
    hkMassProperties props;
    props.m_volume = 0.0f;
    props.m_mass = 0.0f;
    hkVector4 zero;
    zero.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    props.m_centerOfMass.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    props.m_inertia[0].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    props.m_inertia[1].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    props.m_inertia[2].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    hkInertiaTensorComputer_computeBoxVolumeMassProperties_001BDA80(&extents, mass, &props);
    info.m_inertia[0] = props.m_inertia[0];
    info.m_inertia[1] = props.m_inertia[1];
    info.m_inertia[2] = props.m_inertia[2];
    info.m_rotation = zero;
    info.m_motionType = 5;
    info.m_rotation.m_quad[3] = 1.0f;
    info.m_position = zero;
    info.m_shape = shape;
    SX2CharacterRigidBody* body = new SX2CharacterRigidBody(&info, 2, limits, bodyType, owner, part);
    body->m_D0 = size->z * 0.5f;
    hkTransform t;
    GameMatrixToTransform(matrix, &t);
    ((hkRigidBodyPhysicsView*)body)->SetTransform(t);
    return body;
}

// The same, with two motion factors cleared and the contact handler listening.
// PON_TEST: conv=thiscall args=float,ptr,ptr,ptr,{3|4},int,{0|5},{0|1} ret=ptr
// PON_TEST: stub=0x0010BE64:0x40800100 poke=0x4080013C:0x40900100 poke=0x4F000120:0x40A00100
PON_FUNC(0x0010C035) SX2CharacterRigidBody* SX2Physics::AddRagdollBody(f32 mass, const Vec3* size, const Mat4* matrix,
                                                                      const SX2JointLimits* limits, s32 bodyType,
                                                                      u32 owner, s32 part, u8 box) {
    SX2CharacterRigidBody* body = CreateRagdollBody(mass, size, matrix, limits, bodyType, owner, part, box);
    MotionOf(body)->m_14 = 0.0f;
    MotionOf(body)->m_18 = 0.0f;
    hkEntity_addCollisionListener_001A6440(body, m_contacts);
    return body;
}

// ---- the ragdoll constructor ----------------------------------------------------------------
static inline void AddBoneProperty(SX2CharacterRigidBody* body) {
    hkPropertyValue v;
    v.m_data = 1;
    body->addProperty_001AB8D0(0xC9, v);
}

// Builds the tree over the skeleton's first 16 bones (each under its parent
// bone's node), gives every leaf in the bone table an end node (the table's
// end bone), then a body for every table bone (size, mass and limits by its
// type; the length from the end bone, else 15 with the centre 7.5 along the
// bone), a ball and socket to the parent body at the bone's start, and puts
// the bodies at the actor's matrix (raised by 110) into the world, joints too.
// A 16-bone skeleton (root, pelvis, stomach, chest, neck or a foot, the arms,
// the legs, the head, a hand or a foot) of names in the image ("S_Head" is
// 0x00285A58); the bodies the stubbed
// AddRagdollBody returns are 0x42000100.. (joints at +0xB4 in some).
// PON_FIXTURE ctor: poke=0x40000244:0x41500100 poke=0x41500144:0x12345678 poke=0x41500148:0x41600100
// PON_FIXTURE ctor: poke=0x41600140:0x41700100 poke=0x41700120:0x41800100 poke=0x40000278:0x41300100
// PON_FIXTURE ctor: poke=0x413007EC:0x41400100 poke=0x40100110:0x40500100
// PON_FIXTURE ctor: poke=0x41400114:0x0029F93C poke=0x41400190:0x0029F930 poke=0x41400204:0
// PON_FIXTURE ctor: poke=0x4140020C:0x0029F908 poke=0x41400280:1 poke=0x41400288:0x0029F900 poke=0x414002FC:2
// PON_FIXTURE ctor: poke=0x41400304:{0x0029F8F8|0x0029F914} poke=0x41400378:3 poke=0x41400380:0x0029F8EC
// PON_FIXTURE ctor: poke=0x414003F4:3 poke=0x414003FC:0x0029F8E0 poke=0x41400470:5 poke=0x41400478:0x0029F8D4
// PON_FIXTURE ctor: poke=0x414004EC:6 poke=0x414004F4:0x0029F8C0 poke=0x41400568:3 poke=0x41400570:0x0029F8B4
// PON_FIXTURE ctor: poke=0x414005E4:8 poke=0x414005EC:0x0029F8A8 poke=0x41400660:9 poke=0x41400668:0x0029F924
// PON_FIXTURE ctor: poke=0x414006DC:1 poke=0x414006E4:0x0029F91C poke=0x41400758:11 poke=0x41400760:0x0029F894
// PON_FIXTURE ctor: poke=0x414007D4:1 poke=0x414007DC:0x0029F88C poke=0x41400850:13
// PON_FIXTURE ctor: poke=0x41400858:{0x00285A58|0x0029F8CC|0x0029F884} poke=0x414008CC:{7|14}
// PON_FIXTURE ctor: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E200100
// PON_FIXTURE ctor: stub=0x0010C035:{0x42000100|0x42100100|0x42200100|0x42300100}
// PON_FIXTURE ctor: poke=0x420001B4:{0|0x43000100} poke=0x421001B4:0x43100100 poke=0x422001B4:{0x43200100|0}
// PON_FIXTURE ctor: poke=0x423001B4:0 poke=0x42000114:0x44000100 poke=0x42100114:0x44000100
// PON_FIXTURE ctor: poke=0x42200114:0x44000100 poke=0x42300114:0x44000100
// PON_FIXTURE ctor: stub=0x0010ACF5:{0x41400190|0x4140020C|0} stub=0x0010AEA1:f{10|25.5|0}
// PON_FIXTURE ctor: execute=0x001FA580 execute=0x0010ABDA execute=0x0010AD39 execute=0x0011012B execute=0x000FCABB
// PON_FIXTURE ctor: execute=0x0010AE26
// PON_FIXTURE ctor: deref=0x0010C035:1:12 deref=0x0010C035:3:28 deref=0x0010B337:2:16
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr use=ctor seeds=128
PON_FUNC(0x0010C084) SX2CharacterRagdoll::SX2CharacterRagdoll(SX2CharacterActor* actor, SX2Physics* physics) {
    SX2RagdollActor* a = (SX2RagdollActor*)actor;
    u32 owner = a->m_model->m_44;
    m_actor = actor;
    m_physics = physics;
    m_active = 1;
    m_14 = 1;
    SX2RagdollSkeleton* skeleton = a->m_ai->m_skeleton;
    m_nodes[0].m_index = 0;
    m_nodes[0].m_bone = skeleton->m_bones;
    m_nodes[0].m_child = NULL;
    m_nodes[0].m_parent = NULL;
    m_nodes[0].m_next = NULL;
    m_nodes[0].m_body = NULL;
    const SX2SkeletonBone* bone = &skeleton->m_bones[1];
    for (s32 i = 1; i < 16; i++, bone++) {
        SX2RagdollNode* node = &m_nodes[i];
        node->m_index = i;
        node->m_parent = NULL;
        node->m_next = NULL;
        node->m_child = NULL;
        node->m_body = NULL;
        node->m_bone = bone;
        SX2RagdollNode* parent = &m_nodes[bone->m_parent];
        node->m_parent = parent;
        node->m_next = parent->m_child;
        parent->m_child = node;
    }
    // End nodes of the leaves.
    s32 count = 16;
    SX2RagdollNode* end = &m_nodes[16];
    for (s32 k = 0; k < 16; k++) {
        SX2RagdollNode* node = &m_nodes[k];
        if (node->m_child != NULL)
            continue;
        const SX2SkeletonBone* leaf = node->m_bone;
        s32 j;
        for (j = 0; j < 16; j++) {
            if (strcmp(leaf->m_name, g_ragdollBones[j].m_name) == 0)
                break;
        }
        if (j == 16)
            continue;
        end->m_index = count;
        end->m_bone = FindBone(g_ragdollBones[j].m_endName);
        end->m_child = NULL;
        end->m_next = NULL;
        end->m_body = NULL;
        count++;
        end->m_parent = node;
        node->m_child = end;
        end++;
    }
    // Bodies.
    SX2RagdollNode* node = &m_nodes[0];
    for (s32 k = 16; k != 0; k--, node++) {
        s32 j;
        for (j = 0; j < 16; j++) {
            if (node->m_bone != NULL && strcmp(node->m_bone->m_name, g_ragdollBones[j].m_name) == 0)
                break;
        }
        if (j == 16)
            continue;
        const SX2SkeletonBone* endBone = FindBone(g_ragdollBones[j].m_endName);
        Mat4 m;
        f32 len;
        if (endBone != NULL) {
            m = GetMidMatrix(node->m_bone, endBone);
            len = GetBoneLength(node->m_bone, endBone);
        } else {
            len = 15.0f;
            m = GetBoneMatrix(node->m_bone);
            m.m[12] = m.m[8] * 7.5f + m.m[12];
            m.m[13] = m.m[9] * 7.5f + m.m[13];
            m.m[14] = m.m[10] * 7.5f + m.m[14];
        }
        Mat4 unused = GetBoneMatrix(node->m_bone);
        s32 type = g_ragdollBones[j].m_type;
        Vec3 size;
        switch (type) {
        case 0: {
            size.x = 45.0f;
            size.y = 60.0f;
            size.z = len * 3.0f;
            SX2JointLimits limits;
            node->m_body = physics->AddRagdollBody(15.0f, &size, &m, &limits, 3, owner, 0, 1);
            AddBoneProperty(node->m_body);
            break;
        }
        case 1: {
            size.x = 30.0f;
            size.y = 30.0f;
            size.z = len;
            SX2JointLimits limits(Bits(0xBF1C61C2), Bits(0x3F1C61C2), Bits(0xBDB2B8DD), Bits(0x3DB2B8DD), 0.0f,
                                  Bits(0x3FB2B8DD), 45.0f);
            node->m_body = physics->AddRagdollBody(7.5f, &size, &m, &limits, 3, owner, 1, 0);
            break;
        }
        case 2:
        case 14: {
            size.x = 30.0f;
            size.y = 30.0f;
            size.z = len;
            SX2JointLimits limits(0.0f, Bits(0x3FC90FF9), Bits(0xBDB2B8DD), Bits(0x3DB2B8DD), Bits(0xBDB2B8DD),
                                  Bits(0x3DB2B8DD), 1.5f);
            node->m_body = physics->AddRagdollBody(3.75f, &size, &m, &limits, 4, owner, type, 0);
            break;
        }
        case 3: {
            size.x = 45.0f;
            size.y = 60.0f;
            size.z = len;
            SX2JointLimits limits(Bits(0xBEB2B8DD), 0.0f, Bits(0xBDB2B8DD), Bits(0x3DB2B8DD), Bits(0xBFB2B8DD),
                                  Bits(0x3FB2B8DD), 45.0f);
            node->m_body = physics->AddRagdollBody(15.0f, &size, &m, &limits, 3, owner, 3, 1);
            break;
        }
        case 4: {
            size.x = 45.0f;
            size.y = 75.0f;
            size.z = len;
            SX2JointLimits limits(Bits(0xBEB2B8DD), 0.0f, Bits(0xBDB2B8DD), Bits(0x3DB2B8DD), Bits(0xBFB2B8DD),
                                  Bits(0x3FB2B8DD), 45.0f);
            node->m_body = physics->AddRagdollBody(11.25f, &size, &m, &limits, 3, owner, 4, 1);
            AddBoneProperty(node->m_body);
            break;
        }
        case 5: {
            size.x = 30.0f;
            size.y = 45.0f;
            size.z = len * 3.0f;
            SX2JointLimits limits(Bits(0xBDB2B8DD), Bits(0x3DB2B8DD), Bits(0xBDB2B8DD), Bits(0x3DB2B8DD),
                                  Bits(0xBFC90FF9), Bits(0x3FC90FF9), 7.5f);
            node->m_body = physics->AddRagdollBody(9.75f, &size, &m, &limits, 3, owner, 5, 1);
            AddBoneProperty(node->m_body);
            break;
        }
        case 6:
        case 9: {
            size.x = 30.0f;
            size.y = 30.0f;
            size.z = len;
            SX2JointLimits limits(Bits(0xBE32B8DD), Bits(0x3E32B8DD), Bits(0xBDB2B8DD), Bits(0x3DB2B8DD),
                                  Bits(0xBFC90FF9), Bits(0x3FC90FF9), 15.0f);
            node->m_body = physics->AddRagdollBody(7.5f, &size, &m, &limits, 3, owner, type, 0);
            break;
        }
        case 7:
        case 10: {
            size.x = 30.0f;
            size.y = 30.0f;
            size.z = len;
            SX2JointLimits limits(Bits(0xBEB2B8DD), Bits(0x3EB2B8DD), Bits(0xBDB2B8DD), Bits(0x3DB2B8DD),
                                  Bits(0xBFC90FF9), Bits(0x3FC90FF9), 11.25f);
            node->m_body = physics->AddRagdollBody(5.25f, &size, &m, &limits, 3, owner, type, 0);
            break;
        }
        case 8:
        case 11: {
            size.x = 30.0f;
            size.y = 30.0f;
            size.z = len;
            SX2JointLimits limits(Bits(0xBFC90FF9), 0.0f, Bits(0xBDB2B8DD), Bits(0x3DB2B8DD), Bits(0xBDB2B8DD),
                                  Bits(0x3DB2B8DD), 1.5f);
            node->m_body = physics->AddRagdollBody(3.75f, &size, &m, &limits, 4, owner, type, 0);
            break;
        }
        case 12: {
            size.x = 30.0f;
            size.y = 30.0f;
            size.z = len * 1.5f;
            SX2JointLimits limits(Bits(0xBDB2B8DD), Bits(0x3DB2B8DD), Bits(0xBDB2B8DD), Bits(0x3DB2B8DD),
                                  Bits(0xBFC90FF9), Bits(0x3FC90FF9), 7.5f);
            node->m_body = physics->AddRagdollBody(7.5f, &size, &m, &limits, 3, owner, 12, 1);
            break;
        }
        case 13: {
            size.x = 30.0f;
            size.y = 30.0f;
            size.z = len;
            SX2JointLimits limits(Bits(0xBF1C61C2), Bits(0x3F1C61C2), Bits(0xBDB2B8DD), Bits(0x3DB2B8DD),
                                  Bits(0xBFB2B8DD), 0.0f, 45.0f);
            node->m_body = physics->AddRagdollBody(7.5f, &size, &m, &limits, 3, owner, 13, 0);
            break;
        }
        case 15: {
            size.x = 27.0f;
            size.y = 27.0f;
            size.z = len;
            SX2JointLimits limits(Bits(0xBDB2B8DD), Bits(0x3DB2B8DD), Bits(0xBEB2B8DD), Bits(0x3EB2B8DD),
                                  Bits(0xBFC90FF9), Bits(0x3FC90FF9), 7.5f);
            node->m_body = physics->AddRagdollBody(3.75f, &size, &m, &limits, 4, owner, 15, 0);
            break;
        }
        }
    }
    // Ball and socket joints at the bones' starts.
    SX2RagdollNode* stack[32];
    s32 n = 0;
    stack[n++] = &m_nodes[0];
    do {
        SX2RagdollNode* cur = stack[--n];
        SX2CharacterRigidBody* body = cur->m_body;
        if (body != NULL && cur->m_parent != NULL && cur->m_parent->m_body != NULL) {
            SX2CharacterRigidBody* parentBody = cur->m_parent->m_body;
            Mat4 bm = GetBoneMatrix(cur->m_bone);
            hkVector4 p;
            p.m_quad = (hkQuadReal){bm.m[12], bm.m[13], bm.m[14], 0.0f};
            hkVector4 hp;
            GameToHavokPoint(&hp, &p);
            new SX2BlendAnimationJoint(body, parentBody, hp);
        }
        for (SX2RagdollNode* c = cur->m_child; c != NULL; c = c->m_next)
            stack[n++] = c;
    } while (n != 0);
    // The bodies at the actor, into the world.
    Mat4 am;
    am = a->m_matrix;
    am.m[12] = a->m_position.x;
    am.m[13] = a->m_position.y;
    am.m[14] = a->m_position.z;
    am.m[15] = 1.0f;
    stack[n++] = &m_nodes[0];
    do {
        SX2RagdollNode* cur = stack[--n];
        if (cur->m_body != NULL) {
            Mat4 bm;
            HavokTransformToMat4(&bm, (const hkTransform*)(cur->m_body->m_collidable.m_motion + 0x20));
            Mat4 placed;
            Mat4_Multiply(&bm, &am, &placed);
            placed.m[13] = placed.m[13] + 110.0f;
            hkTransform t;
            GameMatrixToTransform(&placed, &t);
            ((hkRigidBodyPhysicsView*)cur->m_body)->SetTransform(t);
            hkWorld_addEntity_001A9A10(physics->m_world, cur->m_body);
        }
        for (SX2RagdollNode* c = cur->m_child; c != NULL; c = c->m_next)
            stack[n++] = c;
    } while (n != 0);
    stack[n++] = &m_nodes[0];
    do {
        SX2RagdollNode* cur = stack[--n];
        if (cur->m_body != NULL && cur->m_body->m_constraint != NULL)
            hkWorld_addConstraint_001A78D0(physics->m_world, (hkConstraintPhysicsView*)cur->m_body->m_constraint);
        for (SX2RagdollNode* c = cur->m_child; c != NULL; c = c->m_next)
            stack[n++] = c;
    } while (n != 0);
}
