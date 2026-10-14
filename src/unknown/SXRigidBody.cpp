// SXRigidBody.cpp - impact and break sounds of rigid bodies (0x0010D951-0x0010F0FA).
//
// The class name comes from the file's messages ("SXRigidBody::SoundPlayBreak():
// ...", 0x0029FC08-0x0029FDD8); there is no __FILE__ string. .rdata: Havok's
// constant triple 0x0029FBFC and the six messages; the next triple (0x0029FDDC)
// belongs to SX2SimpleSpaceWarp's file, whose code starts with the inline Vec4
// helpers at 0x0010F0FB. All functions are static (cdecl) except the sound-set
// fills (thiscall). Method names follow the messages where they name them,
// otherwise they are descriptive.
#include "Matrix/Shared/havok/SX2RigidBody.h"
#include "Matrix/Shared/havok/SX2CollisionMesh.h"
#include "unknown/RimTrace.h"
#include "unknown/GamePointers.h"

// ---- other files ---------------------------------------------------------------------------
// The NoisePilot3 sound engine (0x002EA6D8, created on demand by
// CSingleton<CNP3>::create 0x00022E10).
struct SXSoundEngine {
    s32 Play_000CB7B3(s32 id, s32 kind, void* callback, void* user, s32 a5, s32* handle);
    void SetPosition_000CAF7C(s32 handle, s32 kind, f32 x, f32 y, f32 z);
    void SetVolume_000CADE2(s32 handle, s32 kind, f32 volume);
};
PON_REF(0x000CB7B3, &SXSoundEngine::Play_000CB7B3);
PON_REF(0x000CAF7C, &SXSoundEngine::SetPosition_000CAF7C);
PON_REF(0x000CADE2, &SXSoundEngine::SetVolume_000CADE2);
extern SXSoundEngine* g_sxSound_002EA6D8;
PON_REF(0x002EA6D8, &g_sxSound_002EA6D8);
BOOL NP3Create_00022E10();
PON_REF(0x00022E10, &NP3Create_00022E10);
// The disk manager front end (NoisePilot3): no impact sounds while it throttles.
struct SXDiskManFront {
    u8 m_000[0x134];
    u32 m_throttled;    // 0x134
};
BOOL DiskManFrontCreate_0002CD82();
PON_REF(0x0002CD82, &DiskManFrontCreate_0002CD82);
extern SXDiskManFront* g_diskManFront_002EB708;
PON_REF(0x002EB708, &g_diskManFront_002EB708);
// The weapon stats records (WeaponStats.cpp; 0xF4 bytes each).
extern u8* g_sxWeaponStats_002EB714;
PON_REF(0x002EB714, &g_sxWeaponStats_002EB714);

// The sound tables (SX2Game.cpp loads them).
struct SXShellSound {       // 0x94 bytes, by gun
    s32 m_key;
    s32 m_set[36];          // 0x04
};
PON_SIZE(SXShellSound, 0x94);
struct SXObjectSound {      // 0x50 bytes, by object definition (+0x4C)
    s32 m_key;
    s16 m_break;            // 0x04: the break sound (-1 = none)
    s16 m_impact;           // 0x06: SX2ObjHeaderBody's impact sound
    s16 m_set[36];          // 0x08
};
PON_SIZE(SXObjectSound, 0x50);
struct SXBodySound {        // 0x28 bytes, by actor (body slot 19)
    s32 m_key;
    s16 m_set[18];          // 0x04: speeds and volumes, then sounds by limb / material kind
};
PON_SIZE(SXBodySound, 0x28);
struct SXWeaponSound {      // 0x7C bytes, by gun
    s16 m_key;
    s16 m_set[36];          // 0x02
    u8 m_4A[0x7C - 0x4A];
};
PON_SIZE(SXWeaponSound, 0x7C);
struct SXFootstepSound {    // 0x1C0 bytes
    u8 m_00[8];
    s16 m_08;               // 0x08: the knee sound
    u8 m_0A[4];
    s16 m_0E;               // 0x0E
    u8 m_10[4];
    s16 m_14;               // 0x14
    u8 m_16[4];
    s16 m_1A;               // 0x1A: the elbow sounds (reversed)
    u8 m_1C[0x1C0 - 0x1C];
};
PON_SIZE(SXFootstepSound, 0x1C0);
extern SXShellSound* g_sxShellSounds_0030BF70;
PON_REF(0x0030BF70, &g_sxShellSounds_0030BF70);
extern u32 g_sxShellSoundsCount_0030BF74;
PON_REF(0x0030BF74, &g_sxShellSoundsCount_0030BF74);
extern SXObjectSound* g_sxObjectSounds_0030BF68;
PON_REF(0x0030BF68, &g_sxObjectSounds_0030BF68);
extern u32 g_sxObjectSoundsCount_0030BF6C;
PON_REF(0x0030BF6C, &g_sxObjectSoundsCount_0030BF6C);
extern SXBodySound* g_sxBodySounds_0030BF78;
PON_REF(0x0030BF78, &g_sxBodySounds_0030BF78);
extern u32 g_sxBodySoundsCount_0030BF7C;
PON_REF(0x0030BF7C, &g_sxBodySoundsCount_0030BF7C);
extern SXWeaponSound* g_sxWeaponSounds_003069D0;
PON_REF(0x003069D0, &g_sxWeaponSounds_003069D0);
extern u32 g_sxWeaponSoundsCount_003069D4;
PON_REF(0x003069D4, &g_sxWeaponSoundsCount_003069D4);
extern SXFootstepSound* g_sxFootstepSounds_002EB6B4;
PON_REF(0x002EB6B4, &g_sxFootstepSounds_002EB6B4);

