// SX2LevitateLaunchAction.cpp - pulls a levitated body towards a target
// (0x00101467-0x001017D8).
//
// No __FILE__ string: the file name follows the class (hypothesis). Bounds:
// .rdata = the per-file pi copy 0x0029F300 and the vftables 0x0029F31C / +8
// 0x0029F308, up to the next file's FLT_EPSILON / FLT_MAX / pi triple
// 0x0029F338 (the levitate controllers, code from 0x001017D9);
// SX2KeyframeBodyAction.cpp ends at 0x00101466.
#include "Matrix/Shared/havok/HavokLib.h"
#include "Matrix/Shared/havok/SX2RigidBody.h"

// Havok's zero vector (library global).
extern hkVector4 g_hkZero_0037B7C0;
PON_REF(0x0037B7C0, &g_hkZero_0037B7C0);

// hkRigidBody method (library): switches the body's motion (1 while levitated,
// 2 afterwards; meaning hypothesis).
void __thiscall hkRigidBody_SetMotionMode_001AEAA0(hkEntity* body, s32 mode);
PON_REF(0x001AEAA0, &hkRigidBody_SetMotionMode_001AEAA0);

// The motion's +0x70: the body's position (centre of mass, hypothesis).
struct hkMotionPositionView {
    u8 m_00[0x70];
    hkVector4 m_position;   // 0x70
};
// The step information: +0 is the step time.
struct hkStepInfoTimeView {
    f32 m_deltaTime;
};

// The controller that launched the body (SX2LevitateLaunchController, the
// levitate controller file): slot 2 is told when the action's body goes.
class SX2LevitateControllerView {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void ActionRemoved(class SX2LevitateLaunchAction* action);   // slot 2 (+8)
};

class SX2LevitateLaunchAction : public hkUnaryAction {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_ACTION)
    SX2LevitateLaunchAction(hkRigidBody* body, SX2LevitateControllerView* controller, const hkVector4* target,
                            f32 strength, s32 mode);   // 0x00101467
    ~SX2LevitateLaunchAction();                        // 0x001014DB
    void applyAction(const void* stepInfo) override;   // 0x0010151F
    void listener_vf02(hkEntity* entity) override;     // 0x00101785

    hkVector4 m_target;          // 0x20
    f32 m_strength;              // 0x30
    s32 m_mode;                  // 0x34: 0 spring, 1 attraction
    hkVector4 m_dampAxis;        // 0x40: zero; damping along it while m_damp
    u8 m_damp;                   // 0x50
    SX2LevitateControllerView* m_controller;   // 0x54
};
PON_OFFSET(SX2LevitateLaunchAction, m_target, 0x20);
PON_OFFSET(SX2LevitateLaunchAction, m_controller, 0x54);

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,float,int ret=ptr poke=0x40200100:{0x3F800000|0} poke=0x40200104:0x40000000
// PON_TEST: poke=0x40200108:0xC0400000 poke=0x4020010C:0x3F800000
PON_FUNC(0x00101467) SX2LevitateLaunchAction::SX2LevitateLaunchAction(hkRigidBody* body,
                                                                     SX2LevitateControllerView* controller,
                                                                     const hkVector4* target, f32 strength, s32 mode)
    : hkUnaryAction(body) {
    m_target = *target;
    m_mode = mode;
    m_strength = strength;
    m_dampAxis = g_hkZero_0037B7C0;
    m_damp = 0;
    m_controller = controller;
    hkRigidBody_SetMotionMode_001AEAA0(m_entity, 1);
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001014DB) SX2LevitateLaunchAction::~SX2LevitateLaunchAction() {
    hkRigidBody_SetMotionMode_001AEAA0(m_entity, 2);
}

