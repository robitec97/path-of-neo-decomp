// Camera.h - the AnimEd camera system: the camera blender ("CCamBlender"),
// the cameras it blends (CBaseCamera and its subclasses) and the tweakers that
// adjust a camera's goal (CCameraTweaker), plus CFightingCam
// (functions 0x0004CAB7-0x00056CDA).
//
// File: Z:\M3\Code\AnimEd\Camera.cpp (__FILE__ of the allocations in
// 0x0004CDCE and 0x0005498E). Class names come from RTTI (CBaseCamera,
// CFollowCamera2, CTargetLockCamera, CAnimScriptEventCamera,
// CSpecialMoveCamLinkUp, CFlightCam, CTurretCam, CRimCamera, CCameraTweaker,
// CLiftNearEdgeTweaker, CTrackTriggerCamera) and from the allocation names
// "CFightingCam" and "CCamBlender" (SXCamera.cpp). Member and method names are
// descriptive; "hypothesis" marks unconfirmed interpretations.
//
// observed: the camera classes are byte-packed (floats at +0x29, +0x2D, ...
// in CBaseCamera; Vec3s at +0x8D, +0x99, +0x111 in subclasses, a Mat4 at
// +0x11D), i.e. declared under #pragma pack(1).
#pragma once
#include <pon/pon.h>

#include "Matrix/Shared/General/SX3Player.h"
#include "unknown/GamePointers.h"
#include "unknown/SX3Collide.h"
#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

class CBaseCamera;
class CCamBlender;
class CFollowCamera2;

// The pad state the blender gets (SXCamera::Update passes the platform
// interface's 0x002EED68): the stick values at +0x18/+0x1C.
struct CameraPad {
    u8 m_00[2];
    u8 m_02;                    // 0x02: bit 7 makes the link-up camera end at once
    u8 m_03;
    f32 m_04;                   // 0x04: CFollowCamera2 compares it with +-10
    u8 m_08[0x18 - 0x08];
    f32 stickX;                 // 0x18 (0x002EED80)
    f32 stickY;                 // 0x1C (0x002EED84)
    u8 m_20[0x24 - 0x20];
    f32 m_24;                   // 0x24: degrees; CFollowCamera2::Update wraps it into 0..360
};
PON_OFFSET(CameraPad, m_04, 0x04);
PON_OFFSET(CameraPad, m_24, 0x24);

// ---- camera paths ---------------------------------------------------------------------------
// A key of a path curve (0x1C bytes): time, value and tangents (slopes) with
// weights; with bit 2 of `flags` the tangents are weighted (cubic Bezier in
// time and value), else the segment is a Hermite curve.
struct CamKey {
    f32 time;
    u32 flags;
    f32 value;
    f32 inTangent;              // 0x0C
    f32 outTangent;             // 0x10
    f32 inWeight;               // 0x14: < 0: derive from the segment length
    f32 outWeight;              // 0x18
};
PON_SIZE(CamKey, 0x1C);

// One animated value (0x10 bytes). With bit 0 of `flags` the curve has
// `count` 4-byte entries and lasts `count` frames, else `count` keys.
struct CamCurve {
    u32 flags;
    s32 startKey;               // 0x04: CamCurve_Evaluate searches from here
    s32 count;
    CamKey* keys;               // 0x0C: set by CamCurve_Fixup when the level loads
};
PON_SIZE(CamCurve, 0x10);

// A camera path (0xE0 bytes; GamePointers13C::m_camPaths). Curves 0-2 and 3-5
// are three-component values (hypothesis: eye and target); the path lasts as
// long as the longest of curves 0-5 and 7. Curves 9 and 10 exist when bit 0 of
// m_20 is set; curve 8 is never fixed up.
struct CamPathNode;
struct CamPath {
    u8 m_00[0x20];
    u32 m_20;
    u8 m_24[0x28 - 0x24];
    CamPathNode* eyeNode;       // 0x28: when set, the eye curve values move with this node
    CamPathNode* targetNode;    // 0x2C: the same for the target
    CamCurve curves[11];        // 0x30
};

// A node a path can be attached to (layout from CFlightCam::Update): its
// current matrix, and at +0x64 data holding the packed rest matrix at +0x24.
struct CamPathNode {
    Mat4 world;
    u8 m_40[0x64 - 0x40];
    u8* m_64;
};
PON_SIZE(CamPath, 0xE0);

