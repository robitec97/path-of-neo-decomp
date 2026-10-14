// WeaponScript.cpp - the weapon scripts (0x0002DFFA-0x00038AF5):
// Z:\M3\Code\Matrix\Scripts\WeaponScript.cpp (the __FILE__ of the tracked
// `new SX2BulletInfo` in 0x00033E24, 0x00034342, 0x0003476E).
//
// Bounds (observed): this unit's .rdata opens at 0x002826BC with its own
// FLT_EPSILON / FLT_MAX / pi triple, then 1/6 (0x002826C8, first used by
// 0x0002E154), "AI weapon is stuck in geometry ...", ..., "meleeInfo",
// "grenadeInfo", "SX2BulletInfo" and the path (0x00282854); ScripterCams.cpp's
// .rdata starts at 0x002828BC. Its .bss is 0x002EB710-0x002EB733 (between the
// path routines' 0x002EB70C and ScripterCams' 0x002EB734). The code before
// 0x0002E154, 0x0002DFFA-0x0002E153, is a run of small helpers called by this
// file and by many others (out-of-line inline functions, emitted with this
// file: hypothesis); the previous file (src/unknown/PathRoutines.cpp) ends at
// 0x0002DFF9. The file ends with the 64-byte "ActorLocalVar" thunks
// (0x00037D76-0x00038AB6) that ScripterCams.cpp (0x00038AF6) follows.
#include <pon/pon.h>

#include <pon/crt.h>

#include "unknown/GamePointers.h"
#include "unknown/SXAlloc.h"
#include "unknown/RimTrace.h"
#include "unknown/SX3Collide.h"
#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

// ---- views of the game structures (names descriptive) ----------------------------------
struct WsActor;

struct WsAI {                    // actor +0x178 (RimActorAI)
    u8 m_000[0x238];
    f32 m_238;                   // 0x238: a size; the largest over a master chain (0x0002E04A)
    u8 m_23C[0x294 - 0x23C];
    f32 m_294;                   // 0x294: 0 makes an actor immune to bullets (0x0003071E)
    u8 m_298[0x38C - 0x298];
    f32 recoil[12];              // 0x38C: a shot's kick (0x0002E5DA), +0x3BC for flags88 bit 23
    f32 recoilAlt[12];           // 0x3BC
    u8 m_3EC[0x5D4 - 0x3EC];
    u32 flags5D4;                // 0x5D4: 0x400400 keeps 0x0002E957 from reloading
    u8 m_5D8[0x5DB - 0x5D8];
    u8 flags5DB;                 // 0x5DB: 4 = the size is not scaled by the viewport's +0x2C8
    u8 m_5DC[0x5F0 - 0x5DC];
    x87 (*m_5F0)(s32 a, WsAI* ai, s32 c);   // 0x5F0: gameRimExeAI.h's RimAIFunc5F0 (float in ST0)
    u8 m_5F4[0x5F8 - 0x5F4];
    u32 m_5F8;                   // 0x5F8: bit 2 cleared by the mounted gun's first frame
    u8 m_5FC[0x680 - 0x5FC];
    WsAI* master;                // 0x680
    WsAI* slave;                 // 0x684
    u8 m_688[0x6C4 - 0x688];
    f32 m_6C4;                   // 0x6C4: set to 30 by a gun's shot (0x0003175A)
    u8 m_6C8[0x6D4 - 0x6C8];
    struct WsAnimState* animState;   // 0x6D4
    u8 m_6D8[0x760 - 0x6D8];
    Vec3 m_760;                  // 0x760: the muzzle / hand position (hypothesis)
    u8 m_76C[0x864 - 0x76C];
    struct WsFightAI* fightAI;   // 0x864: FightAI (AnimEd/FightAI.h)
    s32 m_868;                   // 0x868-0x874: a bullet hit's record: 0x44, 0, the damage, the
    f32 m_86C;                   //              shooter's +0x14C (-1 without a shooter)
    f32 m_870;
    s32 m_874;

    f32 ChainMax238();
    void PlayEffect_00080328(s32 anim, f32 a, f32 b);   // SX2CharacterController.h's PlayEffect
};
PON_REF(0x00080328, &WsAI::PlayEffect_00080328);
PON_OFFSET(WsAI, m_294, 0x294);
PON_OFFSET(WsAI, m_874, 0x874);
PON_OFFSET(WsAI, m_238, 0x238);
PON_OFFSET(WsAI, recoil, 0x38C);
PON_OFFSET(WsAI, recoilAlt, 0x3BC);
PON_OFFSET(WsAI, flags5D4, 0x5D4);
PON_OFFSET(WsAI, flags5DB, 0x5DB);
PON_OFFSET(WsAI, m_5F0, 0x5F0);
PON_OFFSET(WsAI, master, 0x680);
PON_OFFSET(WsAI, m_760, 0x760);
PON_OFFSET(WsAI, fightAI, 0x864);

struct WsAnimState {             // ai +0x6D4
    u8 m_00[0x60];
    s32 m_60;                    // 0x60: non-zero keeps an empty weapon from dissolving (hypothesis: busy)
};

struct WsFightAI {               // ai +0x864
    u8 m_00[0x68];
    s8 m_68;                     // 0x68: scales stat 4 (0x0002E26C)
    u8 m_69;
    s8 m_6A;                     // 0x6A: scales stat 5 (0x0002E237)
};
PON_OFFSET(WsFightAI, m_6A, 0x6A);

struct WsAgent {                 // brain +0x5C
    u8 m_00[0x0A];
    u8 m_0A;                     // 0x0A: bits 6-7 make 0x0002E5DA shoot without its flag
    u8 m_0B[0x98 - 0x0B];
    s16 m_98;                    // 0x98: copied to a bullet's info (+0x36); its dword is 3 for an actor
                                 //       that deflects bullets (0x0003071E)
    u8 m_9A[0x324 - 0x9A];
    u16 m_324;                   // 0x324: 0x1010 with +0x330 bit 14: bullets are deflected (0x0003071E)
    u8 m_326[0x330 - 0x326];
    u32 m_330;                   // 0x330: bit 14 (see +0x324)

    u8 Check_0009C298(WsAgent* other);   // true: the bullet's damage is cut to 15% (hypothesis: allies)
};
PON_REF(0x0009C298, &WsAgent::Check_0009C298);
PON_OFFSET(WsAgent, m_330, 0x330);
PON_OFFSET(WsAgent, m_98, 0x98);

struct WsBrain {                 // actor +0x16C
    u8 m_000[0x5C];
    WsAgent* agent;              // 0x05C
    u8 m_060[0xB0 - 0x60];
    u32 m_0B0;                   // 0x0B0: bit 14 read by 0x0002E0D8
    u8 m_0B4[0xB8 - 0xB4];
    s32 m_0B8;                   // 0x0B8: 8 for a weapon lying on the ground (0x0002F30D)
    u8 m_0BC[0xC0 - 0xBC];
    f32 m_0C0;                   // 0x0C0-0x0C8: 50000, 1, 90 for the mounted gun (0x00037354)
    f32 m_0C4;
    f32 m_0C8;
    u8 m_0CC[0x180 - 0xCC];
    f32 m_180;                   // 0x180: 0 on a gun's first frame (0x0003175A)
    f32 m_184;                   // 0x184: the gun's stats +0x40 on its first frame
    u8 m_188;                    // 0x188: non-zero: reloads take the ammo from the reserve (0x0003175A)
    u8 m_189[0x1B4 - 0x189];
    struct WsActor* target;      // 0x1B4: the brain's target (WsTurretBrain::target)
    u8 m_1B8[0x2D4 - 0x1B8];
    u16 m_2D4;                   // 0x2D4: the dword 0x2D4-0x2D7 is cleared by the glow script
    u8 m_2D6;                    // 0x2D6
    u8 m_2D7;                    // 0x2D7: bit 1: a holder whose dropped weapons are emptied

    void Fn_0008D61F(WsActor* shooter, s32 shotType);
};
PON_OFFSET(WsBrain, m_0B8, 0xB8);
PON_OFFSET(WsBrain, m_2D4, 0x2D4);
PON_OFFSET(WsBrain, m_2D7, 0x2D7);

// A weapon's physics object (the weapon actor's +0x16C, hypothesis).
struct WsBody {
    u8 m_000[0x48];
    f32 m_48;                    // 0x48, 0x50: 1.0 when dropped
    u8 m_4C[0x50 - 0x4C];
    f32 m_50;
    s32 m_54;                    // 0x54: 0 when dropped
    u8 m_58[0x2D6 - 0x58];
    u8 m_2D6;                    // 0x2D6: bit 3 set for some weapon classes when dropped

    void Reset_00068257();
};
PON_OFFSET(WsBody, m_54, 0x54);
PON_OFFSET(WsBody, m_2D6, 0x2D6);
PON_OFFSET(WsBrain, m_0B0, 0xB0);

struct WsClass {                 // actor +0x144: the class description
    u8 flags;                    // 0x00: bit 2 keeps a gun's firing state as it is (0x0003175A)
    u8 m_01[3];
    char name[0x28 - 4];         // 0x04: printed with "%s"
    s32 category;                // 0x28: 1 and 0x11 tested (WeaponStats.h's m_category)
    s32 type;                    // 0x2C: weapon / projectile type (WeaponStats.h)
    u8 m_30[0x40 - 0x30];
    f32 m_40;                    // 0x40: scales the recoil (0x0002E5DA)
    s32 m_44;                    // 0x44: key of the bullet-on-body effects table
    u8 m_48[0x54 - 0x48];
    f32 m_54;                    // 0x54: 20 for a thrown grenade (hypothesis: a size)
};

// A record of WeaponStats16.bin (WeaponStats.h's WeaponStatsRecord, 0xF4 bytes).
struct WsWeaponStats {
    u8 m_00[0x2C];
    s32 m_2C;                    // 0x2C: the reserve's limit (0x0002B7FC)
    s32 m_30;                    // 0x30: a full clip (reloads fill the ammo up to it)
    s32 m_34;                    // 0x34: the player's lock-out after a shot (times brain stat 15)
    s32 m_38;                    // 0x38: the others' lock-out
    f32 m_3C;                    // 0x3C: a bullet's range (hypothesis); a quarter of it is random
    s32 m_40;                    // 0x40: copied to the bullet info's +0x18
    u8 m_44[0x48 - 0x44];
    s32 m_48;                    // 0x48: the player's bullet damage (float bits)
    s32 m_4C;                    // 0x4C: its third value / everyone's default (float bits)
    u8 m_50[0x5C - 0x50];
    f32 recoilPush;              // 0x5C: the recoil (0x0002E5DA): added along forward
    f32 recoilKick;              // 0x60: set along forward
    s32 m_64;                    // 0x64-0x78: copied into the recoil record
    s32 m_68;
    f32 m_6C;
    f32 m_70;
    s32 m_74;
    s32 m_78;
    u8 m_7C[0x88 - 0x7C];
    s32 damage1;                 // 0x88: bullet damage by the shooter's class (BulletDamageTable): class 1
    s32 damage6;                 // 0x8C: class 6
    s32 damage2;                 // 0x90: class 2
    s32 damage3;                 // 0x94: class 3
    s32 damage4;                 // 0x98: class 4
    s32 damage0;                 // 0x9C: class 0
    s32 damage5;                 // 0xA0: class 5
    s32 m_A4;                    // 0xA4: copied to the bullet info's +0x64
    s32 m_A8;                    // 0xA8: limit of the player's +0x62 value
    s32 m_AC;                    // 0xAC: limit of the others' +0x62 value
    u8 m_B0[0xB4 - 0xB0];
    f32 m_B4;                    // 0xB4: picks the glow of class 0x17-0x19 weapons (< 99, < 199, else)
    f32 m_B8;
    f32 m_BC;                    // 0xBC: a rocket's blast (impulse / spawn argument)
    u8 m_C0[0xC4 - 0xC0];
    f32 decay;                   // 0xC4: subtracted from the weapon's +0x3C0 per shot (0x0002F3C1)
    u8 m_C8[0xD4 - 0xC8];
    s32 m_D4;                    // 0xD4: dual-wield pairing (WeaponStats.h)
    u8 m_D8[0xE4 - 0xD8];
    s32 rumbleMotor;             // 0xE4: Pad1_Rumble's arguments for the player's shots
    f32 rumbleStrength;          // 0xE8
    s32 rumbleFrames;            // 0xEC
    s32 rumbleFade;              // 0xF0: passed as != 0
};
PON_SIZE(WsWeaponStats, 0xF4);
PON_OFFSET(WsWeaponStats, recoilPush, 0x5C);
PON_OFFSET(WsWeaponStats, rumbleMotor, 0xE4);

// A record of GrenadeStats6.bin (WeaponStats.h's GrenadeStatsRecord, 0x90 bytes).
struct WsGrenadeStats {
    u8 m_00[0x04];
    s32 fuse;                    // 0x04: frames until a grenade explodes (actor +0x90)
    u8 m_08[0x10 - 0x08];
    s32 m_10;                    // 0x10: the explosion's impulse arguments (0x0002E1E7)
    f32 m_14;                    // 0x14: times 100
    f32 radius;                  // 0x18
    f32 m_1C;
    f32 m_20;
    u8 m_24[0x58 - 0x24];
    s32 rumbleMotor;             // 0x58: an explosion's rumble (scaled by the impulse result)
    f32 rumbleStrength;          // 0x5C
    s32 rumbleFrames;            // 0x60
    s32 rumbleFade;              // 0x64
    s32 dissolve[10];            // 0x68: particle effects started when a decaying weapon is used up
    u8 m_90[0x90 - 0x90];
};
PON_SIZE(WsGrenadeStats, 0x90);

// "weaponFX" (WeaponStats.h's WeaponFX, 0x17C bytes) at a weapon's +0x43C.
struct WsWeaponFX {
    Vec3 muzzle;                 // 0x00: the muzzle offset in the weapon's frame (hypothesis)
    s16 m_0C;                    // 0x0C, 0x0E: copied into a bullet's info (+0x30 / +0x32)
    s16 m_0E;
    f32 m_10;                    // 0x10: a reload's countdown (frames; -100 while a burst reload waits)
    f32 m_14;                    // 0x14: the lock-out until the next shot (frames)
    s16 fireEffects[24];         // 0x18: particle effects of a shot, -1 terminated (0x0003144D)
    s16 shotType;                // 0x48: passed to the shoot function (0x18 and 0xBD fire without a flag)
    s16 m_4A;                    // 0x4A: -1 for the guns set up here
    s16 effectHit;               // 0x4C: particle effects (-1 = none)
    s16 effectHitAlt;            // 0x4E
    s16 effectMuzzle;            // 0x50
    s16 m_52;                    // 0x52: -1 for the guns set up here
    s16 shotSounds[4];           // 0x54: player / player in focus (AI +0x5D5 bit 0) / other / other in focus
    u8 m_5C[0x5E - 0x5C];
    s16 effectMuzzle2;           // 0x5E
    s32 sound;                   // 0x60: a looping sound's handle (-1 = none)
    void* glow[12];              // 0x64: the particle effects of a weapon on the ground
    u16 m_94;                    // 0x94: bit 2 picks sound kind 2 (0x00031689)
    u16 m_96;                    // 0x96: set to 1 by a shot
    f32 m_98;                    // 0x98: frames on the ground (0x0002E512; 300 = vanish now)
    s16 ammo;                    // 0x9C
    s16 reserve;                 // 0x9E
    u8 m_A0[0xA4 - 0xA0];
    f32 m_A4;                    // 0xA4: 0 after a shot
    struct WsEmitter* fireEmitters[24];   // 0xA8: the fireEffects' emitters
    struct WsEmitter* beam[3];   // 0x108: effects on bone 0x24 while not firing (0x0002F8D1)
    u8 m_114[0x11C - 0x114];
    s16 soundDelay;              // 0x11C: shots until the shot sound plays again
    s16 soundDelayPlayer;        // 0x11E: its reload value for the player's weapon
    s16 soundDelayOther;         // 0x120: and for others
    u8 m_122[0x128 - 0x122];
    WsWeaponStats* stats;        // 0x128
    struct WsGrenadeStats* grenadeStats;   // 0x12C
    u8 m_130[0x174 - 0x130];     // 0x134: a matrix (the charge gun's resting frame)
    struct WsEmitter* m_174;     // 0x174, 0x178: stopped when the weapon is dropped (0x0003175A)
    struct WsEmitter* m_178;
};
PON_SIZE(WsWeaponFX, 0x17C);
PON_OFFSET(WsWeaponFX, shotType, 0x48);
PON_OFFSET(WsWeaponFX, effectMuzzle2, 0x5E);
PON_OFFSET(WsWeaponFX, glow, 0x64);
PON_OFFSET(WsWeaponFX, m_98, 0x98);
PON_OFFSET(WsWeaponFX, beam, 0x108);
PON_OFFSET(WsWeaponFX, fireEmitters, 0xA8);
PON_OFFSET(WsWeaponFX, soundDelay, 0x11C);
PON_OFFSET(WsWeaponFX, shotSounds, 0x54);
PON_OFFSET(WsWeaponFX, stats, 0x128);

struct WsActor {
    u8 m_000[0x40];
    Mat4 matrix;                 // 0x040: rows 0-2 the axes (row 2, 0x60, forward), row 3 (0x70) the position
    WsActor* next;               // 0x080: the next actor of gamepointers +0x14C's list
    u8 m_084[0x88 - 0x84];
    u32 flags88;                 // 0x088: bit 23 picks the alternative recoil/animations, bit 24 a pending
                                 //        shot, bit 27 the flag of the shoot call
    u32 m_08C;                   // 0x08C: bit 11 keeps a bullet's first frame from calling 0x0015ED61
    s32 m_090;                   // 0x090: a grenade's fuse (it explodes when +0x94 reaches it)
    s32 m_094;                   // 0x094: -1 for a removed (dropped and faded) weapon
    f32 m_098;                   // 0x098: a dropped weapon's age in frames (-1 when removed)
    u8 m_09C[0xA0 - 0x9C];
    u32 m_0A0;                   // 0x0A0: bit 31 ignores the weapon's aim (+0x3E8) for a holder (0x0003175A)
    u8 m_0A4[0xCC - 0xA4];
    Vec3 pos;                    // 0x0CC
    Vec3 m_0D8;                  // 0x0D8: set to the position when dropped
    Vec3 m_0E4;                  // 0x0E4: moved along the forward axis by 0x0002E0F1
    u8 m_0F0[0x120 - 0xF0];
    Vec3 m_120;                  // 0x120: where a holder drops its weapons (SX3Player.h: position for distances)
    u8 m_12C[0x144 - 0x12C];
    WsClass* m_class;            // 0x144
    s32 type;                    // 0x148: the actor type (weapons 0xAE, 0xAF, 0x117, ...)
    s32 m_14C;                   // 0x14C: copied into a victim's AI +0x874 by a bullet (hypothesis: an id)
    u8 m_150[0x164 - 0x150];
    struct WsLocalVars* localVars;   // 0x164: "ActorLocalVar" (8 bytes, allocated by the script thunks)
    u8 m_168[0x16C - 0x168];
    WsBrain* brain;              // 0x16C
    u8 m_170[0x178 - 0x170];
    WsAI* ai;                    // 0x178
    u8 m_17C[0x1A0 - 0x17C];
    void* zone;                  // 0x1A0: the actor's zone (0x000110A9 returns the holder's)
    u8 m_1A4[0x1B0 - 0x1A4];
    struct WsHit* hit;           // 0x1B0: a projectile's last collision
    u8 colour[4];                // 0x1B4: RGBA; the mounted gun shows its heat in red
    u8 m_1B8[0x3C0 - 0x1B8];
    f32 m_3C0;                   // 0x3C0: health; a gun's ammo (WeaponStats.h)
    f32 m_3C4;                   // 0x3C4: the maximum of +0x3C0 (hypothesis)
    u8 m_3C8[0x3CA - 0x3C8];
    u8 m_3CA;
    u8 m_3CB_;
    s32 m_3CC;                   // 0x3CC: the damage of the last melee hit taken (0x0003230D)                    // 0x3CA: selects the effect pair of a body hit (0x0002E2A1)
    u8 m_3D0[0x3E0 - 0x3D0];
    struct WsAim* aim;           // 0x3E0: the player's aim (the charge gun moves its +0x0C to the target)
    u8 m_3E4[0x3E8 - 0x3E4];
    struct WsAim* m_3E8;         // 0x3E8: a weapon's aim (hypothesis)
    u8 m_3EC[0x3F4 - 0x3EC];
    WsActor* m_3F4;              // 0x3F4: a weapon's holder (0x0002E40B)
    WsActor* shooter;            // 0x3F8: a projectile's shooter (WeaponStats.h's m_owner)
    WsActor* m_3FC;              // 0x3FC: owner whose weapon state is used (0x0002E0BA)
    WsActor* m_400;              // 0x400: the actor hit (0x0002E2A1)
    u8 m_404[0x41C - 0x404];
    WsActor* leftWeapon;         // 0x41C (WeaponStats.h)
    WsActor* rightWeapon;        // 0x420
    u8 m_424[0x438 - 0x424];
    struct WsBulletInfo* bulletInfo;   // 0x438: "SX2BulletInfo" (WeaponStats.h's BulletFX)
    WsWeaponFX* weaponFX;        // 0x43C
    struct WsInventory* inventory;   // 0x440
    u8 m_444[0x458 - 0x444];
    f32 m_458;                   // 0x458: 1 for the mounted gun
    f32 m_45C;                   // 0x45C: a holder's +0x98 copied when its gun fires
    s32 kills;                   // 0x460: incremented for a grenade's shooter when it explodes (hypothesis)
    u8 m_464[0x498 - 0x464];
    u8 m_498;                    // 0x498: non-zero: a brain's target is told who shoots (0x0008D61F)
    u8 m_499[0x4C8 - 0x499];
    u32 miscFlags;               // 0x4C8: 0x100 = the holder's weapons do not decay (gameRimExeAI.h)
    u8 m_4CC[0x4E4 - 0x4CC];
    f32 soundDistanceScale;      // 0x4E4: RimSetSoundMinMaxDistanceMultiplier (gameRimExeAI.h)

    u8 IsPlayer_000AF083();
    x87 EyeHeight_0002276B();
    struct WsZone* GetZone_000110A9();
    WsWeaponFX* GetWeaponFX();
    s16* Reserve_0002B7FC();
    void Shoot_0002AE3B(s32 type, s32 flag, void* target);
    void AddGoo_0002B739(s32 goo);
    void Fire_0002B9C1(s32 type, s32 a2, Vec3* muzzle, Mat4* frame);
    void Hit_0002746D(WsActor* victim, f32 damage);
    u8 BrainFlag14();
    void AdvanceAlongForward(f32 frames);
    x87 Fn_0002E030(const Vec3* v);
    x87 Fn_00088979(Vec2 v);
    void SpawnEffect(void* a0, f32 a1, f32 a2, s32 a3);
    x87 Impulse(void* gp, f32 a1, f32 a2, f32 x, f32 y, f32 z);
    void Impulse2(void* gp, f32 a1, f32 a2, f32 x, f32 y, f32 z, s32 a6);
};
PON_OFFSET(WsActor, matrix, 0x40);
PON_OFFSET(WsActor, m_094, 0x94);
PON_OFFSET(WsActor, pos, 0xCC);
PON_OFFSET(WsActor, m_0E4, 0xE4);
PON_OFFSET(WsActor, m_class, 0x144);
PON_OFFSET(WsActor, brain, 0x16C);
PON_OFFSET(WsActor, ai, 0x178);
PON_OFFSET(WsActor, m_3CA, 0x3CA);
PON_OFFSET(WsActor, m_3F4, 0x3F4);
PON_OFFSET(WsActor, m_3FC, 0x3FC);
PON_OFFSET(WsActor, flags88, 0x88);
PON_OFFSET(WsActor, m_120, 0x120);
PON_OFFSET(WsActor, m_3C0, 0x3C0);
PON_OFFSET(WsActor, inventory, 0x440);
PON_OFFSET(WsActor, miscFlags, 0x4C8);
PON_OFFSET(WsActor, localVars, 0x164);
PON_OFFSET(WsActor, hit, 0x1B0);
PON_OFFSET(WsActor, leftWeapon, 0x41C);
PON_OFFSET(WsActor, weaponFX, 0x43C);

// The current viewport (SXCamera.h's SXViewport; these fields are not named there).
struct WsViewport {
    u8 m_000[0x288];
    struct WsViewCamera* m_288;  // 0x288: its +0x2D4 is a camera mode (6, 3, 4: a bullet's damage index 0)
    u8 m_28C[0x2B0 - 0x28C];
    f32 frameTime;               // 0x2B0: divided by 0x002EECA4 to give frames (hypothesis)
    u8 m_2B4[0x2C8 - 0x2B4];
    f32 m_2C8;                   // 0x2C8: scales actor sizes
    u8 m_2CC[0x4BC - 0x2CC];
    u8* m_4BC;                   // 0x4BC: +0x94 is the camera shake (hypothesis, 0x000A9FDA)
};
PON_OFFSET(WsViewport, m_2C8, 0x2C8);
extern WsViewport* g_wsViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_wsViewport_002EEC5C);
extern f32 g_wsFrameTime_002EECA4;   // 0.0 in the image (set at run time)
PON_REF(0x002EECA4, &g_wsFrameTime_002EECA4);

// A body-hit effects record of "BulletOnBodyEffects" (0x2C bytes, loaded by
// SX2Game.cpp's 0x0003FD5F): the class key and four pairs of particle effects.
struct WsBodyEffects {
    s32 key;                     // 0x00: actor class +0x44
    s32 pair[4][2];              // 0x04: effects (-1 = none) for hit kinds 0..3
    u8 m_24[0x2C - 0x24];
};
PON_SIZE(WsBodyEffects, 0x2C);

// ---- other translation units (names descriptive) --------------------------------------
PON_REF(0x000AF083, &WsActor::IsPlayer_000AF083);
PON_REF(0x000110A9, &WsActor::GetZone_000110A9);
PON_REF(0x00088979, &WsActor::Fn_00088979);
PON_REF(0x0002B7FC, &WsActor::Reserve_0002B7FC);    // MainScript.cpp: the reserve to use (refills from the right weapon)
PON_REF(0x0002AE3B, &WsActor::Shoot_0002AE3B);      // MainScript.cpp: "AI was trying to shoot his hide node"
// Physics_ActorImpulse (gameRimExeAI.h): x87 result.
x87 WS_ActorImpulse_0008CBAB(void* gp, WsActor* actor, f32 a, f32 b, Vec3 v1, s32 c, s32 d, Vec3 v2,
                             s32 e, s32 f);
PON_REF(0x0008CBAB, &WS_ActorImpulse_0008CBAB);
void WS_ActorImpulse2_0008C340(void* gp, WsActor* actor, f32 a, f32 b, Vec3 v1, Vec3 v2, s32 c);
PON_REF(0x0008C340, &WS_ActorImpulse2_0008C340);
void WS_Fn_000C3740(void* a0, WsActor* actor, f32 a1, f32 a2, s32 a3, f32 a4, s32 a5, s32 a6, s32 a7);
PON_REF(0x000C3740, &WS_Fn_000C3740);
// A stat of the brain's character table (cdecl; x87 in ST0; FlightFight.cpp's FlyStat).
x87 WS_BrainStat_00021E6B(WsBrain* brain, s32 index);
PON_REF(0x00021E6B, &WS_BrainStat_00021E6B);
// Starts a particle effect (AITutorialScript.cpp's Script_StartParticle).
s32 WS_StartParticle_0002B6B9(s32 effect, const Vec3* pos, s32 a3, const Mat4* m, u32 flags, void* zone,
                              s32* handle);
PON_REF(0x0002B6B9, &WS_StartParticle_0002B6B9);
// SX3Collide_Sweep with the four further zero words the callers here push.
SX3Collide* WS_Sweep_00047263(Vec3* start, Vec3* end, f32 radius, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8,
                              s32 a9, s32 a10, s32 a11, s32 a12, s32 a13);
PON_REF(0x00047263, &WS_Sweep_00047263);
PON_REF(0x00046D8A, &SX3Collide_GetDefault);

// ---- this file's globals ---------------------------------------------------------------
// GrenadeStats6.bin / WeaponStats16.bin tables (loaded by SX2Game.cpp's 0x0003FD5F).
PON_DATA(0x002EB710) static struct WsGrenadeStats* g_wsGrenadeStats_002EB710;
PON_DATA(0x002EB714) static WsWeaponStats* g_wsWeaponStats_002EB714;
PON_DATA(0x002EB724) static WsBodyEffects* s_bulletOnBodyEffects;   // SX2Game.cpp's name
PON_DATA(0x002EB728) static s32 s_bulletOnBodyEffectsCount;

// ==== helpers emitted with this file ===================================================
// Mat4::RotateVector returned by value (thiscall on the matrix, result pointer
// first, returned in EAX).
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr execute=0x00111D73
PON_FUNC(0x0002DFFA) Vec3* __thiscall Mat4_RotateVector_0002DFFA(const Mat4* m, Vec3* result, const Vec3* v) {
    Vec3 tmp;
    m->RotateVector(v, &tmp);
    result->x = tmp.x;
    result->y = tmp.y;
    result->z = tmp.z;
    return result;
}

// Passes v's (x, z) by value to 0x00088979 (thiscall on the actor).
// PON_TEST: conv=thiscall args=ptr ret=double execute=0x00113018
PON_FUNC(0x0002E030) x87 WsActor::Fn_0002E030(const Vec3* v) {
    return Fn_00088979(v->XZ());
}

// The largest +0x238 along the AI's master chain, starting from the end of its
// slave chain; scaled by the viewport's +0x2C8 unless the last AI's +0x5DB bit 2.
// PON_TEST: conv=thiscall args=ptr ret=float seeds=128 poke=0x002EEC5C:0x40F00000 poke=0x40F002C8:{0x3F000000|0x40400000}
// PON_TEST: poke=0x4F000784:{0|0x4F001100|0|0x4F001100} poke=0x4F001784:0 poke=0x4F001780:{0|0x4F002100|0}
// PON_TEST: poke=0x4F000780:{0|0x4F002100|0x4F002100} poke=0x4F002780:{0|0x4F003100} poke=0x4F003780:0
// PON_TEST: poke=0x4F000338:{0x3F800000|0x42C80000|0xC0000000} poke=0x4F001338:{0x40A00000|0x3F000000}
// PON_TEST: poke=0x4F002338:{0x41200000|0x3F000000|0x7FC00000} poke=0x4F003338:{0x42000000|0x3E800000}
// PON_TEST: poke=0x4F0006D8:{0|0x04000000|0xFB000000} poke=0x4F0026D8:{0|0x04000000} poke=0x4F0036D8:{0x04000000|0}
// PON_TEST: poke=0x4F0016D8:{0|0x04000000}
PON_FUNC(0x0002E04A) f32 WsAI::ChainMax238() {
    WsAI* ai = this;
    while (ai->slave != NULL)
        ai = ai->slave;
    f32 v = ai->m_238;
    if (ai->master != NULL) {
        do {
            ai = ai->master;
            if (ai->m_238 > v)
                v = ai->m_238;
        } while (ai->master != NULL);
    }
    if (!(ai->flags5DB & 4))
        v = g_wsViewport_002EEC5C->m_2C8 * v;
    return v;
}

// The actor's weapon state, else its owner's (+0x3FC), else NULL.
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F00053C:{0|0x12345678|0} poke=0x4F0004FC:{0x40800000|0|0x40800000}
// PON_TEST: poke=0x4080043C:{0|0x55555555}
PON_FUNC(0x0002E0BA) WsWeaponFX* WsActor::GetWeaponFX() {
    if (weaponFX != NULL)
        return weaponFX;
    if (m_3FC != NULL)
        return m_3FC->weaponFX;
    return NULL;
}

// Bit 14 of the brain's +0xB0 (false without a brain).
// PON_TEST: conv=thiscall args=ptr ret=bool poke=0x4F00026C:{0|0x40800000|0x40800000} poke=0x408000B0:{0x4000|0xFFFFBFFF|0xFFFFFFFF}
PON_FUNC(0x0002E0D8) u8 WsActor::BrainFlag14() {
    if (brain == NULL)
        return 0;
    return (u8)((brain->m_0B0 >> 14) & 1);
}

// +0xE4 += forward * (frameTime / g_frameTime * frames).
// PON_TEST: conv=thiscall args=float ret=void poke=0x002EEC5C:0x40F00000 poke=0x40F002B0:{0x3C888889|0x3D088889|0x40000000}
// PON_TEST: poke=0x002EECA4:{0x3C888889|0x3F800000|0x3A83126F} poke=0x4F000160:float poke=0x4F000164:float poke=0x4F000168:float
// PON_TEST: poke=0x4F0001E4:float poke=0x4F0001E8:float poke=0x4F0001EC:float
PON_FUNC(0x0002E0F1) void WsActor::AdvanceAlongForward(f32 frames) {
    f32 k = g_wsViewport_002EEC5C->frameTime / g_wsFrameTime_002EECA4 * frames;
    m_0E4.x = matrix.m[8] * k + m_0E4.x;
    m_0E4.y = matrix.m[9] * k + m_0E4.y;
    m_0E4.z = matrix.m[10] * k + m_0E4.z;
}

// Forwards to 0x000C3740 with the actor second and a2 / 6 (thiscall, 4 arguments).
// PON_TEST: conv=thiscall args=ptr,float,float,int ret=void
PON_FUNC(0x0002E154) void WsActor::SpawnEffect(void* a0, f32 a1, f32 a2, s32 a3) {
    WS_Fn_000C3740(a0, this, a1, a2, a3, a2 * 0.16666667f, 0, 0, 0);
}

// Physics_ActorImpulse on this actor with no first vector, -1 and the given
// vector; returns its x87 result.
// PON_TEST: conv=thiscall args=ptr,float,float,float,float,float ret=double
PON_FUNC(0x0002E191) x87 WsActor::Impulse(void* gp, f32 a1, f32 a2, f32 x, f32 y, f32 z) {
    Vec3 zero;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    Vec3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    return WS_ActorImpulse_0008CBAB(gp, this, a1, a2, zero, -1, 0, v, 0, 0);
}

// The second impulse function (0x0008C340) with no first vector.
// PON_TEST: conv=thiscall args=ptr,float,float,float,float,float,int ret=void
PON_FUNC(0x0002E1E7) void WsActor::Impulse2(void* gp, f32 a1, f32 a2, f32 x, f32 y, f32 z, s32 a6) {
    Vec3 zero;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    Vec3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    WS_ActorImpulse2_0008C340(gp, this, a1, a2, zero, v, a6);
}

