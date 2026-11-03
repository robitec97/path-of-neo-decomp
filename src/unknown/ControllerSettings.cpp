// ControllerSettings.cpp - the controller schemes ("common\misc\ControllerSettingsV2.bin")
// and the player's pad input: the buttons of the current scheme, the left
// stick turned into a heading relative to the camera and the actor, direction
// bits, and the pad combos of the player's actor (functions 0x00082091-0x00082F36).
//
// File: name and directory are hypotheses. No __FILE__ string, class name or
// allocation name other than "ControllerSettings" lies in the range. It is a
// translation unit of its own: AnimEd\Skeleton.cpp's last strings and floats end
// at 0x00285E50, then a 4-byte gap aligns this file's .rdata to 8 (0x00285E58,
// its first message), as at other file starts (e.g. FightAI.cpp -> FlightFight
// at 0x002853F8); its .data starts at 0x002D07A4, its .bss at 0x002FBE04. The
// next file's table at 0x00285F50 again follows a 4-byte gap.
//
// Float code: scalar SSE, except the stick angle and magnitude, which MSVC
// finishes on the x87 stack from values returned in ST0 (atan2, sqrt, fabs),
// rounding once when it stores them. Those expressions use the x87 type.
#include <pon/pon.h>

#include "NoisePilot3/unknown/DiskManFront.h"
#include "unknown/GamePointers.h"
#include "unknown/Pad.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"

extern "C" double fabs(double x);
extern "C" double sqrt(double x);

// The original tests the player's actor for NULL after paths that already used
// it (a NULL actor reaches them only through stubbed calls); this keeps clang
// from dropping those tests.
#define CTL_OPAQUE(p) __asm__("" : "+r"(p))

// ---- types ------------------------------------------------------------------------------

// One controller scheme (0x40 bytes): the pad button of each action. Only the
// first ten words are read; +0x04 is the camera-reset button (12 or 15).
struct CtlConfig {
    s32 button[10];
    u8 m_28[0x40 - 0x28];
};
PON_SIZE(CtlConfig, 0x40);

// A pad's input as the game reads it (0x134 bytes; SX2Game.cpp keeps one per pad
// at 0x002EED68 and calls CtlPadInput_Update every frame).
struct CtlPadInput {
    u32 flags;                  // 0x00: action and direction bits of this update
    f32 heading;                // 0x04: stick heading relative to the actor (-180..180)
    u32 prevFlags;              // 0x08: flags of the previous update
    u32 m_0C;
    f32 holdTime;               // 0x10: frames button 3 is held alone
    u32 m_14;
    f32 lookX;                  // 0x18: second stick
    f32 lookY;                  // 0x1C
    f32 cameraHeading;          // 0x20: stick heading relative to the camera
    f32 yawDiff;                // 0x24: camera yaw - actor yaw, 0..360
    f32 stickAngle;             // 0x28: stick angle in degrees
    f32 stickLength;            // 0x2C
    f32 stickActivity;          // 0x30: grows with turning and pushing, decays by 0.95
    s32 comboStep[32];          // 0x34: progress of each pad combo
    f32 comboTime[32];          // 0xB4: updates in the current step
};
PON_SIZE(CtlPadInput, 0x134);

// A step of a pad combo (0x10 bytes; value -1 ends the combo).
struct CtlComboStep {
    s32 value;                  // 0x0: buttons (& mask) to reach
    u32 mask;                   // 0x4
    s32 maxWait;                // 0x8: updates allowed while still on the way
    s32 holdTime;               // 0xC: updates to hold; 0 = no hold step
};
PON_SIZE(CtlComboStep, 0x10);

struct CtlComboDef {
    u8 m_00[0x10];
    CtlComboStep* steps;        // 0x10
    s32 bit;                    // 0x14: the combo's bit in the actor's masks
};
PON_SIZE(CtlComboDef, 0x18);

struct CtlComboSet {
    u8 m_00[0x60];
    s32 count;                  // 0x60
    CtlComboDef* defs;          // 0x64
};
PON_OFFSET(CtlComboSet, defs, 0x64);

struct CtlActor;

// SX2ActorAI (actor+0x178), the fields used here.
struct CtlActorAI {
    u8 m_000[0x41C];
    CtlActor* actor;            // 0x41C: the actor this AI drives
    CtlComboSet* combos;        // 0x420: the actor's pad combos
    u8 m_424[0x5D4 - 0x424];
    u32 m_5D4;                  // 0x5D4: 0x50 fixes the camera (yaw 180, actor 0); 0x80, 0x80000
    u32 m_5D8;                  // 0x5D8: 0xFE4000 tested
    u8 m_5DC[0x5F0 - 0x5DC];
#ifdef PON_PORT
    // The port: 0x000B65AB returns x87 (double there); an indirect call must use the
    // definition's type, or arm64 reads the result from the wrong register.
    x87 (*message)(s32 id, CtlActorAI* ai, s32 a3);
#else
    f32 (*message)(s32 id, CtlActorAI* ai, s32 a3);  // 0x5F0: 0x000B65AB; message 0x26 returns a float
#endif
    u8 m_5F4[0x680 - 0x5F4];
    void* m_680;                // 0x680
    void* m_684;                // 0x684
};
PON_OFFSET(CtlActorAI, m_5D4, 0x5D4);
PON_OFFSET(CtlActorAI, message, 0x5F0);
PON_OFFSET(CtlActorAI, m_684, 0x684);