// The actor fields used (SX2Actor; hypotheses).
struct SXSoundGun {
    u8 m_000[0x128];
    u8* m_weaponStats;      // 0x128: the gun's weapon stats record
};
struct SXSoundHolder {
    u8 m_000[0x43C];
    SXSoundGun* m_gun;      // 0x43C
};
struct SXSoundWeapon {
    u8 m_00[0x2C];
    s32 m_id;               // 0x2C
};
struct SXSoundActor {
    u8 m_000[0x89];
    u8 m_flags89;           // 0x89: bit 1 set when a shell sound plays
    u8 m_08A[0x144 - 0x8A];
    SXSoundWeapon* m_weapon;    // 0x144
    u8 m_148[0x3FC - 0x148];
    SXSoundHolder* m_holder;    // 0x3FC: the actor holding this one (thrown weapons, shells)
    u8 m_400[0x43C - 0x400];
    SXSoundGun* m_gun;      // 0x43C
};
PON_OFFSET(SXSoundActor, m_weapon, 0x144);
PON_OFFSET(SXSoundActor, m_holder, 0x3FC);
PON_OFFSET(SXSoundActor, m_gun, 0x43C);
static inline SXSoundActor* ActorOf(SX2RigidBody* body) {
    return (SXSoundActor*)body->GetActor();
}
static inline s32 GunIndex(const u8* stats) {
    return (s32)(stats - g_sxWeaponStats_002EB714) / 0xF4;
}
// The material word of a level triangle (the level mesh's second word).
static inline u32 LevelMaterial(s32 triangle) {
    SX2Physics* physics = (SX2Physics*)g_gamePointers->collisionWorld;
    return (physics->m_levelMesh->m_materials2[triangle] >> 16) & 0x1FFF;
}

// ---- the sound set ---------------------------------------------------------------------------
// Three speeds, three volumes (percent), then three sounds (one per speed band)
// for each of ten kinds of material.
struct SXImpactSoundSet {
    s32 m[36];
    void SetFromShell(const SXShellSound* entry);                 // 0x0010D951
    void SetFromObject(const SXObjectSound* entry);               // 0x0010DA4A
    void SetFromBody(const SXBodySound* entry, s32 limb, s32 hard);   // 0x0010DB58
    void SetFromFootsteps(const SXBodySound* entry, s32 elbow);   // 0x0010DF1E
    void SetBodyDefaults(const SXBodySound* entry);               // 0x0010E2DD
    void SetFromWeapon(const SXWeaponSound* entry);               // 0x0010E384
};

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0010D951) void SXImpactSoundSet::SetFromShell(const SXShellSound* entry) {
    for (s32 i = 0; i < 36; i++)
        m[i] = entry->m_set[i];
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0010DA4A) void SXImpactSoundSet::SetFromObject(const SXObjectSound* entry) {
    for (s32 i = 0; i < 36; i++)
        m[i] = entry->m_set[i];
}

// The six speeds / volumes, then one of four triples for every material kind:
// legs (limb 1) or not, hard surfaces (1) or soft ones.
// PON_TEST: conv=thiscall args=ptr,{1|0|2},{1|0|5} ret=void
PON_FUNC(0x0010DB58) void SXImpactSoundSet::SetFromBody(const SXBodySound* entry, s32 limb, s32 hard) {
    for (s32 i = 0; i < 6; i++)
        m[i] = entry->m_set[i];
    s32 first;
    if (limb == 1)
        first = hard == 1 ? 6 : 7;
    else
        first = hard == 1 ? 12 : 13;
    for (s32 k = 0; k < 10; k++) {
        m[6 + 3 * k] = entry->m_set[first];
        m[7 + 3 * k] = entry->m_set[first + 2];
        m[8 + 3 * k] = entry->m_set[first + 4];
    }
}

// The speeds / volumes of the body entry, then the footstep sounds (the first
// ten footstep sets): the knee sound, or the three elbow sounds reversed.
// PON_TEST: conv=thiscall args=ptr,{1|0|3} ret=void poke=0x002EB6B4:0x40100100
PON_FUNC(0x0010DF1E) void SXImpactSoundSet::SetFromFootsteps(const SXBodySound* entry, s32 elbow) {
    for (s32 i = 0; i < 6; i++)
        m[i] = entry->m_set[i];
    if (elbow == 1) {
        for (s32 k = 0; k < 10; k++) {
            m[6 + 3 * k] = g_sxFootstepSounds_002EB6B4[k].m_08;
            m[7 + 3 * k] = g_sxFootstepSounds_002EB6B4[k].m_08;
            m[8 + 3 * k] = g_sxFootstepSounds_002EB6B4[k].m_08;
        }
    } else {
        for (s32 k = 0; k < 10; k++) {
            m[6 + 3 * k] = g_sxFootstepSounds_002EB6B4[k].m_1A;
            m[7 + 3 * k] = g_sxFootstepSounds_002EB6B4[k].m_14;
            m[8 + 3 * k] = g_sxFootstepSounds_002EB6B4[k].m_0E;
        }
    }
}

