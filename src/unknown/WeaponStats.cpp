// WeaponStats.cpp - weapon/projectile type tests, the weapon stats lookup,
// equipping from the inventory and firing (0x0004968E-0x0004B22A, after
// CSX3Ticker and before SXCamera.cpp). See WeaponStats.h for what is known.
#include "WeaponStats.h"

#include <pon/crt.h>

#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"

extern "C" double asin(double x);   // CRT 0x001FA764 (config/symbols.d/WeaponStats.tsv)

// ---- externals -------------------------------------------------------------------------
PON_REF(0x002EB710, &g_grenadeStats);
PON_REF(0x002EB714, &g_weaponStats);

PON_REF(0x00083AF4, &WeaponActorBrain::CanThrow_00083AF4);
PON_REF(0x0008368A, &WeaponActorBrain::OnGrenadeSpawned_0008368A);
PON_REF(0x0003B089, &WeaponInventory::GetItem_0003B089);
PON_REF(0x0003B4D0, &WeaponInventory::Remove_0003B4D0);

// Creates an actor of `type` (here a projectile, owned by `owner`).
WeaponActor* SpawnActor_000B2155(s32 type, s32 team, Vec3* pos, int a4, int a5, int a6, WeaponActor* owner,
                                 int a8);
PON_REF(0x000B2155, &SpawnActor_000B2155);
// Puts `item` into actor+0x42C (rightHand) or +0x428 (hypothesis: the weapon to take next).
void Actor_QueueWeapon_000B4F02(WeaponActor* actor, WeaponActor* item, bool rightHand);
PON_REF(0x000B4F02, &Actor_QueueWeapon_000B4F02);
// Takes `item` into a hand (+0x41C for category 1 items, ...); does not read rightHand.
void Actor_TakeWeapon_000B59FB(WeaponActor* actor, WeaponActor* item, bool rightHand, s32 a4, s32 a5);
PON_REF(0x000B59FB, &Actor_TakeWeapon_000B59FB);
// Called for an empty weapon after the shot that emptied it, then the weapon is
// removed from the inventory and 0x000ABDDA is called on it (names descriptive).
void Weapon_OnEmpty_000BB200(WeaponActor* projectile, WeaponActor* weapon);
void Weapon_Drop_000ABDDA(WeaponActor* weapon, s32 a2, s32 a3);
PON_REF(0x000BB200, &Weapon_OnEmpty_000BB200);
PON_REF(0x000ABDDA, &Weapon_Drop_000ABDDA);

// Methods of the collision world (gamepointers+0x1BC) that take a projectile:
// grenades with their stats records, bullets with the stats of the shooter's
// weapon, and other projectiles.
void __thiscall CollisionWorld_AddGrenade_001075F7(SXCollisionWorld* world, WeaponActor* projectile,
                                                   WeaponStatsRecord* stats, GrenadeStatsRecord* grenade);
void __thiscall CollisionWorld_AddBullet_00108143(SXCollisionWorld* world, WeaponActor* projectile,
                                                  WeaponStatsRecord* stats, GrenadeStatsRecord* grenade);
void __thiscall CollisionWorld_AddProjectile_00106A5B(SXCollisionWorld* world, WeaponActor* projectile);
PON_REF(0x001075F7, &CollisionWorld_AddGrenade_001075F7);
PON_REF(0x00108143, &CollisionWorld_AddBullet_00108143);
PON_REF(0x00106A5B, &CollisionWorld_AddProjectile_00106A5B);

// |this - other|, the CRT sqrt's ST0 result returned unrounded (another file).
x87 __thiscall Vec3_Distance_00011030(const Vec3* self, const Vec3* other);
PON_REF(0x00011030, &Vec3_Distance_00011030);

static inline WeaponActor* PlayerActor() {
    return (WeaponActor*)g_gamePointers->playerActor;
}

// ---- test fixtures -----------------------------------------------------------------------
// "held": the actor argument (0x40000100) holds 0x40A00100 in its right hand
// (class 0x40A10000, weaponFX 0x40A20000 -> stats 0x40A30000).
// PON_FIXTURE held: poke=0x40000520:{0|0x40A00100|0x40A00100|0x40A00100} poke=0x40A00244:0x40A10000
// PON_FIXTURE held: poke=0x40A0053C:0x40A20000 poke=0x40A20128:0x40A30000
// "brain": the actor argument's brain 0x40B00000 -> faction 0x40B10000; actor type +0x148.
// PON_FIXTURE brain: poke=0x4000026C:0x40B00000 poke=0x40B0005C:0x40B10000
// PON_FIXTURE brain: poke=0x40B10330:{0|0x04000000|0xFBFFFFFF} poke=0x40000248:{0|0x60|0x61}

// ---- type tests --------------------------------------------------------------------------
// PON_TEST: args={0|0x49|0x4A|0x4B|0xFFFFFF4A} ret=bool
PON_FUNC(0x0004968E) bool Weapon_IsType4A(s32 type) {
    return type == 0x4A;
}

// PON_TEST: args={0|0xA7|0xA8|0xA9|0xAB|0xAC|0x108|0x109|0x10A|-1} ret=bool
PON_FUNC(0x00049697) bool Weapon_IsTypeA8(s32 type) {
    return (type >= 0xA8 && type <= 0xAB) || type == 0x109;
}

