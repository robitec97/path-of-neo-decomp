// SX3PostFX.h - the viewport's post effects (Z:\M3\Code\Matrix\Shared\Rendering\
// SX3PostFX.cpp): the 0xE8-byte object at viewport +0x4BC (SX2Game.h's
// SX2ViewExtras, constructed member by member by 0x00040BD0).
//
// observed (see docs/findings/SX3PostFX.md):
//   * +0x00 five ramps whose values go to viewport +0x484..+0x494 each frame;
//   * +0x94 a camera shake (ramp + random offset, SX2Game adds +0xAC to the
//     camera position); its Start also tints the screen and flashes the levels;
//   * +0xB8 a screen tint kept in the SG effect state at 0x00326E58;
//   * +0xBC / +0xC0 ripple slots (one drawn through the viewport matrix, one in
//     screen space), +0xC4 a ripple kept alive by sources ("heat haze" in the
//     RIM trigger file), +0xD0 a RIM script switcher, +0xDC shock waves.
//   * A ripple (0xF8 bytes, buffers from the platform alloc callback) is a grid
//     or a fan mesh of positions/uvs/indices/colours ("PS2DDraw1..3",
//     "DDfanpos", "DDfanuvs", "ripplecolor"); a ring of radius +0x60 and width
//     +0x44 moves outwards and lifts the vertices it covers.
// Class and member names are descriptive (hypotheses).
#pragma once
#include <pon/pon.h>

#include "unknown/VectorMath.h"

struct SX3PostFX;

// A value moving linearly to a target over a number of frames (0x18 bytes).
struct SX3PostFXRamp {
    f32 m_start;       // 0x00
    f32 m_target;      // 0x04
    f32 m_step;        // 0x08
    f32 m_value;       // 0x0C
    f32 m_frames;      // 0x10
    f32 m_elapsed;     // 0x14

    SX3PostFXRamp();                           // 0x000A9C77
    void Set(f32 target, s32 frames);          // 0x000A97A3
    // Inline in the original (0x000A9D0D, 0x000A9F5F).
    void Update() {
        if (!(m_elapsed >= m_frames)) {
            m_value = m_step + m_value;
            m_elapsed = m_elapsed + 1.0f;
        }
    }
};
PON_SIZE(SX3PostFXRamp, 0x18);

// +0x00: five levels for the viewport (+0x484..+0x494).
struct SX3PostFXLevels {
    f32 m_00;          // 0x00: 0.1
    f32 m_04;          // 0x04: 0.1
    u32 m_08;          // 0x08: 1
    f32 m_0C;          // 0x0C: rest level of ramp 0 (Shake::Start flashes back to it)
    f32 m_10;          // 0x10: rest level of ramps 1 and 2
    u32 m_14;          // 0x14
    SX3PostFXRamp m_ramps[5];   // 0x18: -> viewport +0x484, +0x488, +0x48C, +0x490, +0x494

    SX3PostFXLevels();                         // 0x000A9C8B
    void Reset();                              // 0x000A9CE3
    void Update();                             // 0x000A9D0D
    // Sets the ramps of the current viewport's effects (not this object's).
    void SetLevels(f32 r3, f32 r4, f32 r1, f32 r2, f32 r0, s32 frames);   // 0x000A9E2A
};
PON_SIZE(SX3PostFXLevels, 0x90);

// +0x94: camera shake.
struct SX3PostFXShake {
    SX3PostFXRamp m_ramp;      // 0x00: amount
    Vec3 m_offset;             // 0x18: random offset of the camera

    SX3PostFXShake();                          // 0x000A9F38
    void Reset();                              // 0x000A9F51
    void Update();                             // 0x000A9F5F
    void Start(f32 amount, f32 flash, f32 tint, s32 frames);   // 0x000A9FDA
};
PON_SIZE(SX3PostFXShake, 0x24);

// +0xB8: screen tint (the state is in the SG effect records at 0x00326E58).
struct SX3PostFXTint {
    u32 m_00;
    void Set(Vec4 colour, s32 frames);         // 0x000A9EBD (`this` is not used)
};