// The speeds / volumes of the body entry and the same three sounds for every
// material (0x477, 0x2C5, 0x2AA).
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0010E2DD) void SXImpactSoundSet::SetBodyDefaults(const SXBodySound* entry) {
    for (s32 i = 0; i < 6; i++)
        m[i] = entry->m_set[i];
    for (s32 k = 0; k < 10; k++) {
        m[6 + 3 * k] = 0x477;
        m[7 + 3 * k] = 0x2C5;
        m[8 + 3 * k] = 0x2AA;
    }
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0010E384) void SXImpactSoundSet::SetFromWeapon(const SXWeaponSound* entry) {
    for (s32 i = 0; i < 36; i++)
        m[i] = entry->m_set[i];
}

// ---- playing ---------------------------------------------------------------------------------
class SXRigidBody {
public:
    static void SoundPlayOnMaterial(SX2RigidBody* body, u32 material, f32 speed, const SXImpactSoundSet* set,
                                    f32 x, f32 y, f32 z);                                    // 0x0010E596
    static void SoundPlayBreak(SX2RigidBody* body);                                         // 0x0010E492
    static void SoundPlayImpactShellOnMaterial(SX2RigidBody* body, u32 material, f32 speed);    // 0x0010E80B
    static void SoundPlayImpactShellOnLevel(SX2RigidBody* body, SX2RigidBody* level, s32 triangle,
                                            f32 speed);                                     // 0x0010E952
    static void SoundPlayImpactShellOnObject(SX2RigidBody* body, SX2RigidBody* other, f32 speed);   // 0x0010E987
    static void SoundPlayImpactObjectOnMaterial(SX2RigidBody* body, u32 material, f32 speed);   // 0x0010E9AE
    static void SoundPlayImpactObjectOnLevel(SX2RigidBody* body, SX2RigidBody* level, s32 triangle,
                                             f32 speed);                                    // 0x0010EA3B
    static void SoundPlayImpactObjectOnObject(SX2RigidBody* a, SX2RigidBody* b, f32 speed);    // 0x0010EA70
    static void SoundPlayImpactBodyOnMaterial(SX2RigidBody* body, u32 material, f32 speed);     // 0x0010EAC0
    static void SoundPlayImpactBodyOnLevel(SX2RigidBody* body, SX2RigidBody* level, s32 triangle,
                                           f32 speed);                                      // 0x0010EC49
    static void SoundPlayImpactBodyOnObject(SX2RigidBody* body, SX2RigidBody* object, f32 speed);   // 0x0010EC7E
    static void SoundPlayImpactBodyOnBody(SX2RigidBody* a, SX2RigidBody* b, f32 speed);        // 0x0010ECBE
    static void SoundPlayImpactGunOnMaterial(SX2RigidBody* body, u32 material, f32 speed);      // 0x0010ECEF
    static void SoundPlayImpactGunOnLevel(SX2RigidBody* body, SX2RigidBody* level, s32 triangle,
                                          f32 speed);                                       // 0x0010EDD6
    static void SoundPlayImpactGunOnObject(SX2RigidBody* body, SX2RigidBody* other, f32 speed);     // 0x0010EE0B
    static void SoundPlayImpact(SX2RigidBody* a, s32 keyA, SX2RigidBody* b, s32 keyB, f32 speed);  // 0x0010EE32
    static void SoundPlayImpactShellParticle(f32 x, f32 y, f32 z, const u8* weaponStats, f32 speed);  // 0x0010F070
};

// Clamps a volume to [0.0001, 1] (NaN stays).
static inline f32 ClampVolume(f32 v) {
    if (0.0001f > v)
        return 0.0001f;
    if (v > 1.0f)
        return 1.0f;
    return v;
}