// PON_TEST: args={0|0xAD|0xAE|0xAF|0xB0|0x116|0x117|0x118|-1} ret=bool
PON_FUNC(0x000496B6) bool Weapon_IsTypeAE(s32 type) {
    return (type >= 0xAE && type <= 0xAF) || type == 0x117;
}

// The projectiles of the thrown weapons (Weapon_IsThrowable): grenades.
// PON_TEST: args={0|7|8|9|0xE|0xF|0x10|0x11|0xB0|0xB1|0xB2|-1} ret=bool
PON_FUNC(0x000496D5) bool Weapon_IsGrenade(s32 type) {
    return type == 8 || (type >= 0xF && type <= 0x10) || type == 0xB1;
}

// The projectiles of the Weapon_IsPistol weapons.
// PON_TEST: args={0|0xC0|0xC1|0xC2|0xD9|0xDA|0xDB|0xDC|0xDD|0xDE|0xE9|0xED|0xF1|0xF7|0xF9|0xFA|0xFB|0xFC|0x105|0x106|-1}
// PON_TEST: ret=bool seeds=256
PON_FUNC(0x000496F5) bool Weapon_IsPistolBullet(s32 type) {
    switch (type) {
    case 0xC1:
    case 0xDA:
    case 0xDB:
    case 0xDC:
    case 0xDE:
    case 0xE9:
    case 0xED:
    case 0xF1:
    case 0xF7:
    case 0xF9:
    case 0xFA:
    case 0xFC:
    case 0x105:
        return true;
    }
    return false;
}

// The projectiles of the Weapon_IsGun(type, FALSE) weapons, and with the flag
// also the pistol bullets.
// PON_TEST: args={0|0xBD|0xBE|0xBF|0xC0|0xC1|0xC2|0xC9|0xCC|0xCD|0xCE|0xCF|0xD0|0xD1|0xD2|0xDA|0xDD|0xE3|0xE5|0xE7|0xEA|0xED|0xEF|0xF3|0xF5|0x105|0x10B|0x122|0x124|0x125|-1},{0|1|2}
// PON_TEST: ret=bool seeds=512 execute=0x000496F5
PON_FUNC(0x00049764) bool Weapon_IsBullet(s32 type, BOOL withPistolBullets) {
    switch (type) {
    case 0xBE:
    case 0xBF:
    case 0xC0:
    case 0xC2:
    case 0xC9:
    case 0xCC:
    case 0xCD:
    case 0xCE:
    case 0xCF:
    case 0xD0:
    case 0xD1:
    case 0xDD:
    case 0xE3:
    case 0xE5:
    case 0xE7:
    case 0xEA:
    case 0xED:
    case 0xEF:
    case 0xF3:
    case 0xF5:
    case 0x105:
    case 0x10B:
    case 0x122:
    case 0x124:
        return true;
    }
    if (withPistolBullets && Weapon_IsPistolBullet(type))
        return true;
    return false;
}

// Weapons with the pistol's class (4) in Weapon_SetupStats, plus 0x80, 0xE8 and
// 0xF0 (hypothesis: one-handed guns).
// PON_TEST: args={0|0x7F|0x80|0x81|0xD4|0xD5|0xD6|0xD7|0xD8|0xD9|0xDA|0xE8|0xEF|0xF0|0xF1|0xF6|0xF7|0xF8|0xFB|0xFC|0xFD|0xFE|-1}
// PON_TEST: ret=bool seeds=256
PON_FUNC(0x0004980A) bool Weapon_IsPistol(s32 type) {
    switch (type) {
    case 0x80:
    case 0xD5:
    case 0xD6:
    case 0xD7:
    case 0xD9:
    case 0xE8:
    case 0xF0:
    case 0xF6:
    case 0xF8:
    case 0xFB:
    case 0xFD:
        return true;
    }
    return false;
}

// Weapons that fire Weapon_IsBullet projectiles; the flag adds the pistols.
// PON_TEST: args={0|0x7D|0x7E|0x7F|0x80|0x81|0x82|0xA3|0xA4|0xA5|0xC3|0xC4|0xC8|0xC9|0xCA|0xCB|0xCC|0xD5|0xD8|0xE1|0xE2|0xE3|0xE4|0xE6|0xE8|0xEA|0xEB|0xEC|0xED|0xEE|0xF2|0xF4|0xF6|0x103|0x104|0x105|0x10A|0x121|0x122|0x123|0x124|-1},{0|1|2}
// PON_TEST: ret=bool seeds=768 execute=0x0004980A
PON_FUNC(0x00049856) bool Weapon_IsGun(s32 type, BOOL withPistols) {
    switch (type) {
    case 0x7E:
    case 0x7F:
    case 0x81:
    case 0xA4:
    case 0xC4:
    case 0xC5:
    case 0xC6:
    case 0xC7:
    case 0xC8:
    case 0xCA:
    case 0xCB:
    case 0xD8:
    case 0xE2:
    case 0xE4:
    case 0xE6:
    case 0xEB:
    case 0xEC:
    case 0xEE:
    case 0xF2:
    case 0xF4:
    case 0x104:
    case 0x10A:
    case 0x121:
    case 0x123:
        return true;
    }
    if (withPistols && Weapon_IsPistol(type))
        return true;
    return false;
}