// Level loading: point the curves at their data, which follows the paths.
u8* CamCurve_Fixup(u8* data, CamCurve* curve);                 // 0x0004F4A5: returns the end of its data
u8* CamPath_Fixup(u8* data, CamPath* path);                    // 0x0004F4C2
x87 CamCurve_TimeBetween(s32 from, s32 to, CamCurve* curve);    // 0x0004F549: wraps around
s32 SolveCubic(const f32* c, f32* roots);                       // 0x00052A33: c[0] + c[1] s + c[2] s^2 + c[3] s^3 = 0
void CamCurve_Segment(s32 from, s32 to, CamCurve* curve, f32 t, f32* out);  // 0x00052D3D
void CamCurve_Evaluate(CamCurve* curve, f32 time, f32* out);    // 0x0005312C

#pragma pack(push, 1)

// ---- tweakers ------------------------------------------------------------------------------
// Adjusts a camera's goal before the camera springs towards it. A camera keeps
// its tweakers in a list sorted by descending priority (+0x18 head, +0x1C tail).
class CCameraTweaker {
public:
    CCameraTweaker(CBaseCamera* camera, s32 id, f32 priority);    // 0x0004CAD9
    // Slots 0, 2 and 3 are pure (_purecall, 0x001FA474); they are declared without
    // a definition instead, so that clang emits real (not trapping) destructors.
    virtual bool IsExclusive();                                     // slot 0: hides the tweakers after it
    virtual ~CCameraTweaker();                                      // slot 1: 0x0004CB4D (deleting 0x0004FA15)
    virtual void Update(SX2ActorAI* ai, int reset);                 // slot 2
    virtual void Apply(Vec3* target, Vec3* eye, f32* fov, f32* roll, f32* spring, f32* damping);  // slot 3

    f32 m_priority;             // 0x04: sort key (descending)
    s32 m_id;                   // 0x08
    CBaseCamera* m_camera;      // 0x0C: owner
    CCameraTweaker* m_next;     // 0x10
    CCameraTweaker* m_prev;     // 0x14
};
PON_SIZE(CCameraTweaker, 0x18);

// Another file (0x00023EEE-0x000244DC); 0x24 bytes.
class CLiftNearEdgeTweaker : public CCameraTweaker {
public:
    CLiftNearEdgeTweaker(CBaseCamera* camera, s32 id, f32 priority);   // 0x00023EEE (config/symbols.d)
    virtual bool IsExclusive();                                     // 0x00018760 (returns false; folded)
    virtual ~CLiftNearEdgeTweaker();                                // 0x00023F5A (deleting)
    virtual void Update(SX2ActorAI* ai, int reset);                 // 0x0016F111
    virtual void Apply(Vec3* target, Vec3* eye, f32* fov, f32* roll, f32* spring, f32* damping);  // 0x000244DC
    u8 m_18[0x24 - 0x18];
};
PON_SIZE(CLiftNearEdgeTweaker, 0x24);

// ---- cameras --------------------------------------------------------------------------------
// A camera springs its current view (eye, target, fov, roll) towards a goal
// view and fades its blend weight (+0x20) in or out at +0x24 per update. The
// blender keeps its cameras in a list sorted by descending priority.
class CBaseCamera {
public:
    // The weight fades in over `blend` updates (at once for 0).
    CBaseCamera(CCamBlender* blender, s32 id, f32 blend, f32 priority);   // 0x0004CB80
    // Slots 0-2 are pure (_purecall, 0x001FA474); declared without a definition
    // instead, so that clang emits real (not trapping) destructors.
    virtual bool IsExclusive();                                     // slot 0: no camera after it is blended
    virtual x87 GetDamping();                                       // slot 1: velocity damping per update
    virtual x87 GetSpring();                                        // slot 2: spring constant
    virtual void Offset(const Vec3* delta);                         // slot 3: 0x0004CE57
    virtual x87 GetWeight();                                        // slot 4: 0x0004CD01
    virtual ~CBaseCamera();                                         // slot 5: 0x0004CCB4 (deleting 0x0004FA31)
    virtual void Update(SX2ActorAI* ai, int reset);                 // slot 6: 0x0004FA4D
    virtual void GetView(Vec3* target, Vec3* eye, f32* fov, f32* roll);   // slot 7: 0x0004CD05

    void ApplyTweakers(Vec3* target, Vec3* eye, f32* fov, f32* roll, f32* spring, f32* damping);  // 0x0004CD85
    // Helpers that do not use `this` (CTargetLockCamera and CLiftNearEdgeTweaker call them).
    void MoveTowards(const Vec3* from, const Vec3* to, Vec3* out, f32 t);                     // 0x0004DBEB
    // Returns 0/1 (bool; u8 because the caller normalizes the returned AL itself).
    u8 ProbeStep(const Vec3* start, const Vec3* step, Vec3* out, Vec3* velocity, f32 scale, s32 a6, s32 a7,
                 f32 lift, const Vec3* floor, Vec3* out2, bool fromOut2);                   // 0x0004DC89
    bool ProbeView(const Vec3* from, const Vec3* to, Vec3* out, f32 unused4, f32 halfWidth, f32 halfHeight,
                   f32 margin, f32 distance, f32 blend, s32 unused10, s32* misses);           // 0x0004DEA9
    CCameraTweaker* CreateTweaker(s32 type, s32 unused);             // 0x0004CDCE
    void FadeOut(s32 frames);                                        // 0x0004CE27

