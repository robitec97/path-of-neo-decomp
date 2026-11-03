// gameRimExeBgObj.h - CGameRimExeBgObj, the RIM command executor for background
// (level geometry) objects ("BGOBJ"), and the views of the objects its command
// handlers use.
//
// File name: hypothesis after gameRimDialogLoader.cpp / CGameRimDialogLoader
// (Matrix\Shared\RIM), as for gameRimExeAI.cpp. The class name comes from RTTI
// (.?AVCGameRimExeBgObj@@, vftable 0x002A4C88, base CRimExecuteClass); handler
// names come from their RIM log messages where they have one, else from what
// they do. Field names are descriptive.
#pragma once
#include <pon/pon.h>

#include "unknown/gameRimExeAI.h"

class CGameRimExeBgObj : public CRimExecuteClass {
public:
    CGameRimExeBgObj();                                    // 0x00121CA7
    // Slot 4 is 0x000A8D8C (`return true`, shared by every CGameRimExe* class).
    virtual bool Initialise() { return true; }
    virtual bool RegisterFunctions();                      // 0x00122FD0
};

// ---- the background object (second handler argument) ---------------------------------------
// Animation state of an animated object (RimBgAnim::state).
struct RimBgAnimState {
    f32 frame;                    // 0x00: current frame ("GetAnimFrame")
    s16 start;                    // 0x04: first frame of the segment
    s16 end;                      // 0x06: last frame of the segment
    f32 speed;                    // 0x08: playback rate (sign = direction; percent / 100)
    u8 m_0C[0x0E - 0x0C];
    u8 m_flags0E;                 // 0x0E: 0x10 set unless it follows its parent's auto trigger
};
PON_OFFSET(RimBgAnimState, speed, 0x08);
PON_OFFSET(RimBgAnimState, m_flags0E, 0x0E);

// obj+0x64: the object's animation.
struct RimBgAnim {
    u8 m_00[2];
    s16 restart;                  // 0x02: frame it restarts from (segment start or end, by direction)
    u8 m_04[0x44 - 0x04];
    u32* playFlags;               // 0x44: 1 = loop, 2 = play once ("SetAnimNoLoop")
    u8 m_48[0x4C - 0x48];
    RimBgAnimState* state;        // 0x4C: "AnimHeaderPtr"
};
PON_OFFSET(RimBgAnim, restart, 0x02);
PON_OFFSET(RimBgAnim, playFlags, 0x44);
PON_OFFSET(RimBgAnim, state, 0x4C);

// A texture of the object's model (bit 0 of +0x25: a movie, "StartMovie").
struct RimBgTexture {
    u8 m_00[0x25];
    u8 m_flags25;                 // 0x25
};
struct RimBgMaterial {            // 0x24 bytes
    u8 m_00[4];
    RimBgTexture* texture;        // 0x04
    u8 m_08[0x24 - 0x08];
};
PON_SIZE(RimBgMaterial, 0x24);

// obj+0x6C: the object's model (its name is printed; NavDestruction passes it
// as the "NavMesh").
struct RimBgModel {
    u8 m_00[4];
    char name[0xB0];              // 0x04: printed with %s (length not verified)
    u32 numMaterials;             // 0xB4
    RimBgMaterial* materials;     // 0xB8
};
PON_OFFSET(RimBgModel, numMaterials, 0xB4);
PON_OFFSET(RimBgModel, materials, 0xB8);

// A rigid body of the physics engine (vftable slot 8 applies an impulse,
// hypothesis; +0xB4 is cleared around the call).
class RimBgBody {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
#ifdef PON_PORT
    // The port: slot 8 is defined with the float's bits as an s32 (SX2RigidBody::vf08 0x000FA16F,
    // SX2ObjHeaderBody::vf08 0x0010D220); an indirect call must use the definition's type, or
    // arm64 passes the float in a register the callee does not read.
    virtual bool vf08Bits(s32 a, s32 bBits);
    bool vf08(s32 a, f32 b) { return vf08Bits(a, __builtin_bit_cast(s32, b)); }
#else
    virtual bool vf08(s32 a, f32 b);
#endif

    u8 m_04[0xB4 - 0x04];
    s32 m_B4;                     // 0xB4
};
PON_OFFSET(RimBgBody, m_B4, 0xB4);

