// SX2LevitateSystemController.cpp - levitation: the controllers that gather,
// lift, hold and launch bodies, their shell body and pickup region
// (0x001017D9-0x00102E24).
//
// No __FILE__ string: the file name follows the base controller class
// (hypothesis; alphabetical after SX2LevitateLaunchAction.cpp). Bounds: .rdata
// from the per-file FLT_EPSILON / FLT_MAX / pi copies at 0x0029F338 (vftables
// of SX2LevitateShellRigidBody, SX2LevitateContinuousAddRegion, the two
// controllers, the region's message, 1/sqrt(3)) to 0x0029F427; the next triple
// (0x0029F428) starts SX2Physics.cpp, whose code begins at 0x00102E25.
// See SX2LevitateSystemController.h.
#include "Matrix/Shared/havok/SX2LevitateSystemController.h"

#include "Matrix/Shared/havok/SX2LevitateLaunchAction.h"
#include "unknown/RimTrace.h"

extern "C" double cos(double x);

// Game -> Havok point (SX2CharacterController.cpp).
hkVector4* GameToHavokPoint(hkVector4* result, const hkVector4* v);   // 0x000FCABB
void hkArray_reserveMore_00184D90(void* array, int elementSize);
PON_REF(0x00184D90, &hkArray_reserveMore_00184D90);
u8 Weapon_IsGrenade_000496D5(s32 weapon);
PON_REF(0x000496D5, &Weapon_IsGrenade_000496D5);
PON_REF(0x000AF083, &SX2LevitateActor::IsPlayer_000AF083);

// Library functions (thiscall unless noted).
void __thiscall hkWorld_addWorldPostSimulationListener_001A7090(hkWorld* world, hkWorldPostSimulationListener* l);
PON_REF(0x001A7090, &hkWorld_addWorldPostSimulationListener_001A7090);
void __thiscall hkWorld_removeWorldPostSimulationListener_001A6A90(hkWorld* world, hkWorldPostSimulationListener* l);
PON_REF(0x001A6A90, &hkWorld_removeWorldPostSimulationListener_001A6A90);
hkBool* __thiscall hkWorld_removeEntity_001A9F30(hkWorld* world, hkBool* result, hkEntity* entity);
PON_REF(0x001A9F30, &hkWorld_removeEntity_001A9F30);
void __thiscall hkWorld_addEntity_001A9A10(hkWorld* world, hkEntity* entity);
PON_REF(0x001A9A10, &hkWorld_addEntity_001A9A10);
void __thiscall hkWorld_removePhantom_001A8D10(hkWorld* world, hkPhantom* phantom);
PON_REF(0x001A8D10, &hkWorld_removePhantom_001A8D10);
void __thiscall hkAabbPhantom_setAabb_001ABD20(hkAabbPhantom* phantom, const hkAabb* aabb);
PON_REF(0x001ABD20, &hkAabbPhantom_setAabb_001ABD20);
// hkEntity method with SX2Physics +0xF4 (as SX2CharacterController.cpp's 0x001A6310; meaning unknown).
void __thiscall hkEntity_Fn_001A6400(hkEntity* entity, u32 a1);
PON_REF(0x001A6400, &hkEntity_Fn_001A6400);
// SX2ObjHeaderBody method (0x0010D880): the body becomes levitated (hypothesis).
void __thiscall SX2ObjHeaderBody_Fn_0010D880(hkRigidBody* body);
PON_REF(0x0010D880, &SX2ObjHeaderBody_Fn_0010D880);
// The rigid body construction info (library constructor 0x001A6110; its
// destructor is the world-object info's 0x000FB18E).
struct hkRigidBodyCinfo {
    hkRigidBodyCinfo();     // 0x001A6110
    ~hkRigidBodyCinfo();    // 0x000FB18E
    u32 m_00;
    hkShape* m_shape;       // 0x04
    u8 m_08[0x20 - 0x08];
    hkVector4 m_position;   // 0x20
    u8 m_30[0xB4 - 0x30];
    u8 m_motionType;        // 0xB4
    u8 m_B5[0xC0 - 0xB5];
};
// The shell's shape (library: 0x0019A7E0 builds the 0x30-byte construction
// info, 0x001861E0 the 0x30-byte shape of memory class 0x22; hypothesis: a
// capsule or cylinder between two points).
struct hkShellShapeCinfo {
    hkShellShapeCinfo();    // 0x0019A7E0
    u32 m_00;
    f32 m_radius;           // 0x04
    u8 m_08[0x10 - 0x08];
    hkVector4 m_vertexA;    // 0x10
    hkVector4 m_vertexB;    // 0x20
};
class hkShellShape : public hkShape {
public:
    hkShellShape(const hkShellShapeCinfo* info);   // 0x001861E0
    u8 m_08[0x30 - 0x08];
};

// The world's collision input (+0xCC): +8 the tolerance.
struct hkCollisionInputView {
    u8 m_00[8];
    f32 m_tolerance;
};
struct hkWorldLevitateView {
    u8 m_00[0xC4];
    class hkBroadPhaseView* m_broadPhase;      // 0xC4
    u8 m_C8[0xCC - 0xC8];
    hkCollisionInputView* m_collisionInput;    // 0xCC
};
// One broad-phase hit: +4 the handle of the collidable (collidable + 0x10).
struct hkBroadPhaseHandlePair {
    u32 m_00;
    u8* m_handle;
};
class hkBroadPhaseView {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void querySingleAabb(const hkAabb* aabb, hkArray<hkBroadPhaseHandlePair>* hits);   // slot 9 (+0x24)
};
// The physics manager field these classes use (+0xF4).
struct SX2PhysicsLevitateView {
    u8 m_00[0xF4];
    u32 m_F4;
};
// The motion fields used here (hkMotion): +0x70 position, +0x80 transform.
struct hkMotionLevitateView {
    u8 m_00[0x40];
    hkVector4 m_linearVelocity;   // 0x40
    u8 m_50[0x70 - 0x50];
    hkVector4 m_position;         // 0x70
    hkTransform m_transform;      // 0x80
};
// The level object of a body (SX2RigidBody slot 12): +0x80 -> float flags +0x20.
struct SX2LevitateObjectRecord {
    u8 m_00[0x20];
    f32 m_flags;
};
struct SX2LevitateObject {
    u8 m_00[0x80];
    SX2LevitateObjectRecord* m_80;
};
// SX2ObjHeaderBody +0xD8 (0 = free; 1 levitated by the player, 2 by another actor).
struct SX2LevitateBodyView {
    u8 m_00[0xD8];
    s32 m_D8;
};

