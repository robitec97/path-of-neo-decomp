// SX2ObjHeaderBody.h - the rigid body of a level object (RTTI SX2ObjHeaderBody,
// vftable 0x0029FB64; SX2ObjHeaderBody.cpp, 0x0010D060-0x0010D950) and the
// keyframed variant SX2KeyFrameObjHeaderBody (vftable 0x0029F454, defined in
// SX2Physics.cpp).
//
// Class names from RTTI; fields and methods descriptive (hypotheses).
#pragma once
#include "Matrix/Shared/havok/SX2RigidBody.h"
#include "Matrix/Shared/havok/SX2WorldBackground.h"

// The level object a body belongs to (the "loaded object" of SX2RigidBody slot
// 12; the same object as SX2Physics.h's SX2PhysicsObject, 0x90 bytes).
struct SX2ObjHeaderDefSound {
    u8 m_00[0x38];
    s32 m_38;                       // 0x38
};
struct SX2ObjHeaderDefSoundRef {
    u8 m_00[4];
    SX2ObjHeaderDefSound* m_04;     // 0x04
};
struct SX2ObjHeaderDef {
    u8 m_00[0x4C];
    s32 m_4C;                       // 0x4C: the object's impact sound key (slot 18)
    u8 m_50[0xB8 - 0x50];
    SX2ObjHeaderDefSoundRef* m_B8;  // 0xB8
};
struct SX2ObjHeaderPlacement {
    u8 m_00[4];
    Mat4Packed m_packed;            // 0x04: placement relative to the group's first object
    u8 m_24[0x4C - 0x24];
    struct SX2ObjHeaderPlacementInfo* m_4C;   // 0x4C: +0x0C flags (0xC0: keep the old position)
};
struct SX2ObjHeaderPlacementInfo {
    u8 m_00[0x0C];
    u8 m_0C;
};
struct SX2ObjHeaderObject {
    Mat4 m_matrix;                  // 0x00
    Vec3 m_lastPosition;            // 0x40: the position again (unless the placement keeps it)
    u8 m_4C[4];
    u32 m_flags;                    // 0x50: 0x80 broken, 0x1000, 0x400000
    u8 m_54[0x64 - 0x54];
    SX2ObjHeaderPlacement* m_placement;   // 0x64
    u8 m_68[4];
    SX2ObjHeaderDef* m_def;         // 0x6C
    u8 m_70[0x76 - 0x70];
    u8 m_76;                        // 0x76
    u8 m_77;                        // 0x77
    u8 m_78[0x80 - 0x78];
    struct SX2PhysicsRecord* m_record;   // 0x80
    u8 m_84[0x90 - 0x84];
};
PON_OFFSET(SX2ObjHeaderObject, m_flags, 0x50);
PON_OFFSET(SX2ObjHeaderObject, m_record, 0x80);
PON_SIZE(SX2ObjHeaderObject, 0x90);

class SX2ObjHeaderBody : public SX2RigidBody {
public:
    SX2ObjHeaderBody(const void* cinfo, u32 id);         // 0x0010D060 (body type 8)
    ~SX2ObjHeaderBody();                                 // 0x0010D0C0

    void vf05() override;                                // 0x0010D0D0: the body's state to the object
    void vf06(SX2Physics* physics) override;             // 0x0010D670
    bool vf08(s32 a, s32 speed) override;                // 0x0010D220: breaks at the impact speed
    void vf09(s32 physics) override;                     // 0x0010D2E0: breaks the object apart
    SX2ActorPhysicsView* GetActor() override;            // 0x001B60E0 (library code, folded)
    void* GetLoadedObject() override;                    // 0x0010D630: m_object
    bool vf0F(s32 mask) override;                        // 0x0010D650: no flag of the mask set
    void vf10() override;                                // 0x0010D800: the impact sound follows the body
    s32 vf11() override;                                 // 0x0010D710
    s32 vf12() override;                                 // 0x0010D730: the impact sound key
    s32 vf15() override;                                 // 0x0010D640: m_id

    // Non-virtual (descriptive names).
    s32 StopImpactSound();                               // 0x0010D790: returns 1
    s32 PlayImpactSound();                               // 0x0010D880: returns 1
    static void ImpactSoundEvent(s32 event, s32 a2, s32 a3, SX2ObjHeaderBody* body);   // 0x0010D740

    u32 m_B4;                       // 0xB4: frames left before the next break check
    Vec3 m_centre;                  // 0xB8: the object's box centre (object space)
    SX2ObjHeaderObject* m_object;   // 0xC4
    u8 m_C8[0xCC - 0xC8];
    struct SX2BodyPair* m_entry;    // 0xCC: the object-list entry owning the body
    u32 m_id;                       // 0xD0: (sector << 13 | object index) << 10 (slot 21 returns it)
    u8 m_D4;                        // 0xD4: 1
    u8 m_D5[3];
    s32 m_D8;                       // 0xD8: 0 (1 / 2 while levitated by the player / another actor)
    u8 m_DC;                        // 0xDC: 0
    u8 m_DD[3];
    f32 m_E0;                       // 0xE0: 0
    s32 m_E4;                       // 0xE4: the impact sound handle, -1
};
PON_OFFSET(SX2ObjHeaderBody, m_object, 0xC4);
PON_OFFSET(SX2ObjHeaderBody, m_id, 0xD0);
PON_OFFSET(SX2ObjHeaderBody, m_E4, 0xE4);
PON_SIZE(SX2ObjHeaderBody, 0xE8);

// A body moved by its object every step (SX2KeyframeBodyAction): slot 5 is the
// empty 0x00023ECD and slot 10 returns true (0x000A8D8C).
class SX2KeyFrameObjHeaderBody : public SX2ObjHeaderBody {
public:
    SX2KeyFrameObjHeaderBody(const void* cinfo, u32 id);         // 0x00102E88
    ~SX2KeyFrameObjHeaderBody();                                 // 0x00103A4A
    void vf05() override;                                        // 0x00023ECD (empty, folded)
    bool vf0A() override;                                        // 0x000A8D8C: true (folded)
};
PON_SIZE(SX2KeyFrameObjHeaderBody, 0xE8);