struct CtlFaction {
    u8 m_00[8];
    u32 flags;                  // 0x08: 0x400000 tested
};
struct CtlBrain {               // actor+0x16C
    u8 m_000[0x5C];
    CtlFaction* faction;        // 0x5C
    u8 m_060[0x270 - 0x60];
    s32 m_270;                  // 0x270
};
PON_OFFSET(CtlBrain, m_270, 0x270);
struct CtlActorType {           // actor+0x144
    u8 m_00[0x2C];
    s32 id;                     // 0x2C: 0xBB, 0x125 tested
};
struct CtlActor {
    u8 m_000[0x88];
    u32 m_88;                   // 0x88: 4 tested
    u8 m_08C[0xB0 - 0x8C];
    u32 combosActive;           // 0xB0: combos still running
    u8 m_0B4[4];
    u32 combosDone2;            // 0xB8
    u8 m_0BC[4];
    u32 combosDone;             // 0xC0
    u8 m_0C4[0x144 - 0xC4];
    CtlActorType* type;         // 0x144
    u8 m_148[0x16C - 0x148];
    CtlBrain* brain;            // 0x16C
    u8 m_170[0x178 - 0x170];
    CtlActorAI* ai;             // 0x178
    u8 m_17C[0x3D0 - 0x17C];
    f32 health;                 // 0x3D0 (hypothesis)
    u8 m_3D4[0x420 - 0x3D4];
    CtlActor* m_420;            // 0x420
    u8 m_424[0x42C - 0x424];
    CtlActor* m_42C;            // 0x42C
    u8 m_430[0x4C8 - 0x430];
    u32 m_4C8;                  // 0x4C8: 0x1000 tested

    bool Fn_000B10D5();         // the player's timer +0x864->+0xB8 is over a limit (thiscall)
    bool HasGun_000AF374();     // Actor_HasGun(this)
};
PON_OFFSET(CtlActor, combosActive, 0xB0);
PON_OFFSET(CtlActor, combosDone, 0xC0);
PON_OFFSET(CtlActor, health, 0x3D0);
PON_OFFSET(CtlActor, m_4C8, 0x4C8);
PON_REF(0x000B10D5, &CtlActor::Fn_000B10D5);
PON_REF(0x000AF374, &CtlActor::HasGun_000AF374);

// The player object (CSX3Player, SX3Player.h), the fields used here.
struct CtlPlayer {
    u8 m_000[0xD8];
    void* inventory;            // 0xD8
    u8 m_0DC[0x1A0 - 0xDC];
    u8 m_1A0;                   // 0x1A0
    u8 m_1A1[0x1A8 - 0x1A1];
    s32 m_1A8;                  // 0x1A8: 2/3 while locked on (CSpecialMoveCamLinkUp)

    bool IsFlag98Set_00047D78(s32 bit);
    bool IsState3Or4_00047DE6();
};
PON_OFFSET(CtlPlayer, m_1A0, 0x1A0);
PON_OFFSET(CtlPlayer, m_1A8, 0x1A8);
PON_REF(0x00047D78, &CtlPlayer::IsFlag98Set_00047D78);
PON_REF(0x00047DE6, &CtlPlayer::IsState3Or4_00047DE6);
extern CtlPlayer* g_ctlPlayer_002CF220;
PON_REF(0x002CF220, &g_ctlPlayer_002CF220);

// Cameras of the viewport's blender (AnimEd\Camera.cpp).
struct CtlCamera {
    u8 m_000[0x104];
    s32 m_104;
};
struct CtlBlender {
    CtlCamera* FindCamera_00054C97(s32 id, bool create, f32 blend);
};
PON_REF(0x00054C97, &CtlBlender::FindCamera_00054C97);
struct CtlViewport {
    u8 m_000[0x2AC];
    CtlBlender* blender;        // 0x2AC
};
extern CtlViewport* g_ctlViewport_002EEC5C;   // the current viewport
extern CtlViewport* g_ctlViewport_002EF590;   // the viewport list
PON_REF(0x002EEC5C, &g_ctlViewport_002EEC5C);
PON_REF(0x002EF590, &g_ctlViewport_002EF590);

// The Louie user interface (SX2Game.cpp's Louie_002EFB4C).
struct CtlLouie {
    void Fn_00144F00();         // refreshes its items (calls slot 5 of each)
};
PON_REF(0x00144F00, &CtlLouie::Fn_00144F00);
extern CtlLouie* g_ctlLouie_002EFB4C;
PON_REF(0x002EFB4C, &g_ctlLouie_002EFB4C);

// ---- other externals ------------------------------------------------------------------------
extern GamePointers* g_gamePointers;
PON_REF(0x002EEC54, &g_gamePointers);
extern DebugSettings* g_debugSettings;
PON_REF(0x002EF594, &g_debugSettings);
extern s32 g_ctlFrame_002EEC88;               // platform frame counter
PON_REF(0x002EEC88, &g_ctlFrame_002EEC88);
extern f32 g_ctlFrameTime_002EECA4;           // platform frame time
PON_REF(0x002EECA4, &g_ctlFrameTime_002EECA4);
extern u8 g_ctlToggleOption_002EF5E0;         // option: button 0 toggles instead of holding
PON_REF(0x002EF5E0, &g_ctlToggleOption_002EF5E0);
extern u8 g_ctlToggleOption_002EF5E1;         // option: button 6 toggles instead of holding
PON_REF(0x002EF5E1, &g_ctlToggleOption_002EF5E1);