static inline f32 Rsqrt(f32 x) {
    return __builtin_ia32_rsqrtss((hkQuadReal){x, 0.0f, 0.0f, 0.0f})[0];
}
static inline f32 Dot3(hkQuadReal p) {
    return p[2] + (p[1] + p[0]);
}

// ---- Havok header code ----------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x001017D9) hkRotation* hkRotation::Assign(const hkRotation* other) {
    m_col[0] = other->m_col[0];
    m_col[1] = other->m_col[1];
    m_col[2] = other->m_col[2];
    return this;
}

// SX2RigidBody's operator delete (memory class 0x28), out of line for the
// unwinding of `new SX2LevitateShellRigidBody` (only exception handlers call it).
// PON_TEST: args=ptr ret=void poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C poke=0x40000104:{0xB4|0xFFFF}
PON_FUNC(0x001017F8) void SX2RigidBody_OperatorDelete(void* p) {
    g_hkMemory_0037B1A0->deallocateChunk(p, ((hkReferencedObject*)p)->m_memSizeAndFlags, HK_MEMCLASS_ENTITY);
}

// ---- SX2LevitateShellRigidBody --------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,int,int ret=ptr
PON_FUNC(0x00101812) SX2LevitateShellRigidBody::SX2LevitateShellRigidBody(const void* cinfo, s32 type, u32 tag)
    : SX2RigidBody(cinfo, type) {
    hkPropertyValue v;
    v.m_data = tag;
    addProperty_001AB8D0(0x13B41, v);
}
// 0x00101858 is its deleting destructor (memory class 0x28, generated_functions.d).

// The empty statement keeps clang's vftable store (MSVC restores it).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00101880) SX2LevitateShellRigidBody::~SX2LevitateShellRigidBody() {
    ;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x0010188B) hkTransformCopy* hkTransformCopy::Assign(const hkTransformCopy* other) {
    m_rotation.Assign(&other->m_rotation);
    m_translation = other->m_translation;
    return this;
}

// ---- SX2LevitateLaunchController helpers -------------------------------------------------
// PON_FIXTURE world: poke=0x4F00010C:0x40700100 poke=0x40700110:0x40800100
// PON_TEST: conv=thiscall ret=void use=world poke=0x4F000190:{0|0x40100100|0x40100100}
// PON_TEST: poke=0x40100108:{0|0x40200100} poke=0x40100106:{1|2} poke=0x40100100:0x4E100000 poke=0x4E100000:0x0016F10B
PON_FUNC(0x001018A8) void SX2LevitateLaunchController::RemoveShellBody() {
    if (m_shell) {
        if (m_shell->m_world) {
            hkBool removed;
            hkWorld_removeEntity_001A9F30(m_physics->m_world, &removed, m_shell);
        }
        m_shell->removeReference();
        m_shell = NULL;
    }
}

// PON_TEST: conv=thiscall ret=void use=world poke=0x4F00018C:{0|0x40100100|0x40100100}
// PON_TEST: poke=0x40100108:{0|0x40200100} poke=0x40100106:{1|2} poke=0x40100100:0x4E100000 poke=0x4E100000:0x0016F10B
PON_FUNC(0x001018EE) void SX2LevitateLaunchController::RemoveRegion() {
    if (m_region) {
        if (m_region->m_world)
            hkWorld_removePhantom_001A8D10(m_physics->m_world, m_region);
        m_region->removeReference();
        m_region = NULL;
    }
}

// The empty statement keeps clang's vftable store (MSVC restores it).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0010192D) SX2LevitateContinuousAddRegion::~SX2LevitateContinuousAddRegion() {
    m_controller = NULL;
}

// The three points in Havok space (w = 0), each flagged as changed.
// PON_FIXTURE point: conv=thiscall args=ptr ret=void execute=0x000FCABB
// PON_FIXTURE point: poke=0x40000100:{0x3F800000|0x42C80000} poke=0x40000104:{0|0xC1200000} poke=0x40000108:{0x40000000|0x3F000000}
// PON_TEST: use=point
PON_FUNC(0x0010193F) void SX2LevitateLaunchController::SetPoint0(const Vec3* p) {
    hkVector4 v;
    v.m_quad = (hkQuadReal){p->x, p->y, p->z, 0.0f};
    hkVector4 h;
    m_point0 = *GameToHavokPoint(&h, &v);
    m_point0Changed = 1;
}
// PON_TEST: use=point
PON_FUNC(0x0010199A) void SX2LevitateLaunchController::SetPoint1(const Vec3* p) {
    hkVector4 v;
    v.m_quad = (hkQuadReal){p->x, p->y, p->z, 0.0f};
    hkVector4 h;
    m_point1 = *GameToHavokPoint(&h, &v);
    m_point1Changed = 1;
}
// PON_TEST: use=point
PON_FUNC(0x001019F5) void SX2LevitateLaunchController::SetPoint2(const Vec3* p) {
    hkVector4 v;
    v.m_quad = (hkQuadReal){p->x, p->y, p->z, 0.0f};
    hkVector4 h;
    m_point2 = *GameToHavokPoint(&h, &v);
    m_point2Changed = 1;
}

// ---- SX2LevitateSystemController ---------------------------------------------------------
// "actions": three actions in an array at 0x4E200000 (count +0x14).
// PON_FIXTURE actions: poke=0x4F000110:0x4E200000 poke=0x4F000114:{0|1|2|3} poke=0x4F000118:{3|4|0x80000004}
// PON_FIXTURE actions: poke=0x4E200000:0x40100100 poke=0x4E200004:0x40200100 poke=0x4E200008:0x40300100
// PON_FIXTURE actions: poke=0x40100100:0x4E100000 poke=0x40200100:0x4E100000 poke=0x40300100:0x4E100000
// PON_FIXTURE actions: poke=0x4E100000:0x0016F10B poke=0x40100106:{1|2} poke=0x40200106:{2|1} poke=0x40300106:1

