// MainScript.cpp - Matrix\Scripts\MainScript.cpp (0x0002359A-0x00027564): the
// power-up scripts, the camera tweakers, the level-script dispatchers (the
// level's init 0x00025BDB and actor script getter 0x000245C3), the game's main
// script (0x00026F80, "camTrackList") and small script helpers.
//
// Evidence: __FILE__ "Z:\M3\Code\Matrix\Scripts\MainScript.cpp" (0x0027F200) is
// passed by 0x00026F80; the translation unit's .rdata opens with the per-TU
// FLT_EPSILON / FLT_MAX / pi triple at 0x0027F1A8 ("atmanWeaponInfo",
// "camTrackList", the __FILE__ string, constants up to 0x0027F240) and the next
// triple at 0x0027F248 opens the following file (ScriptSetup.cpp: the level
// table, "PathRoutineList", "LoadPointList", script helpers).
#include "Matrix/Scripts/MainScript.h"

#include <pon/crt.h>

#include "unknown/SXAlloc.h"
#include "AnimEd/Camera.h"

// ---- other modules -------------------------------------------------------------------------------
void AI_CreateAimData_00085E89(LsActor* actor);       // AIHeader.cpp's AI_CreateAimData
PON_REF(0x00085E89, &AI_CreateAimData_00085E89);
extern LsWeaponStats* g_msWeaponStats_002EB714;       // WeaponStats.h's g_weaponStats
PON_REF(0x002EB714, &g_msWeaponStats_002EB714);
// The actor's inventory (Inventory.cpp; thiscall).
void __thiscall Ms_Inventory_RemoveItem_0003B4D0(void* inv, LsActor* owner, LsActor* item, s32 a3, s32 a4, s32 a5);
PON_REF(0x0003B4D0, &Ms_Inventory_RemoveItem_0003B4D0);
LsActor* __thiscall Ms_Inventory_GetLastRemoved_0003B295(void* inv, s32 hand);
PON_REF(0x0003B295, &Ms_Inventory_GetLastRemoved_0003B295);
void __thiscall Ms_Inventory_ClearLastRemoved_0003B2B2(void* inv, s32 hand);
PON_REF(0x0003B2B2, &Ms_Inventory_ClearLastRemoved_0003B2B2);
void Ms_Actor_Fn_000B58D2(LsActor* actor, s32 a2);
PON_REF(0x000B58D2, &Ms_Actor_Fn_000B58D2);
void Ms_Actor_Fn_000ABDDA(LsActor* actor, s32 a2, s32 a3);
PON_REF(0x000ABDDA, &Ms_Actor_Fn_000ABDDA);
void Ms_Fn_0013D21D();
PON_REF(0x0013D21D, &Ms_Fn_0013D21D);
void __thiscall Ms_Player_SetFlags74_0004827D(LsPlayerState* player, s32 bit, s32 value);   // SX3Player.cpp
PON_REF(0x0004827D, &Ms_Player_SetFlags74_0004827D);
void Ms_Actor_SetAction_000AC5C3(LsActor* actor, s32 anim, s32 a3);
PON_REF(0x000AC5C3, &Ms_Actor_SetAction_000AC5C3);
u8 __thiscall Ms_Agent_Fn_0009C298(LsAgent* agent, LsAgent* other);
PON_REF(0x0009C298, &Ms_Agent_Fn_0009C298);
void __thiscall Ms_Actor_Fn_000B0F00(LsActor* actor);
PON_REF(0x000B0F00, &Ms_Actor_Fn_000B0F00);
x87 Vec3_DistanceSq_00017DC0(const Vec3* a, const Vec3* b);   // B13 file; returned in ST0
PON_REF(0x00017DC0, &Vec3_DistanceSq_00017DC0);
extern u32 g_msGameFlags_002EED30;     // other files: g_sgGameFlags_002EED30
PON_REF(0x002EED30, &g_msGameFlags_002EED30);

// Hides a pointer's value from the optimiser, so a NULL test the original makes
// on a computed address stays.
#define MS_OPAQUE(p) __asm__("" : "+r"(p))

// ==== power-ups ====================================================================================
// A power-up's "atmanWeaponInfo" (the weapon info block every pick-up carries).
// PON_TEST: args=ptr ret=void poke=0x002EFB00:0x00046AC8 stub=0x00046AC8:0x40800000 poke=0x002EB714:{0|0x40900000}
PON_FUNC(0x0002359A) void Ms_CreateWeaponInfo(LsActor* actor) {
    actor->weaponFX = (LsWeaponFX*)g_pfnAlloc(0x17C, "atmanWeaponInfo");
    AI_CreateAimData_00085E89(actor);
    memset(actor->weaponFX, 0, 0x17C);
    actor->weaponFX->stats = g_msWeaponStats_002EB714;
    actor->weaponFX->m_00C = -1;
    actor->weaponFX->m_00E = -1;
    actor->weaponFX->m_04A[0] = -1;
    actor->weaponFX->m_04A[1] = -1;
    actor->weaponFX->m_04A[2] = -1;
    actor->weaponFX->m_04A[3] = -1;
    actor->weaponFX->m_04A[10] = -1;
    actor->weaponFX->m_04A[5] = -1;
    actor->weaponFX->m_04A[6] = -1;
    actor->weaponFX->m_04A[7] = -1;
    actor->weaponFX->m_04A[8] = -1;
    actor->weaponFX->m_060 = -1;
    actor->weaponFX->m_018 = -1;
    actor->weaponFX->m_04A[9] = -1;
    actor->weaponFX->m_0A0 = -1.0f;
    actor->weaponFX->m_11C = 0;
    actor->weaponFX->m_11E = 1;
    actor->weaponFX->m_120 = 1;
}

// A used-up pick-up (+0x88 bit 30) leaves its holder's inventory and hands.
// PON_TEST: args=ptr ret=void poke=0x400004F4:{0|0x40100100|0x40100100} poke=0x40000188:{0x40000000|0|0x40000004}
// PON_TEST: poke=0x40100188:{0|0x20000} poke=0x40100540:0x40200000 poke=0x4000053C:0x40300000
// PON_TEST: stub=0x0003B295:{0x40000100|0|0x40000100|0} poke=0x4000026C:0x40400000
PON_FUNC(0x000236B3) void Ms_DropPickup(LsActor* item) {
    LsActor* holder = item->holder;
    if (holder == NULL || !(item->m_flags88 & 0x40000000))
        return;
    u8 player = 0;
    if (holder->m_flags88 & 0x20000)
        player = 1;
    void* inv = (void*)holder->m_440;
    Ms_Inventory_RemoveItem_0003B4D0(inv, holder, item, 1, 0, 0);
    Ms_Actor_Fn_000B58D2(item->holder, 0);
    item->weaponFX->m_098 = 300.0f;
    item->weaponFX->m_ammo = 0;
    item->weaponFX->m_reserve = 0;
    if (item == Ms_Inventory_GetLastRemoved_0003B295(inv, 0))
        Ms_Inventory_ClearLastRemoved_0003B2B2(inv, 0);
    else if (item == Ms_Inventory_GetLastRemoved_0003B295(inv, 1))
        Ms_Inventory_ClearLastRemoved_0003B2B2(inv, 1);
    Ms_Actor_Fn_000ABDDA(item, 0, 0);
    item->brain->m_2D4 &= ~0x80000u;
    item->m_flags88 &= 0xBFFFFFFB;
    if (player)
        Ms_Fn_0013D21D();
}

// The power-up scripts keep the two saved words of the character scripts
// (CharacterScripts.cpp's LsActorLocalVar) and their own state.
struct MsLocalVar {
    LsScriptFn update;           // 0x00
    LsScriptFn callback;         // 0x04

    void Script_00023CCC(LsGame* game, LsActor* actor);
    void Script_00026F80(LsGame* game, LsActor* actor);
};
PON_SIZE(MsLocalVar, 8);

struct MsPowerUp60 : MsLocalVar {           // 0x10 bytes
    s32 start;                   // 0x08: game time of the use
    u8 active;                   // 0x0C

    void Script_0002378D(LsGame* game, LsActor* actor);
};
PON_SIZE(MsPowerUp60, 0x10);

struct MsPowerUpTimed : MsLocalVar {        // 0x14 bytes
    s32 left;                    // 0x08: time left
    u8 active;                   // 0x0C
    s32 last;                    // 0x10: game time of the last update

    void Script_00023990(LsGame* game, LsActor* actor);
    void Script_00023B56(LsGame* game, LsActor* actor);
};
PON_SIZE(MsPowerUpTimed, 0x14);

// The scripts' first test (as in CharacterScripts.cpp, without the brain): a
// negative frame count is reset and nothing else happens.
static inline bool Ms_Enter(LsActor* actor) {
    if (actor->m_094 < 0) {
        actor->m_094 = 0;
        actor->m_098 = 0.0f;
        return false;
    }
    return true;
}

// Takes one charge (+0x9C) when the holder uses it (+0x88 bit 15).
static inline void Ms_UseCharge(LsActor* actor, s32 flag, s32 anim) {
    Ms_Player_SetFlags74_0004827D(g_lsPlayer_002CF220, flag, 1);
    actor->m_flags88 &= ~0x8000u;
    actor->weaponFX->m_ammo--;
    if (actor->weaponFX->m_ammo < 0)
        actor->weaponFX->m_ammo = 0;
    Ms_Actor_SetAction_000AC5C3(g_lsGame_002EEC54->player, anim, 1);
}

// Three charges; a use sets the player object's flag 0x25 for 60 time units and
// makes fighters within 10000 units that the player's agent accepts react (0x000B0F00).
// PON_FIXTURE pu: poke=0x40100194:{-1|0|0|5|5} poke=0x4010053C:0x40300000 poke=0x40300000:0
// PON_FIXTURE pu: poke=0x4030009C:{0|1|3|0x10000|0xFFFF} poke=0x40100188:{0|0x8000|0x8000|0x40008000}
// PON_FIXTURE pu: poke=0x002EEC54:0x40400000 poke=0x404006B0:{100|160|200} poke=0x4F000108:{40|100|141}
// PON_FIXTURE pu: poke=0x4F00010C:{0|0|1|0x100} poke=0x002CF220:0x40500000 poke=0x40400144:0x40600000
// PON_FIXTURE pu: poke=0x4060016C:0x40700000 poke=0x4070005C:0x40800000 poke=0x40100140:0x41000000
// PON_FIXTURE pu: poke=0x002EFB00:0x00046AC8
// PON_FIXTURE pu: stub=0x0003B4D0:0 stub=0x0003B295:0 poke=0x401004F4:{0|0x40C00000}
// PON_TEST: conv=thiscall args=ptr,ptr ret=void seeds=192 use=pu
// PON_TEST: poke=0x4040014C:{0|0x40A00000} poke=0x40A00080:{0|0x40B00000} poke=0x40B00080:0
// PON_TEST: poke=0x40A00598:{0|1} poke=0x40B00598:1 poke=0x40A00278:{0x40D00000|0x40D00000|0} poke=0x40B00278:0x40D00000
// PON_TEST: poke=0x40D00864:{0x40E00000|0|0xFFFFFFF0} poke=0x40A0026C:{0x40F00000|0x40F00000|0} poke=0x40B0026C:0x40F00000
// PON_TEST: poke=0x40F0005C:{0x41100000|0x41100000|0} stub=0x0009C298:{1|0|1}
// PON_TEST: stub=0x00017DC0:f{0|1e8|100000000.5|nan|5}
PON_FUNC(0x0002378D) void MsPowerUp60::Script_0002378D(LsGame*, LsActor* actor) {
    LsScriptFn savedUpdate = update;
    LsScriptFn savedCallback = callback;
    if (!Ms_Enter(actor))
        return;
    if (actor->m_094 == 0) {
        Ms_CreateWeaponInfo(actor);
        actor->weaponFX->m_ammo = 3;
        actor->weaponFX->m_reserve = 0;
    }
    if (!active && actor->weaponFX->m_ammo != 0 && (actor->m_flags88 & 0x8000)) {
        active = 1;
        start = g_lsGame_002EEC54->m_6B0;
        Ms_UseCharge(actor, 0x25, 0x3AB3);
        for (LsActor* a = g_lsGame_002EEC54->actors; a != NULL; a = a->next) {
            if (!a->m_498 || a->ai == NULL || a->ai->fightAI == NULL)
                continue;
            u32 steps = (u32)a->ai->fightAI + 0x10;
            MS_OPAQUE(steps);
            if (steps == 0 || a->brain == NULL || a->brain->agent == NULL)
                continue;
            if (Ms_Agent_Fn_0009C298(g_lsGame_002EEC54->player->brain->agent, a->brain->agent) &&
                Vec3_DistanceSq_00017DC0(&a->pos, &g_lsGame_002EEC54->player->pos) <= (x87)100000000.0f)
                Ms_Actor_Fn_000B0F00(a);
        }
    }
    if (active && g_lsGame_002EEC54->m_6B0 - start >= 60) {
        active = 0;
        Ms_Player_SetFlags74_0004827D(g_lsPlayer_002CF220, 0x25, 0);
    }
    if (!active && actor->weaponFX->m_ammo == 0)
        actor->m_flags88 |= 0x40000000;
    Ms_DropPickup(actor);
    update = savedUpdate;
    callback = savedCallback;
}

