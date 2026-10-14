// SX2KeyframeBodyAction.cpp - drives a keyframed body to its game object's
// matrix every step (0x0010132F-0x00101466).
//
// No __FILE__ string: the file name follows the class (hypothesis). Bounds:
// its .rdata is the per-file pi copy 0x0029F2C8 and the vftables 0x0029F2E4 /
// +8 0x0029F2D0, up to the next file's pi 0x0029F300
// (SX2LevitateLaunchAction.cpp, code from 0x00101467). The deleting destructor
// and its +8 thunk are SX2BuoyancyAction's (folded); the destructor is
// ~hkUnaryAction.
#include "Matrix/Shared/havok/HavokLib.h"
#include "Matrix/Shared/havok/SX2RigidBody.h"
#include "unknown/VectorMath.h"

// Havok's zero vector (library global).
extern hkVector4 g_hkZero_0037B7C0;
PON_REF(0x0037B7C0, &g_hkZero_0037B7C0);

struct hkQuaternion {
    hkVector4 m_vec;
};
// Library: the transform from a column-major 4x4 matrix; a quaternion from a
// rotation; the hard keyframe (velocities that reach the position and
// orientation in one step).
void __thiscall hkTransform_set4x4ColumnMajor_001B6780(hkTransform* t, const Mat4* m);
PON_REF(0x001B6780, &hkTransform_set4x4ColumnMajor_001B6780);
void __thiscall hkQuaternion_setRotation_001B6BA0(hkQuaternion* q, const hkTransform* rotation);
PON_REF(0x001B6BA0, &hkQuaternion_setRotation_001B6BA0);
void hkKeyFrameUtility_applyHardKeyFrame_001BD840(const hkVector4* position, const hkQuaternion* rotation,
                                                  f32 invDeltaTime, hkRigidBody* body);
PON_REF(0x001BD840, &hkKeyFrameUtility_applyHardKeyFrame_001BD840);

// Game -> Havok matrix (SX2Physics.cpp: translation / 100, axes swapped);
// returns the matrix through a hidden pointer.
Mat4 GameToHavokMatrix_0010A81F(const Mat4* m);
PON_REF(0x0010A81F, &GameToHavokMatrix_0010A81F);
// SX2ObjHeaderBody slot 5 (0x0010D0D0, called directly): copies the body's
// state to its game object.
void __thiscall SX2ObjHeaderBody_vf05_0010D0D0(hkRigidBody* body);
PON_REF(0x0010D0D0, &SX2ObjHeaderBody_vf05_0010D0D0);

// The step information: +4 is 1 / step time.
struct hkStepInfoView {
    f32 m_00;
    f32 m_invDeltaTime;   // 0x04
};

// An object of the body at +0x54 whose slot 7 returns 2 when the body should
// stop (hypothesis).
class SX2KeyframeStateView {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual s32 getState();   // slot 7 (+0x1C)
};
// The keyframed body (SX2ObjHeaderBody, hypothesis): +0xB8 the body's offset
// in the object's space, +0xC4 the object's matrix.
struct SX2KeyframedBodyView {
    u8 m_00[0x54];
    SX2KeyframeStateView* m_54;   // 0x54
    u8 m_58[0xB8 - 0x58];
    Vec3 m_offset;                // 0xB8
    const Mat4* m_matrix;         // 0xC4
};
PON_OFFSET(SX2KeyframedBodyView, m_matrix, 0xC4);

class SX2KeyframeBodyAction : public hkUnaryAction {
public:
    SX2KeyframeBodyAction(hkRigidBody* body);      // 0x0010132F
    void applyAction(const void* stepInfo) override;   // 0x0010134E
};

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x0010132F) SX2KeyframeBodyAction::SX2KeyframeBodyAction(hkRigidBody* body) : hkUnaryAction(body) {}

// Without a state object nothing happens; in state 2 the body is stopped;
// otherwise it is keyframed to the object's matrix moved by the rotated
// offset (converted to Havok space), then the object is updated from the body.
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000118:0x40100100
// PON_TEST: poke=0x40100154:{0|0x40200100|0x40200100|0x40200100} poke=0x40200100:0x4E200000
// PON_TEST: poke=0x4E20001C:0x001ACCA0 stub=0x001ACCA0:{2|1|0} argmask=0x001ACCA0:0:0
// PON_TEST: poke=0x4010013C:0x40300100 poke=0x40300100:0x4E300000 poke=0x4E300050:0x0016F10B poke=0x4E300054:0x0016F10B
// PON_TEST: poke=0x401001C4:0x40400100 stub=0x000FA370:0
// PON_TEST: poke=0x40400130:{0x3F800000|0x42C80000} poke=0x40400134:{0|0xC1200000} poke=0x40400138:{0x40000000|0x3F000000}
// PON_TEST: poke=0x40000104:{0x42700000|0x3C888889}
// PON_TEST: out=0x001116DA:1@0:{0x3F800000|0xBF800000} out=0x001116DA:1@4:{0|0x40000000} out=0x001116DA:1@8:{0x3E800000|0}
// PON_TEST: deref=0x0010A81F:1@0x30:12 deref=0x0016F10B:0:16 execute=0x0011012B
PON_FUNC(0x0010134E) void SX2KeyframeBodyAction::applyAction(const void* stepInfo) {
    SX2KeyframeStateView* state = ((SX2KeyframedBodyView*)m_entity)->m_54;
    if (!state)
        return;
    if (state->getState() == 2) {
        hkRigidBody* body = (hkRigidBody*)m_entity;
        body->setLinearVelocity(g_hkZero_0037B7C0);
        body = (hkRigidBody*)m_entity;
        body->setAngularVelocity(g_hkZero_0037B7C0);
        return;
    }
    hkRigidBody* body = (hkRigidBody*)m_entity;
    SX2KeyframedBodyView* view = (SX2KeyframedBodyView*)body;
    Mat4 matrix(*view->m_matrix);
    Vec3 offset;
    Mat4_RotateVector(&view->m_offset, &offset, &matrix);
    matrix.m[12] = matrix.m[12] + offset.x;
    matrix.m[13] = matrix.m[13] + offset.y;
    matrix.m[14] = matrix.m[14] + offset.z;
    Mat4 havok = GameToHavokMatrix_0010A81F(&matrix);
    hkTransform transform;
    hkTransform_set4x4ColumnMajor_001B6780(&transform, &havok);
    hkQuaternion rotation;
    hkQuaternion_setRotation_001B6BA0(&rotation, &transform);
    hkKeyFrameUtility_applyHardKeyFrame_001BD840(&transform.m_translation, &rotation,
                                                 ((const hkStepInfoView*)stepInfo)->m_invDeltaTime, body);
    SX2ObjHeaderBody_vf05_0010D0D0(body);
}
