// DisplayEffects.cpp - display effects of the game (0x0015D663-0x0015F068): the
// codevision blend, three screen effects with two layers each (blur, tint, fade;
// RIM commands 0x05/0x0A, 0x06/0x0B, 0x0F/0x11 set them), the bullet trails and
// the "Possession Actor" pass.
//
// File name and place are hypotheses (no __FILE__ or RTTI). Bounds (observed):
// mgBuildShadowRenderList (0x0015D307-0x0015D662, src/unknown/ShadowRenderList.cpp)
// before it; 0x0015F069 (the font texture set-up of another unit) after it.
// One unit: its .data (0x002E12A8-0x002E130F: tweakables around the per-file
// header std::string 0x002E12B0, destroyed by 0x0021B6E6) and .bss
// (0x00326E08-0x003272A7: effect states, the bullet-trail object pointer and
// the codevision state interleaved, then function-local statics) are each one
// block, and its two dynamic initializers (0x00219F19: 0x0015D6DB on
// 0x00326FD0; 0x00219F23: 0x0015E230 on 0x003271D0) follow its header string's
// atexit registration. .rdata 0x002AD308-0x002AD353 (48, 64, 1/16, "Bullet
// Trails", the trail mesh's six widths, "Possession Actor", 0.18) precedes the
// next unit's 0.01/0.5/1.5 triple.
#include <pon/pon.h>

#include "unknown/GamePointers.h"
#include "unknown/VectorMath.h"

static inline f32 Bits(u32 v) {
    return __builtin_bit_cast(f32, v);
}

// ---- externals -------------------------------------------------------------------------
x87 SXPow_0011000B(f32 x, f32 y);                  // ShinyMath.cpp: PowF's ST0
PON_REF(0x0011000B, &SXPow_0011000B);
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
// The folded empty constructor `mov eax, ecx; ret` (handed to the iterator above).
void Ctor_000FA33B();
PON_REF(0x000FA33B, &Ctor_000FA33B);

// Player actor fields used here: +0x178 an object whose byte +0x5D5 bit 0 marks the
// state the second effect layer is for (hypothesis: focus / bullet time).
struct mgFxActorState {
    u8 m_000[0x5D5];
    u8 m_5D5;
};
struct mgFxActor {
    u8 m_000[0xCC];
    Vec3Raw m_position;         // 0x0CC
    u8 m_0D8[0x178 - 0x0D8];
    mgFxActorState* m_178;      // 0x178
};

// The viewport (g_viewport 0x002EEC5C): the camera position the blur focuses on
// without an actor.
struct mgFxViewport {
    u8 m_000[0x27C];
    Vec3Raw m_eye;              // 0x27C
};
extern mgFxViewport* g_mgFxViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_mgFxViewport_002EEC5C);

// ---- effect states ---------------------------------------------------------------------
// Blur (RIM 0x05/0x0A): around an actor or the camera; 0x44 bytes.
struct mgFxBlur {
    s32 m_on;                   // 0x00
    s32 m_04;                   // 0x04: 1
    s32 m_08;                   // 0x08: 0x100
    s32 m_0C;                   // 0x0C: 0xA0 / 0xB0
    s32 m_10;                   // 0x10: 0x40
    u32 m_14;                   // 0x14: second parameter * 48
    f32 m_18;                   // 0x18: first parameter * 100
    s32 m_1C;                   // 0x1C: 2
    f32 m_20;                   // 0x20: 6.0
    u8 m_24[4];                 // 0x24: 0x80 each
    Vec3Raw m_position;         // 0x28
    mgFxActor* m_actor;         // 0x34
    u32 m_38;
    s32 m_frames;               // 0x3C: blend duration (the start state's counts)
    s32 m_step;                 // 0x40

    mgFxBlur& operator=(const mgFxBlur& other);     // 0x0015D93F
};
PON_SIZE(mgFxBlur, 0x44);

// Tint (RIM 0x06/0x0B); 0x28 bytes.
struct mgFxTint {
    s32 m_on;                   // 0x00
    u8 m_r, m_g, m_b;           // 0x04
    u8 m_07;
    u32 m_08;                   // 0x08: parameter * 64
    u32 m_0C;                   // 0x0C: parameter * 4
    u32 m_10;                   // 0x10: parameter * 4
    u32 m_14;                   // 0x14: parameter * 64
    s32 m_18;                   // 0x18: 0x100
    f32 m_1C;                   // 0x1C
    s32 m_frames;               // 0x20
    s32 m_step;                 // 0x24
};
PON_SIZE(mgFxTint, 0x28);

// Fade (RIM 0x0F/0x11): from one colour to another; 0x28 bytes.
struct mgFxFade {
    s32 m_on;                   // 0x00
    f32 m_04;                   // 0x04: 1.0 initially; 0/1 for the "-1 frames" shortcut
    f32 m_fromR;                // 0x08
    f32 m_toR;                  // 0x0C
    f32 m_fromG;                // 0x10
    f32 m_toG;                  // 0x14
    f32 m_fromB;                // 0x18
    f32 m_toB;                  // 0x1C
    s32 m_frames;               // 0x20
    s32 m_step;                 // 0x24
};
PON_SIZE(mgFxFade, 0x28);

// Copies of the four targets kept while NIM mode overrides them (0x0015E627).
struct mgFxSaved {
    mgFxTint tint[2];           // 0x00
    mgFxBlur blur[2];           // 0x50 (constructed by 0x0015D6DB)
    mgFxFade fade[2];           // 0xD8
    mgFxSaved* Construct();     // 0x0015D6DB
};
PON_SIZE(mgFxSaved, 0x128);

// Five words set by Effects_Init and read by no other code here.
struct mgFxMisc {
    f32 m_00, m_04;             // 0.1, 0.1
    s32 m_08;                   // 1
    f32 m_0C, m_10;             // 0
    s32 m_14;                   // 0
};

struct mgFxVec4 {
    f32 x, y, z, w;
};
struct mgFxVec4Array {
    mgFxVec4 v[8];
    mgFxVec4Array* Construct(); // 0x0015E230
};

// .bss in address order (layer 0 = normal, layer 1 = while the player's state flag is set).
PON_DATA(0x00326E08) mgFxTint g_fxTintStart;
PON_DATA(0x00326E30) mgFxTint g_fxTint;
PON_DATA(0x00326E58) mgFxFade g_fxFadeTarget1;
PON_DATA(0x00326E80) mgFxTint g_fxTintTarget1;
PON_DATA(0x00326EA8) mgFxFade g_fxFade;
PON_DATA(0x00326ED0) mgFxTint g_fxTintTarget0;
PON_DATA(0x00326EF8) mgFxFade g_fxFadeStart;
PON_DATA(0x00326F20) mgFxFade g_fxFadeTarget0;
struct mgBulletTrails;
PON_DATA(0x00326F48) mgBulletTrails* g_bulletTrails;
PON_DATA(0x00326F4C) u8 g_codevisionOn;
PON_DATA(0x00326F50) f32 g_codevisionBlend;
PON_DATA(0x00326F54) s32 g_codevisionCount;
PON_DATA(0x00326F58) mgFxMisc g_fxMisc;
PON_DATA(0x00326F70) s32 g_fxInitialised;
PON_DATA(0x00326F88) mgFxBlur g_fxBlurTarget0;
PON_DATA(0x00326FD0) mgFxSaved g_fxSaved;
PON_DATA(0x003270F8) mgFxBlur g_fxBlur;
PON_DATA(0x00327140) mgFxBlur g_fxBlurStart;
PON_DATA(0x00327188) mgFxBlur g_fxBlurTarget1;
PON_DATA(0x003271D0) mgFxVec4Array g_fxVec4s;

// .data tweakables.
PON_DATA(0x002E12A8) f32 g_codevisionThreshold = 0.01f;
PON_DATA(0x002E12AC) f32 g_codevisionScale = 0.95f;
// (0x002E12B0: the per-file header std::string)
PON_DATA(0x002E12CC) s32 g_bulletTrailsEnabled = 1;
PON_DATA(0x002E12D0) f32 g_codevisionRate = 0.05f;
PON_DATA(0x002E12D4) s32 g_codevisionNotFocus = 1;
PON_DATA(0x002E12D8) f32 g_codevisionPowA = 0.6f;
PON_DATA(0x002E12DC) f32 g_codevisionPowB = 0.9f;

// ---- codevision ------------------------------------------------------------------------
// Counted switch: on increments, off decrements (not below 0); the state follows the
// count's 0 <-> 1 edges. Unless `keep`, the blend jumps to the new state. The second
// argument is not read.
// PON_TEST: args={0|1|1|0x100},int,{0|0|1|0x200} ret=void seeds=96
// PON_TEST: poke=0x00326F54:{0|1|2|0xFFFFFFFF|5|0} poke=0x00326F4C:{0|1|0x100}
PON_FUNC(0x0015D663) void Codevision_Enable(u8 on, u8 unused, u8 keep) {
    s32 old = g_codevisionCount;
    if (on) {
        g_codevisionCount = old + 1;
        if (old == 0)
            g_codevisionOn = 1;
    } else if (old > 0) {
        g_codevisionCount = old - 1;
        if (old - 1 == 0)
            g_codevisionOn = 0;
    } else if (old == 0) {
        g_codevisionOn = 0;
    }
    if (!keep)
        g_codevisionBlend = g_codevisionOn ? 1.0f : 0.0f;
}

// PON_TEST: ret=bool poke=0x00326F4C:int
PON_FUNC(0x0015D6BE) u8 Codevision_IsOn() {
    return g_codevisionOn;
}

// PON_TEST: ret=bool poke=0x00326F50:{0x3C23D70A|0x3C23D70B|0|0x3F800000|0x7FC00000|0xBF800000} poke=0x002E12A8:float
PON_FUNC(0x0015D6C4) u8 Codevision_IsActive() {
    return g_codevisionBlend > g_codevisionThreshold;
}