// One charge (or three, 0x00023B56): a use sets the player object's flag 0x26
// (0x28) for 300 time units (not counted while 0x002EED30 bit 4 is set) and
// gives the player's fight AI mood layer 0xE5 meanwhile (0x00023990 only).
// PON_FIXTURE put: poke=0x40100194:{-1|0|0|5|5} poke=0x4010053C:0x40300000 poke=0x40300000:0
// PON_FIXTURE put: poke=0x4030009C:{0|1|3|0x10000|0xFFFF} poke=0x40100188:{0|0x8000|0x8000|0x40008000}
// PON_FIXTURE put: poke=0x002EEC54:0x40400000 poke=0x404006B0:{100|160|400|1000} poke=0x4F000108:{0|1|300|-5}
// PON_FIXTURE put: poke=0x4F00010C:{0|0|1|0x100} poke=0x4F000110:{40|100|141} poke=0x002CF220:0x40500000
// PON_FIXTURE put: poke=0x40400144:0x40600000 poke=0x40600278:0x40700000 poke=0x40700864:0x40800000
// PON_FIXTURE put: poke=0x002EFB00:0x00046AC8
// PON_FIXTURE put: stub=0x0003B4D0:0 stub=0x0003B295:0 poke=0x401004F4:{0|0x40C00000} poke=0x002EED30:{0|0x10|0}
// PON_TEST: conv=thiscall args=ptr,ptr ret=void seeds=192 use=put
PON_FUNC(0x00023990) void MsPowerUpTimed::Script_00023990(LsGame*, LsActor* actor) {
    LsScriptFn savedUpdate = update;
    LsScriptFn savedCallback = callback;
    if (!Ms_Enter(actor))
        return;
    if (actor->m_094 == 0) {
        Ms_CreateWeaponInfo(actor);
        actor->weaponFX->m_ammo = 1;
        actor->weaponFX->m_reserve = 0;
    }
    if (!active && actor->weaponFX->m_ammo != 0 && (actor->m_flags88 & 0x8000)) {
        active = 1;
        left = 300;
        last = g_lsGame_002EEC54->m_6B0;
        Ms_UseCharge(actor, 0x26, 0x3AB4);
        g_lsGame_002EEC54->player->ai->fightAI->AddMoodLayer(0xE5, true);
    }
    if (active && !(g_msGameFlags_002EED30 & 0x10)) {
        left += last - g_lsGame_002EEC54->m_6B0;
        last = g_lsGame_002EEC54->m_6B0;
        if (left <= 0) {
            active = 0;
            Ms_Player_SetFlags74_0004827D(g_lsPlayer_002CF220, 0x26, 0);
            g_lsGame_002EEC54->player->ai->fightAI->RemoveMoodLayer(0xE5);
        }
    }
    if (!active && actor->weaponFX->m_ammo == 0)
        actor->m_flags88 |= 0x40000000;
    Ms_DropPickup(actor);
    update = savedUpdate;
    callback = savedCallback;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=void seeds=192 use=put
PON_FUNC(0x00023B56) void MsPowerUpTimed::Script_00023B56(LsGame*, LsActor* actor) {
    LsScriptFn savedUpdate = update;
    LsScriptFn savedCallback = callback;
    if (!Ms_Enter(actor))
        return;
    if (actor->m_094 == 0) {
        Ms_CreateWeaponInfo(actor);
        actor->weaponFX->m_ammo = 3;
        actor->weaponFX->m_reserve = 0;
    }
    if (!active && actor->weaponFX->m_ammo != 0 && (actor->m_flags88 & 0x8000)) {
        active = 1;
        left = 300;
        last = g_lsGame_002EEC54->m_6B0;
        Ms_UseCharge(actor, 0x28, 0x3AB5);
    }
    if (active && !(g_msGameFlags_002EED30 & 0x10)) {
        left += last - g_lsGame_002EEC54->m_6B0;
        last = g_lsGame_002EEC54->m_6B0;
        if (left <= 0) {
            active = 0;
            Ms_Player_SetFlags74_0004827D(g_lsPlayer_002CF220, 0x28, 0);
        }
    }
    if (!active && actor->weaponFX->m_ammo == 0)
        actor->m_flags88 |= 0x40000000;
    Ms_DropPickup(actor);
    update = savedUpdate;
    callback = savedCallback;
}

// A plain weapon pick-up: only its weapon info.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void poke=0x40100194:{-1|0|5} stub=0x0002359A:0
PON_FUNC(0x00023CCC) void MsLocalVar::Script_00023CCC(LsGame*, LsActor* actor) {
    LsScriptFn savedUpdate = update;
    LsScriptFn savedCallback = callback;
    if (!Ms_Enter(actor))
        return;
    if (actor->m_094 == 0)
        Ms_CreateWeaponInfo(actor);
    update = savedUpdate;
    callback = savedCallback;
}

// ---- the creators (character records' script functions, see CharacterScripts.cpp) --------------
template <class T>
static inline void Ms_Create(LsGame* game, LsActor* actor, void (T::*script)(LsGame*, LsActor*)) {
    if (actor->localVar == NULL) {
        actor->localVar = (LsActorLocalVar*)g_pfnAlloc(sizeof(T), "ActorLocalVar");
        memset(actor->localVar, 0, sizeof(T));
    }
    (((T*)actor->localVar)->*script)(game, actor);
}

// PON_FIXTURE create: poke=0x40100264:{0|0|0x4F000100} poke=0x002EFB00:0x00046AC8 stub=0x00046AC8:0x40800100
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00023D24) void Ms_Create_00023D24(LsGame* game, LsActor* actor, LsState*) {
    Ms_Create<MsPowerUp60>(game, actor, &MsPowerUp60::Script_0002378D);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00023D64) void Ms_Create_00023D64(LsGame* game, LsActor* actor, LsState*) {
    Ms_Create<MsPowerUpTimed>(game, actor, &MsPowerUpTimed::Script_00023990);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00023DA4) void Ms_Create_00023DA4(LsGame* game, LsActor* actor, LsState*) {
    Ms_Create<MsPowerUpTimed>(game, actor, &MsPowerUpTimed::Script_00023B56);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00023DE4) void Ms_Create_00023DE4(LsGame* game, LsActor* actor, LsState*) {
    Ms_Create<MsLocalVar>(game, actor, &MsLocalVar::Script_00023CCC);
}

// ==== inline helpers emitted out of line here (other files call these copies) =======================
double Ms_CIacos_001F9E64(double x);   // CRT acos entry 0x001F9E64 (names.tsv "_acos"; not 0x001FA764)
PON_REF(0x001F9E64, &Ms_CIacos_001F9E64);

// acos of a float, left in ST0.
// PON_TEST: args=float ret=double stub=0x001F9E64:f{0|1.5|3.1}
PON_FUNC(0x00023E24) x87 Ms_Acosf_00023E24(f32 x) {
    return Ms_CIacos_001F9E64((f64)x);
}

// fabs of a float, left in ST0 (CRT fabs is transparent).
// PON_TEST: args={0|0x3F800000|0xBF800000|0xC2C80001|0x7FC00000|0x80000000} ret=double
PON_FUNC(0x00023E35) x87 Fabsf_00023E35(f32 x) {
    return fabs((f64)x);
}

// Normalizes in place ((0, 0, 1) for a zero length) and returns the length unrounded.
// PON_TEST: conv=thiscall ret=double stub=0x00019E36:f{0|1|5|0.3|1e-30|nan}
// PON_TEST: poke=0x4F000100:{0x3F800000|0x40400000|0xC2C80000} poke=0x4F000104:{0x3F800000|0x40800000|0x3DCCCCCD}
// PON_TEST: poke=0x4F000108:{0x3F800000|0xC0A00000|0x3DCCCCCD}
PON_FUNC(0x00023E46) x87 Vec3::Normalize_00023E46() {
    x87 len = Vec3_Length_00019E36(this);
    f32 l = (f32)len;
    f32 inv;
    if (len == 0) {
        y = 0.0f;
        x = 0.0f;
        inv = 1.0f;
    } else {
        inv = 1.0f / l;
        x *= inv;
        f32 ny = y * inv;
        inv = inv * z;
        y = ny;
    }
    z = inv;
    return len;
}

// p . n + d of a plane (n, d), on the x87 stack and unrounded:
// ((p.z n.z + p.y n.y) + p.x n.x) + d.
// PON_TEST: args=ptr,ptr ret=double poke=0x40000100:{0x3F800000|0x40400000|0xC2C80000} poke=0x40000104:{0x3DCCCCCD|0}
// PON_TEST: poke=0x40000108:{0x447A0123|0x3F800000} poke=0x40100100:{0x3F800000|0x3F000000} poke=0x40100104:{0x3DCCCCCD|0xBF800000}
// PON_TEST: poke=0x40100108:{0x3F350481|0x7FC00000} poke=0x4010010C:{0x42C80000|0xC1200001}
PON_FUNC(0x00023EAD) x87 Plane_Distance_00023EAD(const Vec3* p, const f32* plane) {
    x87 r = (x87)p->z * plane[2];
    r = r + (x87)p->y * plane[1];
    r = r + (x87)p->x * plane[0];
    return r + plane[3];
}

// The empty function (`ret`): every compiled-out debug hook of the game calls
// this copy (other files: DebugDrawSweep, NP3_NameAllocation_00023ECD, ...).
// PON_TEST: ret=void
PON_FUNC(0x00023ECD) void DebugHook_00023ECD() {
}

// Bit `bit` of the 32-bit words at obj +0xE4 (an inline helper; Skeleton.cpp calls it).
// PON_TEST: args=ptr,{0|1|31|32|33|100|-1|-33} ret=bool poke=0x400001E4:{0|1|0x80000000|0xFFFFFFFF}
// PON_TEST: poke=0x400001E8:{0|3|0x80000002} poke=0x400001F4:{0|0x10} poke=0x400001E0:{0|0x80000000|2}
// PON_TEST: poke=0x400001DC:{0|0x80000000|2}
PON_FUNC(0x00023ECE) bool Ms_TestBit_00023ECE(const u8* obj, s32 bit) {
    const u32* words = (const u32*)(obj + 0xE4);
    return (words[bit >> 5] & (1u << (bit & 31))) != 0;
}

// acos(clamp(x, -1, 1)), left in ST0.
// PON_TEST: args={0|0x3F800000|0xBF800000|0x3F800001|0xBF800001|0x7FC00000|0x3F000000} ret=double
// PON_TEST: stub=0x001F9E64:f{0|1.5|3.1}
PON_FUNC(0x00023F1D) x87 Acos_00023F1D(f32 x) {
    if (-1.0f > x)
        x = -1.0f;
    else if (x > 1.0f)
        x = 1.0f;
    return Ms_CIacos_001F9E64((f64)x);
}