    f32 m_priority;             // 0x04: sort key (descending)
    s32 m_id;                   // 0x08: camera type (CCamBlender::CreateCamera)
    CCamBlender* m_blender;     // 0x0C
    CBaseCamera* m_next;        // 0x10
    CBaseCamera* m_prev;        // 0x14
    CCameraTweaker* m_tweakers;     // 0x18: head
    CCameraTweaker* m_tweakersTail; // 0x1C
    f32 m_weight;               // 0x20: 0..1; the camera deletes itself at 0
    f32 m_weightRate;           // 0x24: added to m_weight per update
    u8 m_28;
    Vec3 m_eye;                 // 0x29
    Vec3 m_target;              // 0x35
    u8 m_41[3];
    f32 m_fov;                  // 0x44
    f32 m_roll;                 // 0x48
    Vec3 m_eyeVel;              // 0x4C
    Vec3 m_targetVel;           // 0x58
    f32 m_fovVel;               // 0x64
    f32 m_rollVel;              // 0x68
    Vec3 m_eyeGoal;             // 0x6C
    Vec3 m_targetGoal;          // 0x78
    f32 m_fovGoal;              // 0x84
    f32 m_rollGoal;             // 0x88
};
PON_SIZE(CBaseCamera, 0x8C);
PON_OFFSET(CBaseCamera, m_eye, 0x29);
PON_OFFSET(CBaseCamera, m_fov, 0x44);
PON_OFFSET(CBaseCamera, m_eyeGoal, 0x6C);

// The sub-object of CFollowCamera2 at +0x10C (0xE4 bytes; constructor 0x000547C4).
struct FollowCameraSettings {
    FollowCameraSettings();             // 0x000547C4
    bool UpdateFightFocus(CCamBlender* blender);    // 0x00054EC0
    struct Key {                        // 0x1C bytes; empty constructor (0x000FA33B, folded), run
        u8 m_00[0x1C];                  // by the vector constructor iterator
    };
    f32 m_radius;                       // 0x00: 400; enemies within count for the fight focus
    Vec3 m_focus;                       // 0x04: average of the enemies' focus points
    Vec3 m_10;                          // 0x10: last focus given to the camera
    f32 m_1C;                           // 300
    f32 m_20;                           // 300
    f32 m_24;                           // 150
    f32 m_28;
    s32 m_stickTimer;                   // 0x2C: counts down from m_30 after stick input
    s32 m_30;                           // 90
    Key m_keys[6];                      // 0x34
    u8 m_DC;                            // 1
    u8 m_stickUsed;                     // 0xDD: 1 while m_stickTimer runs
    u8 m_focusActive;                   // 0xDE
    u8 m_DF;
    s32 m_holdFrames;                   // 0xE0 (CFollowCamera2+0x1EC): keeps the focus after the fight
};
PON_SIZE(FollowCameraSettings, 0xE4);

// Camera 0: follows the player ("CFollowCamera2", 0x1F0 bytes).
class CFollowCamera2 : public CBaseCamera {
public:
    CFollowCamera2(CCamBlender* blender, s32 id, f32 blend, f32 priority);    // 0x0005487F
    virtual x87 GetDamping();                                       // slot 1: 0x0004D922
    virtual x87 GetSpring();                                        // slot 2: 0x0004D8F7
    virtual ~CFollowCamera2();                                      // slot 5: 0x0004D8EC (deleting 0x0004FE88)
    virtual void Update(SX2ActorAI* ai, int reset);                 // slot 6: 0x00055471

    void KeepDistance(SX2ActorAI* ai, const Vec3* pos, bool now);  // 0x0004D9B8
    void ResetFov();                                                // 0x0004D949
    void SetFov(f32 fov, s32 frames);                               // 0x0004D968
    void ResetRoll();                                               // 0x0004D983
    void SetRoll(f32 roll, s32 frames);                             // 0x0004D99D