// Stat 5 of the actor's character table times FightAI +0x6A, / 100 (x87).
// PON_TEST: args=ptr ret=double poke=0x40000278:0x40800000 poke=0x40800864:0x40900000
// PON_TEST: poke=0x40900068:{0|0x00FF0000|0x00050000|0x007F0000|0x00800000}
PON_FUNC(0x0002E237) x87 WS_Stat5Scaled(WsActor* actor) {
    x87 v = WS_BrainStat_00021E6B(actor->brain, 5);
    return v * (x87)(s32)actor->ai->fightAI->m_6A * (x87)0.0099999998f;
}

// Stat 4 times FightAI +0x68, / 100 (x87).
// PON_TEST: args=ptr ret=double poke=0x40000278:0x40800000 poke=0x40800864:0x40900000
// PON_TEST: poke=0x40900068:{0|0xFF|0x05|0x7F|0x80}
PON_FUNC(0x0002E26C) x87 WS_Stat4Scaled(WsActor* actor) {
    x87 v = WS_BrainStat_00021E6B(actor->brain, 4);
    return v * (x87)(s32)actor->ai->fightAI->m_68 * (x87)0.0099999998f;
}

// The body-hit particle pair of the hit actor (+0x400): looked up by its class
// key in "BulletOnBodyEffects" (the last matching record wins), the pair chosen
// by its +0x3CA (0 -> 1, 1 -> 0, 2..5 -> 3, 6..9 -> 2, else 0) and started at
// the bullet info's +0x3C (start) facing back along the bullet's forward axis.
// PON_FIXTURE bodyfx: poke=0x002EB724:0x40800000 poke=0x002EB728:{3|1|0|3|-1}
// PON_FIXTURE bodyfx: poke=0x40800000:{7|5|7} poke=0x4080002C:{5|7|9} poke=0x40800058:{9|7|5}
// PON_FIXTURE bodyfx: poke=0x40800004:{0x111|-1} poke=0x40800008:{-1|0x222} poke=0x40800030:{0x333|-1|0x12}
// PON_FIXTURE bodyfx: poke=0x40800034:{0x444|-1} poke=0x4080003C:{0x555|-1} poke=0x40800040:{-1|0x666}
// PON_FIXTURE bodyfx: poke=0x40800044:{0x777|-1} poke=0x40800048:{-1|0x888} poke=0x4080004C:{0x999|-1} poke=0x40800050:{-1|0xAAA}
// PON_FIXTURE bodyfx: poke=0x40800084:{0x10|-1} poke=0x40800088:{0x20|-1}
// PON_FIXTURE bodyfx: poke=0x40100500:0x40900000 poke=0x40900144:0x40A00000 poke=0x40A00044:{7|5|9|1}
// PON_FIXTURE bodyfx: poke=0x409003C8:{0|0x10000|0x20000|0x50000|0x60000|0x90000|0xA0000|0xFF0000}
// PON_FIXTURE bodyfx: poke=0x40100194:{0|-1|0|0} poke=0x40100160:float poke=0x40100164:float poke=0x40100168:float
// PON_TEST: args=ptr,ptr,ptr,{0x40300100|0x40300100|0} ret=int seeds=256 use=bodyfx execute=0x001138EA
// PON_TEST: deref=0x0002B6B9:3@0:12 deref=0x0002B6B9:3@0x10:12 deref=0x0002B6B9:3@0x20:12 deref=0x0002B6B9:3@0x30:12
PON_FUNC(0x0002E2A1) s32 WS_BodyHitEffects(void*, WsActor* actor, void*, struct WsBulletInfo* info, s32) {
    if (info == NULL)
        return 0;
    if (actor->m_094 == -1)
        return 0;
    Vec3 back;
    back.x = 0.0f - actor->matrix.m[8];
    back.y = 0.0f - actor->matrix.m[9];
    back.z = 0.0f - actor->matrix.m[10];
    Mat4 m;
    Mat4_FromDirection(&back, &m);
    const Vec3* pos = (const Vec3*)((u8*)info + 0x3C);   // WsBulletInfo::start
    m.m[12] = pos->x;
    m.m[13] = pos->y;
    m.m[14] = pos->z;
    s32 kind = 0;
    switch (actor->m_400->m_3CA) {
    case 0:
        kind = 1;
        break;
    case 1:
        kind = 0;
        break;
    case 2: case 3: case 4: case 5:
        kind = 3;
        break;
    case 6: case 7: case 8: case 9:
        kind = 2;
        break;
    }
    s32 found = -1;
    s32 count = s_bulletOnBodyEffectsCount;
    if (count <= 0)
        return 0;
    s32 key = actor->m_400->m_class->m_44;
    WsBodyEffects* table = s_bulletOnBodyEffects;
    for (s32 i = 0; i < count; i++) {
        if (key == table[i].key)
            found = i;
    }
    if (found == -1)
        return 0;
    s32* pair = table[found].pair[kind];
    s32 effect = pair[0];
    if (effect != -1)
        WS_StartParticle_0002B6B9(effect, pos, 0, &m, 0x8000000, actor->GetZone_000110A9(), NULL);
    effect = pair[1];
    if (effect != -1)
        WS_StartParticle_0002B6B9(effect, pos, 0, &m, 0x8000000, actor->GetZone_000110A9(), NULL);
    return 0;
}

// True when a sweep from the holder's hand (AI +0x760; without an AI the
// weapon's position minus the rotated offset) to the weapon's position plus the
// offset rotated by the weapon's matrix hits geometry; AI holders log it.
// PON_TEST: args=ptr,ptr ret=int seeds=96 execute=0x001116DA stub=0x00046D8A:0x40900000 poke=0x40900000:0 poke=0x409000BC:{0|1|0xFFFFFFFE|3}
// PON_TEST: poke=0x400004F4:0x40800000 poke=0x40800178:{0|0x40A00000} stub=0x000AF083:{0|1}
// PON_TEST: poke=0x40000170:float poke=0x40000174:float poke=0x40000178:float deref=0x00047263:0:12 deref=0x00047263:1:12
// PON_TEST: poke=0x40000140:float poke=0x40000144:float poke=0x40000148:float poke=0x40000150:float poke=0x40000154:float
// PON_TEST: poke=0x40000158:float poke=0x40000160:float poke=0x40000164:float poke=0x40000168:float poke=0x40100100:float poke=0x40100104:float poke=0x40100108:float
PON_FUNC(0x0002E40B) s32 WS_WeaponStuckInGeometry(WsActor* weapon, const Vec3* offset) {
    s32 stuck = 0;
    Vec3 rot;
    Mat4_RotateVector(offset, &rot, &weapon->matrix);
    Vec3 start;
    WsAI* ai = weapon->m_3F4->ai;
    if (ai != NULL) {
        start = ai->m_760;
    } else {
        start.x = weapon->matrix.m[12] - rot.x;
        start.y = weapon->matrix.m[13] - rot.y;
        start.z = weapon->matrix.m[14] - rot.z;
    }
    rot.x = weapon->matrix.m[12] + rot.x;
    rot.y = weapon->matrix.m[13] + rot.y;
    rot.z = weapon->matrix.m[14] + rot.z;
    WS_Sweep_00047263(&start, &rot, 0.0f, 0, 0, 0, 0, 0xF000, 0x20001000, 0, 0, 0, 0);
    if (SX3Collide_GetDefault()->flags & 1) {
        if (!weapon->m_3F4->IsPlayer_000AF083())
            RimTrace("AI weapon is stuck in geometry, ignoring shoot command\n");
        stuck = 1;
    }
    return stuck;
}

// A dropped weapon's age (fx +0x98, frames): at 0 the weapon's axes are reset to
// identity; after 240 frames they shrink by 0.95 per call, and at 300 the weapon
// is removed (+0x94 = -1, age -1). The age always grows by one frame's worth.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=96 poke=0x002EEC5C:0x40F00000 poke=0x40F002B0:{0x3C888889|0x40000000}
// PON_TEST: poke=0x002EECA4:{0x3C888889|0x3F800000} poke=0x40300198:{0|0x80000000|0x43700000|0x43700001|0x43960000|0x4395FFFF|0x7FC00000|0x447A0000|0xBF800000}
// PON_TEST: poke=0x40100140:float poke=0x40100144:float poke=0x40100154:float poke=0x4010016C:float poke=0x40100168:float
PON_FUNC(0x0002E512) s32 WS_DroppedWeaponAge(void*, WsActor* weapon, void*, WsWeaponFX* fx) {
    if (fx->m_98 == 0.0f) {
        f32* m = weapon->matrix.m;
        for (s32 i = 0; i < 12; i++)
            m[i] = 0.0f;
        m[0] = 1.0f;
        m[5] = 1.0f;
        m[10] = 1.0f;
    } else if (fx->m_98 > 240.0f) {
        f32* m = weapon->matrix.m;
        for (s32 i = 0; i < 12; i++)
            m[i] = m[i] * 0.95f;
        if (fx->m_98 >= 300.0f) {
            weapon->m_094 = -1;
            weapon->m_098 = -1.0f;
        }
    }
    fx->m_98 = g_wsViewport_002EEC5C->frameTime / g_wsFrameTime_002EECA4 + fx->m_98;
    return 0;
}

// Pad1_Rumble (Pad.h).
void WS_Pad1Rumble_0003A682(s32 motor, f32 strength, s32 frames, u8 fade, s32 slot);
PON_REF(0x0003A682, &WS_Pad1Rumble_0003A682);
// Starts animation `action` through the AI (cdecl; 0x0008000B(action, 1, flag, 1)).
u8 WS_PlayAction_000AC5A0(WsActor* actor, s32 action, s32 flag);
PON_REF(0x000AC5A0, &WS_PlayAction_000AC5A0);

// A weapon's shot: a pending shot (flags88 bit 24) calls the shoot function
// with the fx's shot type (flag 0 when the holder's agent has +0x0A bits 6/7 and
// flags88 bit 27; without bit 27 only types 0x18 / 0xBD shoot, at the origin),
// and the player's shots rumble pad 1. A holder with an AI then gets the
// weapon's recoil along the weapon's forward axis (+0x38C, or +0x3BC with
// flags88 bit 23). The pending bit is cleared.
// PON_FIXTURE shot: poke=0x40100188:{0x01000000|0|0x08000000|0x00800000|0x08800000|0x01800000} poke=0x401004F4:{0x40800000|0x40800000|0}
// PON_FIXTURE shot: poke=0x4080016C:{0x40900000|0|0x40900000} poke=0x4090005C:0x40A00000 poke=0x40A00008:{0x00C00000|0x00400000|0}
// PON_FIXTURE shot: poke=0x40300148:{0x0018|0x00BD|0x0017|0x12BD|0xFFFF} poke=0x40300228:0x40B00000
// PON_FIXTURE shot: poke=0x40B000E4:{1|5} poke=0x40B000E8:float poke=0x40B000EC:{30|0} poke=0x40B000F0:{0|1|0x100}
// PON_FIXTURE shot: stub=0x000AF083:{1|0|1} poke=0x40800178:{0x40C00000|0x40C00000|0} poke=0x40800144:0x40D00000 poke=0x40D00040:float
// PON_FIXTURE shot: poke=0x4010053C:0x40E00000 poke=0x40E00128:0x40B00000 poke=0x40B0005C:float poke=0x40B00060:float
// PON_FIXTURE shot: poke=0x40B00064:int poke=0x40B00068:int poke=0x40B0006C:float poke=0x40B00070:float poke=0x40B00074:int
// PON_FIXTURE shot: poke=0x40B00078:int poke=0x40100160:float poke=0x40100164:float poke=0x40100168:float
// PON_FIXTURE shot: poke=0x40C0038C:float poke=0x40C00390:float poke=0x40C00394:float poke=0x40C003BC:float poke=0x40C003C0:float
// PON_FIXTURE shot: poke=0x40C003C4:float deref=0x0002AE3B:2:12
// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=256 use=shot
PON_FUNC(0x0002E5DA) s32 WS_WeaponShot(void*, WsActor* weapon, void*, WsWeaponFX* fx, u8, u8, u8) {
    u32 flags = weapon->flags88;
    if (!(flags & 0x1000000)) {
        if (flags & 0x8000000) {
            WsActor* holder = weapon->m_3F4;
            if (holder != NULL && holder->brain != NULL && (holder->brain->agent->m_0A & 0xC0))
                weapon->Shoot_0002AE3B(fx->shotType, 0, fx);
            else
                weapon->Shoot_0002AE3B(fx->shotType, 1, fx);
        } else {
            s16 type = fx->shotType;
            if (type == 0x18 || type == 0xBD) {
                Vec3 origin;
                origin.y = 0.0f;
                origin.x = 0.0f;
                origin.z = 0.0f;
                weapon->Shoot_0002AE3B(type, 1, &origin);
            }
        }
        if (weapon->m_3F4 != NULL && weapon->m_3F4->IsPlayer_000AF083()) {
            WsWeaponStats* stats = fx->stats;
            WS_Pad1Rumble_0003A682(stats->rumbleMotor, stats->rumbleStrength, stats->rumbleFrames,
                                   stats->rumbleFade != 0, 0);
        }
    }
    WsActor* holder = weapon->m_3F4;
    if (holder != NULL && holder->ai != NULL) {
        f32* r = (weapon->flags88 & 0x800000) ? holder->ai->recoilAlt : holder->ai->recoil;
        f32 scale = holder->m_class->m_40;
        f32 k = weapon->weaponFX->stats->recoilPush * scale;
        r[0] = weapon->matrix.m[8] * k + r[0];
        r[1] = weapon->matrix.m[9] * k + r[1];
        r[2] = weapon->matrix.m[10] * k + r[2];
        f32 kick = weapon->weaponFX->stats->recoilKick * scale;
        r[4] = weapon->matrix.m[8] * kick;
        r[5] = weapon->matrix.m[9] * kick;
        r[6] = weapon->matrix.m[10] * kick;
        ((s32*)r)[10] = weapon->weaponFX->stats->m_64;
        ((s32*)r)[9] = weapon->weaponFX->stats->m_68;
        r[3] = weapon->weaponFX->stats->m_6C * scale;
        r[7] = weapon->weaponFX->stats->m_70 * scale;
        ((s32*)r)[11] = weapon->weaponFX->stats->m_74;
        ((s32*)r)[8] = weapon->weaponFX->stats->m_78;
    }
    weapon->flags88 &= ~0x1000000u;
    return 0;
}

// Muzzle effects: the fx's two muzzle effects at the muzzle (offset + the
// weapon's position, flags 0x48800000) and the hit effect (+0x4C, or +0x4E
// without `alt`) at the weapon's position plus `extra`, which gets the weapon's
// stats in its +0x1AC.
// PON_FIXTURE muzzle: poke=0x40300100:float poke=0x40300104:float poke=0x40300108:float
// PON_FIXTURE muzzle: poke=0x4030014C:{0x00220011|0xFFFF0033|0xFFFFFFFF|0x0044FFFF} poke=0x40300150:{0x55|0xFFFF|0x66}
// PON_FIXTURE muzzle: poke=0x4030015C:{0x00770000|0xFFFF0000} poke=0x40300228:0x40B00000
// PON_FIXTURE muzzle: poke=0x40100170:float poke=0x40100174:float poke=0x40100178:float
// PON_FIXTURE muzzle: stub=0x0002B6B9:{0x40C00000|0|0x40C00000} execute=0x0011012B deref=0x0002B6B9:1:12
// PON_TEST: args=ptr,ptr,ptr,ptr,{0|1|0x100},{0x40500100|0} ret=int seeds=128 use=muzzle
// PON_TEST: poke=0x40500100:float poke=0x40500104:float poke=0x40500108:float
PON_FUNC(0x0002E7FE) s32 WS_MuzzleEffects(void*, WsActor* weapon, void*, WsWeaponFX* fx, u8 alt, const Vec3* extra) {
    Vec3 muzzle;
    muzzle.x = fx->muzzle.x;
    muzzle.y = fx->muzzle.y;
    muzzle.z = fx->muzzle.z;
    Mat4 m(weapon->matrix);
    muzzle.x = muzzle.x + m.m[12];
    muzzle.y = muzzle.y + m.m[13];
    muzzle.z = muzzle.z + m.m[14];
    if (fx->effectMuzzle != -1)
        WS_StartParticle_0002B6B9(fx->effectMuzzle, &muzzle, 0, &weapon->matrix, 0x48800000,
                                  weapon->GetZone_000110A9(), NULL);
    if (fx->effectMuzzle2 != -1)
        WS_StartParticle_0002B6B9(fx->effectMuzzle2, &muzzle, 0, &weapon->matrix, 0x48800000,
                                  weapon->GetZone_000110A9(), NULL);
    Vec3 at;
    at.x = m.m[12];
    at.y = m.m[13];
    at.z = m.m[14];
    if (extra != NULL) {
        at.x = extra->x + m.m[12];
        at.y = extra->y + m.m[13];
        at.z = extra->z + m.m[14];
    }
    s16 effect = alt ? fx->effectHit : fx->effectHitAlt;
    if (effect != -1) {
        u8* emitter = (u8*)WS_StartParticle_0002B6B9(effect, &at, 0, &weapon->matrix, 0x8000000,
                                                     weapon->GetZone_000110A9(), NULL);
        if (emitter != NULL)
            *(WsWeaponStats**)(emitter + 0x1AC) = fx->stats;
    }
    return 0;
}

// Reload: an idle holder (AI not dead/held, no master or slave; weapon class not
// 1) with an empty reserve calls its AI's +0x5F0(9); otherwise it plays the
// reload animation 0x64D (0x64F with flags88 bit 23; class 0x11 without a
// paired left weapon: 0x64E).
// PON_FIXTURE reload: poke=0x401004F4:0x40800000 poke=0x40800178:0x40900000 poke=0x409005D4:{0|0|0x400|0x400000|0|0}
// PON_FIXTURE reload: poke=0x40900684:{0|0|0|0|1|0} poke=0x40900680:{0|0|0|0|0|1} poke=0x40100244:0x40A00000
// PON_FIXTURE reload: poke=0x40A00028:{0x11|0x11|2|1|0x11} stub=0x0002B7FC:0x40B00000 poke=0x40B00000:{0|1|0xFFFF|0x7FFF|0x8000}
// PON_FIXTURE reload: poke=0x409005F0:0x00123456 poke=0x40100188:{0|0x00800000|0xFF7FFFFF|0x00800000}
// PON_FIXTURE reload: poke=0x4080041C:{0x40C00000|0|0x40C00000} poke=0x40C0043C:0x40D00000 poke=0x40D00128:0x40E00000
// PON_FIXTURE reload: poke=0x40E000D4:{1|1|0}
// PON_TEST: args=ptr,ptr ret=int seeds=256 use=reload
PON_FUNC(0x0002E957) s32 WS_WeaponReload(void*, WsActor* weapon, void*) {
    WsAI* ai = weapon->m_3F4->ai;
    if (ai->flags5D4 & 0x400400)
        return 0;
    if (ai->slave != NULL || ai->master != NULL)
        return 0;
    if (weapon->m_class->category == 1)
        return 0;
    if (*weapon->Reserve_0002B7FC() <= 0) {
        WsAI* holderAI = weapon->m_3F4->ai;
        holderAI->m_5F0(9, holderAI, 0);
    } else if (weapon->m_class->category == 0x11) {
        WsActor* holder = weapon->m_3F4;
        s32 action;
        if (holder->leftWeapon != NULL && holder->leftWeapon->weaponFX->stats->m_D4 != 0)
            action = (weapon->flags88 & 0x800000) ? 0x64F : 0x64D;
        else
            action = 0x64E;
        WS_PlayAction_000AC5A0(holder, action, 1);
    } else {
        WS_PlayAction_000AC5A0(weapon->m_3F4, (weapon->flags88 & 0x800000) ? 0x64F : 0x64D, 1);
    }
    return 0;
}

// The holder's inventory (Inventory.h).
struct WsInventory {
    u8 RemoveItem_0003B4D0(WsActor* owner, WsActor* item, u8 reselect, u8 drop, u8 keepPair);
    WsActor* GetLastRemoved_0003B295(s32 hand);
    u8 ClearLastRemoved_0003B2B2(s32 hand);
};
PON_REF(0x0003B4D0, &WsInventory::RemoveItem_0003B4D0);
PON_REF(0x0003B295, &WsInventory::GetLastRemoved_0003B295);
PON_REF(0x0003B2B2, &WsInventory::ClearLastRemoved_0003B2B2);
PON_REF(0x00068257, &WsBody::Reset_00068257);
// Selects the holder's weapon in a hand after a drop (cdecl; hand 1 = left).
void WS_SelectHand_000B58D2(WsActor* holder, s32 hand);
PON_REF(0x000B58D2, &WS_SelectHand_000B58D2);
// Weapon type tests (WeaponStats.cpp).
u8 WS_IsType4A_0004968E(s32 type);
PON_REF(0x0004968E, &WS_IsType4A_0004968E);
u8 WS_IsGun_00049856(s32 type, s32 withPistols);
PON_REF(0x00049856, &WS_IsGun_00049856);
void WS_Fn_000ABDDA(WsActor* actor, s32 a2, s32 a3);
PON_REF(0x000ABDDA, &WS_Fn_000ABDDA);
// Called after the player dropped a weapon (no arguments; hypothesis: the HUD's weapon selector).
void WS_PlayerWeaponDropped_0013D21D();
PON_REF(0x0013D21D, &WS_PlayerWeaponDropped_0013D21D);

// "SUBROUTINE_WARG(HandleWeaponDrop)": takes a weapon flagged for dropping
// (flags88 bit 30) out of its holder's inventory and hand, empties it for some
// holders (brain +0x2D7 bit 1: ammo 0, age 300 so it vanishes), and places it at
// the holder's drop point raised by 75, at rest. Some weapon classes set the
// body's +0x2D6 bit 3. Clears flags88 bits 2 and 30.
// PON_FIXTURE drop: poke=0x401004F4:{0x40800000|0x40800000|0x40800000|0} poke=0x4010018B:{0x40|0x40|0x40|0} poke=0x4080008A:{0x02|0|0x02}
// PON_FIXTURE drop: poke=0x40800440:0x40900000 poke=0x4080041C:{0x40100100|0|0} poke=0x40800420:{0|0x40100100|0|0x40100100}
// PON_FIXTURE drop: poke=0x4080016C:0x40A00000 poke=0x40A002D4:{0x02000000|0|0xFD000000} poke=0x40100244:0x40B00000
// PON_FIXTURE drop: poke=0x40B0002C:{0x4A|8|0xA|0xB|0xC|0x11|0x12|0x16|0x17|0x1D|0x1E|0x1F|0x22|0x23|0x2E|0xB0|0x9|0xE} stub=0x0002B7FC:0x40C00000
// PON_FIXTURE drop: poke=0x4010053C:0x40D00000 poke=0x40800120:float poke=0x40800124:float poke=0x40800128:float
// PON_FIXTURE drop: stub=0x0003B295:{0x40100100|0|0x40100100|0} poke=0x4010026C:0x40E00000 execute=0x0002DFFA
// PON_FIXTURE drop: poke=0x40800040:float poke=0x40800044:float poke=0x40800050:float poke=0x40800060:float
// PON_TEST: args=ptr,0x40100100,ptr,ptr ret=int seeds=256 use=drop
PON_FUNC(0x0002EA47) s32 WS_HandleWeaponDrop(void*, WsActor* weapon, void*, WsWeaponFX* fx) {
    WsActor* holder = weapon->m_3F4;
    if (holder == NULL)
        return 0;
    if (!(weapon->flags88 & 0x40000000))
        return 0;
    u8 wasPlayer = 0;
    if (holder->flags88 & 0x20000)
        wasPlayer = 1;
    WsInventory* inventory = holder->inventory;
    inventory->RemoveItem_0003B4D0(holder, weapon, 1, 0, 1);
    holder = weapon->m_3F4;
    if (weapon == holder->leftWeapon) {
        WS_SelectHand_000B58D2(holder, 1);
    } else if (weapon == holder->rightWeapon) {
        WS_SelectHand_000B58D2(holder, 0);
    } else {
        RimTrace("Warning SUBROUTINE_WARG(HandleWeaponDrop) -- weapon being dropped is not the player's current weapon!\n");
        RimTrace("This may happen on weapon swap.\n");
    }
    if (weapon->m_3F4->brain->m_2D7 & 2) {
        weapon->m_3C0 = 0.0f;
        fx->m_98 = 300.0f;
        if (weapon->m_class->type != 0x4A) {
            *weapon->Reserve_0002B7FC() = 0;
            weapon->weaponFX->ammo = 0;
        }
    }
    weapon->matrix.SetIdentity();
    weapon->pos.x = weapon->m_3F4->m_120.x;
    weapon->pos.y = weapon->m_3F4->m_120.y;
    weapon->pos.z = weapon->m_3F4->m_120.z;
    Vec3 offset;
    offset.x = 0.0f;
    offset.y = 0.0f;
    offset.z = 0.0f;
    if (weapon == inventory->GetLastRemoved_0003B295(0))
        inventory->ClearLastRemoved_0003B2B2(0);
    else if (weapon == inventory->GetLastRemoved_0003B295(1))
        inventory->ClearLastRemoved_0003B2B2(1);
    Vec3 tmp;
    Vec3* rotated = Mat4_RotateVector_0002DFFA(&weapon->m_3F4->matrix, &tmp, &offset);
    offset.x = rotated->x;
    offset.y = rotated->y;
    offset.z = rotated->z;
    if (!WS_IsType4A_0004968E(weapon->m_class->type))
        WS_IsGun_00049856(weapon->m_class->type, 1);
    weapon->pos.x = weapon->pos.x + offset.x;
    offset.y = offset.y + 75.0f;
    weapon->pos.y = weapon->pos.y + offset.y;
    weapon->pos.z = weapon->pos.z + offset.z;
    weapon->m_0E4 = weapon->pos;
    weapon->m_0D8 = weapon->pos;
    weapon->matrix.m[12] = weapon->m_0E4.x;
    weapon->matrix.m[13] = weapon->m_0E4.y;
    weapon->matrix.m[14] = weapon->m_0E4.z;
    WsBody* body = (WsBody*)weapon->brain;
    body->Reset_00068257();
    body = (WsBody*)weapon->brain;
    body->m_54 = 0;
    ((WsBody*)weapon->brain)->m_48 = 1.0f;
    ((WsBody*)weapon->brain)->m_50 = 1.0f;
    WS_Fn_000ABDDA(weapon, 0, 0);
    ((WsBody*)weapon->brain)->m_2D6 &= 0xF7;
    switch (weapon->m_class->type) {
    case 0x08: case 0x0A: case 0x0B: case 0x0F: case 0x10: case 0x11: case 0x15: case 0x16:
    case 0x1D: case 0x1F: case 0x20: case 0x21: case 0x22: case 0x2E: case 0xB0:
        ((WsBody*)weapon->brain)->m_2D6 |= 8;
        break;
    }
    weapon->flags88 &= 0xBFFFFFFB;
    if (wasPlayer)
        WS_PlayerWeaponDropped_0013D21D();
    return 0;
}

// Stops a particle effect handle (MainScript.cpp; NULL handles are ignored).
void WS_StopEffect_0002B709(void* effect, s32 a2);
PON_REF(0x0002B709, &WS_StopEffect_0002B709);

// The state a script function gets (0x24 bytes in the caller's frame): only
// these fields are set by the script runners in this file.
struct WsScriptState {
    u8 m_00[0x10];
    WsBrain* brain;              // 0x10: the actor's +0x16C
    u8 m_14[0x1C - 0x14];
    s32 var0;                    // 0x1C: copies of the actor's two "ActorLocalVar" words
    s32 var1;                    // 0x20
};
PON_SIZE(WsScriptState, 0x24);

// The two words a script keeps per actor ("ActorLocalVar", allocated by the
// thunks at actor +0x164); the script runners are its methods.
struct WsLocalVars {
    s32 var0;
    s32 var1;
    s32 var2;                    // only in the 12- and 16-byte blocks of the bullet scripts
    s32 var3;                    // only in the 16-byte blocks: a rocket's damage (float bits)

    void RunGlow(GamePointers* gp, WsActor* actor);
    void RunDropped(GamePointers* gp, WsActor* actor);
    void RunDecayingBeam(GamePointers* gp, WsActor* actor);
    void RunDecaying(GamePointers* gp, WsActor* actor);
    void RunGlow2(GamePointers* gp, WsActor* actor);
    void RunIdle(GamePointers* gp, WsActor* actor);
    void RunPickupFlash(GamePointers* gp, WsActor* actor);
    void RunGun_00035CA8(GamePointers* gp, WsActor* actor);
    void RunGrenade_00033927(GamePointers* gp, WsActor* actor);
    void RunTurret_00036EF6(GamePointers* gp, WsActor* actor);
    void RunCharge_000365CA(GamePointers* gp, WsActor* actor);
    void RunRocket_00034B9A(GamePointers* gp, WsActor* actor);
    void RunRocket_000353C3(GamePointers* gp, WsActor* actor);
    void RunDetpack_00033E24(GamePointers* gp, WsActor* actor);
    void RunGrenade_00034342(GamePointers* gp, WsActor* actor);
    void RunGrenade_0003476E(GamePointers* gp, WsActor* actor);
    void RunBullet(GamePointers* gp, WsActor* actor);
    void RunGun_00035E13(GamePointers* gp, WsActor* actor);
    void RunGun_00035F90(GamePointers* gp, WsActor* actor);
    void RunGun_00036127(GamePointers* gp, WsActor* actor);
    void RunGun_000362BE(GamePointers* gp, WsActor* actor);
    void RunGun_0003643B(GamePointers* gp, WsActor* actor);
    void RunGun_00036C36(GamePointers* gp, WsActor* actor);
    void RunGun_00036D97(GamePointers* gp, WsActor* actor);
    void RunMelee_000328D7(GamePointers* gp, WsActor* actor);
    void RunMelee_0003294C(GamePointers* gp, WsActor* actor);
    void RunMelee_000329C1(GamePointers* gp, WsActor* actor);
    void RunMelee_00032A33(GamePointers* gp, WsActor* actor);
    void RunMelee_00032AA5(GamePointers* gp, WsActor* actor);
    void RunMelee_00032B1A(GamePointers* gp, WsActor* actor);
    void RunMelee_00032B8C(GamePointers* gp, WsActor* actor);
    void RunMelee_00032BFE(GamePointers* gp, WsActor* actor);
    void RunMelee_00032C73(GamePointers* gp, WsActor* actor);
    void RunMelee_00032CE5(GamePointers* gp, WsActor* actor);
    void RunMelee_00032D5A(GamePointers* gp, WsActor* actor);
    void RunMelee_00032DCF(GamePointers* gp, WsActor* actor);
    void RunMelee_00032E41(GamePointers* gp, WsActor* actor);
    void RunMelee_00032EB6(GamePointers* gp, WsActor* actor);
    void RunMelee_00032F2B(GamePointers* gp, WsActor* actor);
    void RunMelee_00032FA0(GamePointers* gp, WsActor* actor);
    void RunMelee_00033012(GamePointers* gp, WsActor* actor);
    void RunMelee_00033087(GamePointers* gp, WsActor* actor);
    void RunMelee_000330FC(GamePointers* gp, WsActor* actor);
    void RunMelee_00033171(GamePointers* gp, WsActor* actor);
    void RunMelee_000331E3(GamePointers* gp, WsActor* actor);
    void RunMelee_00033258(GamePointers* gp, WsActor* actor);
    void RunMelee_000332CD(GamePointers* gp, WsActor* actor);
    void RunMelee_00033342(GamePointers* gp, WsActor* actor);
    void RunMelee_000333B7(GamePointers* gp, WsActor* actor);
    void RunMelee_0003342C(GamePointers* gp, WsActor* actor);
    void RunMelee_000334A1(GamePointers* gp, WsActor* actor);
    void RunMelee_00033516(GamePointers* gp, WsActor* actor);
    void RunMelee_0003358B(GamePointers* gp, WsActor* actor);
    void RunMelee_00033600(GamePointers* gp, WsActor* actor);
    void RunMelee_00033675(GamePointers* gp, WsActor* actor);
    void RunMelee_000336EA(GamePointers* gp, WsActor* actor);
    void RunMelee_0003375C(GamePointers* gp, WsActor* actor);
    void RunMelee_000337CE(GamePointers* gp, WsActor* actor);
    void RunMelee_00033840(GamePointers* gp, WsActor* actor);
    void RunMelee_000338B5(GamePointers* gp, WsActor* actor);
    void RunMountedGun_00037354(GamePointers* gp, WsActor* actor);
};

static inline void WS_StartGlow(WsActor* weapon, s32 effect, s32 i) {
    WsWeaponFX* fx = weapon->GetWeaponFX();
    void* zone = weapon->GetZone_000110A9();
    WS_StartParticle_0002B6B9(effect, &weapon->pos, 0, NULL, 0x40800000, zone, (s32*)&fx->glow[i]);
}