// The implicit constructor of the saved copies (dynamic initializer 0x00219F19): the
// two blur states have an empty constructor (folded 0x000FA33B), run by the vector
// constructor iterator.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0015D6DB) mgFxSaved* mgFxSaved::Construct() {
    VectorConstructorIterator_00011087(blur, sizeof(mgFxBlur), 2, (void*)&Ctor_000FA33B);
    return this;
}

// Defaults of every effect (first use): tints white-ish (0x60) with 60 / 5 frames,
// blurs, the fade current state clear (factor 1) copied to its start and targets.
// PON_TEST: ret=void
PON_FUNC(0x0015D6F4) void Effects_Init() {
    g_fxTintTarget0.m_08 = 0x40;
    g_fxTintTarget0.m_14 = 0x40;
    g_fxTintTarget0.m_1C = 0.015f;
    g_fxTintTarget1.m_08 = 0x40;
    g_fxTintTarget1.m_14 = 0x40;
    g_fxTintTarget1.m_1C = 0.015f;
    g_fxBlurTarget0.m_18 = 100.0f;
    g_fxTintTarget0.m_0C = 4;
    g_fxTintTarget0.m_10 = 4;
    g_fxTintTarget1.m_0C = 4;
    g_fxTintTarget1.m_10 = 4;
    g_fxMisc.m_00 = 0.1f;
    g_fxMisc.m_04 = 0.1f;
    g_fxBlurTarget0.m_20 = 6.0f;
    g_fxBlurTarget1.m_20 = 6.0f;
    g_fxInitialised = 1;
    g_fxMisc.m_08 = 1;
    g_fxMisc.m_0C = 0.0f;
    g_fxMisc.m_10 = 0.0f;
    g_fxMisc.m_14 = 0;
    g_fxTintTarget0.m_on = 1;
    g_fxTintTarget0.m_r = 0x60;
    g_fxTintTarget0.m_g = 0x60;
    g_fxTintTarget0.m_b = 0x60;
    g_fxTintTarget0.m_18 = 0x100;
    g_fxTintTarget0.m_step = 0;
    g_fxTintTarget0.m_frames = 0x3C;
    g_fxTintTarget1.m_on = 1;
    g_fxTintTarget1.m_r = 0x60;
    g_fxTintTarget1.m_g = 0x60;
    g_fxTintTarget1.m_b = 0x60;
    g_fxTintTarget1.m_18 = 0x100;
    g_fxTintTarget1.m_step = 0;
    g_fxTintTarget1.m_frames = 5;
    g_fxBlurTarget0.m_04 = 1;
    g_fxBlurTarget0.m_08 = 0x100;
    g_fxBlurTarget0.m_0C = 0xA0;
    g_fxBlurTarget0.m_10 = 0x14;
    g_fxBlurTarget0.m_1C = 2;
    g_fxBlurTarget0.m_24[0] = 0x80;
    g_fxBlurTarget0.m_24[1] = 0x80;
    g_fxBlurTarget0.m_24[2] = 0x80;
    g_fxBlurTarget0.m_24[3] = 0x80;
    g_fxBlurTarget0.m_14 = 0x30;
    g_fxBlurTarget0.m_frames = 0;
    g_fxBlurTarget0.m_step = 0;
    g_fxBlurTarget1.m_04 = 1;
    g_fxBlurTarget1.m_08 = 0x100;
    g_fxBlurTarget1.m_0C = 0xB0;
    g_fxBlurTarget1.m_10 = 0x14;
    g_fxBlurTarget1.m_18 = 50.0f;
    g_fxBlurTarget1.m_1C = 2;
    g_fxBlurTarget1.m_24[0] = 0x80;
    g_fxBlurTarget1.m_24[1] = 0x80;
    g_fxBlurTarget1.m_24[2] = 0x80;
    g_fxBlurTarget1.m_24[3] = 0x80;
    g_fxBlurTarget1.m_14 = 0x10;
    g_fxBlurTarget1.m_frames = 0;
    g_fxBlurTarget1.m_step = 0;
    g_fxFade.m_on = 0;
    g_fxFade.m_04 = 1.0f;
    g_fxFade.m_fromR = 0.0f;
    g_fxFade.m_toR = 0.0f;
    g_fxFade.m_fromG = 0.0f;
    g_fxFade.m_toG = 0.0f;
    g_fxFade.m_fromB = 0.0f;
    g_fxFade.m_toB = 0.0f;
    g_fxFadeStart = g_fxFade;
    g_fxFadeTarget1 = g_fxFade;
    g_fxFadeTarget0 = g_fxFade;
}

// The blur state's copy assignment, out of line (returns this).
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x0015D93F) mgFxBlur& mgFxBlur::operator=(const mgFxBlur& other) {
    m_on = other.m_on;
    m_04 = other.m_04;
    m_08 = other.m_08;
    m_0C = other.m_0C;
    m_10 = other.m_10;
    m_14 = other.m_14;
    m_18 = other.m_18;
    m_1C = other.m_1C;
    m_20 = other.m_20;
    *(u32*)m_24 = *(const u32*)other.m_24;
    m_position = other.m_position;
    m_actor = other.m_actor;
    m_38 = other.m_38;
    m_frames = other.m_frames;
    m_step = other.m_step;
    return *this;
}

// A duration of 10 frames during the game's first 10 frames means "now".
static inline s32 FirstFramesNow(s32 frames) {
    if (frames == 10 && g_gamePointers != NULL && g_gamePointers->m_004 < 10)
        frames = 0;
    return frames;
}

// Blur around `actor` (or the camera) on one layer: the current state becomes the start,
// the target gets the parameters and the duration.
// PON_FIXTURE fx: poke=0x00326F70:{1|1|1|0} poke=0x002EEC54:0x49000000 poke=0x49000004:{0|9|10|11|0xFFFFFFFF}
// PON_FIXTURE fx: poke=0x002EEC5C:0x48000000
// PON_TEST: args={0|1|0x100},{0|1|0x101},{0|0x40200100},float,float,{10|10|0|5|0xFFFFFFFF},int
// PON_TEST: ret=void seeds=96 use=fx execute=0x0015D93F poke=0x40200100:0x40400100
PON_FUNC(0x0015D9AC) void Effect_SetBlur(u8 layer, u8 on, mgFxActor* actor, f32 strength, f32 size, s32 frames, s32 unused) {
    frames = FirstFramesNow(frames);
    if (!g_fxInitialised)
        Effects_Init();
    mgFxBlur* target = layer ? &g_fxBlurTarget1 : &g_fxBlurTarget0;
    g_fxBlurStart = g_fxBlur;
    target->m_actor = actor;
    target->m_04 = 1;
    Vec3Raw* position = actor != NULL ? &actor->m_position : &g_mgFxViewport_002EEC5C->m_eye;
    target->m_position.x = position->x;
    target->m_position.y = position->y;
    target->m_position.z = position->z;
    target->m_18 = strength * 100.0f;
    target->m_14 = (u32)(s64)((x87)size * (x87)48.0f);
    g_fxBlurStart.m_step = 0;
    target->m_frames = frames;
    g_fxBlurStart.m_frames = frames;
    target->m_08 = 0x100;
    target->m_on = on;
}

// Tint on one layer: colour bytes, two parameters (scaled by 64 and 4), duration.
// PON_TEST: args={0|1|0x100},{0|1|0x101},int,int,int,float,float,{10|10|0|5|0xFFFFFFFF},int
// PON_TEST: ret=void seeds=96 use=fx
PON_FUNC(0x0015DA6D) void Effect_SetTint(u8 layer, u8 on, u8 r, u8 g, u8 b, f32 amount, f32 value, s32 frames, s32 unused) {
    frames = FirstFramesNow(frames);
    if (!g_fxInitialised)
        Effects_Init();
    mgFxTint* target = layer ? &g_fxTintTarget1 : &g_fxTintTarget0;
    target->m_on = on;
    target->m_r = r;
    target->m_g = g;
    target->m_b = b;
    g_fxTintStart = g_fxTint;
    u32 big = (u32)(s64)((x87)amount * (x87)64.0f);
    target->m_08 = big;
    u32 small = (u32)(s64)((x87)amount * (x87)4.0f);
    g_fxTintStart.m_step = 0;
    target->m_0C = small;
    target->m_10 = small;
    target->m_14 = big;
    target->m_1C = value;
    target->m_18 = 0x100;
    target->m_frames = frames;
    g_fxTintStart.m_frames = frames;
}

// Fade on one layer from one colour to another. -1 frames means 15 frames, and then
// only the factor +4 is set: 0 when `from` is (nearly) black at -1 each, 1 when both
// colours are zero, unchanged otherwise. 0 frames applies the target at once.
// PON_FIXTURE fade: poke=0x40200100:{0|0|0|0xBF800000|0xBF7AE148|0xBF7AE148|0xBF7AE147|0x7FC00000|0x3F800000}
// PON_FIXTURE fade: poke=0x40200104:{0|0|0x80000000|0xBF800000|0xBF7AE148|0x3F000000}
// PON_FIXTURE fade: poke=0x40200108:{0|0|0xBF800000|0xBF7AE148|0x7FC00000}
// PON_FIXTURE fade: poke=0x40300100:{0|0|0x3F800000|0x80000000|0x7FC00000}
// PON_FIXTURE fade: poke=0x40300104:{0|0|0x3F000000} poke=0x40300108:{0|0|0xBF800000}
// PON_TEST: args={0|1|0x100},{0|1|0x101},ptr,ptr,{10|0xFFFFFFFF|0xFFFFFFFF|0xFFFFFFFF|0|5|10},int
// PON_TEST: ret=void seeds=512 use=fx,fade poke=0x00326F24:{0x3F800000|0x3F000000} poke=0x00326E5C:{0x3F800000|0x3F000000}
PON_FUNC(0x0015DB23) void Effect_SetFade(u8 layer, u8 on, const Vec3Raw* from, const Vec3Raw* to, s32 frames, s32 unused) {
    u8 shortcut = 0;
    if (frames == 10) {
        if (g_gamePointers != NULL && g_gamePointers->m_004 < 10)
            frames = 0;
    } else if (frames == -1) {
        frames = 15;
        shortcut = 1;
    }
    mgFxFade* target = layer ? &g_fxFadeTarget1 : &g_fxFadeTarget0;
    g_fxFadeStart = g_fxFade;
    target->m_on = on;
    if (shortcut) {
        if (-0.98f >= from->x && -0.98f >= from->y && -0.98f >= from->z) {
            target->m_04 = 0.0f;
        } else if (from->x == 0.0f && from->y == 0.0f && from->z == 0.0f && to->x == 0.0f && to->y == 0.0f &&
                   to->z == 0.0f) {
            target->m_04 = 1.0f;
        }
    } else {
        target->m_fromR = from->x;
        target->m_fromG = from->y;
        target->m_fromB = from->z;
        target->m_toR = to->x;
        target->m_toG = to->y;
        target->m_toB = to->z;
    }
    g_fxFadeStart.m_step = 0;
    target->m_frames = frames;
    g_fxFadeStart.m_frames = frames;
    if (frames == 0) {
        g_fxFade = *target;
        g_fxFadeStart = *target;
    }
}