bool File_Exists_00157291(const char* name, bool inWad);
u32 File_GetSize_001572E0(const char* name, bool inWad);
PON_REF(0x00157291, &File_Exists_00157291);
PON_REF(0x001572E0, &File_GetSize_001572E0);
x87 Atan2_00027528(f32 y, f32 x);
PON_REF(0x00027528, &Atan2_00027528);
void SX2Game_RestoreSoundState();
PON_REF(0x00043F15, &SX2Game_RestoreSoundState);
void Hud_Fn_0013E035();                        // Louie: weapon selection from the inventory
PON_REF(0x0013E035, &Hud_Fn_0013E035);
void Hud_PadInput_0013D23C(CtlPadInput* in);   // Louie: pad input for a held object (type 0xB0)
PON_REF(0x0013D23C, &Hud_PadInput_0013D23C);

// ---- data ---------------------------------------------------------------------------------
// .data 0x002D07A4-0x002D080F. 0x002D07A8-0x002D07C7 are not referenced here.
PON_DATA(0x002D07A4) s32 g_ctlLockOnEnabled = 1;    // also read by 0x00023F76, 0x0002AE3B, 0x00051A6F
PON_DATA(0x002D07A8) f32 g_ctlUnused7A8 = 5.0f;
// 0x002D07AC: this unit's std::string (the per-file header string, see
// StaticInitializers.cpp): empty, capacity 15, initialised statically; its
// atexit destructor is 0x0021B064. Declared by its bytes in DkString's layout
// (SU/DkString.h), because a DkString definition would give this file a
// dynamic initializer (DkString() is out of line).
struct CtlStaticString {
    u8 m_alval;              // 0x00
    union {
        char buf[16];
        char* ptr;
    } m_bx;                  // 0x04
    u32 m_size;              // 0x14
    u32 m_res;               // 0x18: capacity
};
PON_SIZE(CtlStaticString, 0x1C);
PON_OFFSET(CtlStaticString, m_res, 0x18);
PON_DATA(0x002D07AC) CtlStaticString g_ctlString = {0, {{0}}, 0, 15};
PON_DATA(0x002D07C8) s32 g_ctlLockDelayInit = 15;   // g_ctlLockDelay restarts from here
PON_DATA(0x002D07CC) s32 g_ctlLockDelay = -1;       // counts down; -1 = off
PON_DATA(0x002D07D0) s32 g_ctlHoldFrames = 5;       // frames since button 0 was released before holding counts
// Direction bits of the four quadrants (0x2D07D4 + 4 * quadrant; the fifth wraps).
PON_DATA(0x002D07D4) u32 g_ctlDirBits[5] = {2, 8, 1, 4, 2};
PON_DATA(0x002D07E8) s32 g_ctlUnused7E8[4] = {0, 0, 0, 0};
PON_DATA(0x002D07F8) f32 g_ctlWalkActivity = 250.0f;  // below it the stick may walk (0.33 < length)
PON_DATA(0x002D07FC) f32 g_ctlRunActivity = 150.0f;   // below it the stick may run (0.66 < length)
PON_DATA(0x002D0800) f32 g_ctlActivityMax = 320.0f;
PON_DATA(0x002D0804) f32 g_ctlActivityDecay = 0.95f;
PON_DATA(0x002D0808) f32 g_ctlPushScale = 1.5f;
PON_DATA(0x002D080C) f32 g_ctlTurnScale = 1.0f;

// .bss 0x002FBE04-0x002FBE27.
PON_DATA(0x002FBE04) s32 g_ctl_002FBE04;      // also read by 0x00025708
PON_DATA(0x002FBE08) u8 g_ctlToggle0;          // button 0 toggled on
PON_DATA(0x002FBE09) u8 g_ctlToggle6;          // button 6 toggled on
PON_DATA(0x002FBE0A) u8 g_ctlLockToggle;
PON_DATA(0x002FBE0B) u8 g_ctlLockToggle2;      // only cleared in this build
PON_DATA(0x002FBE0C) CtlConfig* g_ctlConfigs;  // the file's records
PON_DATA(0x002FBE10) CtlConfig* g_ctlCurrent;  // "gCurrentControllerSettings"
PON_DATA(0x002FBE14) CtlConfig* g_ctlPrevious;
PON_DATA(0x002FBE18) s32 g_ctlConfigCount;
PON_DATA(0x002FBE20) u8 g_ctlLockPending;
PON_DATA(0x002FBE24) s32 g_ctlReleaseFrame;    // frame button 0 was last released

// ==== the controller schemes ==================================================================
// Scheme `index` is record index + 3 of the file (the range check is against the
// record count, so the last three indexes read past the file's records).
// PON_TEST: args={0|1|2|5|-1|6|7} ret=void seeds=96 poke=0x002FBE0C:0x40100000
// PON_TEST: poke=0x002FBE10:{0x40100100|0|0x40100140|0x401000C0|0x40100180}
// PON_TEST: poke=0x002FBE18:{6|3|1|0} poke=0x002EF594:0x40200000 poke=0x402002E8:{0|1|1}
// PON_TEST: poke=0x002EFB4C:{0x40300000|0|0x40300000}
PON_FUNC(0x00082091) void ControllerSettings_Set(s32 index) {
    if (g_ctlCurrent == NULL)
        return;
    if (index < 0 || index >= g_ctlConfigCount) {
        RimTrace("Warning, error trying to set controller config %d.  Setting default scheme instead.\n", index);
        index = 0;
    }
    CtlConfig* config = &g_ctlConfigs[index + 3];
    CtlConfig* old = g_ctlCurrent;
    if (old == config)
        return;
    g_ctlCurrent = config;
    g_ctlPrevious = old;
    if (g_debugSettings->m_2E8 != 0 && g_ctlLouie_002EFB4C != NULL)
        g_ctlLouie_002EFB4C->Fn_00144F00();
}