// Weapons without projectile and grenade stats (hypothesis: melee weapons).
// PON_TEST: args={0|5|6|7|8|9|0x28|0x29|0x2A|0x2B|0x2C|0x2D|0x2E|0x2F|0xBA|0xBB|0xBC|0xBD|0x16F|0x170|0x171|0x172|-1}
// PON_TEST: ret=bool seeds=256
PON_FUNC(0x00049901) bool Weapon_IsMelee(s32 type) {
    return type == 0x29 || type == 9 || type == 0x2B || type == 0x2D || type == 6 || type == 0x171 || type == 0x2A ||
           type == 0x170 || type == 0x2E || type == 0xBC || type == 0xBB;
}

// Weapons whose projectiles are grenades (0xB -> 8, 0x21 -> 0x10, 0x22 -> 0xF, 0xB0 -> 0xB1).
// PON_TEST: args={0|0xA|0xB|0xC|0x20|0x21|0x22|0x23|0xAF|0xB0|0xB1|-1} ret=bool
PON_FUNC(0x0004994A) bool Weapon_IsThrowable(s32 type) {
    return type == 0xB || type == 0xB0 || type == 0x21 || type == 0x22;
}

// PON_TEST: args={0|6|0xB|0x21|0x7E|0x80|0xB0|0xBB|0xC4|0xD5|0xE8|0xFD|0x104|0x171|0xC1|0x4A|-1} ret=bool seeds=256
// PON_TEST: execute=0x00049901,0x0004994A,0x00049856,0x0004980A
PON_FUNC(0x0004996A) bool Weapon_IsWeapon(s32 type) {
    return Weapon_IsMelee(type) || Weapon_IsThrowable(type) || Weapon_IsGun(type, TRUE);
}

// PON_TEST: args=ptr ret=bool use=held poke=0x40A1002C:{0|0x7E|0x80|0xD5|0x6|0xB} execute=0x00049856,0x0004980A
PON_FUNC(0x0004999B) bool Actor_HasGun(WeaponActor* actor) {
    if (actor->m_rightWeapon == NULL)
        return false;
    return Weapon_IsGun(actor->m_rightWeapon->m_class->m_type, TRUE);
}

// ---- grenades ----------------------------------------------------------------------------
// PON_TEST: args={0|7|8|9|0xE|0xF|0x10|0x11|0xB0|0xB1|0xB2|-1} ret=int
PON_FUNC(0x000499C4) s32 Grenade_StatsIndex(s32 type) {
    switch (type) {
    case 8:
        return 0;
    case 0xF:
        return 2;
    case 0x10:
        return 1;
    case 0xB1:
        return 3;
    }
    return 0;
}

// PON_TEST: args={0|7|8|9|0xE|0xF|0x10|0x11|0xB0|0xB1|0xB2|-1} ret=int
PON_FUNC(0x000499EB) s32 Grenade_WeaponStatsIndex(s32 type) {
    switch (type) {
    case 8:
        return 10;
    case 0xF:
        return 12;
    case 0x10:
        return 11;
    case 0xB1:
        return 13;
    }
    return 0;
}

// PON_TEST: args={0|1|2|3|4|-1} ret=int
PON_FUNC(0x00049A16) s32 Grenade_TypeFromIndex(s32 index) {
    switch (index) {
    case 0:
        return 8;
    case 1:
        return 0xF;
    case 2:
        return 0x10;
    }
    return 0xB1;
}

// "stats": the grenade stats table at 0x40E00000 (field +0x14 of records 0-3 poked).
// PON_FIXTURE stats: poke=0x002EB710:0x40E00000 poke=0x40E00014:{0x3F800000|0x3DCCCCCD|0x7FC00000|0xC2C80001}
// PON_FIXTURE stats: poke=0x40E000A4:{0x41200000|0x3EAAAAAB} poke=0x40E00134:{0x3C23D70A|0x4479FFFF} poke=0x40E001C4:0x3F000000

// The product stays on the x87 stack (returned unrounded).
// PON_TEST: args={0|8|0xF|0x10|0xB1|0x11} ret=double use=stats execute=0x000499C4
PON_FUNC(0x00049A37) x87 Grenade_GetStat14(s32 type) {
    return (x87)g_grenadeStats[Grenade_StatsIndex(type)].m_14 * 100.0f;
}

// Indices as in Grenade_TypeFromIndex (1 = type 0xF = record 2); others give 0.
// PON_TEST: args={0|1|2|3|-1} ret=double use=stats
PON_FUNC(0x00049A5A) x87 Grenade_GetStat14ByIndex(s32 index) {
    f32 value;
    switch (index) {
    case 0:
        value = g_grenadeStats[0].m_14;
        break;
    case 1:
        value = g_grenadeStats[2].m_14;
        break;
    case 2:
        value = g_grenadeStats[1].m_14;
        break;
    default:
        return 0.0f;
    }
    return (x87)value * 100.0f;
}

// ---- weapons held by actors ----------------------------------------------------------------
// A gun's count is the float at +0x3C0, otherwise ammo + reserve (hypothesis).
// PON_TEST: args=ptr ret=int poke=0x40000244:0x40100000 poke=0x4010002C:{0|0x7E|0xD5|0x6|0xB}
// PON_TEST: poke=0x400004C0:{0|0x3F800000|0x42C80000|0xC0400000|0x4E6E6B28|0x3F7FFFFF}
// PON_TEST: poke=0x4000053C:0x40200000 poke=0x4020009C:int execute=0x00049856,0x0004980A
PON_FUNC(0x00049A99) s32 Weapon_GetAmmo(WeaponActor* weapon) {
    if (Weapon_IsGun(weapon->m_class->m_type, TRUE))
        return (s32)weapon->m_3C0;
    return weapon->m_weaponFX->m_09E + weapon->m_weaponFX->m_ammo;
}