// An action's body went: the action leaves the list (the last one takes its
// place) and loses the list's reference (also when it was not in the list).
// PON_TEST: conv=thiscall args={0x40100100|0x40200100|0x40300100|0x40400100} ret=void use=actions
// PON_TEST: poke=0x40400100:0x4E100000 poke=0x40400106:{1|3}
PON_FUNC(0x00101A53) void SX2LevitateSystemController::ActionRemoved(SX2LevitateLaunchAction* action) {
    s32 i;
    for (i = 0; i < m_actions.m_size; i++) {
        if (m_actions.m_data[i] == action)
            break;
    }
    if (i == m_actions.m_size)
        i = -1;
    if (i != -1) {
        m_actions.m_size--;
        m_actions.m_data[i] = m_actions.m_data[m_actions.m_size];
    }
    action->removeReference();
}

// Lifting starts: every action goes into the world, the timer is set.
// PON_TEST: conv=thiscall args=float ret=void use=actions,world poke=0x4F000184:{0|0|1}
PON_FUNC(0x00101AA0) void SX2LevitateLaunchController::Start(f32 time) {
    if (m_state != 0)
        return;
    m_state = 1;
    for (SX2LevitateLaunchAction** a = m_actions.m_data; a != m_actions.m_data + m_actions.m_size; a++)
        m_physics->m_world->addAction_001A8AE0(*a);
    m_timer = time;
}

// Launch: the region goes, the target is set (point 2), every body that
// belongs to a level object is marked levitated (+0xD8 = 1 by the player, 2 by
// others; the first time also with the physics manager's filter value) and tagged with
// the actor's brain value (property 0x8B070F); grenades held by actors are
// released (their bit 3 cleared, the actor's +0x94 added to +0x90).
// PON_FIXTURE launch: conv=thiscall args=ptr,float ret=void seeds=200 use=actions,world
// PON_FIXTURE launch: stub=0x000FCABB:0x40900100 stub=0x000AF083:{0|1}
// PON_FIXTURE launch: poke=0x40100118:0x40A00100 poke=0x40200118:0x40B00100 poke=0x40300118:0x40A00100
// PON_FIXTURE launch: poke=0x40A00100:0x4EA00000 poke=0x40B00100:0x4EA00000
// PON_FIXTURE launch: poke=0x4EA00030:0x000187A3 stub=0x000187A3:{0|0x40C00100|0x40C00100|0x40C00100|0x40C00100}
// PON_FIXTURE launch: poke=0x4EA0002C:0x001B60E0 stub=0x001B60E0:{0|0x40D00100|0x40D00100} argmask=0x000187A3:0:0 argmask=0x001B60E0:0:0
// PON_FIXTURE launch: poke=0x40A001D8:{0|0|1} poke=0x40B001D8:{0|2} poke=0x40C00180:0x40E00100
// PON_FIXTURE launch: poke=0x40E00120:{0x40000000|0x40400000|0} poke=0x4F000104:0x40F00100
// PON_FIXTURE launch: poke=0x40F0016C:0x41000100 poke=0x4100015C:0x41100100 poke=0x41100198:{7|0x12345}
// PON_FIXTURE launch: stub=0x000FA44A:0x4E300000 poke=0x4E300000:{0|1}
// PON_FIXTURE launch: poke=0x40D00244:{0|0x41200100} poke=0x41200128:{5|0x31}
// PON_FIXTURE launch: stub=0x000496D5:{1|0|1} poke=0x40D00538:{0|0x41300100} poke=0x41300160:{0xFF|0x08}
// PON_FIXTURE launch: poke=0x40D00190:{5|0x10} poke=0x40D00194:{3|-1}
// PON_FIXTURE launch: poke=0x4070019C:0x7777
// PON_TEST: use=launch
PON_FUNC(0x00101AE7) void SX2LevitateLaunchController::Launch(const Vec3* target, f32 time) {
    RemoveRegion();
    m_launched = 1;
    m_timer = time;
    SetPoint2(target);
    for (SX2LevitateLaunchAction** a = m_actions.m_data; a != m_actions.m_data + m_actions.m_size; a++) {
        SX2RigidBody* body = (SX2RigidBody*)(*a)->m_entity;
        if (body->GetLoadedObject()) {
            body = (SX2RigidBody*)(*a)->m_entity;
            if (((SX2LevitateBodyView*)body)->m_D8 == 0 &&
                !((s32)((SX2LevitateObject*)body->GetLoadedObject())->m_80->m_flags & 2))
                hkEntity_Fn_001A6400((*a)->m_entity, ((SX2PhysicsLevitateView*)m_physics)->m_F4);
            u8 player = m_actor->IsPlayer_000AF083();
            ((SX2LevitateBodyView*)(*a)->m_entity)->m_D8 = player ? 1 : 2;
            SX2ObjHeaderBody_Fn_0010D880((hkRigidBody*)(*a)->m_entity);
            hkPropertyValue value;
            value.m_data = m_actor->m_16C->m_5C->m_98;
            hkEntity* entity = (*a)->m_entity;
            hkBool has;
            if (*entity->hasProperty(&has, 0x8B070F)) {
                hkPropertyValue old;
                entity->removeProperty_001AB740(&old, 0x8B070F);
            }
            (*a)->m_entity->addProperty_001AB8D0(0x8B070F, value);
        }
        SX2LevitateActor* holder = (SX2LevitateActor*)((SX2RigidBody*)(*a)->m_entity)->GetActor();
        if (holder && holder->m_144 && Weapon_IsGrenade_000496D5(holder->m_144->m_2C) && holder->m_438) {
            holder->m_438->m_60 &= 0xF7;
            holder->m_090 += holder->m_094;
        }
    }
    m_state = 3;
}