// Fraction step+1 / frames of the two counts (as unsigned), on the x87 stack.
static inline x87 Fraction(s32 step, s32 frames) {
    return (x87)(u32)(step + 1) / (x87)(u32)frames;
}

// One frame of the blur: the target follows its actor; current = start + (target - start)
// * (step+1)/frames (the size as an integer), or the target itself when done.
// PON_FIXTURE blend: poke=0x4010013C:{0|5|5|3|1|0xFFFFFFFF} poke=0x40100140:{0|4|0|5|2|0x7FFFFFFF}
// PON_FIXTURE blend: poke=0x40200134:{0|0x40400100} poke=0x002EEC5C:0x48000000
// PON_FIXTURE blend: poke=0x40100114:{0|1|0x80000000|0xFFFFFFFF|200} poke=0x40200114:{0|255|0x80000001|7}
// PON_TEST: args=ptr,ptr,ptr ret=void seeds=128 use=blend execute=0x0015D93F
PON_FUNC(0x0015DC6C) void Blur_Blend(mgFxBlur* current, mgFxBlur* start, mgFxBlur* target) {
    Vec3Raw* position = target->m_actor != NULL ? &target->m_actor->m_position : &g_mgFxViewport_002EEC5C->m_eye;
    target->m_position.x = position->x;
    target->m_position.y = position->y;
    target->m_position.z = position->z;
    if (start->m_frames == 0 || start->m_frames == start->m_step) {
        *current = *target;
        return;
    }
    f32 t = (f32)Fraction(start->m_step, start->m_frames);
    f32 s = 1.0f - t;
    current->m_position.x = start->m_position.x * s + target->m_position.x * t;
    current->m_position.y = start->m_position.y * s + target->m_position.y * t;
    current->m_position.z = start->m_position.z * s + target->m_position.z * t;
    current->m_18 = start->m_18 * s + target->m_18 * t;
    current->m_14 = (u32)(s64)((x87)start->m_14 * (x87)s + (x87)target->m_14 * (x87)t);
    start->m_step++;
}

// One frame of the tint: colour bytes and the four parameters blended on the x87 stack with
// the unrounded fraction (kept as bytes), the float with the rounded one.
// PON_FIXTURE blend2: poke=0x40100120:{0|5|5|3|1|0xFFFFFFFF} poke=0x40100124:{0|4|0|5|2|0x7FFFFFFF}
// PON_FIXTURE blend2: poke=0x40100108:{0|1|0x80000000|0xFFFFFFFF|200} poke=0x40200108:{0|255|0x80000001|7}
// PON_FIXTURE blend2: poke=0x40100114:{0|0x3FF|0xFFFFFF00} poke=0x40200114:{0|0x80|0x80000000}
// PON_TEST: args=ptr,ptr,ptr ret=void seeds=128 use=blend2
PON_FUNC(0x0015DDAA) void Tint_Blend(mgFxTint* current, mgFxTint* start, mgFxTint* target) {
    if (start->m_frames == 0 || start->m_frames == start->m_step) {
        *current = *target;
        return;
    }
    x87 t = Fraction(start->m_step, start->m_frames);
    f32 tf = (f32)t;
    f32 s = 1.0f - tf;
    current->m_r = (u8)(s64)((x87)start->m_r * (x87)s + (x87)target->m_r * t);
    current->m_g = (u8)(s64)((x87)start->m_g * (x87)s + (x87)target->m_g * t);
    current->m_b = (u8)(s64)((x87)start->m_b * (x87)s + (x87)target->m_b * t);
    current->m_08 = (u8)(s64)((x87)start->m_08 * (x87)s + (x87)target->m_08 * t);
    current->m_0C = (u8)(s64)((x87)start->m_0C * (x87)s + (x87)target->m_0C * t);
    current->m_10 = (u8)(s64)((x87)start->m_10 * (x87)s + (x87)target->m_10 * t);
    current->m_14 = (u8)(s64)((x87)start->m_14 * (x87)s + (x87)target->m_14 * t);
    current->m_1C = start->m_1C * s + target->m_1C * tf;
    start->m_step++;
}

// One frame of the fade: the six colour components and the factor.
// PON_TEST: args=ptr,ptr,ptr ret=void seeds=128 use=blend2
PON_FUNC(0x0015DF6C) void Fade_Blend(mgFxFade* current, mgFxFade* start, mgFxFade* target) {
    if (start->m_frames == 0 || start->m_frames == start->m_step) {
        *current = *target;
        return;
    }
    f32 t = (f32)Fraction(start->m_step, start->m_frames);
    f32 s = 1.0f - t;
    current->m_04 = start->m_04 * s + target->m_04 * t;
    current->m_fromR = start->m_fromR * s + target->m_fromR * t;
    current->m_fromG = start->m_fromG * s + target->m_fromG * t;
    current->m_fromB = start->m_fromB * s + target->m_fromB * t;
    current->m_toR = start->m_toR * s + target->m_toR * t;
    current->m_toG = start->m_toG * s + target->m_toG * t;
    current->m_toB = start->m_toB * s + target->m_toB * t;
    start->m_step++;
}

// Debug draw sizes kept as function-local statics (their guard 0x00327278); nothing
// else of the function survived in this build. Called by the possession pass.
PON_DATA(0x00327260) f32 g_fxDebugSize3[2];
PON_DATA(0x00327268) f32 g_fxDebugSize2[2];
PON_DATA(0x00327270) f32 g_fxDebugSize1[2];
PON_DATA(0x00327278) u32 g_fxDebugSizeGuard;
// PON_TEST: ret=void poke=0x00327278:{0|1|2|3|4|5|6|7|0x100} poke=0x00327270:int
PON_FUNC(0x0015E098) void Fx_DebugSizes() {
    if (!(g_fxDebugSizeGuard & 1)) {
        g_fxDebugSizeGuard |= 1;
        g_fxDebugSize1[0] = 0.1f;
        g_fxDebugSize1[1] = 0.1f;
    }
    if (!(g_fxDebugSizeGuard & 2)) {
        g_fxDebugSizeGuard |= 2;
        g_fxDebugSize2[0] = 0.2f;
        g_fxDebugSize2[1] = 0.2f;
    }
    if (!(g_fxDebugSizeGuard & 4)) {
        g_fxDebugSizeGuard |= 4;
        g_fxDebugSize3[0] = 0.3f;
        g_fxDebugSize3[1] = 0.3f;
    }
}

// True while the player's state flag (actor +0x178, byte +0x5D5 bit 0) is set.
static inline bool PlayerStateFlag() {
    mgFxActor* player = (mgFxActor*)g_gamePointers->playerActor;
    return player != NULL && player->m_178 != NULL && (player->m_178->m_5D5 & 1);
}

// Per frame: the three effects blend towards the layer-1 targets while the player's
// state flag is set (restarted every frame with the target's duration: an exponential
// approach), else towards layer 0.
// PON_FIXTURE upd: poke=0x00326F70:{1|1|1|0} poke=0x002EEC54:0x49000000 poke=0x49000144:{0x48000000|0x48000000|0}
// PON_FIXTURE upd: poke=0x48000178:{0x47000000|0x47000000|0} poke=0x470005D4:{0x100|0|0xFE00|0x300}
// PON_TEST: ret=void seeds=96 use=upd execute=0x0015D93F poke=0x00327180:{0|5} poke=0x00326E2C:{0|7} poke=0x00327138:{0|3} poke=0x00326E54:{0|4}
PON_FUNC(0x0015E111) void Effects_Update() {
    if (!g_fxInitialised)
        Effects_Init();
    if (PlayerStateFlag()) {
        s32 frames = g_fxTintTarget1.m_frames;
        g_fxTintStart = g_fxTint;
        g_fxTintStart.m_step = 0;
        g_fxTintStart.m_frames = frames;
        g_fxBlurStart = g_fxBlur;
        frames = g_fxBlurTarget1.m_frames;
        g_fxBlurStart.m_step = 0;
        g_fxBlurStart.m_frames = frames;
        Tint_Blend(&g_fxTint, &g_fxTintStart, &g_fxTintTarget1);
        Blur_Blend(&g_fxBlur, &g_fxBlurStart, &g_fxBlurTarget1);
        Fade_Blend(&g_fxFade, &g_fxFadeStart, &g_fxFadeTarget1);
        return;
    }
    Tint_Blend(&g_fxTint, &g_fxTintStart, &g_fxTintTarget0);
    Blur_Blend(&g_fxBlur, &g_fxBlurStart, &g_fxBlurTarget0);
    Fade_Blend(&g_fxFade, &g_fxFadeStart, &g_fxFadeTarget0);
}

void BulletTrails_UpdateAll();