// ==== CLiftNearEdgeTweaker (AnimEd\Camera.h; RTTI vftable 0x0027F1D0) ==============================
// A camera tweaker that lifts the follow camera while the player is near a lift
// edge trigger (kinds 0x20-0x22): its +0x18 is the trigger, +0x1C the trigger's
// zone, +0x20 the lift of the last Apply.
static inline LsTrigger*& Ms_TweakerTrigger(CLiftNearEdgeTweaker* t) {
    return *(LsTrigger**)&t->m_18[0];
}
static inline LsZone*& Ms_TweakerZone(CLiftNearEdgeTweaker* t) {
    return *(LsZone**)&t->m_18[4];
}
static inline f32& Ms_TweakerLift(CLiftNearEdgeTweaker* t) {
    return *(f32*)&t->m_18[8];
}
// The viewport's eye position (+0x27C, inside its camera object).
static inline const Vec3* Ms_ViewEye(LsViewport* vp) {
    return (const Vec3*)&vp->camera[0x27C - 0x234];
}

// PON_TEST: conv=thiscall args=ptr,int,float ret=ptr
PON_FUNC(0x00023EEE) CLiftNearEdgeTweaker::CLiftNearEdgeTweaker(CBaseCamera* camera, s32 id, f32 priority)
    : CCameraTweaker(camera, id, priority) {}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0x0027F1D0
PON_FUNC(0x00023F12) CLiftNearEdgeTweaker::~CLiftNearEdgeTweaker() {
    ;   // keeps the vptr store MSVC makes
}

void __thiscall LiftNearEdge_Apply_00023F76(CLiftNearEdgeTweaker* self, Vec3* target, Vec3* eye, f32* fov, f32* roll,
                                            f32* spring);

// Slot 3: forwards the first five arguments.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,ptr,ptr ret=void
PON_FUNC(0x000244DC) void CLiftNearEdgeTweaker::Apply(Vec3* target, Vec3* eye, f32* fov, f32* roll, f32* spring,
                                                      f32*) {
    LiftNearEdge_Apply_00023F76(this, target, eye, fov, roll, spring);
}

extern s32 g_msLiftNearEdge_002D07A4;   // the tweaker works while set
PON_REF(0x002D07A4, &g_msLiftNearEdge_002D07A4);

// Lifts the eye around the target by up to the trigger's +0x20 degrees (10 when
// 0): the share of the way between the trigger's two planes (+0x24: 0 by
// distance, 100 always, else a percentage taken off), times how squarely the
// view looks at the edge (+0x48; kind 0x21 up to 90 degrees); then the camera
// probes the new eye (CBaseCamera::ProbeView).
// PON_FIXTURE lift: poke=0x002D07A4:{0|1|1|1} poke=0x4F000118:0x40800000 poke=0x4F00010C:0x40900000
// PON_FIXTURE lift: poke=0x4080005C:0x40A00000 poke=0x40800024:{0|100|25|0|0} poke=0x40800064:{0x20|0x21|0x22|0x21}
// PON_FIXTURE lift: poke=0x40800048:{0x3F800000|0|0x3F3504F3} poke=0x4080004C:0 poke=0x40800050:{0|0x3F800000|0x3F3504F3}
// PON_FIXTURE lift: poke=0x40800020:{0|15|0xFFFFFFF6} poke=0x002EEC54:0x40B00000 poke=0x40B00144:0x40C00000
// PON_FIXTURE lift: poke=0x40C001CC:0x44160000 poke=0x40C001D0:0x42C80000 poke=0x40C001D4:{0xC3480000|0x447A0000}
// PON_FIXTURE lift: poke=0x002EEC5C:0x40D00000 poke=0x40D0027C:0x43960000 poke=0x40D00280:0x43480000 poke=0x40D00284:0xC4160000
// PON_FIXTURE lift: stub=0x00023EAD:f{0|10|-35.5|120.25|nan} stub=0x00023E46:f{1|0} stub=0x00019E36:f{0|250.5|1000}
// PON_FIXTURE lift: stub=0x00023F1D:f{0|0.5|1.5707963267948966|3.0|nan} execute=0x00023E35
// PON_FIXTURE lift: poke=0x40000100:{0x42C80000|0x3F800000} poke=0x40000104:0x43480000 poke=0x40000108:0xC2200000
// PON_FIXTURE lift: poke=0x40100100:{0x43C80000|0} poke=0x40100104:0x43FA0000 poke=0x40100108:0x44160000
// PON_FIXTURE lift: deref=0x00023E46:ecx:12 deref=0x00111F9D:1:12 deref=0x0004DEA9:2:12 deref=0x0004DEA9:1:12
// PON_FIXTURE lift: deref=0x00019E36:ecx:12
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,ptr ret=void seeds=256 use=lift
PON_FUNC(0x00023F76) void __thiscall LiftNearEdge_Apply_00023F76(CLiftNearEdgeTweaker* self, Vec3* target, Vec3* eye,
                                                                 f32*, f32*, f32*) {
    if (g_msLiftNearEdge_002D07A4 == 0)
        return;
    f32 k = 1.0f;
    Vec3 t = *target;
    Vec3 e = *eye;
    LsTrigger* trig = Ms_TweakerTrigger(self);
    LsTriggerShape* shape = trig->shape;
    const Vec3* ppos = &g_lsGame_002EEC54->player->pos;
    f32 d0 = (f32)fabs((f64)Plane_Distance_00023EAD(ppos, shape->plane0));
    f32 d1 = (f32)fabs((f64)Plane_Distance_00023EAD(ppos, shape->plane1));
    s32 mode = trig->m_24;
    f32 sum;
    f32 ratio;
    if (mode == 100) {
        sum = d1 + d0;
        ratio = 1.0f;
    } else {
        f32 total;
        if (mode == 0) {
            sum = 0.0f;
            total = d1 + d0;
        } else {
            total = d1 + d0;
            sum = (f32)mode * total * 0.01f;
            total = total - sum;
        }
        if (total == 0.0f)
            ratio = 1.0f;
        else
            ratio = d1 / total;
    }
    const Vec3* view = Ms_ViewEye(g_lsViewport_002EEC5C);
    Vec3 dir;
    dir.x = ppos->x - view->x;
    dir.y = ppos->y + 50.0f - view->y;
    dir.z = ppos->z - view->z;
    dir.Normalize_00023E46();
    if (trig->kind != 0x20) {
        Vec3 a = trig->dir;
        Vec3 b;
        b.x = dir.x;
        b.z = dir.z;
        b.y = 0.0f;
        b.Normalize_00023E46();
        f32 dot = b.z * a.z + b.x * a.x + a.y * b.y;
        f32 angle = (f32)fabs((f64)(Acos_00023F1D(dot) * (x87)57.2957763671875f));
        if (trig->kind == 0x21 && angle > 90.0f)
            angle = 90.0f;
        k = (90.0f - angle) * 0.011111111380159855f;
    }
    if (sum >= d0 || ratio > 1.0f)
        ratio = 1.0f;
    s32 n = trig->m_20;
    f32 lift = n == 0 ? 10.0f : (f32)n;
    lift = lift * ratio * k;
    Ms_TweakerLift(self) = lift;
    e.x = e.x - t.x;
    e.y = e.y - t.y;
    e.z = e.z - t.z;
    Mat4 rot;
    rot.SetEulerDegrees(lift, 0.0f, 0.0f);
    Vec3 zero;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    Vec3 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    Mat4 look;
    look.LookAt(&e, &zero, &up);
    rot.Concatenate(&look);
    f32 len = (f32)Vec3_Length_00019E36(&e);
    e.x = rot.m[8] * len + t.x;
    e.y = rot.m[9] * len + t.y;
    e.z = rot.m[10] * len + t.z;
    self->m_camera->ProbeView(&t, &e, eye, 1.0f, 40.0f, 30.0f, 0.0f, 300.0f, 0.1f, 0, NULL);
}

// Gives the follow camera a lift-near-edge tweaker while the player is in a
// fired lift edge trigger of its zone, and the camera offset of a camera
// offset trigger (kind 0x2B; zero when not fired); an existing tweaker is
// deleted once the player leaves its zone or trigger. `data` must be NULL.
static inline s32 Ms_FloatBits(f32 f) {
    union {
        f32 f;
        s32 i;
    } u;
    u.f = f;
    return u.i;
}
// PON_FIXTURE tweak: poke=0x002EEC54:{0x40800000|0x40800000|0x40800000|0} poke=0x40800144:{0x40900000|0x40900000|0}
// PON_FIXTURE tweak: poke=0x409001A0:{0x40A00000|0x40A00000|0} poke=0x002EEC5C:0x40B00000 poke=0x40B002AC:0x40C00000
// PON_FIXTURE tweak: stub=0x00054C97:{0x41000000|0x41000000|0} stub=0x0004CF75:{0|0|0x41100000}
// PON_FIXTURE tweak: poke=0x41100000:0x0027F1D0 poke=0x4110001C:{0x40A00000|0x40A00000|0} poke=0x41100018:0x40E00088
// PON_FIXTURE tweak: poke=0x40A000E8:{0|1|4|7} poke=0x40A00034:{0|1|2|3} poke=0x40A0006C:0x40E00000
// PON_FIXTURE tweak: poke=0x40E00064:{0x2B|0x20|0x10} poke=0x40E00030:{0|0x40} poke=0x40E00020:{5|-7} poke=0x40E00024:20
// PON_FIXTURE tweak: poke=0x40E00028:{0|300} poke=0x40E000EC:{0x2B|0x21|0x22|0x10} poke=0x40E000B8:{0|0x40|0x40}
// PON_FIXTURE tweak: poke=0x40E000A8:3 poke=0x40E00174:{0x22|0x2B} poke=0x40E00140:{0x40|0} stub=0x0004CDCE:0x41200000
// PON_TEST: args=ptr,ptr,ptr,{0|0|0|1} ret=int seeds=256 use=tweak
PON_FUNC(0x00024347) int Script_CameraTweak_00024347(LsGame*, LsActor*, LsState*, void* data) {
    if (data != NULL)
        return 0;
    LsGame* g = g_lsGame_002EEC54;
    if (g == NULL || g->player == NULL || g->player->zone == NULL)
        return 0;
    CCamBlender* blender = (CCamBlender*)g_lsViewport_002EEC5C->blender;
    CFollowCamera2* camera = (CFollowCamera2*)blender->FindCamera(0, false, 1.0f);
    CCameraTweaker* tweaker = ((CCamBlender*)g_lsViewport_002EEC5C->blender)->FindTweaker(0, 0);
    if (camera == NULL)
        return 0;
    if (tweaker != NULL) {
        CLiftNearEdgeTweaker* lift = (CLiftNearEdgeTweaker*)tweaker;
        if (g_lsGame_002EEC54->player->zone != Ms_TweakerZone(lift) || !(Ms_TweakerTrigger(lift)->m_flags30 & 0x40))
            delete tweaker;
        return 0;
    }
    LsZone* zone = g_lsGame_002EEC54->player->zone;
    if (!(zone->m_E8 & 7) || zone->numTriggers <= 0)
        return 0;
    for (s32 i = 0; i < zone->numTriggers; i++, zone = g_lsGame_002EEC54->player->zone) {
        LsTrigger* t = &zone->triggers[i];
        u16 kind = t->kind;
        if ((kind == 0x20 || kind == 0x21 || kind == 0x22) && (t->m_flags30 & 0x40)) {
            CLiftNearEdgeTweaker* lift = (CLiftNearEdgeTweaker*)camera->CreateTweaker(0, Ms_FloatBits(1000.0f));
            LsZone* playerZone = g_lsGame_002EEC54->player->zone;
            Ms_TweakerZone(lift) = playerZone;
            Ms_TweakerTrigger(lift) = &playerZone->triggers[i];
            return 0;
        }
        if (kind == 0x2B) {
            if (t->m_flags30 & 0x40) {
                camera->m_AC.x = (f32)t->m_20;
                camera->m_AC.y = (f32)t->m_24;
                camera->m_AC.z = (f32)t->m_28;
            } else {
                camera->m_AC.x = 0.0f;
                camera->m_AC.y = 0.0f;
                camera->m_AC.z = 0.0f;
            }
        }
    }
    return 0;
}