// The glow of a weapon lying on the ground: six effects started once (by the
// weapon's type; level 5 load point 2 has its own), stopped (all twelve
// handles) when the weapon is picked up or removed.
// PON_FIXTURE glow: poke=0x40100194:{0|1|0|-1|0} stub=0x0002E0BA:0x40800000 poke=0x40800064:{0|0x12345678|0}
// PON_FIXTURE glow: poke=0x401004F4:{0|0|0x40900000|0} poke=0x40200110:0x40A00000 poke=0x40000220:{5|5|4|5} poke=0x40000224:{2|2|1}
// PON_FIXTURE glow: deref=0x0002B6B9:6:4 poke=0x40100248:{0xAE|0x117|0xAF|0xB0|0xB|0x21|0x22|0x23|0}
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=256 use=glow
PON_FUNC(0x0002ED5A) s32 WS_WeaponGlow(GamePointers* gp, WsActor* weapon, WsScriptState* state) {
    if ((weapon->m_094 == 0 || weapon->GetWeaponFX()->glow[0] == NULL) && weapon->m_3F4 == NULL) {
        *(u32*)&state->brain->m_2D4 = 0;
        if (gp->level == 5 && gp->loadpoint == 2) {
            WS_StartGlow(weapon, 0x1E32, 0);
            WS_StartGlow(weapon, 0x1E33, 1);
            WS_StartGlow(weapon, 0x1E34, 2);
            WS_StartGlow(weapon, 0x1E35, 3);
            WS_StartGlow(weapon, 0x1E36, 4);
            WS_StartGlow(weapon, 0x1E37, 5);
        } else {
            s32 type = weapon->type;
            if (type == 0xAE || type == 0x117) {
                WS_StartGlow(weapon, 0x17D0, 0);
                WS_StartGlow(weapon, 0x17D1, 1);
                WS_StartGlow(weapon, 0x17D2, 2);
                WS_StartGlow(weapon, 0x17D3, 3);
                WS_StartGlow(weapon, 0x17D4, 4);
                WS_StartGlow(weapon, 0x1DDB, 5);
            } else if (type == 0xAF) {
                WS_StartGlow(weapon, 0x17CB, 0);
                WS_StartGlow(weapon, 0x17CC, 1);
                WS_StartGlow(weapon, 0x17CD, 2);
                WS_StartGlow(weapon, 0x17CE, 3);
                WS_StartGlow(weapon, 0x17CF, 4);
                WS_StartGlow(weapon, 0x1DD2, 5);
            } else if (type == 0xB0 || type == 0xB || type == 0x21 || type == 0x22) {
                WS_StartGlow(weapon, 0x1589, 0);
                WS_StartGlow(weapon, 0x158A, 1);
                WS_StartGlow(weapon, 0x158B, 2);
                WS_StartGlow(weapon, 0x158C, 3);
                WS_StartGlow(weapon, 0x158D, 4);
                WS_StartGlow(weapon, 0x159E, 5);
            } else {
                WS_StartGlow(weapon, 0x164F, 0);
                WS_StartGlow(weapon, 0x1650, 1);
                WS_StartGlow(weapon, 0x1651, 2);
                WS_StartGlow(weapon, 0x1652, 3);
                WS_StartGlow(weapon, 0x1653, 4);
                WS_StartGlow(weapon, 0x1DDF, 5);
            }
        }
    }
    if (weapon->m_094 == -1 || weapon->m_3F4 != NULL) {
        for (s32 i = 0; i < 12; i++) {
            WS_StopEffect_0002B709(weapon->GetWeaponFX()->glow[i], 1);
            weapon->GetWeaponFX()->glow[i] = NULL;
        }
    }
    return 0;
}

// Script runner: a negative +0x94 is reset to 0 (age 0), otherwise the glow
// runs (the two local words are written back unchanged).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void seeds=96 poke=0x40100194:{5|0|-1|0x80000000|1} poke=0x40000104:{0|1}
// PON_TEST: poke=0x4F000100:int poke=0x4F000104:int poke=0x4010026C:0x40800000 deref=0x0002ED5A:2@0x10:4 deref=0x0002ED5A:2@0x1C:8
PON_FUNC(0x0002F2A6) void WsLocalVars::RunGlow(GamePointers* gp, WsActor* actor) {
    WsScriptState state;
    state.brain = actor->brain;
    s32 v0 = var0;
    s32 v1 = var1;
    state.var0 = v0;
    state.var1 = v1;
    s32 n = actor->m_094;
    if ((n > 0 && ((s32*)gp)[1] != 0) || n >= 0) {
        WS_WeaponGlow(gp, actor, &state);
        var0 = v0;
        var1 = v1;
    } else {
        actor->m_094 = 0;
        actor->m_098 = 0.0f;
    }
}

// Script runner of a dropped weapon: as RunGlow, plus the body's +0xB8 = 8 at
// +0x94 == 0, removal when flagged for dropping (flags88 bit 30), the drop
// handling (with the weapon's fx) and the glow.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void seeds=128 poke=0x40100194:{5|0|-1|0x80000000|1|0} poke=0x40000104:{0|1}
// PON_TEST: poke=0x4F000100:int poke=0x4F000104:int poke=0x4010026C:0x40800000 poke=0x4010018B:{0x40|0|0xBF}
// PON_TEST: stub=0x0002E0BA:{0x40900000|0x40A00000} deref=0x0002ED5A:2@0x10:4 deref=0x0002ED5A:2@0x1C:8
PON_FUNC(0x0002F30D) void WsLocalVars::RunDropped(GamePointers* gp, WsActor* actor) {
    WsScriptState state;
    WsBrain* brain = actor->brain;
    s32 v0 = var0;
    s32 v1 = var1;
    state.brain = brain;
    state.var0 = v0;
    state.var1 = v1;
    s32 n = actor->m_094;
    if ((n > 0 && ((s32*)gp)[1] != 0) || n >= 0) {
        if (actor->m_094 == 0)
            brain->m_0B8 = 8;
        if (actor->flags88 & 0x40000000) {
            actor->m_094 = -1;
            actor->m_098 = -1.0f;
        }
        WS_HandleWeaponDrop(gp, actor, &state, actor->GetWeaponFX());
        WS_WeaponGlow(gp, actor, &state);
        var0 = v0;
        var1 = v1;
    } else {
        actor->m_094 = 0;
        actor->m_098 = 0.0f;
    }
}

// Attaches a particle effect to a bone of the actor (gameRimExeAI.h's Actor_Fn_000AFC62).
void WS_AttachEffect_000AFC62(WsActor* actor, s32 effect, s32 bone, u8 on, void** handle);
PON_REF(0x000AFC62, &WS_AttachEffect_000AFC62);
// The player object (SX3Player.h).
struct WsPlayer {
    u8 m_00[0x7B];
    u8 m_7B;                     // 0x7B: non-zero after SlowActor (bullet time)

    u8 IsFlag94Set_00047DAB(s32 bit);
    void TurnActorToPoint7C_00047E57(WsActor* actor);
    void DeflectActor_00047F4D(WsActor* actor);
    void StopActorNear8C_000480A2(WsActor* actor);
    s32 IsPlayerFlag5D5_00048399();
    void SlowActor_00048C94(WsActor* actor, f32 unused);
};
PON_REF(0x00047DAB, &WsPlayer::IsFlag94Set_00047DAB);
extern WsPlayer* g_wsPlayer_002CF220;
PON_REF(0x002CF220, &g_wsPlayer_002CF220);

static inline void WS_AttachGlow(WsActor* weapon, s32 effect, s32 i) {
    WS_AttachEffect_000AFC62(weapon, effect, 0x22, 1, &weapon->GetWeaponFX()->glow[i]);
}

// A decaying weapon: when its +0x3C0 is used up (not while the holder's AI is
// linked or busy) the weapon dissolves (ten effects of its grenade-stats record
// at its position) and is flagged for dropping; the drop handling runs; a held
// weapon with a pending shot (flags88 bit 22, not bit 2) loses stats +0xC4 unless
// the holder has miscFlags 0x100 or is the player with player flag 0x2B; class
// 0x17-0x19 weapons on the ground get a four-effect glow on bone 0x22; the glow
// stops when the weapon is held or removed.
// PON_FIXTURE decay: poke=0x401004C0:{0|0x3F800000|0x80000000|0x7FC00000|0xBF800000|0} poke=0x4010053C:{0x40800000|0x40800000|0}
// PON_FIXTURE decay: poke=0x401004F4:{0|0x40900000|0x40900000|0} poke=0x40900178:{0x40A00000|0|0x40A00000} poke=0x40A00684:{0|0|1}
// PON_FIXTURE decay: poke=0x40A00680:{0|0|0|1} poke=0x40A006D4:{0|0x40B00000|0x40B00000} poke=0x40B00060:{0|1}
// PON_FIXTURE decay: poke=0x4080012C:{0x40C00000|0} poke=0x40C00068:int poke=0x40C0008C:int stub=0x0002E0BA:0x40D00000
// PON_FIXTURE decay: poke=0x40D00128:0x40E00000 poke=0x40E000C4:float poke=0x40E000B4:{0x42C40000|0x42C60000|0x43460000|0x43470000|0x7FC00000|0x43480000}
// PON_FIXTURE decay: poke=0x40100194:{1|0|-1|5} poke=0x40100188:{0x00400000|0|0x00400004|0xFFFFFFFB} poke=0x409004C8:{0|0x100|0}
// PON_FIXTURE decay: stub=0x000AF083:{0|1|1|1|0} stub=0x00047DAB:{0|1} poke=0x40D00064:{0|0x77}
// PON_FIXTURE decay: poke=0x40100244:0x40F00000 poke=0x40F00028:{0x17|0x18|0x19|0x1A|0x16} poke=0x40000220:{5|5|4} poke=0x40000224:{2|1}
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=400 use=decay
PON_FUNC(0x0002F3C1) s32 WS_DecayingWeapon(GamePointers* gp, WsActor* weapon, WsScriptState* state) {
    if (weapon->m_3C0 <= 0.0f) {
        weapon->weaponFX->reserve = 0;
        weapon->weaponFX->ammo = 0;
        WsActor* holder = weapon->m_3F4;
        u8 ok = 1;
        if (holder != NULL && holder->ai != NULL) {
            WsAI* ai = holder->ai;
            if (ai->slave != NULL || ai->master != NULL)
                ok = 0;
            if (ai->animState != NULL && ai->animState->m_60 != 0)
                ok = 0;
            if (ok != 1)
                goto drop;
        }
        WsWeaponFX* fx = weapon->weaponFX;
        if (fx != NULL && fx->grenadeStats != NULL) {
            WsGrenadeStats* gs = fx->grenadeStats;
            Vec3 at;
            at.x = weapon->matrix.m[12];
            at.y = weapon->matrix.m[13];
            at.z = weapon->matrix.m[14];
            for (s32 i = 0; i < 10; i++)
                WS_StartParticle_0002B6B9(gs->dissolve[i], &at, 0, NULL, 0, weapon->GetZone_000110A9(), NULL);
        }
        weapon->m_094 = -1;
        weapon->m_098 = -1.0f;
        weapon->flags88 |= 0x40000000;
    }
drop:
    WS_HandleWeaponDrop(gp, weapon, state, weapon->GetWeaponFX());
    if (weapon->m_094 > 0) {
        WsActor* holder = weapon->m_3F4;
        if (holder != NULL) {
            u32 flags = weapon->flags88;
            if (!(flags & 4) && (flags & 0x400000)) {
                if (!(holder->miscFlags & 0x100)) {
                    if (!holder->IsPlayer_000AF083() ||
                        (weapon->m_3F4->IsPlayer_000AF083() && !g_wsPlayer_002CF220->IsFlag94Set_00047DAB(0x2B)))
                        weapon->m_3C0 = weapon->m_3C0 - weapon->GetWeaponFX()->stats->decay;
                }
                weapon->flags88 &= ~0x400000u;
            }
        }
    }
    if ((weapon->m_094 == 0 || weapon->GetWeaponFX()->glow[0] == NULL) && weapon->m_3F4 == NULL) {
        s32 category = weapon->m_class->category;
        if (category == 0x17 || category == 0x18 || category == 0x19) {
            if (gp->level == 5 && gp->loadpoint == 2) {
                WS_AttachGlow(weapon, 0x1E2C, 0);
                WS_AttachGlow(weapon, 0x1E2D, 1);
                WS_AttachGlow(weapon, 0x1E2E, 2);
                WS_AttachGlow(weapon, 0x1E31, 3);
            } else if (99.0f > weapon->GetWeaponFX()->stats->m_B4) {
                WS_AttachGlow(weapon, 0x1D6F, 0);
                WS_AttachGlow(weapon, 0x1D70, 1);
                WS_AttachGlow(weapon, 0x1D71, 2);
                WS_AttachGlow(weapon, 0x1D74, 3);
            } else if (199.0f > weapon->GetWeaponFX()->stats->m_B4) {
                WS_AttachGlow(weapon, 0x1D69, 0);
                WS_AttachGlow(weapon, 0x1D6A, 1);
                WS_AttachGlow(weapon, 0x1D6B, 2);
                WS_AttachGlow(weapon, 0x1D6E, 3);
            } else {
                WS_AttachGlow(weapon, 0x1D62, 0);
                WS_AttachGlow(weapon, 0x1D63, 1);
                WS_AttachGlow(weapon, 0x1D64, 2);
                WS_AttachGlow(weapon, 0x1D67, 3);
            }
        }
    }
    if (weapon->m_094 == -1 || weapon->m_3F4 != NULL) {
        for (s32 i = 0; i < 12; i++) {
            WS_StopEffect_0002B709(weapon->GetWeaponFX()->glow[i], 1);
            weapon->GetWeaponFX()->glow[i] = NULL;
        }
    }
    return 0;
}

// A particle emitter (SoGlo ParticleEffect.h's PfxEmitter).
struct WsEmitter {
    void Stop_0013054B(s32 force);
    void SetSector_00130511(void* zone);
};
PON_REF(0x0013054B, &WsEmitter::Stop_0013054B);
PON_REF(0x00130511, &WsEmitter::SetSector_00130511);

// The decaying weapon with three beam effects on bone 0x24 (0x133F, 0x1340,
// 0x1343) that are stopped while flags88 bit 2 is set.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void seeds=128 poke=0x40100194:{5|0|-1|0x80000000|1|0} poke=0x40000104:{0|1}
// PON_TEST: poke=0x4F000100:int poke=0x4F000104:int poke=0x4010026C:0x40800000 poke=0x40100188:{4|0|0xFFFFFFFB|0xFFFFFFFF}
// PON_TEST: stub=0x0002E0BA:{0x40900000|0x40900000|0x40A00000} poke=0x40900208:{0|0x40B00000} poke=0x4090020C:{0x40B10000|0}
// PON_TEST: poke=0x40900210:{0|0x40B20000|0x40B20000} poke=0x40A00208:{0x40B30000|0} poke=0x40A0020C:{0|0x40B40000} poke=0x40A00210:{0x40B50000|0}
// PON_TEST: deref=0x0002F3C1:2@0x1C:8
PON_FUNC(0x0002F8D1) void WsLocalVars::RunDecayingBeam(GamePointers* gp, WsActor* actor) {
    WsScriptState state;
    state.var0 = var0;
    state.var1 = var1;
    WsBrain* brain = actor->brain;
    s32 n = actor->m_094;
    if (!((n > 0 && ((s32*)gp)[1] != 0) || n >= 0)) {
        actor->m_094 = 0;
        actor->m_098 = 0.0f;
        return;
    }
    if (actor->m_094 == 0)
        brain->m_0B8 = 8;
    WS_DecayingWeapon(gp, actor, &state);
    WsWeaponFX* fx = actor->GetWeaponFX();
    if (actor->flags88 & 4) {
        if (fx->beam[0] != NULL) {
            actor->GetWeaponFX()->beam[0]->Stop_0013054B(1);
            actor->GetWeaponFX()->beam[0] = NULL;
        }
        if (actor->GetWeaponFX()->beam[1] != NULL) {
            actor->GetWeaponFX()->beam[1]->Stop_0013054B(1);
            actor->GetWeaponFX()->beam[1] = NULL;
        }
        if (actor->GetWeaponFX()->beam[2] != NULL) {
            actor->GetWeaponFX()->beam[2]->Stop_0013054B(1);
            actor->GetWeaponFX()->beam[2] = NULL;
        }
    } else {
        if (fx->beam[0] == NULL)
            WS_AttachEffect_000AFC62(actor, 0x133F, 0x24, 1, (void**)&actor->GetWeaponFX()->beam[0]);
        if (actor->GetWeaponFX()->beam[1] == NULL)
            WS_AttachEffect_000AFC62(actor, 0x1340, 0x24, 1, (void**)&actor->GetWeaponFX()->beam[1]);
        if (actor->GetWeaponFX()->beam[2] == NULL)
            WS_AttachEffect_000AFC62(actor, 0x1343, 0x24, 1, (void**)&actor->GetWeaponFX()->beam[2]);
    }
    var0 = state.var0;
    var1 = state.var1;
}

// Runner of the plain decaying weapon.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void seeds=96 poke=0x40100194:{5|0|-1|0x80000000|1} poke=0x40000104:{0|1}
// PON_TEST: poke=0x4F000100:int poke=0x4F000104:int poke=0x4010026C:0x40800000
PON_FUNC(0x0002FA79) void WsLocalVars::RunDecaying(GamePointers* gp, WsActor* actor) {
    WsScriptState state;
    s32 v0 = var0;
    s32 v1 = var1;
    s32 n = actor->m_094;
    if ((n > 0 && ((s32*)gp)[1] != 0) || n >= 0) {
        if (actor->m_094 == 0)
            actor->brain->m_0B8 = 8;
        WS_DecayingWeapon(gp, actor, &state);
        var0 = v0;
        var1 = v1;
    } else {
        actor->m_094 = 0;
        actor->m_098 = 0.0f;
    }
}

// Another ground glow (seven effects, no type cases).
// PON_FIXTURE glow2: poke=0x40100194:{0|1|0|-1|0} stub=0x0002E0BA:0x40800000 poke=0x40800064:{0|0x12345678|0}
// PON_FIXTURE glow2: poke=0x401004F4:{0|0|0x40900000|0} poke=0x40200110:0x40A00000 deref=0x0002B6B9:6:4
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=128 use=glow2
PON_FUNC(0x0002FAEA) s32 WS_WeaponGlow2(GamePointers*, WsActor* weapon, WsScriptState* state) {
    if ((weapon->m_094 == 0 || weapon->GetWeaponFX()->glow[0] == NULL) && weapon->m_3F4 == NULL) {
        *(u32*)&state->brain->m_2D4 = 0;
        WS_StartGlow(weapon, 0x1EAD, 0);
        WS_StartGlow(weapon, 0x1EBF, 1);
        WS_StartGlow(weapon, 0x1EC0, 2);
        WS_StartGlow(weapon, 0x1EC1, 3);
        WS_StartGlow(weapon, 0x1EC2, 4);
        WS_StartGlow(weapon, 0x1EC3, 5);
        WS_StartGlow(weapon, 0x1EC5, 6);
    }
    if (weapon->m_094 == -1 || weapon->m_3F4 != NULL) {
        for (s32 i = 0; i < 12; i++) {
            WS_StopEffect_0002B709(weapon->GetWeaponFX()->glow[i], 1);
            weapon->GetWeaponFX()->glow[i] = NULL;
        }
    }
    return 0;
}

// Runner of the second glow.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void seeds=96 poke=0x40100194:{5|0|-1|0x80000000|1} poke=0x40000104:{0|1}
// PON_TEST: poke=0x4F000100:int poke=0x4F000104:int poke=0x4010026C:0x40800000 deref=0x0002FAEA:2@0x10:4 deref=0x0002FAEA:2@0x1C:8
PON_FUNC(0x0002FC6F) void WsLocalVars::RunGlow2(GamePointers* gp, WsActor* actor) {
    WsScriptState state;
    state.brain = actor->brain;
    s32 v0 = var0;
    s32 v1 = var1;
    state.var0 = v0;
    state.var1 = v1;
    s32 n = actor->m_094;
    if ((n > 0 && ((s32*)gp)[1] != 0) || n >= 0) {
        if (actor->m_094 == 0)
            state.brain->m_0B8 = 8;
        WS_WeaponGlow2(gp, actor, &state);
        var0 = v0;
        var1 = v1;
    } else {
        actor->m_094 = 0;
        actor->m_098 = 0.0f;
    }
}

// "SX2BulletInfo" at a projectile's +0x438 (WeaponStats.h's BulletFX; size in 0x00033E24).
struct WsBulletInfo {
    WsBulletInfo() {
        m_68 = 0;
        m_6C = 0;
    }
    void* trail;                 // 0x00: a grenade's trail effect (0x741)
    void* trail2;                // 0x04: a rocket's second trail effect
    struct WsEmitter* m_08;      // 0x08, 0x0C: effects that follow a bullet (stopped without force)
    struct WsEmitter* m_0C;
    s32 sound;                   // 0x10: a bullet's sound handle (-1 = none)
    f32 m_14;                    // 0x14: stats +0x3C minus a random part (0x00035BAC): a bullet's speed
    s32 m_18;                    // 0x18: stats +0x40: a bullet's range (read as unsigned)
    f32 damage[3];               // 0x1C: from the weapon's stats by the shooter
    s16 sounds[4];               // 0x28: by the projectile type (+0x34; hypothesis: hit sounds)
    s16 m_30;                    // 0x30, 0x32: the fx's +0x0C / +0x0E
    s16 m_32;
    s16 type;                    // 0x34: projectile type
    s16 m_36;                    // 0x36: the shooter's agent +0x98
    u8 m_38[0x3C - 0x38];
    Vec3 start;                  // 0x3C: where a grenade was thrown from
    u8 m_48[0x60 - 0x48];
    u8 m_60;                     // 0x60: bit 3: a grenade that does not explode (hypothesis: a dud); 0xC tested by 0x000B3285
    u8 m_61;
    s16 m_62;                    // 0x62: min(stats limit, damage) as a short
    s32 m_64;                    // 0x64: stats +0xA4: a bullet's damage loss per unit of distance (float)
    s32 m_68;                    // 0x68, 0x6C: cleared by the constructor; +0x68 points to a float at +0x10
                                 //             that can raise a bullet's near distance (0x0003071E)
    s32 m_6C;
    u8 m_70[0x74 - 0x70];
};
PON_SIZE(WsBulletInfo, 0x74);
PON_OFFSET(WsBulletInfo, m_62, 0x62);

struct WsDamageClass {
    s32 type;                    // actor type of the shooter (-1 ends the table)
    s32 cls;                     // 0..6: which damage of the weapon's stats applies
};
// "BulletDamageTable" (this file's .data).
PON_DATA(0x002CD998) static WsDamageClass s_bulletDamageTable[61] = {
    {0x2C, 0}, {0x0, 1}, {0x2F, 1}, {0x34, 5}, {0xB8, 4}, {0x7B, 5}, {0x35, 2}, {0x91, 2}, {0x92, 2},
    {0x38, 3}, {0x39, 3}, {0x3B, 1}, {0x3D, 5}, {0x5, 0}, {0x4E, 5}, {0x50, 0}, {0x51, 5}, {0x75, 5},
    {0x52, 6}, {0x64, 6}, {0x11F, 6}, {0x9C, 6}, {0x99, 6}, {0x9A, 6}, {0x53, 4}, {0x19, 4}, {0x1A, 4},
    {0x56, 4}, {0x62, 4}, {0x63, 4}, {0x57, 0}, {0x58, 0}, {0x59, 0}, {0x5A, 0}, {0x5B, 0}, {0x85, 0},
    {0x5C, 4}, {0x43, 1}, {0x4B, 0}, {0x82, 0}, {0x9F, 0}, {0xAD, 0}, {0x76, 1}, {0x72, 0}, {0x79, 0},
    {0x7C, 0}, {0x7D, 0}, {0xA5, 0}, {0xA6, 0}, {0xA7, 0}, {0x3E, 4}, {0x87, 4}, {0x55, 4}, {0xA0, 4},
    {0xD2, 4}, {0xD3, 4}, {0x89, 4}, {0x8D, 4}, {0xD4, 4}, {0xB7, 5}, {-1, -1},
};

static inline void WS_SetBulletSounds(WsBulletInfo* info, s16 a, s16 b, s16 c, s16 d) {
    info->sounds[0] = a;
    info->sounds[1] = b;
    info->sounds[2] = c;
    info->sounds[3] = d;
}

// Fills a projectile's bullet info from its weapon: damage (the player's from
// stats +0x48/+0x4C, others' by the shooter's class in "BulletDamageTable",
// stats +0x4C when the class is missing), the +0x62 limit, sounds by projectile
// type ("BULLET INFO NOT VALID" for unknown types) and the shooter's agent +0x98.
// PON_FIXTURE binfo: stub=0x0002E0BA:0x40800100 poke=0x40800228:0x40900000 poke=0x40100538:0x40A00100
// PON_FIXTURE binfo: poke=0x401004F8:{0x40B00100|0x40B00100|0x40C00100} poke=0x002EEC54:0x40D00000 poke=0x40D00144:{0x40C00100|0}
// PON_FIXTURE binfo: poke=0x40B00248:{0x2C|0x0|0x5C|0xB7|0x52|0x91|0x38|0x34|0x3B|0x1234|-1} poke=0x40C00248:0x2F
// PON_FIXTURE binfo: poke=0x40900048:float poke=0x4090004C:float poke=0x40900088:int poke=0x4090008C:int poke=0x40900090:int
// PON_FIXTURE binfo: poke=0x40900094:int poke=0x40900098:int poke=0x4090009C:int poke=0x409000A0:int poke=0x409000A4:int
// PON_FIXTURE binfo: poke=0x409000A8:{5|1000|-3|0x12345} poke=0x409000AC:{5|1000|-3|0x12345} poke=0x40A00134:{0x2D|0x2B|6|9|0x29|0x2A|0x2C|0x2E|0xB2|0xB7|0xBB|0x170|0x171|0xFFFF|0x8006}
// PON_FIXTURE binfo: poke=0x4080010C:{0x12345678|0x8000FFFF} poke=0x40B0026C:0x40E00000 poke=0x40C0026C:0x40E00000 poke=0x40E0005C:0x40F00000
// PON_FIXTURE binfo: poke=0x40100244:0x41000000 poke=0x40F00098:int
// PON_TEST: args=ptr,ptr ret=int seeds=400 use=binfo
PON_FUNC(0x0002FCEC) s32 WS_SetupBulletInfo(void*, WsActor* bullet, WsScriptState*) {
    WsWeaponFX* fx = bullet->GetWeaponFX();
    WsBulletInfo* info = bullet->bulletInfo;
    WsActor* shooter = bullet->shooter;
    s16 limited;
    if (shooter == (WsActor*)g_gamePointers->playerActor) {
        *(s32*)&info->damage[0] = fx->stats->m_48;
        *(s32*)&info->damage[1] = fx->stats->m_48;
        *(s32*)&info->damage[2] = fx->stats->m_4C;
        if ((f32)fx->stats->m_A8 > info->damage[1])
            limited = (s16)(s32)info->damage[1];
        else
            limited = (s16)fx->stats->m_A8;
    } else {
        s32 cls = -1;
        for (s32 i = 0; s_bulletDamageTable[i].type != -1; i++) {
            if (s_bulletDamageTable[i].type == shooter->type) {
                cls = s_bulletDamageTable[i].cls;
                break;
            }
        }
        if (cls == -1) {
            RimTrace("Did Not Find ActorClass in BulletDamageTable %i\n", shooter->type);
            *(s32*)&info->damage[0] = fx->stats->m_4C;
            *(s32*)&info->damage[1] = fx->stats->m_4C;
            *(s32*)&info->damage[2] = fx->stats->m_4C;
        }
        switch (cls) {
        case 0:
            info->damage[0] = (f32)fx->stats->damage0;
            info->damage[1] = (f32)fx->stats->damage0;
            info->damage[2] = (f32)fx->stats->damage0;
            break;
        case 1:
            info->damage[0] = (f32)fx->stats->damage1;
            info->damage[1] = (f32)fx->stats->damage1;
            info->damage[2] = (f32)fx->stats->damage1;
            break;
        case 2:
            info->damage[0] = (f32)fx->stats->damage2;
            info->damage[1] = (f32)fx->stats->damage2;
            info->damage[2] = (f32)fx->stats->damage2;
            break;
        case 3:
            info->damage[0] = (f32)fx->stats->damage3;
            info->damage[1] = (f32)fx->stats->damage3;
            info->damage[2] = (f32)fx->stats->damage3;
            break;
        case 4:
            info->damage[0] = (f32)fx->stats->damage4;
            info->damage[1] = (f32)fx->stats->damage4;
            info->damage[2] = (f32)fx->stats->damage4;
            break;
        case 5:
            info->damage[0] = (f32)fx->stats->damage5;
            info->damage[1] = (f32)fx->stats->damage5;
            info->damage[2] = (f32)fx->stats->damage5;
            break;
        case 6:
            info->damage[0] = (f32)fx->stats->damage6;
            info->damage[1] = (f32)fx->stats->damage6;
            info->damage[2] = (f32)fx->stats->damage6;
            break;
        }
        if ((f32)fx->stats->m_AC > info->damage[2])
            limited = (s16)(s32)info->damage[2];
        else
            limited = (s16)fx->stats->m_AC;
    }
    info->m_62 = limited;
    info->m_64 = fx->stats->m_A4;
    switch (info->type) {
    case 0x2B:
    case 0x2D:
        WS_SetBulletSounds(info, 0x868, 0x868, 0xC97, 0x3FA1);
        break;
    case 0x29:
        WS_SetBulletSounds(info, 0x367, 0x3FA3, 0x3FA6, 0x3FA7);
        break;
    case 0x06:
    case 0x09:
    case 0x171:
        WS_SetBulletSounds(info, 0x867, 0x3FA2, 0x3FA4, 0x3FA5);
        break;
    case 0x2A:
    case 0x170:
        info->sounds[0] = 0x867;
        info->sounds[1] = 0x3FA2;
        info->sounds[2] = 0x3FA4;
        info->sounds[3] = bullet->shooter == (WsActor*)g_gamePointers->playerActor ? 0x3FB7 : 0x3FA4;
        break;
    case 0xBB:
        WS_SetBulletSounds(info, 0x63B, 0x63B, 0x63B, 0x63B);
        break;
    case 0xB7:
        WS_SetBulletSounds(info, 0x867, 0x867, 0x867, 0x867);
        break;
    case 0xB2:
        WS_SetBulletSounds(info, 0x306D, 0x306D, 0x306D, 0x306D);
        break;
    default:
        WS_SetBulletSounds(info, 0x367, 0x3FA3, 0x3FA6, 0x3FA7);
        RimTrace("**** %s BULLET INFO NOT VALID, USING DEFAULTS TELL TONY!", bullet->m_class->name);
        break;
    }
    info->m_30 = fx->m_0C;
    info->m_32 = fx->m_0E;
    info->m_36 = -1;
    info->m_36 = bullet->shooter->brain->agent->m_98;
    return 0;
}

// Runner that only resets a negative +0x94 (no script body).
// PON_TEST: conv=thiscall args=ptr,{0x40100100|0x40100100|0x40100100|0} ret=void seeds=96 poke=0x40100194:{5|0|-1|0x80000000|1} poke=0x40000104:{0|1|1}
PON_FUNC(0x00030132) void WsLocalVars::RunIdle(GamePointers* gp, WsActor* actor) {
    if ((actor == NULL || actor->m_094 > 0) && ((s32*)gp)[1] != 0)
        return;
    if (actor->m_094 >= 0)
        return;
    actor->m_094 = 0;
    actor->m_098 = 0.0f;
}

// Runner: a weapon with flags88 bit 7 gets four flash effects (0x1CCE, 0x1CCF,
// 0x1CD0, 0x1D87) at its position (bit cleared), then the drop handling.
// PON_TEST: conv=thiscall args=ptr,{0x40100100|0x40100100|0x40100100|0} ret=void seeds=128 poke=0x40100194:{5|0|-1|0x80000000|1}
// PON_TEST: poke=0x40000104:{0|1|1} poke=0x4F000100:int poke=0x4F000104:int poke=0x40100188:{0x80|0|0xFFFFFFFF|0x7F}
// PON_TEST: poke=0x40100170:float poke=0x40100174:float poke=0x40100178:float deref=0x0002B6B9:1:12 deref=0x0002EA47:2@0x1C:8
PON_FUNC(0x00030167) void WsLocalVars::RunPickupFlash(GamePointers* gp, WsActor* actor) {
    WsScriptState state;
    state.var0 = var0;
    state.var1 = var1;
    if (!((actor == NULL || actor->m_094 > 0) && ((s32*)gp)[1] != 0) && actor->m_094 < 0) {
        actor->m_094 = 0;
        actor->m_098 = 0.0f;
        return;
    }
    if (actor->flags88 & 0x80) {
        Vec3 at;
        at.x = actor->matrix.m[12];
        at.y = actor->matrix.m[13];
        at.z = actor->matrix.m[14];
        WS_StartParticle_0002B6B9(0x1CCE, &at, 0, &actor->matrix, 0x8000000, actor->GetZone_000110A9(), NULL);
        WS_StartParticle_0002B6B9(0x1CCF, &at, 0, &actor->matrix, 0x8000000, actor->GetZone_000110A9(), NULL);
        WS_StartParticle_0002B6B9(0x1CD0, &at, 0, &actor->matrix, 0x8000000, actor->GetZone_000110A9(), NULL);
        WS_StartParticle_0002B6B9(0x1D87, &at, 0, &actor->matrix, 0x8000000, actor->GetZone_000110A9(), NULL);
        actor->flags88 &= ~0x80u;
    }
    WS_HandleWeaponDrop(gp, actor, &state, actor->GetWeaponFX());
    var0 = state.var0;
    var1 = state.var1;
}

// Camera blender (AnimEd/Camera.h's CCamBlender).
struct WsCamera {
    u8 m_000[0x118];
    s32 m_118;                   // 0x118: the turret camera's spin loop sound (WsTurretCam::sound)
};
struct WsCamBlender {
    WsCamera* FindCamera_00054C97(s32 id, u8 create, f32 blend);
};
PON_REF(0x00054C97, &WsCamBlender::FindCamera_00054C97);
struct WsViewport590 {           // 0x002EF590 (gameRimExeGlobal.cpp's g_rimViewports)
    u8 m_000[0x2AC];
    WsCamBlender* blender;       // 0x2AC
};
extern WsViewport590* g_wsViewport_002EF590;
PON_REF(0x002EF590, &g_wsViewport_002EF590);

// The NP3 callback of the mounted gun's spin loop sound (0x1A28, 0x00037354):
// event 9 (hypothesis: the sound ended) clears turret camera 12's sound handle.
// PON_TEST: args={9|9|8|0|-9},ptr ret=void poke=0x002EF590:0x40800000 poke=0x408002AC:0x40900000
// PON_TEST: stub=0x00054C97:{0x40A00100|0|0x40A00100}
PON_FUNC(0x0003029A) void WS_CameraEvent(s32 event, void*) {
    if (event == 9) {
        WsCamera* camera = g_wsViewport_002EF590->blender->FindCamera_00054C97(0xC, 0, 1.0f);
        if (camera != NULL)
            camera->m_118 = -1;
    }
}

// ---- the script thunks (actor callbacks): allocate the actor's two local words
// ("ActorLocalVar") on first use and run the script with them --------------------------
// The local block is 8 bytes for most scripts, 12 or 16 for some at the end of
// the file (hypothesis: a template over the script's variables).
static inline WsLocalVars* WS_LocalVars(WsActor* actor, u32 size = 8) {
    if (actor->localVars == NULL) {
        actor->localVars = (WsLocalVars*)g_pfnAlloc(size, "ActorLocalVar");
        memset(actor->localVars, 0, size);
    }
    return actor->localVars;
}

// PON_FIXTURE thunk: poke=0x40100264:{0|0x40800000} poke=0x002EFB00:0x00046B8A stub=0x00046B8A:0x40900000
// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000302C7) void WS_Script_Glow(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunGlow(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00030307) void WS_Script_Dropped(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunDropped(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00030347) void WS_Script_Decaying(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunDecaying(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00030387) void WS_Script_DecayingBeam(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunDecayingBeam(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000303C7) void WS_Script_Glow2(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunGlow2(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00030407) void WS_Script_Idle(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunIdle(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00030447) void WS_Script_PickupFlash(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunPickupFlash(gp, actor);
}