// Plays the sound of the material's kind for the speed band the impact speed
// falls into (above speed 0, 1 or 2), at a volume ramped between the bands'
// volumes (above the top speed: (speed - top) / top over the top volume),
// at the body (or the given position). The body's sound delay restarts.
// PON_FIXTURE mat: poke=0x40300100:{10|0|5} poke=0x40300104:{40|10|40} poke=0x40300108:{100|40|100|0}
// PON_FIXTURE mat: poke=0x4030010C:{20|5} poke=0x40300110:{60|30|150} poke=0x40300114:{90|100|250}
// PON_FIXTURE mat: poke=0x002EA6D8:0x40400100 stub=0x000CB7B3:{1|0|1} out=0x000CB7B3:5:{7|9}
// PON_TEST: args={0|0x40000100},{1|2|4|8|0x10|0x20|0x40|0x80|0x100|0x200|0},{0x40A00000|0x42200000|0x42C80000|0x43480000|0x41700000|0x7FC00000},0x40300100,float,float,float
// PON_TEST: ret=void use=mat seeds=192 poke=0x4000013C:0x40100100 execute=0x0010CFE7 execute=0x000FCA6A
PON_FUNC(0x0010E596) void SXRigidBody::SoundPlayOnMaterial(SX2RigidBody* body, u32 material, f32 speed,
                                                            const SXImpactSoundSet* set, f32 x, f32 y, f32 z) {
    s32 handle = -1;
    const s32* ids;
    if (material & 2)
        ids = &set->m[9];
    else if (material & 0x10)
        ids = &set->m[18];
    else if (material & 8)
        ids = &set->m[15];
    else if (material & 4)
        ids = &set->m[12];
    else if (material & 1)
        ids = &set->m[6];
    else if (material & 0x80)
        ids = &set->m[27];
    else if (material & 0x20)
        ids = &set->m[21];
    else if (material & 0x40)
        ids = &set->m[24];
    else if (material & 0x100)
        ids = &set->m[30];
    else if (material & 0x200)
        ids = &set->m[33];
    else
        ids = &set->m[15];
    s32 top = set->m[2];
    s32 id;
    f32 volume;
    if (speed > (f32)top) {
        f32 v2 = (f32)set->m[5] * 0.01f;
        id = ids[2];
        if (top == 0) {
            volume = v2;
        } else {
            f32 t = (f32)top;
            volume = ClampVolume((speed - t) / t + v2);
        }
    } else {
        s32 mid = set->m[1];
        if (speed > (f32)mid) {
            f32 v1 = (f32)set->m[4] * 0.01f;
            id = ids[1];
            if (top == mid) {
                volume = v1;
            } else {
                f32 slope = ((f32)set->m[5] * 0.01f - v1) / (f32)(top - mid);
                volume = ClampVolume(slope * (speed - (f32)mid) + v1);
            }
        } else {
            s32 low = set->m[0];
            if (!(speed > (f32)low))
                return;
            f32 v0 = (f32)set->m[3] * 0.01f;
            id = ids[0];
            if (mid == low) {
                volume = v0;
            } else {
                f32 slope = ((f32)set->m[4] * 0.01f - v0) / (f32)(mid - low);
                volume = ClampVolume(slope * (speed - (f32)low) + v0);
            }
        }
    }
    if (id == -1)
        return;
    Vec3 p;
    if (body == NULL) {
        p.x = x;
        p.y = y;
        p.z = z;
    } else {
        p = body->GetPosition();
    }
    NP3Create_00022E10();
    if (g_sxSound_002EA6D8->Play_000CB7B3(id, 2, NULL, NULL, 0, &handle) == 1) {
        NP3Create_00022E10();
        g_sxSound_002EA6D8->SetPosition_000CAF7C(handle, 2, p.x, p.y, p.z);
        NP3Create_00022E10();
        g_sxSound_002EA6D8->SetVolume_000CADE2(handle, 2, volume);
        if (body != NULL)
            body->m_A4 = 0;
    }
}

// The break sound of an object's body (definition key, slot 18) once its break
// delay (+0xA8) is over 30; the delay restarts.
// PON_FIXTURE tbl: poke=0x0030BF68:0x40500100 poke=0x0030BF6C:{3|3|1|0} poke=0x40500100:7 poke=0x40500150:9
// PON_FIXTURE tbl: poke=0x405001A0:0x55 poke=0x40500104:{0x00000012|0x0000FFFF} poke=0x40500154:{0x00000034|0x0000FFFF}
// PON_FIXTURE tbl: poke=0x405001A4:0x00000056 poke=0x002EA6D8:0x40400100 stub=0x000CB7B3:{1|1|0} out=0x000CB7B3:5:{7|9}
// PON_FIXTURE tbl: poke=0x4000013C:0x40100100 execute=0x0010CFE7 execute=0x000FCA6A
// PON_FIXTURE vt: poke=0x40000100:0x4E100000 poke=0x4E10002C:0x000187A3 poke=0x4E100044:0x000187A3
// PON_FIXTURE vt: poke=0x4E100048:0x000187A3 poke=0x4E10004C:0x000187A3 poke=0x4E100050:0x000187A3
// PON_TEST: args=0x40000100 ret=void use=tbl,vt poke=0x400001A8:{0xFFFFFFFF|30|31|0} seeds=128
// PON_TEST: stub=0x000187A3:{7|9|0x55|0|3}
PON_FUNC(0x0010E492) void SXRigidBody::SoundPlayBreak(SX2RigidBody* body) {
    s32 handle = -1;
    if ((u32)body->m_A8 <= 30)
        return;
    s32 key = body->vf12();
    if (key == 0)
        return;
    u32 count = g_sxObjectSoundsCount_0030BF6C;
    SXObjectSound* entry = g_sxObjectSounds_0030BF68;
    for (u32 i = 0; i < count; i++, entry++) {
        if (entry->m_key == key) {
            s32 id = entry->m_break;
            if (id == -1)
                return;
            Vec3 p = body->GetPosition();
            NP3Create_00022E10();
            if (g_sxSound_002EA6D8->Play_000CB7B3(id, 2, NULL, NULL, 0, &handle) == 1) {
                NP3Create_00022E10();
                g_sxSound_002EA6D8->SetPosition_000CAF7C(handle, 2, p.x, p.y, p.z);
                NP3Create_00022E10();
                g_sxSound_002EA6D8->SetVolume_000CADE2(handle, 2, 1.0f);
                body->m_A8 = 0;
            }
            return;
        }
    }
    RimTrace("SXRigidBody::SoundPlayBreak():  Unidentified category ID:  %i!\n", key);
}

