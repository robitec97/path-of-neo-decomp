// ScripterCams.h - the script cameras: CTrackTriggerCamera (camera 2, run by
// the cutscene code) and the methods of CRimCamera (camera 11, run by RIM
// scripts) that live in Z:\M3\Code\Matrix\Scripts\ScripterCams.cpp, plus the
// views of the objects they work on (functions 0x00038AF6-0x0003A3E0).
//
// The camera classes themselves are declared in AnimEd/Camera.h. Names of the
// views and their fields are descriptive; "hypothesis" marks interpretations.
#pragma once
#include <pon/pon.h>

#include "AnimEd/Camera.h"
#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

// ---- the actor ---------------------------------------------------------------------------
// One element of the actor's array at +0x1B8 (0x40 bytes). Its default
// constructor (0x00038BF2) clears m_28; it is not declared as a C++
// constructor here (see ScriptActorElem_Construct).
struct ScriptActorElem {
    s32 m_00, m_04, m_08, m_0C, m_10, m_14, m_18, m_1C, m_20, m_24;
    Vec4 m_28;                          // 0x28: copied out of line (Vec4::Copy_00038C0C)
    s32 m_38, m_3C;

    // Compiler-generated in the original (MSVC 7.1 /Ob1 calls implicit members
    // out of line); written out member by member.
    ScriptActorElem& operator=(const ScriptActorElem& o);   // 0x00038C2B
};
PON_SIZE(ScriptActorElem, 0x40);
PON_OFFSET(ScriptActorElem, m_28, 0x28);

// 0x00038BF2: the element's default constructor (thiscall, returns this).
ScriptActorElem* __thiscall ScriptActorElem_Construct(ScriptActorElem* e);

struct ScriptActorType {                // actor +0x144
    u8 m_00[0x2C];
    s32 m_2C;                           // 0x2C: 5 marks the actor the level-12 cutscene camera frames
};

// The game's actor (SX2Actor, 0x4EC bytes) with the member widths of its
// compiler-generated copy assignment (0x00039697): every member is copied with
// its own width, padding is not. SX3Player.h's SX2Actor is a partial view of
// the same object. CTrackTriggerCamera keeps a copy of the actor it tracks.
struct ScriptActor {
    // Compiler-generated in the original: the constructor runs the vector
    // constructor iterator over m_1B8, operator= copies member by member.
    ScriptActor();                                      // 0x0003967B
    ScriptActor& operator=(const ScriptActor& o);       // 0x00039697

    Mat4 m_000;
    Mat4 m_040;                         // 0x040: placement (rows 0-2: axes, row 3: position)
    ScriptActor* m_next;                // 0x080: actor lists (GamePointers +0x14C) link through it
    s32 m_084, m_088, m_08C, m_090, m_094, m_098, m_09C, m_0A0;
    s32 m_0A4, m_0A8, m_0AC, m_0B0, m_0B4, m_0B8, m_0BC, m_0C0;
    s32 m_0C4, m_0C8;
    Vec3 m_pos;                         // 0x0CC: position
    Vec3 m_0D8, m_0E4, m_0F0;
    Vec3 m_focus;                       // 0x0FC: focus point (also CFollowCamera2's fight focus)
    Vec3 m_108, m_114;
    Vec4 m_120;                         // 0x120: copied out of line (Vec4::Copy_00038C0C)
    s32 m_130, m_134, m_138, m_13C, m_140;
    ScriptActorType* m_type;            // 0x144
    s32 m_148, m_14C, m_150, m_154, m_158, m_15C, m_160, m_164;
    s32 m_168, m_16C, m_170, m_174, m_178, m_17C, m_180, m_184;
    s32 m_188, m_18C, m_190, m_194, m_198, m_19C, m_1A0;
    u8 m_1A4;
    s32 m_1A8, m_1AC, m_1B0, m_1B4;
    ScriptActorElem m_1B8[8];           // 0x1B8: copied element by element (0x00038C2B)
    s32 m_3B8;
    u16 m_3BC, m_3BE;
    s32 m_3C0, m_3C4;
    u16 m_3C8, m_3CA;
    s32 m_3CC, m_3D0, m_3D4, m_3D8, m_3DC;
    s32 m_3E0[2];                       // 0x3E0: copied in a loop
    s32 m_3E8, m_3EC, m_3F0, m_3F4, m_3F8, m_3FC, m_400, m_404;
    s32 m_408;
    Vec3 m_40C;
    s32 m_418, m_41C, m_420, m_424, m_428, m_42C, m_430;
    u8 m_434;
    s32 m_438, m_43C, m_440, m_444;
    u16 m_448, m_44A;
    s32 m_44C, m_450, m_454, m_458, m_45C, m_460, m_464, m_468;
    s32 m_46C, m_470;
    u8 m_474, m_475;
    s32 m_478;
    u8 m_47C;
    s32 m_480;
    u8 m_484;
    s32 m_488, m_48C, m_490, m_494;
    u8 m_498;
    s32 m_49C, m_4A0, m_4A4, m_4A8, m_4AC;
    u8 m_4B0;
    s32 m_4B4, m_4B8, m_4BC, m_4C0, m_4C4, m_4C8;
    u8 m_4CC;
    s32 m_4D0, m_4D4, m_4D8, m_4DC, m_4E0, m_4E4, m_4E8;
};
PON_SIZE(ScriptActor, 0x4EC);
PON_OFFSET(ScriptActor, m_next, 0x080);
PON_OFFSET(ScriptActor, m_pos, 0x0CC);
PON_OFFSET(ScriptActor, m_focus, 0x0FC);
PON_OFFSET(ScriptActor, m_120, 0x120);
PON_OFFSET(ScriptActor, m_type, 0x144);
PON_OFFSET(ScriptActor, m_1A8, 0x1A8);
PON_OFFSET(ScriptActor, m_1B8, 0x1B8);
PON_OFFSET(ScriptActor, m_3B8, 0x3B8);
PON_OFFSET(ScriptActor, m_3E0, 0x3E0);
PON_OFFSET(ScriptActor, m_40C, 0x40C);
PON_OFFSET(ScriptActor, m_448, 0x448);
PON_OFFSET(ScriptActor, m_478, 0x478);
PON_OFFSET(ScriptActor, m_4CC, 0x4CC);
PON_OFFSET(ScriptActor, m_4E8, 0x4E8);