// Whether `actor` may take `item` (both actors). The player skips the stats
// test unless `strict`; other actors may take category 1/2 items, but not
// while their AI's +0x864->+0x75 is clear.
// PON_TEST: args=ptr,ptr,bool ret=bool seeds=512 use=held
// PON_TEST: poke=0x40100244:0x40110000 poke=0x40110028:{0|1|2|3|0x13|0x1C|0x1D|0x1E|0|0|0|0}
// PON_TEST: poke=0x40A10028:{0|0x13|0|0|5} poke=0x40100100:0 poke=0x002EEC54:0x40900000 poke=0x40900144:{0|0x40000100}
// PON_TEST: poke=0x40000278:{0|0x40C00000|0x40C00000} poke=0x40C00864:{0|0x40C10000|0x40C10000} poke=0x40C10075:{0|1}
// PON_TEST: poke=0x40A300D4:{0|1|1} poke=0x4010053C:0x40120000 poke=0x40120128:0x40130000 poke=0x401300D4:{0|1}
PON_FUNC(0x00049AD3) bool Actor_CanEquip(WeaponActor* actor, WeaponActor* item, bool strict) {
    s32 category = item->m_class->m_category;
    if (category == 0x13 || category == 0x1C || category == 0x1D || category == 0x1E)
        return true;
    WeaponActor* weapon = actor->m_rightWeapon;
    if (weapon == NULL || weapon->m_class->m_category == 0x13)
        return true;
    if (actor == PlayerActor()) {
        if (!strict)
            return true;
    } else {
        if (category == 1 || category == 2)
            return true;
        if (actor->m_ai != NULL && actor->m_ai->m_864 != NULL && !actor->m_ai->m_864->m_75)
            return false;
    }
    if (weapon->m_weaponFX->m_weaponStats->m_0D4 == 0)
        return false;
    return item->m_weaponFX->m_weaponStats->m_0D4 != 0;
}

// Distance from the player to its target (+0x3E0), 0 without one. The original
// also tests the member's address (&player->m_target) against NULL.
// PON_TEST: ret=double poke=0x002EEC54:0x40900000 poke=0x40900144:{0|0x40000100|0x40000100|0xFFFFFC20}
// PON_TEST: poke=0x400004E0:{0|0x40100000|0x40100000} poke=0x4010000C:float poke=0x40100010:float poke=0x40100014:float
PON_FUNC(0x00049B7E) x87 Player_TargetDistance() {
    WeaponActor* player = PlayerActor();
    if (player != NULL) {
        WeaponActorTarget** target = &player->m_target;
        __asm__("" : "+r"(target));   // MSVC keeps the address test; clang would fold it
        if (target != NULL && *target != NULL) {
            Vec3 pos = (*target)->m_pos;
            return Vec3_Distance_00011030(&pos, &player->m_pos);
        }
    }
    return 0.0f;
}

// Hands a new projectile to the collision world: grenades (except 0xB1) with
// their stats records, bullets with the stats of the shooter's weapon (the
// right-hand one when it is a gun), other projectiles while the clock is past 1.
// PON_TEST: args=ptr,{0x3C|8|0xF|0x10|0xB1|0xBE|0xC1|0xDA|0x4A|0x7E|0xD5|0xD8|0x6|0} ret=void seeds=512
// PON_TEST: poke=0x4000056C:{0|0|0|1} poke=0x40000244:0x40100000 poke=0x4010002C:{8|0xF|0x10|0xB1|7}
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x409001BC:0x40910000 poke=0x40900004:{0|1|2|0x7FFFFFFF|0x80000000}
// PON_TEST: poke=0x002EB710:0x40E00000 poke=0x002EB714:0x40F00000
// PON_TEST: poke=0x400004F8:0x40200100 poke=0x40200520:0x40300100 poke=0x4020051C:0x40400100
// PON_TEST: poke=0x40300244:0x40310000 poke=0x4031002C:{0x7E|0xD5|6} poke=0x4030053C:0x40320000
// PON_TEST: poke=0x4040053C:0x40420000
// PON_TEST: execute=0x000496D5,0x000499C4,0x000499EB,0x00049764,0x000496F5,0x00049856,0x0004980A
PON_FUNC(0x00049BDA) void Projectile_Register(WeaponActor* projectile, s32 type) {
    if (projectile->m_46C != 0 || type == 0x3C)
        return;
    if (Weapon_IsGrenade(type)) {
        if (type == 0xB1)
            return;
        s32 own = projectile->m_class->m_type;
        GrenadeStatsRecord* grenade = &g_grenadeStats[Grenade_StatsIndex(own)];
        WeaponStatsRecord* stats = &g_weaponStats[Grenade_WeaponStatsIndex(own)];
        CollisionWorld_AddGrenade_001075F7(g_gamePointers->collisionWorld, projectile, stats, grenade);
        return;
    }
    if (Weapon_IsBullet(type, TRUE)) {
        WeaponActor* owner = projectile->m_owner;
        WeaponActor* weapon = Weapon_IsGun(owner->m_rightWeapon->m_class->m_type, TRUE) ? owner->m_rightWeapon
                                                                                       : owner->m_leftWeapon;
        CollisionWorld_AddBullet_00108143(g_gamePointers->collisionWorld, projectile,
                                          weapon->m_weaponFX->m_weaponStats, weapon->m_weaponFX->m_grenadeStats);
        return;
    }
    if (g_gamePointers->m_004 > 1 && (type == 0x4A || (Weapon_IsGun(type, TRUE) && type != 0xD8)))
        CollisionWorld_AddProjectile_00106A5B(g_gamePointers->collisionWorld, projectile);
}

