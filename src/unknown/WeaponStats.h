// WeaponStats.h - weapon/projectile type tests, weapon stats lookup, equipping
// and firing (functions 0x0004968E-0x0004B22A).
//
// File name unknown (no __FILE__); "WeaponStats" is descriptive. The code lies
// between CSX3Ticker (SX3Ticker.cpp) and SXCamera.cpp, so it is probably a
// Shiny file in Matrix\Shared\General linked between them (hypothesis, e.g.
// SX3W*.cpp by alphabetical link order).
//
// Weapon and projectile types are values of the actor class description's +0x2C
// (actor+0x144). The type groups below follow from the binary: each weapon type
// has a projectile type in Weapon_SetupStats (e.g. 0xD5 -> 0xDA), the
// "pistol" weapons (Weapon_IsPistol) fire exactly the projectiles of
// Weapon_IsPistolBullet, thrown weapons (Weapon_IsThrowable) the grenades of
// Weapon_IsGrenade. Group names are hypotheses; see docs/findings/WeaponStats.md.
#pragma once
#include <pon/pon.h>

#include "unknown/GamePointers.h"
#include "unknown/Vec3.h"

// ---- stats tables ------------------------------------------------------------------------
// Record of common\misc\WeaponStats16.bin (0xF4 bytes); the table pointer is at
// 0x002EB714 (loaded by 0x0003FD5F). Index 0 is the pistol default.
struct WeaponStatsRecord {
    u8 m_000[0xD4];
    s32 m_0D4;          // 0xD4: Actor_CanEquip requires it in both weapons' records
    u8 m_0D8[0xF4 - 0xD8];
};
PON_SIZE(WeaponStatsRecord, 0xF4);
PON_OFFSET(WeaponStatsRecord, m_0D4, 0xD4);

// Record of common\misc\GrenadeStats6.bin (0x90 bytes); the table pointer is at
// 0x002EB710. Records 0-3 belong to the grenades (Grenade_StatsIndex), the
// others to other weapons (Weapon_SetupStats).
struct GrenadeStatsRecord {
    u8 m_00[0x14];
    f32 m_14;           // 0x14: returned * 100 by Grenade_GetStat14*
    u8 m_18[0x90 - 0x18];
};
PON_SIZE(GrenadeStatsRecord, 0x90);

extern GrenadeStatsRecord* g_grenadeStats;   // 0x002EB710
extern WeaponStatsRecord* g_weaponStats;     // 0x002EB714

// ---- per-actor blocks ----------------------------------------------------------------------
// "RibbonFX" (0xE14 bytes, allocated through the platform alloc callback).
// Only the first four words are set here (meaning unknown).
struct RibbonFX {
    s32 m_00;
    s32 m_04;
    s32 m_08;
    s32 m_0C;
    u8 m_10[0xE14 - 0x10];
};
PON_SIZE(RibbonFX, 0xE14);

// "bulletFX" (0x74 bytes) at actor+0x438 of a projectile.
struct BulletFX {
    u8 m_00[0x68];
    WeaponStatsRecord* m_weaponStats;    // 0x68
    GrenadeStatsRecord* m_grenadeStats;  // 0x6C
    RibbonFX* m_ribbon;                  // 0x70
};
PON_SIZE(BulletFX, 0x74);

// "weaponFX" (0x17C bytes) at actor+0x43C of a weapon (0x000AC2A9 allocates it).
struct WeaponFX {
    u8 m_000[0x9C];
    s16 m_ammo;                          // 0x9C: one less per shot; at 0 the weapon is dropped
    s16 m_09E;                           // 0x9E: added to m_ammo by Weapon_GetAmmo (hypothesis: reserve)
    u8 m_0A0[0x128 - 0xA0];
    WeaponStatsRecord* m_weaponStats;    // 0x128
    GrenadeStatsRecord* m_grenadeStats;  // 0x12C
    RibbonFX* m_ribbon;                  // 0x130: copied into the projectiles' RibbonFX
    u8 m_134[0x17C - 0x134];
};
PON_SIZE(WeaponFX, 0x17C);
PON_OFFSET(WeaponFX, m_ammo, 0x9C);
PON_OFFSET(WeaponFX, m_weaponStats, 0x128);

// ---- the actor, as far as this file uses it -----------------------------------------------
// A view of SX2Actor (other fields in Matrix/Shared/General/SX3Player.h), kept
// under its own name so the two partial layouts stay apart.
struct WeaponActor;