// ==== the player object's flag sets (inline members of CSX3Player emitted here) =====================
// Merge (OR) or assign one of the player object's three 128-bit flag sets.
// PON_TEST: conv=thiscall args=int,int,int,int,int ret=void
PON_FUNC(0x000244F7) void __thiscall Player_MergeFlags98_000244F7(CSX3Player* player, Flags_0003A3E1 flags) {
    player->m_flags98.Merge(flags);
}
// PON_TEST: conv=thiscall args=int,int,int,int,int ret=void
PON_FUNC(0x00024519) void __thiscall Player_MergeFlagsAC_00024519(CSX3Player* player, Flags_0003A3E1 flags) {
    player->m_flagsAC.Merge(flags);
}
// PON_TEST: conv=thiscall args=int,int,int,int,int ret=void
PON_FUNC(0x0002453B) void __thiscall Player_MergeFlagsC0_0002453B(CSX3Player* player, Flags_0003A3E1 flags) {
    player->m_flagsC0.Merge(flags);
}
// PON_TEST: conv=thiscall args=int,int,int,int,int ret=void
PON_FUNC(0x0002455D) void __thiscall Player_AssignFlags98_0002455D(CSX3Player* player, Flags_0003A3E1 flags) {
    player->m_flags98.Assign(flags);
}
// PON_TEST: conv=thiscall args=int,int,int,int,int ret=void
PON_FUNC(0x0002457F) void __thiscall Player_AssignFlagsAC_0002457F(CSX3Player* player, Flags_0003A3E1 flags) {
    player->m_flagsAC.Assign(flags);
}
// PON_TEST: conv=thiscall args=int,int,int,int,int ret=void
PON_FUNC(0x000245A1) void __thiscall Player_AssignFlagsC0_000245A1(CSX3Player* player, Flags_0003A3E1 flags) {
    player->m_flagsC0.Assign(flags);
}

// ==== the level scripts: actor script getters ========================================================
// The level script files' getters (and AITutorialScript.cpp's update), by address.
int AITutorial_Update(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00011729, &AITutorial_Update);
int B11_ChambersB_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x000178EA, &B11_ChambersB_GetActorScript);
int B11_ChambersA_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x00017AB4, &B11_ChambersA_GetActorScript);
int B12_OldChurch_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x00017D9E, &B12_OldChurch_GetActorScript);
int B13_Canyon_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x00018697, &B13_Canyon_GetActorScript);
int B13_Sky_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x000186DA, &B13_Sky_GetActorScript);
int B13_MegaSmith_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x0001871D, &B13_MegaSmith_GetActorScript);
int B2_RatMaze_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x00018ED2, &B2_RatMaze_GetActorScript);
int LevelScript_GetActorScriptNone_00018F63(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x00018F63, &LevelScript_GetActorScriptNone_00018F63);
int B3_AxeArmy_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x00019280, &B3_AxeArmy_GetActorScript);
int LevelScript_GetActorScriptEmpty_0001932C(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x0001932C, &LevelScript_GetActorScriptEmpty_0001932C);
int B3_KungFu_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x0001935A, &B3_KungFu_GetActorScript);
int B5_AscentRooftop_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x000197D4, &B5_AscentRooftop_GetActorScript);
int B6_UndergroundConstruction_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x00019CC8, &B6_UndergroundConstruction_GetActorScript);
int B6_UrbanSprawl_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x00019D28, &B6_UrbanSprawl_GetActorScript);
int B6_SubwayShowdown_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x00019D8C, &B6_SubwayShowdown_GetActorScript);
int B7_HallwayLoft_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x0001A3EB, &B7_HallwayLoft_GetActorScript);
int B7_Cortechs_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x0001A4B1, &B7_Cortechs_GetActorScript);
int B7_ChurchTower_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x0001A4F4, &B7_ChurchTower_GetActorScript);
int B8_Warehouse_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x0001A9B3, &B8_Warehouse_GetActorScript);
int Test_ChurchTower_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x0001AB5A, &Test_ChurchTower_GetActorScript);
int Test_CameraTest_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x0001AD6E, &Test_CameraTest_GetActorScript);
int AITests_Ladder_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x0001CF1B, &AITests_Ladder_GetActorScript);
int AITests_H2H_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x0001CF52, &AITests_H2H_GetActorScript);
int AITests_MeshDestruction_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x0001CF8A, &AITests_MeshDestruction_GetActorScript);
int AITests_CeilingRun_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x0001CFBA, &AITests_CeilingRun_GetActorScript);
int AITests_Gameplay_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x0001D093, &AITests_Gameplay_GetActorScript);
int AITests_Scenario2_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x0001D0B5, &AITests_Scenario2_GetActorScript);
int AITests_Franco_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x0001D0D7, &AITests_Franco_GetActorScript);
int Lfd_GetActorScript(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x0001F06B, &Lfd_GetActorScript);

// The level's actor script getter: the getter of the level (GamePointers +0x120,
// the level list, and +0x124, the index in it) gives the actor's callback,
// with the brain's +0xB8 as its id; Level 2.0 (the AI tutorial) uses its
// update directly. Returns the callback (NULL: none).
// PON_TEST: args=ptr,ptr,ptr ret=ptr seeds=8000 poke=0x40200110:0x40800000 poke=0x408000B8:{0|4|0x80|0x4000000}
// PON_TEST: out=0x0001932C:3 out=0x00018F63:3 out=0x0001F06B:3 out=0x00017D9E:3
// PON_TEST: poke=0x40000220:{0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|18|19}
// PON_TEST: poke=0x40000224:{0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|18|19|20|21|22|23|24|25|26|27|28|29|30|31|32|33|34|35|36|37|38|39|40|41|42|43|44|45|46|47|48|49|0|1|2|3|4|5|6|7|8|9|10|11|0|1|2|3|4|5|6|7|8|9|10|11|0|1|2|3|4|5|6|7|8|9|10|11}
PON_FUNC(0x000245C3) LsScriptFn Script_GetActorScript(LsGame* game, LsActor* actor, LsState* state) {
    LsScriptFn callback = NULL;
    s32 level = game->level;
    s32 index = game->loadpoint;
    if (level == 0 && index == 12)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 11)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 13)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 14)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 15)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 16)
        Test_ChurchTower_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 2 && index == 0)
        callback = AITutorial_Update;
    if (level == 2 && index == 1)
        Lfd_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 2 && index == 2)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 2 && index == 3)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 2 && index == 4)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 2 && index == 5)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 2 && index == 6)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 2 && index == 7)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 17)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 18)
        Test_CameraTest_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 19)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 8)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 3 && index == 0)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 4 && index == 0)
        B2_RatMaze_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 7 && index == 0)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 7 && index == 2)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 8 && index == 0)
        B6_SubwayShowdown_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 8 && index == 1)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 10 && index == 0)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 10 && index == 1)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 10 && index == 2)
        B7_HallwayLoft_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 10 && index == 3)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 11 && index == 0)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 11 && index == 1)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 12 && index == 0)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 12 && index == 1)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 13 && index == 0)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 14 && index == 0)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 16 && index == 0)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 17 && index == 0)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 20)
        AITests_Gameplay_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 1 && index == 0)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 1 && index == 1)
        AITests_Ladder_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 1 && index == 2)
        AITests_H2H_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 1 && index == 3)
        AITests_MeshDestruction_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 1 && index == 4)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 1 && index == 5)
        AITests_CeilingRun_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 1 && index == 6)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 5 && index == 2)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 5 && index == 4)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 11 && index == 2)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 4 && index == 1)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 4 && index == 2)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 5 && index == 1)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 5 && index == 3)
        B3_AxeArmy_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 5 && index == 5)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 5 && index == 6)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 6 && index == 0)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 6 && index == 1)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 6 && index == 2)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 7 && index == 1)
        B5_AscentRooftop_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 8 && index == 2)
        B6_UndergroundConstruction_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 8 && index == 3)
        B6_UrbanSprawl_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 9 && index == 0)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 10 && index == 4)
        B7_Cortechs_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 10 && index == 5)
        B7_ChurchTower_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 10 && index == 6)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 10 && index == 7)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 11 && index == 3)
        B8_Warehouse_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 11 && index == 4)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 11 && index == 5)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 11 && index == 6)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 12 && index == 2)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 12 && index == 3)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 14 && index == 1)
        B11_ChambersA_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 15 && index == 0)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 15 && index == 1)
        B12_OldChurch_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 15 && index == 2)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 17 && index == 1)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 17 && index == 2)
        B13_Canyon_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 17 && index == 3)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 17 && index == 4)
        B13_Sky_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 5 && index == 0)
        B3_KungFu_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 1 && index == 7)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 21)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 1 && index == 8)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 1 && index == 9)
        AITests_Scenario2_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 22)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 23)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 24)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 25)
        AITests_Franco_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 26)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 27)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 28)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 29)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 30)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 31)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 32)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 33)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 34)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 35)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 36)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 37)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 8 && index == 4)
        B6_UrbanSprawl_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 38)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 14 && index == 2)
        B11_ChambersB_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 39)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 40)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 41)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 10 && index == 8)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 42)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 14 && index == 3)
        LevelScript_GetActorScriptNone_00018F63(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 18 && index == 0)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 8 && index == 5)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 44)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 0)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 10 && index == 9)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 11 && index == 7)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 17 && index == 5)
        B13_MegaSmith_GetActorScript(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 19 && index == 1)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 45)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 46)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 19 && index == 2)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 47)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 48)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 49)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 0 && index == 1)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 1 && index == 10)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 1 && index == 11)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 19 && index == 3)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 19 && index == 4)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 19 && index == 5)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    if (level == 19 && index == 6)
        LevelScript_GetActorScriptEmpty_0001932C(game, actor, state, &callback, state->brain->m_0B8);
    return callback;
}