// Takes a weapon from the inventory when a hand is free: the first of the
// first three items (not the right-hand weapon) of `type` (0 = any), else the
// last such item. True when both hands are busy or a weapon was taken.
// PON_TEST: args=ptr,{0|0|0x7E|0xD5} ret=bool seeds=512 poke=0x40000540:0x40100000 poke=0x40100028:{0|0|1|3}
// PON_TEST: poke=0x40000520:{0|0|0x40200100} poke=0x4000051C:{0|0x40300100}
// PON_TEST: stub=0x0003B089:{0|0x40200100|0x40400100|0x40500100|0x40400100} stub=0x00049AD3:{0|1|1}
// PON_TEST: poke=0x40400244:0x40410000 poke=0x40410028:{0x7E|0xD5|6} poke=0x40500244:0x40510000 poke=0x40510028:{0x7E|0xD5}
PON_FUNC(0x00049CFC) bool Actor_EquipFromInventory(WeaponActor* actor, s32 type) {
    if (actor->m_inventory->m_count == 0)
        return false;
    WeaponActor* right = actor->m_rightWeapon;
    if (right != NULL && actor->m_leftWeapon != NULL)
        return true;
    bool rightHand = right == NULL;
    WeaponActor* found = NULL;
    for (s32 i = 0; i < 3; i++) {
        WeaponActor* item = actor->m_inventory->GetItem_0003B089(actor, i, 1);
        if (item != NULL && item != actor->m_rightWeapon) {
            found = item;
            if (type == 0 || item->m_class->m_type == type)
                break;
        }
    }
    if (found == NULL || !Actor_CanEquip(actor, found, true))
        return false;
    Actor_QueueWeapon_000B4F02(actor, found, rightHand);
    Actor_TakeWeapon_000B59FB(actor, found, rightHand, 1, -1);
    return true;
}

// PON_TEST: args=ptr ret=bool seeds=256 use=held use=brain
// PON_TEST: poke=0x40A10028:{0|0x13|0|0} poke=0x40A1002C:{0|0xB7|0x29|0xD5|0x80|0x7E|0xD5|0xF0}
// PON_TEST: execute=0x00049901,0x0004980A
PON_FUNC(0x00049DAC) bool Actor_WeaponCheck_00049DAC(WeaponActor* actor) {
    WeaponActor* weapon = actor->m_rightWeapon;
    if (weapon == NULL)
        return false;
    WeaponActorClass* cls = weapon->m_class;
    if (cls->m_category == 0x13)
        return true;
    s32 type = cls->m_type;
    if (type == 0xB7 || Weapon_IsMelee(type))
        return true;
    if (actor->m_type == 0x60 || !Weapon_IsPistol(type))
        return false;
    return (actor->m_brain->m_faction->m_330 >> 26) & 1;
}

// PON_TEST: args=ptr ret=bool use=held poke=0x40A10028:{0|0x12|0x13|0x14}
PON_FUNC(0x00049E0D) bool Actor_HasCategory13Weapon(WeaponActor* actor) {
    if (actor->m_rightWeapon == NULL)
        return false;
    return actor->m_rightWeapon->m_class->m_category == 0x13;
}

// PON_TEST: args=ptr ret=bool seeds=256 use=held use=brain
// PON_TEST: poke=0x40A10028:{0|0x13|0|0} poke=0x40A1002C:{0|0xB7|0x29|0xD5|0x80|0x7E|0xD5|0xF0}
// PON_TEST: execute=0x00049DAC,0x00049901,0x0004980A,0x00049856
PON_FUNC(0x00049E2C) bool Actor_WeaponCheck_00049E2C(WeaponActor* actor) {
    WeaponActor* weapon = actor->m_rightWeapon;
    if (weapon == NULL)
        return false;
    bool check = Actor_WeaponCheck_00049DAC(actor);
    if (actor->m_type == 0x60)
        return false;
    if (((actor->m_brain->m_faction->m_330 >> 26) & 1) && Weapon_IsPistol(weapon->m_class->m_type))
        return true;
    // Both operands are evaluated (the original calls Weapon_IsGun either way).
    return !Weapon_IsGun(weapon->m_class->m_type, TRUE) & check;
}

// ---- stats lookup --------------------------------------------------------------------------
// Per weapon type: its class (hypothesis: animation set; 4 = pistol, 0x25 for
// no weapon), the type of the projectile it fires (-1: none), and its records
// in the two stats tables. With outClass the class is returned, else with
// outProjectile the projectile type, else the weapon's weaponFX gets the
// records. Unknown types report "WEAPON NOT FOUND" and use the pistol's.
#define WEAPON_GUN(cls, projectile, stats, grenade)                 \
    if (outClass != NULL) {                                         \
        *outClass = cls;                                            \
        return;                                                     \
    }                                                               \
    if (outProjectile != NULL) {                                    \
        *outProjectile = projectile;                                \
        return;                                                     \
    }                                                               \
    weapon->m_weaponFX->m_weaponStats = &g_weaponStats[stats];      \
    weapon->m_weaponFX->m_grenadeStats = &g_grenadeStats[grenade];  \
    return