// A shell (or thrown gun) hitting a material: the gun of the holder, else of
// the weapon itself (ids 8, 15, 16 -> 10, 12, 11). Not while the disk manager
// throttles; at most every 6 frames.
// PON_FIXTURE shell: poke=0x002EB708:0x40600100 poke=0x40600234:{0|1|0} poke=0x0030BF70:0x40700100
// PON_FIXTURE shell: poke=0x0030BF74:{0|2} poke=0x40700100:{10|3} poke=0x40700194:{12|11}
// PON_FIXTURE shell: poke=0x002EB714:0x40800100 stub=0x0010E596:0
// PON_TEST: args=0x40000100,int,float ret=void use=vt poke=0x400001A4:{0xFFFFFFFF|5|6} use=shell seeds=128
// PON_TEST: poke=0x4E10002C:{0x000187A3|0x000187A3|0x00018760} stub=0x00018760:0 stub=0x000187A3:0x40900100
// PON_TEST: poke=0x40900244:0x40A00100 poke=0x40A0012C:{8|15|16|3}
// PON_TEST: poke=0x409004FC:{0|0x40B00100} poke=0x40B0053C:{0|0x40C00100} poke=0x40C00228:{0|0x408002E8|0x408003DC}
// PON_TEST: deref=0x0010E596:3:0x90 execute=0x0010D951
PON_FUNC(0x0010E80B) void SXRigidBody::SoundPlayImpactShellOnMaterial(SX2RigidBody* body, u32 material, f32 speed) {
    DiskManFrontCreate_0002CD82();
    if (g_diskManFront_002EB708->m_throttled == 1)
        return;
    if ((u32)body->m_A4 <= 5)
        return;
    if (ActorOf(body) == NULL)
        return;
    s32 gun;
    if (ActorOf(body)->m_holder == NULL) {
        switch (ActorOf(body)->m_weapon->m_id) {
        case 8:
            gun = 10;
            break;
        case 15:
            gun = 12;
            break;
        case 16:
            gun = 11;
            break;
        default:
            return;
        }
    } else {
        if (ActorOf(body)->m_holder->m_gun == NULL)
            return;
        if (ActorOf(body)->m_holder->m_gun->m_weaponStats == NULL)
            return;
        gun = GunIndex(ActorOf(body)->m_holder->m_gun->m_weaponStats);
    }
    u32 count = g_sxShellSoundsCount_0030BF74;
    SXShellSound* entry = g_sxShellSounds_0030BF70;
    for (u32 i = 0; i < count; i++, entry++) {
        if (entry->m_key == gun) {
            SXImpactSoundSet set;
            set.SetFromShell(entry);
            SoundPlayOnMaterial(body, material, speed, &set, 0.0f, 0.0f, 0.0f);
            return;
        }
    }
    RimTrace("SXRigidBody::SoundPlayImpactShellOnMaterial():  Unidentified gun ID:  %i!\n", gun);
}

// PON_TEST: args=ptr,ptr,{0|3|10},float ret=void poke=0x002EEC54:0x40600100 poke=0x406002BC:0x40700100
// PON_TEST: poke=0x40700104:0x40800100 poke=0x40800130:0x40900100 poke=0x4090010C:0x12345678
// PON_TEST: poke=0x40900128:0xFFFFFFFF
PON_FUNC(0x0010E952) void SXRigidBody::SoundPlayImpactShellOnLevel(SX2RigidBody* body, SX2RigidBody* level,
                                                                    s32 triangle, f32 speed) {
    SoundPlayImpactShellOnMaterial(body, LevelMaterial(triangle), speed);
}

// The other body's material word is the high half of its slot 17.
// PON_TEST: args=ptr,0x40100100,float ret=void poke=0x40100100:0x4E100000 poke=0x4E100044:0x000187A3
// PON_TEST: stub=0x000187A3:{0x12345678|0xFFFFFFFF|0}
PON_FUNC(0x0010E987) void SXRigidBody::SoundPlayImpactShellOnObject(SX2RigidBody* body, SX2RigidBody* other,
                                                                     f32 speed) {
    SoundPlayImpactShellOnMaterial(body, ((u32)other->vf11() >> 16) & 0x1FFF, speed);
}