// ==== the level scripts: inits ======================================================================
int B1_LobbyDream_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00016FED, &B1_LobbyDream_Init);
int LevelScript_InitEmpty(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001700E, &LevelScript_InitEmpty);
int B10_BigBrawl_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00017055, &B10_BigBrawl_Init);
int B11_GreatHall_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001753E, &B11_GreatHall_Init);
int B11_ChambersB_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001790C, &B11_ChambersB_Init);
int B11_ChambersC_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x000179CA, &B11_ChambersC_Init);
int B11_ChambersA_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00017AD6, &B11_ChambersA_Init);
int B12_TVSuperstore_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00017CC2, &B12_TVSuperstore_Init);
int B12_OldChurch_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00017CE3, &B12_OldChurch_Init);
int B12_SenateFloor_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00017D7D, &B12_SenateFloor_Init);
int B13_Street_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001867A, &B13_Street_Init);
int B13_Canyon_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x000186B9, &B13_Canyon_Init);
int B13_Sky_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x000186FC, &B13_Sky_Init);
int B13_MegaSmith_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001873F, &B13_MegaSmith_Init);
int B2_RatMaze_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00018EF4, &B2_RatMaze_Init);
int B2_Scaffolding_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00018F24, &B2_Scaffolding_Init);
int B2_ChasedStreets_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00018F85, &B2_ChasedStreets_Init);
int B3_JapaneseWinter_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x000191F7, &B3_JapaneseWinter_Init);
int B3_Gunrunners_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00019218, &B3_Gunrunners_Init);
int B3_BambooForest_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00019239, &B3_BambooForest_Init);
int B3_AxeArmy_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x000192A2, &B3_AxeArmy_Init);
int B3_Dojo_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001930B, &B3_Dojo_Init);
int B3_Skyline_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00019339, &B3_Skyline_Init);
int B3_KungFu_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001937C, &B3_KungFu_Init);
int B4_Hotel_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x000194B1, &B4_Hotel_Init);
int B4_Basement_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00019525, &B4_Basement_Init);
int B4_Sewer_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00019546, &B4_Sewer_Init);
int B5_Lobby_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00019792, &B5_Lobby_Init);
int B5_Helicopter_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x000197B3, &B5_Helicopter_Init);
int B5_AscentRooftop_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x000197F6, &B5_AscentRooftop_Init);
int B6_SubwayShowdown_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00019C57, &B6_SubwayShowdown_Init);
int B6_TrainStation_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00019CA7, &B6_TrainStation_Init);
int B6_UndergroundConstruction_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00019CEA, &B6_UndergroundConstruction_Init);
int B6_UrbanSprawl_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00019D07, &B6_UrbanSprawl_Init);
int B6_UrbanSprawl2_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00019D4A, &B6_UrbanSprawl2_Init);
int B6_5_HotelHallway_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00019DE0, &B6_5_HotelHallway_Init);
int B7_HallwayLoft_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001A3CA, &B7_HallwayLoft_Init);
int B7_Chinatown_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001A40D, &B7_Chinatown_Init);
int B7_LibraryMuseum_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001A42E, &B7_LibraryMuseum_Init);
int B7_Cortechs_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001A4D3, &B7_Cortechs_Init);
int B7_ChurchTower_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001A516, &B7_ChurchTower_Init);
int B7_ClubHel_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001A537, &B7_ClubHel_Init);
int B8_CaptainsMeeting_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001A932, &B8_CaptainsMeeting_Init);
int B8_AITutorial_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001A962, &B8_AITutorial_Init);
int B8_SewerJunction_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001A983, &B8_SewerJunction_Init);
int B8_Warehouse_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001A9D5, &B8_Warehouse_Init);
int B8_RestaurantBar_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001A9F6, &B8_RestaurantBar_Init);
int B8_SewerSluice_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001AA17, &B8_SewerSluice_Init);
int B9_Teahouse_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001AA86, &B9_Teahouse_Init);
int B9_Teahouse2_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001AAC5, &B9_Teahouse2_Init);
int B9_ChineseMarket_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001AAE6, &B9_ChineseMarket_Init);
int Test_ChurchTower_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001AB7C, &Test_ChurchTower_Init);
int Test_CameraTest_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001AD90, &Test_CameraTest_Init);
int Test_DarranTest_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001ADB9, &Test_DarranTest_Init);
int AITests_Gameplay_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001CE5B, &AITests_Gameplay_Init);
int AITests_Ladder_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001CF3D, &AITests_Ladder_Init);
int AITests_H2H_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001CF74, &AITests_H2H_Init);
int AITests_InitClockUpdate(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001CFAC, &AITests_InitClockUpdate);
int AITests_Scenario2_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001CFE3, &AITests_Scenario2_Init);
int AITests_Franco_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001D051, &AITests_Franco_Init);
int AITests_DesignerRim_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001D072, &AITests_DesignerRim_Init);
int Lfd_Init(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x0001F08D, &Lfd_Init);
int Cs_Init_000226C0(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x000226C0, &Cs_Init_000226C0);

// The level's init (GamePointers +0x120 / +0x124 as above): preloads, callbacks
// and the state's update. The level and index are read again for every test.
// PON_TEST: args=ptr,ptr,ptr ret=void seeds=8000
// PON_TEST: poke=0x40000220:{0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|18|19}
// PON_TEST: poke=0x40000224:{0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|18|19|20|21|22|23|24|25|26|27|28|29|30|31|32|33|34|35|36|37|38|39|40|41|42|43|44|45|46|47|48|49|0|1|2|3|4|5|6|7|8|9|10|11|0|1|2|3|4|5|6|7|8|9|10|11|0|1|2|3|4|5|6|7|8|9|10|11}
PON_FUNC(0x00025BDB) void Script_InitLevel(LsGame* game, LsActor* actor, LsState* state) {
    if (game->level == 0 && game->loadpoint == 12)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 11)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 13)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 14)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 15)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 16)
        Test_ChurchTower_Init(game, actor, state);
    if (game->level == 2 && game->loadpoint == 1)
        Lfd_Init(game, actor, state);
    if (game->level == 2 && game->loadpoint == 5)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 2 && game->loadpoint == 3)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 2 && game->loadpoint == 3)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 2 && game->loadpoint == 4)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 2 && game->loadpoint == 5)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 2 && game->loadpoint == 6)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 2 && game->loadpoint == 7)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 17)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 18)
        Test_CameraTest_Init(game, actor, state);
    if (game->level == 0 && game->loadpoint == 19)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 3 && game->loadpoint == 0)
        B1_LobbyDream_Init(game, actor, state);
    if (game->level == 4 && game->loadpoint == 0)
        B2_RatMaze_Init(game, actor, state);
    if (game->level == 7 && game->loadpoint == 0)
        B5_Lobby_Init(game, actor, state);
    if (game->level == 7 && game->loadpoint == 2)
        B5_Helicopter_Init(game, actor, state);
    if (game->level == 8 && game->loadpoint == 0)
        B6_SubwayShowdown_Init(game, actor, state);
    if (game->level == 8 && game->loadpoint == 1)
        B6_TrainStation_Init(game, actor, state);
    if (game->level == 10 && game->loadpoint == 0)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 10 && game->loadpoint == 1)
        B7_HallwayLoft_Init(game, actor, state);
    if (game->level == 10 && game->loadpoint == 2)
        B7_Chinatown_Init(game, actor, state);
    if (game->level == 10 && game->loadpoint == 3)
        B7_LibraryMuseum_Init(game, actor, state);
    if (game->level == 11 && game->loadpoint == 0)
        B8_CaptainsMeeting_Init(game, actor, state);
    if (game->level == 11 && game->loadpoint == 1)
        B8_AITutorial_Init(game, actor, state);
    if (game->level == 12 && game->loadpoint == 0)
        B9_Teahouse_Init(game, actor, state);
    if (game->level == 12 && game->loadpoint == 1)
        B9_Teahouse2_Init(game, actor, state);
    if (game->level == 13 && game->loadpoint == 0)
        B10_BigBrawl_Init(game, actor, state);
    if (game->level == 14 && game->loadpoint == 0)
        B11_GreatHall_Init(game, actor, state);
    if (game->level == 16 && game->loadpoint == 0)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 17 && game->loadpoint == 0)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 20)
        AITests_Gameplay_Init(game, actor, state);
    if (game->level == 1 && game->loadpoint == 0)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 1 && game->loadpoint == 1)
        AITests_Ladder_Init(game, actor, state);
    if (game->level == 1 && game->loadpoint == 2)
        AITests_H2H_Init(game, actor, state);
    if (game->level == 1 && game->loadpoint == 3)
        AITests_InitClockUpdate(game, actor, state);
    if (game->level == 1 && game->loadpoint == 4)
        AITests_InitClockUpdate(game, actor, state);
    if (game->level == 1 && game->loadpoint == 5)
        AITests_InitClockUpdate(game, actor, state);
    if (game->level == 1 && game->loadpoint == 6)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 5 && game->loadpoint == 2)
        B3_JapaneseWinter_Init(game, actor, state);
    if (game->level == 5 && game->loadpoint == 4)
        B3_Gunrunners_Init(game, actor, state);
    if (game->level == 11 && game->loadpoint == 2)
        B8_SewerJunction_Init(game, actor, state);
    if (game->level == 4 && game->loadpoint == 1)
        B2_Scaffolding_Init(game, actor, state);
    if (game->level == 4 && game->loadpoint == 2)
        B2_ChasedStreets_Init(game, actor, state);
    if (game->level == 5 && game->loadpoint == 1)
        B3_BambooForest_Init(game, actor, state);
    if (game->level == 5 && game->loadpoint == 3)
        B3_AxeArmy_Init(game, actor, state);
    if (game->level == 5 && game->loadpoint == 5)
        B3_Dojo_Init(game, actor, state);
    if (game->level == 5 && game->loadpoint == 6)
        B3_Skyline_Init(game, actor, state);
    if (game->level == 6 && game->loadpoint == 0)
        B4_Hotel_Init(game, actor, state);
    if (game->level == 6 && game->loadpoint == 1)
        B4_Basement_Init(game, actor, state);
    if (game->level == 6 && game->loadpoint == 2)
        B4_Sewer_Init(game, actor, state);
    if (game->level == 7 && game->loadpoint == 1)
        B5_AscentRooftop_Init(game, actor, state);
    if (game->level == 8 && game->loadpoint == 2)
        B6_UndergroundConstruction_Init(game, actor, state);
    if (game->level == 8 && game->loadpoint == 3)
        B6_UrbanSprawl_Init(game, actor, state);
    if (game->level == 9 && game->loadpoint == 0)
        B6_5_HotelHallway_Init(game, actor, state);
    if (game->level == 10 && game->loadpoint == 4)
        B7_Cortechs_Init(game, actor, state);
    if (game->level == 10 && game->loadpoint == 5)
        B7_ChurchTower_Init(game, actor, state);
    if (game->level == 10 && game->loadpoint == 6)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 10 && game->loadpoint == 7)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 11 && game->loadpoint == 3)
        B8_Warehouse_Init(game, actor, state);
    if (game->level == 11 && game->loadpoint == 4)
        B8_RestaurantBar_Init(game, actor, state);
    if (game->level == 11 && game->loadpoint == 5)
        B8_SewerSluice_Init(game, actor, state);
    if (game->level == 11 && game->loadpoint == 6)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 12 && game->loadpoint == 2)
        B9_ChineseMarket_Init(game, actor, state);
    if (game->level == 12 && game->loadpoint == 3)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 14 && game->loadpoint == 1)
        B11_ChambersA_Init(game, actor, state);
    if (game->level == 15 && game->loadpoint == 0)
        B12_TVSuperstore_Init(game, actor, state);
    if (game->level == 15 && game->loadpoint == 1)
        B12_OldChurch_Init(game, actor, state);
    if (game->level == 15 && game->loadpoint == 2)
        B12_SenateFloor_Init(game, actor, state);
    if (game->level == 17 && game->loadpoint == 1)
        B13_Street_Init(game, actor, state);
    if (game->level == 17 && game->loadpoint == 2)
        B13_Canyon_Init(game, actor, state);
    if (game->level == 17 && game->loadpoint == 3)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 17 && game->loadpoint == 4)
        B13_Sky_Init(game, actor, state);
    if (game->level == 5 && game->loadpoint == 0)
        B3_KungFu_Init(game, actor, state);
    if (game->level == 1 && game->loadpoint == 7)
        Cs_Init_000226C0(game, actor, state);
    if (game->level == 0 && game->loadpoint == 21)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 1 && game->loadpoint == 8)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 1 && game->loadpoint == 9)
        AITests_Scenario2_Init(game, actor, state);
    if (game->level == 0 && game->loadpoint == 22)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 23)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 24)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 25)
        AITests_Franco_Init(game, actor, state);
    if (game->level == 0 && game->loadpoint == 26)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 27)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 28)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 29)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 30)
        AITests_DesignerRim_Init(game, actor, state);
    if (game->level == 0 && game->loadpoint == 31)
        AITests_DesignerRim_Init(game, actor, state);
    if (game->level == 0 && game->loadpoint == 32)
        AITests_DesignerRim_Init(game, actor, state);
    if (game->level == 0 && game->loadpoint == 33)
        AITests_DesignerRim_Init(game, actor, state);
    if (game->level == 0 && game->loadpoint == 34)
        AITests_DesignerRim_Init(game, actor, state);
    if (game->level == 0 && game->loadpoint == 35)
        AITests_DesignerRim_Init(game, actor, state);
    if (game->level == 0 && game->loadpoint == 36)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 37)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 8 && game->loadpoint == 4)
        B6_UrbanSprawl2_Init(game, actor, state);
    if (game->level == 0 && game->loadpoint == 38)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 14 && game->loadpoint == 2)
        B11_ChambersB_Init(game, actor, state);
    if (game->level == 0 && game->loadpoint == 39)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 40)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 41)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 10 && game->loadpoint == 8)
        B7_ClubHel_Init(game, actor, state);
    if (game->level == 0 && game->loadpoint == 42)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 14 && game->loadpoint == 3)
        B11_ChambersC_Init(game, actor, state);
    if (game->level == 18 && game->loadpoint == 0)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 8 && game->loadpoint == 5)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 44)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 0)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 10 && game->loadpoint == 9)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 11 && game->loadpoint == 7)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 17 && game->loadpoint == 5)
        B13_MegaSmith_Init(game, actor, state);
    if (game->level == 19 && game->loadpoint == 1)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 45)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 46)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 19 && game->loadpoint == 2)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 47)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 48)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 49)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 0 && game->loadpoint == 1)
        Test_DarranTest_Init(game, actor, state);
    if (game->level == 1 && game->loadpoint == 10)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 1 && game->loadpoint == 11)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 19 && game->loadpoint == 3)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 19 && game->loadpoint == 4)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 19 && game->loadpoint == 5)
        LevelScript_InitEmpty(game, actor, state);
    if (game->level == 19 && game->loadpoint == 6)
        LevelScript_InitEmpty(game, actor, state);
}