struct WeaponActorClass {               // actor+0x144: the actor's class description
    u8 m_00[0x28];
    s32 m_category;                     // 0x28: 0x13, 0x1C-0x1E, 1, 2 are tested here
    s32 m_type;                         // 0x2C: weapon / projectile type
};
PON_OFFSET(WeaponActorClass, m_type, 0x2C);

struct WeaponActorFaction {             // brain+0x5C
    u8 m_000[0x324];
    u32 m_324;                          // 0x324: bit 13 lets Weapon_Fire throw a grenade
    u8 m_328[0x330 - 0x328];
    u32 m_330;                          // 0x330: bit 26 tested together with pistols
};
PON_OFFSET(WeaponActorFaction, m_324, 0x324);
PON_OFFSET(WeaponActorFaction, m_330, 0x330);

struct WeaponActorBrain {               // actor+0x16C
    u8 m_000[0x5C];
    WeaponActorFaction* m_faction;      // 0x5C
    u8 m_060[0x188 - 0x60];
    u8 m_188;                           // 0x188: AI shooters use up special weapons only while set
    u8 m_189[0x328 - 0x189];
    s32 m_grenadeIndex;                 // 0x328: Grenade_TypeFromIndex() of it is thrown

    // false only for the player's brain (+0x60 == player actor) without bit 0x80 of +0xB1.
    bool CanThrow_00083AF4();
    void OnGrenadeSpawned_0008368A(WeaponActor* grenade);
};
PON_OFFSET(WeaponActorBrain, m_188, 0x188);
PON_OFFSET(WeaponActorBrain, m_grenadeIndex, 0x328);

struct WeaponActorAI864 {
    u8 m_00[0x75];
    bool m_75;                          // 0x75: when clear, an AI actor may not equip
};

struct WeaponActorAI {                  // actor+0x178
    u8 m_000[0x5D8];
    u32 m_5D8;                          // 0x5D8: bits 0x00FE4000 cleared when a weapon runs empty
    u8 m_5DC[0x864 - 0x5DC];
    WeaponActorAI864* m_864;
};
PON_OFFSET(WeaponActorAI, m_5D8, 0x5D8);
PON_OFFSET(WeaponActorAI, m_864, 0x864);

struct WeaponActorTeam {                // actor+0x1A0
    u32 m_00;
    s32 m_id;                           // 0x04
};

struct WeaponActorTarget {              // actor+0x3E0
    u8 m_00[0x0C];
    Vec3 m_pos;                         // 0x0C
};

// The actor's inventory (class of 0x0003B26F "Inventory"; functions in another file).
struct WeaponInventory {
    u8 m_00[0x28];
    s32 m_count;                        // 0x28: nothing to equip while 0

    WeaponActor* GetItem_0003B089(WeaponActor* owner, s32 index, s32 a3);
    void Remove_0003B4D0(WeaponActor* owner, WeaponActor* item, s32 a3, s32 a4, s32 a5);
};
PON_OFFSET(WeaponInventory, m_count, 0x28);

