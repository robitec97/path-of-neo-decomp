// SX2ObjHeaderBody.h - the rigid body of a level object (RTTI SX2ObjHeaderBody,
// vftable 0x0029FB64; its file's code is 0x0010D060 on) and the keyframed variant
// SX2KeyFrameObjHeaderBody (vftable 0x0029F454, defined in SX2Physics.cpp).
//
// Class names from RTTI; fields and methods descriptive (hypotheses).
#pragma once
#include "Matrix/Shared/havok/SX2RigidBody.h"
#include "Matrix/Shared/havok/SX2WorldBackground.h"

// The level object a body belongs to (the "loaded object" of SX2RigidBody slot
// 12): +0x50 flags tested by slot 15, +0x6C its definition, +0x80 the physics
// handle record.
struct SX2ObjHeaderObject;

class SX2ObjHeaderBody : public SX2RigidBody {
public:
    SX2ObjHeaderBody(const void* cinfo, u32 id);         // 0x0010D060 (body type 8)
    ~SX2ObjHeaderBody();                                 // 0x0010D0C0

    void vf05() override;                                // 0x0010D0D0
    SX2ActorPhysicsView* GetActor() override;            // 0x001B60E0 (library code, folded)
    void* GetLoadedObject() override;                    // 0x0010D630: m_object

    u32 m_B4;                       // 0xB4: 0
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
    s32 m_E4;                       // 0xE4: -1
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
