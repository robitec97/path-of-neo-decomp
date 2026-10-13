// SX2RigidBody.h - Shiny's rigid body base class (RTTI SX2RigidBody, vftable
// 0x0029FA9C) and SX2ActorBody, the body of an actor (RTTI SX2ActorBody,
// vftable 0x0029EA34).
//
// SX2RigidBody's own code (constructor 0x0010CE79, destructor 0x0010CEB7,
// deleting destructor 0x0010D02E) lies in another translation unit; only what
// the havok files here need is declared. Its virtual slots 5-21 are Shiny's
// (slots 0-4 are Havok's). Slot names are the generated vfNN names unless the
// use is clear; the inline ones whose out-of-line copies lie in SX2ActorBody.cpp
// are marked.
#pragma once
#include "Matrix/Shared/havok/HavokLib.h"
#include "unknown/VectorMath.h"

class SX2Physics;

// The fields of a game actor (SX2Actor, ActorSystem\SX2Actor.cpp; see also
// Matrix/Shared/General/SX3Player.h) that the havok files use.
struct SX2ActorPhysicsView {
    u8 m_000[0x40];
    Mat4 m_matrix;            // 0x40: the actor's matrix (row 3 = position, 0x70)
    u8 m_080[0x94 - 0x80];
    s32 m_094;                // 0x94: SX2BroadPhaseBorder kills the actor only while > 1
    u8 m_098[0xCC - 0x98];
    Vec3 m_0CC;               // 0xCC: position
    u8 m_0D8[0xE4 - 0xD8];
    Vec3 m_0E4;               // 0xE4: position + row 2 * linear velocity (SX2ActorBody::vf05)
    u8 m_0F0[0x144 - 0xF0];
    const u8* m_144;          // 0x144: record whose +4 is the actor's name
    u8 m_148[0x178 - 0x148];
    void* m_ai;               // 0x178: passed to the damage function (SX2BroadPhaseBorder)
    u8 m_17C[0x468 - 0x17C];
    u32 m_468;                // 0x468: cleared by ~SX2ActorBody
    class SX2ActorBody* m_body;   // 0x46C: cleared by ~SX2ActorBody; SX2Physics removes it (0x00105000)
};
PON_OFFSET(SX2ActorPhysicsView, m_matrix, 0x40);
PON_OFFSET(SX2ActorPhysicsView, m_0E4, 0xE4);
PON_OFFSET(SX2ActorPhysicsView, m_ai, 0x178);
PON_OFFSET(SX2ActorPhysicsView, m_body, 0x46C);

// The game's physics manager (RTTI SX2Physics, vftable 0x0029F560; its code is
// around 0x00103000-0x00105A00). +0x10 is the hkWorld. Methods descriptive.
class SX2Physics {
public:
    void RemoveRigidBody_00104304(hkRigidBody* body);       // queues the body (array at +0x44)
    void RemoveLoadedObject_001043ED(void* object, s32 a2);
    void RemoveActorBody_00105000(SX2ActorPhysicsView* actor);   // its m_body, if any

    u8 m_00[0x10];
    hkWorld* m_world;     // 0x10
};
PON_OFFSET(SX2Physics, m_world, 0x10);
PON_REF(0x00104304, &SX2Physics::RemoveRigidBody_00104304);
PON_REF(0x001043ED, &SX2Physics::RemoveLoadedObject_001043ED);
PON_REF(0x00105000, &SX2Physics::RemoveActorBody_00105000);

class SX2RigidBody : public hkRigidBody {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_ENTITY)

    SX2RigidBody(const void* cinfo, s32 type);   // 0x0010CE79
    ~SX2RigidBody();                             // 0x0010CEB7

    virtual void vf05() = 0;                     // SX2ActorBody: copies the body's state to the actor
    virtual void vf06(SX2Physics* physics);      // 0x0016F10B (empty)
    virtual void vf07(s32 a, s32 b);             // 0x0016F111 (empty)
    virtual bool vf08(s32 a, s32 b);             // 0x000FA16F: false (SX2ActorBody.cpp)
    virtual void vf09(s32 a);                    // 0x0016F10B (empty)
    virtual bool vf0A();                         // 0x00018760: false
    virtual SX2ActorPhysicsView* GetActor() = 0;     // slot 11
    virtual void* GetLoadedObject() = 0;             // slot 12: object with "%s loaded object" messages
    virtual void vf0D(s32 a);                    // 0x0016F10B (empty)
    virtual s32 vf0E();                          // 0x000187A3: 0
    virtual bool vf0F(s32 a);                    // 0x000FA174: false (SX2ActorBody.cpp)
    virtual void vf10();                         // 0x0010CEC2 (SX2RigidBody's file)
    virtual s32 vf11();                          // 0x000187A3: 0
    virtual s32 vf12();                          // 0x000187A3: 0
    virtual s32 vf13();                          // 0x000FA179: -1 (SX2ActorBody.cpp)
    virtual s32 vf14();                          // 0x000FA179 (the same code, folded)
    virtual s32 vf15();                          // 0x000FA179 (the same code, folded)

    s32 m_type;            // 0xA0: constructor argument (SX2ActorBody passes 7)
    s32 m_A4;              // 0xA4: -1
    s32 m_A8;              // 0xA8: -1
    u8 m_AC;               // 0xAC: 0
    u8 m_AD[3];
    u32 m_B0;              // 0xB0: 0
};
PON_OFFSET(SX2RigidBody, m_type, 0xA0);
PON_OFFSET(SX2RigidBody, m_B0, 0xB0);

class SX2ActorBody : public SX2RigidBody {
public:
    SX2ActorBody(const void* cinfo);              // 0x000FA134
    ~SX2ActorBody();                              // 0x000FA184

    void vf05() override;                         // 0x000FA1AB
    void vf06(SX2Physics* physics) override;      // 0x000FA2D8
    SX2ActorPhysicsView* GetActor() override;     // 0x000FA17D
    void* GetLoadedObject() override;             // 0x000187A3: NULL (folded, another file)

    Vec3 m_offset;                  // 0xB4: body origin relative to the actor, in actor space
    SX2ActorPhysicsView* m_actor;   // 0xC0
    u32 m_C4;                       // 0xC4: 0
    u8 m_C8;                        // 0xC8: 0
};
PON_OFFSET(SX2ActorBody, m_offset, 0xB4);
PON_OFFSET(SX2ActorBody, m_actor, 0xC0);
PON_OFFSET(SX2ActorBody, m_C8, 0xC8);