// Per frame (0x000A8647 via SX2Game): the effects, then the bullet trails while debug
// setting +0x158 and g_bulletTrailsEnabled are set.
// PON_TEST: ret=void poke=0x002EF594:0x4A000000 poke=0x4A000158:{0|1|5} poke=0x002E12CC:{0|1|2}
PON_FUNC(0x0015E20E) void Effects_Frame() {
    Effects_Update();
    if (g_debugSettings->m_158 != 0 && g_bulletTrailsEnabled != 0)
        BulletTrails_UpdateAll();
}

// The implicit constructor of the eight 16-byte vectors at 0x003271D0 (dynamic
// initializer 0x00219F23; empty element constructor).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0015E230) mgFxVec4Array* mgFxVec4Array::Construct() {
    VectorConstructorIterator_00011087(v, sizeof(mgFxVec4), 8, (void*)&Ctor_000FA33B);
    return this;
}

// ---- bullet trails ---------------------------------------------------------------------
// The graphics device (sgGraphicsDevice_Xbox, vftable 0x002AD89C): the slots this file
// calls (offsets matter; names after the slot implementations, hypotheses).
class mgFxDevice {
public:
    virtual void vf00(); virtual void vf01();
    virtual void Slot02(int a);                                     // 0x08 (possession: 0x0F)
    virtual void SetCullMode(int mode);                             // 0x0C
    virtual void vf04(); virtual void vf05();
    virtual void SetZWriteEnable(u8 enable);                        // 0x18
    virtual void SetZEnable(u8 enable);                             // 0x1C
    virtual void vf08();
    virtual void SetBlendMode(int mode);                            // 0x24
    virtual void SetRenderState3C(u8 value);                        // 0x28
    virtual void Slot0B(f32 value);                                 // 0x2C
    virtual void Slot0C(int value);                                 // 0x30
    virtual void vf0D(); virtual void vf0E(); virtual void vf0F(); virtual void vf10();
    virtual void vf11(); virtual void vf12(); virtual void vf13(); virtual void vf14();
    virtual void vf15(); virtual void vf16(); virtual void vf17(); virtual void vf18();
    virtual void vf19(); virtual void vf1A(); virtual void vf1B(); virtual void vf1C();
    virtual void vf1D(); virtual void vf1E(); virtual void vf1F();
    virtual void SetVertexShader(u32 handle, int constants);       // 0x80
    virtual void vf21(); virtual void vf22(); virtual void vf23(); virtual void vf24();
    virtual void vf25();
    virtual void SetTextureAddress(int stage, int u, int v);       // 0x98
    virtual void vf27(); virtual void vf28(); virtual void vf29();
    virtual void SetTexture(int stage, void* texture);             // 0xA8
    virtual void vf2B(); virtual void vf2C(); virtual void vf2D(); virtual void vf2E();
    virtual void vf2F(); virtual void vf30(); virtual void vf31(); virtual void vf32();
    virtual void SetTransform(const Mat4* m);                      // 0xCC (0x00161D1E)
    virtual void vf34(); virtual void vf35(); virtual void vf36(); virtual void vf37();
    virtual void vf38(); virtual void vf39(); virtual void vf3A();
    virtual void DrawVertexBuffer(int kind, void* buffer, int count, int a4);   // 0xEC (0x00161F46)
};
extern mgFxDevice* g_mgFxDevice_003282D8;
PON_REF(0x003282D8, &g_mgFxDevice_003282D8);

void sgGpu_Marker_001604AE(int id, const char* name);     // jmp to the empty 0x00023ECD
PON_REF(0x001604AE, &sgGpu_Marker_001604AE);
u8 sgIsPaused_0016FCEF();
PON_REF(0x0016FCEF, &sgIsPaused_0016FCEF);
extern "C" double sqrt(double x);
u8 __thiscall Vec3Equals_0004CA48(const Vec3* a, const Vec3* b);   // SXCamera.cpp: all three equal
PON_REF(0x0004CA48, &Vec3Equals_0004CA48);

extern u32 g_flags_002EED30;            // bit 0: frozen (no trail ageing, no alpha change)
PON_REF(0x002EED30, &g_flags_002EED30);
extern f32 g_frameTime_002EECA4;
PON_REF(0x002EECA4, &g_frameTime_002EECA4);
extern u32 g_sgShader_BulletTrail_id_002E2140;   // shader program handle (SG\Shaders .data)
PON_REF(0x002E2140, &g_sgShader_BulletTrail_id_002E2140);

void sgShader_BulletTrail_SetStart_00174782(const Vec3* p);
PON_REF(0x00174782, &sgShader_BulletTrail_SetStart_00174782);
void sgShader_BulletTrail_SetEnd_001747BD(const Vec3* p);
PON_REF(0x001747BD, &sgShader_BulletTrail_SetEnd_001747BD);
void sgShader_BulletTrail_SetC5W_001747F8(f32 value);
PON_REF(0x001747F8, &sgShader_BulletTrail_SetC5W_001747F8);
void sgShader_BulletTrail_SetC4Z_00174807(f32 value);
PON_REF(0x00174807, &sgShader_BulletTrail_SetC4Z_00174807);
void sgShader_BulletTrail_SetFadeNear_00174816(f32 value);
PON_REF(0x00174816, &sgShader_BulletTrail_SetFadeNear_00174816);
void sgShader_BulletTrail_SetFadeFar_00174825(f32 value);
PON_REF(0x00174825, &sgShader_BulletTrail_SetFadeFar_00174825);
void sgShader_BulletTrail_SetTarget_00174834(const Vec3* p);
PON_REF(0x00174834, &sgShader_BulletTrail_SetTarget_00174834);
void sgShader_BulletTrail_SetColour_0017485F(const f32* colour);
PON_REF(0x0017485F, &sgShader_BulletTrail_SetColour_0017485F);

// The display (MG_Display.cpp's mgDisplayGame at 0x003126A8), as used here.
class mgFxTextureSource {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void* GetTexture();                                    // 0x08
};
class mgFxDisplay {
public:
    void* Get2AFB0Surface_00158CC1();
    void* Get2AFB4Surface_00158CD8();
    void SetViewport_00157966(int a);
    u8 m_00000[0x2AF60];
    mgFxTextureSource* m_2AF60;    // 0x2AF60
    u8 m_2AF64[0x2AFD8 - 0x2AF64];
    Mat4 m_2AFD8;                  // 0x2AFD8: the transform of the trail / possession passes
};
PON_REF(0x00158CC1, &mgFxDisplay::Get2AFB0Surface_00158CC1);
PON_REF(0x00158CD8, &mgFxDisplay::Get2AFB4Surface_00158CD8);
PON_REF(0x00157966, &mgFxDisplay::SetViewport_00157966);
extern mgFxDisplay* g_mgFxDisplay_003126A8;
PON_REF(0x003126A8, &g_mgFxDisplay_003126A8);

// The vertex buffer of the trail mesh (SG vertex buffer, 0x00170AC5 creates it).
struct mgFxStream {
    s32 stride;
    u8* base;
    s32 m_08;
    s32 m_0C;
};
class mgFxVertexBuffer {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void Unlock();                                         // 0x10
    void Stream0_00170CA5(mgFxStream* s);
    void Stream1_00170CEF(mgFxStream* s);
    u8 m_04[4];
    s32 m_vertexCount;             // 0x08
};
PON_REF(0x00170CA5, &mgFxVertexBuffer::Stream0_00170CA5);
PON_REF(0x00170CEF, &mgFxVertexBuffer::Stream1_00170CEF);
mgFxVertexBuffer* sgCreateVertexBuffer_00170AC5(int count, int format);
PON_REF(0x00170AC5, &sgCreateVertexBuffer_00170AC5);

// One trail (0x40 bytes) following a bullet actor.
struct mgBulletTrail {
    f32 m_life;                 // 0x00: frames left (> 0: alive)
    Vec3 m_start;               // 0x04: where the bullet was fired
    Vec3 m_end;                 // 0x10
    Vec3 m_dir;                 // 0x1C: unit direction of the first move
    f32 m_speed;                // 0x28: length of the first move (0 until it moved)
    f32 m_maxLength;            // 0x2C
    f32 m_length;               // 0x30: grows by m_speed per frame
    f32 m_index;                // 0x34
    f32 m_38;                   // 0x38: 10 when added
    struct mgTrailActor* m_actor;    // 0x3C: the bullet, NULL once it is gone
};
PON_SIZE(mgBulletTrail, 0x40);
struct mgTrailActor {
    u8 m_000[0x40];
    Mat4 m_matrix;              // 0x40
    u8 IsPlayer_000AF083();
};
PON_REF(0x000AF083, &mgTrailActor::IsPlayer_000AF083);

struct mgBulletTrails {
    u32 m_count;                // 0x00: trails alive after the last update
    f32 m_04;                   // 0x04: 0.01
    f32 m_alpha;                // 0x08
    f32 m_targetAlpha;          // 0x0C
    u32 m_10;
    mgFxVertexBuffer* m_mesh;   // 0x14
    u32 m_18;
    mgBulletTrail m_trails[40]; // 0x1C

    mgBulletTrails* Construct();                // 0x0015EB9F
    void Reset(void* level);                    // 0x0015E246
    void Clear();                               // 0x0015E288
    void Update();                              // 0x0015E290
    void Forget(mgTrailActor* actor);           // 0x0015E4C1
    mgBulletTrail* FindFree();                  // 0x0015E4DB
    void Render();                              // 0x0015E70E
    u8 Add(mgTrailActor* actor);                // 0x0015EABE
};
PON_SIZE(mgBulletTrails, 0xA1C);

// Level start (0x001662DA): no trails, every slot empty and numbered; the argument is not read.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0015E246) void mgBulletTrails::Reset(void* level) {
    m_count = 0;
    m_04 = 0.01f;
    m_alpha = 1.0f;
    for (s32 i = 0; i < 40; i++) {
        m_trails[i].m_actor = NULL;
        m_trails[i].m_life = 0.0f;
        m_trails[i].m_index = (f32)i;
    }
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0015E288) void mgBulletTrails::Clear() {
    m_18 = 0;
    m_count = 0;
}