// Whether scheme `index` is NOT the current one.
// PON_TEST: args={0|1|2|-3} ret=int poke=0x002FBE0C:0x40100000 poke=0x002FBE10:{0x401000C0|0x40100100|0x40100140|0}
PON_FUNC(0x000820F9) BOOL ControllerSettings_IsNotCurrent(s32 index) {
    return &g_ctlConfigs[index + 3] != g_ctlCurrent;
}

// PON_TEST: args={0|1|2|-1} ret=void poke=0x002FBE10:{0|0x40100000|0x40100000}
PON_FUNC(0x00082117) void ControllerSettings_SetCameraReset(BOOL on) {
    if (g_ctlCurrent == NULL) {
        RimTrace("Warning, SetCameraReset is being called before gCurrentControllerSettings is initialized\n");
        return;
    }
    g_ctlCurrent->button[1] = on ? 12 : 15;
}

// PON_TEST: ret=int poke=0x002FBE10:{0|0x40100000|0x40100000} poke=0x40100004:{12|15|12|0}
PON_FUNC(0x0008213E) BOOL ControllerSettings_GetCameraReset() {
    return g_ctlCurrent != NULL && g_ctlCurrent->button[1] == 12;
}

// ==== pad combos ===================================================================================
// Advances every running combo of the set by this update's buttons: an even
// step waits until (buttons & mask) == value (while the buttons stay a subset of
// the value, for at most maxWait updates), an odd step holds them for holdTime
// updates; a step with value -1 completes the combo (its bit moves from
// `active` to `done` and `done2`). Any other input drops the combo.
// PON_FIXTURE combo: poke=0x40300060:{2|1|3|0} poke=0x40300064:0x40400000
// PON_FIXTURE combo: poke=0x40400010:{0x40500000|0|0x40500000} poke=0x40400014:{3|0|31}
// PON_FIXTURE combo: poke=0x40400028:{0x40500020|0x40500000} poke=0x4040002C:{5|1}
// PON_FIXTURE combo: poke=0x40400040:{0x40500040|0} poke=0x40400044:{7|2}
// PON_FIXTURE combo: poke=0x40500000:{0x11|0x11|0x10|-1} poke=0x40500004:{0x11|0x13|0xFF}
// PON_FIXTURE combo: poke=0x40500008:{2|0|-1} poke=0x4050000C:{1|0|3}
// PON_FIXTURE combo: poke=0x40500010:{0x11|-1|0x10} poke=0x40500014:{0x13|0x11}
// PON_FIXTURE combo: poke=0x40500018:{2|5} poke=0x4050001C:{0|2|1}
// PON_FIXTURE combo: poke=0x40500020:{-1|0x30|0x10} poke=0x40500024:0x31 poke=0x40500028:{1|3} poke=0x4050002C:{2|0}
// PON_FIXTURE combo: poke=0x40500040:{-1|1} poke=0x40500044:{1|3}
// PON_FIXTURE combo: poke=0x40100000:{0x11|0x10|0x01|0x31|0x13|0} poke=0x40100034:{0|1|2|3|4}
// PON_FIXTURE combo: poke=0x40100038:{0|1|2|3} poke=0x4010003C:{0|1|2}
// PON_FIXTURE combo: poke=0x401000B4:{0|0x3F800000|0x40400000|0x40800000|0x7FC00000}
// PON_FIXTURE combo: poke=0x401000B8:{0|0x40000000|0x40A00000} poke=0x401000BC:{0|0x40400000|0x41000000}
// PON_FIXTURE combo: poke=0x40000100:int poke=0x40000200:int poke=0x40000300:{0xFFFFFFFF|0x88|0x08|0x80000008|0}
// PON_TEST: args=0x40000100,0x40000200,0x40000300,0x40300000,0x40100000 ret=void seeds=256 use=combo
PON_FUNC(0x00082154) void Combo_Update(u32* done, u32* done2, u32* active, CtlComboSet* set, CtlPadInput* in) {
    s32 count = set->count;
    if (count <= 0)
        return;
    CtlComboDef* def = set->defs;
    s32* step = in->comboStep;
    do {
        u32 bit = 1u << def->bit;
        if ((*active & bit) && def->steps != NULL) {
            CtlComboStep* s = &def->steps[*step / 2];
            if (s->value == -1) {
                *done2 |= 1u << def->bit;
                *done |= 1u << def->bit;
                *active &= ~(1u << def->bit);
            } else {
                f32* time = (f32*)(step + 32);
                u32 held;
                if (*step & 1) {
                    if ((s32)(s->mask & in->flags) != s->value)
                        goto fail;
                    if (*time > (f32)s->holdTime) {
                        (*step)++;
                        *time = 0.0f;
                    }
                } else {
                    held = s->mask & in->flags;
                    if ((s32)held == s->value) {
                        *step += s->holdTime == 0 ? 2 : 1;
                        *time = 0.0f;
                    } else if (held != (in->flags & (u32)s->value) || *time > (f32)s->maxWait) {
                    fail:
                        *active &= ~bit;
                    }
                }
                *time = *time + 1.0f;
            }
        }
        def++;
        step++;
    } while (--count != 0);
}