extern "C" int rand();   // CRT 0x001F9A11 (config/symbols.d/Perlin.tsv)

// A projectile's collision (actor +0x1B0).
struct WsHitSurface {
    u8 m_00[0x38];
    u32 material;                // 0x38: high half: surface bits (0x1FFF kind, bits 13-15 variant)
};
struct WsHit {
    u8 m_00[0x70];
    Vec3 normal;                 // 0x70
    u8 m_7C[0xE0 - 0x7C];
    struct WsBgObj* object;      // 0xE0: the background object hit (NULL: the level)
    u8 m_E4[0xE8 - 0xE4];
    WsHitSurface* surface;       // 0xE8: an object's surface, else the level's (+0xF4)
    u8 m_EC[0xF4 - 0xEC];
    u32 m_F4;                    // 0xF4: index into the level's material table; replaced by the material
};
PON_OFFSET(WsHit, surface, 0xE8);
PON_OFFSET(WsHit, m_F4, 0xF4);
struct WsLevelGeometry {
    u8 m_00[0x30];
    u32* materials;              // 0x30
};
struct WsCollisionWorld {
    u8 m_0[4];
    WsLevelGeometry* geometry;   // 0x04

    // Pushes a background object's physics body at `at` (0x00103D7E; hypothesis).
    void Impulse_00103D7E(struct WsBgObj* object, const Vec3* at, const Vec3* impulse);
};
PON_REF(0x00103D7E, &WsCollisionWorld::Impulse_00103D7E);

// Bullet hit tables (loaded by SX2Game.cpp's 0x0003FD5F; names from there):
// records indexed by surface kind * 8 + variant, each with shorts at +8.
PON_DATA(0x002EB718) static u8* s_bulletGoo;         // 0x1C-byte records: the goo decal
PON_DATA(0x002EB71C) static u8* s_bulletParticles;   // 0x18-byte records: 16 particle effects (read past the record)
PON_DATA(0x002EB720) static u8* s_bulletSounds;      // 0x18-byte records: the hit sound

// MainScript.cpp: the kind index of surface bits (bit position, +1 when more bits are set).
s32 WS_SurfaceKind_0002CC5D(u32 bits);
PON_REF(0x0002CC5D, &WS_SurfaceKind_0002CC5D);
PON_REF(0x0002B739, &WsActor::AddGoo_0002B739);
// The disk manager front end (CSingleton<CDiskManFront>, created by 0x0002CD82).
void* WS_DiskManFront_0002CD82();
PON_REF(0x0002CD82, &WS_DiskManFront_0002CD82);
extern u8* g_wsDiskManFront_002EB708;
PON_REF(0x002EB708, &g_wsDiskManFront_002EB708);
// The NP3 sound engine (0x002EA6D8, created on first use by 0x00022E10).
struct WsSoundEngine {
    s32 Play_000CB7B3(s32 id, s32 a2, void* callback, void* user, s32 a5, s32* handle);
    void SetPosition_000CAF7C(s32 handle, s32 a2, f32 x, f32 y, f32 z);
    void SetDistanceScale_000CB0B7(s32 handle, s32 a2, f32 scale);
};
PON_REF(0x000CB0B7, &WsSoundEngine::SetDistanceScale_000CB0B7);
PON_REF(0x000CB7B3, &WsSoundEngine::Play_000CB7B3);
PON_REF(0x000CAF7C, &WsSoundEngine::SetPosition_000CAF7C);
extern WsSoundEngine* g_wsSound_002EA6D8;
PON_REF(0x002EA6D8, &g_wsSound_002EA6D8);
u8 WS_SoundEnsure_00022E10();
PON_REF(0x00022E10, &WS_SoundEnsure_00022E10);

// A bullet's impact (with a hit): the surface (the hit object's, else the level
// material, which replaces the hit's +0xF4) picks a record of the hit tables
// (default kind 8): sixteen particle effects facing the forward axis mirrored
// per component by the normal, a goo decal and a sound at the bullet's position
// (not for a shooter's weapon of class 0xBB, nor while the disk manager's +0x134
// is set). A non-player's bullets (shooter flags88 bit 17 clear) do this only
// 25% of the time.
// PON_FIXTURE impact: poke=0x40100194:{0|-1|0|0} poke=0x401004F8:{0x40800000|0|0x40800000} poke=0x4080008A:{0|2|0}
// PON_FIXTURE impact: stub=0x001F9A11:{0|24|25|99|0x7FFF|124} poke=0x401002B0:0x40900000 poke=0x409000E8:{0x40A00000|0|0x40A00000}
// PON_FIXTURE impact: poke=0x40A00038:{0x00410007|0x0000FFFF|0x00090000|0xE0010001|0x20000000} poke=0x409000F4:{3|0}
// PON_FIXTURE impact: poke=0x002EEC54:0x40B00000 poke=0x40B001BC:0x40C00000 poke=0x40C00004:0x40D00000 poke=0x40D00030:0x40E00000
// PON_FIXTURE impact: poke=0x40E0000C:{0x00010001|0|0x40000000|0xC0000000} poke=0x40E00000:{0x00080004|0}
// PON_FIXTURE impact: poke=0x40900070:float poke=0x40900074:float poke=0x40900078:float poke=0x40100160:float poke=0x40100164:float
// PON_FIXTURE impact: poke=0x40100168:float execute=0x0002CC5D poke=0x002EB71C:0x41000000 poke=0x002EB718:0x41100000 poke=0x002EB720:0x41200000
// PON_FIXTURE impact: poke=0x41000008:{0xFFFF0011|0x0022FFFF} poke=0x41000020:{0xFFFF0033|0x0044FFFF} poke=0x41000150:{0x55|0xFFFF}
// PON_FIXTURE impact: poke=0x401004FC:{0x40F00000|0|0x40F00000} poke=0x40F00144:0x41300000 poke=0x4130002C:{0xBB|0x12|0x12}
// PON_FIXTURE impact: poke=0x002EB708:0x41400000 poke=0x41400134:{0|1|0} poke=0x002EA6D8:0x41500000 stub=0x000CB7B3:{1|0|1|2}
// PON_FIXTURE impact: out=0x000CB7B3:5 deref=0x0002B6B9:1:12 execute=0x001138EA deref=0x0002B6B9:3@0:12
// PON_FIXTURE impact: deref=0x0002B6B9:3@0x10:12 deref=0x0002B6B9:3@0x20:12 deref=0x0002B6B9:3@0x30:12
// PON_TEST: args=ptr,ptr,ptr,{0x40300100|0x40300100|0} ret=int seeds=400 use=impact
PON_FUNC(0x00030487) s32 WS_BulletImpact(void*, WsActor* bullet, void*, struct WsBulletInfo* info, s32) {
    if (info == NULL)
        return 0;
    if (bullet->m_094 == -1)
        return 0;
    WsActor* shooter = bullet->shooter;
    if (shooter != NULL && !(shooter->flags88 & 0x20000)) {
        if ((u32)(rand() % 100) >= 25)
            return 0;
    }
    WsHit* hit = bullet->hit;
    u32 bits;
    u32 low;
    if (hit->surface != NULL) {
        u32 material = hit->surface->material;
        bits = material >> 16;
        low = material & 0xFFFF;
        if (bits != 0)
            goto have;
    }
    {
        WsCollisionWorld* world = (WsCollisionWorld*)g_gamePointers->collisionWorld;
        u32 material = world->geometry->materials[hit->m_F4];
        hit->m_F4 = material;
        bits = material >> 16;
        low = bits;
    }
have:
    s32 useDefault = 0;
    if (bits == 0 || low == 0) {
        bits = 8;
        useDefault = 1;
    }
    u32 kindBits = bits & 0x1FFF;
    if (kindBits == 0)
        return 0;
    Vec3 dir;
    dir.x = bullet->matrix.m[8] - bullet->matrix.m[8] * 2.0f * bullet->hit->normal.x * bullet->hit->normal.x;
    dir.y = bullet->matrix.m[9] - bullet->matrix.m[9] * 2.0f * bullet->hit->normal.y * bullet->hit->normal.y;
    dir.z = bullet->matrix.m[10] - bullet->matrix.m[10] * 2.0f * bullet->hit->normal.z * bullet->hit->normal.z;
    Mat4 m;
    Mat4_FromDirection(&dir, &m);
    m.m[12] = bullet->pos.x;
    m.m[13] = bullet->pos.y;
    m.m[14] = bullet->pos.z;
    s32 kind = WS_SurfaceKind_0002CC5D(kindBits);
    u32 variant = (bits >> 13) & 7;
    if (useDefault)
        kind = WS_SurfaceKind_0002CC5D(8);
    s32 index = variant + kind * 8;
    s16* effects = (s16*)(s_bulletParticles + index * 0x18 + 8);
    for (s32 i = 16; i != 0; i--, effects++) {
        if (*effects != -1)
            WS_StartParticle_0002B6B9(*effects, &bullet->pos, 0, &m, 0x8000000, bullet->GetZone_000110A9(), NULL);
    }
    bullet->AddGoo_0002B739(*(s16*)(s_bulletGoo + index * 0x1C + 8));
    s32 sound = *(s16*)(s_bulletSounds + index * 0x18 + 8);
    if (bullet->m_3FC != NULL && bullet->m_3FC->m_class->type != 0xBB) {
        WS_DiskManFront_0002CD82();
        if (*(s32*)(g_wsDiskManFront_002EB708 + 0x134) == 0) {
            s32 handle = -1;
            WS_SoundEnsure_00022E10();
            if (g_wsSound_002EA6D8->Play_000CB7B3(sound, 2, NULL, NULL, 0, &handle) == 1) {
                WS_SoundEnsure_00022E10();
                g_wsSound_002EA6D8->SetPosition_000CAF7C(handle, 2, bullet->pos.x, bullet->pos.y, bullet->pos.z);
            }
        }
    }
    return 0;
}

// ---- the melee/weapon runners (0x0003230D with a GrenadeStats6.bin record and two ids) -----
s32 WS_MeleeScript(GamePointers* gp, WsActor* actor, WsScriptState* state, WsGrenadeStats* stats, s32 a4, s32 a5);

// The runners' common body: a negative +0x94 is reset (unless the actor is
// NULL or positive and gamepointers +4 is set), otherwise the script runs and
// the two local words are written back unchanged.
#define WS_MELEE_RUNNER(rec, a4, a5)                                                          \
    WsScriptState state;                                                                      \
    s32 v0 = var0;                                                                            \
    s32 v1 = var1;                                                                            \
    if (!((actor == NULL || actor->m_094 > 0) && ((s32*)gp)[1] != 0) && actor->m_094 < 0) {   \
        actor->m_094 = 0;                                                                     \
        actor->m_098 = 0.0f;                                                                  \
        return;                                                                               \
    }                                                                                         \
    WS_MeleeScript(gp, actor, &state, &g_wsGrenadeStats_002EB710[rec], a4, a5);               \
    var0 = v0;                                                                                \
    var1 = v1;

// PON_FIXTURE melee: conv=thiscall args=ptr,{0x40100100|0x40100100|0x40100100|0} ret=void seeds=96 poke=0x40100194:{5|0|-1|0x80000000|1}
// PON_FIXTURE melee: poke=0x40000104:{0|1|1} poke=0x4F000100:int poke=0x4F000104:int poke=0x002EB710:0x40E00000

// Record 32, 0xEC, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x000328D7) void WsLocalVars::RunMelee_000328D7(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(32, 0xEC, 0x4024)
}

// Record 35, 0x104, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x0003294C) void WsLocalVars::RunMelee_0003294C(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(35, 0x104, 0x4024)
}

// Record 26, -1, 0x931.
// PON_TEST: use=melee
PON_FUNC(0x000329C1) void WsLocalVars::RunMelee_000329C1(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(26, -1, 0x931)
}

// Record 25, -1, 0x3AE4.
// PON_TEST: use=melee
PON_FUNC(0x00032A33) void WsLocalVars::RunMelee_00032A33(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(25, -1, 0x3AE4)
}

// Record 31, 0xEE, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00032AA5) void WsLocalVars::RunMelee_00032AA5(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(31, 0xEE, 0x4024)
}

// Record 24, -1, 0x3AE4.
// PON_TEST: use=melee
PON_FUNC(0x00032B1A) void WsLocalVars::RunMelee_00032B1A(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(24, -1, 0x3AE4)
}

// Record 23, -1, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00032B8C) void WsLocalVars::RunMelee_00032B8C(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(23, -1, 0x4024)
}

// Record 29, 0xF2, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00032BFE) void WsLocalVars::RunMelee_00032BFE(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(29, 0xF2, 0x4024)
}

// Record 30, -1, 0x931.
// PON_TEST: use=melee
PON_FUNC(0x00032C73) void WsLocalVars::RunMelee_00032C73(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(30, -1, 0x931)
}

// Record 28, 0xF4, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00032CE5) void WsLocalVars::RunMelee_00032CE5(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(28, 0xF4, 0x4024)
}

// Record 27, 0xEB, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00032D5A) void WsLocalVars::RunMelee_00032D5A(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(27, 0xEB, 0x4024)
}

// Record 22, -1, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00032DCF) void WsLocalVars::RunMelee_00032DCF(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(22, -1, 0x4024)
}

// Record 21, 0xE6, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00032E41) void WsLocalVars::RunMelee_00032E41(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(21, 0xE6, 0x4024)
}

// Record 20, 0xE4, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00032EB6) void WsLocalVars::RunMelee_00032EB6(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(20, 0xE4, 0x4024)
}

// Record 6, 0x80, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00032F2B) void WsLocalVars::RunMelee_00032F2B(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(6, 0x80, 0x4024)
}

// Record 4, 0x7E, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00032FA0) void WsLocalVars::RunMelee_00032FA0(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(4, 0x7E, 0x4024)
}

// Record 33, 0xA4, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00033012) void WsLocalVars::RunMelee_00033012(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(33, 0xA4, 0x4024)
}

// Record 33, 0x10A, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00033087) void WsLocalVars::RunMelee_00033087(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(33, 0x10A, 0x4024)
}

// Record 7, 0x81, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x000330FC) void WsLocalVars::RunMelee_000330FC(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(7, 0x81, 0x4024)
}

// Record 5, 0x7F, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00033171) void WsLocalVars::RunMelee_00033171(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(5, 0x7F, 0x4024)
}

// Record 13, 0xC8, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x000331E3) void WsLocalVars::RunMelee_000331E3(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(13, 0xC8, 0x4024)
}

// Record 8, 0xC4, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00033258) void WsLocalVars::RunMelee_00033258(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(8, 0xC4, 0x4024)
}

// Record 9, 0xC5, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x000332CD) void WsLocalVars::RunMelee_000332CD(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(9, 0xC5, 0x4024)
}

// Record 10, 0xC6, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00033342) void WsLocalVars::RunMelee_00033342(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(10, 0xC6, 0x4024)
}

// Record 11, 0xC7, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x000333B7) void WsLocalVars::RunMelee_000333B7(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(11, 0xC7, 0x4024)
}

// Record 12, 0xCB, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x0003342C) void WsLocalVars::RunMelee_0003342C(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(12, 0xCB, 0x4024)
}

// Record 19, 0xDF, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x000334A1) void WsLocalVars::RunMelee_000334A1(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(19, 0xDF, 0x4024)
}

// Record 19, 0xCA, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00033516) void WsLocalVars::RunMelee_00033516(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(19, 0xCA, 0x4024)
}

// Record 19, 0xE2, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x0003358B) void WsLocalVars::RunMelee_0003358B(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(19, 0xE2, 0x4024)
}

// Record 36, 0x121, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00033600) void WsLocalVars::RunMelee_00033600(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(36, 0x121, 0x4024)
}

// Record 37, 0x123, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00033675) void WsLocalVars::RunMelee_00033675(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(37, 0x123, 0x4024)
}

// Record 14, -1, 0x931.
// PON_TEST: use=melee
PON_FUNC(0x000336EA) void WsLocalVars::RunMelee_000336EA(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(14, -1, 0x931)
}

// Record 15, -1, 0x3AE4.
// PON_TEST: use=melee
PON_FUNC(0x0003375C) void WsLocalVars::RunMelee_0003375C(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(15, -1, 0x3AE4)
}

// Record 16, -1, 0x3AE4.
// PON_TEST: use=melee
PON_FUNC(0x000337CE) void WsLocalVars::RunMelee_000337CE(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(16, -1, 0x3AE4)
}

// Record 17, 0xD8, 0x4024.
// PON_TEST: use=melee
PON_FUNC(0x00033840) void WsLocalVars::RunMelee_00033840(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(17, 0xD8, 0x4024)
}

// Record 18, -1, 0x931.
// PON_TEST: use=melee
PON_FUNC(0x000338B5) void WsLocalVars::RunMelee_000338B5(GamePointers* gp, WsActor* actor) {
    WS_MELEE_RUNNER(18, -1, 0x931)
}