// Per frame, unless frozen or paused: each live trail follows its bullet (its matrix's
// origin): the first move fixes speed and direction, the end is the bullet (or start +
// direction * the maximum once the trail is longer than that); the length grows by the
// speed and the life runs down by the frame time. Live trails are counted, except those
// whose bullet has not moved yet.
// The original wraps the bullet's TransformPoint in try { } catch (...) { trail->m_actor =
// NULL; trail->m_life = 0; continue; } (catch block 0x0015E48A resuming at 0x0015E4A7);
// nothing it calls throws in the harness (stubs), and the reconstruction has no
// exceptions: the resume block 0x0015E4A7-0x0015E4A9 cannot run.
// PON_FIXTURE trails: poke=0x002EED30:{0|0|0|1|2} poke=0x002EEC5C:0x48000000 poke=0x480002B0:float
// PON_FIXTURE trails: poke=0x002EECA4:{0x3F800000|0x3D088889|0}
// PON_FIXTURE trails: poke=0x4F00011C:{0x3F800000|0|0xBF800000|0x7FC00000|0x42A00000} poke=0x4F000158:{0x47000000|0|0x47100000}
// PON_FIXTURE trails: poke=0x4F000144:{0|0|0x3F800000} poke=0x4F000148:{0x44FA0000|0|0x3F000000}
// PON_FIXTURE trails: poke=0x4F00014C:{0|0x44FA0001|0x40000000|0x7FC00000}
// PON_FIXTURE trails: poke=0x4F00015C:{0x40000000|0|0xC0000000} poke=0x4F000160:float poke=0x4F000164:float
// PON_FIXTURE trails: poke=0x4F000178:{0x3F800000|0x40000000} poke=0x4F000198:0x47000000 poke=0x4F00019C:{0x47000000|0x47100000|0}
// PON_FIXTURE trails: poke=0x4F000184:{0|0x41200000} poke=0x4F000188:{0x44FA0000|0x41200000} poke=0x4F00018C:float
// PON_FIXTURE trails: poke=0x4F000120:{0|0x3F800000} poke=0x4F000124:{0|0x40000000} poke=0x4F000128:float
// PON_TEST: conv=thiscall ret=void seeds=128 use=trails stub=0x0016FCEF:{0|0|0|1}
// PON_TEST: stub=0x00110BEC:0 out=0x00110BEC:1:{0|0x3F800000|0x41200000|0x7FC00000}
// PON_TEST: out=0x00110BEC:1@4:{0|0x40000000|0xC1200000|0} out=0x00110BEC:1@8:{0|0x40400000|0x44FA0000|0}
// PON_TEST: execute=0x0004CA48 stub=0x001F91A8:f{1|2.5|0.333333333333|1e-3|0}
// PON_TEST: dead=0x0015E4A7-0x0015E4A9
PON_FUNC(0x0015E290) void mgBulletTrails::Update() {
    if (g_flags_002EED30 & 1)
        return;
    if (sgIsPaused_0016FCEF())
        return;
    f32 frameTime = *(f32*)((u8*)g_mgFxViewport_002EEC5C + 0x2B0) / g_frameTime_002EECA4;
    m_count = 0;
    for (s32 i = 0; i < 40; i++) {
        mgBulletTrail* trail = &m_trails[i];
        if (!(trail->m_life > 0.0f))
            continue;
        if (trail->m_actor != NULL) {
            Vec3 p;
            p.x = 0.0f;
            p.y = 0.0f;
            p.z = 0.0f;
            trail->m_actor->m_matrix.TransformPoint(&p, &p);
            if (Vec3Equals_0004CA48(&trail->m_start, &p))
                continue;
            if (trail->m_speed == 0.0f) {
                f32 dx = p.x - trail->m_start.x;
                f32 dy = p.y - trail->m_start.y;
                f32 dz = p.z - trail->m_start.z;
                f32 length = (f32)sqrt((double)((x87)dz * dz + (x87)dy * dy + (x87)dx * dx));
                trail->m_speed = length;
                f32 inv = 1.0f / length;
                trail->m_dir.x = dx * inv;
                trail->m_dir.y = dy * inv;
                trail->m_dir.z = dz * inv;
            }
            if (trail->m_length > trail->m_maxLength) {
                trail->m_end.x = trail->m_start.x + trail->m_maxLength * trail->m_dir.x;
                trail->m_end.y = trail->m_start.y + trail->m_dir.y * trail->m_maxLength;
                trail->m_end.z = trail->m_start.z + trail->m_dir.z * trail->m_maxLength;
            } else {
                trail->m_end = p;
            }
        }
        if (!(g_flags_002EED30 & 1)) {
            trail->m_length = trail->m_speed + trail->m_length;
            trail->m_life = trail->m_life - frameTime;
        }
        m_count++;
    }
}

// Drops a bullet actor from the trails that follow it (the trails stay).
// PON_TEST: conv=thiscall args={0x47000000|0} ret=void poke=0x4F000158:{0x47000000|0} poke=0x4F000198:{0x47000000|0x47100000}
// PON_TEST: poke=0x4F000A18:{0x47000000|0} poke=0x4F0001D8:{0|1}
PON_FUNC(0x0015E4C1) void mgBulletTrails::Forget(mgTrailActor* actor) {
    for (s32 i = 0; i < 40; i++) {
        if (m_trails[i].m_actor == actor)
            m_trails[i].m_actor = NULL;
    }
}

// The first slot whose life is over (life <= 0), else NULL.
// PON_FIXTURE lives: poke=0x4F00011C:{0x3F800000|0x3F800000|0x3F800000|0|0x80000000|0x7FC00000|0xBF800000}
// PON_FIXTURE lives: poke=0x4F00015C:{0x3F800000|0x3F800000|0} poke=0x4F00019C:{0x3F800000|0x3F800000|0}
// PON_FIXTURE lives: poke=0x4F0001DC:0x3F800000 poke=0x4F00021C:0x3F800000 poke=0x4F00025C:0x3F800000 poke=0x4F00029C:0x3F800000 poke=0x4F0002DC:0x3F800000 poke=0x4F00031C:0x3F800000
// PON_FIXTURE lives: poke=0x4F00035C:0x3F800000 poke=0x4F00039C:0x3F800000 poke=0x4F0003DC:0x3F800000 poke=0x4F00041C:0x3F800000 poke=0x4F00045C:0x3F800000 poke=0x4F00049C:0x3F800000
// PON_FIXTURE lives: poke=0x4F0004DC:0x3F800000 poke=0x4F00051C:0x3F800000 poke=0x4F00055C:0x3F800000 poke=0x4F00059C:0x3F800000 poke=0x4F0005DC:0x3F800000 poke=0x4F00061C:0x3F800000
// PON_FIXTURE lives: poke=0x4F00065C:0x3F800000 poke=0x4F00069C:0x3F800000 poke=0x4F0006DC:0x3F800000 poke=0x4F00071C:0x3F800000 poke=0x4F00075C:0x3F800000 poke=0x4F00079C:0x3F800000
// PON_FIXTURE lives: poke=0x4F0007DC:0x3F800000 poke=0x4F00081C:0x3F800000 poke=0x4F00085C:0x3F800000 poke=0x4F00089C:0x3F800000 poke=0x4F0008DC:0x3F800000 poke=0x4F00091C:0x3F800000
// PON_FIXTURE lives: poke=0x4F00095C:0x3F800000 poke=0x4F00099C:0x3F800000 poke=0x4F0009DC:0x3F800000 poke=0x4F000A1C:0x3F800000 poke=0x4F000A5C:0x3F800000 poke=0x4F000A9C:0x3F800000
// PON_FIXTURE lives: poke=0x4F000ADC:{0x3F800000|0x3F800000|0}
// PON_TEST: conv=thiscall ret=ptr seeds=96 use=lives
PON_FUNC(0x0015E4DB) mgBulletTrail* mgBulletTrails::FindFree() {
    for (s32 i = 0; i < 40; i++) {
        if (0.0f >= m_trails[i].m_life)
            return &m_trails[i];
    }
    return NULL;
}

// std::vector<T*>::size() (Dinkumware layout: allocator word, first, last, end). One body
// for every vector of 4-byte elements: the linker kept this unit's copy (SU_DataSet,
// SG_Shader, MeshMender and others call it too).
struct mgFxPtrVector {
    u8 m_alloc[4];
    void** m_first;
    void** m_last;
    void** m_end;
    u32 size() const;
};
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x40000000|0x40000010} poke=0x4F000108:{0x40000000|0x40000010|0x3FFFFFF0|0}
PON_FUNC(0x0015E4FC) u32 mgFxPtrVector::size() const {
    if (m_first == NULL)
        return 0;
    return (u32)(m_last - m_first);
}

// ---- codevision blend ------------------------------------------------------------------
// Per frame (MG_Display 0x00157BCA): g_codevisionNotFocus = !(player state flag); the blend
// moves by 0.05 towards the state (clamped to 0..1).
// PON_FIXTURE cv: poke=0x002EEC54:0x49000000 poke=0x49000144:{0x48000000|0x48000000|0}
// PON_FIXTURE cv: poke=0x48000178:{0x47000000|0x47000000|0} poke=0x470005D4:{0x100|0|0xFE00|0x300}
// PON_FIXTURE cv: poke=0x00326F4C:{0|1|0x100} poke=0x00326F50:{0|0x3F800000|0x3F733333|0x3D4CCCCC|0x7FC00000|0x3F000000|0xBF800000|0x80000000|0x80000000}
// PON_TEST: ret=void seeds=128 use=cv poke=0x002E12D0:{0x3D4CCCCD|0x3F800000|0x7FC00000|0|0}
PON_FUNC(0x0015E50F) void Codevision_Update() {
    if (PlayerStateFlag())
        g_codevisionNotFocus = 0;
    else
        g_codevisionNotFocus = 1;
    f32 direction = g_codevisionOn ? 1.0f : -1.0f;
    f32 v = g_codevisionRate * direction + g_codevisionBlend;
    g_codevisionBlend = 0.0f > v ? 0.0f : (v > 1.0f ? 1.0f : v);
}