// ==== the player's lock-on camera mode ===============================================================
void Ms_Actor_Fn_0009042C(LsActor* actor, s32 a2);
PON_REF(0x0009042C, &Ms_Actor_Fn_0009042C);
u8 __thiscall Ms_Actor_Fn_000AF374(LsActor* actor);
PON_REF(0x000AF374, &Ms_Actor_Fn_000AF374);
extern s32 g_msLockFrames_002EB584;    // frames of lock mode 1 (hypothesis: target search)
PON_REF(0x002EB584, &g_msLockFrames_002EB584);
extern s32 g_msCutscene_002FBE04;      // set during a scripted sequence (hypothesis)
PON_REF(0x002FBE04, &g_msCutscene_002FBE04);
extern u32 g_msGameFlags_002EED68;     // 0x800000: special weapons keep lock mode 2 (hypothesis)
PON_REF(0x002EED68, &g_msGameFlags_002EED68);

static inline CCamBlender* Ms_Blender() {
    return (CCamBlender*)g_lsViewport_002EEC5C->blender;
}

// The player object's lock-on mode (CSX3Player +0x1A8: 0 free, 1 searching,
// 2 locking, 3 locked) from the player's state and weapon, then its effects on
// the follow (0), target-lock (1), track-trigger (2) and flight (9) cameras.
// PON_FIXTURE lock: poke=0x002EEC54:0x40000000 poke=0x40000144:0x40100000 poke=0x002CF220:0x40200000
// PON_FIXTURE lock: poke=0x002EEC5C:0x40300000 poke=0x403002AC:0x40400000
// PON_FIXTURE lock: stub=0x00054C97:{0|0x40500000|0|0x40600000|0x40700000|0x40800000}
// PON_FIXTURE lock: poke=0x401004C8:{0|4|0} stub=0x00047DE6:{0|0|1} poke=0x40200000:0 poke=0x402001A8:{0|1|2|3|3|4}
// PON_FIXTURE lock: poke=0x40100420:{0x40900000|0x40900000|0x40900000|0} poke=0x40900144:0x40A00000
// PON_FIXTURE lock: poke=0x40A00028:{0|0|0x1E} poke=0x40A0002C:{0xB|0x21|0x22|5} poke=0x4090043C:{0x40B00000|0}
// PON_FIXTURE lock: poke=0x40B0012C:{1|0} poke=0x40900088:{0|0|4} stub=0x000AF374:{0|0|1} stub=0x00047D78:{0|1}
// PON_FIXTURE lock: poke=0x002EED68:{0|0x800000} poke=0x401000A0:{0|0x40000|0x840000} poke=0x4010009C:{0|0x40000|0}
// PON_FIXTURE lock: poke=0x401003E0:{0|0x40C00000} poke=0x40100278:0x40D00000 poke=0x002FBE04:{0|1|0}
// PON_FIXTURE lock: poke=0x002EB584:{61|61|0|60|5}
// PON_TEST: ret=void seeds=1024 use=lock
PON_FUNC(0x00025708) void Script_UpdateLockMode() {
    CSX3Player* pl = (CSX3Player*)g_lsPlayer_002CF220;
    Ms_Actor_Fn_0009042C(g_lsGame_002EEC54->player, 0);
    CBaseCamera* flight = Ms_Blender()->FindCamera(9, false, 1.0f);
    CBaseCamera* track = Ms_Blender()->FindCamera(2, false, 1.0f);
    CTargetLockCamera* lock = (CTargetLockCamera*)Ms_Blender()->FindCamera(1, false, 1.0f);
    CFollowCamera2* follow = (CFollowCamera2*)Ms_Blender()->FindCamera(0, false, 1.0f);
    if (flight != NULL && lock != NULL)
        lock->Release(0);
    if (!(g_lsGame_002EEC54->player->m_4C8 & 4) && !pl->IsState3Or4()) {
        LsActor* player = g_lsGame_002EEC54->player;
        bool reset = true;
        if (player != NULL && player->rightWeapon != NULL && player->rightWeapon->cls->m_28 != 0x1E) {
            LsActor* weapon = player->rightWeapon;
            bool special = false;
            if (weapon->weaponFX != NULL && weapon->weaponFX->m_12C != 0) {
                s32 type = weapon->cls->id;
                if (type == 0xB || type == 0x21 || type == 0x22)
                    special = true;
            }
            if (!special && !(weapon->m_flags88 & 4)) {
                if (!Ms_Actor_Fn_000AF374(player)) {
                    reset = false;
                    s32 mode = pl->m_1A8;
                    if (mode == 0) {
                        pl->m_1A8 = 1;
                    } else if (mode == 1 && (g_lsGame_002EEC54->player->m_flagsA0 & 0x40000) &&
                               !(g_lsGame_002EEC54->player->m_09C & 0x40000)) {
                        pl->m_1A8 = 2;
                        Ms_Actor_Fn_0009042C(g_lsGame_002EEC54->player, 0);
                    }
                } else if (pl->IsFlag98Set(0x20)) {
                    special = true;
                }
            }
            if (special) {
                reset = false;
                if (g_msGameFlags_002EED68 & 0x800000) {
                    if (pl->m_1A8 == 0) {
                        pl->m_1A8 = 2;
                        Ms_Actor_Fn_0009042C(g_lsGame_002EEC54->player, 0);
                    }
                } else {
                    pl->m_1A8 = 0;
                }
            }
        }
        if (reset) {
            pl->m_1A8 = 0;
            pl->SetStoredData(NULL);
            g_lsGame_002EEC54->player->target = NULL;
            g_lsGame_002EEC54->player->m_3E4 = 0;
        }
    } else if (pl->m_1A8 != 3) {
        bool set = true;
        if (!pl->IsState3Or4()) {
            if (!(g_lsGame_002EEC54->player->m_4C8 & 4))
                set = false;
            else if (pl->m_1A8 != 0 && pl->m_1A8 != 1)
                set = false;
        }
        if (set) {
            pl->m_1A8 = 2;
            Ms_Actor_Fn_0009042C(g_lsGame_002EEC54->player, 0);
        }
    }
    if (track != NULL)
        pl->m_1A8 = 0;
    switch (pl->m_1A8) {
    case 0:
        if (follow != NULL)
            follow->m_8D = 0;
        if (lock != NULL)
            lock->Release(0x14);
        Ms_Blender()->m_CD = 1;
        break;
    case 1:
        if (lock != NULL)
            lock->Release(0x14);
        Ms_Blender()->m_CD = 1;
        if (g_msLockFrames_002EB584 > 60) {
            g_lsGame_002EEC54->player->ai->m_flags5D4 &= ~0x80000u;
            g_lsGame_002EEC54->player->m_flagsA0 &= ~0x800000u;
            if (follow != NULL)
                follow->m_8D = 0;
        } else {
            if (g_msCutscene_002FBE04 == 0)
                g_lsGame_002EEC54->player->ai->m_flags5D4 |= 0x80000;
            g_lsGame_002EEC54->player->m_flagsA0 |= 0x800000;
            g_msLockFrames_002EB584++;
            if (follow != NULL && g_msCutscene_002FBE04 == 0)
                follow->m_8D = 1;
        }
        break;
    case 2:
        if (g_lsGame_002EEC54->player->target != NULL) {
            if (flight == NULL && track == NULL) {
                Ms_Blender()->m_CD = 0;
                Ms_Blender()->FindCamera(1, true, 20.0f);
            } else {
                Ms_Blender()->m_CD = 1;
            }
            g_lsGame_002EEC54->player->ai->m_flags5D4 |= 0x80000;
            g_lsGame_002EEC54->player->m_flagsA0 |= 0x800000;
            pl->m_1A8 = 3;
        } else {
            pl->m_1A8 = 1;
            if (g_msCutscene_002FBE04 == 0)
                g_lsGame_002EEC54->player->ai->m_flags5D4 |= 0x80000;
            g_lsGame_002EEC54->player->m_flagsA0 |= 0x800000;
        }
        if (follow != NULL && g_msCutscene_002FBE04 == 0)
            follow->m_8D = 1;
        g_msLockFrames_002EB584 = 0;
        break;
    case 3:
        g_lsGame_002EEC54->player->m_flagsA0 |= 0x800000;
        if (flight != NULL)
            Ms_Blender()->m_CD = 1;
        g_msLockFrames_002EB584 = 0;
        break;
    }
}