// ---- the script thunks of this file's end (one per runner) ----------------------------------

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00037D76) void WS_Script_00037D76(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_000328D7(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00037DB6) void WS_Script_00037DB6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_0003294C(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00037DF6) void WS_Script_00037DF6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_000329C1(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00037E36) void WS_Script_00037E36(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00032A33(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00037E76) void WS_Script_00037E76(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00032AA5(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00037EB6) void WS_Script_00037EB6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00032B1A(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00037EF6) void WS_Script_00037EF6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00032B8C(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00037F36) void WS_Script_00037F36(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00032BFE(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00037F76) void WS_Script_00037F76(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00032C73(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00037FB6) void WS_Script_00037FB6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00032CE5(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00037FF6) void WS_Script_00037FF6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00032D5A(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038036) void WS_Script_00038036(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00032DCF(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038076) void WS_Script_00038076(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00032E41(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000380B6) void WS_Script_000380B6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00032EB6(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000380F6) void WS_Script_000380F6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00032F2B(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038136) void WS_Script_00038136(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00032FA0(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038176) void WS_Script_00038176(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00033012(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000381B6) void WS_Script_000381B6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00033087(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000381F6) void WS_Script_000381F6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_000330FC(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038236) void WS_Script_00038236(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00033171(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038276) void WS_Script_00038276(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_000331E3(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000382B6) void WS_Script_000382B6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00033258(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000382F6) void WS_Script_000382F6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_000332CD(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038336) void WS_Script_00038336(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00033342(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038376) void WS_Script_00038376(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_000333B7(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000383B6) void WS_Script_000383B6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_0003342C(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000383F6) void WS_Script_000383F6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_000334A1(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038436) void WS_Script_00038436(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00033516(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038476) void WS_Script_00038476(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_0003358B(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000384B6) void WS_Script_000384B6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00033600(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000384F6) void WS_Script_000384F6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00033675(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038536) void WS_Script_00038536(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_000336EA(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038576) void WS_Script_00038576(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_0003375C(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000385B6) void WS_Script_000385B6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_000337CE(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000385F6) void WS_Script_000385F6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_00033840(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038636) void WS_Script_00038636(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunMelee_000338B5(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038676) void WS_Script_00038676(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor, 0xC)->RunGrenade_00033927(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000386B6) void WS_Script_000386B6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor, 0xC)->RunDetpack_00033E24(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000386F6) void WS_Script_000386F6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor, 0xC)->RunGrenade_00034342(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038736) void WS_Script_00038736(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor, 0xC)->RunGrenade_0003476E(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038776) void WS_Script_00038776(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor, 0x10)->RunRocket_00034B9A(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000387B6) void WS_Script_000387B6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor, 0x10)->RunRocket_000353C3(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000387F6) void WS_Script_000387F6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor, 0xC)->RunBullet(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038836) void WS_Script_00038836(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunGun_00035CA8(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038876) void WS_Script_00038876(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunGun_00035E13(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000388B6) void WS_Script_000388B6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunGun_00035F90(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000388F6) void WS_Script_000388F6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunGun_00036127(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038936) void WS_Script_00038936(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunGun_000362BE(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038976) void WS_Script_00038976(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunGun_0003643B(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000389B6) void WS_Script_000389B6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunCharge_000365CA(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x000389F6) void WS_Script_000389F6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunGun_00036C36(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038A36) void WS_Script_00038A36(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor)->RunGun_00036D97(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038A76) void WS_Script_00038A76(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor, 0xC)->RunTurret_00036EF6(gp, actor);
}

// PON_TEST: args=ptr,ptr ret=void use=thunk
PON_FUNC(0x00038AB6) void WS_Script_00038AB6(GamePointers* gp, WsActor* actor) {
    WS_LocalVars(actor, 0x10)->RunMountedGun_00037354(gp, actor);
}

// Moves the weapon's looping sound (fx +0x60) to its muzzle (kind 2 with fx
// +0x94 bit 2, else 1) and applies the holder's sound distance scale.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=96 poke=0x40300160:{7|-1|0} poke=0x40300194:{0|4|0xFFFFFFFB}
// PON_TEST: poke=0x40300100:float poke=0x40300104:float poke=0x40300108:float poke=0x40100170:float poke=0x40100174:float
// PON_TEST: poke=0x40100178:float execute=0x0011012B poke=0x002EA6D8:0x40800000 poke=0x401004F4:{0x40900000|0}
// PON_TEST: poke=0x409004E4:float
PON_FUNC(0x00031689) s32 WS_WeaponSoundPos(void*, WsActor* weapon, void*, WsWeaponFX* fx, s32) {
    Vec3 at;
    at.x = fx->muzzle.x;
    at.y = fx->muzzle.y;
    at.z = fx->muzzle.z;
    Mat4 m(weapon->matrix);
    at.x = at.x + m.m[12];
    at.y = at.y + m.m[13];
    at.z = at.z + m.m[14];
    if (fx->sound != -1) {
        WS_SoundEnsure_00022E10();
        WsSoundEngine* sound = g_wsSound_002EA6D8;
        s32 kind = (fx->m_94 & 4) ? 2 : 1;
        sound->SetPosition_000CAF7C(fx->sound, kind, at.x, at.y, at.z);
        if (weapon->m_3F4 != NULL)
            sound->SetDistanceScale_000CB0B7(fx->sound, kind, weapon->m_3F4->soundDistanceScale);
    }
    return 0;
}

// The NP3 sound callback (0x000AED03, user = the weapon fx).
void WS_ShotSoundDone_000AED03(s32 handle);
PON_REF(0x000AED03, &WS_ShotSoundDone_000AED03);
struct WsSoundEngine2 {
    s32 Fn_000CB2B9(s32 handle, s32 kind, s32 a3, s32 a4, s32 a5);
    s32 Fn_000CABF9(s32 handle, s32 kind);   // ParticleEffect.cpp: stops a sound for good (hypothesis)
};
PON_REF(0x000CB2B9, &WsSoundEngine2::Fn_000CB2B9);
PON_REF(0x000CABF9, &WsSoundEngine2::Fn_000CABF9);

// A shot's effects: restarts the fx's particle list at the muzzle (weapon class
// 0xBB keeps running emitters) and, every soundDelay shots, stops the looping
// sound and plays the shot sound (by player / focus mode) at the muzzle.
// PON_FIXTURE fire: poke=0x40300118:{0x00220011|0xFFFF0033|0xFFFFFFFF} poke=0x4030011C:{0xFFFF0044|0x0055FFFF}
// PON_FIXTURE fire: poke=0x403001A8:{0|0x40A00000} poke=0x403001AC:{0x40A10000|0} poke=0x403001B0:{0|0x40A20000}
// PON_FIXTURE fire: poke=0x40100244:0x40800000 poke=0x4080002C:{0xBB|0x12|0xBB} execute=0x0011012B
// PON_FIXTURE fire: poke=0x40300100:float poke=0x40300104:float poke=0x40300108:float poke=0x40100170:float
// PON_FIXTURE fire: poke=0x40100174:float poke=0x40100178:float poke=0x40300194:{0|4|0xFFFB} poke=0x002EA6D8:0x40900000
// PON_FIXTURE fire: poke=0x4030021C:{0|0x00070005|0x00030000|1} poke=0x40300160:{3|-1} poke=0x002EEC54:0x40B00000
// PON_FIXTURE fire: poke=0x40B00144:{0x40C00000|0|0x40D00000} poke=0x401004F4:{0x40C00000|0x40E00000|0} poke=0x40C00278:{0x40F00000|0}
// PON_FIXTURE fire: poke=0x40F005D4:{0x100|0|0xFFFFFEFF} poke=0x40B00000:{0x10|0|0xFFFFFFEF} stub=0x000CB7B3:{1|0|1}
// PON_FIXTURE fire: poke=0x40E004E4:float poke=0x40C004E4:float poke=0x40300220:{0x00090008|0x7FFF0002}
// PON_FIXTURE fire: deref=0x0002B6B9:6:4 deref=0x0002B6B9:1:12
// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=256 use=fire
PON_FUNC(0x0003144D) s32 WS_ShotEffects(void*, WsActor* weapon, void*, WsWeaponFX* fx) {
    Vec3 at;
    at.x = fx->muzzle.x;
    at.y = fx->muzzle.y;
    at.z = fx->muzzle.z;
    Mat4 m(weapon->matrix);
    at.x = at.x + m.m[12];
    at.y = at.y + m.m[13];
    at.z = at.z + m.m[14];
    fx->m_A4 = 0.0f;
    fx->m_96 = 1;
    s16* effect = fx->fireEffects;
    WsEmitter** slot = fx->fireEmitters;
    for (; *effect != -1; effect++, slot++) {
        if (weapon->m_class->type == 0xBB) {
            if (*slot != NULL)
                continue;
        } else if (*slot != NULL) {
            (*slot)->Stop_0013054B(1);
            *slot = NULL;
        }
        WS_StartParticle_0002B6B9(*effect, &at, 0, &weapon->matrix, 0x40800000, weapon->GetZone_000110A9(),
                                  (s32*)slot);
    }
    s32 kind = (fx->m_94 & 4) ? 2 : 1;
    s32 isPlayer = 0;
    s32 focus = 0;
    WS_SoundEnsure_00022E10();
    WsSoundEngine* sound = g_wsSound_002EA6D8;
    if (fx->soundDelay == 0) {
        s32* handle = &fx->sound;
        if (*handle != -1) {
            ((WsSoundEngine2*)sound)->Fn_000CB2B9(*handle, kind, 0, 0, 0);
            *handle = -1;
        }
        WsActor* player = (WsActor*)g_gamePointers->playerActor;
        if (weapon->m_3F4 == player)
            isPlayer = 1;
        if (player != NULL && player->ai != NULL && (player->ai->flags5D4 & 0x100))
            focus = 1;
        s32 id;
        if (isPlayer == 1)
            id = focus == 1 ? fx->shotSounds[1] : fx->shotSounds[0];
        else
            id = focus == 1 ? fx->shotSounds[3] : fx->shotSounds[2];
        if (sound->Play_000CB7B3(id, kind, (void*)&WS_ShotSoundDone_000AED03, fx, 0, handle) == 1) {
            sound->SetPosition_000CAF7C(*handle, kind, at.x, at.y, at.z);
            if (weapon->m_3F4 != NULL)
                sound->SetDistanceScale_000CB0B7(*handle, kind, weapon->m_3F4->soundDistanceScale);
        }
        if (*(u8*)g_gamePointers & 0x10)
            fx->soundDelay = 1;
        else
            fx->soundDelay = isPlayer == 1 ? fx->soundDelayPlayer : fx->soundDelayOther;
    }
    fx->soundDelay--;
    return 0;
}

// The sound table at the pointer 0x003069D0 (gameRimExeTrigger.h's g_soundIds),
// read here as 0x7C-byte weapon records.
struct WsSoundRecord {
    u8 m_00[0x66];
    s16 shotSounds[4];           // 0x66: -> WsWeaponFX::shotSounds
    s8 delayPlayer;              // 0x6E
    s8 delayOther;               // 0x6F
    u8 m_70[0x7C - 0x70];
};
PON_SIZE(WsSoundRecord, 0x7C);
extern WsSoundRecord* g_wsSoundIds_003069D0;
PON_REF(0x003069D0, &g_wsSoundIds_003069D0);

// An aim record (actor +0x3E0 of the player, +0x3E8 of a weapon; names descriptive).
struct WsAim {
    u8 m_00[8];
    s32 m_08;                    // 0x08: non-zero makes a gun's shot an aimed one (0x0003175A)
};

// SX2Game.cpp's g_lastStep_002EECC0: set during the frame's last step.
extern s32 g_wsLastStep_002EECC0;
PON_REF(0x002EECC0, &g_wsLastStep_002EECC0);
// AIHeader.h's AI_EyeHeight_0002276B (105 / 130, in ST0).
PON_REF(0x0002276B, &WsActor::EyeHeight_0002276B);
// Whether an AI holder's gun has something to shoot at (cdecl; 2.2 KB, not
// reconstructed; hypothesis from its use as the shot's "aimed" flag).
u8 WS_Fn_0008BABB(WsActor* weapon, WsWeaponFX* fx);
PON_REF(0x0008BABB, &WS_Fn_0008BABB);
// Tells a target's brain who shoots at it (thiscall on the target's brain).
PON_REF(0x0008D61F, &WsBrain::Fn_0008D61F);

// The loop sound of a gun (fx +0x60) is stopped and released when fx +0x94 has
// bits 0 and 3 (kind 2 with bit 2, else 1).
static inline void WS_StopLoopSound(WsWeaponFX* fx) {
    u16 f = fx->m_94;
    if (fx->sound != -1 && (f & 1) && (f & 8)) {
        s32 kind = (f & 4) ? 2 : 1;
        WS_SoundEnsure_00022E10();
        ((WsSoundEngine2*)g_wsSound_002EA6D8)->Fn_000CB2B9(fx->sound, kind, 0, 0, 0);
        WS_SoundEnsure_00022E10();
        ((WsSoundEngine2*)g_wsSound_002EA6D8)->Fn_000CABF9(fx->sound, kind);
        fx->sound = -1;
    }
}

// The gun script (every gun runner and the charge gun end with it). A held gun
// follows its holder (unless the holder's flags88 bit 18 is set and the gun's
// bit 2 is not): the holder's matrix, 50 behind it at eye height. First frame:
// the brain's +0xB8 = 8, +0x184 = stats +0x40. A dropped or empty gun ages
// (0x0002E512). The lock-out (fx +0x14) runs down by the frame time (times the
// holder's AI 0x0002E04A). A held, active gun (not flags88 bit 2): reloads when
// empty and firing (from the reserve when the holder's brain +0x188 is set),
// counts a reload down (fx +0x10), plays the reload (0x0002E957, bit 16 with no
// lock-out), fires a pending shot (bit 27: 0x0002E5DA, 0x0002E7FE, ammo, the
// holder's +0x460, lock-out = brain stat 15 times stats +0x34 / +0x38), starts
// a shot on a firing gun (bit 15: animation 0x650-0x652, 0x0003144D) or stops
// the loop sound when idle; the player's reserve is kept full with the
// cheats (debug +0xB0 / +0x31C, gamepointers +0x1D0 bit 0). A gun lying on the
// ground (no holder) glows (six effects) while it has ammo; an inactive gun
// (bit 2) stops the glow and the loop sound and the player's gun is refilled.
// Finally the player's gun counts fx +0xA4 up (fx +0x96 cleared from 15 on).
// PON_FIXTURE gunscript: args=ptr,0x40100100,0x40200100,{0x40300100|0x40300100|0x40300100|0x40300100|0} ret=int seeds=800
// PON_FIXTURE gunscript: poke=0x401004F4:{0x40800000|0x40800000|0x40800000|0} poke=0x40100194:{0|5|5|5|-1}
// PON_FIXTURE gunscript: poke=0x40100188:{0|4|0x8000|0x18000|0x88000|0x8000000|0x18008000|0x40000000|0x2008000|0x1808000|0x8810000|0x10000|0x8002000|0x9008000|0x808000|0x808000|0x8000}
// PON_FIXTURE gunscript: poke=0x40100244:0x40900000 poke=0x40900000:{0|4|0} poke=0x40900028:{0x11|1|0x11|0}
// PON_FIXTURE gunscript: poke=0x401001CC:float poke=0x401001D0:float poke=0x401001D4:float poke=0x401004E8:{0x40A00000|0|0xFFFFFFE8}
// PON_FIXTURE gunscript: poke=0x40A00008:{0|1} poke=0x4010053C:{0x40300100|0x40300100|0x40300100|0x40300100}
// PON_FIXTURE gunscript: poke=0x40800088:{0|0x20000|0x40000|0x60000|0x20000} poke=0x40800060:float poke=0x40800068:float
// PON_FIXTURE gunscript: poke=0x40800070:float poke=0x40800074:{0xBF800000|0x42C80000|0} poke=0x40800078:float poke=0x408000A0:{0|0x80000000|0}
// PON_FIXTURE gunscript: poke=0x4080016C:{0x40C00000|0x40C00000|0} poke=0x40C00188:{0|1} poke=0x40C001B4:{0x40D00000|0x40D00000|0}
// PON_FIXTURE gunscript: poke=0x40D00498:{0|1|1} poke=0x40D0016C:0x40E00000 poke=0x40800178:{0x40F00000|0x40F00000|0}
// PON_FIXTURE gunscript: poke=0x408003E0:{0x41000000|0} poke=0x41000008:{0|1} poke=0x4080041C:{0x41100000|0}
// PON_FIXTURE gunscript: poke=0x4110043C:0x41200000 poke=0x41200128:0x41300000 poke=0x413000D4:{0|1} poke=0x40800098:float
// PON_FIXTURE gunscript: poke=0x002EEC54:0x41400000 poke=0x41400144:{0x40800000|0} poke=0x414001D0:{0|1|0}
// PON_FIXTURE gunscript: poke=0x002EF594:0x41500000 poke=0x415000B0:{0|1|0} poke=0x41500314:{0|0|1} poke=0x4150031C:{0|1|0}
// PON_FIXTURE gunscript: poke=0x002EECC0:{0|1|1} poke=0x002EEC5C:0x41600000 poke=0x416002B0:{0x3C888889|0x3F800000|0x40000000|0x3DCCCCCD}
// PON_FIXTURE gunscript: poke=0x002EECA4:{0x3C888889|0x3F800000}
// PON_FIXTURE gunscript: poke=0x40300110:{0|0xC2C80000|0x40000000|0x3F000000|0xBF800000|0x7FC00000|0x3C000000}
// PON_FIXTURE gunscript: poke=0x40300114:{0|0x40000000|0xBF800000|0x7FC00000|0|0x3C000000|0x3DCCCCCD|0x41200000} poke=0x40300160:{-1|7}
// PON_FIXTURE gunscript: poke=0x40300164:{0|0x12345} poke=0x40300194:{0x0001000F|0x0000000D|0x00010002|0x8|0x9|0x0001000B|0x0001800F|0x0000800D}
// PON_FIXTURE gunscript: poke=0x40300198:float poke=0x4030019C:{0x00050000|0x00000005|0xFFFF0000|0x0003FFFF|0|0x00280002}
// PON_FIXTURE gunscript: poke=0x403001A4:{0|0x41700000|0x41800000|0x41600000|0x7FC00000} poke=0x40300228:0x41700000
// PON_FIXTURE gunscript: poke=0x4170002C:{30|7} poke=0x41700030:{30|5|0} poke=0x41700034:{3|10} poke=0x41700038:{4|12} poke=0x41700040:int
// PON_FIXTURE gunscript: poke=0x40300274:{0|0x41800000} poke=0x40300278:{0x41810000|0} poke=0x40200110:0x41900000
// PON_FIXTURE gunscript: stub=0x0002B7FC:0x41A00000 poke=0x41A00000:{0|5|0xFFFD|100|0x7FFF|2} stub=0x0008BABB:{0|1}
// PON_FIXTURE gunscript: stub=0x000AF083:{0|1} stub=0x0002E40B:{0|1|0} stub=0x0002E04A:f{1|0.5|2.5|1.1|0.3333333333333333}
// PON_FIXTURE gunscript: stub=0x0002276B:f{105|130|0.3|1.00000006|100.000003}
// PON_FIXTURE gunscript: stub=0x00021E6B:f{1|0.75|1.3333333333} stub=0x0002E0BA:0x40300100 deref=0x0002B6B9:6:4
// PON_TEST: use=gunscript
PON_FUNC(0x0003175A) s32 WS_GunScript(GamePointers* gp, WsActor* w, WsScriptState* state, WsWeaponFX* fx) {
    WsActor* h = NULL;
    WsActor* holder = w->m_3F4;
    if (holder != NULL) {
        h = holder;
        if (!(holder->flags88 & 0x40000) || (w->flags88 & 4)) {
            w->matrix = holder->matrix;
            *(u32*)&w->pos.x = *(u32*)&holder->matrix.m[12];
            *(u32*)&w->pos.y = *(u32*)&holder->matrix.m[13];
            *(u32*)&w->pos.z = *(u32*)&holder->matrix.m[14];
            w->pos.x = w->pos.x - holder->matrix.m[8] * 50.0f;
            w->pos.z = w->pos.z - holder->matrix.m[10] * 50.0f;
            x87 y = holder->EyeHeight_0002276B() + (x87)w->pos.y;
            *(u32*)&w->matrix.m[12] = *(u32*)&w->pos.x;
            w->pos.y = (f32)y;
            w->matrix.m[13] = (f32)y;
            *(u32*)&w->matrix.m[14] = *(u32*)&w->pos.z;
        }
    }
    if (fx == NULL)
        w->m_094 = -1;
    if (w->m_094 == -1)
        return 0;
    if (w->m_094 == 0) {
        state->brain->m_0B8 = 8;
        state->brain->m_180 = 0.0f;
        state->brain->m_184 = (f32)fx->stats->m_40;
    }
    WS_WeaponSoundPos(gp, w, state, fx, 0);
    if (g_wsLastStep_002EECC0 != 0 && w->m_3F4 != NULL && (w->m_3F4->flags88 & 0x20000) && !(w->m_class->flags & 4)) {
        if (w->flags88 & 0x8000) {
            if (w->flags88 & 0x80000)
                w->flags88 &= ~0x8000u;
            w->flags88 |= 0x80000;
        } else {
            w->flags88 &= ~0x80000u;
        }
    }
    if (w->m_3F4 != NULL && (w->flags88 & 0x40000000)) {
        WS_HandleWeaponDrop(gp, w, state, fx);
        if (w->weaponFX->m_174 != NULL) {
            w->weaponFX->m_174->Stop_0013054B(1);
            w->weaponFX->m_174 = NULL;
        }
        if (w->weaponFX->m_178 != NULL) {
            w->weaponFX->m_178->Stop_0013054B(1);
            w->weaponFX->m_178 = NULL;
        }
    }
    if (w->m_3F4 == NULL && *w->Reserve_0002B7FC() <= 0 && w->weaponFX->ammo <= 0)
        WS_DroppedWeaponAge(gp, w, state, fx);
    else
        fx->m_98 = 0.0f;
    if (fx->m_14 > 0.0f) {
        if (w->m_3F4 != NULL) {
            x87 k = w->m_3F4->ai->ChainMax238();
            fx->m_14 = (f32)((x87)fx->m_14 - (x87)g_wsViewport_002EEC5C->frameTime / (x87)g_wsFrameTime_002EECA4 * k);
        } else {
            fx->m_14 = fx->m_14 - g_wsViewport_002EEC5C->frameTime / g_wsFrameTime_002EECA4;
        }
    }
    if (!(w->flags88 & 4)) {
        if (w->m_3F4 != NULL) {
            u8 aimed = 0;
            if (w->m_3F4 != (WsActor*)g_gamePointers->playerActor)
                aimed = WS_Fn_0008BABB(w, fx);
            holder = w->m_3F4;
            if ((!(holder->m_0A0 & 0x80000000) && w->m_3E8 != NULL && (u32)w->m_3E8 + 0x18 != 0 &&
                 w->m_3E8->m_08 != 0) ||
                (holder != NULL && holder == (WsActor*)g_gamePointers->playerActor && holder->aim != NULL &&
                 holder->aim->m_08 != 0))
                aimed = 1;
            w->flags88 &= ~0x2000u;
            if (w->weaponFX->ammo <= 0)
                w->flags88 |= 0x2000;
            void** glow = fx->glow;
            s32 i = 12;
            do {
                WS_StopEffect_0002B709(*glow, 1);
                *glow = NULL;
                glow++;
            } while (--i != 0);
            s16 ammo;
            if (w->m_3F4 != NULL && !(w->m_3F4->flags88 & 0x20000) && (ammo = w->weaponFX->ammo) <= 0 &&
                (w->flags88 & 0x8000)) {
                s32 n = fx->stats->m_30 - ammo;
                if (h != NULL && h->brain != NULL && h->brain->m_188 != 0) {
                    if (*w->Reserve_0002B7FC() < n)
                        n = *w->Reserve_0002B7FC();
                    *w->Reserve_0002B7FC() -= (s16)n;
                }
                w->weaponFX->ammo += (s16)n;
            }
            if (w->weaponFX->ammo > 0 && (w->flags88 & 0x8000) && (w->flags88 & 0x10000)) {
                fx->m_14 = 0.0f;
                w->weaponFX->m_10 = -100.0f;
                w->flags88 &= ~0x10000u;
            }
            if (w->flags88 & 0x8000000)
                w->flags88 &= 0xFFFF7FFF;
            if (0.0f > w->weaponFX->m_10)
                w->weaponFX->m_10 = g_wsViewport_002EEC5C->frameTime / g_wsFrameTime_002EECA4 + w->weaponFX->m_10;
            if (w->weaponFX->m_10 > 0.0f) {
                w->flags88 &= 0xF7FE7FFF;
                WsWeaponFX* wfx = w->weaponFX;
                x87 k = w->m_3F4->ai->ChainMax238();
                wfx->m_10 = (f32)((x87)wfx->m_10 - (x87)g_wsViewport_002EEC5C->frameTime / (x87)g_wsFrameTime_002EECA4 * k);
                if (w->weaponFX->m_10 <= 0.0f) {
                    w->weaponFX->m_10 = 0.0f;
                    s32 n = fx->stats->m_30 - w->weaponFX->ammo;
                    if (h != NULL && h->brain != NULL && h->brain->m_188 != 0) {
                        if (*w->Reserve_0002B7FC() < n)
                            n = *w->Reserve_0002B7FC();
                        *w->Reserve_0002B7FC() -= (s16)n;
                    }
                    w->weaponFX->ammo += (s16)n;
                }
            } else {
                u32 flags = w->flags88;
                if ((flags & 0x10000) && fx->m_14 <= 0.0f) {
                    if (h != NULL && h->brain != NULL && h->brain->m_188 == 0)
                        *w->Reserve_0002B7FC() = (s16)fx->stats->m_2C;
                    WS_WeaponReload(gp, w, state);
                    w->flags88 &= ~0x10000u;
                } else if (flags & 0x8000000) {
                    if (WS_WeaponStuckInGeometry(w, &fx->muzzle))
                        w->flags88 &= 0xF7FFFFFF;
                    if (!(w->flags88 & 0x10000000)) {
                        if (g_wsLastStep_002EECC0 != 0) {
                            WsActor* target;
                            if (h != NULL && h->brain != NULL && (target = h->brain->target) != NULL &&
                                target->m_498 != 0)
                                target->brain->Fn_0008D61F(h, (s16)fx->m_94);
                            WS_WeaponShot(gp, w, state, fx, (u8)((w->m_3F4->flags88 >> 17) & 1), aimed,
                                          w->m_class->category == 0x11);
                            WS_MuzzleEffects(gp, w, state, fx, (u8)((w->m_3F4->flags88 >> 17) & 1), NULL);
                            if (h != NULL && h->ai != NULL)
                                h->ai->m_6C4 = 30.0f;
                            if (!(w->m_3F4->flags88 & 0x20000) ||
                                (g_debugSettings->m_0B0 == 0 && !(g_gamePointers->m_1D0 & 1)))
                                w->weaponFX->ammo--;
                            s16* ammoPtr = &w->weaponFX->ammo;
                            if (*ammoPtr < 0)
                                *ammoPtr = 0;
                            w->m_3F4->m_45C = w->m_3F4->m_098;
                            w->m_3F4->kills++;
                            w->flags88 &= 0xF7FFFFFF;
                            *(u8*)&fx->m_94 |= 2;
                        }
                        if (w->m_3F4->flags88 & 0x20000)
                            fx->m_14 = (f32)(WS_BrainStat_00021E6B(h->brain, 15) * (x87)fx->stats->m_34);
                        else
                            fx->m_14 = (f32)(WS_BrainStat_00021E6B(h->brain, 15) * (x87)fx->stats->m_38);
                    }
                } else if ((flags & 0x8000) && fx->m_14 <= 0.0f) {
                    if (g_wsLastStep_002EECC0 != 0) {
                        w->flags88 &= 0xFFFF7FFF;
                        if (!(flags & 0x2000000)) {
                            w->flags88 |= 0x8000000;
                            w->m_3F4->m_45C = w->m_3F4->m_098;
                            u32 f2 = w->flags88;
                            if (!(f2 & 0x1000000)) {
                                if (w->m_class->category == 0x11) {
                                    WsActor* hd = w->m_3F4;
                                    s32 action;
                                    if (hd->leftWeapon != NULL && hd->leftWeapon->weaponFX->stats->m_D4 != 0)
                                        action = (f2 & 0x800000) ? 0x650 : 0x651;
                                    else
                                        action = 0x652;
                                    WS_PlayAction_000AC5A0(hd, action, 1);
                                } else {
                                    WS_PlayAction_000AC5A0(w->m_3F4, (f2 & 0x800000) ? 0x650 : 0x651, 1);
                                }
                            }
                            WS_ShotEffects(gp, w, state, fx);
                        }
                    }
                } else if (!(flags & 0x8008000)) {
                    u16 f = fx->m_94;
                    if (f & 2) {
                        fx->m_94 = f & 0xFFFD;
                    } else {
                        fx->soundDelay = 0;
                        WS_StopLoopSound(fx);
                    }
                }
            }
            if (h != NULL && h->IsPlayer_000AF083() &&
                (g_debugSettings->m_0B0 != 0 || (g_gamePointers->m_1D0 & 1) || g_debugSettings->m_31C != 0)) {
                WsWeaponStats* stats = fx->stats;
                if (*w->Reserve_0002B7FC() < stats->m_30)
                    *w->Reserve_0002B7FC() = (s16)stats->m_30;
            }
        } else {
            if (w->m_094 != -1 && w->GetWeaponFX()->glow[0] == NULL &&
                (*w->Reserve_0002B7FC() > 0 || w->weaponFX->ammo > 0)) {
                WS_StartParticle_0002B6B9(0x1589, &w->pos, 0, NULL, 0x40800000, w->GetZone_000110A9(), (s32*)&fx->glow[0]);
                WS_StartParticle_0002B6B9(0x158A, &w->pos, 0, NULL, 0x40800000, w->GetZone_000110A9(), (s32*)&fx->glow[1]);
                WS_StartParticle_0002B6B9(0x158B, &w->pos, 0, NULL, 0x40800000, w->GetZone_000110A9(), (s32*)&fx->glow[2]);
                WS_StartParticle_0002B6B9(0x158C, &w->pos, 0, NULL, 0x40800000, w->GetZone_000110A9(), (s32*)&fx->glow[3]);
                WS_StartParticle_0002B6B9(0x158D, &w->pos, 0, NULL, 0x40800000, w->GetZone_000110A9(), (s32*)&fx->glow[4]);
                WS_StartParticle_0002B6B9(0x159E, &w->pos, 0, NULL, 0x40800000, w->GetZone_000110A9(), (s32*)&fx->glow[5]);
                fx->m_96 = 0;
            }
            WS_StopLoopSound(fx);
        }
    } else {
        void** glow = fx->glow;
        s32 i = 12;
        do {
            WS_StopEffect_0002B709(*glow, 1);
            *glow = NULL;
            glow++;
        } while (--i != 0);
        WS_StopLoopSound(fx);
        if (w->m_3F4 != NULL && (w->m_3F4->flags88 & 0x20000)) {
            if (w->weaponFX->ammo <= 0)
                w->flags88 |= 0x2000;
            s32 n = fx->stats->m_30 - w->weaponFX->ammo;
            if (*w->Reserve_0002B7FC() < n)
                n = *w->Reserve_0002B7FC();
            *w->Reserve_0002B7FC() -= (s16)n;
            w->weaponFX->ammo += (s16)n;
        }
    }
    if (g_debugSettings->m_314 == 0 && (holder = w->m_3F4) != NULL && (holder->flags88 & 0x20000)) {
        if (fx->m_A4 >= 15.0f && fx->m_96 == 1)
            fx->m_96 = 0;
        fx->m_A4 = g_wsViewport_002EEC5C->frameTime / g_wsFrameTime_002EECA4 + fx->m_A4;
    }
    return 0;
}

static inline void WS_SetShotSounds(WsWeaponFX* fx, s32 rec) {
    fx->shotSounds[0] = g_wsSoundIds_003069D0[rec].shotSounds[0];
    fx->shotSounds[1] = g_wsSoundIds_003069D0[rec].shotSounds[1];
    fx->shotSounds[2] = g_wsSoundIds_003069D0[rec].shotSounds[2];
    s16 last = g_wsSoundIds_003069D0[rec].shotSounds[3];
    fx->soundDelay = 0;
    fx->shotSounds[3] = last;
    fx->soundDelayPlayer = g_wsSoundIds_003069D0[rec].delayPlayer;
    fx->soundDelayOther = g_wsSoundIds_003069D0[rec].delayOther;
}

// The gun runners: on the first frame (+0x94 == 0) the weapon's fx is set up
// (muzzle offset, shot type, sounds of a weapon record, effects), then the gun
// script runs. var1 is written back from the state (var0 from its copy).
#define WS_GUN_PROLOGUE                                                                   \
    WsScriptState state;                                                                  \
    state.brain = actor->brain;                                                           \
    s32 v0 = var0;                                                                        \
    state.var1 = var1;                                                                    \
    state.var0 = v0;                                                                      \
    s32 n = actor->m_094;                                                                 \
    if (!((n > 0 && ((s32*)gp)[1] != 0) || n >= 0)) {                                     \
        actor->m_094 = 0;                                                                 \
        actor->m_098 = 0.0f;                                                              \
        return;                                                                           \
    }                                                                                     \
    WsWeaponFX* fx = actor->GetWeaponFX();
#define WS_GUN_EPILOGUE                                                                   \
    WS_GunScript(gp, actor, &state, fx);                                                  \
    var0 = v0;                                                                            \
    var1 = state.var1;

// PON_FIXTURE gun: conv=thiscall args=ptr,ptr ret=void seeds=96 poke=0x40100194:{0|5|0|-1|0x80000000|1} poke=0x40000104:{0|1}
// PON_FIXTURE gun: poke=0x4F000100:int poke=0x4F000104:int poke=0x4010026C:0x40800000 stub=0x0002E0BA:0x40900000
// PON_FIXTURE gun: poke=0x003069D0:0x40A00000 deref=0x0003175A:2@0x10:4 deref=0x0003175A:2@0x1C:8

// PON_TEST: use=gun
PON_FUNC(0x00035CA8) void WsLocalVars::RunGun_00035CA8(GamePointers* gp, WsActor* actor) {
    WS_GUN_PROLOGUE
    if (actor->m_094 == 0) {
        fx->muzzle.x = 0.0f;
        fx->muzzle.y = 4.0f;
        fx->muzzle.z = 20.2f;
        fx->m_0C = 0x1E9C;
        fx->shotType = 4;
        fx->m_0E = -1;
        WS_SetShotSounds(fx, 0);
        fx->effectHit = 0x4B4;
        fx->effectHitAlt = 0x4B5;
        fx->effectMuzzle = 0x194;
        fx->m_52 = -1;
        fx->fireEffects[0] = 0x1240;
        fx->fireEffects[1] = 0x192;
        fx->fireEffects[2] = 0x193;
        fx->fireEffects[3] = 0x195;
        fx->fireEffects[4] = 0x196;
        fx->fireEffects[5] = 0x2B2;
        fx->fireEffects[6] = -1;
        fx->effectMuzzle2 = -1;
        fx->m_4A = -1;
        fx->m_94 = 0xC;
    }
    WS_GUN_EPILOGUE
}

// PON_TEST: use=gun
PON_FUNC(0x00035E13) void WsLocalVars::RunGun_00035E13(GamePointers* gp, WsActor* actor) {
    WS_GUN_PROLOGUE
    if (actor->m_094 == 0) {
        fx->muzzle.x = 0.0f;
        fx->muzzle.y = 4.0f;
        fx->muzzle.z = 20.2f;
        fx->m_0C = 0x1E9C;
        fx->shotType = 4;
        fx->m_0E = -1;
        WS_SetShotSounds(fx, 1);
        fx->effectHit = 0x4B4;
        fx->effectHitAlt = 0x4B5;
        fx->effectMuzzle = 0x12AD;
        fx->m_52 = -1;
        fx->fireEffects[0] = 0x12A9;
        fx->fireEffects[1] = 0x12AA;
        fx->fireEffects[2] = 0x12AC;
        fx->fireEffects[3] = 0x12AE;
        fx->fireEffects[4] = 0x12AF;
        fx->fireEffects[5] = 0x12AB;
        fx->fireEffects[6] = -1;
        fx->effectMuzzle2 = -1;
        fx->m_4A = -1;
        fx->m_94 = 0xC;
    }
    WS_GUN_EPILOGUE
}

// PON_TEST: use=gun
PON_FUNC(0x00035F90) void WsLocalVars::RunGun_00035F90(GamePointers* gp, WsActor* actor) {
    WS_GUN_PROLOGUE
    if (actor->m_094 == 0) {
        fx->muzzle.x = 0.0f;
        fx->muzzle.y = 6.3f;
        fx->muzzle.z = 80.0f;
        fx->m_0C = 0x1E9E;
        fx->shotType = 4;
        fx->m_0E = -1;
        WS_SetShotSounds(fx, 2);
        fx->effectHit = 0x4B4;
        fx->effectHitAlt = 0x4B5;
        fx->effectMuzzle = 0x132E;
        fx->m_52 = -1;
        fx->fireEffects[0] = 0x132C;
        fx->fireEffects[1] = 0x132D;
        fx->fireEffects[2] = 0x1A9;
        fx->fireEffects[3] = 0x1AA;
        fx->fireEffects[4] = 0x1287;
        fx->fireEffects[5] = 0x1288;
        fx->fireEffects[6] = 0x1289;
        fx->fireEffects[7] = 0x128A;
        fx->fireEffects[8] = 0x128B;
        fx->fireEffects[9] = 0x128C;
        fx->fireEffects[10] = -1;
        fx->effectMuzzle2 = 0x132F;
        fx->m_4A = -1;
        fx->m_94 = 0xC;
    }
    WS_GUN_EPILOGUE
}

// PON_TEST: use=gun
PON_FUNC(0x00036127) void WsLocalVars::RunGun_00036127(GamePointers* gp, WsActor* actor) {
    WS_GUN_PROLOGUE
    if (actor->m_094 == 0) {
        fx->muzzle.x = 0.0f;
        fx->muzzle.y = 6.3f;
        fx->muzzle.z = 42.5f;
        fx->m_0C = 0x1E9E;
        fx->shotType = 4;
        fx->m_0E = -1;
        WS_SetShotSounds(fx, 3);
        fx->effectHit = 0x4B4;
        fx->effectHitAlt = 0x4B5;
        fx->effectMuzzle = 0x133A;
        fx->m_52 = -1;
        fx->fireEffects[0] = 0x1338;
        fx->fireEffects[1] = 0x1339;
        fx->fireEffects[2] = 0x133C;
        fx->fireEffects[3] = 0x133D;
        fx->fireEffects[4] = 0x1332;
        fx->fireEffects[5] = 0x1333;
        fx->fireEffects[6] = 0x1334;
        fx->fireEffects[7] = 0x1335;
        fx->fireEffects[8] = 0x1336;
        fx->fireEffects[9] = 0x1337;
        fx->fireEffects[10] = -1;
        fx->effectMuzzle2 = 0x133B;
        fx->m_4A = -1;
        fx->m_94 = 0xC;
    }
    WS_GUN_EPILOGUE
}

// PON_TEST: use=gun
PON_FUNC(0x000362BE) void WsLocalVars::RunGun_000362BE(GamePointers* gp, WsActor* actor) {
    WS_GUN_PROLOGUE
    if (actor->m_094 == 0) {
        fx->muzzle.x = 0.0f;
        fx->muzzle.y = 6.3f;
        fx->muzzle.z = 42.5f;
        fx->m_0C = 0x1E9C;
        fx->shotType = 4;
        fx->m_0E = -1;
        WS_SetShotSounds(fx, 4);
        fx->effectHit = 0x4B4;
        fx->effectHitAlt = 0x4B5;
        fx->effectMuzzle = 0x12B7;
        fx->m_52 = -1;
        fx->fireEffects[0] = 0x12BE;
        fx->fireEffects[1] = 0x12B4;
        fx->fireEffects[2] = 0x12B6;
        fx->fireEffects[3] = 0x12B8;
        fx->fireEffects[4] = 0x12B9;
        fx->fireEffects[5] = 0x12B5;
        fx->fireEffects[6] = -1;
        fx->effectMuzzle2 = -1;
        fx->m_4A = -1;
        fx->m_94 = 0xC;
    }
    WS_GUN_EPILOGUE
}

// PON_TEST: use=gun
PON_FUNC(0x0003643B) void WsLocalVars::RunGun_0003643B(GamePointers* gp, WsActor* actor) {
    WS_GUN_PROLOGUE
    if (actor->m_094 == 0) {
        fx->muzzle.x = 0.0f;
        fx->muzzle.y = 4.4f;
        fx->muzzle.z = 82.0f;
        fx->m_0C = 0x1E9D;
        fx->shotType = 4;
        fx->m_0E = -1;
        WS_SetShotSounds(fx, 5);
        fx->effectHit = 0x4B4;
        fx->effectHitAlt = 0x4B5;
        fx->effectMuzzle = 0x19D;
        fx->m_52 = -1;
        fx->fireEffects[0] = 0x1241;
        fx->fireEffects[1] = 0x1242;
        fx->fireEffects[2] = 0x1246;
        fx->fireEffects[3] = 0x1247;
        fx->fireEffects[4] = 0x1248;
        fx->fireEffects[5] = 0x1249;
        fx->fireEffects[6] = 0x1260;
        fx->fireEffects[7] = 0x1285;
        fx->fireEffects[8] = 0x1286;
        fx->fireEffects[9] = -1;
        fx->effectMuzzle2 = -1;
        fx->m_4A = -1;
        fx->m_94 = 0xC;
    }
    WS_GUN_EPILOGUE
}

// PON_TEST: use=gun
PON_FUNC(0x00036C36) void WsLocalVars::RunGun_00036C36(GamePointers* gp, WsActor* actor) {
    WS_GUN_PROLOGUE
    if (actor->m_094 == 0) {
        fx->muzzle.x = 0.0f;
        fx->muzzle.y = 4.4f;
        fx->muzzle.z = 73.4f;
        fx->m_0C = 0x1370;
        fx->m_0E = 0x12BF;
        fx->shotType = 0xBD;
        WS_SetShotSounds(fx, 8);
        fx->effectHit = -1;
        fx->effectHitAlt = -1;
        fx->effectMuzzle = -1;
        fx->m_52 = -1;
        fx->fireEffects[0] = 0x1371;
        fx->fireEffects[1] = 0x1372;
        fx->fireEffects[2] = -1;
        fx->effectMuzzle2 = -1;
        fx->m_4A = -1;
        fx->m_94 = 0xC;
    }
    WS_GUN_EPILOGUE
}

// PON_TEST: use=gun
PON_FUNC(0x00036D97) void WsLocalVars::RunGun_00036D97(GamePointers* gp, WsActor* actor) {
    WS_GUN_PROLOGUE
    if (actor->m_094 == 0) {
        fx->muzzle.x = 0.0f;
        fx->muzzle.y = 4.4f;
        fx->muzzle.z = 73.4f;
        fx->m_0C = 0x10CA;
        fx->shotType = 0x18;
        fx->m_0E = -1;
        WS_SetShotSounds(fx, 6);
        fx->effectHit = -1;
        fx->effectHitAlt = -1;
        fx->effectMuzzle = -1;
        fx->m_52 = -1;
        fx->fireEffects[0] = 0x10C9;
        fx->fireEffects[1] = 0x10CB;
        fx->fireEffects[2] = -1;
        fx->effectMuzzle2 = -1;
        fx->m_4A = -1;
        fx->m_94 = 0xC;
    }
    WS_GUN_EPILOGUE
}

// MainScript.cpp: rand() % n, 0 for n == 0.
s32 WS_RandomMod_0002C89F(s32 n);
PON_REF(0x0002C89F, &WS_RandomMod_0002C89F);
// ---- the bullet's flight -----------------------------------------------------------------
// Declared with their mappings further down (grenades, charge gun).
void WS_Fn_000B2F4F(WsActor* actor);
u8 WS_ProjectileHit_000B3285(WsActor* actor, s32 sound, s32 a3);
x87 WS_DistanceSq_00017DC0(const Vec3* a, const Vec3* b);
// The "bulletAttractor" list (MainScript.cpp's code before this file): {head,
// count}; the constructor (0x0002C194) clears it, the destructor (0x0002C19E)
// frees its nodes through the platform free callback. Mapped by mangled name in
// config/symbols.d/WeaponScript.tsv.
struct WsAttractorList {
    void* head;
    s32 count;

    WsAttractorList();
    ~WsAttractorList();
    // The nearest attractor whose capture distance (+0x54) the frame's path
    // passes within `range`: its position (+0x38) and the closest point.
    u8 Nearest_0002C273(Vec3* pos, Vec3* closest, const Mat4* frame, f32 range);
};
PON_REF(0x0002C273, &WsAttractorList::Nearest_0002C273);
// Collects the attractor triggers (type 0x27) of the zone and of the zone at the
// end of the bullet's path (`range` along the frame's forward axis).
void WS_FindAttractors_0002C701(void* zone, const Mat4* frame, WsAttractorList* list, f32 range);
PON_REF(0x0002C701, &WS_FindAttractors_0002C701);
// Actor helpers of other files (names of other translation units where known).
void WS_Fn_0015ED61(WsActor* actor);   // Actor_Fn_0015ED61: called for a bullet in focus mode
PON_REF(0x0015ED61, &WS_Fn_0015ED61);
void WS_Fn_0015EAAA(WsActor* actor);   // Actor_Fn_0015EAAA: called for a removed bullet
PON_REF(0x0015EAAA, &WS_Fn_0015EAAA);
// Moves an effect to a position (mode 1 / 2 / else pick 0x0012FF28 / 0x00130131 / 0x0012FE9E).
void WS_MoveEffect_0002BB14(WsEmitter* effect, const Vec3* pos, s32 mode);
PON_REF(0x0002BB14, &WS_MoveEffect_0002BB14);
// The hit sound of a victim (kind 4 for bullets) by its class (+0x44) in the table at 0x003069D8.
void WS_HitSound_0002D2A3(WsActor* victim, s32 kind, WsActor* bullet);
PON_REF(0x0002D2A3, &WS_HitSound_0002D2A3);
// AIHeader.h's AI_FlatFacing_00022DA9: the actor's facing in the XZ plane.
Vec2* WS_FlatFacing_00022DA9(Vec2* out, WsActor* actor);
PON_REF(0x00022DA9, &WS_FlatFacing_00022DA9);
// A background object's helpers (gameRimExe*.cpp names: Obj_Activate, BgObj_StartAnim).
void WS_ObjActivate_000C3260(struct WsBgObj* object);
PON_REF(0x000C3260, &WS_ObjActivate_000C3260);
void WS_ObjFn_0002AD5F(struct WsBgObj* object, f32 a, f32 b, f32 c);
PON_REF(0x0002AD5F, &WS_ObjFn_0002AD5F);
void WS_ObjStartAnim_0002AD86(struct WsBgObj* object, s32 anim);
PON_REF(0x0002AD86, &WS_ObjStartAnim_0002AD86);

// More of the player object (SX3Player.h's CSX3Player methods).
PON_REF(0x00047E57, &WsPlayer::TurnActorToPoint7C_00047E57);
PON_REF(0x00047F4D, &WsPlayer::DeflectActor_00047F4D);
PON_REF(0x000480A2, &WsPlayer::StopActorNear8C_000480A2);
PON_REF(0x00048399, &WsPlayer::IsPlayerFlag5D5_00048399);
PON_REF(0x00048C94, &WsPlayer::SlowActor_00048C94);

// A background object as a bullet damages it (actor-like; names descriptive).
struct WsBgObjState {
    f32 m_00;                    // 0x00: must be 0 for flag 0x80000 objects to break
    u8 m_04[0x0C - 0x04];
    u32 flags;                   // 0x0C: 0x20000 breakable, 0x80000 only when +0x00 is 0
};
struct WsBgObjAnim {
    u8 m_00[0x4C];
    WsBgObjState* state;         // 0x4C
};
struct WsBgObj {
    u8 m_00[0x50];
    u32 flags;                   // 0x50: 0x10000000 bullets damage it; 0x2000 / not 0x40000: it can break
    u8 m_54[0x64 - 0x54];
    WsBgObjAnim* anim;           // 0x64
    u8 m_68[0x70 - 0x68];
    s16 health;                  // 0x70: lowered by a quarter of a bullet's damage
    u8 m_72[0x80 - 0x72];
    s32* body;                   // 0x80: physics body (pushed when *body is neither 0 nor -1)
};
PON_OFFSET(WsBgObj, health, 0x70);
PON_OFFSET(WsBgObj, body, 0x80);
struct WsViewCamera {
    u8 m_000[0x2D4];
    s32 mode;                    // 0x2D4
};

// Never written in this build (the only reference is the read below): bullets
// push and break background objects only while it is set (a debug switch).
PON_DATA(0x002EB72C) static u8 s_bulletsHitObjects;

static inline void WS_StopBulletEffects(WsBulletInfo* info) {
    if (info->trail != NULL) {
        WS_StopEffect_0002B709(info->trail, 1);
        info->trail = NULL;
    }
    if (info->trail2 != NULL) {
        WS_StopEffect_0002B709(info->trail2, 1);
        info->trail2 = NULL;
    }
    if (info->m_08 != NULL) {
        WS_StopEffect_0002B709(info->m_08, 0);
        info->m_08 = NULL;
    }
    if (info->m_0C != NULL) {
        WS_StopEffect_0002B709(info->m_0C, 0);
        info->m_0C = NULL;
    }
    if (info->sound != -1) {
        WS_SoundEnsure_00022E10();
        ((WsSoundEngine2*)g_wsSound_002EA6D8)->Fn_000CB2B9(info->sound, 2, 0, 0, 0);
        WS_SoundEnsure_00022E10();
        ((WsSoundEngine2*)g_wsSound_002EA6D8)->Fn_000CABF9(info->sound, 2);
        info->sound = -1;
    }
}

static inline u8 WS_PlayerInFocus() {
    WsActor* player = (WsActor*)g_gamePointers->playerActor;
    return player != NULL && (player->ai->flags5D4 & 0x100);
}

// The bullet's flight. First frame: in focus mode (or with gamepointers flag
// 0x400) 0x0015ED61 runs for the bullet; the nearest "bulletAttractor" within
// range turns the bullet towards it (a new frame from the direction and the up
// axis); outside focus mode the two trail effects (info +0x30 / +0x32) are
// attached. Later frames move the sound with the bullet and drop the trails in
// focus mode. Every frame: flags88 bit 1, the player's bullet-time hooks
// (SlowActor, TurnActorToPoint7C for info +0x60 bits 2-3, DeflectActor,
// StopActorNear8C), the move along the forward axis by the speed (+0x14) and
// the following effects (+0x08 / +0x0C; the second is tested through the
// first, an original slip). Past its range (+0x18, age * speed) the bullet is
// removed; otherwise a hit (0x000B3285, near / far sound of info +0x28..+0x2E)
// on an actor (+0x400) deals the damage of the shooter's class (player: index
// 1) minus the loss over the distance, at least +0x62, scaled by the victim's
// stat 4 and the shooter's stat 2 (15% for 0x0009C298), unless the victim
// deflects it, is immune (AI +0x294 == 0) or the bullet's brain flag 14 is
// set; 0xB2 / 0xB7 victims spark (0x387-0x389). With flags88 bit 9 the bullet
// alerts nearby actors (500 units), hits the scenery (0x00030487) unless info
// +0x60 bit 6, ends its effects and spawns an impact; with the debug switch
// 0x002EB72C it also pushes and damages a background object. Otherwise it
// stays at +0xE4. Info +0x60 bit 2 bullets live for 300 frames.
// PON_FIXTURE flight: args=ptr,0x40100100,0x40200100,{0x40300100|0x40300100|0x40300100|0x40300100|0x40300100|0} ret=int
// PON_FIXTURE flight: seeds=1200 poke=0x40100194:{0|0|5|5|5|301|300|-1} poke=0x40100198:{0|0x3F800000|0x40400000|0x41200000|0x7FC00000|0x40E00000|0x40E00000}
// PON_FIXTURE flight: poke=0x40100188:{0|0x200|0x200|0x200|2} poke=0x4010018C:{0|0x800} poke=0x40100248:{0xB9|0x10}
// PON_FIXTURE flight: poke=0x40100160:float poke=0x40100164:float poke=0x40100168:float poke=0x401001CC:float
// PON_FIXTURE flight: poke=0x401001D0:float poke=0x401001D4:float poke=0x401001E4:float poke=0x401001E8:float poke=0x401001EC:float
// PON_FIXTURE flight: poke=0x401002A0:int poke=0x401002B0:0x40900000 poke=0x409000E0:{0x40A00000|0x40A00000|0x40A00000|0}
// PON_FIXTURE flight: poke=0x401004F8:{0x40B00000|0x40B00000|0} poke=0x40B00088:{0|0x20000} poke=0x40B0016C:{0x40C00000|0}
// PON_FIXTURE flight: poke=0x40B0024C:int poke=0x40C0005C:0x40D00000 poke=0x40100500:0x40E00000
// PON_FIXTURE flight: poke=0x40E00178:{0x40F00000|0x40F00000|0} poke=0x40F00294:{0x3F800000|0x3F800000|0|0x7FC00000}
// PON_FIXTURE flight: poke=0x40E00144:{0x41000000|0x41000000|0} poke=0x4100002C:{0xB2|0xB7|0x12|0x12}
// PON_FIXTURE flight: poke=0x40E0016C:{0x41100000|0x41100000|0} poke=0x4110005C:0x41200000 poke=0x41200330:{0x4000|0}
// PON_FIXTURE flight: poke=0x41200324:{0x1010|0|0x10} poke=0x41200098:{3|0|3} poke=0x40100538:0x40300100
// PON_FIXTURE flight: poke=0x40300100:{0|0x41300000} poke=0x40300104:{0x41310000|0} poke=0x40300108:{0|0x41320000}
// PON_FIXTURE flight: poke=0x4030010C:{0x41330000|0} poke=0x40300110:{-1|7}
// PON_FIXTURE flight: poke=0x40300114:{0x41200000|0x41200000|0x3F000000|0x42C80000|0x40400000|0x3DCCCCCD}
// PON_FIXTURE flight: poke=0x40300118:{100|30|100|0xFFFFFF00|0|1000|1}
// PON_FIXTURE flight: poke=0x4030011C:{0x41400000|0x42200000|0x42C80000|0x42200000|0x80000000|0x3DCCCCCD|0xC1200000}
// PON_FIXTURE flight: poke=0x40300120:{0x41400000|0x42200000|0x42C80000|0x42200000|0x80000000|0x3DCCCCCD|0xC1200000}
// PON_FIXTURE flight: poke=0x40300124:{0x41400000|0x42200000|0x42C80000|0x42200000|0x80000000|0x3DCCCCCD|0xC1200000}
// PON_FIXTURE flight: poke=0x40300128:int poke=0x4030012C:int poke=0x40300130:int poke=0x4030013C:float poke=0x40300140:float
// PON_FIXTURE flight: poke=0x40300144:float poke=0x40300160:{0|4|0x40|0xC|0x00640044|0xFFFB0000|0x00050008}
// PON_FIXTURE flight: poke=0x40300164:{0x3D4CCCCD|0|0x3F800000} poke=0x40300168:{0|0x41400000} poke=0x41400010:float
// PON_FIXTURE flight: poke=0x002EEC54:0x41500000 poke=0x41500144:{0x41600000|0x41600000|0} poke=0x41600178:0x41700000
// PON_FIXTURE flight: poke=0x417005D4:{0|0x100} poke=0x41500000:{0|0x400} poke=0x4150014C:{0x41800000|0}
// PON_FIXTURE flight: poke=0x41800080:{0x41900000|0x40B00000|0} poke=0x41900080:0 poke=0x40B00080:0
// PON_FIXTURE flight: poke=0x4180016C:{0x41A00000|0} poke=0x4190016C:0x41A00000 poke=0x415001BC:0x41B00000
// PON_FIXTURE flight: poke=0x002CF220:0x41C00000 poke=0x41C00078:{0|0x01000000} poke=0x002EA6D8:0x41D00000
// PON_FIXTURE flight: poke=0x002EEC5C:0x41E00000 poke=0x41E00288:0x41F00000 poke=0x41F002D4:{6|3|4|1}
// PON_FIXTURE flight: poke=0x002EB72C:{0|1|1|1} poke=0x40A00050:{0x10000000|0x10002000|0x10042000|0|0x10002000}
// PON_FIXTURE flight: poke=0x40A00064:{0x42000000|0x42000000|0} poke=0x4200004C:{0x42100000|0} poke=0x4210000C:{0x20000|0xA0000|0}
// PON_FIXTURE flight: poke=0x42100000:{0|0x3F800000} poke=0x40A00070:{100|5|0} poke=0x40A00080:{0x42200000|0}
// PON_FIXTURE flight: poke=0x42200000:{1|0|-1} poke=0x002EB710:0x42300000 poke=0x423015B8:int poke=0x423015BC:float
// PON_FIXTURE flight: poke=0x423015C0:int poke=0x423015C4:{0|1}
// PON_FIXTURE flight: stub=0x0002C273:{0|1} out=0x0002C273:0:float out=0x0002C273:0@4:float out=0x0002C273:0@8:float
// PON_FIXTURE flight: execute=0x00023E46 execute=0x00113317 execute=0x0011012B stub=0x000B3285:{0|1|1}
// PON_FIXTURE flight: stub=0x0002E0D8:{0|0|1} stub=0x0002E26C:f{0|0.25|-0.5|1.5|0.3333333333} stub=0x00021E6B:f{1|0.5|1.3333333333}
// PON_FIXTURE flight: stub=0x0009C298:{0|1} stub=0x00048399:{0|1} stub=0x000AF083:{0|1}
// PON_FIXTURE flight: out=0x00022DA9:0:float out=0x00022DA9:0@4:float stub=0x00112CEF:f{0|90.5|-45.25|179.99999999}
// PON_FIXTURE flight: stub=0x00017DC0:f{0|1000|250000|300000|1e9} deref=0x0002B6B9:3:64 deref=0x00103D7E:1:12
// PON_FIXTURE flight: deref=0x00103D7E:2:12 deref=0x00112CEF:ecx:8 deref=0x00017DC0:0:12
// PON_TEST: use=flight
PON_FUNC(0x0003071E) s32 WS_BulletFlight(GamePointers* gp, WsActor* b, WsScriptState* state, WsBulletInfo* info) {
    if (info == NULL) {
        b->m_094 = -1;
        return 0;
    }
    if (b->m_094 == 0) {
        WsActor* player = (WsActor*)g_gamePointers->playerActor;
        if (player != NULL && ((player->ai->flags5D4 & 0x100) || (g_gamePointers->m_000 & 0x400)) &&
            !(b->m_08C & 0x800))
            WS_Fn_0015ED61(b);
        {
            WsAttractorList list;
            WS_FindAttractors_0002C701(b->zone, &b->matrix, &list, (f32)(u32)info->m_18);
            Vec3 at;
            Vec3 closest;
            if (list.Nearest_0002C273(&at, &closest, &b->matrix, (f32)(u32)info->m_18)) {
                Vec3 dir;
                dir.x = at.x - b->pos.x;
                dir.y = at.y - b->pos.y;
                dir.z = at.z - b->pos.z;
                dir.Normalize_00023E46();
                Vec3 up;
                up.y = 1.0f;
                b->matrix.m[8] = 0.0f - dir.x;
                b->matrix.m[9] = dir.y;
                up.x = 0.0f;
                up.z = 0.0f;
                b->matrix.m[10] = 0.0f - dir.z;
                b->matrix.m[11] = 0.0f;
                Vec3 side;
                Vec3_Cross(&dir, &up, &side);
                Vec3_Cross(&dir, &side, &up);
                b->matrix.m[0] = side.x;
                b->matrix.m[1] = side.y;
                *(u32*)&b->matrix.m[12] = *(u32*)&b->pos.x;
                b->matrix.m[2] = side.z;
                b->matrix.m[4] = up.x;
                *(u32*)&b->matrix.m[13] = *(u32*)&b->pos.y;
                b->matrix.m[3] = 0.0f;
                b->matrix.m[5] = up.y;
                b->matrix.m[6] = up.z;
                b->matrix.m[7] = 0.0f;
                *(u32*)&b->matrix.m[14] = *(u32*)&b->pos.z;
                b->matrix.m[15] = 1.0f;
            }
            player = (WsActor*)g_gamePointers->playerActor;
            if (player != NULL && !(player->ai->flags5D4 & 0x100)) {
                WS_AttachEffect_000AFC62(b, info->m_30, 10, 1, &info->trail);
                WS_AttachEffect_000AFC62(b, info->m_32, 10, 1, &info->trail2);
            }
        }
    } else {
        if (info->sound != -1) {
            WS_SoundEnsure_00022E10();
            g_wsSound_002EA6D8->SetPosition_000CAF7C(info->sound, 2, b->pos.x, b->pos.y, b->pos.z);
        }
        if (WS_PlayerInFocus()) {
            if (info->trail != NULL) {
                WS_StopEffect_0002B709(info->trail, 1);
                info->trail = NULL;
            }
            if (info->trail2 != NULL) {
                WS_StopEffect_0002B709(info->trail2, 1);
                info->trail2 = NULL;
            }
        }
    }
    b->flags88 |= 2;
    if (g_wsPlayer_002CF220->m_7B != 0) {
        if (b->bulletInfo->m_60 & 0xC)
            g_wsPlayer_002CF220->TurnActorToPoint7C_00047E57(b);
    } else {
        g_wsPlayer_002CF220->SlowActor_00048C94(b, 0.0f);
        if (g_wsPlayer_002CF220->m_7B != 0 && (b->bulletInfo->m_60 & 0xC))
            g_wsPlayer_002CF220->TurnActorToPoint7C_00047E57(b);
    }
    g_wsPlayer_002CF220->DeflectActor_00047F4D(b);
    g_wsPlayer_002CF220->StopActorNear8C_000480A2(b);
    b->AdvanceAlongForward(info->m_14);
    if (info->m_08 != NULL) {
        WS_MoveEffect_0002BB14(info->m_08, &b->pos, 0);
        if (info->m_08 != NULL)
            info->m_08->SetSector_00130511(b->GetZone_000110A9());
    }
    if (info->m_08 != NULL) {
        WS_MoveEffect_0002BB14(info->m_0C, &b->pos, 0);
        if (info->m_0C != NULL)
            info->m_0C->SetSector_00130511(b->GetZone_000110A9());
    }
    if ((x87)b->m_098 * (x87)info->m_14 > (x87)(u32)info->m_18) {
        WS_StopBulletEffects(info);
        goto remove;
    }
    WS_Fn_000B2F4F(b);
    {
        f32 nearDist = info->m_14 * 1.1f;
        f32* extra = *(f32**)&info->m_68;
        if (extra != NULL && extra[4] > nearDist)
            nearDist = extra[4];
        WsActor* player = (WsActor*)g_gamePointers->playerActor;
        s32 sound;
        if (nearDist >= b->m_098 * info->m_14) {
            sound = info->sounds[2];
            if (player != NULL && (player->ai->flags5D4 & 0x100))
                sound = info->sounds[3];
        } else {
            sound = info->sounds[0];
            if (player != NULL && (player->ai->flags5D4 & 0x100))
                sound = info->sounds[1];
        }
        if (WS_ProjectileHit_000B3285(b, sound, 0)) {
            s32 idx = 2;
            if (b->shooter != NULL && (b->shooter->flags88 & 0x20000))
                idx = 1;
            f32 damage = info->damage[idx] - (b->m_098 + 1.0f) * info->m_14 * *(f32*)&info->m_64;
            u8 hurts = 1;
            f32 least = (f32)info->m_62;
            if (least > damage)
                damage = least;
            if (b->BrainFlag14()) {
                damage = 0.0f;
                hurts = 0;
            }
            WsActor* v = b->m_400;
            u8 deflected = 0;
            u8 immune = 0;
            if (v->ai != NULL && v->ai->m_294 == 0.0f)
                immune = 1;
            if (v->m_class != NULL && (v->m_class->type == 0xB2 || v->m_class->type == 0xB7)) {
                b->bulletInfo->start.y = b->bulletInfo->start.y + 100.0f;
                Mat4 m(b->matrix);
                Vec3* at = &b->bulletInfo->start;
                m.m[12] = at->x;
                m.m[13] = at->y;
                m.m[14] = at->z;
                WS_StartParticle_0002B6B9(0x387, at, 0, &m, 0x8000000, b->GetZone_000110A9(), NULL);
                WS_StartParticle_0002B6B9(0x388, &b->bulletInfo->start, 0, &m, 0x8000000, b->GetZone_000110A9(), NULL);
                WS_StartParticle_0002B6B9(0x389, &b->bulletInfo->start, 0, &m, 0x8000000, b->GetZone_000110A9(), NULL);
            }
            if (v->brain != NULL && ((v->brain->agent->m_330 >> 14) & 1) &&
                ((v->brain->agent->m_324 & 0x1010) || *(s32*)&v->brain->agent->m_98 == 3)) {
                if (b->type == 0xB9 && (u8)g_wsPlayer_002CF220->IsPlayerFlag5D5_00048399()) {
                    deflected = 0;
                } else {
                    WsAgent* agent = v->brain->agent;
                    if (*(s32*)&agent->m_98 == 3 && ((agent->m_330 >> 14) & 1)) {
                        deflected = 1;
                        Vec2 facing;
                        WS_FlatFacing_00022DA9(&facing, b);
                        facing.x = facing.x * -1.0f;
                        facing.y = facing.y * -1.0f;
                        v->ai->PlayEffect_00080328(0xCE5, 20.0f, (f32)facing.HeadingDegreesUnit());
                    }
                }
            }
            if (v->ai != NULL) {
                f32 resist = (f32)WS_Stat4Scaled(v);
                if (resist > 0.0f)
                    damage = (1.0f - resist) * damage;
            }
            if (!deflected && hurts && !immune) {
                v->m_3CC = (s32)damage;
                WS_HitSound_0002D2A3(v, 4, b);
                if (b->shooter != NULL) {
                    WsBrain* sb = b->shooter->brain;
                    if (sb != NULL) {
                        damage = (f32)(WS_BrainStat_00021E6B(sb, 2) * (x87)damage);
                        if (sb->agent->Check_0009C298(v->brain->agent))
                            damage = damage * 0.15f;
                    }
                }
                if (v->ai != NULL) {
                    v->ai->m_868 = 0x44;
                    v->ai->m_86C = 0.0f;
                    v->ai->m_870 = damage;
                    v->ai->m_874 = -1;
                    if (b->shooter != NULL)
                        v->ai->m_874 = b->shooter->m_14C;
                }
                b->Hit_0002746D(v, damage);
                if (v->IsPlayer_000AF083()) {
                    WsGrenadeStats* g = &g_wsGrenadeStats_002EB710[38];
                    WS_Pad1Rumble_0003A682(g->rumbleMotor, g->rumbleStrength, g->rumbleFrames, g->rumbleFade != 0, 0);
                }
                WS_BodyHitEffects(gp, b, state, info, 0);
                b->m_094 = -1;
                b->m_098 = -1.0f;
            }
        }
    }
    if (b->flags88 & 0x200) {
        Vec3 p;
        p.x = b->pos.x;
        p.y = b->pos.y;
        p.z = b->pos.z;
        for (WsActor* a = (WsActor*)g_gamePointers->m_14C; a != NULL; a = a->next) {
            if ((x87)250000.0f > WS_DistanceSq_00017DC0(&p, &a->pos) && a->brain != NULL && b->shooter != NULL &&
                a != b->shooter)
                a->brain->Fn_0008D61F(b->shooter, 8);
        }
        u8 f = info->m_60;
        if (f & 4) {
            if (b->m_094 > 300) {
                b->m_094 = -1;
                b->m_098 = -1.0f;
            }
        } else {
            if (!(f & 0x40))
                WS_BulletImpact(gp, b, state, info, 0);
            b->m_094 = -1;
            b->m_098 = -1.0f;
        }
        WS_StopBulletEffects(info);
        b->SpawnEffect(gp, 10.0f, info->damage[1], (s32)&b->pos);
        WsBgObj* obj;
        if (s_bulletsHitObjects != 0 && (obj = b->hit->object) != NULL && (obj->flags & 0x10000000)) {
            if (obj->body != NULL && *obj->body != 0 && *obj->body != -1) {
                Vec3 at;
                at.x = b->pos.x;
                at.y = b->pos.y;
                at.z = b->pos.z;
                f32 k = b->bulletInfo->damage[1] * b->bulletInfo->m_14 * 0.1f;
                Vec3 push;
                push.x = b->matrix.m[8] * k;
                push.y = b->matrix.m[9] * k;
                push.z = b->matrix.m[10] * k;
                ((WsCollisionWorld*)g_gamePointers->collisionWorld)->Impulse_00103D7E(obj, &at, &push);
            }
            WsBgObjAnim* anim;
            WsBgObjState* st;
            u32 sf;
            if ((obj->flags & 0x2000) && !(obj->flags & 0x40000) && (anim = obj->anim) != NULL &&
                (st = anim->state) != NULL && ((sf = st->flags) & 0x20000) &&
                (!(sf & 0x80000) || anim->state->m_00 == 0.0f)) {
                WS_ObjActivate_000C3260(obj);
                WS_ObjFn_0002AD5F(obj, 0.0f, -1.0f, 1.0f);
                WS_ObjStartAnim_0002AD86(obj, 2);
            }
            s32 idx = 2;
            if (b->shooter != NULL && (b->shooter->flags88 & 0x20000)) {
                s32 mode = g_wsViewport_002EEC5C->m_288->mode;
                idx = (mode == 6 || mode == 3 || mode == 4) ? 0 : 1;
            }
            f32* dmg = &info->damage[idx];
            f32 least = *dmg * 0.1f;
            f32 v = (f32)(((x87)1.0f - ((x87)b->m_098 + (x87)1.0f) * (x87)info->m_14 / (x87)(u32)info->m_18) *
                          (x87)*dmg);
            if (least > v)
                v = least;
            obj->health += (s16)(s32)(v * -0.25f);
            if (obj->health < 0)
                obj->health = 0;
        }
    } else {
        b->pos.x = b->m_0E4.x;
        b->pos.y = b->m_0E4.y;
        b->pos.z = b->m_0E4.z;
        b->matrix.m[12] = b->m_0E4.x;
        b->matrix.m[13] = b->m_0E4.y;
        b->matrix.m[14] = b->m_0E4.z;
        if (!(info->m_60 & 4))
            goto last;
        if (b->m_094 > 300)
            goto remove;
    }
    goto ending;
remove:
    b->m_094 = -1;
    b->m_098 = -1.0f;
ending:
    if (info->m_60 & 4) {
        WS_StopBulletEffects(info);
        WS_Fn_0015EAAA(b);
    }
last:
    if (b->m_094 == -1)
        WS_Fn_0015EAAA(b);
    return 0;
}

// Runner of a bullet: removed without info or fx; on its first frame the
// range loses a random part of up to a quarter (kept in var2), +0x18 is set and
// the bullet info is filled; then the flight runs.
// PON_TEST: conv=thiscall args=ptr,{0x40100100|0x40100100|0x40100100|0} ret=void seeds=128 poke=0x40100194:{0|0|5|-1|0x80000000}
// PON_TEST: poke=0x40000104:{0|1|1} poke=0x4F000100:int poke=0x4F000104:int stub=0x0002E0BA:{0x40800000|0x40800000|0}
// PON_TEST: poke=0x40100538:{0x40900000|0x40900000|0} poke=0x40800128:0x40A00000 poke=0x40A0003C:{0x447A0000|0x3F800000|0x42C80001|0xC2C80000}
// PON_TEST: poke=0x40A00040:int stub=0x0002C89F:{0|5|-1|0x7FFFFFFF|0x80000001} deref=0x0002FCEC:2@0x1C:8 deref=0x0003071E:2@0x1C:8
PON_FUNC(0x00035BAC) void WsLocalVars::RunBullet(GamePointers* gp, WsActor* bullet) {
    WsScriptState state;
    state.var0 = var0;
    state.var1 = var1;
    if (!((bullet == NULL || bullet->m_094 > 0) && ((s32*)gp)[1] != 0) && bullet->m_094 < 0) {
        bullet->m_094 = 0;
        bullet->m_098 = 0.0f;
        return;
    }
    WsWeaponFX* fx = bullet->GetWeaponFX();
    WsBulletInfo* info = bullet->bulletInfo;
    if (info == NULL)
        bullet->m_094 = -1;
    if (fx == NULL)
        bullet->m_094 = -1;
    if (bullet->m_094 == 0) {
        s32 r = WS_RandomMod_0002C89F((s32)(fx->stats->m_3C * 0.25f));
        var2 = r;
        info->m_14 = (f32)((x87)fx->stats->m_3C - (x87)(u32)r);
        info->m_18 = fx->stats->m_40;
        WS_SetupBulletInfo(gp, bullet, &state);
    }
    WS_BulletFlight(gp, bullet, &state, info);
    var0 = state.var0;
    var1 = state.var1;
}

// RimRunTimeManager::AddActorRim (rimRunTime.cpp): script by name hash.
struct WsRimRunTime {
    void AddActorRim_0012CC6A(u32 hash, WsActor* actor, s32 a3);
};
extern WsRimRunTime g_wsRimRunTime_0030F7B4;
PON_REF(0x0012CC6A, &WsRimRunTime::AddActorRim_0012CC6A);
PON_REF(0x0030F7B4, &g_wsRimRunTime_0030F7B4);

// Tracked operator new (SXAlloc.cpp, 0x00046D5B; it ignores the line). Declared
// non-throwing so that the result is tested for NULL before the constructor.
void* operator new(unsigned int size, const char* file, int line) throw();
// Empty in this build (DebugDrawSweep elsewhere): called after allocations with the
// object and its type name (hypothesis: an allocation-tracking hook).
void WS_TrackAlloc_00023ECD(void* object, const char* name);
PON_REF(0x00023ECD, &WS_TrackAlloc_00023ECD);
void WS_Fn_000B2F4F(WsActor* actor);
PON_REF(0x000B2F4F, &WS_Fn_000B2F4F);
// A projectile's collision test (hypothesis); true makes a grenade go off now.
u8 WS_ProjectileHit_000B3285(WsActor* actor, s32 sound, s32 a3);
PON_REF(0x000B3285, &WS_ProjectileHit_000B3285);

// A thrown grenade (record `rec` of GrenadeStats6.bin): on the first frame its
// fuse, size, bullet info (start position) and RIM script are set up; a trail
// effect runs; it explodes when the fuse ends or it hits something (unless a
// dud, info +0x60 bit 3): sound, the record's ten effects, the impulse, a kill
// count for the shooter, removal.
static inline void WS_GrenadeScript(WsLocalVars* self, GamePointers* gp, WsActor* g, s32 rec, s32 line,
                                    u32 rimHash, s32 soundOffset, s32 impulseId) {
    WsScriptState state;
    state.var0 = self->var0;
    state.var1 = self->var1;
    if (!((g == NULL || g->m_094 > 0) && ((s32*)gp)[1] != 0) && g->m_094 < 0) {
        g->m_094 = 0;
        g->m_098 = 0.0f;
        return;
    }
    WsGrenadeStats* gs = &g_wsGrenadeStats_002EB710[rec];
    if (g->m_094 == 0) {
        self->var2 = 0;
        g->m_090 = gs->fuse;
        g->m_class->m_54 = 20.0f;
        if (g->bulletInfo == NULL) {
            WsBulletInfo* info = new ("Z:\\M3\\Code\\Matrix\\Scripts\\WeaponScript.cpp", line) WsBulletInfo;
            g->bulletInfo = info;
            WS_TrackAlloc_00023ECD(info, "SX2BulletInfo");
        }
        WsBulletInfo* info = g->bulletInfo;
        *(u32*)&info->start.x = *(u32*)&g->matrix.m[12];
        *(u32*)&info->start.y = *(u32*)&g->matrix.m[13];
        *(u32*)&info->start.z = *(u32*)&g->matrix.m[14];
        g_wsRimRunTime_0030F7B4.AddActorRim_0012CC6A(rimHash, g, 0xA);
    }
    if (g->bulletInfo->trail == NULL)
        WS_StartParticle_0002B6B9(0x741, &g->pos, 0, NULL, 0, g->GetZone_000110A9(), (s32*)&g->bulletInfo->trail);
    if (g->m_094 != -1) {
        WS_Fn_000B2F4F(g);
        if (!(g_wsViewport_002EEC5C->frameTime / g_wsFrameTime_002EECA4 == 1.0f)) {
            if (g->flags88 & 0x200)
                g->m_090 = g->m_094;
        }
        g->flags88 &= ~0x200u;
        f32 radius = gs->radius;
        if (!(g->bulletInfo->m_60 & 8)) {
            if (WS_ProjectileHit_000B3285(g, 0x367, 1))
                g->m_090 = g->m_094;
        }
        if (g->m_094 >= g->m_090 && !(g->bulletInfo->m_60 & 8)) {
            s32 focus = 0;
            WsActor* player = (WsActor*)g_gamePointers->playerActor;
            if (player != NULL && player->ai != NULL && (player->ai->flags5D4 & 0x100))
                focus = 1;
            s32 handle = -1;
            s16 sound = focus == 1 ? *(s16*)((u8*)g_wsSoundIds_003069D0 + soundOffset + 2)
                                   : *(s16*)((u8*)g_wsSoundIds_003069D0 + soundOffset);
            WS_SoundEnsure_00022E10();
            if (g_wsSound_002EA6D8->Play_000CB7B3(sound, 2, NULL, NULL, 0, &handle) == 1) {
                WS_SoundEnsure_00022E10();
                g_wsSound_002EA6D8->SetPosition_000CAF7C(handle, 2, g->pos.x, g->pos.y, g->pos.z);
            }
            WS_StopEffect_0002B709(g->bulletInfo->trail, 1);
            for (s32 i = 0; i < 10; i++)
                WS_StartParticle_0002B6B9(gs->dissolve[i], &g->pos, 0, NULL, 0, g->GetZone_000110A9(), NULL);
            g->Impulse2(gp, gs->m_14 * 100.0f, (f32)gs->m_10, radius, gs->m_1C, gs->m_20, impulseId);
            if (g->shooter != NULL)
                g->shooter->kills++;
            g->m_094 = -1;
            g->m_098 = -1.0f;
        }
    }
    self->var0 = state.var0;
    self->var1 = state.var1;
}

// PON_FIXTURE grenade: conv=thiscall args=ptr,{0x40100100|0x40100100|0x40100100|0} ret=void seeds=256
// PON_FIXTURE grenade: poke=0x40100194:{0|0|5|-1|0x80000000|7} poke=0x40000104:{0|1|1} poke=0x4F000100:int poke=0x4F000104:int
// PON_FIXTURE grenade: poke=0x002EB710:0x40E00000 poke=0x40100244:0x40800000 poke=0x40100538:{0|0x40900000|0x40900000}
// PON_FIXTURE grenade: stub=0x00046D5B:{0x40A00000|0} poke=0x40900000:{0|0x40B00000} poke=0x40A00000:{0|0x40B00000}
// PON_FIXTURE grenade: poke=0x40100170:float poke=0x40100174:float poke=0x40100178:float poke=0x002EEC5C:0x40C00000
// PON_FIXTURE grenade: poke=0x40C002B0:{0x3F800000|0x40000000} poke=0x002EECA4:{0x3F800000|0x3F800000|0x40000000}
// PON_FIXTURE grenade: poke=0x40100188:{0x200|0|0xFFFFFFFF} poke=0x40100190:{5|0|-2|7} poke=0x40900060:{0|8|0xF7}
// PON_FIXTURE grenade: poke=0x40A00060:{0|8} stub=0x000B3285:{0|1|0x100} poke=0x002EEC54:0x40D00000
// PON_FIXTURE grenade: poke=0x40D00144:{0x40F00000|0} poke=0x40F00178:{0x41000000|0} poke=0x410005D4:{0x100|0}
// PON_FIXTURE grenade: poke=0x003069D0:0x41100000 stub=0x000CB7B3:{1|0} out=0x000CB7B3:5 poke=0x401004F8:{0x41200000|0}
// PON_FIXTURE grenade: poke=0x40E00134:int poke=0x40E000A4:int poke=0x40E000A8:float poke=0x40E000AC:float poke=0x40E000B0:float
// PON_FIXTURE grenade: poke=0x40E0011C:int poke=0x40E000E4:int poke=0x40E000A0:float poke=0x40E00090:int
// PON_FIXTURE grenade: deref=0x0002B6B9:6:4 deref=0x0002B6B9:1:12

// PON_TEST: use=grenade
PON_FUNC(0x00034342) void WsLocalVars::RunGrenade_00034342(GamePointers* gp, WsActor* actor) {
    WS_GrenadeScript(this, gp, actor, 2, 0x169A, 0x9ED78D29, 0x636, 0x3AFB);
}

// PON_TEST: use=grenade
PON_FUNC(0x0003476E) void WsLocalVars::RunGrenade_0003476E(GamePointers* gp, WsActor* actor) {
    WS_GrenadeScript(this, gp, actor, 1, 0x1737, 0x34D0D297, 0x5BA, 0xC8E);
}

struct WsShake {
    void Start_000A9FDA(f32 a, f32 b, f32 c, s32 frames);
};
PON_REF(0x000A9FDA, &WsShake::Start_000A9FDA);

// The frag grenade (GrenadeStats record 0, "grenadeInfo" allocated through the
// platform callback): like WS_GrenadeScript, but the explosion also rumbles pad 1
// and shakes the camera by the impulse result, spawns the blast (0x0002E154)
// and the grenade lingers two more frames (var2 1..3) before a second blast and
// its removal.
// PON_FIXTURE frag: use=grenade poke=0x4F000108:{0|0|1|2|3|7} poke=0x002EFB00:0x00046B8A stub=0x00046B8A:{0x40A00000|0}
// PON_FIXTURE frag: stub=0x0002E191:f{0|0.5|-1|nan|100} poke=0x40E00058:int poke=0x40E0005C:float poke=0x40E00060:int
// PON_FIXTURE frag: poke=0x40E00064:{0|1} poke=0x40E00010:int poke=0x40E00014:float poke=0x40E00018:float poke=0x40E0001C:float
// PON_FIXTURE frag: poke=0x40E00020:float poke=0x40C004BC:0x41300000
// PON_TEST: use=frag
PON_FUNC(0x00033927) void WsLocalVars::RunGrenade_00033927(GamePointers* gp, WsActor* g) {
    WsScriptState state;
    state.var0 = var0;
    state.var1 = var1;
    if (!((g == NULL || g->m_094 > 0) && ((s32*)gp)[1] != 0) && g->m_094 < 0) {
        g->m_094 = 0;
        g->m_098 = 0.0f;
        return;
    }
    WsGrenadeStats* gs = g_wsGrenadeStats_002EB710;
    if (g->m_094 == 0) {
        var2 = 0;
        g->m_090 = gs->fuse;
        g->m_class->m_54 = 20.0f;
        if (g->bulletInfo == NULL)
            g->bulletInfo = (WsBulletInfo*)g_pfnAlloc(0x74, "grenadeInfo");
        WsBulletInfo* info = g->bulletInfo;
        *(u32*)&info->start.x = *(u32*)&g->matrix.m[12];
        *(u32*)&info->start.y = *(u32*)&g->matrix.m[13];
        *(u32*)&info->start.z = *(u32*)&g->matrix.m[14];
        g_wsRimRunTime_0030F7B4.AddActorRim_0012CC6A(0xB588C57A, g, 0xA);
    }
    if (g->bulletInfo->trail == NULL)
        WS_StartParticle_0002B6B9(0x741, &g->pos, 0, NULL, 0, g->GetZone_000110A9(), (s32*)&g->bulletInfo->trail);
    if (var2 != 0) {
        if (var2 > 2) {
            g->SpawnEffect(gp, gs->m_14 * 100.0f, (f32)gs->m_10, (s32)&g->pos);
            g->m_094 = -1;
            g->m_098 = -1.0f;
        }
        var2++;
    } else if (g->m_094 != -1) {
        WS_Fn_000B2F4F(g);
        if (!(g_wsViewport_002EEC5C->frameTime / g_wsFrameTime_002EECA4 == 1.0f)) {
            if (g->flags88 & 0x200)
                g->m_090 = g->m_094;
        }
        g->flags88 &= ~0x200u;
        f32 radius = gs->radius;
        if (!(g->bulletInfo->m_60 & 8)) {
            if (WS_ProjectileHit_000B3285(g, 0x63B, 1))
                g->m_090 = g->m_094;
        }
        if (g->m_094 >= g->m_090 && !(g->bulletInfo->m_60 & 8)) {
            s32 focus = 0;
            WsActor* player = (WsActor*)g_gamePointers->playerActor;
            if (player != NULL && player->ai != NULL && (player->ai->flags5D4 & 0x100))
                focus = 1;
            s32 handle = -1;
            s16 sound = focus == 1 ? *(s16*)((u8*)g_wsSoundIds_003069D0 + 0x540)
                                   : *(s16*)((u8*)g_wsSoundIds_003069D0 + 0x53E);
            WS_SoundEnsure_00022E10();
            if (g_wsSound_002EA6D8->Play_000CB7B3(sound, 2, NULL, NULL, 0, &handle) == 1) {
                WS_SoundEnsure_00022E10();
                g_wsSound_002EA6D8->SetPosition_000CAF7C(handle, 2, g->pos.x, g->pos.y, g->pos.z);
            }
            WS_StopEffect_0002B709(g->bulletInfo->trail, 1);
            for (s32 i = 0; i < 10; i++)
                WS_StartParticle_0002B6B9(gs->dissolve[i], &g->pos, 0, NULL, 0, g->GetZone_000110A9(), NULL);
            f32 k = (f32)g->Impulse(gp, gs->m_14 * 100.0f, (f32)gs->m_10, radius, gs->m_1C, gs->m_20);
            if (k != 0.0f) {
                WS_Pad1Rumble_0003A682(gs->rumbleMotor, gs->rumbleStrength * k, gs->rumbleFrames,
                                       gs->rumbleFade != 0, 0);
                f32 strength = gs->rumbleStrength * k;
                ((WsShake*)(g_wsViewport_002EEC5C->m_4BC + 0x94))
                    ->Start_000A9FDA(strength * 10.0f, strength * 100.0f, 0.0f, gs->rumbleFrames);
            }
            g->SpawnEffect(gp, gs->m_14 * 100.0f, (f32)gs->m_10, (s32)&g->pos);
            if (g->shooter != NULL)
                g->shooter->kills++;
            var2 = 1;
        }
    }
    var0 = state.var0;
    var1 = state.var1;
}

// The remote charge (GrenadeStats record 3): placed by the player it has no fuse
// (0) and sets the player's miscFlags 8 (the HUD is told, 0x0013D21D); it then
// goes off when the player's miscFlags bit 3 is cleared (hypothesis: the
// detonator); placed by others it uses the record's fuse. Placing plays sound
// table +0x6C4; the explosion as the frag grenade's (sounds +0x6B2 / +0x6B4).
// PON_FIXTURE detpack: use=grenade poke=0x4F000108:{0|0|1|2|3|7} stub=0x000AF083:{1|0}
// PON_FIXTURE detpack: stub=0x0002E191:f{0|0.5|-1|nan|100} poke=0x40E001E8:int poke=0x40E001EC:float poke=0x40E001F0:int
// PON_FIXTURE detpack: poke=0x40E001F4:{0|1} poke=0x40E001A0:int poke=0x40E001A4:float poke=0x40E001A8:float poke=0x40E001AC:float
// PON_FIXTURE detpack: poke=0x40E001B0:float poke=0x40C004BC:0x41300000 poke=0x40F004C8:{0|8|0xFFFFFFF7} poke=0x412004C8:int
// PON_TEST: use=detpack
PON_FUNC(0x00033E24) void WsLocalVars::RunDetpack_00033E24(GamePointers* gp, WsActor* g) {
    WsScriptState state;
    state.var0 = var0;
    state.var1 = var1;
    if (!((g == NULL || g->m_094 > 0) && ((s32*)gp)[1] != 0) && g->m_094 < 0) {
        g->m_094 = 0;
        g->m_098 = 0.0f;
        return;
    }
    WsGrenadeStats* gs = &g_wsGrenadeStats_002EB710[3];
    if (g->m_094 == 0) {
        var2 = 0;
        g->m_class->m_54 = 35.0f;
        if (g->bulletInfo == NULL) {
            WsBulletInfo* info = new ("Z:\\M3\\Code\\Matrix\\Scripts\\WeaponScript.cpp", 0x15E9) WsBulletInfo;
            g->bulletInfo = info;
            WS_TrackAlloc_00023ECD(info, "SX2BulletInfo");
        }
        WsBulletInfo* info = g->bulletInfo;
        *(u32*)&info->start.x = *(u32*)&g->matrix.m[12];
        *(u32*)&info->start.y = *(u32*)&g->matrix.m[13];
        *(u32*)&info->start.z = *(u32*)&g->matrix.m[14];
        if (g->shooter->IsPlayer_000AF083()) {
            g->shooter->miscFlags |= 8;
            WS_PlayerWeaponDropped_0013D21D();
            g->m_090 = 0;
        } else {
            g->m_090 = gs->fuse;
        }
        s32 handle = -1;
        WS_SoundEnsure_00022E10();
        if (g_wsSound_002EA6D8->Play_000CB7B3(*(u16*)((u8*)g_wsSoundIds_003069D0 + 0x6C4), 2, NULL, NULL, 0,
                                               &handle) == 1) {
            WS_SoundEnsure_00022E10();
            g_wsSound_002EA6D8->SetPosition_000CAF7C(handle, 2, g->pos.x, g->pos.y, g->pos.z);
        }
    }
    if (var2 != 0) {
        if (var2 > 2) {
            g->SpawnEffect(gp, gs->m_14 * 100.0f, (f32)gs->m_10, (s32)&g->pos);
            g->m_094 = -1;
            g->m_098 = -1.0f;
        }
        var2++;
    } else if (g->m_094 != -1) {
        g->flags88 &= ~0x200u;
        f32 radius = gs->radius;
        if (g->m_090 == 0) {
            WsActor* player = (WsActor*)g_gamePointers->playerActor;
            if (player != NULL && !(player->miscFlags & 8))
                g->m_090 = g->m_094;
        } else if (g->m_094 >= g->m_090) {
            s32 focus = 0;
            WsActor* player = (WsActor*)g_gamePointers->playerActor;
            if (player != NULL && player->ai != NULL && (player->ai->flags5D4 & 0x100))
                focus = 1;
            s32 handle = -1;
            s16 sound = focus == 1 ? *(s16*)((u8*)g_wsSoundIds_003069D0 + 0x6B4)
                                   : *(s16*)((u8*)g_wsSoundIds_003069D0 + 0x6B2);
            WS_SoundEnsure_00022E10();
            if (g_wsSound_002EA6D8->Play_000CB7B3(sound, 2, NULL, NULL, 0, &handle) == 1) {
                WS_SoundEnsure_00022E10();
                g_wsSound_002EA6D8->SetPosition_000CAF7C(handle, 2, g->pos.x, g->pos.y, g->pos.z);
            }
            for (s32 i = 0; i < 10; i++)
                WS_StartParticle_0002B6B9(gs->dissolve[i], &g->pos, 0, NULL, 0, g->GetZone_000110A9(), NULL);
            f32 k = (f32)g->Impulse(gp, gs->m_14 * 100.0f, (f32)gs->m_10, radius, gs->m_1C, gs->m_20);
            if (k != 0.0f) {
                WS_Pad1Rumble_0003A682(gs->rumbleMotor, gs->rumbleStrength * k, gs->rumbleFrames,
                                       gs->rumbleFade != 0, 0);
                f32 strength = gs->rumbleStrength * k;
                ((WsShake*)(g_wsViewport_002EEC5C->m_4BC + 0x94))
                    ->Start_000A9FDA(strength * 10.0f, strength * 100.0f, 0.0f, gs->rumbleFrames);
            }
            g->SpawnEffect(gp, gs->m_14 * 100.0f, (f32)gs->m_10, (s32)&g->pos);
            if (g->shooter != NULL)
                g->shooter->kills++;
            var2 = 1;
        }
    }
    var0 = state.var0;
    var1 = state.var1;
}

// The AI agent (brain +0x5C) as the turret uses it.
struct WsTurretAgent {
    u8 m_00[0x84];
    u32 m_84;                    // 0x84, 0x8C: bit 11 in either holds the turret's fire
    u8 m_88[0x8C - 0x88];
    u32 m_8C;

    void SetLock_0009BE11(u32 lock, u32 breaks, void* originator);
};
PON_REF(0x0009BE11, &WsTurretAgent::SetLock_0009BE11);
struct WsTurretBrain {           // actor +0x16C
    u8 m_000[0x5C];
    WsTurretAgent* agent;        // 0x5C
    u8 m_060[0x1B4 - 0x60];
    WsActor* target;             // 0x1B4: aimed at its +0xFC

    void Fn_000925B2();
};
PON_OFFSET(WsTurretBrain, target, 0x1B4);
PON_REF(0x000925B2, &WsTurretBrain::Fn_000925B2);
PON_REF(0x0002B9C1, &WsActor::Fire_0002B9C1);
// The empty debug function (0x00023ECD) as a line drawer: (1, from, to, 0, 5.0f).
void WS_DebugLine_00023ECD(s32 a, const Vec3* from, const Vec3* to, s32 b, f32 c);
PON_REF(0x00023ECD, &WS_DebugLine_00023ECD);

// A turret (WeaponStats16.bin record 50): set up on the first frame (locks
// 0x2000 / 0x4000, fx effects and sounds, ammo from the record, var2 = the
// record's reload time as a float); each frame it aims at the brain's target,
// counts var2 down by a frame and, unless held (agent +0x84/+0x8C bit 11), fires
// (0x0002B9C1 type 0xB9) with the shot effects and muzzle flash when it reaches
// zero; the shot sound follows the muzzle. From +0x94 > 2 the AI's +0x5D5 bit 3 is
// cleared and 0x000925B2 runs on the brain.
// PON_FIXTURE turret: conv=thiscall args=ptr,{0x40100100|0x40100100|0x40100100|0} ret=void seeds=256
// PON_FIXTURE turret: poke=0x40100194:{0|0|5|-1|0x80000000|3|2} poke=0x40000104:{0|1|1} poke=0x4F000100:int poke=0x4F000104:int
// PON_FIXTURE turret: poke=0x4F000108:{0x3F800000|0|0xBF800000|0x40A00000|0x7FC00000} poke=0x4010053C:0x40800000
// PON_FIXTURE turret: poke=0x4010026C:0x40900000 poke=0x4090005C:0x40A00000 poke=0x003069D0:0x40B00000 poke=0x002EB714:0x40C00000
// PON_FIXTURE turret: poke=0x40C02FD4:int poke=0x40C02FD8:int poke=0x40C02FE0:int poke=0x40100278:{0x40D00000|0}
// PON_FIXTURE turret: poke=0x409001B4:{0x40E00000|0x40E00000|0} poke=0x40E000FC:float poke=0x40E00100:float poke=0x40E00104:float
// PON_FIXTURE turret: poke=0x401001CC:float poke=0x401001D0:float poke=0x401001D4:float poke=0x002EEC5C:0x40F00000
// PON_FIXTURE turret: poke=0x40F002B0:{0x3F800000|0x40000000} poke=0x002EECA4:0x3F800000 poke=0x40A00084:{0|0x800|0}
// PON_FIXTURE turret: poke=0x40A0008C:{0|0|0x800} poke=0x002EF594:0x41000000 poke=0x4100018C:{0|1}
// PON_FIXTURE turret: poke=0x40800000:float poke=0x40800004:float poke=0x40800008:float execute=0x00111F9D execute=0x001115A2
// PON_FIXTURE turret: deref=0x0002B9C1:2:12 deref=0x0002B9C1:3:64 deref=0x0002E7FE:5:12 deref=0x0003144D:2@0x1C:8
// PON_TEST: use=turret
PON_FUNC(0x00036EF6) void WsLocalVars::RunTurret_00036EF6(GamePointers* gp, WsActor* t) {
    WsScriptState state;
    state.var0 = var0;
    state.var1 = var1;
    if (!((t == NULL || t->m_094 > 0) && ((s32*)gp)[1] != 0) && t->m_094 < 0) {
        t->m_094 = 0;
        t->m_098 = 0.0f;
        return;
    }
    WsWeaponFX* fx = t->weaponFX;
    f32* reload = (f32*)&var2;
    if (t->m_094 == 0) {
        ((WsTurretBrain*)t->brain)->agent->SetLock_0009BE11(0x2000, 0, NULL);
        ((WsTurretBrain*)t->brain)->agent->SetLock_0009BE11(0x4000, 0, NULL);
        fx->muzzle.x = 0.0f;
        fx->muzzle.y = 0.0f;
        fx->muzzle.z = 0.0f;
        fx->m_0C = 0xC6A;
        fx->shotType = 0xB9;
        fx->m_0E = -1;
        u8* table = (u8*)g_wsSoundIds_003069D0;
        fx->shotSounds[0] = *(s16*)((u8*)g_wsSoundIds_003069D0 + 0x18A2);
        fx->shotSounds[1] = *(s16*)((u8*)g_wsSoundIds_003069D0 + 0x18A4);
        fx->shotSounds[2] = *(s16*)((u8*)g_wsSoundIds_003069D0 + 0x18A2);
        s16 last = *(s16*)((u8*)g_wsSoundIds_003069D0 + 0x18A4);
        fx->soundDelay = 0;
        fx->shotSounds[3] = last;
        fx->soundDelayPlayer = *(s8*)((u8*)g_wsSoundIds_003069D0 + 0x18A7);
        s16 other = *(s8*)((u8*)g_wsSoundIds_003069D0 + 0x18A7);
        (void)table;
        fx->effectHitAlt = -1;
        fx->m_52 = -1;
        fx->fireEffects[10] = -1;
        fx->effectMuzzle2 = -1;
        fx->m_4A = -1;
        fx->soundDelayOther = other;
        fx->effectHit = 0xDCA;
        fx->effectMuzzle = 0x1366;
        fx->fireEffects[0] = 0x135E;
        fx->fireEffects[1] = 0x135F;
        fx->fireEffects[2] = 0x1360;
        fx->fireEffects[3] = 0x1361;
        fx->fireEffects[4] = 0x1362;
        fx->fireEffects[5] = 0x1363;
        fx->fireEffects[6] = 0x1365;
        fx->fireEffects[7] = 0x1367;
        fx->fireEffects[8] = 0x1368;
        fx->fireEffects[9] = 0x1364;
        fx->m_94 = 0xC;
        *(f32*)((u8*)fx + 0x14) = 0.0f;
        t->weaponFX->stats = &g_wsWeaponStats_002EB714[50];
        t->weaponFX->reserve = (s16)t->weaponFX->stats->m_2C;
        t->weaponFX->ammo = (s16)*(s32*)((u8*)t->weaponFX->stats + 0x30);
        *reload = (f32)*(s32*)((u8*)t->weaponFX->stats + 0x38);
        if (t->ai != NULL)
            *(u32*)((u8*)t->ai + 0x5F8) &= ~4u;
    }
    t->flags88 |= 2;
    WsTurretBrain* brain = (WsTurretBrain*)t->brain;
    if (brain->target != NULL) {
        Vec3 pos;
        pos.x = t->pos.x;
        pos.y = t->pos.y;
        pos.z = t->pos.z;
        Vec3 aim;
        aim.x = *(f32*)((u8*)brain->target + 0xFC);
        aim.y = *(f32*)((u8*)brain->target + 0x100);
        aim.z = *(f32*)((u8*)brain->target + 0x104);
        Vec3 up;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        Mat4 frame;
        frame.LookAt(&aim, &pos, &up);
        frame.m[12] = pos.x;
        frame.m[13] = pos.y;
        frame.m[14] = pos.z;
        *reload = *reload - g_wsViewport_002EEC5C->frameTime / g_wsFrameTime_002EECA4;
        WsTurretAgent* agent = ((WsTurretBrain*)t->brain)->agent;
        if ((agent->m_8C | agent->m_84) & 0x800)
            goto done;
        if (*reload <= 0.0f) {
            *reload = (f32)*(s32*)((u8*)g_wsWeaponStats_002EB714 + 0x2FE0);
            Vec3 muzzle;
            Mat4_TransformPoint(&fx->muzzle, &muzzle, &frame);
            frame.m[12] = muzzle.x;
            frame.m[13] = muzzle.y;
            frame.m[14] = muzzle.z;
            t->Fire_0002B9C1(0xB9, 0, &muzzle, &frame);
            Vec3 from;
            from.x = muzzle.x;
            from.y = muzzle.y;
            from.z = muzzle.z;
            Vec3 ahead;
            ahead.x = 0.0f;
            ahead.y = 0.0f;
            ahead.z = 1000.0f;
            Mat4_TransformPoint(&ahead, &muzzle, &frame);
            if (*(s32*)((u8*)g_debugSettings + 0x18C) != 0)
                WS_DebugLine_00023ECD(1, &from, &muzzle, 0, 5.0f);
            WS_ShotEffects(gp, t, &state, fx);
            Vec3 flash;
            flash.x = 10.0f;
            flash.y = -65.0f;
            flash.z = 0.0f;
            WS_MuzzleEffects(gp, t, &state, fx, 1, &flash);
        }
        WS_WeaponSoundPos(gp, t, &state, fx, 1);
    }
done:
    if (t->m_094 > 2) {
        if (t->ai != NULL)
            *((u8*)t->ai + 0x5D5) &= 0xF7;
        ((WsTurretBrain*)t->brain)->Fn_000925B2();
    }
    var0 = state.var0;
    var1 = state.var1;
}

struct WsZone {
    s32 m_0;
    s32 id;                      // 0x04: passed to the spawn function
};
PON_REF(0x0002746D, &WsActor::Hit_0002746D);   // MainScript.cpp: applies a melee hit
// MainScript.cpp: spawns an actor of `type` in a zone at a position (returns it).
WsActor* WS_Spawn_0002BAD1(s32 type, s32 zone, s32 a3, Vec3 pos, s32 a5, s32 a6);
PON_REF(0x0002BAD1, &WS_Spawn_0002BAD1);
void WS_ProjectileRegister_00049BDA(WsActor* actor, s32 type);   // WeaponStats.cpp
PON_REF(0x00049BDA, &WS_ProjectileRegister_00049BDA);
void WS_Fn_000BB200(WsActor* spawned, WsActor* by);
PON_REF(0x000BB200, &WS_Fn_000BB200);
extern u32 g_wsSoundRecordCount_003069D4;   // records of the table at *0x003069D0
PON_REF(0x003069D4, &g_wsSoundRecordCount_003069D4);

// The thrown-melee-object script (the 36 RunMelee runners pass a GrenadeStats6.bin
// record, a type to spawn when it ends (-1: the record's ten effects instead) and
// the hit sound for 0x000B3285): a "meleeInfo" block with the start position,
// a trail (0x1729); when flagged (flags88 bit 9) it plays its type's sound, applies
// the record's impulse (rumble / camera shake), spawns the blast and ends; a hit
// damages the actor hit (+0x400) by the record's +0x10, reduced by its stat 5,
// and plays the weapon record's hit sound; at the end the trail stops and the
// object is removed.
// PON_FIXTURE meleeS: poke=0x40100194:{0|0|5|-1|7} poke=0x40100190:{5|0|9|0x7FFFFFFF} poke=0x40300104:{0|30}
// PON_FIXTURE meleeS: poke=0x40100538:{0|0x40900000|0x40900000} poke=0x002EFB00:0x00046B8A stub=0x00046B8A:{0x40A00000|0}
// PON_FIXTURE meleeS: poke=0x40900000:{0|0x40B00000} poke=0x40A00000:{0|0x40B00000} poke=0x40100188:{0x200|0|0xFFFFFFFF}
// PON_FIXTURE meleeS: poke=0x40100248:{0xFA|0xDB|0xDC|0xFC|0xF7|0xDA|0x12} poke=0x003069D0:0x41100000 poke=0x4110116C:{0xFFFF|5}
// PON_FIXTURE meleeS: poke=0x41100C94:{7|0xFFFF} poke=0x41100D10:8 poke=0x411010F0:9 poke=0x411011E8:{0xFFFF|10} poke=0x41100C18:11
// PON_FIXTURE meleeS: stub=0x000CB7B3:{1|0|1} out=0x000CB7B3:5 stub=0x0002E191:f{0|0.5|-1|nan|100} poke=0x40300158:int
// PON_FIXTURE meleeS: poke=0x4030015C:float poke=0x40300160:int poke=0x40300164:{0|1} poke=0x40300110:int poke=0x40300114:float
// PON_FIXTURE meleeS: poke=0x40300118:float poke=0x4030011C:float poke=0x40300120:float poke=0x002EEC5C:0x40C00000 poke=0x40C004BC:0x41300000
// PON_FIXTURE meleeS: stub=0x000B3285:{0|1|0x100} poke=0x40100500:0x40D00000 poke=0x40D00278:{0x40E00000|0}
// PON_FIXTURE meleeS: stub=0x0002E237:f{0|0.5|-1|nan|0.25} poke=0x40900068:{0x40F00000|0x40F000F4|0x40F001E8} poke=0x40A00068:0x40F000F4
// PON_FIXTURE meleeS: poke=0x002EB714:0x40F00000 poke=0x003069D4:{3|0|1} poke=0x41100000:{0|1|7} poke=0x4110007C:{1|2}
// PON_FIXTURE meleeS: poke=0x4110004C:{5|0xFFFF|0x2C3|0x2C4} poke=0x411000C8:{6|0x2C3}
// PON_FIXTURE meleeS: stub=0x0002BAD1:0x41400000 poke=0x41400144:0x41500000 poke=0x401004F8:{0x41600000|0}
// PON_FIXTURE meleeS: stub=0x000110A9:0x41700000 poke=0x41700004:int deref=0x0002B6B9:6:4 deref=0x0002B6B9:1:12
// PON_TEST: args=ptr,ptr,ptr,ptr,{-1|0x55|0|-2},{0x367|0x63B} ret=int seeds=400 use=meleeS
PON_FUNC(0x0003230D) s32 WS_MeleeScript(GamePointers* gp, WsActor* p, WsScriptState*, WsGrenadeStats* gs,
                                        s32 spawnType, s32 hitSound) {
    if (p->m_094 == 0) {
        p->m_090 = gs->fuse;
        if (gs->fuse == 0)
            p->m_090 = 0x7FFFFFFF;
        if (p->bulletInfo == NULL)
            p->bulletInfo = (WsBulletInfo*)g_pfnAlloc(0x74, "meleeInfo");
        WsBulletInfo* info = p->bulletInfo;
        *(u32*)&info->start.x = *(u32*)&p->matrix.m[12];
        *(u32*)&info->start.y = *(u32*)&p->matrix.m[13];
        *(u32*)&info->start.z = *(u32*)&p->matrix.m[14];
    }
    if (p->bulletInfo->trail == NULL)
        WS_StartParticle_0002B6B9(0x1729, &p->pos, 0, &p->matrix, 0x48800000, p->GetZone_000110A9(),
                                  (s32*)&p->bulletInfo->trail);
    if (p->m_094 == -1)
        return 0;
    WS_Fn_000B2F4F(p);
    if (p->flags88 & 0x200) {
        s32 handle = -1;
        WS_SoundEnsure_00022E10();
        s32 id;
        s32 type = p->type;
        u8* table = (u8*)g_wsSoundIds_003069D0;
        if (type == 0xFA)
            id = *(s32*)(table + 0x116C);
        else if (type == 0xDB)
            id = *(s32*)(table + 0xC94);
        else if (type == 0xDC)
            id = *(s32*)(table + 0xD10);
        else if (type == 0xFC)
            id = *(s32*)(table + 0x10F0);
        else if (type == 0xF7)
            id = *(s32*)(table + 0x11E8);
        else if (type == 0xDA)
            id = *(s32*)(table + 0xC18);
        else
            goto impulse;
        if (id != 0xFFFF) {
            WS_SoundEnsure_00022E10();
            if (g_wsSound_002EA6D8->Play_000CB7B3(id, 2, NULL, NULL, 0, &handle) == 1) {
                WS_SoundEnsure_00022E10();
                g_wsSound_002EA6D8->SetPosition_000CAF7C(handle, 2, p->pos.x, p->pos.y, p->pos.z);
            }
        }
    impulse:
        f32 k = (f32)p->Impulse(gp, gs->m_14 * 100.0f, (f32)gs->m_10, gs->radius, gs->m_1C, gs->m_20);
        if (k != 0.0f) {
            WS_Pad1Rumble_0003A682(gs->rumbleMotor, k * gs->rumbleStrength, gs->rumbleFrames, gs->rumbleFade != 0, 0);
            f32 strength = k * gs->rumbleStrength;
            ((WsShake*)(g_wsViewport_002EEC5C->m_4BC + 0x94))
                ->Start_000A9FDA(strength * 10.0f, strength * 100.0f, 0.0f, gs->rumbleFrames);
        }
        p->SpawnEffect(gp, gs->m_14 * 100.0f, (f32)gs->m_10, (s32)&p->pos);
        p->flags88 &= ~0x200u;
        p->m_090 = p->m_094;
    }
    if (WS_ProjectileHit_000B3285(p, hitSound, 0)) {
        WsActor* victim = p->m_400;
        f32 damage = (f32)gs->m_10;
        if (victim->ai != NULL) {
            f32 resist = (f32)WS_Stat5Scaled(victim);
            if (resist > 0.0f)
                damage = (1.0f - resist) * damage;
        }
        p->m_400->m_3CC = (s32)damage;
        p->Hit_0002746D(p->m_400, damage);
        WS_SoundEnsure_00022E10();
        WsSoundEngine* sound = g_wsSound_002EA6D8;
        s32 statsIndex = (s32)((u8*)(u32)p->bulletInfo->m_68 - (u8*)g_wsWeaponStats_002EB714) / 0xF4;
        u32 count = g_wsSoundRecordCount_003069D4;
        for (u32 i = 0; i < count; i++) {
            if (*(s16*)((u8*)g_wsSoundIds_003069D0 + i * 0x7C) == statsIndex) {
                u8* rec = (u8*)g_wsSoundIds_003069D0 + i * 0x7C;
                if (rec != NULL) {
                    s32 sid = *(s16*)(rec + 0x4C);
                    if (sid != -1 && sid != 0x2C3) {
                        s32 handle = -1;
                        if (sound->Play_000CB7B3(sid, 2, NULL, NULL, 0, &handle) == 1)
                            sound->SetPosition_000CAF7C(handle, 2, p->pos.x, p->pos.y, p->pos.z);
                    }
                }
                break;
            }
        }
        p->m_090 = p->m_094;
    }
    if (p->m_094 < p->m_090)
        return 0;
    if (spawnType >= 0) {
        Vec3 at;
        at.x = p->pos.x;
        at.y = p->pos.y;
        at.z = p->pos.z;
        WsActor* spawned = WS_Spawn_0002BAD1(spawnType, p->GetZone_000110A9()->id, -1, at, 1, 0);
        WS_ProjectileRegister_00049BDA(spawned, spawned->m_class->type);
        WS_Fn_000BB200(spawned, p);
    } else {
        for (s32 i = 0; i < 10; i++)
            WS_StartParticle_0002B6B9(gs->dissolve[i], &p->pos, 0, NULL, 0, p->GetZone_000110A9(), NULL);
    }
    if (p->shooter != NULL)
        p->shooter->kills++;
    WS_StopEffect_0002B709(p->bulletInfo->trail, 0);
    p->bulletInfo->trail = NULL;
    p->m_094 = -1;
    p->m_098 = -1.0f;
    return 0;
}

// A rocket's explosion: stops both trails (before or after the sound), plays
// sound table +soundOffset, the effects, the impulse (4th argument `x`), rumble
// and camera shake by the impulse result, the blast, stops the trails again.
static inline void WS_RocketPlaySound(WsActor* r, s32 soundOffset) {
    s32 handle = -1;
    WS_SoundEnsure_00022E10();
    if (g_wsSound_002EA6D8->Play_000CB7B3(*(u16*)((u8*)g_wsSoundIds_003069D0 + soundOffset), 2, NULL, NULL, 0,
                                           &handle) == 1) {
        WS_SoundEnsure_00022E10();
        g_wsSound_002EA6D8->SetPosition_000CAF7C(handle, 2, r->pos.x, r->pos.y, r->pos.z);
    }
}

static inline void WS_RocketStopTrails(WsActor* r) {
    WS_StopEffect_0002B709(r->bulletInfo->trail, 1);
    WS_StopEffect_0002B709(r->bulletInfo->trail2, 1);
}

static inline void WS_RocketBlast(WsLocalVars* self, GamePointers* gp, WsActor* r, const s16* effects, s32 count,
                                  bool hitPath) {
    for (s32 i = 0; i < count; i++)
        WS_StartParticle_0002B6B9(effects[i], &r->pos, 0, NULL, 0, r->GetZone_000110A9(), NULL);
    f32 x;
    if (hitPath)
        x = *(f32*)&self->var3;
    else
        x = (f32)*(s32*)((u8*)r->GetWeaponFX()->stats + 0xA8);
    f32 damage = *(f32*)&self->var3;
    f32 blast = r->GetWeaponFX()->stats->m_BC;
    f32 k = (f32)r->Impulse(gp, blast, damage, x, 100.0f, 100.0f);
    if (k != 0.0f) {
        u8 fade = r->GetWeaponFX()->stats->rumbleFade != 0;
        s32 frames = r->GetWeaponFX()->stats->rumbleFrames;
        f32 strength = r->GetWeaponFX()->stats->rumbleStrength * k;
        s32 motor = r->GetWeaponFX()->stats->rumbleMotor;
        WS_Pad1Rumble_0003A682(motor, strength, frames, fade, 0);
        s32 shakeFrames = r->GetWeaponFX()->stats->rumbleFrames;
        f32 b = r->GetWeaponFX()->stats->rumbleStrength * k * 100.0f;
        f32 a = r->GetWeaponFX()->stats->rumbleStrength * k * 10.0f;
        ((WsShake*)(g_wsViewport_002EEC5C->m_4BC + 0x94))->Start_000A9FDA(a, b, 0.0f, shakeFrames);
    }
    f32 d2 = *(f32*)&self->var3;
    r->SpawnEffect(gp, r->GetWeaponFX()->stats->m_BC, d2, (s32)&r->pos);
    WS_RocketStopTrails(r);
    self->var2 = 1;
}

// A rocket (16-byte locals: var2 the explosion counter, var3 the damage): two
// trails (fx +0x0C / +0x0E), flies along its forward axis by stats +0x3C; it
// explodes when older than maxAge, on a hit (0x000B3285, sound 0x63B) or when
// flagged (flags88 bit 9), else it stays at +0xE4; after the blast it lingers
// two more frames (second blast, removal).
static inline void WS_RocketScript(WsLocalVars* self, GamePointers* gp, WsActor* r, f32 maxAge, s32 soundOffset,
                                   const s16* effects, s32 count) {
    WsScriptState state;
    state.var0 = self->var0;
    state.var1 = self->var1;
    if (!((r == NULL || r->m_094 > 0) && ((s32*)gp)[1] != 0) && r->m_094 < 0) {
        r->m_094 = 0;
        r->m_098 = 0.0f;
        return;
    }
    if (r->GetWeaponFX() == NULL)
        r->m_094 = -1;
    if (r->bulletInfo == NULL)
        r->m_094 = -1;
    if (r->m_094 == 0) {
        self->var2 = 0;
        r->m_class->m_54 = 20.0f;
        self->var3 = r->GetWeaponFX()->stats->m_4C;
        if (r->shooter != NULL && (r->shooter->flags88 & 0x20000))
            self->var3 = r->GetWeaponFX()->stats->m_48;
    }
    if (self->var2 != 0) {
        if (self->var2 > 2) {
            f32 d = *(f32*)&self->var3;
            r->SpawnEffect(gp, r->GetWeaponFX()->stats->m_BC, d, (s32)&r->pos);
            r->m_094 = -1;
            r->m_098 = -1.0f;
        }
        self->var2++;
    } else if (r->m_094 != -1) {
        if (r->bulletInfo->trail == NULL) {
            void* zone = r->GetZone_000110A9();
            WS_StartParticle_0002B6B9(r->GetWeaponFX()->m_0C, &r->pos, 0, NULL, 0, zone, (s32*)&r->bulletInfo->trail);
        }
        if (r->bulletInfo->trail2 == NULL) {
            void* zone = r->GetZone_000110A9();
            WS_StartParticle_0002B6B9(r->GetWeaponFX()->m_0E, &r->pos, 0, NULL, 0, zone, (s32*)&r->bulletInfo->trail2);
        }
        r->flags88 |= 2;
        r->AdvanceAlongForward(r->GetWeaponFX()->stats->m_3C);
        WS_Fn_000B2F4F(r);
        if (r->m_098 > maxAge) {
            WS_RocketPlaySound(r, soundOffset);
            WS_RocketStopTrails(r);
            WS_RocketBlast(self, gp, r, effects, count, false);
        } else if (WS_ProjectileHit_000B3285(r, 0x63B, 0)) {
            WS_RocketStopTrails(r);
            WS_RocketPlaySound(r, soundOffset);
            WS_RocketBlast(self, gp, r, effects, count, true);
        } else if (r->flags88 & 0x200) {
            WS_RocketStopTrails(r);
            WS_RocketPlaySound(r, soundOffset);
            WS_RocketBlast(self, gp, r, effects, count, false);
        } else {
            f32 x = r->m_0E4.x;
            f32 y = r->m_0E4.y;
            f32 z = r->m_0E4.z;
            r->pos.x = x;
            r->pos.y = y;
            r->pos.z = z;
            r->matrix.m[12] = x;
            r->matrix.m[13] = y;
            r->matrix.m[14] = z;
        }
    }
    self->var0 = state.var0;
    self->var1 = state.var1;
}

static const s16 s_rocketEffectsA[10] = {0x10BE, 0x10BF, 0x10C0, 0x10C1, 0x10C2, 0x10C3, 0x10C4, 0x10C5, 0x10C6, 0x10C7};
static const s16 s_rocketEffectsB[9] = {0x12C4, 0x12C5, 0x12C6, 0x12C7, 0x12C8, 0x12C9, 0x12CA, 0x12CB, 0x12CC};

// PON_FIXTURE rocket: conv=thiscall args=ptr,{0x40100100|0x40100100|0x40100100|0} ret=void seeds=320
// PON_FIXTURE rocket: poke=0x40100194:{0|0|5|-1|0x80000000|7} poke=0x40000104:{0|1|1} poke=0x4F000100:int poke=0x4F000104:int
// PON_FIXTURE rocket: poke=0x4F000108:{0|0|1|2|3|7} poke=0x4F00010C:float stub=0x0002E0BA:{0x40800000|0x40800000|0x40800000|0}
// PON_FIXTURE rocket: poke=0x40100538:{0x40900000|0x40900000|0} poke=0x40900000:{0|0x40B00000} poke=0x40900004:{0x40B10000|0}
// PON_FIXTURE rocket: poke=0x40100244:0x40A00000 poke=0x40800128:0x40C00000 poke=0x40C0004C:float poke=0x40C00048:float
// PON_FIXTURE rocket: poke=0x401004F8:{0x40D00000|0} poke=0x40D00088:{0x20000|0} poke=0x4080000C:{0x00220011|0xFFFF0000}
// PON_FIXTURE rocket: poke=0x40C0003C:float poke=0x40100198:{0x42B40000|0x42B40001|0x43960000|0x43960001|0x7FC00000|0}
// PON_FIXTURE rocket: stub=0x000B3285:{0|0|1} poke=0x40100188:{0|0x200|0xFFFFFDFF|0x200} poke=0x401001E4:float
// PON_FIXTURE rocket: poke=0x401001E8:float poke=0x401001EC:float poke=0x003069D0:0x41100000 stub=0x000CB7B3:{1|0} out=0x000CB7B3:5
// PON_FIXTURE rocket: stub=0x0002E191:f{0|0.5|-1|nan|100} poke=0x40C000A8:int poke=0x40C000BC:float poke=0x40C000E4:int
// PON_FIXTURE rocket: poke=0x40C000E8:float poke=0x40C000EC:int poke=0x40C000F0:{0|1} poke=0x002EEC5C:0x40E00000
// PON_FIXTURE rocket: poke=0x40E004BC:0x41300000 deref=0x0002B6B9:6:4 deref=0x0002B6B9:1:12

// PON_TEST: use=rocket
PON_FUNC(0x00034B9A) void WsLocalVars::RunRocket_00034B9A(GamePointers* gp, WsActor* actor) {
    WS_RocketScript(this, gp, actor, 90.0f, 0x360, s_rocketEffectsA, 10);
}

// PON_TEST: use=rocket
PON_FUNC(0x000353C3) void WsLocalVars::RunRocket_000353C3(GamePointers* gp, WsActor* actor) {
    WS_RocketScript(this, gp, actor, 300.0f, 0x458, s_rocketEffectsB, 9);
}

// A zone trigger as the charge gun reads it (0x88 bytes, zone +0x6C).
struct WsTrigger {
    u8 m_00[0x30];
    u32 flags;                   // 0x30: 0x2000 = a target point, 0x200 excludes it; byte 0x31 bit 5 cleared when used
    u8 m_34[0x38 - 0x34];
    Vec3 pos;                    // 0x38
    u8 m_44[0x88 - 0x44];
};
PON_SIZE(WsTrigger, 0x88);
struct WsHolderZone {            // actor +0x1A0 (RimZone)
    u8 m_00[0x34];
    s32 triggerCount;            // 0x34
    u8 m_38[0x6C - 0x38];
    WsTrigger* triggers;         // 0x6C
};
x87 WS_DistanceSq_00017DC0(const Vec3* a, const Vec3* b);
PON_REF(0x00017DC0, &WS_DistanceSq_00017DC0);
PON_REF(0x001101ED, &Mat4::operator=);
// The trigger the charge gun aims at (this file's .bss; NULL = none chosen).
PON_DATA(0x002EB730) static WsTrigger* s_chargeTarget;

static inline void WS_StopFireEmitters(WsWeaponFX* fx) {
    s16* effect = fx->fireEffects;
    WsEmitter** slot = fx->fireEmitters;
    for (; *effect != -1; effect++, slot++) {
        if (*slot != NULL) {
            (*slot)->Stop_0013054B(1);
            *slot = NULL;
        }
    }
}

static inline void WS_StopBeams(WsWeaponFX* fx) {
    for (s32 i = 0; i < 3; i++) {
        if (fx->beam[i] != NULL) {
            fx->beam[i]->Stop_0013054B(1);
            fx->beam[i] = NULL;
        }
    }
}

// The charge gun (record 9 of the sound table): 120 charge (fx +0xA0) on the
// first frame, ammo 120; the charge counts down while fired (flags88 bit 15), a
// 150-frame cool-down (fx +0x14) and the stats' +0x34 (player) / +0x38 (others)
// lock-out follow when it runs out; while firing, the nearest target trigger
// (+0x30 bit 13, not bit 9) within stats +0x40 and 90 of the holder's heading
// (0x0002E030) becomes the target (s_chargeTarget): the player's aim (+0x3E0) or
// the brain's target is moved there, and the brain's +0x334 / +0x344 set; at
// charge 1 the trigger is released. Emitters stop when the gun is idle or
// dropped; the gun script runs last.
// PON_FIXTURE charge: conv=thiscall args=ptr,0x40100100 ret=void seeds=1000
// PON_FIXTURE charge: poke=0x40100194:{0|5|5|5|5|5|-1|0x80000000} poke=0x40000104:{0|1} poke=0x4F000100:int poke=0x4F000104:int
// PON_FIXTURE charge: poke=0x4010026C:0x40800000 stub=0x0002E0BA:0x40900000 poke=0x003069D0:0x40A00000 poke=0x40900128:0x40B00000
// PON_FIXTURE charge: poke=0x4010053C:0x40900000 poke=0x401004F4:{0x40C00000|0x40C00000|0x40C00000|0} stub=0x000AF083:{1|0|1}
// PON_FIXTURE charge: poke=0x40100188:{0x8000|0x8000|0x8000|0|0x8004|4|0xFFFF7FFB}
// PON_FIXTURE charge: poke=0x409000A0:{0x42F00000|0|0xBF800000|0x3F800000|0x7FC00000|0x40000000|0x40000000|0x41200000}
// PON_FIXTURE charge: poke=0x40900014:{0|0|0|0x40000000|0xC0000000|0x7FC00000} poke=0x40B00034:{0|1} poke=0x40B00038:{0|1}
// PON_FIXTURE charge: poke=0x40900018:{0x00110022|0xFFFF0033|0xFFFFFFFF} poke=0x4090001C:{0xFFFF0044|0xFFFF} poke=0x409000A8:{0|0x41000000}
// PON_FIXTURE charge: poke=0x409000AC:{0x41010000|0} poke=0x40900108:{0|0x41100000} poke=0x4090010C:{0x41110000|0} poke=0x40900110:{0x41120000|0}
// PON_FIXTURE charge: poke=0x002EEC54:0x40D00000 poke=0x40D00000:{0|0x10|0|0|0} poke=0x40C001A0:{0x40E00000|0x40E00000|0x40E00000|0}
// PON_FIXTURE charge: poke=0x40E0006C:{0x40F00000|0x40F00000|0} poke=0x40E00034:{2|3|3|1|0|2} poke=0x002EB730:{0|0|0|0x40F00088|0}
// PON_FIXTURE charge: poke=0x40F00030:{0x2000|0x2200|0|0x2000} poke=0x40F000B8:{0x2000|0x2000|0} poke=0x40F00140:{0x2000|0x200}
// PON_FIXTURE charge: poke=0x40B00040:{100|100|100|3|0}
// PON_FIXTURE charge: poke=0x40F00038:float poke=0x40F0003C:float poke=0x40F00040:float poke=0x40F000C0:float
// PON_FIXTURE charge: poke=0x40F000C4:float poke=0x40F000C8:float
// PON_FIXTURE charge: poke=0x40C000CC:float poke=0x40C000D0:float poke=0x40C000D4:float stub=0x00017DC0:f{50|30|50|100|0.5|1e9|nan|30.000000001}
// PON_FIXTURE charge: stub=0x0002E030:f{0|-100|80|-89.5|90|200|10|-10} poke=0x40C003E0:{0x41300000|0}
// PON_FIXTURE charge: poke=0x40C0016C:0x41400000 poke=0x414001B4:{0x41500000|0} deref=0x0003175A:2@0x10:4 deref=0x0003175A:2@0x1C:8
// PON_TEST: use=charge
PON_FUNC(0x000365CA) void WsLocalVars::RunCharge_000365CA(GamePointers* gp, WsActor* w) {
    WsScriptState state;
    state.brain = w->brain;
    state.var0 = var0;
    state.var1 = var1;
    s32 n = w->m_094;
    if (!((n > 0 && ((s32*)gp)[1] != 0) || n >= 0)) {
        w->m_094 = 0;
        w->m_098 = 0.0f;
        return;
    }
    WsWeaponFX* fx = w->GetWeaponFX();
    if (w->m_094 == 0) {
        fx->muzzle.x = 0.0f;
        fx->muzzle.y = 10.0f;
        fx->muzzle.z = 60.0f;
        fx->shotType = 4;
        s_chargeTarget = NULL;
        fx->m_0C = -1;
        fx->m_0E = -1;
        fx->shotSounds[0] = g_wsSoundIds_003069D0[9].shotSounds[0];
        fx->shotSounds[1] = g_wsSoundIds_003069D0[9].shotSounds[1];
        fx->shotSounds[2] = g_wsSoundIds_003069D0[9].shotSounds[2];
        fx->shotSounds[3] = g_wsSoundIds_003069D0[9].shotSounds[3];
        fx->soundDelay = 0;
        fx->soundDelayPlayer = g_wsSoundIds_003069D0[9].delayPlayer;
        fx->soundDelayOther = g_wsSoundIds_003069D0[9].delayOther;
        fx->effectHit = -1;
        fx->effectHitAlt = -1;
        fx->effectMuzzle = -1;
        fx->m_52 = -1;
        fx->fireEffects[0] = -1;
        fx->fireEffects[1] = -1;
        fx->fireEffects[2] = -1;
        fx->effectMuzzle2 = -1;
        fx->m_4A = -1;
        fx->m_94 = 0xD;
        *(s32*)((u8*)fx->stats + 0x38) = 0;
        *(s32*)((u8*)fx->stats + 0x34) = 0;
        *(f32*)((u8*)fx + 0xA0) = 120.0f;
        w->weaponFX->stats->m_2C = 0x78;
        w->weaponFX->reserve = 0x78;
        *(s32*)((u8*)w->weaponFX->stats + 0x30) = 0x78;
        w->weaponFX->ammo = 0x78;
        *(Mat4*)((u8*)w->weaponFX + 0x134) = w->matrix;
    } else {
        if (w->m_3F4 != NULL && !w->m_3F4->IsPlayer_000AF083()) {
            w->weaponFX->reserve = (s16)w->weaponFX->stats->m_2C;
            w->weaponFX->ammo = (s16)*(s32*)((u8*)w->weaponFX->stats + 0x30);
        }
        rand();
        fx->m_0C = -1;
        fx->m_0E = -1;
        f32* charge = (f32*)((u8*)fx + 0xA0);
        f32* cool = (f32*)((u8*)fx + 0x14);
        if (!(w->flags88 & 0x8000) && !(*charge == 120.0f))
            w->flags88 |= 0x8000;
        s32* lockout;
        if (w->m_3F4 != NULL && w->m_3F4->IsPlayer_000AF083())
            lockout = (s32*)((u8*)fx->stats + 0x34);
        else
            lockout = (s32*)((u8*)fx->stats + 0x38);
        if (*charge <= 0.0f && *lockout == 0) {
            w->flags88 &= 0xFFFF7FFF;
            *lockout = 0x96;
            *cool = 150.0f;
            *charge = 120.0f;
        } else if (!(w->flags88 & 0x8000)) {
            goto stop;
        } else if (*cool <= 0.0f) {
            *lockout = 0;
            *charge = *charge - 1.0f;
        }
        if ((w->flags88 & 0x8000) && !(*cool > 0.0f))
            goto noStop;
    stop:
        w->flags88 &= 0xFFFF7FFF;
        WS_StopFireEmitters(fx);
    noStop:
        if (!(w->flags88 & 0x8000))
            *(Mat4*)((u8*)w->weaponFX + 0x134) = w->matrix;
        if (w->m_3F4 != NULL && w->m_3F4->IsPlayer_000AF083()) {
            Mat4 copy(w->matrix);
            if (*cool <= 0.0f && !(w->flags88 & 4))
                WS_StopBeams(fx);
        }
        WsHolderZone* zone;
        WsTrigger* triggers;
        if (!(*(u8*)g_gamePointers & 0x10) && w->m_3F4 != NULL &&
            (zone = *(WsHolderZone**)((u8*)w->m_3F4 + 0x1A0)) != NULL && (triggers = zone->triggers) != NULL &&
            (w->flags88 & 0x8000)) {
            if (s_chargeTarget == NULL) {
                s32 range = *(s32*)((u8*)fx->stats + 0x40);
                f32 best = (f32)(range * range);
                if (zone->triggerCount <= 0)
                    goto done;
                WsTrigger* t = triggers;
                for (s32 i = 0; i < (*(WsHolderZone**)((u8*)w->m_3F4 + 0x1A0))->triggerCount; i++, t++) {
                    u32 flags = t->flags;
                    if ((flags & 0x2000) && !(flags & 0x200)) {
                        x87 d = WS_DistanceSq_00017DC0(&w->m_3F4->pos, &t->pos);
                        f32 df = (f32)d;
                        if ((x87)best > d) {
                            x87 h = ((WsActor*)w->m_3F4->brain)->Fn_0002E030(&t->pos);
                            if ((x87)90.0f > (x87)fabs((double)h)) {
                                best = df;
                                s_chargeTarget = t;
                            }
                        }
                    }
                }
                if (s_chargeTarget == NULL)
                    goto done;
            }
            WsTrigger* target = s_chargeTarget;
            if (w->m_3F4->IsPlayer_000AF083()) {
                u8* aim = *(u8**)((u8*)w->m_3F4 + 0x3E0);
                if (aim != NULL) {
                    *(u32*)(aim + 0xC) = *(u32*)&target->pos.x;
                    *(u32*)(aim + 0x10) = *(u32*)&target->pos.y;
                    *(u32*)(aim + 0x14) = *(u32*)&target->pos.z;
                }
            } else {
                WsActor* bt = ((WsTurretBrain*)w->m_3F4->brain)->target;
                if (bt != NULL) {
                    *(u32*)&bt->pos.x = *(u32*)&target->pos.x;
                    *(u32*)&bt->pos.y = *(u32*)&target->pos.y;
                    *(u32*)&bt->pos.z = *(u32*)&target->pos.z;
                }
            }
            u8* brain = (u8*)w->m_3F4->brain;
            *(u32*)(brain + 0x334) = *(u32*)&target->pos.x;
            *(u32*)(brain + 0x338) = *(u32*)&target->pos.y;
            *(u32*)(brain + 0x33C) = *(u32*)&target->pos.z;
            *((u8*)w->m_3F4->brain + 0x344) = 1;
            if (*charge == 1.0f) {
                *((u8*)target + 0x31) &= 0xDF;
                s_chargeTarget = NULL;
            }
        }
    }
done:
    if (w->m_3F4 == NULL || (w->flags88 & 4)) {
        WS_StopFireEmitters(fx);
        WS_StopBeams(fx);
    }
    WS_GunScript(gp, w, &state, fx);
    var0 = state.var0;
    var1 = state.var1;
}

// ---- the mounted gun (0x00037354) -------------------------------------------------------
// ScriptSetup.cpp / LevelScripts helpers (names of those files).
struct WsScriptActor {
    void Fn_0002A905(f32 a);     // Cs_Actor_Fn_0002A905
    s32 Section_0002A829();      // Cs_Actor_Section_0002A829
};
PON_REF(0x0002A905, &WsScriptActor::Fn_0002A905);
PON_REF(0x0002A829, &WsScriptActor::Section_0002A829);
// Script_GetActorScript (LevelScript.h): the actor's script function.
s32 WS_GetActorScript_000245C3(GamePointers* gp, WsActor* actor, WsScriptState* state);
PON_REF(0x000245C3, &WS_GetActorScript_000245C3);
void WS_SetRouteFlags_00086B4E(WsActor* actor, u32 flags);   // AI_SetRouteFlags
PON_REF(0x00086B4E, &WS_SetRouteFlags_00086B4E);
s32 WS_CheckpointNumber_000428FE();                        // SX2Game_CheckpointNumber
PON_REF(0x000428FE, &WS_CheckpointNumber_000428FE);
s32 WS_MixManEnsure_00022E2B();                            // CSingleton<CNP3MixMan>::create
PON_REF(0x00022E2B, &WS_MixManEnsure_00022E2B);
// Forwards to Pad1_Rumble (MainScript.cpp).
void WS_Rumble_0002BC56(s32 motor, f32 strength, s32 frames, u8 fade, s32 slot);
PON_REF(0x0002BC56, &WS_Rumble_0002BC56);
// A pitch ratio from semitones (0.25..4; NP3).
x87 WS_SemitoneRatio_000E3853(f32 semitones);
PON_REF(0x000E3853, &WS_SemitoneRatio_000E3853);
struct WsSoundEngine3 {
    s32 ActivateMode_000CC55C(s32 mode);
    s32 DeactivateMode_000CC577(s32 mode, s32 a2);
    s32 SetVolume_000CADE2(s32 handle, s32 kind, f32 volume);
    s32 SetPitch_000CAE9F(s32 handle, s32 kind, f32 ratio);
};
PON_REF(0x000CC55C, &WsSoundEngine3::ActivateMode_000CC55C);
PON_REF(0x000CC577, &WsSoundEngine3::DeactivateMode_000CC577);
PON_REF(0x000CADE2, &WsSoundEngine3::SetVolume_000CADE2);
PON_REF(0x000CAE9F, &WsSoundEngine3::SetPitch_000CAE9F);
// The NP3 mix manager (CSingleton<CNP3MixMan>, 0x002EA6DC).
struct WsMixMan {
    s32 StartProgram_000D2F39(s32 program, s32 a2, s32 a3);
    s32 Fn_000D3097(s32 config, s32 a2, s32 a3);
};
PON_REF(0x000D2F39, &WsMixMan::StartProgram_000D2F39);
PON_REF(0x000D3097, &WsMixMan::Fn_000D3097);
extern WsMixMan* g_wsMixMan_002EA6DC;
PON_REF(0x002EA6DC, &g_wsMixMan_002EA6DC);
// 4-byte mix configurations by checkpoint (byte 1: the program).
extern u8* g_wsCheckpointMix_0030ACB0;
PON_REF(0x0030ACB0, &g_wsCheckpointMix_0030ACB0);
void Mat4_TransformPoint(const Vec3* v, Vec3* out, const Mat4* m);   // Matrix.cpp (0x001115A2)
PON_REF(0x001115A2, &Mat4_TransformPoint);

// CTurretCam (AnimEd/Camera.h, byte-packed): the fields the mounted gun uses.
#pragma pack(push, 1)
struct WsTurretCam {
    u8 m_000[0xA5];
    Mat4 frame;                  // 0xA5: the aim frame; its translation (0xD5) is the gun's position
    u8 m_E5[0xF4 - 0xE5];
    f32 m_F4;                    // 0xF4: 0..128: the barrel's spin (loop sound volume / 128, pitch)
    u8 m_F8[0x100 - 0xF8];
    f32 m_100;                   // 0x100: the spin-up (shoots from m_10C on)
    f32 m_104;                   // 0x104: the overheat lock (120 frames)
    u8 m_108[0x10C - 0x108];
    f32 m_10C;                   // 0x10C: 600
    f32 m_110;                   // 0x110: 90
    f32 m_114;                   // 0x114: m_F4 of the last frame
    s32 sound;                   // 0x118: the spin loop sound (-1; WS_CameraEvent clears it)
    s32 firing;                  // 0x11C: the firing state of the last frame
};
#pragma pack(pop)
PON_OFFSET(WsTurretCam, m_F4, 0xF4);
PON_OFFSET(WsTurretCam, firing, 0x11C);

// Pad 1's rumble for a mounted gun's shot (this file's .data; only read).
struct WsRumble {
    s32 motor;
    s32 frames;
    u8 fade;
    u8 m_09[3];
    f32 strength;
};
PON_DATA(0x002CDB80) static WsRumble s_mountedGunRumble = {5, 15, 1, {0, 0, 0}, 1.0f};

static inline void WS_PlayAt(s32 id, WsActor* w) {
    s32 handle = -1;
    WS_SoundEnsure_00022E10();
    if (g_wsSound_002EA6D8->Play_000CB7B3(id, 2, NULL, NULL, 0, &handle) == 1) {
        WS_SoundEnsure_00022E10();
        g_wsSound_002EA6D8->SetPosition_000CAF7C(handle, 2, w->pos.x, w->pos.y, w->pos.z);
    }
}

// A mounted gun (16-byte locals: var2 the heat, var3 the music section) seen
// through turret camera 12: the first frame sets up the gun actor (health
// 20000, the actor's script in var1, weapon record 7, muzzle (0, -25, 80), shot
// type 0xB9, sounds of record 7, effects) and var2 = stats +0x34. Each frame
// the gun takes the camera's aim frame and position for the frame's work (they
// are restored at the end): an overheat lock (+0x104) runs down (sound 0x4D7
// when it ends); with the barrel spun up (+0x100 >= +0x10C) the muzzle effect
// plays and the heat rises by a quarter frame per frame up to 30 (then sound
// 0x4C8 and a 120-frame lock), else it falls; the heat never drops below stats
// +0x34. The player's gun shows the spin in its red colour, switches the music
// by the actor's section and rumbles; a firing gun (+0xA0 bits 18/24) without
// lock-out (fx +0x14) fires (type 0xB9 from the transformed muzzle), with shot
// and muzzle effects. The spin loop (0x1A28) follows +0xF4 in volume and pitch;
// sounds 0x1A29 / 0x1A2A mark firing starting / stopping.
// PON_FIXTURE mounted: conv=thiscall args=ptr,0x40100100 ret=void seeds=800 poke=0x4F000100:int poke=0x4F000104:int
// PON_FIXTURE mounted: poke=0x4F000108:{0|0x41200000|0x41EF3333|0x41F00000|0xBF800000|0x41EE0000|0x80000000} poke=0x4F00010C:{0|1|2}
// PON_FIXTURE mounted: poke=0x40000104:{0|1} poke=0x40100194:{0|5|5|5|5|-1} poke=0x4010026C:0x40800000 poke=0x4010053C:0x40900000
// PON_FIXTURE mounted: poke=0x40100244:0x40A00000 poke=0x40100278:{0x40B00000|0} poke=0x401001A0:{0|0x40000|0x1000000|0x1040000|0xFFFFFFFF}
// PON_FIXTURE mounted: poke=0x40100140:float poke=0x40100144:float poke=0x40100150:float poke=0x40100160:float
// PON_FIXTURE mounted: poke=0x40100170:float poke=0x40100174:float poke=0x40100178:float poke=0x401001CC:float
// PON_FIXTURE mounted: poke=0x401001D0:float poke=0x401001D4:float poke=0x40900000:float poke=0x40900004:float
// PON_FIXTURE mounted: poke=0x40900008:float poke=0x40900050:{0xFFFF0194|0xFFFFFFFF}
// PON_FIXTURE mounted: poke=0x40900014:{0|0x40000000|0xBF800000|0x7FC00000|0x3C23D70A|0} poke=0x40900128:0x40C00000
// PON_FIXTURE mounted: poke=0x40C00034:{3|10|0|40} poke=0x002EB714:0x40D00000 poke=0x40D006D8:int poke=0x40D006DC:int
// PON_FIXTURE mounted: poke=0x40D006E0:{3|10|0} poke=0x003069D0:0x40E00000 poke=0x40E003C8:int poke=0x40E003CC:int
// PON_FIXTURE mounted: poke=0x40E003D0:int poke=0x002EF590:0x40F00000 poke=0x40F002AC:0x41000000
// PON_FIXTURE mounted: stub=0x00054C97:{0x41100000|0x41100000|0x41100000|0} poke=0x411000D5:float poke=0x411000D9:float
// PON_FIXTURE mounted: poke=0x411000DD:float poke=0x411000A5:float poke=0x411000C5:float
// PON_FIXTURE mounted: poke=0x411000F4:{0|0x42800000|0x43000000|0x7FC00000|0}
// PON_FIXTURE mounted: poke=0x41100100:{0|0x43960000|0x44160000|0x442F0000|0x44160000} poke=0x41100104:{0|0x3C23D70A|0x40A00000|0xBF800000|0}
// PON_FIXTURE mounted: poke=0x4110010C:{0x44160000|0|0x44160000} poke=0x41100110:{0x42B40000|0x40000000}
// PON_FIXTURE mounted: poke=0x41100114:{0|0x42800000|0x7FC00000|0} poke=0x41100118:{-1|5} poke=0x4110011C:{0|1|2}
// PON_FIXTURE mounted: poke=0x002EEC54:0x41200000 poke=0x41200144:{0x40100100|0x40100100|0} poke=0x002EEC5C:0x41300000
// PON_FIXTURE mounted: poke=0x413002B0:{0x3C888889|0x3F800000|0x40000000|0} poke=0x002EECA4:{0x3C888889|0x3F800000|0x3C888889|0x3F800000|0}
// PON_FIXTURE mounted: poke=0x002EA6D8:0x41400000 poke=0x002EA6DC:0x41500000 poke=0x0030ACB0:0x41600000
// PON_FIXTURE mounted: poke=0x41600000:int poke=0x41600004:int poke=0x41600008:int poke=0x4160000C:int
// PON_FIXTURE mounted: stub=0x000428FE:{0|1|2|3} stub=0x0002A829:{0|1|2} stub=0x000CB7B3:{1|0|1} out=0x000CB7B3:5
// PON_FIXTURE mounted: stub=0x000E3853:f{1|0.5|2|1.0000001} execute=0x0011012B execute=0x001101ED execute=0x001115A2
// PON_FIXTURE mounted: deref=0x0002B6B9:1:12 deref=0x0002B9C1:2:12 deref=0x0002B9C1:3:64 deref=0x0002E7FE:5:12
// PON_FIXTURE mounted: deref=0x0003144D:2@0x10:4 deref=0x0003144D:2@0x1C:8 deref=0x000245C3:2@0x10:4 deref=0x000245C3:2@0x1C:8
// PON_FIXTURE mounted: deref=0x00031689:2@0x10:4 deref=0x00031689:2@0x1C:8
// PON_TEST: use=mounted
PON_FUNC(0x00037354) void WsLocalVars::RunMountedGun_00037354(GamePointers* gp, WsActor* w) {
    WsScriptState state;
    state.brain = w->brain;
    state.var0 = var0;
    state.var1 = var1;
    s32 n = w->m_094;
    if (!((n > 0 && ((s32*)gp)[1] != 0) || n >= 0)) {
        w->m_094 = 0;
        w->m_098 = 0.0f;
        return;
    }
    WsWeaponFX* fx = w->weaponFX;
    if (w->m_094 == 0) {
        *(u32*)w->m_class |= 0x10;
        w->flags88 |= 0x20000;
        state.brain->m_0B8 = 3;
        state.brain->m_0C8 = 90.0f;
        ((WsScriptActor*)w)->Fn_0002A905(100.0f);
        w->m_458 = 1.0f;
        state.brain->m_0C0 = 50000.0f;
        state.brain->m_0C4 = 1.0f;
        s32 script = WS_GetActorScript_000245C3(gp, w, &state);
        state.var1 = script;
        var0 = state.var0;
        var1 = script;
        WS_SetRouteFlags_00086B4E(w, 0x800000);
        *(u32*)&state.brain->m_2D4 = 0x404000;
        w->m_3C0 = 20000.0f;
        w->m_3C4 = 20000.0f;
        w->flags88 |= 2;
        fx->muzzle.y = -25.0f;
        fx->muzzle.x = 0.0f;
        fx->muzzle.z = 80.0f;
        fx->m_0C = 0xC6A;
        fx->shotType = 0xB9;
        fx->m_0E = -1;
        fx->shotSounds[0] = g_wsSoundIds_003069D0[7].shotSounds[0];
        fx->shotSounds[1] = g_wsSoundIds_003069D0[7].shotSounds[1];
        fx->shotSounds[2] = g_wsSoundIds_003069D0[7].shotSounds[0];
        fx->shotSounds[3] = g_wsSoundIds_003069D0[7].shotSounds[1];
        fx->soundDelay = 0;
        fx->soundDelayPlayer = g_wsSoundIds_003069D0[7].delayPlayer;
        fx->soundDelayOther = g_wsSoundIds_003069D0[7].delayPlayer;
        fx->effectHit = 0xDCA;
        fx->effectHitAlt = -1;
        fx->effectMuzzle = 0x194;
        fx->m_52 = -1;
        fx->fireEffects[0] = 0x135E;
        fx->fireEffects[1] = 0x135F;
        fx->fireEffects[2] = 0x1360;
        fx->fireEffects[3] = 0x1361;
        fx->fireEffects[4] = 0x1362;
        fx->fireEffects[5] = 0x1363;
        fx->fireEffects[6] = 0x1365;
        fx->fireEffects[7] = 0x1367;
        fx->fireEffects[8] = 0x1368;
        fx->fireEffects[10] = -1;
        fx->effectMuzzle2 = -1;
        fx->m_4A = -1;
        fx->fireEffects[9] = 0x1364;
        fx->m_94 = 0xC;
        fx->m_14 = 0.0f;
        w->weaponFX = fx;
        fx->stats = &g_wsWeaponStats_002EB714[7];
        w->weaponFX->reserve = (s16)w->weaponFX->stats->m_2C;
        w->weaponFX->ammo = (s16)w->weaponFX->stats->m_30;
        *(f32*)&var2 = (f32)fx->stats->m_34;
        if (w->ai != NULL)
            w->ai->m_5F8 &= 0xFFFFFFFB;
    }
    WsTurretCam* cam = (WsTurretCam*)g_wsViewport_002EF590->blender->FindCamera_00054C97(0xC, 0, 1.0f);
    if (cam != NULL) {
        Mat4 saved(w->matrix);
        Vec3 savedPos;
        savedPos.x = w->pos.x;
        savedPos.y = w->pos.y;
        savedPos.z = w->pos.z;
        w->matrix = cam->frame;
        *(u32*)&w->pos.x = *(u32*)&cam->frame.m[12];
        *(u32*)&w->pos.y = *(u32*)&cam->frame.m[13];
        *(u32*)&w->pos.z = *(u32*)&cam->frame.m[14];
        if (cam->m_104 > 0.0f) {
            cam->m_104 = cam->m_104 - g_wsViewport_002EEC5C->frameTime / g_wsFrameTime_002EECA4;
            w->m_0A0 &= 0xFEFBFFFF;
            if (cam->m_104 <= 0.0f) {
                WS_PlayAt(0x4D7, w);
                Mat4 copy(w->matrix);
            }
        }
        f32* heat = (f32*)&var2;
        if (cam->m_100 >= cam->m_10C) {
            if (fx->effectMuzzle != -1) {
                Vec3 at;
                at.x = fx->muzzle.x;
                at.y = fx->muzzle.y;
                at.z = fx->muzzle.z;
                Mat4 m(w->matrix);
                at.x = at.x + m.m[12];
                at.y = at.y + m.m[13];
                at.z = at.z + m.m[14];
                WS_StartParticle_0002B6B9(fx->effectMuzzle, &at, 0, &w->matrix, 0x48800000, w->GetZone_000110A9(), NULL);
            }
            *heat = g_wsViewport_002EEC5C->frameTime / g_wsFrameTime_002EECA4 * 0.25f + *heat;
            if (*heat > 30.0f) {
                cam->m_104 = 120.0f;
                *heat = 30.0f;
                WS_PlayAt(0x4C8, w);
                Mat4 copy(w->matrix);
            }
        } else {
            *heat = *heat - g_wsViewport_002EEC5C->frameTime / g_wsFrameTime_002EECA4;
        }
        f32 least = (f32)fx->stats->m_34;
        if (least > *heat)
            *heat = least;
        if ((WsActor*)g_gamePointers->playerActor == w) {
            f32 spin = 0.0f;
            f32 half = cam->m_10C * 0.5f;
            if (cam->m_100 >= half)
                spin = (cam->m_100 - half) / (cam->m_110 + half) * 127.0f;
            w->m_08C |= 0x40;
            w->colour[0] = (u8)((s32)spin + 0x80);
            w->colour[1] = 0x80;
            w->colour[2] = 0x80;
            w->colour[3] = 0xFF;
            s32 section = ((WsScriptActor*)w)->Section_0002A829();
            if (section != var3) {
                if (section != 0) {
                    s32 cp = WS_CheckpointNumber_000428FE();
                    WS_SoundEnsure_00022E10();
                    ((WsSoundEngine3*)g_wsSound_002EA6D8)->ActivateMode_000CC55C(0);
                    WS_MixManEnsure_00022E2B();
                    g_wsMixMan_002EA6DC->StartProgram_000D2F39(g_wsCheckpointMix_0030ACB0[cp * 4 + 1], -1, 0);
                } else {
                    WS_SoundEnsure_00022E10();
                    ((WsSoundEngine3*)g_wsSound_002EA6D8)->DeactivateMode_000CC577(0, 0);
                    WS_MixManEnsure_00022E2B();
                    g_wsMixMan_002EA6DC->Fn_000D3097(2, -1, 0);
                }
                var3 = section;
            }
            if ((w->m_0A0 & 0x1040000) && fx->m_14 <= 0.0f)
                WS_Rumble_0002BC56(s_mountedGunRumble.motor, s_mountedGunRumble.strength, s_mountedGunRumble.frames,
                                   s_mountedGunRumble.fade, 0);
        }
        if ((w->m_0A0 & 0x1040000) && fx->m_14 <= 0.0f) {
            Mat4 frame;
            frame = w->matrix;
            Vec3 at;
            Mat4_TransformPoint(&fx->muzzle, &at, &w->matrix);
            frame.m[12] = at.x;
            frame.m[13] = at.y;
            frame.m[14] = at.z;
            w->Fire_0002B9C1(0xB9, 0, &at, &frame);
            WS_ShotEffects(gp, w, &state, fx);
            Vec3 flash;
            flash.x = 10.0f;
            flash.y = -65.0f;
            flash.z = 0.0f;
            WS_MuzzleEffects(gp, w, &state, fx, 1, &flash);
        }
        WS_WeaponSoundPos(gp, w, &state, fx, 1);
        if (fx->m_14 > 0.0f)
            fx->m_14 = fx->m_14 - g_wsViewport_002EEC5C->frameTime / g_wsFrameTime_002EECA4;
        else
            *(s32*)&fx->m_14 = var2;
        WS_SoundEnsure_00022E10();
        s32 firing = (w->m_0A0 & 0x1040000) != 0;
        WsSoundEngine* snd = g_wsSound_002EA6D8;
        if (cam->m_F4 != 0.0f && cam->m_114 == 0.0f)
            snd->Play_000CB7B3(0x1A28, 1, (void*)&WS_CameraEvent, NULL, 0, &cam->sound);
        s32 h = cam->sound;
        if (h != -1) {
            if (cam->m_F4 == 0.0f && cam->m_114 != 0.0f) {
                ((WsSoundEngine2*)snd)->Fn_000CB2B9(h, 1, 0, 0, 0);
                ((WsSoundEngine2*)snd)->Fn_000CABF9(cam->sound, 1);
                cam->sound = -1;
            } else {
                f32 volume = cam->m_F4 * 0.0078125f;
                snd->SetPosition_000CAF7C(h, 1, w->pos.x, w->pos.y, w->pos.z);
                f32 ratio = (f32)WS_SemitoneRatio_000E3853(volume - 0.5f);
                ((WsSoundEngine3*)snd)->SetVolume_000CADE2(cam->sound, 1, volume);
                ((WsSoundEngine3*)snd)->SetPitch_000CAE9F(cam->sound, 1, ratio);
            }
        }
        if (firing == 1) {
            if (cam->firing == 0) {
                s32 handle = -1;
                if (snd->Play_000CB7B3(0x1A29, 1, NULL, NULL, 0, &handle) == 1)
                    snd->SetPosition_000CAF7C(handle, 1, w->pos.x, w->pos.y, w->pos.z);
            }
        } else if (cam->firing == 1) {
            s32 handle = -1;
            if (snd->Play_000CB7B3(0x1A2A, 1, NULL, NULL, 0, &handle) == 1)
                snd->SetPosition_000CAF7C(handle, 1, w->pos.x, w->pos.y, w->pos.z);
        }
        *(u32*)&cam->m_114 = *(u32*)&cam->m_F4;
        cam->firing = firing;
        w->matrix = saved;
        w->pos.x = savedPos.x;
        w->pos.y = savedPos.y;
        w->pos.z = savedPos.z;
    }
    var0 = state.var0;
    var1 = state.var1;
}