// After each step. (Original quirk: after two steps of gathering the
// controller deletes itself through its virtual destructor and goes on
// with the freed object; launching ends the same way.)
// State 3 (launched): until the timer runs out the targets follow point 2
// when it changes; then every body gets a velocity towards point 2:
// 30 * unit + (0, distance / 30 * 5, 0), and the controller is deleted.
// State 1 (lifting): bodies are lifted towards the range height over the
// remaining time; when the time is up, state 2 (with orbit: towards point 0,
// damped along point 1). State 2 (holding): without orbit the targets bob
// (cos(timer) * 0.2 above the range height); with orbit the targets follow
// points 0 / 1 when they change (original quirk: the second update is
// skipped when both changed, the list iterator is not reset). The timer
// counts down by the step time.
// PON_FIXTURE post: conv=thiscall args=ptr,ptr ret=void seeds=600 use=actions,world
// PON_FIXTURE post: poke=0x4F000188:{0|1|1|2} poke=0x4F000100:0x4E700000 poke=0x4E700000:0x0016F10B
// PON_FIXTURE post: poke=0x4F000184:{0|1|1|2|2|3|3|4} poke=0x4F00011C:{0x3F800000|0xBF800000|0|0x3E800000}
// PON_FIXTURE post: poke=0x4F000120:{0|1} poke=0x4F000140:{0|1} poke=0x4F000160:{1|0} poke=0x4F000180:{0|1}
// PON_FIXTURE post: poke=0x4F000130:{0x3F800000|0} poke=0x4F000134:0x40400000 poke=0x4F000150:{0|0x3F800000}
// PON_FIXTURE post: poke=0x4F000170:{0x41200000|0x3F800000} poke=0x4F000174:{0x40A00000|0} poke=0x4F000178:{0|0x3F000000}
// PON_FIXTURE post: poke=0x4F000108:{0x3F800000|0x40000000}
// PON_FIXTURE post: poke=0x40100118:0x40A00100 poke=0x40200118:0x40B00100 poke=0x40300118:0x40A00100
// PON_FIXTURE post: poke=0x40A0013C:0x40C00100 poke=0x40B0013C:0x40D00100
// PON_FIXTURE post: poke=0x40C00170:{0x3F800000|0x40800000} poke=0x40C00174:{0|0x3F000000} poke=0x40C00178:{0x40000000|0}
// PON_FIXTURE post: poke=0x40D00170:{0|0x40A00000} poke=0x40D00174:{0x3F800000|0xBF800000} poke=0x40D00178:0x3E800000
// PON_FIXTURE post: poke=0x40C00100:0x4EC00000 poke=0x40D00100:0x4EC00000 poke=0x4EC00050:0x0016F10B
// PON_FIXTURE post: poke=0x40A0010C:0x40E00100 poke=0x40B0010C:0x40E00100 poke=0x40E00100:0x4EE00000 poke=0x4EE00018:0x00016F108
// PON_FIXTURE post: out=0x0016F108:2@4:{0|0x3F800000|0xC0000000} stub=0x000FA370:0
// PON_FIXTURE post: poke=0x408001CC:0x40F00100 poke=0x40F00108:{0x3D4CCCCD|0}
// PON_FIXTURE post: poke=0x40100100:{0x3C888889|0x3D088889} poke=0x40100104:{0x42700000|0x41F00000}
// PON_FIXTURE post: stub=0x001F9FF4:f{0.5|1|-0.25} deref=0x0016F10B:0:16
// PON_TEST: use=post
PON_FUNC(0x00101C43) void SX2LevitateLaunchController::postSimulationCallback(void*, void* stepInfo) {
    if (m_steps >= 2)
        delete this;
    SX2LevitateLaunchAction** a = m_actions.m_data;
    const f32* step = (const f32*)stepInfo;
    switch (m_state) {
    case 0:
        m_steps++;
        break;
    case 1:
        if (0.0f > m_timer) {
            m_state = 2;
            if (m_orbit) {
                for (; a != m_actions.m_data + m_actions.m_size; a++) {
                    (*a)->m_mode = 1;
                    (*a)->m_target = m_point0;
                    (*a)->m_damp = 1;
                    (*a)->m_dampAxis = m_point1;
                }
            }
            goto hold;
        } else {
            m_steps++;
            s32 n = (s32)(step[1] * m_timer);
            if (n == 0)
                n = 1;
            if (a == m_actions.m_data + m_actions.m_size)
                break;
            f32 count = (f32)n;
            for (; a != m_actions.m_data + m_actions.m_size; a++) {
                hkVector4 p = ((hkMotionLevitateView*)(*a)->m_entity->m_motion)->m_position;
                p.m_quad[1] = (m_range - p.m_quad[1]) / count + p.m_quad[1];
                (*a)->m_target = p;
            }
        }
        break;
    case 2:
    hold:
        m_steps++;
        if (!m_orbit) {
            f32 y = (f32)(cos((double)m_timer) * (x87)0.2f);
            for (; a != m_actions.m_data + m_actions.m_size; a++) {
                hkVector4 p = ((hkMotionLevitateView*)(*a)->m_entity->m_motion)->m_position;
                p.m_quad[1] = y + m_range;
                (*a)->m_target = p;
            }
        } else {
            if (m_point0Changed) {
                m_point0Changed = 0;
                for (; a != m_actions.m_data + m_actions.m_size; a++)
                    (*a)->m_target = m_point0;
            }
            if (m_point1Changed) {
                m_point1Changed = 0;
                for (; a != m_actions.m_data + m_actions.m_size; a++)
                    (*a)->m_dampAxis = m_point1;
            }
        }
        break;
    case 3:
        if (0.0f > m_timer) {
            for (; a != m_actions.m_data + m_actions.m_size; a++) {
                hkRigidBody* body = (hkRigidBody*)(*a)->m_entity;
                hkAabb aabb;
                body->m_collidable.m_shape->getAabb(((hkMotionLevitateView*)body->m_motion)->m_transform,
                                                   ((hkWorldLevitateView*)m_physics->m_world)->m_collisionInput->m_tolerance,
                                                   aabb);
                hkVector4 bottom = ((hkMotionLevitateView*)body->m_motion)->m_position;
                bottom.m_quad[1] = aabb.m_min.m_quad[1];
                hkQuadReal d = m_point2.m_quad - bottom.m_quad;
                f32 length2 = Dot3(d * d);
                f32 r = Rsqrt(length2);
                r = (0.5f * r) * (3.0f - (length2 * r) * r);
                f32 length = length2 * r;
                hkVector4 velocity;
                velocity.m_quad = (hkQuadReal){30.0f, 30.0f, 30.0f, 30.0f} * ((hkQuadReal){r, r, r, r} * d);
                velocity.m_quad[1] = (length * 0.033333335f) * 5.0f + velocity.m_quad[1];
                body->activateIfInIsland();
                body->m_motion->setLinearVelocity(velocity);
            }
            delete this;
        } else if (m_point2Changed) {
            m_point2Changed = 0;
            for (; a != m_actions.m_data + m_actions.m_size; a++)
                (*a)->m_target = m_point2;
        }
        break;
    }
    m_timer = m_timer - step[0];
}

