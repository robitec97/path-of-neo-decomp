// SX2LevitateSystemController.h - the levitation ("Neo's telekinesis") classes
// of 0x001017D9-0x00102E24: RTTI SX2LevitateShellRigidBody (vftable
// 0x0029F34C), SX2LevitateContinuousAddRegion (0x0029F3A8, an hkAabbPhantom),
// SX2LevitateSystemController (0x0029F400, an hkWorldPostSimulationListener)
// and SX2LevitateLaunchController (0x0029F414). Class names from RTTI; field
// and method names are descriptive (hypotheses).
#pragma once
#include "Matrix/Shared/havok/HavokLib.h"
#include "Matrix/Shared/havok/SX2RigidBody.h"
#include "Matrix/Shared/havok/SX2ContactEventHandler.h"
#include "unknown/Vec3.h"

class SX2LevitateLaunchAction;
class SX2LevitateSystemController;

// Havok header code emitted here: copies of a rotation (3 columns) and a
// transform (0x001017D9 / 0x0010188B).
struct hkRotation {
    hkVector4 m_col[3];
    hkRotation* Assign(const hkRotation* other);      // 0x001017D9 (operator=, returns this)
};
struct hkTransformCopy {
    hkRotation m_rotation;
    hkVector4 m_translation;
    hkTransformCopy* Assign(const hkTransformCopy* other);   // 0x0010188B (operator=, returns this)
};

// ---- the game actor fields these classes use (SX2Actor; hypotheses) ---------------
struct SX2LevitateBrain5C {
    u8 m_00[0x98];
    s32 m_98;
};
struct SX2LevitateBrain {
    u8 m_00[0x5C];
    SX2LevitateBrain5C* m_5C;
};
struct SX2LevitateWeapon {
    u8 m_00[0x2C];
    s32 m_2C;   // weapon id (Weapon_IsGrenade)
};
struct SX2LevitateGrenade {
    u8 m_00[0x60];
    u8 m_60;    // bit 3: held by the levitation
};
struct SX2LevitateActor {
    u8 IsPlayer_000AF083();   // this == GamePointers::playerActor

    u8 m_000[0x90];
    s32 m_090;
    s32 m_094;
    u8 m_098[0x144 - 0x98];
    SX2LevitateWeapon* m_144;            // 0x144
    u8 m_148[0x16C - 0x148];
    SX2LevitateBrain* m_16C;             // 0x16C
    u8 m_170[0x1AC - 0x170];
    f32 m_scale;                         // 0x1AC
    u8 m_1B0[0x438 - 0x1B0];
    SX2LevitateGrenade* m_438;           // 0x438
    u8 m_43C[0x470 - 0x43C];
    SX2LevitateSystemController* m_470;  // 0x470: cleared by the controller's destructor
    u8 m_levitating;                     // 0x474
};
PON_OFFSET(SX2LevitateActor, m_scale, 0x1AC);
PON_OFFSET(SX2LevitateActor, m_470, 0x470);
PON_OFFSET(SX2LevitateActor, m_levitating, 0x474);

// ---- SX2LevitateShellRigidBody --------------------------------------------------------
// A keyframed body around the levitating actor (0xB4 bytes, memory class 0x28),
// tagged with property 0x13B41 (0x22 for the player, 0x23 for others).
class SX2LevitateShellRigidBody : public SX2RigidBody {
public:
    SX2LevitateShellRigidBody(const void* cinfo, s32 type, u32 tag);   // 0x00101812
    ~SX2LevitateShellRigidBody();                                     // 0x00101880
    void vf05() override;                         // 0x00023ECD (empty, folded)
    SX2ActorPhysicsView* GetActor() override;     // 0x000187A3: NULL (folded)
    void* GetLoadedObject() override;             // 0x000187A3: NULL (folded)
};

// ---- SX2LevitateContinuousAddRegion -----------------------------------------------------
// An AABB phantom around a sphere: bodies inside the sphere (and, optionally,
// within a cone) are handed to the controller as they enter.
class SX2LevitateContinuousAddRegion : public hkAabbPhantom {
public:
    // 0x00101FBE
    SX2LevitateContinuousAddRegion(const hkAabbPhantomCinfo* info, SX2LevitateSystemController* controller,
                                   const Vec3* center, f32 radius, u8 includeHeld, u8 useCone,
                                   const Vec3* direction, f32 angle);
    ~SX2LevitateContinuousAddRegion();                                      // 0x0010192D
    void addOverlappingCollidable(hkCollidable* collidable, int a2) override;   // 0x00102278