#define WEAPON_PLAIN(cls, stats)                                    \
    if (outClass != NULL) {                                         \
        *outClass = cls;                                            \
        return;                                                     \
    }                                                               \
    if (outProjectile != NULL) {                                    \
        *outProjectile = -1;                                        \
        return;                                                     \
    }                                                               \
    weapon->m_weaponFX->m_weaponStats = &g_weaponStats[stats];      \
    return

// "setup": the weapon argument 0x40000100 (class 0x40100000, weaponFX 0x40200000) and the tables.
// PON_FIXTURE setup: poke=0x40000244:0x40100000 poke=0x4000053C:0x40200000
// PON_FIXTURE setup: poke=0x002EB710:0x40E00000 poke=0x002EB714:0x40F00000
// PON_TEST: args={0|0x40000100|0x40000100|0x40000100|0x40000100|0x40000100|0x40000100|0x40000100},{0|0|0x40300100},{0|0|0x40400100}
// PON_TEST: ret=void seeds=3072 use=setup
// PON_TEST: poke=0x4010002C:{0|5|6|9|0xA|0xB|0x21|0x22|0x29|0x2A|0x2B|0x2D|0x2E|0x4A|0x7E|0x7F|0x80|0x81|0xA4|0xB0|0xB2|0xB7|0xBB|0xBC|0xC4|0xC5|0xC6|0xC7|0xC8|0xC9|0xCA|0xCB|0xD5|0xD6|0xD7|0xD8|0xD9|0xDA|0xDF|0xE2|0xE4|0xE6|0xE8|0xEB|0xEC|0xEE|0xF0|0xF2|0xF4|0xF6|0xF8|0xFB|0xFD|0x104|0x10A|0x121|0x123|0x170|0x171|0x1AC|0x1AD|0x1AE|0x1B0|0x1B1|-1}
PON_FUNC(0x00049EA1) void Weapon_SetupStats(WeaponActor* weapon, s32* outProjectile, s32* outClass) {
    if (weapon == NULL) {
        if (outClass != NULL)
            *outClass = 0x25;
        else if (outProjectile != NULL)
            *outProjectile = -1;
        return;
    }
    switch (weapon->m_class->m_type) {
    case 0x6:
    case 0x171:
    case 0x1AE:
        WEAPON_PLAIN(0x20, 4);
    case 0x9:
    case 0x1AC:
        WEAPON_PLAIN(0x5, 1);
    case 0xB:
        WEAPON_GUN(0x2A, 0x8, 10, 0);
    case 0x21:
        WEAPON_GUN(0x2A, 0x10, 11, 1);
    case 0x22:
        WEAPON_GUN(0x2A, 0xF, 12, 2);
    case 0x29:
        WEAPON_PLAIN(0x1B, 0);
    case 0x2A:
    case 0x170:
    case 0x1AD:
        WEAPON_PLAIN(0x6, 5);
    case 0x2B:
        WEAPON_PLAIN(0x1D, 2);
    case 0x2D:
        WEAPON_PLAIN(0x24, 3);
    case 0x2E:
        WEAPON_PLAIN(0x10, 6);
    case 0x4A:
        WEAPON_PLAIN(0x25, 47);
    case 0x7E:
    case 0x1B0:
        WEAPON_GUN(0x14, 0xBE, 14, 4);
    case 0x7F:
        WEAPON_GUN(0x7, 0xC0, 15, 5);
    case 0x80:
        WEAPON_GUN(0x11, 0xC1, 16, 6);
    case 0x81:
        WEAPON_GUN(0x22, 0xC2, 17, 7);
    case 0xA4:
        WEAPON_GUN(0x14, 0xBF, 43, 33);
    case 0xB0:
        WEAPON_GUN(0x25, 0xB1, 13, 3);
    case 0xB2:
        WEAPON_PLAIN(0x20, 7);
    case 0xB7:
        WEAPON_PLAIN(0x20, 50);
    case 0xBB:
        WEAPON_PLAIN(0x10, 9);
    case 0xBC:
        WEAPON_PLAIN(0x10, 8);
    case 0xC4:
        WEAPON_GUN(0xC, 0xCC, 18, 8);
    case 0xC5:
        WEAPON_GUN(0xF, 0xCD, 19, 9);
    case 0xC6:
        WEAPON_GUN(0x15, 0xCE, 20, 10);
    case 0xC7:
        WEAPON_GUN(0x16, 0xCF, 21, 11);
    case 0xC8:
        WEAPON_GUN(0x12, 0xC9, 23, 13);
    case 0xCA:
        WEAPON_GUN(0x18, 0xD0, 29, 19);
    case 0xCB:
        WEAPON_GUN(0x1F, 0xD1, 22, 12);
    case 0xD5:
        WEAPON_GUN(0x4, 0xDA, 24, 14);
    case 0xD6:
        WEAPON_GUN(0x4, 0xDB, 25, 15);
    case 0xD7:
        WEAPON_GUN(0x4, 0xDC, 26, 16);
    case 0xD8:
        WEAPON_GUN(0x18, 0xDD, 27, 17);
    case 0xD9:
        WEAPON_GUN(0x4, 0xDE, 28, 18);
    case 0xDF:
        WEAPON_GUN(0x4, -1, 44, 34);
    case 0xE2:
        WEAPON_GUN(0x9, 0xE3, 29, 19);
    case 0xE4:
        WEAPON_GUN(0xD, 0xE5, 30, 20);
    case 0xE6:
        WEAPON_GUN(0x21, 0xE7, 31, 21);
    case 0xE8:
        WEAPON_GUN(0x1E, 0xE9, 32, 22);
    case 0xEB:
        WEAPON_GUN(0xB, 0xEA, 37, 27);
    case 0xEC:
        WEAPON_GUN(0x8, 0xED, 42, 32);
    case 0xEE:
        WEAPON_GUN(0x19, 0xEF, 41, 31);
    case 0xF0:
        WEAPON_GUN(0x1A, 0xF1, 40, 30);
    case 0xF2:
        WEAPON_GUN(0x17, 0xF3, 39, 29);
    case 0xF4:
        WEAPON_GUN(0xE, 0xF5, 38, 28);
    case 0xF6:
        WEAPON_GUN(0x4, 0xF7, 36, 26);
    case 0xF8:
        WEAPON_GUN(0x4, 0xF9, 33, 23);
    case 0xFB:
        WEAPON_GUN(0x4, 0xFA, 35, 25);
    case 0xFD:
        WEAPON_GUN(0x4, 0xFC, 34, 24);
    case 0x104:
        WEAPON_GUN(0x4, 0x105, 45, 35);
    case 0x10A:
        WEAPON_GUN(0x13, 0x10B, 14, 4);
    case 0x121:
        WEAPON_GUN(0x9, 0x122, 48, 36);
    case 0x123:
        WEAPON_GUN(0x9, 0x124, 49, 37);
    }
    RimTrace("WEAPON NOT FOUND! STATS DEFAULT TO PISTOL!!\n");
    WEAPON_PLAIN(0x4, 0);
}
#undef WEAPON_GUN
#undef WEAPON_PLAIN