    u8 m_8C;                            // Update: reset the eye goal behind the player
    u8 m_8D;                            // Update: keep the eye's offset from the old position (no stick)
    u8 m_8E;                            // Update: set after the first stick update
    u8 m_8F;                            // set by 0x00055425 (and AI flag 0x40000000): reset the eye goal
    u8 m_90;
    u8 m_91;                            // Update: pulled in by a wall (eye at m_BC from the pivot)
    u8 m_92;                            // Update: a wall hit this update (m_8D keeps the full distance)
    u8 m_93;
    u8 m_94;                            // Update: reset the eye goal next update
    u8 m_95;                            // Update: the eye is far below the pivot
    u8 m_96;                            // Update: lift the eye over slopes ahead of the actor
    u8 m_97;
    u8 m_98;                            // Update: the ceiling ray hit
    u8 m_99[3];
    f32 m_9C;                           // 350: eye height over the actor on slopes (m_96)
    Vec3 m_A0;                          // the player's position (CCamBlender::Update, Update)
    Vec3 m_AC;                          // m_AC.y raises the pivot
    u8 m_B8[4];
    f32 m_BC;                           // 1000: the pulled-in distance (1000 = free)
    s32 m_C0;                           // Update: updates since the last wall hit
    u8 m_C4[0xD4 - 0xC4];
    u8 m_D4;
    u8 m_D5[3];
    f32 m_fovTarget;                    // 0xD8
    s32 m_fovFrames;                    // 0xDC
    u8 m_E0;
    u8 m_E1[3];
    f32 m_rollTarget;                   // 0xE4
    s32 m_rollFrames;                   // 0xE8
    u8 m_EC;
    u8 m_ED;                            // Update: ignore wall hits (pad angle with blender m_CE)
    u8 m_EE;                            // makes GetSpring/GetDamping return 1 once
    u8 m_EF;                            // set by 0x0005544B: reset the eye goal
    u8 m_F0;                            // Sweep3's hit flag
    u8 m_F1[3];
    s32 m_F4;                           // 1: updates until the resting camera checks its view again
    Vec3 m_F8;                          // Sweep3's hit normal
    s32 m_104;
    s32 m_108;
    FollowCameraSettings m_settings;    // 0x10C
};
PON_SIZE(CFollowCamera2, 0x1F0);
PON_OFFSET(CFollowCamera2, m_D4, 0xD4);
PON_OFFSET(CFollowCamera2, m_settings, 0x10C);

// Camera 1: locks onto a target ("CTargetLockCamera", 0xDC bytes).
class CTargetLockCamera : public CBaseCamera {
public:
    CTargetLockCamera(CCamBlender* blender, s32 id, f32 blend, f32 priority);  // 0x0004E8E1
    virtual x87 GetDamping();                                       // slot 1: 0x0004E958
    virtual x87 GetSpring();                                        // slot 2: 0x0004F809 (returns 1; folded)
    virtual ~CTargetLockCamera();                                   // slot 5: 0x0004E917 (deleting 0x0004FEA4)
    virtual void Update(SX2ActorAI* ai, int reset);                 // slot 6: 0x0004FEC0

    void Reset(s32 a1, s32 a2);                                     // 0x0004E76A
    void Release(s32 frames);                                       // 0x0004E95F

    u8 m_8C;
    Vec3 m_8D;
    u8 m_99;
    Quat m_9A;
    u8 m_AA[2];
    s32 m_AC;                           // 100
    f32 m_distance;                     // 0xB0
    s32 m_B4;
    Vec3 m_B8;
    u8 m_C4;
    u8 m_C5[3];
    f32 m_C8;
    f32 m_CC;
    u8 m_D0;
    u8 m_D1[3];
    s32 m_D4;
    u8 m_D8;
    u8 m_D9;
    u8 m_DA[2];
};
PON_SIZE(CTargetLockCamera, 0xDC);
PON_OFFSET(CTargetLockCamera, m_9A, 0x9A);
PON_OFFSET(CTargetLockCamera, m_D8, 0xD8);

// Camera 2 ("CTrackTriggerCamera", 0xA4 bytes; Matrix/Scripts/ScripterCams.cpp,
// 0x00038B2C-0x0003A3E0): a cutscene camera that follows a camera path, the
// path time given by the tracked actor's position between the two planes of
// a trigger.
struct ScriptActor;
struct ScriptCamPath;
struct TrackCamTrigger;
class CTrackTriggerCamera : public CBaseCamera {
public:
    CTrackTriggerCamera(CCamBlender* blender, s32 id, f32 blend, f32 priority);  // 0x00038B2C
    virtual bool IsExclusive();                                     // slot 0: 0x00018760 (returns false; folded)
    virtual x87 GetDamping();                                       // slot 1: 0x00038CB0
    virtual x87 GetSpring();                                        // slot 2: 0x00038C93
    virtual ~CTrackTriggerCamera();                                 // slot 5: 0x00038BD0 (deleting 0x0003965F)
    virtual void Update(SX2ActorAI* ai, int reset);                 // slot 6: 0x00038CB7