// A ripple mesh (0xF8 bytes).
struct SX3PostFXRipple {
    u32 m_flags;           // 0x00: 1 active, 2 rebuild meshes, 4 world matrix (+0xB8), 8 fan mesh,
                           //       0x10 wobble, 0x20 wobble uvs, 0x40 wobble positions
    s32 m_cols;            // 0x04 (fan: segments)
    s32 m_rows;            // 0x08 (fan: rings)
    f32 m_scale[3];        // 0x0C
    f32 m_scaleStart[3];   // 0x18
    f32 m_scaleEnd[3];     // 0x24
    s32 m_30;              // 0x30: 0x200
    s32 m_34;              // 0x34: 0x200 / 0x100
    f32 m_38, m_3C, m_40;  // 0x38: 1, 1, 0
    f32 m_width;           // 0x44: ring half width
    f32 m_widthStart;      // 0x48
    f32 m_widthStep;       // 0x4C
    f32 m_height;          // 0x50: lift at the ring's middle
    f32 m_heightMax;       // 0x54: 40 (colour ratio height / max)
    f32 m_heightStart;     // 0x58
    f32 m_heightStep;      // 0x5C
    f32 m_radius;          // 0x60: ring radius
    f32 m_radiusStart;     // 0x64
    f32 m_radiusStep;      // 0x68
    f32 m_duration;        // 0x6C: frames, -1 = endless
    f32 m_time;            // 0x70
    s32 m_phaseU;          // 0x74: sine table index (0..1023)
    s32 m_phaseV;          // 0x78: cosine table index
    s32 m_phaseStepU;      // 0x7C: per vertex
    s32 m_phaseStepV;      // 0x80
    s32 m_phaseRateU;      // 0x84: per frame
    s32 m_phaseRateV;      // 0x88
    f32 m_wobble;          // 0x8C
    f32 m_fanScale;        // 0x90: scale of every other fan vertex (g_postFXFanMask)
    f32 m_wobblePos;       // 0x94
    f32 m_wobbleUV;        // 0x98
    Vec3 m_centre;         // 0x9C
    f32* m_positions;      // 0xA8: 3 floats per vertex (grid: 4)
    f32* m_uvs;            // 0xAC: 2 floats per vertex (grid: 4)
    s32* m_indices;        // 0xB0
    u8* m_colours;         // 0xB4: 4 bytes per vertex
    Mat4 m_matrix;         // 0xB8

    ~SX3PostFXRipple();                        // 0x000AA84C: frees the buffers
    void Run(const Mat4* viewProj);            // 0x000AA11A: NULL = screen space
};
PON_SIZE(SX3PostFXRipple, 0xF8);
PON_OFFSET(SX3PostFXRipple, m_centre, 0x9C);
PON_OFFSET(SX3PostFXRipple, m_matrix, 0xB8);

// +0xBC / +0xC0: one ripple.
struct SX3PostFXRippleSlot {
    SX3PostFXRipple* m_ripple;

    void UpdateWorld();                        // 0x000AA890
    void CreateScreen();                       // 0x000AA8A7
    void UpdateScreen();                       // 0x000AA8E8
    void Destroy();                            // 0x000AA8FB
    void CreateWorld();                        // 0x000AAF0D
    void StartWorld(const Vec3* pos, const Mat4* matrix, f32 sizeX, f32 sizeZ, f32 seconds, f32 height,
                    f32 heightEnd, f32 width);                                  // 0x000AAF4E
    void StartScreen(s32 stepU, s32 stepV, s32 rateU, s32 rateV, f32 wobble, s32 frames);   // 0x000AB0C2
};

class SX3PostFXActor;

// A source keeping the +0xC4 ripple alive (0x40 bytes).
struct SX3PostFXSource {
    u32 m_flags;           // 0x00: 1 at a trigger, 2 at an actor's hardpoint, 4 follow
    u32 m_frame;           // 0x04
    u32 m_frames;          // 0x08
    Vec3 m_pos;            // 0x0C
    f32 m_18, m_1C, m_20;  // 0x18
    u8* m_trigger;         // 0x24: its position at +0x38
    SX3PostFXActor* m_actor;   // 0x28
    s32 m_hardpoint;       // 0x2C
    s32 m_30;              // 0x30
    s32 m_34;              // 0x34
    s32 m_38;              // 0x38: -1
    SX3PostFXSource* m_next;   // 0x3C
};
PON_SIZE(SX3PostFXSource, 0x40);

// +0xC4.
struct SX3PostFXHaze {
    u32 m_flags;               // 0x00: 1 while sources exist
    SX3PostFXRipple* m_ripple; // 0x04
    SX3PostFXSource* m_sources;    // 0x08