    SX2LevitateSystemController* m_controller;   // 0x90
    u8 m_94[0xA0 - 0x94];
    hkVector4 m_center;        // 0xA0 (Havok space)
    f32 m_radius;              // 0xB0 (Havok units)
    u8 m_includeHeld;          // 0xB4: 1 = also bodies of types 3 and 4
    u8 m_useCone;              // 0xB5
    u8 m_B6[0xC0 - 0xB6];
    hkVector4 m_direction;     // 0xC0: normalized (rsqrt, no refinement)
    f32 m_cosAngle;            // 0xD0
    u8 m_D4[0xE0 - 0xD4];
};
PON_OFFSET(SX2LevitateContinuousAddRegion, m_controller, 0x90);
PON_OFFSET(SX2LevitateContinuousAddRegion, m_center, 0xA0);
PON_OFFSET(SX2LevitateContinuousAddRegion, m_cosAngle, 0xD0);
PON_SIZE(SX2LevitateContinuousAddRegion, 0xE0);

// ---- SX2LevitateSystemController ---------------------------------------------------------
// Collects the bodies an actor levitates, one SX2LevitateLaunchAction each.
// Global operator new / delete (0x98 bytes for the launch controller).
class SX2LevitateSystemController : public hkWorldPostSimulationListener {
public:
    SX2LevitateSystemController(SX2LevitateActor* actor, SX2Physics* physics, f32 range);   // 0x00102467
    ~SX2LevitateSystemController();                                                      // 0x001024CC
    // slot 1 (postSimulationCallback) is pure here
    virtual void ActionRemoved(SX2LevitateLaunchAction* action);                         // slot 2: 0x00101A53
    virtual SX2LevitateLaunchAction* AddBody(hkRigidBody* body);                         // slot 3: 0x0010212A

    // Adds every body inside the sphere (and cone) through slot 3.
    void AddBodiesInSphere(const Vec3* center, f32 radius, u8 includeHeld, u8 useCone, const Vec3* direction,
                           f32 angle);                                                  // 0x0010267E

    SX2LevitateActor* m_actor;                 // 0x04
    f32 m_range;                               // 0x08: argument * 0.01 (Havok units)
    SX2Physics* m_physics;                     // 0x0C
    hkArray<SX2LevitateLaunchAction*> m_actions;   // 0x10
    f32 m_timer;                               // 0x1C
};
PON_OFFSET(SX2LevitateSystemController, m_actions, 0x10);
PON_OFFSET(SX2LevitateSystemController, m_timer, 0x1C);

// ---- SX2LevitateLaunchController ----------------------------------------------------------
// States (+0x84): 0 gathering, 1 lifting (to point 0), 2 hold (towards point
// 1, damped), 3 launched (towards point 2 until the timer runs out).
class SX2LevitateLaunchController : public SX2LevitateSystemController {
public:
    // Global operator delete (the class is 16-byte aligned: without this clang
    // would use the aligned delete in the deleting destructor).
    static void operator delete(void* p) {
        ::operator delete(p);
    }
    SX2LevitateLaunchController(SX2LevitateActor* actor, SX2Physics* physics, f32 range, u8 orbit,
                                const Vec3* point0, const Vec3* point1);   // 0x00102D7C
    ~SX2LevitateLaunchController();                                      // 0x001025AB
    void postSimulationCallback(void* world, void* stepInfo) override;   // 0x00101C43
    SX2LevitateLaunchAction* AddBody(hkRigidBody* body) override;        // 0x001021B1

    void Start(f32 time);                                                // 0x00101AA0
    void AddBodyContinuous(hkRigidBody* body);                           // 0x001021F5
    void Launch(const Vec3* target, f32 time);                           // 0x00101AE7
    void SetPoint0(const Vec3* p);                                       // 0x0010193F
    void SetPoint1(const Vec3* p);                                       // 0x0010199A
    void SetPoint2(const Vec3* p);                                       // 0x001019F5
    void RemoveShellBody();                                              // 0x001018A8
    void RemoveRegion();                                                 // 0x001018EE
    void CreateShellBody();                                              // 0x00102B83
    void CreateRegion(const Vec3* center, f32 radius, u8 includeHeld, u8 useCone, const Vec3* direction,
                      f32 angle);                                        // 0x001029EC

    u8 m_orbit;                 // 0x20
    u8 m_21[0x30 - 0x21];
    hkVector4 m_point0;         // 0x30
    u8 m_point0Changed;         // 0x40
    u8 m_41[0x50 - 0x41];
    hkVector4 m_point1;         // 0x50
    u8 m_point1Changed;         // 0x60
    u8 m_61[0x70 - 0x61];
    hkVector4 m_point2;         // 0x70
    u8 m_point2Changed;         // 0x80
    u8 m_81[3];
    s32 m_state;                // 0x84
    s32 m_steps;                // 0x88
    SX2LevitateContinuousAddRegion* m_region;   // 0x8C
    SX2LevitateShellRigidBody* m_shell;         // 0x90
    u8 m_launched;              // 0x94
};
PON_OFFSET(SX2LevitateLaunchController, m_point0, 0x30);
PON_OFFSET(SX2LevitateLaunchController, m_state, 0x84);
PON_OFFSET(SX2LevitateLaunchController, m_launched, 0x94);