    ScriptActor* GetActor();                                        // 0x00038C8C
    void Release(s32 frames);                                       // 0x00039233
    void SetActor(const ScriptActor* actor);                        // 0x0003A379

    u8 m_released;                      // 0x8C: Release() has requested the blender reset
    u8 m_8D[3];
    TrackCamTrigger* m_trigger;         // 0x90: set by the cutscene code (0x000BB86C)
    ScriptActor* m_actor;               // 0x94: copy of the tracked actor (NULL: the player)
    s32 m_springFrames;                 // 0x98: GetSpring returns m_springOverride while counting down
    f32 m_springOverride;               // 0x9C: 1 (RIM camera command 0x10 sets both)
    f32 m_spring;                       // 0xA0: 0.1, or the path's blend value
};
PON_SIZE(CTrackTriggerCamera, 0xA4);
PON_OFFSET(CTrackTriggerCamera, m_trigger, 0x90);
PON_OFFSET(CTrackTriggerCamera, m_spring, 0xA0);

// Camera 5 ("CAnimScriptEventCamera", 0x150 bytes).
class CAnimScriptEventCamera : public CBaseCamera {
public:
    CAnimScriptEventCamera(CCamBlender* blender, s32 id, f32 blend, f32 priority);  // 0x0004EA89
    virtual x87 GetDamping();                                       // slot 1: 0x0004EAC4
    virtual x87 GetSpring();                                        // slot 2: 0x0004EABD
    virtual ~CAnimScriptEventCamera();                              // slot 5: 0x0004EAB2 (deleting 0x000516AC)
    virtual void Update(SX2ActorAI* ai, int reset);                 // slot 6: 0x000516C8

    // Every value moves towards its target over the given number of updates
    // (set by other code: the animation script events, hypothesis).
    u8 m_8C[0xCD - 0x8C];
    u8 m_eyeRelative;                   // 0xCD: eye in the actor's frame
    u8 m_targetRelative;                // 0xCE: target in the actor's frame
    Vec3 m_eyeBase;                     // 0xCF
    Vec3 m_targetBase;                  // 0xDB
    u8 m_E7;
    f32 m_fovValue;                     // 0xE8
    f32 m_rollValue;                    // 0xEC
    f32 m_spring;                       // 0xF0
    f32 m_damping;                      // 0xF4
    Vec3 m_eyeVel;                      // 0xF8: added to m_eyeBase per update
    Vec3 m_targetVel;                   // 0x104
    Vec3 m_eyeVelTarget;                // 0x110
    s32 m_eyeVelFrames;                 // 0x11C
    Vec3 m_targetVelTarget;             // 0x120
    s32 m_targetVelFrames;              // 0x12C
    f32 m_fovTarget;                    // 0x130
    s32 m_fovFrames;                    // 0x134
    f32 m_rollTarget;                   // 0x138
    s32 m_rollFrames;                   // 0x13C
    f32 m_springTarget;                 // 0x140
    s32 m_springFrames;                 // 0x144
    f32 m_dampingTarget;                // 0x148
    s32 m_dampingFrames;                // 0x14C
};
PON_SIZE(CAnimScriptEventCamera, 0x150);
PON_OFFSET(CAnimScriptEventCamera, m_eyeBase, 0xCF);
PON_OFFSET(CAnimScriptEventCamera, m_eyeVel, 0xF8);

// Camera 9 ("CSpecialMoveCamLinkUp", 0x180 bytes).
class CSpecialMoveCamLinkUp : public CBaseCamera {
public:
    CSpecialMoveCamLinkUp(CCamBlender* blender, s32 id, f32 blend, f32 priority);  // 0x0004EACB
    virtual x87 GetDamping();                                       // slot 1: 0x0004ED3A
    virtual x87 GetSpring();                                        // slot 2: 0x0004ED1E
    virtual ~CSpecialMoveCamLinkUp();                               // slot 5: 0x0004ED13 (deleting 0x00051A53)
    virtual void Update(SX2ActorAI* ai, int reset);                 // slot 6: 0x00051A6F

    void Nudge(s32 frames);                                         // 0x0004E9DF
    void End(s32 frames);                                           // 0x0004ED51
    void ClearC5();                                                 // 0x0004EE1A