// How far the blend is past the threshold: (blend - 0.01) / (1 - blend), clamped to 0..1;
// returned in ST0.
// PON_TEST: ret=double seeds=96 poke=0x00326F50:{0|0x3F800000|0x3F733333|0x3C23D70A|0x7FC00000|0x3F000000|0xBF800000|0x3F7FFFFF}
// PON_TEST: poke=0x002E12A8:{0x3C23D70A|0|0x3F000000}
PON_FUNC(0x0015E590) x87 Codevision_Amount() {
    f32 v = g_codevisionBlend;
    f32 t = (v - g_codevisionThreshold) / (1.0f - v);
    f32 r;
    if (0.0f > t)
        r = 0.0f;
    else {
        r = t;
        if (t > 1.0f)
            r = 1.0f;
    }
    return r;
}

// pow(amount * 0.95, 0.6) and pow(1 - amount * 0.95, 0.9), unrounded (shader colour
// scales, SG_Material.cpp and the shaders).
// PON_TEST: ret=double stub=0x0015E590:f{0|1|0.5|0.333333333333|nan} poke=0x002E12AC:float poke=0x002E12D8:float
PON_FUNC(0x0015E5DD) x87 Codevision_PowA() {
    return SXPow_0011000B((f32)(Codevision_Amount() * (x87)g_codevisionScale), g_codevisionPowA);
}

// PON_TEST: ret=double stub=0x0015E590:f{0|1|0.5|0.333333333333|nan} poke=0x002E12AC:float poke=0x002E12DC:float
PON_FUNC(0x0015E5FF) x87 Codevision_PowB() {
    return SXPow_0011000B((f32)((x87)1.0f - Codevision_Amount() * (x87)g_codevisionScale), g_codevisionPowB);
}

// NIM mode on (RIM, 0x00126D0D): keep copies of the six targets; off: put them back.
// PON_TEST: args={0|1|0x100} ret=void execute=0x0015D93F
PON_FUNC(0x0015E627) void Effects_SaveTargets(u8 save) {
    if (save) {
        g_fxSaved.tint[0] = g_fxTintTarget0;
        g_fxSaved.tint[1] = g_fxTintTarget1;
        g_fxSaved.blur[0] = g_fxBlurTarget0;
        g_fxSaved.blur[1] = g_fxBlurTarget1;
        g_fxSaved.fade[0] = g_fxFadeTarget0;
        g_fxSaved.fade[1] = g_fxFadeTarget1;
    } else {
        g_fxTintTarget0 = g_fxSaved.tint[0];
        g_fxTintTarget1 = g_fxSaved.tint[1];
        g_fxBlurTarget0 = g_fxSaved.blur[0];
        g_fxBlurTarget1 = g_fxSaved.blur[1];
        g_fxFadeTarget0 = g_fxSaved.fade[0];
        g_fxFadeTarget1 = g_fxSaved.fade[1];
    }
}

// The trails' update, except on level 7 load point 2 and without a player.
// PON_TEST: ret=void poke=0x002EEC54:0x49000000 poke=0x49000120:{7|7|3} poke=0x49000124:{2|1|2}
// PON_TEST: poke=0x00326F48:{0x4F000100|0} poke=0x49000144:{0x48000000|0}
PON_FUNC(0x0015E6DE) void BulletTrails_UpdateAll() {
    GamePointers* gp = g_gamePointers;
    if (gp->level == 7 && gp->loadpoint == 2)
        return;
    if (g_bulletTrails != NULL && gp->playerActor != NULL)
        g_bulletTrails->Update();
}

// .data of the trails and the possession pass.
PON_DATA(0x002E12E0) f32 g_trailFadeNear = 0.5f;
PON_DATA(0x002E12E4) f32 g_trailFadeFar = 1.5f;
PON_DATA(0x002E12E8) f32 g_trailWidthScale = 1.2f;
PON_DATA(0x002E12EC) f32 g_trailSegmentLength = 20.0f;
PON_DATA(0x002E12F0) s32 g_trailBlendMode = 1;
PON_DATA(0x002E12F4) u8 g_trailZWrite = 1;
PON_DATA(0x002E12F5) u8 g_trailZEnable = 1;
PON_DATA(0x002E12F8) f32 g_trailAlphaRate = 0.12f;
PON_DATA(0x002E12FC) f32 g_trailLife = 80.0f;
PON_DATA(0x002E1300) f32 g_trailMaxLength = 2000.0f;
PON_DATA(0x002E1304) f32 g_codevisionStrongLevel = 0.5f;
PON_DATA(0x002E1308) f32 g_possessionValueScale = 0.4f;
PON_DATA(0x002E130C) f32 g_possessionAlphaRef = 0.35f;

// Function-local static colour of the trail pass and its guard.
PON_DATA(0x0032727C) f32 g_trailColour[4];
PON_DATA(0x0032728C) u32 g_trailColourGuard;

// Draws the trails: the alpha follows the player's state flag (or game flag 0x400) at
// 0.12 per frame and snaps within 0.05; with alpha above 0.01, every live trail is
// drawn as up to (vertex count / 4) segments of the shared mesh, fewer for short
// trails, unless it has run past fade-far + 1.2 of its maximum length.
// PON_FIXTURE draw: poke=0x003282D8:0x4D000000 poke=0x4D000000:0x002AD89C poke=0x003126A8:0x4C000000
// PON_FIXTURE draw: poke=0x4C02AF60:0x4C100000 poke=0x4C100000:0x002ADF0C poke=0x002E2140:0x5A2E2140
// PON_FIXTURE draw: poke=0x4F000100:{1|1|1|0|40} poke=0x002EED30:{0|0|1} poke=0x002EEC54:0x49000000
// PON_FIXTURE draw: poke=0x49000144:{0x48000000|0x48000000|0} poke=0x49000000:{0|0x400|0x400|0xFFFFFBFF}
// PON_FIXTURE draw: poke=0x48000178:{0x47000000|0x47000000|0} poke=0x470005D4:{0x100|0|0x300}
// PON_FIXTURE draw: poke=0x4F000108:{0x3F800000|0|0x3F7AE148|0x3D4CCCCD|0x3C23D70A|0x7FC00000|0x3F000000}
// PON_FIXTURE draw: poke=0x4F000114:0x4B000000 poke=0x4B000008:{64|512|7|0|0xFFFFFFFC}
// PON_FIXTURE draw: poke=0x4F00011C:{0x3F800000|0|0x7FC00000} poke=0x4F00015C:{0|0x3F800000} poke=0x4F00019C:{0x3F800000|0}
// PON_FIXTURE draw: poke=0x4F000148:{0x44FA0000|0x3F800000|0} poke=0x4F00014C:{0x402CCCCD|0x402CCCCD|0|0x44FA0000|0x45200000|0x7FC00000|0x402CCCCE}
// PON_FIXTURE draw: poke=0x4F00012C:{0x42C80000|0x3C23D70A|0} poke=0x4F000130:{0|0x3F800000} poke=0x4F000134:float
// PON_FIXTURE draw: poke=0x4F000120:{0|0x3C23D70A} poke=0x4F000124:{0|0x3F800000} poke=0x4F000128:float
// PON_FIXTURE draw: poke=0x4F000188:{0x3F800000|0x7FC00000} poke=0x4F00018C:{0x3F000000|0x40000000|0x40200000}
// PON_FIXTURE draw: poke=0x0032728C:{0|1|0x101} poke=0x0032727C:float poke=0x002E12E4:{0x3FC00000|0|0xBF800000}
// PON_FIXTURE draw: execute=0x0011012B,0x0011066E deref=0x00161D1E:0:64
// PON_FIXTURE draw: execute=0x00174782,0x001747BD,0x001747F8,0x00174807,0x00174816,0x00174825,0x00174834,0x0017485F
// PON_FIXTURE draw: stub=0x001F91A8:f{1|2.5|100|0.1|7.75}
// PON_TEST: conv=thiscall ret=void seeds=384 use=draw
PON_FUNC(0x0015E70E) void mgBulletTrails::Render() {
    if (m_count == 0)
        return;
    if (!(g_flags_002EED30 & 1)) {
        mgFxActor* player = (mgFxActor*)g_gamePointers->playerActor;
        if (player != NULL && player->m_178 != NULL &&
            ((player->m_178->m_5D5 & 1) || (g_gamePointers->m_000 & 0x400)))
            m_targetAlpha = 1.0f;
        else
            m_targetAlpha = 0.0f;
        f32 alpha = (m_targetAlpha - m_alpha) * g_trailAlphaRate + m_alpha;
        m_alpha = alpha;
        f32 diff = m_targetAlpha - alpha;
        if (0.0f > diff)
            diff = 0.0f - diff;
        if (0.05f > diff)
            m_alpha = m_targetAlpha;
    }
    if (!(m_alpha > 0.01f))
        return;
    mgFxDevice* device = g_mgFxDevice_003282D8;
    mgFxDisplay* display = g_mgFxDisplay_003126A8;
    device->SetTexture(0, display->Get2AFB0Surface_00158CC1());
    device->SetTexture(3, display->m_2AF60->GetTexture());
    device->SetTextureAddress(3, 0, 0);
    device->SetCullMode(0);
    device->SetZEnable(g_trailZEnable);
    device->SetZWriteEnable(g_trailZWrite);
    device->SetBlendMode(g_trailBlendMode);
    device->SetVertexShader(g_sgShader_BulletTrail_id_002E2140, 0);
    Mat4 m(display->m_2AFD8);
    m.Transpose();
    device->SetTransform(&m);
    sgGpu_Marker_001604AE(0x7E4, "Bullet Trails");
    if (!(g_trailColourGuard & 1)) {
        g_trailColourGuard |= 1;
        g_trailColour[0] = 0.45f;
        g_trailColour[1] = 0.55f;
        g_trailColour[2] = 0.55f;
        g_trailColour[3] = 0.95f;
    }
    f32 colour[4];
    colour[0] = g_trailColour[0];
    colour[1] = g_trailColour[1];
    colour[2] = g_trailColour[2];
    colour[3] = g_trailColour[3];
    colour[3] = colour[3] * m_alpha;
    sgShader_BulletTrail_SetColour_0017485F(colour);
    for (s32 i = 0; i < 40; i++) {
        mgBulletTrail* trail = &m_trails[i];
        if (trail->m_life == 0.0f)
            continue;
        s32 segments = m_mesh->m_vertexCount / 4;
        f32 fsegments = (f32)segments;
        f32 span = fsegments * g_trailSegmentLength;
        sgShader_BulletTrail_SetStart_00174782(&trail->m_dir);
        sgShader_BulletTrail_SetEnd_001747BD(&trail->m_start);
        sgShader_BulletTrail_SetTarget_00174834(&trail->m_end);
        sgShader_BulletTrail_SetC5W_001747F8(g_trailWidthScale * span);
        f32 ratio = trail->m_length / trail->m_maxLength;
        if (ratio > g_trailFadeFar + 1.2f)
            continue;
        sgShader_BulletTrail_SetC4Z_00174807(ratio);
        sgShader_BulletTrail_SetFadeNear_00174816(g_trailFadeNear);
        sgShader_BulletTrail_SetFadeFar_00174825(g_trailFadeFar);
        f32 dy = trail->m_end.y - trail->m_start.y;
        f32 dx = trail->m_end.x - trail->m_start.x;
        f32 dz = trail->m_end.z - trail->m_start.z;
        f32 lengthSq = dz * dz + dy * dy + dx * dx;
        f32 v = 0.01f > lengthSq ? 0.01f : lengthSq;
        s32 n = (s32)(s64)(sqrt((double)v) / (x87)span * (x87)fsegments);
        if (n < segments)
            segments = n;
        if (segments > 0)
            device->DrawVertexBuffer(5, m_mesh, segments, 0);
    }
    device->SetTextureAddress(0, 2, 2);
    device->SetTextureAddress(3, 2, 2);
    device->SetTexture(0, NULL);
    device->SetTexture(3, NULL);
    sgGpu_Marker_001604AE(0, "BLANK");
}