// An object's body hitting a material: its definition's set, at most every 11 frames.
// PON_TEST: args=0x40000100,int,float ret=void use=tbl,vt poke=0x400001A4:{0xFFFFFFFF|10|11}
// PON_TEST: stub=0x000187A3:{7|9|0x55|0} stub=0x0010E596:0 deref=0x0010E596:3:0x90 execute=0x0010DA4A
PON_FUNC(0x0010E9AE) void SXRigidBody::SoundPlayImpactObjectOnMaterial(SX2RigidBody* body, u32 material, f32 speed) {
    if ((u32)body->m_A4 <= 10)
        return;
    s32 key = body->vf12();
    if (key == 0)
        return;
    u32 count = g_sxObjectSoundsCount_0030BF6C;
    SXObjectSound* entry = g_sxObjectSounds_0030BF68;
    for (u32 i = 0; i < count; i++, entry++) {
        if (entry->m_key == key) {
            SXImpactSoundSet set;
            set.SetFromObject(entry);
            SoundPlayOnMaterial(body, material, speed, &set, 0.0f, 0.0f, 0.0f);
            return;
        }
    }
    RimTrace("SXRigidBody::SoundPlayImpactObjectOnMaterial():  Unidentified category ID:  %i!\n", key);
}

// PON_TEST: args=ptr,ptr,{0|3|10},float ret=void poke=0x002EEC54:0x40600100 poke=0x406002BC:0x40700100
// PON_TEST: poke=0x40700104:0x40800100 poke=0x40800130:0x40900100 poke=0x4090010C:0x12345678
// PON_TEST: poke=0x40900128:0xFFFFFFFF
PON_FUNC(0x0010EA3B) void SXRigidBody::SoundPlayImpactObjectOnLevel(SX2RigidBody* body, SX2RigidBody* level,
                                                                     s32 triangle, f32 speed) {
    SoundPlayImpactObjectOnMaterial(body, LevelMaterial(triangle), speed);
}

// Two objects: each sounds on the other's material.
// PON_TEST: args=0x40000100,0x40100100,float ret=void poke=0x40000100:0x4E100000 poke=0x40100100:0x4E100000
// PON_TEST: poke=0x4E100044:0x000187A3 stub=0x000187A3:{0x12345678|0xFFFFFFFF|0}
PON_FUNC(0x0010EA70) void SXRigidBody::SoundPlayImpactObjectOnObject(SX2RigidBody* a, SX2RigidBody* b, f32 speed) {
    SoundPlayImpactObjectOnMaterial(a, ((u32)b->vf11() >> 16) & 0x1FFF, speed);
    SoundPlayImpactObjectOnMaterial(b, ((u32)a->vf11() >> 16) & 0x1FFF, speed);
}

// A ragdoll bone's body hitting a material (actor key slot 19, part slot 20):
// the body defaults, then the hard and the soft limb set; legs and arms
// (parts 2 / 14, 8 / 11) also get their footstep set, the chest (5) neither.
// PON_FIXTURE body: poke=0x0030BF78:0x40500100 poke=0x0030BF7C:{2|2|0} poke=0x40500100:0x77 poke=0x40500128:0x88
// PON_FIXTURE body: stub=0x0010E596:0 poke=0x4E10004C:0x00018760 poke=0x4E100050:0x000187A3
// PON_TEST: args=0x40000100,int,float ret=void use=vt,body poke=0x400001A4:{0xFFFFFFFF|10|11} seeds=128
// PON_TEST: stub=0x00018760:{0x77|0x88|0x99} stub=0x000187A3:{2|5|8|11|14|0|3}
// PON_TEST: deref=0x0010E596:3:0x90 poke=0x002EB6B4:0x40600100 execute=0x0010E2DD execute=0x0010DB58
// PON_TEST: execute=0x0010DF1E
PON_FUNC(0x0010EAC0) void SXRigidBody::SoundPlayImpactBodyOnMaterial(SX2RigidBody* body, u32 material, f32 speed) {
    if ((u32)body->m_A4 <= 10)
        return;
    s32 key = body->vf13();
    u32 count = g_sxBodySoundsCount_0030BF7C;
    SXBodySound* entry = g_sxBodySounds_0030BF78;
    u32 i;
    for (i = 0; i < count; i++, entry++) {
        if (entry->m_key == key)
            break;
    }
    if (i >= count) {
        RimTrace("SXRigidBody::SoundPlayImpactBodyOnMaterial():  Unidentified actor ID:  %i!\n", key);
        return;
    }
    s32 limb;
    s32 elbow;
    switch (body->vf14()) {
    case 2:
    case 14:
        limb = 1;
        elbow = 0;
        break;
    case 5:
        limb = 0;
        elbow = 0;
        break;
    case 8:
    case 11:
        limb = 1;
        elbow = 1;
        break;
    default:
        return;
    }
    SXImpactSoundSet set;
    set.SetBodyDefaults(entry);
    SoundPlayOnMaterial(body, material, speed, &set, 0.0f, 0.0f, 0.0f);
    set.SetFromBody(entry, limb, 1);
    SoundPlayOnMaterial(body, material, speed, &set, 0.0f, 0.0f, 0.0f);
    set.SetFromBody(entry, limb, 0);
    SoundPlayOnMaterial(body, material, speed, &set, 0.0f, 0.0f, 0.0f);
    if (limb == 1) {
        set.SetFromFootsteps(entry, elbow);
        SoundPlayOnMaterial(body, material, speed, &set, 0.0f, 0.0f, 0.0f);
    }
}