// ==== level start: the player's state from the level save =========================================
// The level save record (0x002EED60; SX2Game.h's save layout, names descriptive).
struct MsLevelSave {
    u8 m_00[0x08];
    s32 m_08;                    // 0x08 -> player object +0x40
    s32 m_0C;                    // 0x0C -> player object +0x44
    Flags_0003A3E1 flags10;      // 0x10 -> player object flags +0x98
    Flags_0003A3E1 flags24;      // 0x24 -> player object flags +0xC0
    s32 itemsA[4];               // 0x38: character record of each pair's first weapon
    s32 itemsB[4];               // 0x48: and of its second (taken only if the same)
    s16 ammoA[4];                // 0x58
    s16 ammoB[4];                // 0x60
    s16 reserveA[4];             // 0x68
    s16 reserveB[4];             // 0x70
    s32 m_78;                    // 0x78 -> player actor +0x3D0
    f32 health;                  // 0x7C -> player actor +0x3C0 / +0x3C4
    u16 hasItems;                // 0x80
    u16 hasHealth;               // 0x82
    s32 equipped;                // 0x84: character record of the weapon in hand
};
PON_SIZE(MsLevelSave, 0x88);
extern MsLevelSave* g_msLevelSave_002EED60;
PON_REF(0x002EED60, &g_msLevelSave_002EED60);
extern s32 g_msHaveStart_002EFCD8;
PON_REF(0x002EFCD8, &g_msHaveStart_002EFCD8);
extern s32 g_msStart_002EFCD0[2];
PON_REF(0x002EFCD0, &g_msStart_002EFCD0);
extern s32 g_msDefaultStart_002F04D0[2];
PON_REF(0x002F04D0, &g_msDefaultStart_002F04D0);
extern Flags_0003A3E1 g_msFlags_002F04D8;
PON_REF(0x002F04D8, &g_msFlags_002F04D8);
extern u8 g_msNewGame_002EEC94;            // other files: g_newGameStarted_002EEC94
PON_REF(0x002EEC94, &g_msNewGame_002EEC94);
extern void* g_msLoader_0030FDE8;
PON_REF(0x0030FDE8, &g_msLoader_0030FDE8);
u8 __thiscall Ms_Loader_HasRecord_0014A943(void* loader, s32 record);
PON_REF(0x0014A943, &Ms_Loader_HasRecord_0014A943);
void Ms_Actor_Fn_000AC248(LsActor* actor);
PON_REF(0x000AC248, &Ms_Actor_Fn_000AC248);
LsActor* Ms_SpawnItem_000B1110(s32 record, s32 zone, void* at, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
PON_REF(0x000B1110, &Ms_SpawnItem_000B1110);
s32 __thiscall Ms_Inventory_SetAtNextEmptySlot_0003B1C0(void* inv, LsActor* owner, LsActor* item, s32 a3);
PON_REF(0x0003B1C0, &Ms_Inventory_SetAtNextEmptySlot_0003B1C0);
void Ms_Actor_Equip_000B4F02(LsActor* actor, LsActor* weapon, s32 a3);
PON_REF(0x000B4F02, &Ms_Actor_Equip_000B4F02);

static inline bool Ms_RecordAvailable(s32 record) {
    LsItemInfo* info = *(LsItemInfo**)(g_lsGame_002EEC54->characters + record * 100 + 0x48);
    if (info->m_40 != 0)
        return true;
    return g_msLoader_0030FDE8 != NULL && Ms_Loader_HasRecord_0014A943(g_msLoader_0030FDE8, record);
}

// A restored weapon taken into the inventory: not "in hand" (+0x88 bit 10
// cleared, bit 2 set) unless its category is 1, no target; then its ammo.
static inline void Ms_RestoreWeapon(LsActor* weapon) {
    if (weapon->cls->m_28 != 1) {
        weapon->m_flags88 = (weapon->m_flags88 & ~0x400u) | 4;
        if (weapon->m_3E8 != NULL)
            weapon->m_3E8->actor = NULL;
        if (weapon->target != NULL)
            weapon->target = NULL;
        if (weapon->m_3E4 != 0)
            weapon->m_3E4 = 0;
    }
}

// At a level start: the player object's start values and flag sets (assigned
// in a new game, merged otherwise), then (except in levels 19.1, 10.9, 11.7)
// the player's health and the weapons of the level save.
// PON_FIXTURE rest: poke=0x002EEC54:0x40000000 poke=0x40000144:{0x40100000|0x40100000|0x40100000|0}
// PON_FIXTURE rest: poke=0x002EFCD8:{0|1} poke=0x002CF220:0x40200000 poke=0x002EED60:0x40300000
// PON_FIXTURE rest: poke=0x002EEC94:{0|1|0x100} poke=0x40000120:{0|19|10|11|19} poke=0x40000124:{1|9|7|2|0}
// PON_FIXTURE rest: poke=0x40300082:{0|1} poke=0x40300080:{0x10000|0x10001|0x00000001} poke=0x4030007C:0x42C80000
// PON_FIXTURE rest: poke=0x40100178:0x40400000 poke=0x40400864:0x40500000 poke=0x40500028:{100|250}
// PON_FIXTURE rest: poke=0x40300038:{0|2|3} poke=0x4030003C:{2|0} poke=0x40300040:0 poke=0x40300044:{0|1}
// PON_FIXTURE rest: poke=0x40300048:{2|0|3} poke=0x4030004C:{0|2} poke=0x40300050:0 poke=0x40300054:0
// PON_FIXTURE rest: poke=0x40000154:0x40600000 poke=0x40600048:0x40700000 poke=0x406000AC:0x40700100
// PON_FIXTURE rest: poke=0x40600110:0x40700000 poke=0x40600174:0x40700100 poke=0x40700040:{1|1|0} poke=0x40700140:{0|1}
// PON_FIXTURE rest: poke=0x0030FDE8:{0|0x40800000} stub=0x0014A943:{0|1} poke=0x401001A0:{0|0x40900000}
// PON_FIXTURE rest: stub=0x000B1110:{0x40A00000|0x40B00000} poke=0x40A00144:0x40C00000 poke=0x40B00144:0x40D00000
// PON_FIXTURE rest: poke=0x40C00048:0x40700000 poke=0x40D00048:0x40700100 poke=0x40C00028:{1|5} poke=0x40D00028:5
// PON_FIXTURE rest: stub=0x0003B1C0:{0|-1|1} poke=0x40A003E8:{0|0x40E00000} poke=0x40A003E0:{0|5} poke=0x40A003E4:{0|7}
// PON_FIXTURE rest: poke=0x40A0043C:{0x40F00000|0} poke=0x40B0043C:0x40F00100 poke=0x40300084:{0|2|3|9}
// PON_FIXTURE rest: poke=0x40300058:0x00050004 poke=0x40300060:0x00070006 poke=0x40300068:0x00090008 poke=0x40300070:0x000B000A
// PON_TEST: ret=void seeds=512 use=rest
PON_FUNC(0x00026AC2) void Script_RestorePlayer() {
    if (g_lsGame_002EEC54->player == NULL)
        return;
    LsPlayerState* ps = g_lsPlayer_002CF220;
    if (g_msHaveStart_002EFCD8 != 0) {
        ps->m_24 = g_msStart_002EFCD0[0];
        g_lsPlayer_002CF220->m_28 = g_msStart_002EFCD0[1];
    } else {
        ps->m_24 = g_msDefaultStart_002F04D0[0];
        g_lsPlayer_002CF220->m_28 = g_msDefaultStart_002F04D0[1];
    }
    g_lsPlayer_002CF220->m_40 = g_msLevelSave_002EED60->m_08;
    g_lsPlayer_002CF220->m_44 = g_msLevelSave_002EED60->m_0C;
    if (g_msNewGame_002EEC94) {
        Player_AssignFlags98_0002455D((CSX3Player*)g_lsPlayer_002CF220, g_msLevelSave_002EED60->flags10);
        Player_AssignFlagsAC_0002457F((CSX3Player*)g_lsPlayer_002CF220, g_msFlags_002F04D8);
        Player_AssignFlagsC0_000245A1((CSX3Player*)g_lsPlayer_002CF220, g_msLevelSave_002EED60->flags24);
    } else {
        Player_MergeFlags98_000244F7((CSX3Player*)g_lsPlayer_002CF220, g_msLevelSave_002EED60->flags10);
        Player_MergeFlagsAC_00024519((CSX3Player*)g_lsPlayer_002CF220, g_msFlags_002F04D8);
        Player_MergeFlagsC0_0002453B((CSX3Player*)g_lsPlayer_002CF220, g_msLevelSave_002EED60->flags24);
    }
    LsGame* g = g_lsGame_002EEC54;
    s32 level = g->level;
    if ((level == 0x13 && g->loadpoint == 1) || (level == 10 && g->loadpoint == 9) || (level == 11 && g->loadpoint == 7))
        return;
    MsLevelSave* save = g_msLevelSave_002EED60;
    if (save->hasHealth != 0) {
        LsActor* player = g->player;
        player->m_3C4 = save->health;
        player->health = g_msLevelSave_002EED60->health;
        player->m_3D0 = g_msLevelSave_002EED60->m_78;
    } else if (level != 0x13 && g->loadpoint != 2) {
        save->health = (f32)g->player->ai->fightAI->maxHealth;
    }
    g = g_lsGame_002EEC54;
    if (g_msLevelSave_002EED60->hasItems != 0) {
        LsActor* player = g->player;
        Ms_Actor_Fn_000AC248(player);
        for (s32 i = 0; i < 4; i++) {
            s32 a = g_msLevelSave_002EED60->itemsA[i];
            s32 b = g_msLevelSave_002EED60->itemsB[i];
            void* inv = (void*)g_lsPlayer_002CF220->m_D8;
            s32 slot = -1;
            if (a != 0 && Ms_RecordAvailable(a)) {
                LsActor* w = Ms_SpawnItem_000B1110(a, player->zone != NULL ? player->zone->number : 0,
                                                   &player->m_000[0x40], 0, 0, 0, 0, 0);
                if (w->cls->item->m_40 != 0) {
                    slot = Ms_Inventory_SetAtNextEmptySlot_0003B1C0(inv, player, w, 0);
                } else {
                    g_msLevelSave_002EED60->itemsA[i] = 0;
                    a = 0;
                }
                if (slot != -1) {
                    Ms_RestoreWeapon(w);
                    if (w->weaponFX != NULL) {
                        w->weaponFX->m_ammo = g_msLevelSave_002EED60->ammoA[i];
                        w->weaponFX->m_reserve = g_msLevelSave_002EED60->reserveA[i];
                        s32 equipped = g_msLevelSave_002EED60->equipped;
                        if (equipped != 0 && equipped == a)
                            Ms_Actor_Equip_000B4F02(player, w, 1);
                    }
                }
            }
            slot = -1;
            if (b != 0 && Ms_RecordAvailable(b)) {
                LsActor* w = Ms_SpawnItem_000B1110(b, player->zone != NULL ? player->zone->number : 0,
                                                   &player->m_000[0x40], 0, 0, 0, 0, 0);
                if (w->cls->item->m_40 != 0 && b == a) {
                    slot = Ms_Inventory_SetAtNextEmptySlot_0003B1C0(inv, player, w, 0);
                } else {
                    g_msLevelSave_002EED60->itemsB[i] = 0;
                    b = 0;
                }
                if (slot != -1) {
                    Ms_RestoreWeapon(w);
                    if (w->weaponFX != NULL) {
                        w->weaponFX->m_ammo = g_msLevelSave_002EED60->ammoB[i];
                        w->weaponFX->m_reserve = g_msLevelSave_002EED60->reserveB[i];
                        s32 equipped = g_msLevelSave_002EED60->equipped;
                        if (equipped != 0 && equipped == b)
                            Ms_Actor_Equip_000B4F02(player, w, 1);
                    }
                }
            }
        }
    }
    if (g_msLevelSave_002EED60->equipped != 0)
        Ms_Fn_0013D21D();
}

// ==== the main script ================================================================================
// Other modules and ScriptSetup.cpp (names descriptive).
void __thiscall Ms_Actor_Fn_0002BF68(LsActor* actor, LsGame* game);
PON_REF(0x0002BF68, &Ms_Actor_Fn_0002BF68);
u8 Ms_Fn_0002B5F5(LsGame* game);                 // `jmp 0x00043913`
PON_REF(0x0002B5F5, &Ms_Fn_0002B5F5);
u8 __thiscall Ms_Actor_LoadLevel_0002AB8B(LsActor* actor, LsGame* game, s32 level, s32 index);
PON_REF(0x0002AB8B, &Ms_Actor_LoadLevel_0002AB8B);
void __thiscall Ms_Actor_Fn_0002B7B6(LsActor* actor, LsGame* game);
PON_REF(0x0002B7B6, &Ms_Actor_Fn_0002B7B6);
void Script_InitLevel(LsGame* game, LsActor* actor, LsState* state);
void Ms_Fn_0009F501();
PON_REF(0x0009F501, &Ms_Fn_0009F501);
void Ms_Fn_0002B604(LsGame* game);
PON_REF(0x0002B604, &Ms_Fn_0002B604);
u8 Ms_Fn_0002B373(LsGame* game);
PON_REF(0x0002B373, &Ms_Fn_0002B373);
f32 Ms_AI_Fn_000B65AB(s32 a1, LsActorAI* ai, s32 a3);
PON_REF(0x000B65AB, &Ms_AI_Fn_000B65AB);
void Ms_Fn_0002B78B(LsGame* game, s32 a2);
PON_REF(0x0002B78B, &Ms_Fn_0002B78B);
void SX2Game_ResumeFrame_00043F53(s32 a1, s32 a2);
PON_REF(0x00043F53, &SX2Game_ResumeFrame_00043F53);
extern void (*g_msPlatformCallback_002EFB40)(s32 a);
PON_REF(0x002EFB40, &g_msPlatformCallback_002EFB40);
void __thiscall Ms_Actor_Fn_0002ACFF(LsActor* actor, LsGame* game);
PON_REF(0x0002ACFF, &Ms_Actor_Fn_0002ACFF);
void SX2Game_UpdatePlayerStatus_000426A1(LsGame* game);
PON_REF(0x000426A1, &SX2Game_UpdatePlayerStatus_000426A1);
void* operator new(unsigned int size, const char* file, int line) throw();   // SXAlloc.cpp 0x00046D5B
void Ms_NameAllocation_00023ECD(const void* p, const char* name);             // the empty hook
PON_REF(0x00023ECD, &Ms_NameAllocation_00023ECD);
void Ms_Hook_00023ECD();
PON_REF(0x00023ECD, &Ms_Hook_00023ECD);

// The game's main script (the script of the level's own actor): on the first
// game frame it sets up the level (callbacks, loading, preloads, the level's
// init, the player's state, the script objects); then every frame the
// level's update, the script objects, the player status, the lock-on camera
// mode and the camera tracks (or, with debug settings +0x314 == 4, the
// debug camera 10).
// PON_FIXTURE main: poke=0x40100194:{-1|0|0|5} poke=0x4010026C:0x40800000 poke=0x40000104:{0|0|7}
// PON_FIXTURE main: poke=0x4F000100:{0|0x00018760} poke=0x4F000104:{0|0x0001F06B}
// PON_FIXTURE main: poke=0x002EEC54:0x40000100 poke=0x002EF594:0x40D00000 poke=0x002EED30:{0|0x20|0x21|1}
// PON_FIXTURE main: stub=0x0002B5F5:{1|0|1} stub=0x0002AB8B:{1|0|1} stub=0x0002B373:{1|0|1}
// PON_FIXTURE main: poke=0x40000220:{0|1|-1|2} poke=0x40000224:{0|1|-1|3} poke=0x4000028C:0x40E00000
// PON_FIXTURE main: poke=0x40E00008:0x40F00000 poke=0x40E00014:0x40F00100 poke=0x40E00020:0x40F00200
// PON_FIXTURE main: poke=0x40F00004:{5|-1} poke=0x40F00008:{0|7} poke=0x40F00038:{6|-1} poke=0x40F0003C:{0|8}
// PON_FIXTURE main: poke=0x40F00104:3 poke=0x40F00108:4 poke=0x40F0013C:{9|-2} poke=0x40F00140:{2|-3}
// PON_FIXTURE main: poke=0x40F00208:11 poke=0x40F0020C:12 poke=0x40F00274:13 poke=0x40F00278:14
// PON_FIXTURE main: poke=0x40000244:{0x40C00000|0x40C00000|0} poke=0x40C00278:0x40C00800
// PON_FIXTURE main: poke=0x002EFB40:{0|0x00023ECD} poke=0x40000100:{0|8|0} poke=0x002EEC5C:0x40B00000
// PON_FIXTURE main: poke=0x40B002AC:0x40A00000 poke=0x40D00314:{0|4|0} stub=0x00054C97:{0|0x41000000}
// PON_FIXTURE main: poke=0x002EB6AC:{0|0x41100000} poke=0x41100010:{0|0x41200000} poke=0x40C001A0:{0|0x41200000}
// PON_FIXTURE main: poke=0x002EFB00:0x00046AC8 stub=0x00046D5B:{0|0x41300000} stub=0x0002C341:this
// PON_FIXTURE main: deref=0x00025BDB:2@0x10:4 deref=0x00025BDB:2@0x1C:8 deref=0x0002C7F0:*0x002EB6AC:4
// PON_TEST: conv=thiscall args=ptr,ptr ret=void seeds=256 use=main
PON_FUNC(0x00026F80) void MsLocalVar::Script_00026F80(LsGame* game, LsActor* actor) {
    LsState st;
    st.brain = actor->brain;
    st.update = update;
    st.callback = callback;
    if (actor->m_094 < 0) {
        actor->m_094 = 0;
        actor->m_098 = 0.0f;
        return;
    }
    Ms_Actor_Fn_0002BF68(actor, game);
    if (game->clock == 0) {
        g_lsGame_002EEC54->m_6A0 = LsCondition_False_00018760;
        g_lsGame_002EEC54->condition = LsCondition_False_00018760;
        g_lsGame_002EEC54->event = LsEvent_Empty_00023ECD;
        g_lsDebug_002EF594->m_120 = 0;
        g_msGameFlags_002EED30 |= 4;
        Ms_Hook_00023ECD();
        while (!Ms_Fn_0002B5F5(game)) {
        }
        while (!Ms_Actor_LoadLevel_0002AB8B(actor, game, game->level, game->loadpoint)) {
        }
        Ms_Actor_Fn_0002B7B6(actor, game);
        Ms_Hook_00023ECD();
        g_lsGame_002EEC54->m_6B4 = 0;
        g_lsGame_002EEC54->m_6B8 = 0.0f;
        LsGame* g = g_lsGame_002EEC54;
        s32 level = g->level;
        if (level >= 0) {
            s32 index = g->loadpoint;
            if (index >= 0) {
                s32 resource = g->levels[level].entries[index].resource;
                if (resource >= 0)
                    Script_LoadResource_0002BEE1(resource);
                resource = g_lsGame_002EEC54->levels[level].entries[index].resource2;
                if (resource > 0)
                    Script_LoadResource_0002BEE1(resource);
            }
        }
        Ms_Hook_00023ECD();
        Script_InitLevel(game, actor, &st);
        Ms_Fn_0009F501();
        Ms_Fn_0002B604(game);
        while (!Ms_Fn_0002B373(game)) {
        }
        Script_RestorePlayer();
        Ms_Hook_00023ECD();
        ((CSX3Player*)g_lsPlayer_002CF220)->ResetForLevel();
        CScriptObjects::GetInstance()->Restart();
        Ms_Hook_00023ECD();
        if (g_lsGame_002EEC54->player != NULL) {
            Ms_AI_Fn_000B65AB(7, g_lsGame_002EEC54->player->ai, 0);
            Ms_AI_Fn_000B65AB(7, g_lsGame_002EEC54->player->ai, 0);
            Ms_AI_Fn_000B65AB(7, g_lsGame_002EEC54->player->ai, 0);
        }
        Ms_Fn_0002B78B(game, 1);
        Ms_Hook_00023ECD();
        g_msGameFlags_002EED30 &= ~4u;
        SX2Game_ResumeFrame_00043F53(0, 0);
        if (g_msPlatformCallback_002EFB40 != NULL)
            g_msPlatformCallback_002EFB40(0);
        Ms_Actor_Fn_0002ACFF(actor, game);
        Ms_Hook_00023ECD();
    }
    if ((g_msGameFlags_002EED30 & 0x20) && !(g_lsGame_002EEC54->m_000[0] & 8))
        g_lsViewport_002EEC5C->m_4C0 = 1;
    if (!(g_msGameFlags_002EED30 & 1)) {
        if (st.update != NULL)
            st.update(game, actor, &st);
        CScriptObjects::GetInstance()->Update();
    }
    SX2Game_UpdatePlayerStatus_000426A1(game);
    if (g_lsGame_002EEC54->player != NULL) {
        Script_UpdateLockMode();
        if (g_lsDebug_002EF594->m_314 == 4) {
            CSpecialMoveCamLinkUp* linkUp = (CSpecialMoveCamLinkUp*)Ms_Blender()->FindCamera(4, false, 1.0f);
            if (linkUp != NULL)
                linkUp->Nudge(0x14);
            CSpecialMoveCamLinkUp* other = (CSpecialMoveCamLinkUp*)Ms_Blender()->FindCamera(9, false, 1.0f);
            if (other != NULL)
                other->End(0x14);
            CTargetLockCamera* lock = (CTargetLockCamera*)Ms_Blender()->FindCamera(1, false, 1.0f);
            if (lock != NULL)
                lock->Release(0x14);
            Ms_Blender()->FindCamera(10, true, 20.0f);
        } else {
            CFlightCam* cam = (CFlightCam*)Ms_Blender()->FindCamera(10, false, 1.0f);
            if (cam != NULL)
                cam->End(0);
            if (game->clock == 0) {
                g_scriptCamTracks_002EB6AC =
                    new ("Z:\\M3\\Code\\Matrix\\Scripts\\MainScript.cpp", 0x328) ScriptCamTrackList;
                Ms_NameAllocation_00023ECD(g_scriptCamTracks_002EB6AC, "camTrackList");
                g_scriptCamTracks_002EB6AC->Rebuild_0002C7F0();
            }
            if (g_scriptCamTracks_002EB6AC != NULL && g_lsGame_002EEC54->player != NULL &&
                g_scriptCamTracks_002EB6AC->zone != g_lsGame_002EEC54->player->zone)
                g_scriptCamTracks_002EB6AC->Rebuild_0002C7F0();
        }
        Ms_Blender()->m_CE = 0;
    }
    update = st.update;
    callback = st.callback;
}

// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x0002737D) void Ms_Create_0002737D(LsGame* game, LsActor* actor, LsState*) {
    Ms_Create<MsLocalVar>(game, actor, &MsLocalVar::Script_00026F80);
}