// ---- camera objects ----------------------------------------------------------------------
// The data of a camera path node's animation (CamPathNode::m_64): CRimCamera
// brings the animation up to date (0x000C6C6A) before it reads the node.
struct ScriptCamNodeAnim {
    u8 m_00[0x44];
    void* anim;                         // 0x44
    u8 m_48[4];
    void* state;                        // 0x4C: no update without it
};

// A camera path (AnimEd/Camera.h's CamPath, 0xE0 bytes) as the script cameras
// see it: the eight curves they evaluate and the two words behind them (the
// slot of CamPath's "curve 8", which is not a curve).
struct ScriptCamPath {
    u8 m_00[0x20];
    u32 flags;                          // 0x20: 0x40 = blended (not exclusive; m_blend applies)
    u8 m_24[4];
    CamPathNode* eyeNode;               // 0x28: the eye curves move with this node
    CamPathNode* targetNode;            // 0x2C: the target curves move with this node
    CamCurve curves[8];                 // 0x30: eye x, y, z, target x, y, z, roll, fov
    s32 group;                          // 0xB0: paths of one group exclude each other (gameRimExeCamera.h)
    f32 blend;                          // 0xB4: with flag 0x40: spring / fade-out frames
    u8 m_B8[0xE0 - 0xB8];
};
PON_SIZE(ScriptCamPath, 0xE0);
PON_OFFSET(ScriptCamPath, curves, 0x30);
PON_OFFSET(ScriptCamPath, blend, 0xB4);

// The trigger a CTrackTriggerCamera runs on (set by the cutscene code with
// 0x000BB86C): two planes bound the track; the camera path follows the
// tracked actor's position between them.
struct TrackCamShape {
    u8 m_00[0x30];
    Plane start;                        // 0x30
    u8 m_40[0x10];
    Plane end;                          // 0x50
};
PON_OFFSET(TrackCamShape, end, 0x50);

struct TrackCamTrigger {
    u8 m_00[0x20];
    s32 startTime;                      // 0x20: path time at the start plane
    s32 endTime;                        // 0x24: path time at the end plane
    s32 snap;                           // 0x28: non-zero: no smoothing (else 0.2 per update)
    u8 m_2C[0x5C - 0x2C];
    TrackCamShape* shape;               // 0x5C
    u8 m_60[0x7C - 0x60];
    u16* pathIndex;                     // 0x7C: index into the level's camera paths
};
PON_OFFSET(TrackCamTrigger, shape, 0x5C);
PON_OFFSET(TrackCamTrigger, pathIndex, 0x7C);

// The running cutscene (0x002EB6AC, SX2Game.cpp's SX2Cutscene).
struct ScriptCutscene {
    u8 m_00[0x18];
    f32 m_18;                           // 0x18: CTrackTriggerCamera::Release sets 5000
    s32 offset[3];                      // 0x1C: added to the track camera's eye
};