struct RimBgPhysicsEntry {
    u8 m_00[4];
    RimBgBody* body;              // 0x04
};
// obj+0x80: the object's physics (NULL: not a physics object). Its entry is
// a pointer that may also be -1 or -2 (no body).
struct RimBgPhysics {
    RimBgPhysicsEntry* entry;     // 0x00
};

// The object (its first 0x40 bytes are its world matrix).
struct RimBgObject {
    Mat4 matrix;                  // 0x00: row 3 (0x30) is the position
    u8 m_40[0x50 - 0x40];
    u32 flags;                    // 0x50: 0x80 hidden, 0x1000 no collision, 0x10000 targetable,
                                  //       0x400000 transparent to the camera
    u8 m_54[0x58 - 0x54];
    s32 handle;                   // 0x58: printed with %x
    u8 m_5C[0x64 - 0x5C];
    RimBgAnim* anim;              // 0x64
    u8 m_68[0x6C - 0x68];
    RimBgModel* model;            // 0x6C
    s16 health;                   // 0x70: "HEALTH"
    s16 lod;                      // 0x72: "LODINDEX"
    u8 m_74;
    u8 alpha;                     // 0x75: current transparency
    u8 alphaTarget;               // 0x76: "BGTransparency" target (params[1] * 1.28, from 127 up 128)
    u8 alphaFrames;               // 0x77: frames to reach it
    u8 m_78[0x80 - 0x78];
    RimBgPhysics* physics;        // 0x80
};
PON_OFFSET(RimBgObject, flags, 0x50);
PON_OFFSET(RimBgObject, handle, 0x58);
PON_OFFSET(RimBgObject, anim, 0x64);
PON_OFFSET(RimBgObject, model, 0x6C);
PON_OFFSET(RimBgObject, health, 0x70);
PON_OFFSET(RimBgObject, alpha, 0x75);
PON_OFFSET(RimBgObject, physics, 0x80);

// The render info of an object (0x000C089E; gameRimExeAI.h's
// TriggerLink_Info_000C089E, whose RimTriggerLink is this object): bit 3 of
// +2 = visibility changed, bit 4 = collision changed.
RimTriggerLinkInfo* BgObj_GetInfo_000C089E(RimBgObject* obj);

// ---- views of other objects -------------------------------------------------------------
// The actor fields this file sets (see gameRimExeAI.h's RimActor).
struct RimBgActorLinks {
    u8 m_000[0x170];
    RimBgObject* attachedTo;      // 0x170: "AttachActor"
    u8 m_174[0x4C4 - 0x174];
    RimBgObject* linkedTo;        // 0x4C4: "LinkActor"
    u8 m_4C8[0x4D8 - 0x4C8];
    RimBgObject* m_4D8;           // 0x4D8: set by command 0x25 (gameRimExeAI.cpp's command 0x9D tests it)
};
PON_OFFSET(RimBgActorLinks, attachedTo, 0x170);
PON_OFFSET(RimBgActorLinks, linkedTo, 0x4C4);
PON_OFFSET(RimBgActorLinks, m_4D8, 0x4D8);

// A path node seen as a hide node (see gameRimExeAI.h's RimPathNode).
struct RimBgHideNode {
    u8 m_00;
    u8 m_flags01;                 // 0x01: bit 0 = disabled ("ActivateHideNode")
    u8 m_02[0x38 - 0x02];
    void* hidePlanes;             // 0x38: "HidePlanes"
};
PON_OFFSET(RimBgHideNode, hidePlanes, 0x38);

// The level's collision world (GamePointers::collisionWorld).
struct RimBgWorld20 {
    void Fn_00100DFD(RimBgBody* body);
};
struct RimBgWorld {
    u8 m_00[0x20];
    RimBgWorld20* m_20;           // 0x20
    // Turns the object's physics on (`active`: awake, hypothesis).
    void ActivatePhysics_00109657(RimBgObject* obj, bool on, s32 active);
};
PON_OFFSET(RimBgWorld, m_20, 0x20);

// ---- helpers of this file ---------------------------------------------------------------
void BgObj_StartMovies(RimBgObject* obj);                      // 0x00122981
void BgObj_StopMovies(RimBgObject* obj);                       // 0x001229D8