// ==== actor helpers ==================================================================================
// Makes the actor's brain target `target` (its position and zone; the player
// also sets GamePointers +0x1D8 bit 3) and, when `aim` is set, aim at its position.
// PON_TEST: conv=thiscall args={0|0x40000100|0x40000100},{0|1|0x100} ret=void poke=0x4F00026C:0x40800000
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x40900144:{0x40000100|0} poke=0x409001D8:{0|8|0x10}
// PON_TEST: poke=0x400002A0:0x40A00000
PON_FUNC(0x000273BD) void LsActor::Fn_000273BD(LsActor* target, s32 aim) {
    if (target == NULL)
        return;
    brain->m_1B4 = target;
    brain->m_1D0 = target->zone;
    brain->m_220 = target->zone;
    brain->m_1C0 = target->pos;
    if (target == g_lsGame_002EEC54->player && !(g_lsGame_002EEC54->m_1D8 & 8))
        g_lsGame_002EEC54->m_1D8 |= 8;
    if ((u8)aim)
        brain->m_214 = target->pos;
}

// Hurts the actor by `amount` (30000 for actors other than Neo whose behaviour
// lacks 0x4000080 while debug settings +0x2A8 is set), scaled by the difficulty
// (0x002EF598: 0 / 2; Neo 0.7 / 1.2, others 2 / 0.5), through the AI's 0x000B65AB
// with the hurt type 0x002D0668. Returns false for a zero amount.
extern s32 g_msDifficulty_002EF598;
PON_REF(0x002EF598, &g_msDifficulty_002EF598);
extern s32 g_msHurtType_002D0668;
PON_REF(0x002D0668, &g_msHurtType_002D0668);
f32 Ms_AI_Hurt_000B65AB(s32 type, LsActorAI* ai, s32* amount);
PON_REF(0x000B65AB, &Ms_AI_Hurt_000B65AB);
// PON_TEST: conv=stdcall args=ptr,{0|0x3F800000|0x42C80000|0xC1200000|0x7FC00000|0x41A80000} ret=bool
// PON_TEST: poke=0x40000188:{0|0x20000} poke=0x002EF594:0x40800000 poke=0x408002A8:{0|1} poke=0x4000026C:0x40900000
// PON_TEST: poke=0x409000B8:{0|0x80|0x4000000|8} poke=0x002EF598:{0|1|2|3} deref=0x000B65AB:2:4
PON_FUNC(0x0002746D) u8 __stdcall Script_HurtActor_0002746D(LsActor* actor, f32 amount) {
    u32 neo = actor->m_flags88 & 0x20000;
    f32 a = amount;
    if (!neo && g_lsDebug_002EF594->m_2A8 != 0 && !(actor->brain->m_0B8 & 0x4000080))
        a = 30000.0f;
    if (a == 0.0f)
        return 0;
    s32 difficulty = g_msDifficulty_002EF598;
    if (neo) {
        if (difficulty == 0)
            a *= 0.7f;
        else if (difficulty == 2)
            a *= 1.2f;
    } else {
        if (difficulty == 0)
            a *= 2.0f;
        else if (difficulty == 2)
            a *= 0.5f;
    }
    s32 n = (s32)a;
    Ms_AI_Hurt_000B65AB(g_msHurtType_002D0668, actor->ai, &n);
    return 1;
}

// Inline float helpers emitted out of line (other files call these copies):
// atan2 / cos / sin of floats, left in ST0.
double Ms_atan2_001F9FCC(double y, double x);   // CRT atan2
PON_REF(0x001F9FCC, &Ms_atan2_001F9FCC);
extern "C" double cos(double x);   // CRT 0x001F9FF4 (config/symbols.d/VectorMath.tsv)
extern "C" double sin(double x);   // CRT 0x001FA0A4
// PON_TEST: args=float,float ret=double stub=0x001F9FCC:f{0|1.5|-3.1}
PON_FUNC(0x00027528) x87 Atan2_00027528(f32 y, f32 x) {
    return Ms_atan2_001F9FCC((f64)y, (f64)x);
}
// PON_TEST: args=float ret=double stub=0x001F9FF4:f{0|1|-0.5}
PON_FUNC(0x00027543) x87 Cosf_00027543(f32 x) {
    return cos((f64)x);
}
// PON_TEST: args=float ret=double stub=0x001FA0A4:f{0|1|-0.5}
PON_FUNC(0x00027554) x87 Sinf_00027554(f32 x) {
    return sin((f64)x);
}