// The pickup region: an AABB phantom around the sphere (radius in game units).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,float,{0|1},{0|1},ptr,float ret=ptr execute=0x000FCABB
// PON_TEST: poke=0x40200100:{0x3F800000|0x42C80000} poke=0x40200104:{0|0xC1200000} poke=0x40200108:{0x40000000|0x3F000000}
// PON_TEST: poke=0x40600100:{0x3F800000|0|0x40400000} poke=0x40600104:{0|0x3F800000} poke=0x40600108:{0x3F000000|0xBF800000}
// PON_TEST: stub=0x001F9FF4:f{0.5|1|-0.25}
PON_FUNC(0x00101FBE) SX2LevitateContinuousAddRegion::SX2LevitateContinuousAddRegion(
    const hkAabbPhantomCinfo* info, SX2LevitateSystemController* controller, const Vec3* center, f32 radius,
    u8 includeHeld, u8 useCone, const Vec3* direction, f32 angle)
    : hkAabbPhantom(info) {
    m_controller = controller;
    m_includeHeld = includeHeld;
    m_radius = radius * 0.01f;
    m_useCone = useCone;
    m_cosAngle = (f32)cos((double)((x87)angle * (x87)0.017453292f));
    hkVector4 v;
    v.m_quad = (hkQuadReal){center->x, center->y, center->z, 0.0f};
    hkVector4 h;
    m_center = *GameToHavokPoint(&h, &v);
    v.m_quad = (hkQuadReal){direction->x, direction->y, direction->z, 0.0f};
    m_direction = *GameToHavokPoint(&h, &v);
    f32 r = Rsqrt(Dot3(m_direction.m_quad * m_direction.m_quad));
    m_direction.m_quad = m_direction.m_quad * (hkQuadReal){r, r, r, r};
}
// 0x00102102 is its deleting destructor (memory class 0x2C, generated_functions.d).

// A new body action (strength 30, mode 0, target = the body's position),
// kept in the list.
// PON_TEST: conv=thiscall args=ptr ret=ptr use=actions poke=0x4000013C:0x40500100
// PON_TEST: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x40600100
// PON_TEST: stub=0x00101467:this
PON_FUNC(0x0010212A) SX2LevitateLaunchAction* SX2LevitateSystemController::AddBody(hkRigidBody* body) {
    SX2LevitateLaunchAction* action = new SX2LevitateLaunchAction(
        body, this, &((hkMotionLevitateView*)body->m_motion)->m_position, 30.0f, 0);
    if (m_actions.m_size == (m_actions.m_capacityAndFlags & 0x7FFFFFFF))
        hkArray_reserveMore_00184D90(&m_actions, 4);
    m_actions.m_data[m_actions.m_size] = action;
    m_actions.m_size++;
    return action;
}

// Each body once: marked with property 0x77D5.
// PON_TEST: conv=thiscall args=ptr ret=ptr stub=0x000FA44A:0x4E300000 poke=0x4E300000:{0|1|0x100}
PON_FUNC(0x001021B1) SX2LevitateLaunchAction* SX2LevitateLaunchController::AddBody(hkRigidBody* body) {
    SX2LevitateLaunchAction* action = NULL;
    hkBool has;
    if (!*body->hasProperty(&has, 0x77D5)) {
        action = SX2LevitateSystemController::AddBody(body);
        hkPropertyValue one;
        one.m_data = 1;
        body->addProperty_001AB8D0(0x77D5, one);
    }
    return action;
}

// A body entering the region after the start: lifting adds its action to
// the world at once, holding first points it at point 0 (damped along point 1).
// PON_TEST: conv=thiscall args=ptr ret=void use=world stub=0x000FA44A:0x4E300000 poke=0x4E300000:{0|0|1}
// PON_TEST: stub=0x0010212A:0x40500100 poke=0x4F000184:{0|1|2|3|4}
// PON_TEST: poke=0x4F000130:{0x3F800000|0} poke=0x4F000150:{0x40000000|0}
PON_FUNC(0x001021F5) void SX2LevitateLaunchController::AddBodyContinuous(hkRigidBody* body) {
    hkBool has;
    if (*body->hasProperty(&has, 0x77D5))
        return;
    SX2LevitateLaunchAction* action = SX2LevitateSystemController::AddBody(body);
    hkPropertyValue one;
    one.m_data = 1;
    body->addProperty_001AB8D0(0x77D5, one);
    switch (m_state) {
    case 1:
        break;
    case 2:
        action->m_mode = 1;
        action->m_target = m_point0;
        action->m_damp = 1;
        action->m_dampAxis = m_point1;
        break;
    case 3:
        RimTrace("The phantom should be gone at this stage!!\n");
        return;
    default:
        return;
    }
    m_physics->m_world->addAction_001A8AE0(action);
}