struct WeaponActor {
    u8 m_000[0x88];
    u32 m_flags88;                      // 0x88: bit 0x800 cleared when the weapon in hand runs empty
    u8 m_08C[0x94 - 0x8C];
    s32 m_094;                          // 0x94: -1 for a dropped weapon
    f32 m_098;                          // 0x98: -1.0f for a dropped weapon
    u8 m_09C[0xCC - 0x9C];
    Vec3 m_pos;                         // 0xCC
    u8 m_0D8[0x144 - 0xD8];
    WeaponActorClass* m_class;          // 0x144
    s32 m_type;                         // 0x148: 0x60 tested
    u8 m_14C[0x16C - 0x14C];
    WeaponActorBrain* m_brain;          // 0x16C
    u8 m_170[0x178 - 0x170];
    WeaponActorAI* m_ai;                // 0x178
    u8 m_17C[0x1A0 - 0x17C];
    WeaponActorTeam* m_team;            // 0x1A0
    u8 m_1A4[0x3C0 - 0x1A4];
    f32 m_3C0;                          // 0x3C0: Weapon_GetAmmo of a gun
    u8 m_3C4[0x3E0 - 0x3C4];
    WeaponActorTarget* m_target;        // 0x3E0
    u8 m_3E4[0x3F8 - 0x3E4];
    WeaponActor* m_owner;               // 0x3F8: the shooter of a projectile
    u8 m_3FC[0x41C - 0x3FC];
    WeaponActor* m_leftWeapon;          // 0x41C (hypothesis: left hand)
    WeaponActor* m_rightWeapon;         // 0x420 (hypothesis: right hand, the main weapon)
    u8 m_424[0x428 - 0x424];
    WeaponActor* m_pendingLeft;         // 0x428 (hypothesis; set by 0x000B4F02)
    WeaponActor* m_pendingRight;        // 0x42C (hypothesis; set by 0x000B4F02)
    u8 m_430[0x438 - 0x430];
    BulletFX* m_bulletFX;               // 0x438
    WeaponFX* m_weaponFX;               // 0x43C
    WeaponInventory* m_inventory;       // 0x440
    u8 m_444[0x46C - 0x444];
    s32 m_46C;                          // 0x46C: projectiles are not registered while set
};
PON_OFFSET(WeaponActor, m_flags88, 0x88);
PON_OFFSET(WeaponActor, m_094, 0x94);
PON_OFFSET(WeaponActor, m_pos, 0xCC);
PON_OFFSET(WeaponActor, m_class, 0x144);
PON_OFFSET(WeaponActor, m_brain, 0x16C);
PON_OFFSET(WeaponActor, m_team, 0x1A0);
PON_OFFSET(WeaponActor, m_3C0, 0x3C0);
PON_OFFSET(WeaponActor, m_target, 0x3E0);
PON_OFFSET(WeaponActor, m_owner, 0x3F8);
PON_OFFSET(WeaponActor, m_leftWeapon, 0x41C);
PON_OFFSET(WeaponActor, m_rightWeapon, 0x420);
PON_OFFSET(WeaponActor, m_pendingRight, 0x42C);
PON_OFFSET(WeaponActor, m_bulletFX, 0x438);
PON_OFFSET(WeaponActor, m_inventory, 0x440);
PON_OFFSET(WeaponActor, m_46C, 0x46C);

// ---- functions of this file ----------------------------------------------------------------
bool Weapon_IsType4A(s32 type);                                   // 0x0004968E
bool Weapon_IsTypeA8(s32 type);                                   // 0x00049697: 0xA8-0xAB, 0x109
bool Weapon_IsTypeAE(s32 type);                                   // 0x000496B6: 0xAE-0xAF, 0x117
bool Weapon_IsGrenade(s32 type);                                  // 0x000496D5
bool Weapon_IsPistolBullet(s32 type);                             // 0x000496F5
bool Weapon_IsBullet(s32 type, BOOL withPistolBullets);           // 0x00049764
bool Weapon_IsPistol(s32 type);                                   // 0x0004980A
bool Weapon_IsGun(s32 type, BOOL withPistols);                    // 0x00049856
bool Weapon_IsMelee(s32 type);                                    // 0x00049901
bool Weapon_IsThrowable(s32 type);                                // 0x0004994A
bool Weapon_IsWeapon(s32 type);                                   // 0x0004996A
bool Actor_HasGun(WeaponActor* actor);                            // 0x0004999B
s32 Grenade_StatsIndex(s32 type);                                 // 0x000499C4
s32 Grenade_WeaponStatsIndex(s32 type);                           // 0x000499EB
s32 Grenade_TypeFromIndex(s32 index);                             // 0x00049A16
x87 Grenade_GetStat14(s32 type);                                  // 0x00049A37
x87 Grenade_GetStat14ByIndex(s32 index);                          // 0x00049A5A
s32 Weapon_GetAmmo(WeaponActor* weapon);                          // 0x00049A99
bool Actor_CanEquip(WeaponActor* actor, WeaponActor* item, bool checkStats);   // 0x00049AD3
x87 Player_TargetDistance();                                      // 0x00049B7E
void Projectile_Register(WeaponActor* projectile, s32 type);      // 0x00049BDA
bool Actor_EquipFromInventory(WeaponActor* actor, s32 type);      // 0x00049CFC
bool Actor_WeaponCheck_00049DAC(WeaponActor* actor);              // 0x00049DAC
bool Actor_HasCategory13Weapon(WeaponActor* actor);               // 0x00049E0D
bool Actor_WeaponCheck_00049E2C(WeaponActor* actor);              // 0x00049E2C
void Weapon_SetupStats(WeaponActor* weapon, s32* outProjectile, s32* outClass);  // 0x00049EA1
x87 Acos_0004AE43(f32 x);                                         // 0x0004AE43: acos of x clamped to [-1, 1]
void Weapon_Fire(WeaponActor* shooter, Vec3* pos, WeaponActor* weapon);         // 0x0004AE80