// Forgets a bullet actor (actor removal, 0x0003071E / 0x000B21A6).
// PON_TEST: args={0x47000000|0} ret=void poke=0x00326F48:{0x4F000100|0}
PON_FUNC(0x0015EAAA) void BulletTrails_Forget(mgTrailActor* actor) {
    if (g_bulletTrails != NULL)
        g_bulletTrails->Forget(actor);
}

// A new trail for a bullet actor: at most 26 counted trails unless the player shot;
// starts at the actor's origin with 80 frames of life and a maximum length of 2000.
// PON_FIXTURE add: stub=0x000AF083:{0|1|0x100} poke=0x4F000100:{0|0x19|0x1A|0xFFFFFFFF}
// PON_FIXTURE add: poke=0x4F00011C:{0x3F800000|0|0x3F800000} poke=0x4F00015C:{0|0x3F800000}
// PON_FIXTURE add: poke=0x4F00019C:{0x3F800000|0} out=0x00110BEC:1:float out=0x00110BEC:1@4:float out=0x00110BEC:1@8:float
// PON_FIXTURE add: execute=0x0015E4DB,0x0011012B
// PON_TEST: conv=thiscall args={0x47000000|0x47100000} ret=bool seeds=96 use=add poke=0x002E12FC:float poke=0x002E1300:float
PON_FUNC(0x0015EABE) u8 mgBulletTrails::Add(mgTrailActor* actor) {
    if (!actor->IsPlayer_000AF083() && m_count > 0x19)
        return 0;
    mgBulletTrail* trail = FindFree();
    if (trail == NULL)
        return 0;
    trail->m_actor = actor;
    Mat4 m(actor->m_matrix);
    Vec3 p;
    p.x = 0.0f;
    p.y = 0.0f;
    p.z = 0.0f;
    m.TransformPoint(&p, &p);
    trail->m_start.x = p.x;
    trail->m_start.y = p.y;
    trail->m_start.z = p.z;
    trail->m_maxLength = g_trailMaxLength;
    trail->m_life = g_trailLife;
    trail->m_speed = 0.0f;
    trail->m_length = 0.0f;
    trail->m_38 = 10.0f;
    return 1;
}

// True while the first codevision power is above 0.5 (x87 compare).
// PON_TEST: ret=bool stub=0x0015E5DD:f{0|1|0.5|0.50000000001|0.49999999|nan} poke=0x002E1304:float
PON_FUNC(0x0015EB76) u8 Codevision_IsStrong() {
    return Codevision_PowA() > (x87)g_codevisionStrongLevel;
}

// PON_TEST: ret=void poke=0x00326F48:{0x4F000100|0}
PON_FUNC(0x0015EB8F) void BulletTrails_RenderAll() {
    if (g_bulletTrails != NULL)
        g_bulletTrails->Render();
}

// The trails' constructor (MG_Display 0x0015BA9F): 40 empty slots and the shared mesh of
// 128 quads (0x200 vertices): quad j at depth j/128, half-width 5 * width[j % 8], corner
// texture coordinates 0/1.
// PON_FIXTURE mesh: stub=0x00170AC5:0x4B000000 poke=0x4B000000:0x002AEA2C
// PON_FIXTURE mesh: out=0x00170CA5:0@0:{0x18|0x10} out=0x00170CA5:0@4:{0x4A000000|0x4A100000}
// PON_FIXTURE mesh: out=0x00170CEF:0@0:{0x10|0x18} out=0x00170CEF:0@4:{0x4A200000|0x4A300000}
// PON_TEST: conv=thiscall ret=ptr seeds=16 use=mesh
PON_FUNC(0x0015EB9F) mgBulletTrails* mgBulletTrails::Construct() {
    m_count = 0;
    VectorConstructorIterator_00011087(m_trails, sizeof(mgBulletTrail), 40, (void*)&Ctor_000FA33B);
    f32 widths[8];
    widths[0] = 1.0f;
    widths[1] = Bits(0x3F942D0D);
    widths[2] = Bits(0x3FC2AC07);
    widths[3] = Bits(0x3F9B0DB2);
    widths[4] = Bits(0x3FCFA55F);
    widths[5] = Bits(0x3FAD2BCA);
    widths[6] = Bits(0x3F9B0DB2);
    widths[7] = Bits(0x3F89D78D);
    mgFxVertexBuffer* mesh = sgCreateVertexBuffer_00170AC5(0x200, 6);
    mgFxStream positions;
    positions.base = NULL;
    positions.m_08 = 0;
    positions.stride = 0;
    positions.m_0C = 0;
    mesh->Stream0_00170CA5(&positions);
    mgFxStream uvs;
    uvs.base = NULL;
    uvs.m_08 = 0;
    uvs.stride = 0;
    uvs.m_0C = 0;
    mesh->Stream1_00170CEF(&uvs);
    for (s32 j = 0; j < 0x80; j++) {
        f32 z = (f32)j * 0.0078125f;
        f32 w = widths[j % 8] * 5.0f;
        for (s32 k = 0; k < 4; k++) {
            s32 v = j * 4 + k;
            f32* p = (f32*)(positions.base + v * positions.stride);
            f32* t = (f32*)(uvs.base + v * uvs.stride);
            switch (k) {
            case 0:
                p[0] = 0.0f - w;
                p[1] = 0.0f - w;
                t[1] = 0.0f;
                t[0] = 0.0f;
                break;
            case 1:
                p[1] = 0.0f - w;
                p[0] = w;
                t[0] = 1.0f;
                t[1] = 0.0f;
                break;
            case 2:
                p[0] = w;
                p[1] = w;
                t[0] = 1.0f;
                t[1] = 1.0f;
                break;
            case 3:
                p[0] = 0.0f - w;
                p[1] = w;
                t[1] = 1.0f;
                t[0] = 0.0f;
                break;
            }
            p[2] = z;
            t[2] = 0.0f;
        }
    }
    mesh->Unlock();
    m_mesh = mesh;
    return this;
}

// PON_TEST: args={0x47000000|0} ret=void poke=0x00326F48:{0x4F000100|0}
PON_FUNC(0x0015ED61) void BulletTrails_Add(mgTrailActor* actor) {
    if (g_bulletTrails != NULL)
        g_bulletTrails->Add(actor);
}

// ---- possession pass -------------------------------------------------------------------
struct mgPossessionState {
    u32 m_flags;                // bit 0: active
    u8 m_04[8];
    f32 m_0C;                   // strength (* 0.4 to the shader)
};
struct mgPossessionActor {
    u8 m_000[0x158];
    f32 m_158;                  // level of detail (converted to int)
    u8 m_15C[0x178 - 0x15C];
    struct { u8 m_000[0x6EC]; u32 m_6EC; }* m_178;
};
// The patch model of an actor (0x0016E2F2) and its render elements.
class mgPossessionMaterial {
public:
    virtual void vf00();
    virtual void SetupPass(int skinnedObject, int a2);             // 0x04 (sgMaterial slot 1)
};
class mgPossessionElement {
public:
    virtual void vf00();
    virtual void Draw();                                           // 0x04
    virtual mgPossessionMaterial* GetMaterial();                   // 0x08
};
struct mgPossessionModel {
    u8 m_00[0x4C];
    mgFxPtrVector* m_elements;  // 0x4C: the vector is at +4 of this object
};
// A possessed actor of the list (0x48 bytes or more).
struct mgPossessionNode {
    u32 m_flags;                // 0x00: 0x20 = no material lookup
    u8 m_04[8];
    f32 m_vector[3];            // 0x0C: to the shader
    u8 m_18[0x2C - 0x18];
    mgPossessionState* m_state; // 0x2C
    u8 m_30[4];
    mgPossessionActor* m_actor; // 0x34
    u8 m_38[4];
    u32 m_materialCrc;          // 0x3C
    s32 m_index;                // 0x40: -1 = none
    mgPossessionNode* m_next;   // 0x44
};
struct mgPossessionList {
    u32 m_flags;                // bit 0: draw; bit 1: look the materials up (cleared after the pass)
    u8 m_04[4];
    mgPossessionNode* m_first;  // 0x08
};
struct mgFxScene {
    u8 m_00[0xDC];
    mgPossessionList m_possession;   // 0xDC
};
struct mgFxViewportScene {
    u8 m_000[0x4BC];
    mgFxScene* m_scene;         // 0x4BC
};