// A collidable enters the region: rigid bodies that are not keyframed or
// fixed (motion types 7 / 6), not held types 3 / 4 unless allowed, inside
// the sphere and (with the cone) within the angle are added; grenades held
// by actors get bit 3 of their state set.
// PON_FIXTURE region: conv=thiscall args=ptr,int ret=void seeds=400
// PON_FIXTURE region: poke=0x40000118:{1|1|1|2} poke=0x40000120:0x40100100
// PON_FIXTURE region: poke=0x4010013C:0x40200100 poke=0x40200100:0x4E200000 poke=0x4E200018:0x001ACCA0
// PON_FIXTURE region: stub=0x001ACCA0:{0|7|6|1|0|2|0} argmask=0x001ACCA0:0:0 argmask=0x001ACCA0:1:0
// PON_FIXTURE region: argmask=0x001ACCA0:2:0 argmask=0x001ACCA0:3:0 argmask=0x001ACCA0:4:0 argmask=0x001ACCA0:5:0
// PON_FIXTURE region: argmask=0x001ACCA0:6:0 argmask=0x001ACCA0:7:0
// PON_FIXTURE region: poke=0x401001A0:{1|3|4|8} poke=0x4F0001B4:{0|1|2} poke=0x4F0001B5:{0|1}
// PON_FIXTURE region: poke=0x4F0001B0:{0x3F800000|0x40000000|0x3E800000}
// PON_FIXTURE region: poke=0x4F0001A0:{0|0x3F800000} poke=0x4F0001A4:{0|0x3F000000} poke=0x4F0001A8:{0|0xBF800000}
// PON_FIXTURE region: poke=0x40200170:{0x3F000000|0x3F800000|0} poke=0x40200174:{0|0x3F000000} poke=0x40200178:{0|0x3E800000|0x7FC00000}
// PON_FIXTURE region: poke=0x4F0001C0:{0x3F800000|0} poke=0x4F0001C4:{0|0x3F800000} poke=0x4F0001C8:0
// PON_FIXTURE region: poke=0x4F0001D0:{0x3F000000|0|0xBF800000}
// PON_FIXTURE region: poke=0x4F000190:0x40300100 poke=0x40100100:0x4E100000 poke=0x4E10002C:0x001B60E0
// PON_FIXTURE region: stub=0x001B60E0:{0|0x40400100|0x40400100} argmask=0x001B60E0:0:0 argmask=0x001B60E0:1:0
// PON_FIXTURE region: argmask=0x001B60E0:2:0 argmask=0x001B60E0:3:0 argmask=0x001B60E0:4:0 argmask=0x001B60E0:5:0
// PON_FIXTURE region: argmask=0x001B60E0:6:0 argmask=0x001B60E0:7:0
// PON_FIXTURE region: poke=0x40400244:{0|0x40500100} poke=0x40500128:{5|0x31} stub=0x000496D5:{1|0}
// PON_FIXTURE region: poke=0x40400538:{0|0x40600100} poke=0x40600160:{0|0xF7}
// PON_TEST: use=region
PON_FUNC(0x00102278) void SX2LevitateContinuousAddRegion::addOverlappingCollidable(hkCollidable* collidable, int) {
    f32 radius2 = m_radius * m_radius;
    hkRigidBody* body = hkGetRigidBody(collidable);
    if (!body)
        return;
    if (body->m_motion->getType() == 7)
        return;
    if (body->m_motion->getType() == 6)
        return;
    if (m_includeHeld != 1) {
        s32 type = ((SX2RigidBody*)body)->m_type;
        if (type == 3 || type == 4)
            return;
    }
    hkQuadReal d = ((hkMotionLevitateView*)body->m_motion)->m_position.m_quad - m_center.m_quad;
    hkQuadReal sq = d * d;
    f32 distance2 = Dot3(sq);
    if (!(radius2 >= distance2))
        return;
    if (m_useCone) {
        f32 length2 = Dot3(sq);
        f32 r = Rsqrt(length2);
        r = (0.5f * r) * (3.0f - (length2 * r) * r);
        f32 dot = Dot3(((hkQuadReal){r, r, r, r} * d) * m_direction.m_quad);
        if (!(dot >= m_cosAngle))
            return;
    }
    ((SX2LevitateLaunchController*)m_controller)->AddBodyContinuous(body);
    SX2LevitateActor* holder = (SX2LevitateActor*)((SX2RigidBody*)body)->GetActor();
    if (holder && holder->m_144 && Weapon_IsGrenade_000496D5(holder->m_144->m_2C) && holder->m_438)
        holder->m_438->m_60 |= 8;
}