// PON_TEST: args=ptr,ptr,{0|3|10},float ret=void poke=0x002EEC54:0x40600100 poke=0x406002BC:0x40700100
// PON_TEST: poke=0x40700104:0x40800100 poke=0x40800130:0x40900100 poke=0x4090010C:0x12345678
// PON_TEST: poke=0x40900128:0xFFFFFFFF
PON_FUNC(0x0010EC49) void SXRigidBody::SoundPlayImpactBodyOnLevel(SX2RigidBody* body, SX2RigidBody* level,
                                                                   s32 triangle, f32 speed) {
    SoundPlayImpactBodyOnMaterial(body, LevelMaterial(triangle), speed);
}

// A bone's body and an object: the body on the object's material, the object
// on flesh (0x80).
// PON_TEST: args=ptr,0x40100100,float ret=void poke=0x40100100:0x4E100000 poke=0x4E100044:0x000187A3
// PON_TEST: stub=0x000187A3:{0x12345678|0xFFFFFFFF|0}
PON_FUNC(0x0010EC7E) void SXRigidBody::SoundPlayImpactBodyOnObject(SX2RigidBody* body, SX2RigidBody* object,
                                                                    f32 speed) {
    SoundPlayImpactBodyOnMaterial(body, ((u32)object->vf11() >> 16) & 0x1FFF, speed);
    SoundPlayImpactObjectOnMaterial(object, 0x80, speed);
}

// Two bone bodies: both on flesh.
// PON_TEST: args=ptr,ptr,float ret=void
PON_FUNC(0x0010ECBE) void SXRigidBody::SoundPlayImpactBodyOnBody(SX2RigidBody* a, SX2RigidBody* b, f32 speed) {
    SoundPlayImpactBodyOnMaterial(a, 0x80, speed);
    SoundPlayImpactBodyOnMaterial(b, 0x80, speed);
}

// A dropped gun hitting a material: the weapon sounds of its stats record.
// PON_TEST: args=0x40000100,int,float ret=void use=vt poke=0x400001A4:{0xFFFFFFFF|10|11} seeds=128
// PON_TEST: poke=0x4E10002C:{0x000187A3|0x000187A3|0x00018760} stub=0x00018760:0 stub=0x000187A3:0x40900100
// PON_TEST: poke=0x4090053C:{0|0x40C00100|0x40C00100} poke=0x40C00228:{0|0x408002E8|0x408003DC}
// PON_TEST: poke=0x002EB714:0x40800100 poke=0x003069D0:0x40700100 poke=0x003069D4:{0|2|2}
// PON_TEST: poke=0x40700100:{3|7} poke=0x4070017C:{2|9} stub=0x0010E596:0 deref=0x0010E596:3:0x90
// PON_TEST: execute=0x0010E384
PON_FUNC(0x0010ECEF) void SXRigidBody::SoundPlayImpactGunOnMaterial(SX2RigidBody* body, u32 material, f32 speed) {
    if ((u32)body->m_A4 <= 10)
        return;
    if (ActorOf(body) == NULL)
        return;
    if (ActorOf(body)->m_gun == NULL)
        return;
    if (ActorOf(body)->m_gun->m_weaponStats == NULL)
        return;
    s32 gun = GunIndex(ActorOf(body)->m_gun->m_weaponStats);
    u32 count = g_sxWeaponSoundsCount_003069D4;
    SXWeaponSound* entry = g_sxWeaponSounds_003069D0;
    for (u32 i = 0; i < count; i++, entry++) {
        if (entry->m_key == gun) {
            SXImpactSoundSet set;
            set.SetFromWeapon(entry);
            SoundPlayOnMaterial(body, material, speed, &set, 0.0f, 0.0f, 0.0f);
            return;
        }
    }
    RimTrace("SXRigidBody::SoundPlayImpactGunOnMaterial():  Unidentified gun ID:  %i!\n", gun);
}

// PON_TEST: args=ptr,ptr,{0|3|10},float ret=void poke=0x002EEC54:0x40600100 poke=0x406002BC:0x40700100
// PON_TEST: poke=0x40700104:0x40800100 poke=0x40800130:0x40900100 poke=0x4090010C:0x12345678
// PON_TEST: poke=0x40900128:0xFFFFFFFF
PON_FUNC(0x0010EDD6) void SXRigidBody::SoundPlayImpactGunOnLevel(SX2RigidBody* body, SX2RigidBody* level,
                                                                  s32 triangle, f32 speed) {
    SoundPlayImpactGunOnMaterial(body, LevelMaterial(triangle), speed);
}

// PON_TEST: args=ptr,0x40100100,float ret=void poke=0x40100100:0x4E100000 poke=0x4E100044:0x000187A3
// PON_TEST: stub=0x000187A3:{0x12345678|0xFFFFFFFF|0}
PON_FUNC(0x0010EE0B) void SXRigidBody::SoundPlayImpactGunOnObject(SX2RigidBody* body, SX2RigidBody* other,
                                                                   f32 speed) {
    SoundPlayImpactGunOnMaterial(body, ((u32)other->vf11() >> 16) & 0x1FFF, speed);
}

