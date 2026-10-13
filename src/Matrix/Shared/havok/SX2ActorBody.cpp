// SX2ActorBody.cpp - the rigid body of an actor (RTTI SX2ActorBody, vftable
// 0x0029EA34), 0x000FA10A-0x000FA316.
//
// No __FILE__ string: the file name follows the class (hypothesis). Bounds: the
// code before 0x000FA10A belongs to a UI/visibility file (0x000FA07F calls
// 0x000F9CB7 there); the .rdata of this file (0x0029EA24: the per-file copies of
// FLT_EPSILON, FLT_MAX and pi every Havok-including file has, then this
// vftable) ends where SX2AntiGravityAction's begins (0x0029EA8C). The inline
// virtual methods of SX2RigidBody (slots 8, 15, 19-21) were first emitted here.
#include "Matrix/Shared/havok/SX2RigidBody.h"

// Converts a Havok matrix (4x4, column major) to the game's matrix (another
// file; returns the Mat4 by value, i.e. through `result`, which it returns).
Mat4* HavokMatrixToGame_0010A87D(Mat4* result, const Mat4* havok);
PON_REF(0x0010A87D, &HavokMatrixToGame_0010A87D);

// ---- test fixtures --------------------------------------------------------------
// `this` is an SX2ActorBody with its real vftable; m_motion (0x3C) points at a
// motion (0x40400100) with a linear velocity, the collidable's motion state
// (0x14) at 0x40500100, m_actor (0xC0) at 0x40600100 (or NULL).
// PON_FIXTURE body: poke=0x4F000100:0x0029EA34 poke=0x4F00013C:0x40400100 poke=0x4F000114:0x40500100
// PON_FIXTURE actor: poke=0x4F0001C0:{0x40600100|0x40600100|0}
// PON_FIXTURE floats: poke=0x40400140:{0x3F800000|0xC0200000|0x3DCCCCCD} poke=0x40400144:{0x40490FDB|0x3F000001}
// PON_FIXTURE floats: poke=0x40400148:{0xBF8CCCCD|0x7FC00000|0} poke=0x406001A0:{0x3F800000|0x3EAAAAAB}
// PON_FIXTURE floats: poke=0x406001A4:{0x40000000|0xBF000000} poke=0x406001A8:{0x3C23D70A|0x41200000}
// PON_FIXTURE floats: poke=0x406001B0:{0x42C80000|0x3F7FFFFF} poke=0x406001B4:{0x3F800001|0xC1A00000}
// PON_FIXTURE floats: poke=0x406001B8:{0x3E99999A|0x447A0000}

// The game matrix of a Havok transform. Also used by SX2CharacterRigidBody
// (0x0010B8E5, 0x0010BA31, 0x0010CD4A).
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x000FA10A) void HavokTransformToMat4(Mat4* out, const hkTransform* transform) {
    Mat4 tmp;
    transform->get4x4ColumnMajor_001B6710(out->m);
    *out = *HavokMatrixToGame_0010A87D(&tmp, out);
}

// The body type of actor bodies is 7.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x000FA134) SX2ActorBody::SX2ActorBody(const void* cinfo) : SX2RigidBody(cinfo, 7) {
    m_actor = NULL;
    m_C4 = 0;
    m_C8 = 0;
    m_050 = 0.6f;
}

// ---- SX2RigidBody's inline virtual methods ------------------------------------------
// Slot 8, false (folded: sfFileDataBlock's slot 1 is the same code).
// PON_TEST: conv=thiscall args=int,int ret=bool
PON_FUNC(0x000FA16F) bool SX2RigidBody::vf08(s32, s32) {
    return false;
}

// Slot 15, false.
// PON_TEST: conv=thiscall args=int ret=bool
PON_FUNC(0x000FA174) bool SX2RigidBody::vf0F(s32) {
    return false;
}

// Slots 19, 20 and 21 (the same code), -1.
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000FA179) s32 SX2RigidBody::vf13() {
    return -1;
}

// ---- SX2ActorBody -------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000FA17D) SX2ActorPhysicsView* SX2ActorBody::GetActor() {
    return m_actor;
}

// Detaches the actor (clears its two body fields), then ~SX2RigidBody.
// PON_TEST: conv=thiscall ret=void use=actor
PON_FUNC(0x000FA184) SX2ActorBody::~SX2ActorBody() {
    if (m_actor) {
        m_actor->m_468 = 0;
        m_actor->m_body = NULL;
    }
}

// Copies the body's state to the actor: the matrix from the body's transform,
// moved back by the body's offset (rotated into world space); the position;
// and a point ahead of it, position + the matrix's row 2 * linear velocity
// (per component).
// PON_TEST: conv=thiscall ret=void seeds=48 use=body use=floats poke=0x4F0001C0:0x40600100
// PON_TEST: poke=0x4F0001B4:{0x3F800000|0xBF800000} poke=0x4F0001B8:{0x40400000|0x3E000000} poke=0x4F0001BC:{0|0x3F99999A}
// PON_TEST: out=0x00111D73:1@0:float out=0x00111D73:1@4:float out=0x00111D73:1@8:float
PON_FUNC(0x000FA1AB) void SX2ActorBody::vf05() {
    HavokTransformToMat4(&m_actor->m_matrix, (const hkTransform*)(m_collidable.m_motion + 0x20));
    Vec3 offset;
    m_actor->m_matrix.RotateVector(&m_offset, &offset);
    m_actor->m_matrix.m[12] -= offset.x;
    m_actor->m_matrix.m[13] -= offset.y;
    m_actor->m_matrix.m[14] -= offset.z;
    m_actor->m_0CC = *(const Vec3*)&m_actor->m_matrix.m[12];
    hkVector4 velocity = m_motion->m_linearVelocity;
    m_actor->m_0E4 = m_actor->m_0CC;
    m_actor->m_0E4.x = m_actor->m_matrix.m[8] * velocity.m_quad[0] + m_actor->m_0E4.x;
    m_actor->m_0E4.y = m_actor->m_matrix.m[9] * velocity.m_quad[1] + m_actor->m_0E4.y;
    m_actor->m_0E4.z = m_actor->m_matrix.m[10] * velocity.m_quad[2] + m_actor->m_0E4.z;
}

// Has the physics manager drop the actor's body.
// PON_TEST: conv=thiscall args=ptr ret=void use=actor
PON_FUNC(0x000FA2D8) void SX2ActorBody::vf06(SX2Physics* physics) {
    if (m_actor)
        physics->RemoveActorBody_00105000(m_actor);
}
// 0x000FA2EF is the scalar deleting destructor (config/generated_functions.d).