    Vec3 m_anchor;                      // 0x8C: the player's position at creation
    Vec3 m_eyeOffset;                   // 0x98: eye relative to the anchor
    u8 m_A4[0xB0 - 0xA4];
    Vec3 m_B0;                          // the blender's eye at creation
    f32 m_swing;                        // 0xBC: -1..1, eye swing (m_F1 / m_F2)
    f32 m_C0;
    u8 m_ended;                         // 0xC4: End() ran
    u8 m_C5;
    u8 m_C6[2];
    s32 m_C8;
    u8 m_CC;
    Vec3 m_lastEye;                     // 0xCD
    Vec3 m_D9;
    Vec3 m_aim;                         // 0xE5: target in the player's frame (pad steered)
    u8 m_F1;                            // swing left
    u8 m_F2;                            // swing right
    u8 m_F3;
    f32 m_F4;
    u8 m_F8;
    u8 m_F9[3];
    s32 m_FC;
    u8 m_100;                           // makes GetSpring return 1 once
    u8 m_101[3];
    s32 m_104;
    f32 m_108;
    f32 m_10C;
    u8 m_110;
    Vec3 m_111;                         // the player's position at creation
    Mat4 m_11D;                         // the player's matrix at creation
    u8 m_15D[3];
    f32 m_160;                          // 6000
    Vec3 m_164;
    Vec3 m_170;
    s32 m_17C;
};
PON_SIZE(CSpecialMoveCamLinkUp, 0x180);
PON_OFFSET(CSpecialMoveCamLinkUp, m_11D, 0x11D);
PON_OFFSET(CSpecialMoveCamLinkUp, m_160, 0x160);

// Camera 10 ("CFlightCam", 0x15C bytes).
class CFlightCam : public CBaseCamera {
public:
    CFlightCam(CCamBlender* blender, s32 id, f32 blend, f32 priority);    // 0x0004EE22
    virtual x87 GetDamping();                                       // slot 1: 0x0004F154
    virtual x87 GetSpring();                                        // slot 2: 0x0004F138
    virtual ~CFlightCam();                                          // slot 5: 0x0004EEC9 (deleting 0x00052A17)
    virtual void Update(SX2ActorAI* ai, int reset);                 // slot 6: 0x00053238

    static void SetupTunables();                                    // 0x0004EF19
    bool Start(s32 path, f32 time);                                 // 0x0004EF9D
    void SetFov(f32 fov, s32 frames);                               // 0x0004EED4
    void SetSpeed(s32 percent, s32 frames);                         // 0x0004F3F9
    void SetTime(s32 time);                                         // 0x0004F47E
    void SetRollMode(s32 mode);                                     // 0x0004F58F
    void SetTunable(s32 index, f32 value);                          // 0x0004F5BA
    void End(s32 frames);                                           // 0x0004F6BF
    void UpdatePitch();                                             // 0x0004F15B

    CamPath* m_path;                    // 0x8C
    f32 m_startTime;                    // 0x90
    f32 m_time;                         // 0x94: -1 before Start
    f32 m_duration;                     // 0x98: the longest curve
    Vec3 m_9C;
    Vec3 m_up;                          // 0xA8: UpdatePitch
    Vec3 m_B4;                          // 0xB4: published as gamepointers+0x4D0
    u8 m_C0;
    u8 m_C1;
    u8 m_ended;                         // 0xC2
    u8 m_C3;                            // 0xC3: loop the path (else stop at its end)
    u8 m_C4;                            // 0xC4: turning to the other side
    u8 m_C5[3];
    s32 m_C8;                           // 0xC8: frames left of the eye turn
    f32 m_speed;                        // 0xCC
    f32 m_speedTarget;                  // 0xD0
    f32 m_speedStep;                    // 0xD4
    f32 m_D8;
    f32 m_DC;
    s32 m_rollMode;                     // 0xE0
    u8 m_E4;
    u8 m_E5[3];
    f32 m_fovTarget;                    // 0xE8
    s32 m_fovFrames;                    // 0xEC
    u8 m_F0;
    u8 m_F1[3];
    f32 m_F4;                           // 0xF4: depth of the other actor in the tie-up's frame
    Vec3 m_F8;                          // 0xF8: eye offset (eased during a turn)
    Vec3 m_104;                         // 0x104: eye goal relative to the flight offset
    Vec3 m_110;                         // 0x110: the tie-up's forward axis at a turn
    Mat4 m_pitch;                       // 0x11C: UpdatePitch; published as gamepointers+0x4DC
};
PON_SIZE(CFlightCam, 0x15C);
PON_OFFSET(CFlightCam, m_C0, 0xC0);
PON_OFFSET(CFlightCam, m_F4, 0xF4);

// Camera 11 ("CRimCamera", 0x160 bytes; slots 0 and 6 and the methods from
// IsExclusive on are in Matrix/Scripts/ScripterCams.cpp): shows a script
// camera object (a camera path), optionally moved with an actor.
class CRimCamera : public CBaseCamera {
public:
    CRimCamera(CCamBlender* blender, s32 id, f32 blend, f32 priority);    // 0x0004F810
    virtual bool IsExclusive();                                     // slot 0: 0x00039320
    virtual x87 GetDamping();                                       // slot 1: 0x0004F809 (returns 1; folded)
    virtual x87 GetSpring();                                        // slot 2: 0x0004F809
    virtual ~CRimCamera();                                          // slot 5: 0x00054860 (deleting 0x00054844)
    virtual void Update(SX2ActorAI* ai, int reset);                 // slot 6: 0x00039EBB