// The impact sounds of a contact (SX2ContactEventHandler): by the two bodies'
// types (1 level, 3 / 4 ragdoll bones, 7 actor bodies, 8 objects; the keys are
// the level triangles). An actor body flagged as a projectile (+0xAC) is a
// shell: its actor is marked (+0x89 bit 1) and the shell sound plays.
// PON_FIXTURE disp: poke=0x40000100:0x4E100000 poke=0x40200100:0x4E100000 poke=0x4E10002C:0x000187A3
// PON_FIXTURE disp: stub=0x000187A3:{0x40500100|0} poke=0x400001AC:{1|0} poke=0x402001AC:{0|1}
// PON_TEST: args=0x40000100,int,0x40200100,int,float ret=void use=disp seeds=256
// PON_TEST: poke=0x400001A0:{0|1|2|3|4|7|8|9} poke=0x402001A0:{0|1|2|3|4|7|8|9}
PON_FUNC(0x0010EE32) void SXRigidBody::SoundPlayImpact(SX2RigidBody* a, s32 keyA, SX2RigidBody* b, s32 keyB,
                                                        f32 speed) {
    u32 typeB = b->m_type;
    u32 typeA = a->m_type;
    if (typeA == 1) {
        if (typeB < 3)
            return;
        if (typeB <= 4) {
            SoundPlayImpactBodyOnLevel(b, a, keyA, speed);
        } else if (typeB == 7) {
            if (b->m_AC == 1) {
                if (b->GetActor() == NULL)
                    return;
                ((SXSoundActor*)b->GetActor())->m_flags89 |= 2;
                SoundPlayImpactShellOnLevel(b, a, keyA, speed);
            } else {
                SoundPlayImpactGunOnLevel(b, a, keyA, speed);
            }
        } else if (typeB == 8) {
            SoundPlayImpactObjectOnLevel(b, a, keyA, speed);
        }
    } else if (typeA <= 2) {
        return;
    } else if (typeA <= 4) {
        if (typeB == 1)
            SoundPlayImpactBodyOnLevel(a, b, keyB, speed);
        else if (typeB <= 2)
            return;
        else if (typeB <= 4)
            SoundPlayImpactBodyOnBody(a, b, speed);
        else if (typeB == 8)
            SoundPlayImpactBodyOnObject(a, b, speed);
    } else if (typeA == 7) {
        if (a->m_AC == 1) {
            if (a->GetActor() == NULL)
                return;
            ((SXSoundActor*)a->GetActor())->m_flags89 |= 2;
            if (typeB == 1)
                SoundPlayImpactShellOnLevel(a, b, keyB, speed);
            else if (typeB == 8)
                SoundPlayImpactShellOnObject(a, b, speed);
        } else {
            if (typeB == 1)
                SoundPlayImpactGunOnLevel(a, b, keyB, speed);
            else if (typeB == 8)
                SoundPlayImpactGunOnObject(a, b, speed);
        }
    } else if (typeA == 8) {
        if (typeB == 1) {
            SoundPlayImpactObjectOnLevel(a, b, keyB, speed);
        } else if (typeB <= 2) {
            return;
        } else if (typeB <= 4) {
            SoundPlayImpactBodyOnObject(b, a, speed);
        } else if (typeB == 7) {
            if (b->m_AC == 1) {
                if (b->GetActor() == NULL)
                    return;
                ((SXSoundActor*)b->GetActor())->m_flags89 |= 2;
                SoundPlayImpactShellOnObject(b, a, speed);
            } else {
                SoundPlayImpactGunOnObject(b, a, speed);
            }
        } else if (typeB == 8) {
            SoundPlayImpactObjectOnObject(a, b, speed);
        }
    }
}

// A shell's particle hitting the ground (the particle engine): the shell set
// of the gun at the given position, on material kind 8.
// PON_TEST: args=float,float,float,{0x40800100|0x408002E8|0x408003DC|0x40800000},float ret=void
// PON_TEST: poke=0x002EB714:0x40800100 poke=0x0030BF70:0x40700100 poke=0x0030BF74:{0|2|2}
// PON_TEST: poke=0x40700100:{3|0} poke=0x40700194:{2|9} stub=0x0010E596:0 deref=0x0010E596:3:0x90
// PON_TEST: execute=0x0010D951
PON_FUNC(0x0010F070) void SXRigidBody::SoundPlayImpactShellParticle(f32 x, f32 y, f32 z, const u8* weaponStats,
                                                                     f32 speed) {
    s32 gun = GunIndex(weaponStats);
    u32 count = g_sxShellSoundsCount_0030BF74;
    SXShellSound* entry = g_sxShellSounds_0030BF70;
    for (u32 i = 0; i < count; i++, entry++) {
        if (entry->m_key == gun) {
            SXImpactSoundSet set;
            set.SetFromShell(entry);
            SoundPlayOnMaterial(NULL, 8, speed, &set, x, y, z);
            return;
        }
    }
    RimTrace("SXRigidBody::SoundPlayImpactShellParticle():  Unidentified gun ID:  %i!\n", gun);
}