class mgFxMaterialLibrary {
public:
    void* FindMaterialByCrc_000A8F8A(u32 crc, int a2);
};
PON_REF(0x000A8F8A, &mgFxMaterialLibrary::FindMaterialByCrc_000A8F8A);
extern mgFxMaterialLibrary* g_mgFxMaterialLibrary_0032C6C0;
PON_REF(0x0032C6C0, &g_mgFxMaterialLibrary_0032C6C0);
mgPossessionModel* sgActor_GetPatchModel_0016E2F2(mgPossessionActor* actor, s32 lod);
PON_REF(0x0016E2F2, &sgActor_GetPatchModel_0016E2F2);
u8 sgActor_Fn_0016E35B(mgPossessionActor* actor);
PON_REF(0x0016E35B, &sgActor_Fn_0016E35B);
void sgSetCurrentElement_001687B6(mgPossessionElement* element);   // stores it at 0x0033EA3C
PON_REF(0x001687B6, &sgSetCurrentElement_001687B6);
struct mgSkinnedObject {
    u32 m_00;
    mgPossessionActor* m_actor;
    mgPossessionModel* m_model;
};
s32 sgMaterial_AddSkinnedObject_001797B4(const mgSkinnedObject* object);
PON_REF(0x001797B4, &sgMaterial_AddSkinnedObject_001797B4);
extern u8 g_sgMaterialPossessionPass_00374E9C;
PON_REF(0x00374E9C, &g_sgMaterialPossessionPass_00374E9C);
void sgShader_SetPossessionVector_001768BC(const f32* v);
PON_REF(0x001768BC, &sgShader_SetPossessionVector_001768BC);
void sgShader_SetPossessionValue_001768E7(f32 value);
PON_REF(0x001768E7, &sgShader_SetPossessionValue_001768E7);
void sgShader_SetPossessionColour_001768F6(const f32* colour);
PON_REF(0x001768F6, &sgShader_SetPossessionColour_001768F6);

// Function-local static colour of the possession pass and its guard.
PON_DATA(0x00327290) f32 g_possessionColour[4];
PON_DATA(0x003272A0) u32 g_possessionColourGuard;

// Draws the possessed actors of the scene's list (MG_Display 0x0015B7F1): for each active
// one (state bit 0) with an actor, its patch model's elements with the possession shader
// constants in skinned-object pass mode (g_sgMaterialPossessionPass set around each
// element's material set-up). Materials are looked up by crc while list bit 1 is set (or
// for nodes without an index); the bit is cleared at the end.
// PON_FIXTURE pos: poke=0x002EEC5C:0x48000000 poke=0x480004BC:0x47000000 poke=0x470000DC:{3|1|3|0|2}
// PON_FIXTURE pos: poke=0x470000E4:{0x46000000|0x46000000|0} poke=0x003282D8:0x4D000000 poke=0x4D000000:0x002AD89C
// PON_FIXTURE pos: poke=0x46000000:{0|0x20} poke=0x4600002C:{0x45000000|0x45000000|0} poke=0x45000000:{1|1|0}
// PON_FIXTURE pos: poke=0x4500000C:float poke=0x46000034:{0x44000000|0x44000000|0} poke=0x4600003C:int
// PON_FIXTURE pos: poke=0x46000040:{0xFFFFFFFF|2|0xFFFFFFFF} poke=0x46000044:{0x46100000|0}
// PON_FIXTURE pos: poke=0x46100000:{0x20|0} poke=0x4610002C:0x45000000 poke=0x46100034:{0x44000000|0}
// PON_FIXTURE pos: poke=0x46100040:{5|0xFFFFFFFF} poke=0x46100044:0 poke=0x0032C6C0:{0x43F00000|0}
// PON_FIXTURE pos: poke=0x44000158:{0x40000000|0x3F800000|0xC0000000} poke=0x44000178:{0x43E00000|0}
// PON_FIXTURE pos: poke=0x003126A8:0x4C000000 poke=0x4C02AF60:0x4C100000 poke=0x4C100000:0x002ADF0C
// 0x0016E35B is always false here: with a NULL patch model and true the original reads
// NULL+0x4C (both builds then call through random vtables whose stack cleanup is unknown).
// PON_FIXTURE pos: stub=0x0016E2F2:{0x43000000|0x43000000|0} stub=0x0016E35B:0
// PON_FIXTURE pos: poke=0x4300004C:0x42000000 poke=0x42000008:0x41000000 poke=0x4200000C:{0x41000008|0x41000000|0x41000004}
// PON_FIXTURE pos: poke=0x41000000:0x40F00000 poke=0x41000004:0x40F10000 poke=0x40F00000:0x002AE4E0 poke=0x40F10000:0x002AE4E0
// PON_FIXTURE pos: poke=0x40F00004:0x40E00000 poke=0x40F10004:0x40E00000 poke=0x40E00000:0x002AFA34
// PON_FIXTURE pos: execute=0x00162EFA,0x0015E4FC,0x001768BC,0x001768E7,0x001768F6 deref=0x001797B4:0:12
// PON_FIXTURE pos: poke=0x003272A0:{0|1|0x101} poke=0x00327290:float poke=0x002E1308:float poke=0x002E130C:float
// PON_TEST: ret=void seeds=192 use=pos
PON_FUNC(0x0015ED75) void Possession_Render() {
    mgPossessionList* list = &((mgFxViewportScene*)g_mgFxViewport_002EEC5C)->m_scene->m_possession;
    if (!(list->m_flags & 1))
        return;
    mgFxDevice* device = g_mgFxDevice_003282D8;
    device->Slot02(0xF);
    device->SetZWriteEnable(0);
    device->SetZEnable(1);
    Fx_DebugSizes();
    s32 firstIndex = -1;
    for (mgPossessionNode* node = list->m_first; node != NULL; node = node->m_next) {
        mgPossessionState* state = node->m_state;
        if (state == NULL || !(state->m_flags & 1))
            continue;
        if ((node->m_index == -1 || (list->m_flags & 2)) && !(node->m_flags & 0x20) &&
            g_mgFxMaterialLibrary_0032C6C0 != NULL)
            g_mgFxMaterialLibrary_0032C6C0->FindMaterialByCrc_000A8F8A(node->m_materialCrc, 0);
        if (firstIndex == -1 && node->m_index != -1)
            firstIndex = node->m_index;
        if (node->m_actor == NULL)
            continue;
        g_mgFxDisplay_003126A8->SetViewport_00157966(0);
        mgPossessionActor* actor = node->m_actor;
        mgPossessionModel* model = sgActor_GetPatchModel_0016E2F2(actor, (s32)actor->m_158);
        mgFxDisplay* display = g_mgFxDisplay_003126A8;
        device->SetTexture(0, display->Get2AFB4Surface_00158CD8());
        device->SetTexture(3, display->m_2AF60->GetTexture());
        device->SetTextureAddress(3, 0, 0);
        device->SetRenderState3C(1);
        device->Slot0B(g_possessionAlphaRef);
        device->Slot0C(5);
        device->SetBlendMode(0);
        device->SetZEnable(1);
        device->SetZWriteEnable(0);
        sgShader_SetPossessionVector_001768BC(node->m_vector);
        sgShader_SetPossessionValue_001768E7(node->m_state->m_0C * g_possessionValueScale);
        if (!(g_possessionColourGuard & 1)) {
            g_possessionColourGuard |= 1;
            g_possessionColour[0] = 0.15f;
            g_possessionColour[2] = 0.15f;
            g_possessionColour[1] = 0.18f;
            g_possessionColour[3] = 0.0f;
        }
        sgShader_SetPossessionColour_001768F6(g_possessionColour);
        sgGpu_Marker_001604AE(0xBBB, "Possession Actor");
        if (model != NULL || sgActor_Fn_0016E35B(node->m_actor)) {
            mgSkinnedObject object;
            object.m_00 = actor->m_178 != NULL ? actor->m_178->m_6EC : 0;
            object.m_model = model;
            object.m_actor = actor;
            s32 skinned = sgMaterial_AddSkinnedObject_001797B4(&object);
            mgFxPtrVector* elements = (mgFxPtrVector*)((u8*)model->m_elements + 4);
            s32 count = elements->size();
            for (s32 k = 0; k < count; k++) {
                device->SetTransform((const Mat4*)((u8*)display + 0xCC));
                mgPossessionElement* element = (mgPossessionElement*)elements->m_first[k];
                sgSetCurrentElement_001687B6(element);
                mgPossessionMaterial* material = element->GetMaterial();
                g_sgMaterialPossessionPass_00374E9C = 1;
                material->SetupPass(skinned, 0);
                g_sgMaterialPossessionPass_00374E9C = 0;
                element->Draw();
            }
        }
        device->SetTexture(3, NULL);
        device->SetTextureAddress(3, 2, 2);
        device->SetRenderState3C(0);
        device->SetBlendMode(0);
        sgGpu_Marker_001604AE(0, "BLANK");
        device->Slot02(0xF);
    }
    list->m_flags &= ~2u;
}