    void Create();                             // 0x000AA916
    void AddActorSource(SX3PostFXActor* actor, s32 hardpoint, s32 follow, f32 x, f32 y, f32 z, f32 a,
                        f32 b, s32 frames, f32 c, s32 d, s32 e);                // 0x000AA95C
    void RemoveTriggerSources(void* trigger);  // 0x000AAA03
    void RemoveActorSources(SX3PostFXActor* actor, s32 hardpoint, s32 id);      // 0x000AAA40
    void Update();                             // 0x000AAA94
    void Destroy();                            // 0x000AAB88
    void Start(s32 stepU, s32 stepV, s32 rateU, s32 rateV, f32 wobble, s32 frames);   // 0x000AB18E
    void AddTriggerSource(void* trigger, Vec3 pos, f32 a, f32 b, s32 frames, f32 c, s32 d);   // 0x000AB265
};
PON_SIZE(SX3PostFXHaze, 0x0C);

// +0xD0: switches two global RIM scripts with a player state bit.
struct SX3PostFXScriptSwitch {
    u32 m_00;
    f32 m_onTime;          // 0x04
    f32 m_offTime;         // 0x08

    SX3PostFXScriptSwitch();                   // 0x000AABC3
    void Update();                             // 0x000AABD6
};
PON_SIZE(SX3PostFXScriptSwitch, 0x0C);

// A shock wave (0x48 bytes).
struct SX3PostFXShockwave {
    u32 m_flags;           // 0x00: like the sources; 8 fan grows, 0x10 fan shrinks
    s32 m_frame;           // 0x04: -1 = remove
    s32 m_frames;          // 0x08
    Vec3 m_pos;            // 0x0C
    f32 m_18, m_1C;        // 0x18: ripple size
    f32 m_20, m_24, m_28;  // 0x20: -> ripple +0x90/+0x94/+0x98
    SX3PostFXRipple* m_ripple;     // 0x2C
    u8* m_trigger;         // 0x30
    SX3PostFXActor* m_actor;       // 0x34
    s32 m_hardpoint;       // 0x38
    s32 m_3C;              // 0x3C
    s32 m_40;              // 0x40: -1
    SX3PostFXShockwave* m_next;    // 0x44

    SX3PostFXShockwave() {
        m_40 = -1;
        m_ripple = NULL;
        m_flags = 0;
    }
    ~SX3PostFXShockwave();                     // 0x000AAC95: deletes the ripple
    void StartRipple(const Vec3* pos, const Mat4* matrix, f32 sizeX, f32 sizeY, f32 seconds,
                     f32 height, f32 heightEnd, f32 width);                     // 0x000AACB3
};
PON_SIZE(SX3PostFXShockwave, 0x48);

// +0xDC.
struct SX3PostFXShockwaves {
    u32 m_flags;           // 0x00: 1 while waves exist
    f32 m_04;
    SX3PostFXShockwave* m_waves;   // 0x08

    SX3PostFXShockwaves();                     // 0x000AAC83
    void Add(SX3PostFXActor* actor, s32 hardpoint, s32 follow, f32 x, f32 y, f32 z, f32 sizeX, f32 sizeY,
             s32 frames, s32 grow, f32 a, s32 b, f32 c, f32 d);                 // 0x000AB2F4
    void Update();                             // 0x000AB440
    void Destroy();                            // 0x000AB5A1
    void RemoveForActor(SX3PostFXActor* actor, s32 hardpoint);                  // 0x000AB657
};
PON_SIZE(SX3PostFXShockwaves, 0x0C);

struct SX3PostFX {
    SX3PostFXLevels m_levels;          // 0x00
    u8 m_90[4];
    SX3PostFXShake m_shake;            // 0x94
    SX3PostFXTint m_tint;              // 0xB8
    SX3PostFXRippleSlot m_worldRipple; // 0xBC
    SX3PostFXRippleSlot m_screenRipple;    // 0xC0
    SX3PostFXHaze m_haze;              // 0xC4
    SX3PostFXScriptSwitch m_switch;    // 0xD0
    SX3PostFXShockwaves m_shockwaves;  // 0xDC

    void Update();                             // 0x000AB5CC
    void Reset();                              // 0x000AB617
};
PON_SIZE(SX3PostFX, 0xE8);
PON_OFFSET(SX3PostFX, m_shake, 0x94);
PON_OFFSET(SX3PostFX, m_worldRipple, 0xBC);
PON_OFFSET(SX3PostFX, m_haze, 0xC4);
PON_OFFSET(SX3PostFX, m_shockwaves, 0xDC);

// The viewport (SXCamera.h's SXViewport) as far as this file uses it.
struct SX3PostFXViewport {
    Mat4 viewProj;             // 0x000
    u8 m_040[0x484 - 0x40];
    f32 levels[5];             // 0x484
    u8 m_498[0x4BC - 0x498];
    SX3PostFX* postFX;         // 0x4BC
    u8 m_4C0[0x4CC - 0x4C0];
};
PON_SIZE(SX3PostFXViewport, 0x4CC);