// Out-of-line hkArray destructors (4- and 8-byte elements) for the unwinding
// of frames holding arrays: storage the array owns (capacity word >= 0) is
// returned to memory class 0x12.
// PON_TEST: conv=thiscall ret=void poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: poke=0x4F000108:{0|4|0x80000004|0x10|-1}
PON_FUNC(0x0010241F) void __thiscall hkArray_Destructor4(hkArray<u32>* array) {
    if (array->m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(array->m_data, (array->m_capacityAndFlags & 0x7FFFFFFF) * 4, 0x12);
}
// PON_TEST: conv=thiscall ret=void poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_TEST: poke=0x4F000108:{0|4|0x80000004|0x10|-1}
PON_FUNC(0x00102443) void __thiscall hkArray_Destructor8(hkArray<hkProperty>* array) {
    if (array->m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(array->m_data, (array->m_capacityAndFlags & 0x7FFFFFFF) * 8, 0x12);
}

// PON_TEST: conv=thiscall args=ptr,ptr,float ret=ptr poke=0x40100110:0x40800100
PON_FUNC(0x00102467) SX2LevitateSystemController::SX2LevitateSystemController(SX2LevitateActor* actor,
                                                                             SX2Physics* physics, f32 range) {
    m_actor = actor;
    m_range = range * 0.01f;
    m_physics = physics;
    m_actions.m_data = NULL;
    m_actions.m_size = 0;
    m_actions.m_capacityAndFlags = (s32)0x80000000;
    hkWorld_addWorldPostSimulationListener_001A7090(physics->m_world, this);
}

// Out of the world and the actions (each loses the list's reference), the
// list storage freed, the actor's link cleared.
// The second storage release is dead: the capacity word was just set to
// 0x80000000 and only the actor store (+0x470, a pointer of another type)
// comes in between, so the test at 0x0010257A always skips
// 0x0010257E-0x00102591.
// PON_TEST: conv=thiscall ret=void use=actions,world poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C dead=0x0010257E-0x00102591
// PON_TEST: poke=0x4010010C:{0|0x40800100} poke=0x4020010C:{0x40800100|0} poke=0x4030010C:0 poke=0x4F000104:0x40900100
PON_FUNC(0x001024CC) SX2LevitateSystemController::~SX2LevitateSystemController() {
    hkWorld_removeWorldPostSimulationListener_001A6A90(m_physics->m_world, this);
    for (SX2LevitateLaunchAction** a = m_actions.m_data; a != m_actions.m_data + m_actions.m_size; a++) {
        if ((*a)->m_world)
            m_physics->m_world->removeAction_001A6A50(*a);
        (*a)->removeReference();
    }
    if (!(m_actions.m_capacityAndFlags & 0x80000000))
        g_hkMemory_0037B1A0->deallocateChunk(m_actions.m_data, (m_actions.m_capacityAndFlags & 0x7FFFFFFF) * 4, 0x12);
    m_actions.m_data = NULL;
    m_actions.m_size = 0;
    m_actions.m_capacityAndFlags = (s32)0x80000000;
    m_physics = NULL;
    m_actor->m_470 = NULL;
    if (!(m_actions.m_capacityAndFlags & 0x80000000))
        g_hkMemory_0037B1A0->deallocateChunk(m_actions.m_data, (m_actions.m_capacityAndFlags & 0x7FFFFFFF) * 4, 0x12);
}

// Unless launched, the bodies stop rising (vertical velocity 0); the bodies
// lose their marker property; region and shell go.
// PON_TEST: conv=thiscall ret=void use=actions,world poke=0x4F000104:0x40900100 poke=0x4F000194:{0|1}
// PON_TEST: poke=0x40100118:0x40A00100 poke=0x40200118:0x40A00100 poke=0x40300118:0x40A00100
// PON_TEST: poke=0x40A0013C:0x40C00100 poke=0x40C00140:{0x3F800000|0} poke=0x40C00144:0x40000000 poke=0x40C00148:0x3E800000
// PON_TEST: poke=0x40C00100:0x4EC00000 poke=0x4EC00050:0x0016F10B stub=0x000FA370:0 deref=0x0016F10B:0:16
PON_FUNC(0x001025AB) SX2LevitateLaunchController::~SX2LevitateLaunchController() {
    m_actor->m_levitating = 0;
    for (SX2LevitateLaunchAction** a = m_actions.m_data; a != m_actions.m_data + m_actions.m_size; a++) {
        if (!m_launched) {
            hkVector4 velocity = ((hkMotionLevitateView*)(*a)->m_entity->m_motion)->m_linearVelocity;
            velocity.m_quad[1] = 0.0f;
            hkRigidBody* body = (hkRigidBody*)(*a)->m_entity;
            body->activateIfInIsland();
            body->m_motion->setLinearVelocity(velocity);
        }
        hkPropertyValue old;
        (*a)->m_entity->removeProperty_001AB740(&old, 0x77D5);
    }
    RemoveRegion();
    RemoveShellBody();
    m_actor->IsPlayer_000AF083();
}

// Adds every body in the sphere (and cone) through slot 3, found with a
// broad-phase AABB query. Original quirk: the cone test compares cos(angle)
// with the dot product against the direction scaled by the radius.
// PON_FIXTURE sphere: conv=thiscall args=ptr,float,{0|1|2},{0|1},ptr,float ret=void seeds=300 use=world
// PON_FIXTURE sphere: execute=0x000FCABB stub=0x001F9FF4:f{0.5|1|-0.25}
// PON_FIXTURE sphere: poke=0x40000100:{0x3F800000|0} poke=0x40000104:{0|0x42C80000} poke=0x40000108:0x40000000
// PON_FIXTURE sphere: poke=0x40400100:{0x3F800000|0} poke=0x40400104:{0x3F800000|0} poke=0x40400108:0x3F000000
// PON_FIXTURE sphere: poke=0x408001C4:0x40900100 poke=0x40900100:0x4E900000 poke=0x4E900024:0x0016F111
// PON_FIXTURE sphere: out=0x0016F111:1@0:0x4EA00000 out=0x0016F111:1@4:{0|1|2|3} out=0x0016F111:1@8:{4|0x80000004}
// PON_FIXTURE sphere: poke=0x4EA00004:{0|0x40A00110} poke=0x4EA0000C:0x40A00110 poke=0x4EA00014:0x40B00110 poke=0x4EA0001C:0
// PON_FIXTURE sphere: poke=0x40A00118:{1|1|2} poke=0x40B00118:{1|0} poke=0x40A00120:0x40C00100 poke=0x40B00120:0x40D00100
// PON_FIXTURE sphere: poke=0x40C0013C:0x40E00100 poke=0x40D0013C:0x40E00100 poke=0x40E00100:0x4EE00000 poke=0x4EE00018:0x001ACCA0
// PON_FIXTURE sphere: stub=0x001ACCA0:{0|7|0|6|0|0|1} argmask=0x001ACCA0:0:0
// PON_FIXTURE sphere: poke=0x40C001A0:{1|3|4} poke=0x40D001A0:{4|8}
// PON_FIXTURE sphere: poke=0x40E00170:{0x3F000000|0|0x40A00000} poke=0x40E00174:{0|0x3F000000} poke=0x40E00178:{0x3E800000|0}
// PON_FIXTURE sphere: poke=0x4F000100:0x4E400000 poke=0x4E40000C:0x0016F10B
// PON_FIXTURE sphere: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_FIXTURE sphere: deref=0x0016F111:0:32
// PON_TEST: use=sphere
PON_FUNC(0x0010267E) void SX2LevitateSystemController::AddBodiesInSphere(const Vec3* center, f32 radius, u8 includeHeld,
                                                                       u8 useCone, const Vec3* direction, f32 angle) {
    f32 r = radius * 0.01f;
    hkVector4 v;
    v.m_quad = (hkQuadReal){center->x, center->y, center->z, 0.0f};
    hkVector4 c;
    GameToHavokPoint(&c, &v);
    v.m_quad = (hkQuadReal){direction->x, direction->y, direction->z, 0.0f};
    hkVector4 dir;
    GameToHavokPoint(&dir, &v);
    f32 rs = Rsqrt(Dot3(dir.m_quad * dir.m_quad));
    dir.m_quad = (hkQuadReal){r, r, r, r} * (dir.m_quad * (hkQuadReal){rs, rs, rs, rs});
    hkQuadReal extent = (hkQuadReal){r, r, r, 0.0f};
    hkAabb aabb;
    aabb.m_min.m_quad = c.m_quad - extent;
    aabb.m_max.m_quad = c.m_quad + extent;
    hkArray<hkBroadPhaseHandlePair> hits;
    hits.m_data = NULL;
    hits.m_size = 0;
    hits.m_capacityAndFlags = (s32)0x80000000;
    ((hkWorldLevitateView*)m_physics->m_world)->m_broadPhase->querySingleAabb(&aabb, &hits);
    f32 cosAngle = (f32)cos((double)((x87)angle * (x87)0.017453292f));
    f32 radius2 = r * r;
    for (s32 i = 0; i < hits.m_size; i++) {
        u8* handle = hits.m_data[i].m_handle;
        hkCollidable* collidable = handle ? (hkCollidable*)(handle - 0x10) : NULL;
        // (The original reads through a NULL collidable too; the empty asm
        // keeps clang from exploiting that.)
        __asm__("" : "+r"(collidable));
        hkRigidBody* body = hkGetRigidBody(collidable);
        if (!body)
            continue;
        if (body->m_motion->getType() == 7)
            continue;
        if (body->m_motion->getType() == 6)
            continue;
        if (includeHeld != 1) {
            s32 type = ((SX2RigidBody*)body)->m_type;
            if (type == 3 || type == 4)
                continue;
        }
        hkQuadReal d = ((hkMotionLevitateView*)body->m_motion)->m_position.m_quad - c.m_quad;
        hkQuadReal sq = d * d;
        if (!(radius2 >= Dot3(sq)))
            continue;
        if (useCone) {
            f32 length2 = Dot3(sq);
            f32 rn = Rsqrt(length2);
            rn = (0.5f * rn) * (3.0f - (length2 * rn) * rn);
            f32 dot = Dot3(((hkQuadReal){rn, rn, rn, rn} * d) * dir.m_quad);
            if (cosAngle > dot)
                continue;
        }
        AddBody(body);
    }
    if (hits.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(hits.m_data, (hits.m_capacityAndFlags & 0x7FFFFFFF) * 8, 0x12);
}

// The pickup region (once): an AABB phantom on collision layer 11 over the
// sphere's box, added to the world, then shrunk to the box inside the sphere
// (half extent r / sqrt(3)).
// PON_TEST: conv=thiscall args=ptr,float,{0|1},{0|1},ptr,float ret=void use=world
// PON_TEST: poke=0x4F00018C:{0|0|0x40500100} execute=0x000FCABB
// PON_TEST: poke=0x40000100:{0x3F800000|0} poke=0x40000104:{0|0x42C80000} poke=0x40000108:0x40000000
// PON_TEST: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x40600100
// PON_TEST: stub=0x00101FBE:this deref=0x00101FBE:0@0x20:32 deref=0x00101FBE:0:4 deref=0x001ABD20:0:32
PON_FUNC(0x001029EC) void SX2LevitateLaunchController::CreateRegion(const Vec3* center, f32 radius, u8 includeHeld,
                                                                  u8 useCone, const Vec3* direction, f32 angle) {
    if (m_region)
        return;
    hkVector4 v;
    v.m_quad = (hkQuadReal){center->x, center->y, center->z, 0.0f};
    hkVector4 c;
    GameToHavokPoint(&c, &v);
    hkAabbPhantomCinfo info;
    f32 r = radius * 0.01f;
    hkQuadReal extent = (hkQuadReal){r, r, r, 0.0f};
    info.m_aabbMin.m_quad = c.m_quad - extent;
    info.m_aabbMax.m_quad = c.m_quad + extent;
    info.m_00 = 0xB;
    m_region = new SX2LevitateContinuousAddRegion(&info, this, center, radius, includeHeld, useCone, direction,
                                                  angle);
    m_physics->m_world->addPhantom_001A8BE0(m_region);
    f32 k = 0.57735002f;
    hkQuadReal small = (hkQuadReal){k, k, k, k} * extent;
    hkAabb box;
    box.m_min.m_quad = c.m_quad - small;
    box.m_max.m_quad = c.m_quad + small;
    hkAabbPhantom_setAabb_001ABD20(m_region, &box);
}

// The keyframed shell around the actor (once): a shape between (0, 0, 0) and
// (0, scale * 0.01 + 0.8, 0) of radius scale * 0.03, a body of type 5 at the
// actor's position (+0xD8), motion type 7, tagged 0x22 for the player, else 0x23.
// PON_TEST: conv=thiscall ret=void use=world poke=0x4F000190:{0|0|0x40500100}
// PON_TEST: poke=0x4F000104:0x40900100 poke=0x409001AC:{0x42C80000|0x3F800000} poke=0x409001D8:{0x3F800000|0}
// PON_TEST: poke=0x409001DC:0x40000000 poke=0x409001E0:{0|0xC0400000} execute=0x000FCABB stub=0x000AF083:{0|1}
// PON_TEST: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:{0x40600100|0x40700100}
// PON_TEST: stub=0x001861E0:this stub=0x00101812:this poke=0x40600106:{1|2} poke=0x40600100:0x4E600000
// PON_TEST: poke=0x40700106:{1|2} poke=0x40700100:0x4E600000
// PON_TEST: poke=0x4E600000:0x0016F10B deref=0x001861E0:0@4:4 deref=0x001861E0:0@0x10:32
// PON_TEST: deref=0x00101812:0@4:4 deref=0x00101812:0@0x20:16
PON_FUNC(0x00102B83) void SX2LevitateLaunchController::CreateShellBody() {
    if (m_shell)
        return;
    hkShellShapeCinfo shapeInfo;
    shapeInfo.m_vertexA.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    shapeInfo.m_vertexB.m_quad = (hkQuadReal){0.0f, m_actor->m_scale * 0.01f + 0.8f, 0.0f, 0.0f};
    shapeInfo.m_radius = m_actor->m_scale * 0.03f;
    hkShellShape* shape = new hkShellShape(&shapeInfo);
    hkRigidBodyCinfo info;
    hkVector4 v;
    v.m_quad = (hkQuadReal){((const Vec3*)((u8*)m_actor + 0xD8))->x, ((const Vec3*)((u8*)m_actor + 0xD8))->y,
                            ((const Vec3*)((u8*)m_actor + 0xD8))->z, 0.0f};
    hkVector4 h;
    info.m_position = *GameToHavokPoint(&h, &v);
    info.m_shape = shape;
    info.m_motionType = 7;
    if (m_actor->IsPlayer_000AF083())
        m_shell = new SX2LevitateShellRigidBody(&info, 5, 0x22);
    else
        m_shell = new SX2LevitateShellRigidBody(&info, 5, 0x23);
    hkWorld_addEntity_001A9A10(m_physics->m_world, m_shell);
    shape->removeReference();
}

// PON_TEST: conv=thiscall args=ptr,ptr,float,{0|1},ptr,ptr ret=ptr stub=0x00102467:this
// PON_TEST: poke=0x4F000104:0x40000100
PON_FUNC(0x00102D7C) SX2LevitateLaunchController::SX2LevitateLaunchController(SX2LevitateActor* actor,
                                                                             SX2Physics* physics, f32 range, u8 orbit,
                                                                             const Vec3* point0, const Vec3* point1)
    : SX2LevitateSystemController(actor, physics, range) {
    m_timer = 0.0f;
    m_orbit = orbit;
    m_point0Changed = 1;
    m_point1Changed = 1;
    m_point2 = g_hkZero_0037B7C0;
    m_point2Changed = 0;
    m_state = 0;
    m_steps = 0;
    m_region = NULL;
    m_shell = NULL;
    m_launched = 0;
    actor->m_levitating = 1;
    SetPoint0(point0);
    SetPoint1(point1);
    CreateShellBody();
}
// 0x001029B4 / 0x001029D0 are the controllers' deleting destructors (global
// operator delete, generated_functions.d).