    void SetTime(s32 time);                                         // 0x000392AB
    void ResetFov();                                                // 0x00039331
    void SetFov(f32 fov, s32 frames);                               // 0x00039356
    // Does not use `this`: the path's eye, target, roll and fov at `time`.
    void EvaluatePath(ScriptCamPath* path, f32 time, Vec3* eye, Vec3* target, f32* roll, f32* fov);  // 0x00039378
    void SetActor(ScriptActor* actor, bool moveTargetOnly);         // 0x00039479
    void Release();                                                 // 0x00039622
    void Show(ScriptCamPath* path, ScriptActor* frameActor, u8 flag);   // 0x00039E07
    void BlendPaths(ScriptCamPath* to, ScriptCamPath* from, s32 frames);  // 0x00039E8F

    ScriptCamPath* m_8C;                // 0x8C: the path shown (NULL: none)
    f32 m_time;                         // 0x90: path time, advanced by the frame step
    u8 m_94[4];
    ScriptActor* m_98;                  // 0x98: the actor the view moves with (SetActor)
    ScriptActor* m_9C;                  // 0x9C: Show's actor: its placement moves the path
    u8 m_moveTargetOnly;                // 0xA0: SetActor: the eye stays on the path
    u8 m_showFlag;                      // 0xA1: Show's third argument (not read in this file)
    u8 m_A2;                            // fov moves to m_fovTarget (SetFov)
    u8 m_A3;                            // the fov goal has been taken from the path
    s32 m_fovFrames;                    // 0xA4
    f32 m_fovTarget;                    // 0xA8: 45 after ResetFov
    s32 m_blendFrames;                  // 0xAC: BlendPaths: updates left to blend into m_8C
    Vec3 m_eyeStart;                    // 0xB0: path eye at time 0 (SetActor)
    Vec3 m_targetStart;                 // 0xBC: path target at time 0
    Vec3 m_eyeOffset;                   // 0xC8: m_eyeStart - actor position
    Vec3 m_targetOffset;                // 0xD4: m_targetStart - actor position
    Mat4 m_eyeFrame;                    // 0xE0: the eye node's (or Show actor's) placement at Show
    Mat4 m_targetFrame;                 // 0x120: the target node's placement at Show
};
PON_SIZE(CRimCamera, 0x160);
PON_OFFSET(CRimCamera, m_time, 0x90);
PON_OFFSET(CRimCamera, m_A2, 0xA2);
PON_OFFSET(CRimCamera, m_blendFrames, 0xAC);
PON_OFFSET(CRimCamera, m_eyeFrame, 0xE0);

// Camera 12 ("CTurretCam", 0x124 bytes).
class CTurretCam : public CBaseCamera {
public:
    CTurretCam(CCamBlender* blender, s32 id, f32 blend, f32 priority);    // 0x0004F6F4
    virtual x87 GetDamping();                                       // slot 1: 0x0004F809 (returns 1; folded)
    virtual x87 GetSpring();                                        // slot 2: 0x0004F802
    virtual ~CTurretCam();                                          // slot 5: 0x0004F7B7 (deleting 0x000541A8)
    virtual void Update(SX2ActorAI* ai, int reset);                 // slot 6: 0x000541C4

    u8 m_8C;
    Vec3 m_8D;
    Vec3 m_up;                          // 0x99: blended as the up vector (CCamBlender::Blend)
    Mat4 m_A5;                          // 0xA5: frame of the aim ray (set by other code)
    u8 m_E5[3];
    f32 m_pitch;                        // 0xE8: degrees, -22..20
    f32 m_yaw;                          // 0xEC: degrees, -28..28
    f32 m_F0;
    f32 m_F4;                           // 0xF4: added to m_F0 per update (0..128)
    f32 m_F8;
    f32 m_zoom;                         // 0xFC: subtracted from the default fov (0..10)
    f32 m_100;
    f32 m_104;
    f32 m_108;                          // 90
    f32 m_10C;                          // 600
    f32 m_110;                          // 90
    f32 m_114;
    s32 m_118;                          // -1
    s32 m_11C;
    SX3Collide* m_collider;             // 0x120
};
PON_SIZE(CTurretCam, 0x124);
PON_OFFSET(CTurretCam, m_up, 0x99);

#pragma pack(pop)