// Each step (in a world): cancels gravity on the body (-mass * gravity),
// then mode 0 applies the impulse k (target - position) - 0.1 k velocity
// (k = strength * dt * mass); mode 1 a force towards the target of strength
// * mass * 10 / f^2 (f = the distance, or 16 / f^3 below 2, 1e6 below 0.01)
// and, while damping, an impulse -0.2 strength dt (velocity . axis) mass
// along the axis.
// PON_FIXTURE launch: conv=thiscall args=ptr ret=void seeds=300 poke=0x4F00010C:{0x40100100|0x40100100|0x40100100|0}
// PON_FIXTURE launch: poke=0x401001E0:{0|0x3F800000} poke=0x401001E4:{0xC11CF5C3|0xC0000000} poke=0x401001E8:{0|0x3F000000}
// PON_FIXTURE launch: poke=0x4F000118:0x40200100 poke=0x4020013C:0x40300100 poke=0x40300100:0x4E300000
// PON_FIXTURE launch: stub=0x000FA33E:f{2|0.5|0|1000.5} poke=0x4E30005C:0x0016F10B poke=0x4E30006C:0x0016F10B
// PON_FIXTURE launch: stub=0x000FA370:0 deref=0x0016F10B:0:16
// PON_FIXTURE launch: poke=0x40300140:{0x3F800000|0xC0000000} poke=0x40300144:{0|0x40400000} poke=0x40300148:{0x3E800000|0}
// PON_FIXTURE launch: poke=0x40300170:{0|0x40000000|0x3F800000} poke=0x40300174:{0x3F800000|0x41200000} poke=0x40300178:{0|0x3C23D70A}
// PON_FIXTURE launch: poke=0x4F000120:{0|0x40000000|0x3F800000} poke=0x4F000124:{0x3F800000|0x41200000|0x3F800000|0x3F80A3D7} poke=0x4F000128:{0|0x3C000000}
// PON_FIXTURE launch: poke=0x4F000130:{0x3F800000|0x40A00000|0x3DCCCCCD} poke=0x4F000134:{0|1|1|2}
// PON_FIXTURE launch: poke=0x4F000140:{0|0x3F800000} poke=0x4F000144:{0x3F800000|0} poke=0x4F000150:{0|1|1}
// PON_FIXTURE launch: poke=0x40000100:{0x3C888889|0x3D088889}
// PON_TEST: use=launch
PON_FUNC(0x0010151F) void SX2LevitateLaunchAction::applyAction(const void* stepInfo) {
    if (!m_world)
        return;
    m_entity->activate_001A6210();
    hkRigidBody* body = (hkRigidBody*)m_entity;
    x87 massX87 = body->m_motion->getMass();
    f32 mass = (f32)massX87;
    f32 g = (f32)(massX87 * (x87)-1.0f);
    hkVector4 force;
    force.m_quad = (hkQuadReal){g, g, g, g} * m_world->m_gravity.m_quad;
    body->activateIfInIsland();
    body->m_motion->applyForce(force);

    hkVector4 impulse = g_hkZero_0037B7C0;
    body = (hkRigidBody*)m_entity;
    hkQuadReal d = m_target.m_quad - ((hkMotionPositionView*)body->m_motion)->m_position.m_quad;
    hkQuadReal velocity = body->m_motion->m_linearVelocity.m_quad;
    f32 dt = ((const hkStepInfoTimeView*)stepInfo)->m_deltaTime;
    switch (m_mode) {
    case 0: {
        f32 k = (m_strength * dt) * mass;
        f32 kd = k * -0.1f;
        impulse.m_quad = (hkQuadReal){k, k, k, k} * d + (hkQuadReal){kd, kd, kd, kd} * velocity;
        body->activateIfInIsland();
        body->m_motion->applyLinearImpulse(impulse);
        break;
    }
    case 1: {
        hkQuadReal sq = d * d;
        f32 length2 = sq[2] + (sq[1] + sq[0]);
        hkQuadReal r0 = __builtin_ia32_rsqrtss((hkQuadReal){length2, 0.0f, 0.0f, 0.0f});
        f32 r = r0[0];
        r = (0.5f * r) * (3.0f - (length2 * r) * r);
        f32 length = length2 * r;
        hkQuadReal unit = (hkQuadReal){r, r, r, r} * d;
        f32 f = length;
        if (2.0f > length) {
            if (0.01f > length)
                f = 1000000.0f;
            f = 16.0f / ((f * f) * f);
        }
        f32 s = ((m_strength * mass) * 10.0f) / (f * f);
        force.m_quad = (hkQuadReal){s, s, s, s} * unit;
        body->activateIfInIsland();
        body->m_motion->applyForce(force);
        if (m_damp) {
            hkQuadReal p = velocity * m_dampAxis.m_quad;
            f32 along = p[2] + (p[1] + p[0]);
            f32 s2 = (((m_strength * dt) * along) * mass) * -0.2f;
            impulse.m_quad = impulse.m_quad + (hkQuadReal){s2, s2, s2, s2} * m_dampAxis.m_quad;
            body = (hkRigidBody*)m_entity;
            body->activateIfInIsland();
            body->m_motion->applyLinearImpulse(impulse);
        }
        break;
    }
    }
}

// The body is going: the controller hears about it first, then
// hkUnaryAction's handling. `this` is the hkEntityListener part (+8).
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F00014C:{0|0x40100100} poke=0x40100100:0x4E100000
// PON_TEST: poke=0x4E100008:0x0016F10B
PON_FUNC(0x00101785) void SX2LevitateLaunchAction::listener_vf02(hkEntity* entity) {
    if (m_controller)
        m_controller->ActionRemoved(this);
    hkUnaryAction::listener_vf02(entity);
}

// Slot 0 of the hkEntityListener vftable (+8): this adjustment, then the
// deleting destructor (written out: clang's thunk inlines a vector deleting
// destructor).
void* __thiscall SX2LevitateLaunchAction_DeletingDtor_001017B1(SX2LevitateLaunchAction* self, u32 flags);
PON_REF(0x001017B1, &SX2LevitateLaunchAction_DeletingDtor_001017B1);
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x001017A9) void* __thiscall SX2LevitateLaunchAction_ListenerDeletingDtor(hkEntityListener* listener,
                                                                                  u32 flags) {
    return SX2LevitateLaunchAction_DeletingDtor_001017B1((SX2LevitateLaunchAction*)((u8*)listener - 8), flags);
}
// 0x001017B1 is the deleting destructor (memory class 0x24, generated_functions.d).