// ==== the player's pad input ========================================================================
// Reads the pad through the current scheme's buttons (defaults when there is
// none) into `in`: the left stick's angle, length and activity, its heading
// relative to the camera and the actor and a direction bit, action bits, the
// second stick, the lock-on state and the actor's pad combos. `noMove`
// leaves the left stick out (not in debug mode 3).
// PON_FIXTURE input: poke=0x002EF594:0x40800000 poke=0x40800314:{0|3|0|0|0|3}
// PON_FIXTURE input: poke=0x002FBE10:{0x40900000|0|0x40900040|0x40900080} poke=0x40900000:{10|15|12|1|15}
// PON_FIXTURE input: poke=0x40900004:{15|15|12|15|3} poke=0x40900008:9 poke=0x4090000C:6 poke=0x40900010:7
// PON_FIXTURE input: poke=0x40900014:8 poke=0x40900018:14 poke=0x4090001C:13 poke=0x40900020:11 poke=0x40900024:12
// PON_FIXTURE input: poke=0x40900040:{15|3} poke=0x40900044:{15|7} poke=0x40900080:{5|9} poke=0x40900084:{6|9}
// PON_FIXTURE input: poke=0x002EEC54:0x40A00000 poke=0x40A00004:{5|9|4|5|100} poke=0x40A00000:{0|0|0x10|0x1000|0}
// PON_FIXTURE input: poke=0x40A00144:{0x40B00000|0x40B00000|0x40B00000|0}
// PON_FIXTURE input: poke=0x002EEC5C:0x40C00000 poke=0x40C002AC:0x40C10000 poke=0x002EF590:0x40C00000
// PON_FIXTURE input: stub=0x00054C97:{0|0x40D00000|0|0|0x40D00000}
// PON_FIXTURE input: stub=0x0003A7E9:{0|1|1|0|1|0|0|1|1} stub=0x0003A84C:{0|1|0|1|1|0|1|0|0|1}
// PON_FIXTURE input: stub=0x0003A8C2:{0|1|0|0|1|0} stub=0x00047D78:{0|1|1|0} stub=0x00047DE6:{0|1|0}
// PON_FIXTURE input: stub=0x0003AF61:f{0|0.5|-1|0.25|0.75|-0.3|1|-0.9|0.1}
// PON_FIXTURE input: stub=0x00027528:f{0|0.7853981633974483|-2.5|3.14159|-0.1|1.2}
// PON_FIXTURE input: execute=0x001F91A8
// PON_FIXTURE input: stub=0x000B65AB:f{0|6|-6|5|-5.5|2}
// PON_FIXTURE input: poke=0x40E005D4:{0|0x50|0x40|0x10|0x80} poke=0x40E005F0:0x000B65AB
// PON_FIXTURE input: poke=0x40E0041C:{0x40F00000|0|0x40F00000} poke=0x40E00420:0x40300000 poke=0x40300060:0
// PON_FIXTURE input: poke=0x40100000:int poke=0x40100008:int poke=0x40100010:{0|0x41F00000|0x41000000|0x41F80000|0x7FC00000}
// PON_FIXTURE input: poke=0x40100028:{0|0x42B40000|0xC3200000|0x43340000} poke=0x4010002C:{0|0x3F800000|0x3F000000}
// PON_FIXTURE input: poke=0x40100030:{0|0x42C80000|0x43960000|0x43480000|0x43A00000}
// PON_FIXTURE input: poke=0x002EEC88:{100|3|50|7} poke=0x002FBE24:{0|90|1|0} poke=0x002EECA4:{0x3F800000|0x41F00000}
// PON_FIXTURE input: poke=0x002EF5E0:{0|1|0} poke=0x002EF5E1:{0|1|1|0} poke=0x002FBE08:{0|1|0} poke=0x002FBE09:{0|1|0|1}
// PON_FIXTURE input: poke=0x002CF220:0x41000000 poke=0x410001A8:{0|1|3|2} poke=0x410000D8:{0|1|1}
// PON_FIXTURE input: poke=0x40B00420:{0|0x41100000|0x41100000|0} poke=0x40B0042C:{0|0x41100000|0x41200000}
// PON_FIXTURE input: poke=0x41100088:{0|4|0} poke=0x41100144:{0x41300000|0x41300000|0} poke=0x4130002C:{0xBB|0x125|0xBB|0}
// PON_FIXTURE input: poke=0x40B0016C:0x41400000 poke=0x41400270:{0|1|0|0} poke=0x4140005C:0x41500000
// PON_FIXTURE input: poke=0x41500008:{0|0|0x400000|0} poke=0x40B004C8:{0|0|0|0x1000|0}
// PON_FIXTURE input: poke=0x40B003D0:{0x3F800000|0|0x42C80000|0xBF800000} poke=0x40B00178:0x41600000
// PON_FIXTURE input: poke=0x416005D4:{0|0x80|0x80080|0x80000} poke=0x416005D8:{0|0x4000|0|0x100000|0}
// PON_FIXTURE input: poke=0x41600680:{0|0|1} poke=0x41600684:{0|0|0|1}
// PON_FIXTURE input: stub=0x000B10D5:{0|0|1} stub=0x000AF374:{0|1|0}
// PON_FIXTURE input: poke=0x002D07A4:{1|1|0|1} poke=0x002D07CC:{-1|5|1|0|-1} poke=0x002FBE0A:{0|1|0|1}
// PON_FIXTURE input: poke=0x002FBE0B:{0|0|1} poke=0x002FBE20:{0|1|0} poke=0x002FBE04:{0|1}
// PON_FIXTURE input: poke=0x002D080C:{0x3F800000|0x3DCCCCCD|0x3FB504F3} poke=0x002D0804:{0x3F733333|0x3F7FBE77}
// The direction loop that adds 360 cannot run: the heading was brought into
// -180..180 just before, so 225 - heading is at least 45 (infinities never
// leave the loops before it).
// PON_TEST: args=0x40E80000,0x40100000,{0|0|0|1},float,float,0x40E00000 ret=void seeds=1024 use=input
// PON_TEST: dead=0x0008268F-0x00082696
PON_FUNC(0x0008228F) void CtlPadInput_Update(Pad* pad, CtlPadInput* in, bool noMove, f32 cameraYaw, f32 actorYaw,
                                             CtlActorAI* ai) {
    if (g_debugSettings->m_314 == 3)
        noMove = false;
    s32 b0 = 10, b1 = 15, b2 = 9, b3 = 6, b4 = 7, b5 = 8, b6 = 14, b7 = 13, b8 = 11, b9 = 12;
    CtlConfig* config = g_ctlCurrent;
    if (config != NULL) {
        b0 = config->button[0];
        b1 = config->button[1];
        b2 = config->button[2];
        b3 = config->button[3];
        b4 = config->button[4];
        b5 = config->button[5];
        b6 = config->button[6];
        b7 = config->button[7];
        b8 = config->button[8];
        b9 = config->button[9];
        if (b0 == b1) {
            // Button 0 and the camera reset share a button: move the reset.
            if (b0 == 15) {
                config->button[1] = 12;
                b1 = 12;
            } else {
                config->button[1] = 15;
                b1 = 15;
            }
        }
    }
    u32 prev = in->flags;
    in->flags = 0;
    in->prevFlags = prev;
    if (g_gamePointers->m_004 < 5)
        return;
    in->flags = 0;

    if (pad->IsDown(b8) && pad->IsPressed(b8)) {
        CtlCamera* camera = g_ctlViewport_002EEC5C->blender->FindCamera_00054C97(9, false, 1.0f);
        if (camera != NULL)
            camera->m_104 = 1;
        in->flags |= 0x1000;
    }

    // The left stick.
    f32 stickX = pad->Axis(0x11, 0x13);
    f32 stickY = pad->Axis(0x12, 0x10);
    if (ai->m_5D4 & 0x50) {
        cameraYaw = 180.0f;
        actorYaw = 0.0f;
    }
    in->yawDiff = cameraYaw - actorYaw;
    while (in->yawDiff < 0.0f)
        in->yawDiff += 360.0f;
    while (in->yawDiff > 360.0f)
        in->yawDiff -= 360.0f;
    f32 y = 0.0f;
    f32 x;
    if (!noMove) {
        y = stickY;
        x = stickX;
    } else {
        x = 0.0f;
    }
    f32 angle = (f32)-(Atan2_00027528(x, y) * (x87)0x1.CA5DCp+5f);
    f32 turn = angle - in->stickAngle;
    while (turn > 180.0f)
        turn -= 360.0f;
    while (turn < -180.0f)
        turn += 360.0f;
    x87 activity = (x87)fabs(turn) * (x87)g_ctlTurnScale;
    in->stickAngle = angle;
    in->stickActivity = (f32)(activity + (x87)in->stickActivity);
    x87 length = (x87)sqrt((f64)((x87)x * (x87)x + (x87)y * (x87)y));
    x87 push = length - (x87)in->stickLength;
    in->stickLength = (f32)length;
    activity = ((x87)fabs((f64)push) * (x87)g_ctlPushScale * (x87)30.0f + (x87)in->stickActivity) *
               (x87)g_ctlActivityDecay;
    in->stickActivity = (f32)activity;
    if (activity > (x87)g_ctlActivityMax)
        in->stickActivity = g_ctlActivityMax;
    f32 absX = (f32)fabs(x);
    f32 sum = (f32)((x87)fabs(y) + (x87)absX);
    f32 heading;
    if (sum == 0.0f) {
        heading = 0.0f;
    } else {
        in->cameraHeading = angle - cameraYaw;
        heading = in->cameraHeading + actorYaw;
    }
    while (heading > 180.0f)
        heading -= 360.0f;
    while (heading < -180.0f)
        heading += 360.0f;
    in->heading = heading;
    if (sum != 0.0f) {
        u32 flags = in->flags;
        if ((s32)flags >= 0) {
            bool canMove = true;
            GamePointers* gp = g_gamePointers;
            if (gp != NULL) {
                CtlActor* player = (CtlActor*)gp->playerActor;
                if (player != NULL) {
                    CtlActor* other = player->m_420;
                    if (other != NULL && other->type != NULL && !(other->m_88 & 4) && other->type->id == 0xBB)
                        canMove = false;
                }
                if (player->brain->m_270 == 1)
                    canMove = false;
                if (!canMove)
                    goto direction;
            }
            if (sum > 0.66f && in->stickActivity < g_ctlRunActivity)
                in->flags = flags | 0x40;
            else if (sum > 0.33f && in->stickActivity < g_ctlWalkActivity)
                in->flags = flags | 0x80;
        }
    direction:
        f32 a = 0.0f - heading + 225.0f;
        while (a < 0.0f)
            a += 360.0f;
        while (a > 360.0f)
            a -= 360.0f;
        in->flags |= g_ctlDirBits[-(s32)(a * (-1.0f / 90.0f))];
        if ((in->prevFlags ^ in->flags) & 0xF)
            in->flags |= 0x100;
    }

    f32 v = ai->message(0x26, ai, 0);
    if (v > 5.0f || v < -5.0f)
        in->flags |= 0x10;
    if (!(g_gamePointers->m_000 & 0x10) && !(g_gamePointers->m_000 & 0x1000)) {
        if (pad->IsPressed(b9) && g_ctlPlayer_002CF220->IsFlag98Set_00047D78(0))
            SX2Game_RestoreSoundState();
    }
    if (pad->IsDown(b7))
        in->flags |= 0x1040000;
    Hud_Fn_0013E035();
    Hud_PadInput_0013D23C(in);

    if (!noMove) {
        if (pad->IsDown(b5)) {
            if (pad->IsPressed(b5))
                in->flags |= 0x400;
            in->flags |= 0x200000;
        }
        if (g_ctlPlayer_002CF220->m_1A8 != 0) {
            in->flags &= ~0x10u;
            in->cameraHeading = 0.0f - actorYaw;
        }
        if (pad->IsReleased(b0))
            g_ctlReleaseFrame = g_ctlFrame_002EEC88;
        if (!g_ctlToggleOption_002EF5E0)
            g_ctlToggle0 = 0;
        if (g_ctlFrame_002EEC88 - g_ctlReleaseFrame > g_ctlHoldFrames && pad->IsDown(b0)) {
            if (!g_ctlToggleOption_002EF5E0)
                in->flags |= 0x800000;
            else if (pad->IsPressed(b0))
                g_ctlToggle0 = g_ctlToggle0 == 0;
        }
        if (g_ctlToggle0)
            in->flags |= 0x800000;
        if (!(in->flags & 0x800000) && g_ctlPlayer_002CF220->IsState3Or4_00047DE6())
            in->flags |= 0x800000;
        if (pad->IsPressed(b2))
            in->flags |= 0x10000;
        if (pad->IsReleased(b3)) {
            if (30.0f > in->holdTime)
                in->flags |= 0x800;
            in->holdTime = 0.0f;
        } else if (pad->IsDown(b3)) {
            if (pad->IsDown(b2)) {
                if (pad->IsPressed(b2) || pad->IsPressed(b3))
                    in->flags |= 0x10800;
            } else {
                in->holdTime += g_ctlFrameTime_002EECA4;
                if (in->holdTime >= 30.0f)
                    in->flags |= 0x20000;
            }
        }
        if (pad->IsDown(b4)) {
            in->flags |= 0x2000000;
            if (pad->IsPressed(b4))
                in->flags |= 0x4000;
        }
    } else {
        in->flags &= ~0xC0u;
    }

    if (g_ctlPlayer_002CF220->IsFlag98Set_00047D78(0x1B)) {
        if (!g_ctlToggleOption_002EF5E1) {
            if (pad->IsDown(b6))
                in->flags |= 0x80000;
            if (pad->IsPressed(b6))
                in->flags |= 0x10000000;
        } else {
            if (pad->IsPressed(b6))
                g_ctlToggle6 = g_ctlToggle6 == 0;
            if (((CtlActor*)g_gamePointers->playerActor)->health <= 0.0f)
                g_ctlToggle6 = 0;
            if (g_ctlToggle6)
                in->flags |= 0x80000;
            else
                in->flags &= ~0x80000u;
        }
        if (((CtlActor*)g_gamePointers->playerActor)->health <= 0.0f)
            in->flags &= ~0x10080000u;
    }
    if (pad->IsPressed(b1))
        in->flags |= 0x40000000;
    if (noMove) {
        pad->Axis(0x11, 0x13);
        pad->Axis(0x12, 0x10);
    }
    in->lookX = pad->Axis(0x15, 0x17);
    in->lookY = pad->Axis(0x16, 0x14);
    if (g_ctlViewport_002EF590->blender->FindCamera_00054C97(0xC, false, 1.0f) != NULL) {
        in->flags &= 0xDDCC2000;
        in->lookX = pad->Axis(0x11, 0x13);
        in->lookY = pad->Axis(0x12, 0x10);
        in->cameraHeading = 0.0f;
        in->yawDiff = 0.0f;
        in->heading = 0.0f;
    }
    if (g_gamePointers != NULL && g_gamePointers->playerActor != NULL &&
        (((CtlActor*)g_gamePointers->playerActor)->Fn_000B10D5() ||
         ((CtlActor*)g_gamePointers->playerActor)->health <= 0.0f))
        in->flags &= ~0x10080000u;
    if (g_debugSettings->m_314 == 3 && (in->flags & 0x80000))
        in->flags &= 0xEFF7FFFF;
    if (g_gamePointers != NULL && g_gamePointers->playerActor != NULL) {
        CtlActorAI* playerAI = ((CtlActor*)g_gamePointers->playerActor)->ai;
        if (playerAI != NULL && (playerAI->m_5D4 & 0x80)) {
            if ((in->flags & 0x18) == 0x18)
                in->flags &= 0xFFFFFDEF;
            if ((in->flags & 0x14) == 0x14)
                in->flags &= 0xFFFFFDEF;
        }
    }

    // Lock-on.
    if (g_ctlPlayer_002CF220->inventory != NULL) {
        CtlActor* player = (CtlActor*)g_gamePointers->playerActor;
        if (player != NULL) {
            if ((player->brain != NULL && (player->brain->faction->flags & 0x400000)) || (player->m_4C8 & 0x1000)) {
                in->flags = (in->flags & ~0x1000000u) | 0x4002000;
                player->ai->m_5D4 &= ~0x80000u;
                g_ctlPlayer_002CF220->m_1A8 = 0;
                goto countdown;
            }
            if (player->m_420 != NULL && player->m_420->type->id == 0x125) {
                if (player->ai != NULL && !(player->ai->m_5D8 & 0xFE4000)) {
                    in->flags |= 0x1000000;
                    g_ctlLockDelay = -1;
                }
                goto countdown;
            }
        }
        if (g_ctlLockOnEnabled != 0) {
            if (player->HasGun_000AF374())
                goto locked;
            if (g_ctlLockOnEnabled != 0)
                goto release;
        }
        if (!(player->ai->m_5D8 & 0xFE4000))
            goto release;
    locked:
        if (g_gamePointers->m_000 & 0x10)
            goto countdown;
        if (!(in->flags & 0x1000000) && pad->IsPressed(4))
            g_ctlLockToggle = g_ctlLockToggle == 0;
        if (pad->IsPressed(b7) && g_ctlLockOnEnabled != 0 && player->ai->m_680 == NULL &&
            player->ai->m_684 == NULL) {
            if (!g_ctlLockToggle)
                goto lockOn;
            g_ctlLockToggle = 0;
        }
        if (g_ctlLockToggle) {
            CTL_OPAQUE(player);
            if (player != NULL && player->ai != NULL && (player->ai->m_5D8 & 0xFE4000)) {
                in->flags = (in->flags & 0xFEFBFFFF) | 0x2000;
                g_ctlLockDelay = -1;
            }
        } else {
        lockOn:
            if ((player->m_42C == NULL || player->m_420 == player->m_42C) && player->ai != NULL &&
                !(player->ai->m_5D8 & 0xFE4000)) {
                in->flags |= 0x1000000;
                g_ctlLockDelay = -1;
            }
        }
        if (pad->IsPressed(5))
            g_ctlLockToggle = 0;
        if (pad->IsPressed(3))
            g_ctlLockToggle = 0;
        goto countdown;

    release:
        g_ctlLockToggle = 0;
        if (g_ctlLockOnEnabled == 0 ? g_ctlLockToggle2 != 0 : (in->flags & 0x800000) != 0) {
            if (g_ctlLockPending) {
                g_ctlLockPending = 0;
                CTL_OPAQUE(player);
                if (player != NULL && player->ai != NULL && (player->ai->m_5D8 & 0xFE4000))
                    g_ctlLockPending = 1;
            } else if (player->m_42C != NULL && player->m_420 != player->m_42C) {
                in->flags = (in->flags & ~0x1000000u) | 0x4002000;
                player->ai->m_5D4 &= ~0x80000u;
                g_ctlLockPending = 1;
            } else {
                g_ctlLockDelay = -1;
                in->flags = (in->flags & ~0x2000u) | 0x1000000;
                if (g_ctl_002FBE04 == 0)
                    player->ai->m_5D4 |= 0x80000;
                if (g_ctlPlayer_002CF220->m_1A8 != 3)
                    g_ctlPlayer_002CF220->m_1A8 = 2;
                if (pad->IsPressed(b0))
                    g_ctlPlayer_002CF220->m_1A0 = 1;
            }
            if (g_ctlLockOnEnabled == 0)
                g_ctlLockToggle2 = 0;
        } else {
            in->flags &= ~0x1000000u;
            player->ai->m_5D4 &= ~0x80000u;
            if (pad->IsReleased(b0))
                g_ctlPlayer_002CF220->m_1A0 = 1;
            if (g_ctlLockDelay < 0)
                g_ctlLockDelay = g_ctlLockDelayInit;
            g_ctlPlayer_002CF220->m_1A8 = 0;
        }
        g_ctlPlayer_002CF220->m_1A0 = 1;

    countdown:
        if (g_ctlLockDelay > 0)
            g_ctlLockDelay--;
        CTL_OPAQUE(player);
        if (g_ctlLockOnEnabled != 0 && g_ctlLockDelay == 0 && player != NULL && player->ai != NULL &&
            (player->ai->m_5D8 & 0xFE4000))
            in->flags |= 0x2000;
    }

    CtlActor* actor = ai->actor;
    if (actor != NULL)
        Combo_Update(&actor->combosDone, &actor->combosDone2, &actor->combosActive, ai->combos, in);
}

// ==== loading ====================================================================================
// Loads the schemes (SX2Game.cpp's 0x00043505 calls it); the current and the
// previous scheme start at record 3.
// PON_TEST: ret=void stub=0x00157291:{1|0|1} stub=0x001572E0:{0x400|0x3F|0x1000}
// PON_TEST: poke=0x002EFB04:0x7C100000 stub=0x7C100000:{0x40100000|0x40200000} poke=0x002EB708:0x40300000
// PON_TEST: stub=0x000F5044:{0|1}
PON_FUNC(0x00082EBC) void ControllerSettings_Load() {
    const char* name = "common\\misc\\ControllerSettingsV2.bin";
    if (File_Exists_00157291(name, true)) {
        u32 size = File_GetSize_001572E0(name, true);
        g_ctlConfigCount = size / sizeof(CtlConfig);
        g_ctlConfigs = (CtlConfig*)g_pfnMemAlign(0x40, size, "ControllerSettings");
        CSingleton<CDiskManFront>::getInstance()->requestRead(0xF, name, 0, 0, g_ctlConfigs, size, 0, NULL, NULL,
                                                              0, NULL, TRUE, TRUE);
        g_ctlCurrent = g_ctlPrevious = &g_ctlConfigs[3];
    }
}