// ---- the blender ----------------------------------------------------------------------------
// "CCamBlender" (0xE0 bytes): owns the cameras, updates them and blends their
// views into one camera matrix (SXCamera::Update).
class CCamBlender {
public:
    CCamBlender();                                                   // 0x0004FDD2
    void RequestReset();                                             // 0x0004CF0F
    void ResetView();                                                // 0x0004CF1A
    void DeleteCameras();                                            // 0x0004CF2E
    void DeleteCamerasBelow(f32 priority);                           // 0x0004CF4E
    CCameraTweaker* FindTweaker(s32 tweakerId, s32 cameraId);        // 0x0004CF75
    const Mat4* Blend(f32* fov);                                     // 0x0004CFA5
    // Returns a Vec3 by value: the result pointer comes first and is returned.
    Vec3* Sweep3(Vec3* result, s32 spread, Vec3 start, Vec3 end, u8* hit, bool vertical, Vec3* normal);  // 0x0004D2EE
    CBaseCamera* CreateCamera(s32 type, f32 blend);                  // 0x0005498E
    CBaseCamera* FindCamera(s32 id, bool create, f32 blend);         // 0x00054C97
    void Update(SX2ActorAI* ai, CameraPad* pad);                    // 0x00054CF9

    CBaseCamera* m_head;        // 0x00
    CBaseCamera* m_tail;        // 0x04
    Mat4 m_view;                // 0x08: world -> camera; row 3 (+0x38) is read as the position
    Mat4 m_camera;              // 0x48: inverse of m_view (SXCamera uses it with the platform flag)
    f32 m_fov;                  // 0x88
    s32 m_reset;                // 0x8C: passed to the cameras' Update, cleared after it
    Vec3 m_turretOffset;        // 0x90: CTurretCam's eye in the actor's frame
    SX2ActorAI* m_ai;           // 0x9C: first argument of Update
    s32 m_A0;
    CameraPad* m_pad;           // 0xA4: second argument of Update
    Vec3 m_eye;                 // 0xA8: blended eye
    Vec3 m_target;              // 0xB4: blended target
    SX3Collide* m_colliders[3]; // 0xC0: Sweep3
    u8 m_CC;
    u8 m_CD;
    u8 m_CE;
    u8 m_CF;
    u8 m_D0;
    u8 m_D1;
    u8 m_D2[0xDC - 0xD2];
    u8 m_DC;
    u8 m_DD;
    u8 m_DE[2];
};
PON_SIZE(CCamBlender, 0xE0);
PON_OFFSET(CCamBlender, m_fov, 0x88);
PON_OFFSET(CCamBlender, m_eye, 0xA8);

// ---- the fighting camera --------------------------------------------------------------------
// "CFightingCam" (0x33C bytes, no virtual methods).
class CFightingCam {
public:
    CFightingCam();                     // 0x00054865
    void ReleaseCollider();             // 0x0004CAB7
    void Init();                        // 0x0004F859
    void InitState_00068257();          // another file (fight code)

    u8 m_000[0x1EC];
    f32 m_1EC;
    f32 m_1F0;
    f32 m_1F4;
    f32 m_1F8;
    u8 m_1FC[0x214 - 0x1FC];
    f32 m_214;
    f32 m_218;
    f32 m_21C;
    f32 m_220;
    u8 m_224[0x22C - 0x224];
    f32 m_22C;
    Vec3 m_230;
    Vec3 m_23C;
    Vec3 m_248;
    u8 m_254[0x268 - 0x254];
    s32 m_268;
    u8 m_26C;
    u8 m_26D[3];
    f32 m_270;
    f32 m_274;
    f32 m_278;
    u8 m_27C[0x2C4 - 0x27C];
    Vec3 m_2C4;
    s32 m_2D0;
    s32 m_2D4;
    s32 m_2D8;
    f32 m_2DC;
    f32 m_2E0;
    f32 m_2E4;
    f32 m_2E8;
    f32 m_2EC;
    f32 m_2F0;
    f32 m_2F4;
    f32 m_2F8;
    f32 m_2FC;
    f32 m_300;
    s32 m_304;
    s32 m_308;
    s32 m_30C;
    SX3Collide* m_collider;     // 0x310
    u8 m_ownsCollider;          // 0x314
    u8 m_315[3];
    f32 m_318;
    f32 m_31C;
    s32 m_320;
    s32 m_324;
    f32 m_328;
    s32 m_32C;
    u8 m_330[0x33C - 0x330];
};
PON_SIZE(CFightingCam, 0x33C);
PON_OFFSET(CFightingCam, m_collider, 0x310);

// SXCamera.h declares placeholder layouts of CFightingCam and CCamBlender for
// SXCamera.cpp; this macro skips them.
#define ANIMED_CAMERA_CLASSES 1
#include "Matrix/Shared/General/SXCamera.h"