// The CRT's asin of x clamped to [-1, 1] (its ST0 result), despite the name: the
// CRT function it calls, 0x001FA764, is asin (fpatan of x over sqrt(1 - x^2), error
// name "asin"); it was taken for acos until the port's differential replay showed
// asin results (docs/findings/port_replay.md). Its twin 0x00023F1D calls the acos (0x001F9E64).
// PON_TEST: args={0x3F800000|0x3F800001|0xBF800000|0xBF800001|0x3F000000|0x00000000|0x7FC00000|0xFF800000|0x7F800000} ret=double
PON_FUNC(0x0004AE43) x87 Acos_0004AE43(f32 x) {
    if (-1.0f > x)
        x = -1.0f;
    else if (x > 1.0f)
        x = 1.0f;
    return asin(x);
}

// ---- firing ----------------------------------------------------------------------------
// Spawns the projectile of `weapon` (or, without one, a grenade the shooter's
// brain may throw) at `pos`, gives it the weapon's stats and ribbon, and uses
// up one round. An emptied weapon (except the player's type 0xB0) is dropped.
// The player uses no ammo while debugsettings+0xB0 or bit 0 of
// gamepointers+0x1D0 is set; other shooters use up throwables and type 0xE8
// only while their brain's +0x188 is set.
// "fire": shooter 0x40000100 (brain 0x40B00000, team 0x40C00000, AI 0x40C80000),
// weapon 0x40200100 (class 0x40210000, weaponFX 0x40220000), projectile 0x40500100.
// PON_FIXTURE fire: poke=0x4000026C:{0|0x40B00000|0x40B00000|0x40B00000} poke=0x40B0005C:0x40B10000
// PON_FIXTURE fire: poke=0x40B10324:{0|0x2000} poke=0x40B00328:{0|1|2|3} poke=0x40B00188:{0|1}
// PON_FIXTURE fire: poke=0x400002A0:0x40C00000 poke=0x40C00004:int poke=0x40000278:0x40C80000 poke=0x40C805D8:int
// PON_FIXTURE fire: poke=0x40000540:0x40D00000 poke=0x40000528:{0|0x40200100} poke=0x4000052C:{0|0x40200100}
// PON_FIXTURE fire: poke=0x40200244:0x40210000 poke=0x4021002C:{0x7E|0x6|0xB|0xD5|0xDF|0xB0|0xE8|0x21}
// PON_FIXTURE fire: poke=0x4020053C:{0x40220000|0x40220000|0x40220000|0x40220000|0x40220000|0} poke=0x40220130:{0|0x40230000} poke=0x4022009C:{0x00050001|0x00050002|0x00000001|0}
// PON_FIXTURE fire: poke=0x40500538:{0|0x40510000} poke=0x40500244:0x40520000 poke=0x4052002C:{8|0xBE|0xDA|0xB1}
// PON_FIXTURE fire: poke=0x40510070:{0|0x40530000}
// PON_FIXTURE fire: poke=0x002EEC54:0x40900000 poke=0x40900144:{0|0x40000100} poke=0x409001D0:{0|1|2}
// PON_FIXTURE fire: poke=0x002EF594:0x40800000 poke=0x408000B0:{0|0|1} poke=0x002EB710:0x40E00000 poke=0x002EB714:0x40F00000
// PON_FIXTURE fire: poke=0x002EFB00:0x7C100000 stub=0x7C100000:ptr
// PON_TEST: args=ptr,ptr,{0|0x40200100|0x40200100|0x40200100} ret=void seeds=1024 use=fire
// PON_TEST: stub=0x00083AF4:{0|1|1} stub=0x00049A16:{-1|8|0xF|0x10|0xB1} stub=0x000B2155:{0|0x40500100|0x40500100|0x40500100}
// PON_TEST: execute=0x00049EA1,0x000499C4,0x000499EB,0x00049764,0x000496F5,0x000496D5,0x0004994A
PON_FUNC(0x0004AE80) void Weapon_Fire(WeaponActor* shooter, Vec3* pos, WeaponActor* weapon) {
    s32 type = -1;
    Weapon_SetupStats(weapon, &type, NULL);
    if (type == -1) {
        if (shooter->m_brain == NULL || !shooter->m_brain->CanThrow_00083AF4())
            return;
        WeaponActorBrain* brain = shooter->m_brain;
        if (!((brain->m_faction->m_324 >> 13) & 1))
            return;
        type = Grenade_TypeFromIndex(brain->m_grenadeIndex);
        if (type == -1)
            return;
    }
    WeaponActor* projectile = SpawnActor_000B2155(type, shooter->m_team->m_id, pos, 0, 0, 0, shooter, 0);
    if (projectile == NULL)
        return;
    if (projectile->m_bulletFX == NULL) {
        projectile->m_bulletFX = (BulletFX*)g_pfnAlloc(sizeof(BulletFX), "bulletFX");
        memset(projectile->m_bulletFX, 0, sizeof(BulletFX));
    }
    if (weapon != NULL && weapon->m_weaponFX != NULL) {
        projectile->m_bulletFX->m_weaponStats = weapon->m_weaponFX->m_weaponStats;
        projectile->m_bulletFX->m_grenadeStats = weapon->m_weaponFX->m_grenadeStats;
    } else {
        GrenadeStatsRecord* grenade = &g_grenadeStats[Grenade_StatsIndex(type)];
        projectile->m_bulletFX->m_weaponStats = &g_weaponStats[Grenade_WeaponStatsIndex(type)];
        projectile->m_bulletFX->m_grenadeStats = grenade;
    }
    if (weapon != NULL && weapon->m_weaponFX->m_ribbon != NULL) {
        if (projectile->m_bulletFX->m_ribbon == NULL) {
            projectile->m_bulletFX->m_ribbon = (RibbonFX*)g_pfnAlloc(sizeof(RibbonFX), "RibbonFX");
            memset(projectile->m_bulletFX->m_ribbon, 0, sizeof(RibbonFX));
        }
        projectile->m_bulletFX->m_ribbon->m_0C = weapon->m_weaponFX->m_ribbon->m_0C;
        projectile->m_bulletFX->m_ribbon->m_00 = weapon->m_weaponFX->m_ribbon->m_00;
        projectile->m_bulletFX->m_ribbon->m_04 = weapon->m_weaponFX->m_ribbon->m_04;
        projectile->m_bulletFX->m_ribbon->m_08 = weapon->m_weaponFX->m_ribbon->m_08;
    } else if (Weapon_IsBullet(type, TRUE)) {
        if (projectile->m_bulletFX->m_ribbon == NULL) {
            projectile->m_bulletFX->m_ribbon = (RibbonFX*)g_pfnAlloc(sizeof(RibbonFX), "RibbonFX");
            memset(projectile->m_bulletFX->m_ribbon, 0, sizeof(RibbonFX));
        }
        projectile->m_bulletFX->m_ribbon->m_0C = 0x17BC;
        projectile->m_bulletFX->m_ribbon->m_00 = 0x25;
        projectile->m_bulletFX->m_ribbon->m_04 = 0x24;
    }
    if (Weapon_IsGrenade(projectile->m_class->m_type))
        shooter->m_brain->OnGrenadeSpawned_0008368A(projectile);
    if (weapon != NULL) {
        if (shooter == PlayerActor()) {
            if (g_debugSettings->m_0B0 == 0 && !(g_gamePointers->m_1D0 & 1))
                weapon->m_weaponFX->m_ammo--;
        } else {
            s32 weaponType = weapon->m_class->m_type;
            if ((!Weapon_IsThrowable(weaponType) && weaponType != 0xE8) || shooter->m_brain->m_188)
                weapon->m_weaponFX->m_ammo--;
        }
        if (weapon->m_weaponFX->m_ammo == 0 && (shooter != PlayerActor() || weapon->m_class->m_type != 0xB0)) {
            weapon->m_094 = -1;
            weapon->m_098 = -1.0f;
            Weapon_OnEmpty_000BB200(projectile, weapon);
            shooter->m_inventory->Remove_0003B4D0(shooter, weapon, 1, 0, 0);
            if (shooter->m_pendingRight == weapon || shooter->m_pendingLeft == weapon) {
                shooter->m_pendingLeft = NULL;
                shooter->m_pendingRight = NULL;
            }
            shooter->m_ai->m_5D8 &= 0xFF01BFFF;
            shooter->m_flags88 &= ~0x800u;
            Weapon_Drop_000ABDDA(weapon, 0, 0);
        }
    }
    projectile->m_owner = shooter;
}
