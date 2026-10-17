// SX2AnimPlayerCallback.cpp - Z:\M3\Code\Matrix\Shared\ActorSystem\SX2AnimPlayerCallback.cpp
// (__FILE__ of the two `new SX2LevitateLaunchController` in 0x000B65AB), functions
// 0x000B65AB-0x000BB49F. See SX2AnimPlayerCallback.h and
// docs/findings/SX2AnimPlayerCallback.md.
//
// Bounds: SX2Actor.cpp ends with 0x000B64FA (Actor_GiveItem); this file's
// .rdata (FLT_EPSILON / FLT_MAX / pi triple 0x002893F0, the path, "weaponinterpolation
// went slightly wrong") is used by 0x000B65AB only; SX3Critters.cpp starts at
// 0x000BB4A0 ("Levels\%s%s" follows this file's strings). The attachment code
// (0x000BAF00-0x000BB380, .bss 0x00307130) and the hardpoint group tables
// (.data 0x002D4B40, right after SX2Actor.cpp's .data) carry no file name; they are
// kept here (inferred from link order: no other file's data lies between).
#include "Matrix/Shared/ActorSystem/SX2AnimPlayerCallback.h"

#include "Matrix/Shared/havok/SX2LevitateSystemController.h"
#include "NoisePilot3/unknown/NP3.h"
#include "unknown/RimTrace.h"

extern "C" void* memset(void* dst, int value, unsigned int size);

// The game's tracked operator new (SXAlloc.cpp, 0x00046D5B). Declared
// non-throwing: MSVC tests its result before running the constructor.
void* operator new(unsigned int size, const char* file, int line) throw();

// ---- externals -------------------------------------------------------------------------------
// The game pointers (unknown/GamePointers.h) as far as used here.
struct SX2APCGamePointers {
    u8 m_flags;                // 0x000: 0x10 factions ignored (commands 0xF, 0x1E)
    u8 m_001[3];
    s32 m_frame;               // 0x004: frames played
    f32 m_time;                // 0x008: time played
    u8 m_00C[0x144 - 0xC];
    SX2APCActor* m_player;     // 0x144
    u8 m_148[0x14C - 0x148];
    SX2APCActor* m_actors;     // 0x14C: actor list (linked through +0x80)
    u8 m_150[0x1BC - 0x150];
    void* m_collisionWorld;    // 0x1BC: SX2Physics
    u8 m_1C0[0x44D - 0x1C0];
    u8 m_44D;                  // 0x44D: debug flight: 8 started, 0x10 by the player, 0x20 by an AI
    u8 m_44E;                  // 0x44E: 1 flying
    u8 m_44F[0x6AC - 0x44F];
    s32 m_6AC;                 // 0x6AC
};
PON_OFFSET(SX2APCGamePointers, m_collisionWorld, 0x1BC);
PON_OFFSET(SX2APCGamePointers, m_6AC, 0x6AC);
extern SX2APCGamePointers* g_apcGamePointers_002EEC54;
PON_REF(0x002EEC54, &g_apcGamePointers_002EEC54);

// The debug settings ("debugsettings", 0x424 bytes; 0x002EF594).
struct SX2APCDebugSettings {
    u8 m_000[0xB0];
    s32 m_B0;                  // 0x0B0: the player is not hurt by damage
    u8 m_0B4[0xD4 - 0xB4];
    s32 m_D4;                  // 0x0D4: nobody is hurt (and only the player dies)
    u8 m_0D8[0x2C8 - 0xD8];
    s32 m_2C8;                 // 0x2C8: close allies of the player are not hurt
    u8 m_2CC[0x2DC - 0x2CC];
    s32 m_2DC;                 // 0x2DC: particle effects on (commands 0x4E, 0xE9, 0xFD)
    u8 m_2E0[0x314 - 0x2E0];
    s32 m_314;                 // 0x314: 3 rumble, 4 debug flight (SX2Actor.md)
};
PON_OFFSET(SX2APCDebugSettings, m_314, 0x314);
extern SX2APCDebugSettings* g_apcDebugSettings_002EF594;
PON_REF(0x002EF594, &g_apcDebugSettings_002EF594);

// The camera blender (AnimEd\Camera.cpp) and a camera.
struct SX2APCCamera {
    u8 m_00[0xC0];
    u8 m_C0;                   // 0xC0
};
class SX2APCCamBlender {
public:
    SX2APCCamera* FindCamera(s32 id, bool create, f32 blend);  // 0x00054C97
};
PON_REF(0x00054C97, &SX2APCCamBlender::FindCamera);
// The ripple post effect slot of the post effects (SX3PostFX.cpp).
class SX2APCRippleSlot {
public:
    void StartWorld(const Vec3* pos, const Mat4* matrix, f32 sizeX, f32 sizeZ, f32 seconds, f32 height,
                    f32 heightEnd, f32 width);     // 0x000AAF4E
};
PON_REF(0x000AAF4E, &SX2APCRippleSlot::StartWorld);
struct SX2APCPostFX {
    u8 m_00[0xBC];
    SX2APCRippleSlot m_ripple; // 0xBC
};
// The game viewport (0x002EEC5C).
struct SX2APCViewport {
    u8 m_000[0x278];
    SX2APCActor* m_viewActor;  // 0x278: the actor the view fades follow
    u8 m_27C[0x2AC - 0x27C];
    SX2APCCamBlender* m_cameras;   // 0x2AC
    u8 m_2B0[0x4BC - 0x2B0];
    SX2APCPostFX* m_postFX;    // 0x4BC
};
PON_OFFSET(SX2APCViewport, m_postFX, 0x4BC);
extern SX2APCViewport* g_apcViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_apcViewport_002EEC5C);

// The player state (SX3Player.cpp CSX3Player, 0x002CF220).
struct SX2APCPlayerTarget {
    u8 m_00[0xC];
    Vec3 m_0C;                 // 0x0C
};
struct SX2APCPlayerD8 {
    u8 m_00[0x28];
    s32 m_28;                  // 0x28
};
class SX2APCPlayer {
public:
    u8 m_00[8];
    s32 m_08;                  // 0x08: 3 levitating (command 0xF1); command 0xCD sets it
    u8 m_0C[0x78 - 0xC];
    u8 m_78;                   // 0x78: command 0x57
    u8 m_79;
    u8 m_7A;                   // 0x7A: the player's death starts a RIM
    u8 m_7B[0xD4 - 0x7B];
    SX2APCPlayerTarget* m_D4;  // 0xD4: aim target (command 0xF3)
    SX2APCPlayerD8* m_D8;      // 0xD8

    void ClearFlag98(s32 bit);                     // 0x00047D6D
    u8 IsFlag98Set(s32 bit);                       // 0x00047D78
    u8 IsFlag94Set(s32 bit);                       // 0x00047DAB
    void SetPoint7C(const Vec3* point);            // 0x00047E2A
    void HandleCharacterDeath(SX2APCActor* killed, SX2APCActor* killedBy, s32 unused);   // 0x00048804
};
PON_OFFSET(SX2APCPlayer, m_D8, 0xD8);
PON_REF(0x00047D6D, &SX2APCPlayer::ClearFlag98);
PON_REF(0x00047D78, &SX2APCPlayer::IsFlag98Set);
PON_REF(0x00047DAB, &SX2APCPlayer::IsFlag94Set);
PON_REF(0x00047E2A, &SX2APCPlayer::SetPoint7C);
PON_REF(0x00048804, &SX2APCPlayer::HandleCharacterDeath);
extern SX2APCPlayer* g_apcPlayer_002CF220;
PON_REF(0x002CF220, &g_apcPlayer_002CF220);

// The RIM run-time manager (rimRunTime.cpp, 0x0030F7B4).
class SX2APCRimRunTime {
public:
    void AddActorRim(s32 id, SX2APCActor* actor, s32 param);   // 0x0012CC6A
};
PON_REF(0x0012CC6A, &SX2APCRimRunTime::AddActorRim);
extern SX2APCRimRunTime g_apcRimRunTime_0030F7B4;
PON_REF(0x0030F7B4, &g_apcRimRunTime_0030F7B4);

// The inventory (Inventory.cpp).
class SX2APCInventory {
public:
    bool RemoveItem(SX2APCActor* owner, SX2APCActor* item, u8 reselect, u8 drop, u8 keepPair);  // 0x0003B4D0
};
PON_REF(0x0003B4D0, &SX2APCInventory::RemoveItem);

// The physics (SX2CharacterController.cpp).
class SX2APCPhysics {
public:
    void CreateRagdoll(SX2APCActor* actor);        // 0x000FC8A2
};
PON_REF(0x000FC8A2, &SX2APCPhysics::CreateRagdoll);

// Weapon sounds ("WeaponSoundsV7.bin", 0x7C-byte records; SX2Game.cpp loads them)
// and body impact sounds ("BodyImpactSounds2.bin", 0x28-byte records).
struct SX2APCWeaponSounds {
    u8 m_00[0x4A];
    s16 m_sounds[14];          // 0x4A: 0x4A-0x54 by sub-command, 0x56-0x60 player / AI, 0x62, 0x64
    u8 m_66[0x7C - 0x66];
};
PON_SIZE(SX2APCWeaponSounds, 0x7C);
struct SX2APCBodySounds {
    s32 m_key;                 // 0x00: the actor header's +0x44
    u8 m_04[0x10 - 0x04];
    s16 m_sounds[12];          // 0x10: two per sub-command 0-5
};
PON_SIZE(SX2APCBodySounds, 0x28);
extern SX2APCWeaponSounds* g_weaponSounds_003069D0;
PON_REF(0x003069D0, &g_weaponSounds_003069D0);
extern SX2APCBodySounds* g_bodyImpactSounds_0030BF78;
PON_REF(0x0030BF78, &g_bodyImpactSounds_0030BF78);
extern u32 g_bodyImpactSoundsCount_0030BF7C;
PON_REF(0x0030BF7C, &g_bodyImpactSoundsCount_0030BF7C);
extern SX2APCWeaponStats* g_apcWeaponStats_002EB714;   // WeaponStats.cpp g_weaponStats
PON_REF(0x002EB714, &g_apcWeaponStats_002EB714);
extern f32 g_apcFrameRate_002EECB4;    // hypothesis: frames per second
PON_REF(0x002EECB4, &g_apcFrameRate_002EECB4);
extern const Vec3 g_vec3Zero_0030BFC0;
PON_REF(0x0030BFC0, &g_vec3Zero_0030BFC0);

// The platform interface's callbacks: allocate (SXAlloc) and create a particle
// emitter (Level3D2.cpp Level_EmitterCreateFn).
extern void* (*g_apcAlloc_002EFB00)(u32 size, const char* name);
PON_REF(0x002EFB00, &g_apcAlloc_002EFB00);
struct SX2APCEmitter {
    u8 m_000[0x180];
    SX2APCActor* m_owner;      // 0x180
    u8 m_184[0x1A8 - 0x184];
    s16 m_1A8;                 // 0x1A8: the command's flags
    s16 m_hardpoint;           // 0x1AA
};
extern SX2APCEmitter* (*g_apcEmitterCreate_002EF3E0)(s32 type, const Vec3* pos, s32 a3, s32 a4, const Mat4* m,
                                                     u32 flags, SX2APCZone* owner, void** handle);
PON_REF(0x002EF3E0, &g_apcEmitterCreate_002EF3E0);

// AnimEd\Skeleton.cpp: the animation scripts' AI commands (the default of the
// handler), the sound event callback and the math helpers (thiscall).
x87 SkAI_ScriptCommand_00077B79(u32 cmd, SX2APCAI* ai, f32* params);
PON_REF(0x00077B79, &SkAI_ScriptCommand_00077B79);
void Sk_SoundEvent_0007AEF6(s32 event, s32 sub, s32 id, SX2APCAI* ai);
PON_REF(0x0007AEF6, &Sk_SoundEvent_0007AEF6);
PON_REF(0x0007AE65, &SX2APCAI::AddSound);
PON_REF(0x0006C038, &SX2APCAI::ActiveAnimFlags);
PON_REF(0x0006D51F, &SX2APCAI::Unchain);
PON_REF(0x0006ACDD, &SX2APCAI::TurnDegrees);
PON_REF(0x000696CB, &SX2APCAI::MoveDamage);
PON_REF(0x000697FE, &SX2APCAI::TakeHit);
PON_REF(0x0006FBDE, &SX2APCAI::GetHardpointMatrix);
PON_REF(0x0006FD17, &SX2APCAI::GetHardpointPos);
PON_REF(0x00070144, &SX2APCAI::FindTarget);
PON_REF(0x0006DC04, &SX2APCAI::FindKeyedRecord);
PON_REF(0x0008016C, &SX2APCAI::StartAction);
// A 4x4 matrix copied member by member (the original's copies of Mat4 are
// inline 16-dword moves; Mat4 itself has an out-of-line copy constructor).
struct SX2APCMat4 {
    f32 m[16];
};
x87 __thiscall Vec3_AngleXZDegrees_00068D46(const Vec3* self, const Vec3* b);   // float result in ST0
PON_REF(0x00068D46, &Vec3_AngleXZDegrees_00068D46);
x87 __thiscall Mat4_HeadingXDegrees_000680A4(const f32* matrix);
PON_REF(0x000680A4, &Mat4_HeadingXDegrees_000680A4);
void __thiscall Quat_FromMat4_00067D16(Quat* self, const SX2APCMat4* m);
PON_REF(0x00067D16, &Quat_FromMat4_00067D16);
SX2APCMat4* __thiscall Mat4_MulRigidInverse_000684EB(const SX2APCMat4* self, SX2APCMat4* result, const SX2APCMat4* b);
PON_REF(0x000684EB, &Mat4_MulRigidInverse_000684EB);
SX2APCMat4* __thiscall Mat4_MulAffine_00068757(const SX2APCMat4* self, SX2APCMat4* result, const SX2APCMat4* b);
PON_REF(0x00068757, &Mat4_MulAffine_00068757);
SX2APCMat4* __thiscall Mat4_MulAffineAssign_0006899E(SX2APCMat4* self, const SX2APCMat4* b);
PON_REF(0x0006899E, &Mat4_MulAffineAssign_0006899E);
void __thiscall Mat4_FromQuatTrans_000690D0(SX2APCMat4* self, const Quat* q, const Vec3* t);
PON_REF(0x000690D0, &Mat4_FromQuatTrans_000690D0);
// AnimEd\FightAI.cpp (thiscall).
SX2APCMat4* __thiscall Mat4_Assign_00056CDB(SX2APCMat4* self, const SX2APCMat4* src);
PON_REF(0x00056CDB, &Mat4_Assign_00056CDB);
void __thiscall Vec3_Normalize_00056D17(Vec3* v);
PON_REF(0x00056D17, &Vec3_Normalize_00056D17);
void __thiscall Quat_Slerp_00057DBB(Quat* self, const Quat* a, const Quat* b, f32 t);
PON_REF(0x00057DBB, &Quat_Slerp_00057DBB);
PON_REF(0x0005D31A, &SX2APCFightAI::GetMoveParams);
PON_REF(0x0005A6BD, &SX2APCFightAI::AdaptToDamage);
// Other math (CharacterScripts.cpp, MainScript.cpp, ...).
x87 __thiscall Vec3_Length_00019E36(const Vec3* v);
PON_REF(0x00019E36, &Vec3_Length_00019E36);
x87 AngleWrap180_00017DEF(f32 degrees);
PON_REF(0x00017DEF, &AngleWrap180_00017DEF);
x87 Atan2_00027528(f32 y, f32 x);
PON_REF(0x00027528, &Atan2_00027528);
Vec2* Actor_FlatFacing_00022DA9(Vec2* out, const SX2APCActor* actor);
PON_REF(0x00022DA9, &Actor_FlatFacing_00022DA9);
x87 Cs_Stat_00021E6B(SX2APCAIHeader* header, s32 index);
PON_REF(0x00021E6B, &Cs_Stat_00021E6B);
bool Ms_TestBit_00023ECE(const SX2APCZone* obj, s32 bit);
PON_REF(0x00023ECE, &Ms_TestBit_00023ECE);
// ScriptSetup.cpp.
void Ss_Rumble2_0002BC76(s32 motor, f32 strength, s32 frames, s32 fade, s32 slot);
PON_REF(0x0002BC76, &Ss_Rumble2_0002BC76);
void Ss_PlayHitEffects_0002CD9D(s32 type, f32 x, f32 y, f32 z, SX2APCAI* ai, SX2APCActor* actor, void* anim);
PON_REF(0x0002CD9D, &Ss_PlayHitEffects_0002CD9D);
s16* __thiscall Ss_Weapon_Reserve_0002B7FC(SX2APCActor* weapon);
PON_REF(0x0002B7FC, &Ss_Weapon_Reserve_0002B7FC);
// AIHeader.cpp / SX2AI.cpp.
bool AI_Bark_0008309E(SX2APCActor* actor, s32 event, SX2APCActor* target, s32 a4, BOOL noWait);
PON_REF(0x0008309E, &AI_Bark_0008309E);
s32 AI_CorridorSlot_00085205(SX2APCActor* actor);
PON_REF(0x00085205, &AI_CorridorSlot_00085205);
void AI_SetCorridorSlot_0008574C(SX2APCAIHeader* header, s32 slot);
PON_REF(0x0008574C, &AI_SetCorridorSlot_0008574C);
void AI_ClearPlayerMark_00086B0C(SX2APCActor* actor);
PON_REF(0x00086B0C, &AI_ClearPlayerMark_00086B0C);
PON_REF(0x0008458A, &SX2APCAIHeader::PathNodeId);
PON_REF(0x0008459A, &SX2APCAIHeader::NextPathNode);
PON_REF(0x0008D271, &SX2APCAIHeader::EnterMelee);
PON_REF(0x0008D319, &SX2APCAIHeader::TryMelee);
PON_REF(0x00091BCD, &SX2APCAIHeader::OnHurt);
// RenderPlatform.cpp.
void Render_ClearViewFade_000A71CD(f32 a, f32 b, s32 frames);
PON_REF(0x000A71CD, &Render_ClearViewFade_000A71CD);
void Render_ResetViewFade_000A7220(u8 now);
PON_REF(0x000A7220, &Render_ResetViewFade_000A7220);
// WeaponStats.cpp.
bool Actor_CanEquip_00049AD3(SX2APCActor* actor, SX2APCActor* item, bool strict);
PON_REF(0x00049AD3, &Actor_CanEquip_00049AD3);
// A background object pushed by an impulse (gameRimExeAI.cpp Physics_BGImpulse).
void Physics_BGImpulse_000C3740(SX2APCGamePointers* gp, SX2APCActor* actor, f32 a, f32 b, const Vec3* pos, f32 c,
                                const Vec3* dir, s32 a8, s32 a9);
PON_REF(0x000C3740, &Physics_BGImpulse_000C3740);
// The level's sectors (another file).
SX2APCLevelSector* Level_FindObjectSector_000C089E(SX2APCBgObject* obj);
PON_REF(0x000C089E, &Level_FindObjectSector_000C089E);
// SX2Actor.cpp.
PON_REF(0x000AF083, &SX2APCActor::IsPlayer);
PON_REF(0x000AF515, &SX2APCActor::IsCloseAlly);
PON_REF(0x000AF0E5, &SX2APCActor::RefillFocus);
PON_REF(0x000B0F00, &SX2APCActor::ResetHealth);
PON_REF(0x000B0F7D, &SX2APCActor::UseFocus);
PON_REF(0x000B2046, &SX2APCActor::AddFocus);
PON_REF(0x000B3F36, &SX2APCActor::Hurt);
PON_REF(0x000AF14C, &SX2APCActor::GetHardpointMatrix);
u8 Actor_PlayAction_000AC5A0(SX2APCActor* actor, s32 action, s32 a3);
PON_REF(0x000AC5A0, &Actor_PlayAction_000AC5A0);
SX2APCActor* Actor_GetHeldLeft_000B4CF3(SX2APCActor* actor);
PON_REF(0x000B4CF3, &Actor_GetHeldLeft_000B4CF3);
SX2APCActor* Actor_Get424_000B4D03(SX2APCActor* actor);
PON_REF(0x000B4D03, &Actor_Get424_000B4D03);
SX2APCActor* Actor_GetHeldRight_000B4D13(SX2APCActor* actor);
PON_REF(0x000B4D13, &Actor_GetHeldRight_000B4D13);
void Actor_SetHoldRecord_000B4D33(SX2APCActor* owner, SX2APCActor* item, s32 kind);
PON_REF(0x000B4D33, &Actor_SetHoldRecord_000B4D33);
void Actor_ResetHoldPose_000B4F79(SX2APCActor* item);
PON_REF(0x000B4F79, &Actor_ResetHoldPose_000B4F79);
void Actor_DropLock_000B500B(SX2APCActor* actor);
PON_REF(0x000B500B, &Actor_DropLock_000B500B);
SX2APCActor* Actor_HeldLeft_000B5059(SX2APCActor* actor);
PON_REF(0x000B5059, &Actor_HeldLeft_000B5059);
SX2APCActor* Actor_HeldRight_000B5077(SX2APCActor* actor);
PON_REF(0x000B5077, &Actor_HeldRight_000B5077);
SX2APCActor* Actor_HeldLeftGone_000B5095(SX2APCActor* actor);
PON_REF(0x000B5095, &Actor_HeldLeftGone_000B5095);
SX2APCActor* Actor_HeldRightGone_000B50AF(SX2APCActor* actor);
PON_REF(0x000B50AF, &Actor_HeldRightGone_000B50AF);
SX2APCActor* Actor_FindPickup_000B526E(SX2APCActor* a, u8 anyWeapon, const Vec3* offset, f32 range, f32* outDist,
                                      u8 any, s32 a7);
PON_REF(0x000B526E, &Actor_FindPickup_000B526E);
void Actor_UpdateWeaponFlags_000B5780(SX2APCActor* actor);
PON_REF(0x000B5780, &Actor_UpdateWeaponFlags_000B5780);
void Actor_Holster_000B58D2(SX2APCActor* actor, u8 leftOnly);
PON_REF(0x000B58D2, &Actor_Holster_000B58D2);
SX2APCActor* Actor_PickUp_000B5B63(SX2APCActor* owner, SX2APCActor* item, u8 equip, u8 useSpare, s32 kind);
PON_REF(0x000B5B63, &Actor_PickUp_000B5B63);

// The levitation launch controller of an actor (havok\SX2LevitateSystemController.cpp).
struct SX2APCLevitateObject {
    u8 m_00[0x14];
    s32 m_bodyCount;           // 0x14: bodies gathered (the actions array's size)
    u8 m_18[0x88 - 0x18];
    s32 m_steps;               // 0x88
};

// ---- the handler -----------------------------------------------------------------------------

static const char s_file[] = "Z:\\M3\\Code\\Matrix\\Shared\\ActorSystem\\SX2AnimPlayerCallback.cpp";

// A pointer returned through the float result (the bits loaded with fld).
static inline x87 SX2APC_PointerResult(const void* p) {
    union {
        const void* p;
        f32 f;
    } u;
    u.p = p;
    return u.f;
}

// The bone a bone index stands for: indices at or above the AI's bone count
// are mapped to their parents (+0x88 of the 0x7C-byte records).
static inline s32 SX2APC_Bone(SX2APCAI* ai, s32 bone) {
    while (ai->m_boneCount <= bone)
        bone = *(s16*)((u8*)ai->m_bones + bone * 0x7C + 0x88);
    return bone;
}

// Plays sound `id` (sequence) at the actor; the AI keeps the handle.
static inline void SX2APC_PlaySound(SX2APCAI* ai, CNP3* np3, CNP3* player, s32 id, s32* handle) {
    if (player->play((u16)id, NP3_TYPE_SEQUENCE, (NP3InstanceCallback)&Sk_SoundEvent_0007AEF6, (u32)ai,
                     (u32)ai->m_6E8, handle) == 1) {
        SX2APCActor* a = ai->m_actor;
        np3->setPosition(*handle, NP3_TYPE_SEQUENCE, a->m_pos.x, a->m_pos.y, a->m_pos.z);
        np3->setMinMaxDistanceMultiplier(*handle, NP3_TYPE_SEQUENCE, ai->m_actor->m_soundDistance);
        ai->AddSound(*handle, NP3_TYPE_SEQUENCE);
    }
}

// Command 0x28: whether the AI is inside trigger `t` by test `type`. Tests
// measure the trigger's centre against the AI's position (types 1-6) or its
// actor's trace point (8 and up) along one of the trigger's planes, the
// centre moved onto a plane between two of them. Unknown types count as inside.
static inline bool SX2APC_TriggerTest(SX2APCAI* ai, const SX2APCTrigger* t, s32 type) {
    Vec3 c = t->m_centre;
    const Plane* p = t->m_planes;
    f32 dx, dy, dz, k, r;
    switch (type) {
    case 1:
        dz = c.z - ai->m_pos.z;
        dx = c.x - ai->m_pos.x;
        dy = c.y - ai->m_pos.y;
        k = 0.0f - (p[1].d + p[0].d);
        dx = p[1].n.x * k + dx;
        dy = p[1].n.y * k + dy;
        dz = p[1].n.z * k + dz;
        r = (p[1].n.z * dz + p[1].n.y * dy) + p[1].n.x * dx;
        if (-15.0f > r)
            return false;
        return !(r > 15.0f);
    case 3:
        dx = c.x - ai->m_pos.x;
        dy = c.y - ai->m_pos.y;
        dz = c.z - ai->m_pos.z;
        r = (p[1].n.z * dz + p[1].n.y * dy) + dx * p[1].n.x;
        if (-15.0f > r)
            return false;
        return !(r > 15.0f);
    case 5:
        dx = c.x - ai->m_pos.x;
        dy = c.y - ai->m_pos.y;
        dz = c.z - ai->m_pos.z;
        r = (p[1].n.z * dz + p[1].n.y * dy) + p[1].n.x * dx;
        return !(0.0f - r > 25.0f);
    case 6:
        dy = c.y - ai->m_pos.y;
        dx = c.x - ai->m_pos.x;
        dz = c.z - ai->m_pos.z;
        k = 0.0f - (p[1].d + p[0].d);
        dz = p[1].n.z * k + dz;
        dx = k * p[1].n.x + dx;
        dy = p[1].n.y * k + dy;
        r = (p[1].n.z * dz + p[1].n.y * dy) + dx * p[1].n.x;
        return !(r > 160.0f);
    }
    const Vec3* tp = &ai->m_actor->m_tracePoint;
    switch (type) {
    case 8:
    case 0xC:
        dy = c.y - tp->y;
        dx = c.x - tp->x;
        dz = c.z - tp->z;
        k = 0.0f - (p[1].d + p[0].d);
        dz = p[1].n.z * k + dz;
        dx = p[1].n.x * k + dx;
        dy = p[1].n.y * k + dy;
        r = (p[1].n.z * dz + p[1].n.y * dy) + dx * p[1].n.x;
        if (type == 8)
            return !(r > 75.0f);
        return !(75.0f > r);
    case 9:
    case 0xD:
        dx = c.x - tp->x;
        dy = c.y - tp->y;
        dz = c.z - tp->z;
        r = (p[1].n.z * dz + p[1].n.y * dy) + dx * p[1].n.x;
        if (type == 9)
            return !(-60.0f > r);
        return !(r > -60.0f);
    case 0xA:
    case 0xB:
    case 0xE:
    case 0xF:
    case 0x12:
    case 0x13: {
        // The plane (2 or 4) and the centre moved halfway between them.
        const Plane* q = (type == 0xA || type == 0xE || type == 0x13) ? &p[2] : &p[4];
        dy = c.y - tp->y;
        dx = c.x - tp->x;
        dz = c.z - tp->z;
        k = (p[4].d + p[2].d) * -0.5f;
        dx = k * q->n.x + dx;
        dy = q->n.y * k + dy;
        dz = q->n.z * k + dz;
        r = (q->n.z * dz + q->n.y * dy) + q->n.x * dx;
        if (type == 0xA || type == 0xB)
            return !(r > 50.0f);
        if (type == 0xE || type == 0xF)
            return !(50.0f > r);
        return !(35.0f > r);
    }
    case 0x16:
    case 0x17: {
        // Plane 3 or 5, whichever faces the AI's forward axis (0x16: the one
        // facing it, 0x17: the other); the centre moved halfway between them.
        dz = c.z - tp->z;
        dx = c.x - tp->x;
        dy = c.y - tp->y;
        const Plane* q = &p[3];
        const f32* fw = &ai->m_matrix[8];
        f32 d;
        if (type == 0x16) {
            d = (q->n.z * fw[2] + q->n.y * fw[1]) + fw[0] * q->n.x;
            if (!(0.0f > d))
                q = &p[5];
        } else {
            d = (fw[2] * q->n.z + fw[1] * q->n.y) + fw[0] * q->n.x;
            if (0.0f > d)
                q = &p[5];
        }
        k = (p[5].d + p[3].d) * 0.5f;
        dx = k * q->n.x + dx;
        dy = k * q->n.y + dy;
        dz = k * q->n.z + dz;
        if (type == 0x16)
            r = (q->n.x * dx + q->n.z * dz) + q->n.y * dy;
        else
            r = (dz * q->n.z + dy * q->n.y) + dx * q->n.x;
        return !(25.0f > r);
    }
    }
    return true;
}

// The actor's message handler (AI +0x5F0, set by the creator 0x000B1110):
// command `cmd & 0xFF` with its parameters; bits 8-15 (8-11 for 0x67) select
// a sound, chain member or flag. Commands this file does not handle go to the
// animation scripts' own (SkAI_ScriptCommand). Tests return 1 / 0, queries
// their value (some a pointer's bits), actions mostly 0.
// Test: one command per seed (the list weights the long cases; bits 8-15 sub-commands) on one object
// graph whose fields take several values per seed: AI 0x41000000 (actor 0x43000000, header 0x44000000,
// aiheader 0x45000000, zone 0x46000000 with five triggers, planes 0x46200000), other AIs 0x41100000-
// 0x41300000 (actors 0x43100000-0x43300000), items 0x47000000 / 0x47100000 (weaponFX 0x47800000 /
// 0x47900000), params 0x42000000, game pointers 0x48000000, debug settings 0x48100000, viewport
// 0x48200000, player 0x48500000, FightAIs 0x49000000 / 0x49100000, animation 0x4A000000, tables
// 0x4B000000-, levitation objects 0x4C300000-0x4CE00000; page 0 holds a sane AI / actor for NULL
// pointers. Pointer arguments built in the frame are compared with deref=; the SX2Actor.cpp helpers
// whose registers the original keeps across the call (/GL) run with execute=.
// PON_FIXTURE apc: poke=0x002EEC54:0x48000000 poke=0x002EF594:0x48100000 poke=0x002EEC5C:0x48200000
// PON_FIXTURE apc: poke=0x002CF220:0x48500000 poke=0x003069D0:0x4B000000 poke=0x0030BF78:0x4B100000
// PON_FIXTURE apc: poke=0x0030BF7C:{0|1|3|3} poke=0x002EB714:0x4B200000 poke=0x002EA6D8:0x4B300000
// PON_FIXTURE apc: poke=0x002EFB00:0x7C100000 poke=0x002EF3E0:0x7C200000 poke=0x002EECB4:{0x41F00000|0x42700000}
// PON_FIXTURE apc: poke=0x00000000:0x0029F414 poke=0x00000080:0 poke=0x00000144:0x44000000 poke=0x0000016C:{0x45000000|0}
// PON_FIXTURE apc: poke=0x00000178:0x41000000 poke=0x000001A0:0x46000000 poke=0x000001F8:5 poke=0x000003E0:0
// PON_FIXTURE apc: poke=0x000003EC:0 poke=0x00000418:0 poke=0x0000041C:0x43000000 poke=0x00000420:0
// PON_FIXTURE apc: poke=0x0000043C:0x47800000 poke=0x00000440:0x4C100000 poke=0x00000468:0x4C200000 poke=0x00000470:0
// PON_FIXTURE apc: poke=0x000004A8:0 poke=0x000004D4:0 poke=0x000004D8:0 poke=0x000005F0:0x7C500000 poke=0x00000650:0
// PON_FIXTURE apc: poke=0x00000660:0 poke=0x00000664:0 poke=0x00000668:0 poke=0x00000680:0 poke=0x00000684:0
// PON_FIXTURE apc: poke=0x00000688:0 poke=0x000006D4:0 poke=0x000006EC:0x4A200000 poke=0x00000864:0
// PON_FIXTURE apc: poke=0x48000000:{0|0x10|0x12345678} poke=0x48000004:{5|6|100}
// PON_FIXTURE apc: poke=0x48000008:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x48000144:{0x43000000|0x43000000|0x43100000|0} poke=0x4800014C:{0|0x43100000|0x43000000}
// PON_FIXTURE apc: poke=0x480001BC:0x4C900000 poke=0x4800044C:{0|0x10000|0x20000|0x30000} poke=0x480006AC:{0|1}
// PON_FIXTURE apc: poke=0x481000B0:{0|0|1} poke=0x481000D4:{0|0|0|1} poke=0x481002C8:{0|1} poke=0x481002DC:{0|1|1}
// PON_FIXTURE apc: poke=0x48100314:{0|3|4|3|4} poke=0x48200278:{0x43000000|0x43000000|0} poke=0x482002AC:0x48300000
// PON_FIXTURE apc: poke=0x482004BC:0x48400000 poke=0x48500078:{0|0x10000|0x100|1} poke=0x485000D4:{0|0x48600000|0x48600000}
// PON_FIXTURE apc: poke=0x4860000C:{0|0x3F800000|0x42C80000}
// PON_FIXTURE apc: poke=0x48600010:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x48600014:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x485000D8:0x48700000 poke=0x48700028:{3|3|4} poke=0x4B100000:{7|9|8} poke=0x4B100028:{7|9|8}
// PON_FIXTURE apc: poke=0x4B100050:{7|9|8} poke=0x4B2000D4:{0|1} poke=0x4B2001C8:{0|1}
// PON_FIXTURE apc: poke=0x41000020:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41000024:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41000028:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41000030:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41000034:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41000038:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41000040:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41000044:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41000048:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41000050:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41000054:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41000058:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41000060:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41000064:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41000068:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41000070:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41000074:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41000078:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x410001F8:{2|5|100} poke=0x41000248:{0xBDCCCCCD|0}
// PON_FIXTURE apc: poke=0x41000298:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x410002B4:{0|0x3F800000|0xBF800000}
// PON_FIXTURE apc: poke=0x4100041C:{0x43000000|0x43000000|0x43000000|0x43000000|0x43000000|0x43000000|0x43000000|0}
// PON_FIXTURE apc: poke=0x410005D4:{0|4|0x200|0x400000|0x400204|0x12345678}
// PON_FIXTURE apc: poke=0x410005D8:{0|0x80000|0x20000|0x4000|0x2000000|0x8000|0x200|0x480000|0x260000|0xD80000|0xE0000|0x4AB2C1D7|0xFFFFFFFF|0x2080000|0x2004000|0x20E0200|0x2008000|0x2000000|0x8000|0x2000200|0x2400004|0x2000000|0x2260000|0x2D80000|0x2000000|0x2080200|0x2000004}
// PON_FIXTURE apc: poke=0x410005DC:{0|1|2|3|6} poke=0x410005F0:0x7C500000 poke=0x410005F8:{0|1|4|5}
// PON_FIXTURE apc: poke=0x41000650:{0|0x41300000} poke=0x41000660:{0|0x41100000|0x41100000}
// PON_FIXTURE apc: poke=0x41000664:{0|0x41100000|0x41200000} poke=0x41000668:{0|0x41200000|0xFFFFFFFF|0x41200000}
// PON_FIXTURE apc: poke=0x41000680:{0|0x41100000|0x41100000} poke=0x41000684:{0|0x41200000} poke=0x41000688:{0|0x41300000}
// PON_FIXTURE apc: poke=0x410006D4:{0|0x4A000000} poke=0x410006EC:0x4A200000 poke=0x41000864:{0|0x49000000|0x49000000}
// PON_FIXTURE apc: poke=0x41000878:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x4100087C:{0|1|100} poke=0x41000874:{1|2|3} poke=0x4110041C:{0x43100000|0x43100000|0x43100000|0}
// PON_FIXTURE apc: poke=0x411005D4:{0|0x400000|0} poke=0x411005D8:{0|0x4000|0x80000|0x480000}
// PON_FIXTURE apc: poke=0x411006D4:{0|0x4A000000} poke=0x41100864:{0|0x49100000|0x49100000}
// PON_FIXTURE apc: poke=0x41100070:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41100074:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41100078:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x4120041C:{0x43200000|0x43200000|0x43200000|0} poke=0x412005D4:{0|0x400000|0}
// PON_FIXTURE apc: poke=0x412005D8:{0|0x4000|0x80000|0x480000} poke=0x412006D4:{0|0x4A000000}
// PON_FIXTURE apc: poke=0x41200864:{0|0x49100000|0x49100000}
// PON_FIXTURE apc: poke=0x41200070:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41200074:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41200078:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x4130041C:{0x43300000|0x43300000|0x43300000|0} poke=0x413005D4:{0|0x400000|0}
// PON_FIXTURE apc: poke=0x413005D8:{0|0x4000|0x80000|0x480000} poke=0x413006D4:{0|0x4A000000}
// PON_FIXTURE apc: poke=0x41300864:{0|0x49100000|0x49100000}
// PON_FIXTURE apc: poke=0x41300070:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41300074:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41300078:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x41100680:{0|0x41200000} poke=0x41200680:{0|0x41300000} poke=0x41200684:{0|0x41300000}
// PON_FIXTURE apc: poke=0x41300684:0 poke=0x41300680:0 poke=0x41100684:0 poke=0x41200264:{0|0x3F800000}
// PON_FIXTURE apc: poke=0x49000028:{10|200} poke=0x49000074:{0|0x100} poke=0x49000080:{3|0xFFFFFFFE}
// PON_FIXTURE apc: poke=0x49000090:{0x0105|0xFB03} poke=0x490003AC:{0|1} poke=0x490003B0:{0|1} poke=0x49100028:{10|200}
// PON_FIXTURE apc: poke=0x49100074:{0|0x100} poke=0x49100080:{3|0xFFFFFFFE} poke=0x49100090:{0x0105|0xFB03}
// PON_FIXTURE apc: poke=0x491003AC:{0|1} poke=0x491003B0:{0|1} poke=0x4A000034:0x4A100000
// PON_FIXTURE apc: poke=0x4A100000:{0x00070000|0xFFFE0000}
// PON_FIXTURE apc: poke=0x4A000054:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x4A200180:{0|1} poke=0x4A2001FC:{0|1} poke=0x4A200278:{0|1} poke=0x4A2002F4:{0|1}
// PON_FIXTURE apc: poke=0x4A200370:{0|1} poke=0x4A2003EC:{0|1} poke=0x4A200468:{0|1} poke=0x4A2004E4:{0|1}
// PON_FIXTURE apc: poke=0x4A200560:{0|1} poke=0x4A2005DC:{0|1} poke=0x430000CC:{0|0x3F800000|0x42C80000}
// PON_FIXTURE apc: poke=0x430000D0:{0|0x3F800000|0x42C80000} poke=0x430000D4:{0|0x3F800000|0x42C80000}
// PON_FIXTURE apc: poke=0x430000F0:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x430000F4:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x430000F8:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x4300040C:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x43000410:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x43000414:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x430004E4:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x43000088:{0|0x40|0x10|0x12345678} poke=0x43000098:{0x43480000|0x44160000}
// PON_FIXTURE apc: poke=0x4300045C:{0|0x43480000} poke=0x43000144:0x44000000 poke=0x4300014C:{1|2}
// PON_FIXTURE apc: poke=0x4300016C:{0x45000000|0x45000000|0} poke=0x43000178:0x41000000 poke=0x430001A0:0x46000000
// PON_FIXTURE apc: poke=0x430003C0:{0|0x42C80000|0xC1200000|0x41200000|0x43480000}
// PON_FIXTURE apc: poke=0x430003D0:{0|0x3F800000|0x42480000|0x42C80000|0x41F00000} poke=0x430003E0:{0|0x4C000000}
// PON_FIXTURE apc: poke=0x430003EC:{0|0x47000000} poke=0x43000404:{0|1} poke=0x4300041C:{0|0x47000000|0x47000000}
// PON_FIXTURE apc: poke=0x43000420:{0|0x47100000|0x47100000} poke=0x43000440:0x4C100000 poke=0x43000468:0x4C200000
// PON_FIXTURE apc: poke=0x4C200040:{0|1} poke=0x43000470:{0|0x4C300000} poke=0x43000474:{0|0x100|0x200}
// PON_FIXTURE apc: poke=0x43000478:{5|6|0} poke=0x43000480:{0|7} poke=0x43000488:{0|1000} poke=0x430004A8:{0|0x4C400000}
// PON_FIXTURE apc: poke=0x430004C0:{0|0x40} poke=0x430004C8:{0|8} poke=0x430004D4:{0|0x4C500000}
// PON_FIXTURE apc: poke=0x430004D8:{0|0x4C600000} poke=0x43100144:0x44100000 poke=0x4310016C:{0x45100000|0}
// PON_FIXTURE apc: poke=0x43100178:0x41100000 poke=0x431003C0:{0|0x42C80000|0x41200000} poke=0x4310014C:{1|2|3}
// PON_FIXTURE apc: poke=0x4310041C:{0|0x47000000} poke=0x43100420:{0|0x47100000} poke=0x43100440:0x4C100000
// PON_FIXTURE apc: poke=0x43100098:{0x43480000|0x44160000} poke=0x4310045C:{0|0x43480000}
// PON_FIXTURE apc: poke=0x431000CC:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x431000D0:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x431000D4:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x431004A8:{0|0x4C400000} poke=0x43200144:0x44100000 poke=0x4320016C:{0x45100000|0}
// PON_FIXTURE apc: poke=0x43200178:0x41200000 poke=0x432003C0:{0|0x42C80000|0x41200000} poke=0x4320014C:{1|2|3}
// PON_FIXTURE apc: poke=0x4320041C:{0|0x47000000} poke=0x43200420:{0|0x47100000} poke=0x43200440:0x4C100000
// PON_FIXTURE apc: poke=0x43200098:{0x43480000|0x44160000} poke=0x4320045C:{0|0x43480000}
// PON_FIXTURE apc: poke=0x432000CC:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x432000D0:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x432000D4:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x432004A8:{0|0x4C400000} poke=0x43300144:0x44100000 poke=0x4330016C:0 poke=0x43300178:0x41300000
// PON_FIXTURE apc: poke=0x433003C0:{0|0x42C80000|0x41200000} poke=0x4330014C:{1|2|3} poke=0x4330041C:{0|0x47000000}
// PON_FIXTURE apc: poke=0x43300420:{0|0x47100000} poke=0x43300440:0x4C100000 poke=0x43300098:{0x43480000|0x44160000}
// PON_FIXTURE apc: poke=0x4330045C:{0|0x43480000}
// PON_FIXTURE apc: poke=0x433000CC:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x433000D0:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x433000D4:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x433004A8:{0|0x4C400000} poke=0x43100080:{0|0x43200000} poke=0x43200080:{0|0x43000000}
// PON_FIXTURE apc: poke=0x44000000:{0|8|0x20|0x28} poke=0x4400002C:{0x5C|0} poke=0x44000034:{100|7|0xFFFFFFFB}
// PON_FIXTURE apc: poke=0x44000044:{7|9} poke=0x44000048:0x44800000 poke=0x44800040:{0|1} poke=0x44100034:100
// PON_FIXTURE apc: poke=0x44200028:{1|0xD|0x11|0x13|0x17|0x18|0x19|0x1E|0x17|0x18|0x19|0xD|0x11}
// PON_FIXTURE apc: poke=0x4420002C:{0x2D|0x2D|0x2D|0xB0|0}
// PON_FIXTURE apc: poke=0x44300028:{1|0xD|0x11|0x13|0x17|0x18|0x19|0x1E|0x17|0x18|0x19|0xD|0x11}
// PON_FIXTURE apc: poke=0x4430002C:{0x2D|0x2D|0x2D|0xB0|0} poke=0x4500005C:{0|1|1} poke=0x45000090:{0|5|1|0}
// PON_FIXTURE apc: poke=0x45000094:{0|5|0} poke=0x450000B0:{0|0x8000} poke=0x450000B4:{0|0x10000} poke=0x450000D8:{0|0x32}
// PON_FIXTURE apc: poke=0x450001B4:{0|0x43100000} poke=0x450001D8:{0|0x43200000} poke=0x45000238:{0|0x44FA0000}
// PON_FIXTURE apc: poke=0x45000248:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x450002D4:{0|0x40000} poke=0x450002D8:{0|0x2000} poke=0x4500032C:{0|2|5}
// PON_FIXTURE apc: poke=0x451001D8:{0|0x43200000} poke=0x45200040:{0|3|7} poke=0x45200044:{0xFFFFFFFF|2|9}
// PON_FIXTURE apc: poke=0x45200048:{0x3F800000|0x3F000000|0|0x3F800000} poke=0x4520004C:{0|0x3E800000}
// PON_FIXTURE apc: poke=0x45200054:{0|0x4D000000|0x4D000000} poke=0x45200058:{0|0x4D100000|0x4D100000}
// PON_FIXTURE apc: poke=0x45300040:{0|3|7} poke=0x45300044:{0xFFFFFFFF|2|9}
// PON_FIXTURE apc: poke=0x45300048:{0x3F800000|0x3F000000|0|0x3F800000} poke=0x4530004C:{0|0x3E800000}
// PON_FIXTURE apc: poke=0x45300054:{0|0x4D000000|0x4D000000} poke=0x45300058:{0|0x4D100000|0x4D100000}
// PON_FIXTURE apc: poke=0x47000088:{0|0x2000000|4|0|4|0x2000004|0|0x2000000}
// PON_FIXTURE apc: poke=0x47000144:{0x44200000|0x44200000|0x44200000|0} poke=0x4700016C:0x45200000
// PON_FIXTURE apc: poke=0x47000080:{0|0x47100000} poke=0x47000418:{0|0x000BADBB|0x000BADBB}
// PON_FIXTURE apc: poke=0x4700043C:{0x47800000|0x47800000|0}
// PON_FIXTURE apc: poke=0x47000070:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x47000074:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x47000078:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x47800010:{0|0x3F800000} poke=0x4780009C:{0|5|0xFFFF} poke=0x47800128:{0x4B200000|0x4B2000F4|0}
// PON_FIXTURE apc: poke=0x4780012C:{0|0|1} poke=0x47800130:{0|0x4C700000}
// PON_FIXTURE apc: poke=0x47100088:{0|0x2000000|4|0|4|0x2000004|0|0x2000000}
// PON_FIXTURE apc: poke=0x47100144:{0x44300000|0x44300000|0x44300000|0} poke=0x4710016C:0x45300000 poke=0x47100080:0
// PON_FIXTURE apc: poke=0x47100418:{0|0x000BADBB|0x000BADBB} poke=0x4710043C:{0x47900000|0x47900000|0}
// PON_FIXTURE apc: poke=0x47100070:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x47100074:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x47100078:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x47900010:{0|0x3F800000} poke=0x4790009C:{0|5|0xFFFF} poke=0x47900128:{0x4B200000|0x4B2000F4|0}
// PON_FIXTURE apc: poke=0x4790012C:{0|0|1} poke=0x47900130:{0|0x4C700000} poke=0x46000034:{0|2|5|0xFFFFFFFF|5|5|5|5|5|5|5|5}
// PON_FIXTURE apc: poke=0x4600006C:0x46100000 poke=0x46100030:{0x40040|0x40040|0x40040|0x40040|0x40000000|0|0x40041}
// PON_FIXTURE apc: poke=0x46100038:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x4610003C:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x46100040:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x4610005C:{0x46200000|0x46400000|0x46400100} poke=0x46100064:{3|3|3|3|4|0|5} poke=0x46100078:{0|0x20000}
// PON_FIXTURE apc: poke=0x46100080:0x46300000 poke=0x461000B8:{0x40040|0x40040|0x40040|0x40040|0x40000000|0|0x40041}
// PON_FIXTURE apc: poke=0x461000C0:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x461000C4:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x461000C8:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x461000E4:{0x46200000|0x46400000|0x46400100} poke=0x461000EC:{3|3|3|3|4|0x33|1} poke=0x46100100:{0|0x20000}
// PON_FIXTURE apc: poke=0x46100108:0x46300000 poke=0x46100140:{0x40040|0x40040|0x40040|0x40040|0x40000000|0|0x40041}
// PON_FIXTURE apc: poke=0x46100148:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x4610014C:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x46100150:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x4610016C:{0x46200000|0x46400000|0x46400100} poke=0x46100174:{3|3|3|3|4|13|0xFFF6} poke=0x46100188:{0|0x20000}
// PON_FIXTURE apc: poke=0x46100190:0x46300000 poke=0x461001C8:{0x40040|0x40040|0x40040|0x40040|0x40000000|0|0x40041}
// PON_FIXTURE apc: poke=0x461001D0:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x461001D4:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x461001D8:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x461001F4:{0x46200000|0x46400000|0x46400100} poke=0x461001FC:{3|3|3|3|4|0|5} poke=0x46100210:{0|0x20000}
// PON_FIXTURE apc: poke=0x46100218:0x46300000 poke=0x46100250:{0x40040|0x40040|0x40040|0x40040|0x40000000|0|0x40041}
// PON_FIXTURE apc: poke=0x46100258:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x4610025C:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x46100260:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE apc: poke=0x4610027C:{0x46200000|0x46400000|0x46400100} poke=0x46100284:{3|3|3|3|4} poke=0x46100298:{0|0x20000}
// PON_FIXTURE apc: poke=0x461002A0:0x46300000 poke=0x46300000:0x46100088 poke=0x46300004:0x46100110
// PON_FIXTURE apc: poke=0x46200000:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x46200004:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x46200008:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x4620000C:{0|0x431B0000|0xC31B0000|0x41780000|0xC1780000|0x41CC0000|0xC1CC0000|0x424A0000|0xC24A0000|0x42970000|0xC2970000|0x42720000|0xC2720000|0x420E0000|0xC20E0000|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x46200010:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x46200014:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x46200018:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x4620001C:{0|0x431B0000|0xC31B0000|0x41780000|0xC1780000|0x41CC0000|0xC1CC0000|0x424A0000|0xC24A0000|0x42970000|0xC2970000|0x42720000|0xC2720000|0x420E0000|0xC20E0000|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x46200020:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x46200024:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x46200028:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x4620002C:{0|0x431B0000|0xC31B0000|0x41780000|0xC1780000|0x41CC0000|0xC1CC0000|0x424A0000|0xC24A0000|0x42970000|0xC2970000|0x42720000|0xC2720000|0x420E0000|0xC20E0000|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x46200030:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x46200034:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x46200038:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x4620003C:{0|0x431B0000|0xC31B0000|0x41780000|0xC1780000|0x41CC0000|0xC1CC0000|0x424A0000|0xC24A0000|0x42970000|0xC2970000|0x42720000|0xC2720000|0x420E0000|0xC20E0000|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x46200040:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x46200044:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x46200048:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x4620004C:{0|0x431B0000|0xC31B0000|0x41780000|0xC1780000|0x41CC0000|0xC1CC0000|0x424A0000|0xC24A0000|0x42970000|0xC2970000|0x42720000|0xC2720000|0x420E0000|0xC20E0000|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x46200050:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x46200054:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x46200058:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x4620005C:{0|0x431B0000|0xC31B0000|0x41780000|0xC1780000|0x41CC0000|0xC1CC0000|0x424A0000|0xC24A0000|0x42970000|0xC2970000|0x42720000|0xC2720000|0x420E0000|0xC20E0000|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x42000000:{3|0|4|5|0xFFFFFFF6|0x20152326|1|13|0x33|0x33|0x43960000|3|4|3|3|0|0x43C80000|0xC3C80000|0x43C80000|3|3}
// PON_FIXTURE apc: poke=0x42000004:{1|3|5|6|8|9|0xA|0xB|0xC|0xD|0xE|0xF|0x12|0x13|0x16|0x17|2|0x20|0xFFFFFFFF|0x3F333333|0x3F333333|0x3F333333|0xFFFFFFFF|0xBF800000|6|0x17|0xFFFFFFFE|0x16|6|6|6|6}
// PON_FIXTURE apc: poke=0x42000008:{0|0x200|1|0x3F000000|0x3DCCCCCD}
// PON_FIXTURE apc: poke=0x4200000C:{0|5|0x3F800000|0xC1200000|0x42C80000|0x3DCCCCCD|0x40490FDB|0xC2F6E979}
// PON_FIXTURE apc: poke=0x42000010:{0|5|0x3F800000|0xC1200000|0x42C80000|0x3DCCCCCD|0x40490FDB|0xC2F6E979}
// PON_FIXTURE apc: poke=0x42000014:{0|5|0x3F800000|0xC1200000|0x42C80000|0x3DCCCCCD|0x40490FDB|0xC2F6E979}
// PON_FIXTURE apc: poke=0x42000018:{0|5|0x3F800000|0xC1200000|0x42C80000|0x3DCCCCCD|0x40490FDB|0xC2F6E979}
// PON_FIXTURE apc: poke=0x4200001C:{0|5|0x3F800000|0xC1200000|0x42C80000|0x3DCCCCCD|0x40490FDB|0xC2F6E979}
// PON_FIXTURE apc: poke=0x42000020:{0|5|0x3F800000|0xC1200000|0x42C80000|0x3DCCCCCD|0x40490FDB|0xC2F6E979}
// PON_FIXTURE apc: poke=0x42000024:{0|5|0x3F800000|0xC1200000|0x42C80000|0x3DCCCCCD|0x40490FDB|0xC2F6E979}
// PON_FIXTURE apc: poke=0x42000028:{0|5|0x3F800000|0xC1200000|0x42C80000|0x3DCCCCCD|0x40490FDB|0xC2F6E979}
// PON_FIXTURE apc: poke=0x4200002C:{0|5|0x3F800000|0xC1200000|0x42C80000|0x3DCCCCCD|0x40490FDB|0xC2F6E979}
// PON_FIXTURE apc: poke=0x4C300000:0x0029F414 poke=0x4C300014:{0|3} poke=0x4C500038:{0|2} poke=0x4C500058:0x4CA00000
// PON_FIXTURE apc: poke=0x4CA00000:0x4CB00000 poke=0x4CA00004:0x4CB10000 poke=0x4CB00080:{0|0x4CC00000}
// PON_FIXTURE apc: poke=0x4CB10080:{0|0x4CC00000} poke=0x4C600080:{0|0x4CC00000}
// PON_FIXTURE apc: poke=0x4CC00000:{0|0xFFFFFFFF|0xFFFFFFFE|0x4CD00000|0x4CD00000}
// PON_FIXTURE apc: poke=0x4CD00004:{0|0x4CE00000|0x4CE00000} poke=0x4CE00044:{0|1} poke=0x4C40001C:{0|1|1}
// PON_FIXTURE apc: poke=0x4C400024:{0|0x100} poke=0x4C400060:{0|1|1} poke=0x4C400068:{0|0x100} poke=0x4C4000A4:{0|1|1}
// PON_FIXTURE apc: poke=0x4C4000AC:{0|0x100} poke=0x4C4000E8:{0|1|1} poke=0x4C4000F0:{0|0x100} poke=0x4C40012C:{0|1|1}
// PON_FIXTURE apc: poke=0x4C400134:{0|0x100} poke=0x4C400170:{0|1|1} poke=0x4C400178:{0|0x100} poke=0x4C000000:0
// PON_FIXTURE apc: stub=0x000AF083:{0|1|2|0x100|1} stub=0x00047D78:{0|1|0x100} stub=0x00047DAB:{0|1|0|0}
// PON_FIXTURE apc: stub=0x0006C038:{0|4|8|0x10|0x14|0x18|0x1C|0xC|0} stub=0x000B526E:{0|0x47000000} stub=0x00049AD3:{0|1}
// PON_FIXTURE apc: stub=0x000B5B63:{0|0x47000000} stub=0x000696CB:f{0|10|25.5|-3} stub=0x000697FE:f{0|10|25.5|-3}
// PON_FIXTURE apc: stub=0x00068D46:f{0|90|-90|179.5|-179.5|0.25|-0.000001|170} stub=0x00027528:f{0|1|-2|3.14|-3}
// PON_FIXTURE apc: stub=0x000680A4:f{0|170|-170|359|-359|171.76387654321|-57.2957795130823|33.333333333333336|114.6038972222|-179.98765432} stub=0x00021E6B:f{0|1|-1|0.5} stub=0x00019E36:f{0|1|5|-1}
// PON_FIXTURE apc: stub=0x00023ECE:{0|1|1|1} stub=0x0006FBDE:{0|1|1} stub=0x0006FD17:{0|1|1} stub=0x000AF14C:{0|1|1}
// PON_FIXTURE apc: stub=0x00070144:{0|0x41100000} stub=0x0008459A:{0|1} stub=0x0008458A:{3|5}
// PON_FIXTURE apc: stub=0x00085205:{0|1|3|0xFFFFFFFF|0xFFFFFFFB} stub=0x000CB7B3:{0|1|1|2}
// PON_FIXTURE apc: stub=0x00046D5B:{0|0x4C300000|0x4C300000} stub=0x7C100000:{0x4C700000} stub=0x7C200000:{0|0x4C800000}
// PON_FIXTURE apc: stub=0x00054C97:{0|0x4C800000} stub=0x00022DA9:{0x4C000000} stub=0x7C500000:f{0|1}
// PON_FIXTURE apc: out=0x0005D31A:1@0:float out=0x0005D31A:2@0:float out=0x000696CB:2@0:{0|1|5} out=0x0006FD17:1@0:float
// PON_FIXTURE apc: out=0x0006FD17:1@4:float out=0x0006FD17:1@8:float deref=0x000690D0:1:12 deref=0x000C3740:4:12
// PON_FIXTURE apc: deref=0x000C3740:6:12 deref=0x00070144:0:44 deref=0x000AAF4E:0:12 deref=0x00102D7C:4:12
// PON_FIXTURE apc: deref=0x00102D7C:5:12 deref=0x001029EC:0:12 deref=0x001029EC:4:12 deref=0x0010267E:0:12
// PON_FIXTURE apc: deref=0x0010267E:4:12 deref=0x00101AE7:0:12 deref=0x00047E2A:0:12 deref=0x000B526E:2:12
// PON_FIXTURE apc: deref=0x7C500000:2:12 deref=0x00056D17:ecx:12 deref=0x00068D46:ecx:12 deref=0x00068D46:0:12
// PON_FIXTURE apc: deref=0x0006899E:ecx:64 execute=0x000B5077,0x000B5059,0x000B4D13,0x000B4CF3,0x000B50AF,0x000B5095
// PON_TEST: args={0x1|0x1|0x1|0x1|0x1|0x1|0x1|0x1|0x1|0x1|0x1|0x1|0x1|0x1|0x1|0x1|0x1|0x1|0x1|0x1|0x2|0x5|0x6|0x6|0x6|0x6|0x6|0x6|0x6|0x6|0x6|0x6|0x7|0x7|0x7|0x7|0x7|0x7|0x7|0x7|0x7|0x7|0x7|0x7|0x7|0x7|0x7|0x7|0x7|0x7|0x7|0x7|0x8|0x8|0x8|0x8|0x8|0x8|0x9|0x9|0x9|0x9|0x9|0x9|0x9|0x9|0x9|0x9|0x9|0x9|0xa|0xa|0xa|0xa|0xa|0xa|0xa|0xa|0xa|0xa|0xb|0xb|0xb|0xb|0xb|0xb|0xc|0xc|0xe|0xf|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x11|0x12|0x12|0x12|0x12|0x12|0x12|0x12|0x12|0x12|0x12|0x12|0x12|0x13|0x14|0x15|0x16|0x18|0x1d|0x1d|0x1d|0x1d|0x1d|0x1d|0x1d|0x1d|0x1d|0x1d|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1e|0x1f|0x23|0x23|0x23|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x24|0x25|0x25|0x26|0x26|0x26|0x26|0x26|0x26|0x26|0x26|0x26|0x26|0x26|0x26|0x26|0x26|0x26|0x27|0x27|0x27|0x27|0x27|0x27|0x27|0x27|0x27|0x27|0x27|0x27|0x27|0x27|0x27|0x27|0x27|0x27|0x27|0x27|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x28|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2a|0x2c|0x2c|0x2c|0x2d|0x2e|0x2f|0x30|0x30|0x30|0x30|0x31|0x31|0x31|0x31|0x31|0x31|0x32|0x32|0x32|0x32|0x32|0x32|0x32|0x32|0x33|0x34|0x35|0x35|0x35|0x35|0x35|0x35|0x35|0x35|0x36|0x36|0x36|0x3f|0x3f|0x40|0x40|0x41|0x41|0x42|0x42|0x42|0x42|0x42|0x42|0x43|0x44|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x4d|0x4e|0x4e|0x4e|0x4e|0x50|0x51|0x52|0x53|0x54|0x54|0x54|0x54|0x55|0x55|0x55|0x55|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x56|0x57|0x5b|0x5b|0x5d|0x5d|0x5d|0x5d|0x5e|0x63|0x63|0x63|0x63|0x63|0x63|0x64|0x64|0x64|0x64|0x64|0x64|0x67|0x167|0x267|0x367|0x67|0x167|0x267|0x367|0x67|0x167|0x267|0x367|0x67|0x167|0x267|0x367|0x67|0x167|0x267|0x367|0x67|0x167|0x267|0x367|0x67|0x167|0x267|0x367|0x67|0x167|0x267|0x367|0x67|0x167|0x267|0x367|0x67|0x167|0x267|0x367|0x71|0x71|0x71|0x71|0x71|0x71|0x71|0x71|0x73|0x73|0x73|0x73|0x73|0x73|0x74|0x7e|0x7f|0x80|0x81|0x81|0x81|0x81|0x82|0x82|0x82|0x82|0x83|0x83|0x83|0x83|0x84|0x84|0x84|0x84|0x85|0x85|0x85|0x85|0x86|0x86|0x86|0x86|0x87|0x87|0x87|0x87|0x8b|0x8b|0x8b|0x8b|0x8b|0x8b|0x8c|0x91|0x91|0x91|0x91|0x91|0x91|0x91|0x91|0x94|0x594|0x95|0x95|0x95|0x95|0x95|0x95|0x95|0x95|0x95|0x95|0x95|0x95|0x95|0x95|0x95|0x95|0x95|0x95|0x95|0x95|0x97|0x9a|0x9b|0x9c|0x9c|0x9d|0x9d|0xa4|0xa4|0xa4|0xa4|0xa4|0xa4|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb8|0xb9|0xb9|0xb9|0xb9|0xb9|0xb9|0xb9|0xb9|0xbc|0xbd|0xbe|0xbf|0xc0|0xc1|0xc2|0xc3|0x7cd|0xd6|0xd7|0xd8|0xdd|0xde|0xdf|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe0|0xe1|0xe1|0xe1|0xe1|0xe1|0xe1|0xe1|0xe1|0xe2|0xe2|0xe2|0xe2|0xe3|0xe3|0xe3|0xe3|0xe4|0xe4|0xe4|0xe4|0xe4|0xe4|0xe4|0xe4|0xe4|0xe4|0xe5|0xe5|0xe5|0xe5|0xe5|0xe5|0xe6|0xe7|0xe8|0xe9|0xe9|0xe9|0xe9|0xe9|0xe9|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf1|0xf3|0xf3|0xf3|0xf3|0xf3|0xf3|0xf3|0xf3|0xf3|0xf3|0xf3|0xf3|0xf3|0xf3|0xf3|0xf4|0xf5|0xf5|0xf5|0xf5|0xf5|0xf5|0xf5|0xf5|0xf5|0xf5|0xf5|0xf5|0xf5|0xf5|0xf5|0xf5|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf6|0xf7|0xf9|0x1f9|0x2f9|0x32f9|0x33f9|0x34f9|0x3cf9|0x3df9|0x3ef9|0x64f9|0x65f9|0x66f9|0xc8f9|0xc9f9|0x5f9|0x3ff9|0xf9|0x1f9|0x2f9|0x32f9|0x33f9|0x34f9|0x3cf9|0x3df9|0x3ef9|0x64f9|0x65f9|0x66f9|0xc8f9|0xc9f9|0x5f9|0x3ff9|0xfa|0x1fa|0x2fa|0x3fa|0x4fa|0x5fa|0x6fa|0xfa|0x1fa|0x2fa|0x3fa|0x4fa|0x5fa|0x6fa|0xfa|0x1fa|0x2fa|0x3fa|0x4fa|0x5fa|0x6fa|0xfb|0x3fc|0xfd|0xfd|0xfd|0x0|0xfe|0x100|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47|0x47},{0x41000000|0x41000000|0x41000000|0x41000000|0x41000000|0x41000000|0x41000000|0},{0x42000000|0x42000000|0x42000000|0x42000000|0x42000000|0}
// Fixture `limits` and the `apc` lists named here: test 6 of 0x28 (inside: r <= 160) also runs on plane
// blocks with a unit x normal (0x46400000, k = -(p1.d + p0.d) 145-165) or a 1/32 x normal (0x46400100,
// k / 1024 = 155 or 160), one of three blocks per trigger, so r lands between 150 and 160 and on 160; more
// seeds reach a test (four more 6 in params[1], ids 0/1/5/13/0x33/-10, fewer counts <= 0, Ms_TestBit 3/4).
// 0x47 gets non-exact offsets through a NULL params pointer (page 0 +4..+0xC) and body points that keep
// the result (0x41000754.., 0x42F77844 for index 0x29F414), so re-associated transform sums round
// differently; 24 more 0x47 entries (appended: the other seeds keep their command). 0x26's heading stub
// returns values with more precision than a float (rounding it before the subtraction differs).
// PON_FIXTURE limits: poke=0x4640000C:{0|0|0|0x3F000000} poke=0x46400010:{0x3F800000|0xBF800000} poke=0x46400014:0 poke=0x46400018:0 poke=0x4640001C:{0xC3160000|0xC31B0000|0xC31B0000|0xC3200000|0xC3200000|0xC3250000|0xC3110000|0xC3188000}
// PON_FIXTURE limits: poke=0x46400020:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD} poke=0x46400024:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD} poke=0x46400028:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE limits: poke=0x4640002C:{0|0x431B0000|0xC31B0000|0x41780000|0xC1780000|0x41CC0000|0xC1CC0000|0x424A0000|0xC24A0000|0x42970000|0xC2970000|0x42720000|0xC2720000|0x420E0000|0xC20E0000|0x3DCCCCCD}
// PON_FIXTURE limits: poke=0x46400030:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD} poke=0x46400034:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD} poke=0x46400038:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE limits: poke=0x4640003C:{0|0x431B0000|0xC31B0000|0x41780000|0xC1780000|0x41CC0000|0xC1CC0000|0x424A0000|0xC24A0000|0x42970000|0xC2970000|0x42720000|0xC2720000|0x420E0000|0xC20E0000|0x3DCCCCCD}
// PON_FIXTURE limits: poke=0x46400040:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD} poke=0x46400044:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD} poke=0x46400048:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE limits: poke=0x4640004C:{0|0x431B0000|0xC31B0000|0x41780000|0xC1780000|0x41CC0000|0xC1CC0000|0x424A0000|0xC24A0000|0x42970000|0xC2970000|0x42720000|0xC2720000|0x420E0000|0xC20E0000|0x3DCCCCCD}
// PON_FIXTURE limits: poke=0x46400050:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD} poke=0x46400054:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD} poke=0x46400058:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE limits: poke=0x4640005C:{0|0x431B0000|0xC31B0000|0x41780000|0xC1780000|0x41CC0000|0xC1CC0000|0x424A0000|0xC24A0000|0x42970000|0xC2970000|0x42720000|0xC2720000|0x420E0000|0xC20E0000|0x3DCCCCCD}
// PON_FIXTURE limits: poke=0x4640010C:{0|0|0|0x3F000000} poke=0x46400110:{0x3D000000|0xBD000000} poke=0x46400114:0 poke=0x46400118:0 poke=0x4640011C:{0xC81B0000|0xC81B0000|0xC81B0000|0xC8200000}
// PON_FIXTURE limits: poke=0x46400120:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD} poke=0x46400124:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD} poke=0x46400128:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE limits: poke=0x4640012C:{0|0x431B0000|0xC31B0000|0x41780000|0xC1780000|0x41CC0000|0xC1CC0000|0x424A0000|0xC24A0000|0x42970000|0xC2970000|0x42720000|0xC2720000|0x420E0000|0xC20E0000|0x3DCCCCCD}
// PON_FIXTURE limits: poke=0x46400130:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD} poke=0x46400134:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD} poke=0x46400138:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE limits: poke=0x4640013C:{0|0x431B0000|0xC31B0000|0x41780000|0xC1780000|0x41CC0000|0xC1CC0000|0x424A0000|0xC24A0000|0x42970000|0xC2970000|0x42720000|0xC2720000|0x420E0000|0xC20E0000|0x3DCCCCCD}
// PON_FIXTURE limits: poke=0x46400140:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD} poke=0x46400144:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD} poke=0x46400148:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE limits: poke=0x4640014C:{0|0x431B0000|0xC31B0000|0x41780000|0xC1780000|0x41CC0000|0xC1CC0000|0x424A0000|0xC24A0000|0x42970000|0xC2970000|0x42720000|0xC2720000|0x420E0000|0xC20E0000|0x3DCCCCCD}
// PON_FIXTURE limits: poke=0x46400150:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD} poke=0x46400154:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD} poke=0x46400158:{0|0|1|0xBF800000|0x3F19999A|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE limits: poke=0x4640015C:{0|0x431B0000|0xC31B0000|0x41780000|0xC1780000|0x41CC0000|0xC1CC0000|0x424A0000|0xC24A0000|0x42970000|0xC2970000|0x42720000|0xC2720000|0x420E0000|0xC20E0000|0x3DCCCCCD}
// PON_FIXTURE limits: poke=0x00000004:{0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x3F7FFFFF|0xC4161EB8|0x3F333333|0x3F8CCCCD|0xBEAAAAAB}
// PON_FIXTURE limits: poke=0x00000008:{0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x3F7FFFFF|0xC4161EB8|0x3F333333|0x3F8CCCCD|0xBEAAAAAB}
// PON_FIXTURE limits: poke=0x0000000C:{0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x3F7FFFFF|0xC4161EB8|0x3F333333|0x3F8CCCCD|0xBEAAAAAB}
// PON_FIXTURE limits: poke=0x00000014:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE limits: poke=0x00000018:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE limits: poke=0x0000001C:{0|0x3F800000|0xBF800000|0x3DCCCCCD|0x40490FDB|0xC2F6E979|0x447A0000|0x3F000000|0xC1A00000|0x42C80000|0x3F7FFFFF|0x4479C000|0xC4161EB8}
// PON_FIXTURE limits: poke=0x00000010:{0|5|0x3F800000|0xC1200000|0x42C80000|0x3DCCCCCD|0x40490FDB|0xC2F6E979}
// PON_FIXTURE limits: poke=0x42F77844:{0|0|0x3DCCCCCD|0xC1A00000} poke=0x42F77848:{0|0|0x3DCCCCCD|0xC1A00000} poke=0x42F7784C:{0|0|0x3DCCCCCD|0xC1A00000}
// PON_FIXTURE limits: poke=0x41000754:{0|0|0x3DCCCCCD|0xC1A00000} poke=0x41000758:{0|0|0x3DCCCCCD|0xC1A00000} poke=0x4100075C:{0|0|0x3DCCCCCD|0xC1A00000}
// PON_FIXTURE limits: poke=0x41000760:{0|0|0x3DCCCCCD|0xC1A00000} poke=0x41000764:{0|0|0x3DCCCCCD|0xC1A00000} poke=0x41000768:{0|0|0x3DCCCCCD|0xC1A00000}
// PON_FIXTURE limits: poke=0x41000778:{0|0|0x3DCCCCCD|0xC1A00000} poke=0x4100077C:{0|0|0x3DCCCCCD|0xC1A00000} poke=0x41000780:{0|0|0x3DCCCCCD|0xC1A00000}
// PON_FIXTURE limits: poke=0x41000784:{0|0|0x3DCCCCCD|0xC1A00000} poke=0x41000788:{0|0|0x3DCCCCCD|0xC1A00000} poke=0x4100078C:{0|0|0x3DCCCCCD|0xC1A00000}
// PON_FIXTURE limits: poke=0x41000790:{0|0|0x3DCCCCCD|0xC1A00000} poke=0x41000794:{0|0|0x3DCCCCCD|0xC1A00000} poke=0x41000798:{0|0|0x3DCCCCCD|0xC1A00000}
// 0x000B913F-0x000B919A cannot run: they need the local [ebp-0x50] (focusBonus) to be non-zero, but it
// is set to 0 at entry (0x000B65D2) and written nowhere else.
// PON_TEST: ret=double use=apc use=limits seeds=18432 dead=0xB913F-0xB919A
PON_FUNC(0x000B65AB) x87 SX2AnimPlayerCallback(u32 cmd, SX2APCAI* ai, f32* params) {
    s32 focusBonus = 0;     // never changed: the 0x52 message after a death is dead code (findings)
    s32 amount54;
    SX2APCGamePointers* gp;
    switch (cmd & 0xFF) {
    case 0x01: {
        // Held items follow their hold records on the skeleton's bone
        // matrices (params), blending from the previous record.
        const SX2APCMat4* bones = (const SX2APCMat4*)params;
        for (SX2APCActor* it = ai->m_actor->m_items; it != NULL; it = it->m_next) {
            SX2APCAIHeader* h = it->m_aiHeader;
            if (h->m_hold == NULL || (it->m_flags & 4))
                continue;
            s32 bone = SX2APC_Bone(ai, h->m_bone);
            if (!(h->m_blend == 1.0f)) {
                if (h->m_prevBone < 0) {
                    SX2APCAIHeader* h2 = it->m_aiHeader;
                    f32 num = h2->m_blend - h2->m_blendStart;
                    f32 den = 1.0f - h2->m_blendStart;
                    h2->m_blendStart = h2->m_blend;
                    SX2APCMat4 m = *(const SX2APCMat4*)it->m_aiHeader->m_hold;
                    f32 t = num / den;
                    Mat4_MulAffineAssign_0006899E(&m, &bones[bone]);
                    f32 s = 1.0f - t;
                    Vec3 pos;
                    pos.x = m.m[12] * t + s * it->m_placePos.x;
                    pos.y = m.m[13] * t + s * it->m_placePos.y;
                    pos.z = m.m[14] * t + s * it->m_placePos.z;
                    Quat qa, qb;
                    Quat_FromMat4_00067D16(&qa, (const SX2APCMat4*)it->m_matrix);
                    Quat_FromMat4_00067D16(&qb, &m);
                    Quat_Slerp_00057DBB(&qb, &qa, &qb, t);
                    Mat4_FromQuatTrans_000690D0((SX2APCMat4*)it->m_matrix, &qb, &pos);
                    continue;
                }
                s32 prev = SX2APC_Bone(ai, h->m_prevBone);
                if (h->m_prevHold != NULL) {
                    SX2APCMat4 a = *(const SX2APCMat4*)h->m_prevHold;
                    Mat4_MulAffineAssign_0006899E(&a, &bones[prev]);
                    SX2APCMat4 b = *(const SX2APCMat4*)it->m_aiHeader->m_hold;
                    Mat4_MulAffineAssign_0006899E(&b, &bones[bone]);
                    Vec3* pos = &it->m_placePos;
                    pos->x = a.m[12];
                    pos->y = a.m[13];
                    pos->z = a.m[14];
                    f32 s = 1.0f - it->m_aiHeader->m_blend;
                    pos->x = s * pos->x;
                    pos->y = s * pos->y;
                    pos->z = s * pos->z;
                    f32 w = it->m_aiHeader->m_blend;
                    pos->x = pos->x + w * b.m[12];
                    pos->y = w * b.m[13] + pos->y;
                    pos->z = w * b.m[14] + pos->z;
                    Quat qa, qb;
                    Quat_FromMat4_00067D16(&qa, &a);
                    Quat_FromMat4_00067D16(&qb, &b);
                    Quat_Slerp_00057DBB(&qb, &qa, &qb, it->m_aiHeader->m_blend);
                    SX2APCMat4 r, tmp;
                    Mat4_FromQuatTrans_000690D0(&r, &qb, pos);
                    Mat4_Assign_00056CDB((SX2APCMat4*)&it->m_aiHeader->m_pose,
                                         Mat4_MulRigidInverse_000684EB(&r, &tmp, &bones[bone]));
                    Mat4_Assign_00056CDB((SX2APCMat4*)it->m_matrix, &r);
                    continue;
                }
                RimTrace("weaponinterpolation went slightly wrong, but recovered\n");
            }
            it->m_aiHeader->m_pose = *it->m_aiHeader->m_hold;
            SX2APCMat4 tmp;
            Mat4_Assign_00056CDB((SX2APCMat4*)it->m_matrix,
                                 Mat4_MulAffine_00068757((const SX2APCMat4*)&it->m_aiHeader->m_pose, &tmp, &bones[bone]));
        }
        break;
    }
    case 0x05:
        if (g_apcGamePointers_002EEC54->m_time >= ai->m_878)
            return 1.0f;
        break;
    case 0x06: {
        // Is there something to pick up nearby?
        SX2APCActor* a = ai->m_actor;
        u8 any = 0;
        if (a != g_apcGamePointers_002EEC54->m_player) {
            u32 f = ai->m_5D8;
            if ((f & 0xD80000) || ((f & 0x260000) && ai->m_fightAI != NULL && ai->m_fightAI->m_75 == 0))
                any = 1;
        }
        Vec3 off;
        off.x = 0.0f;
        off.y = 0.0f;
        off.z = 0.0f;
        SX2APCActor* p = Actor_FindPickup_000B526E(a, 1, &off, 100.0f, NULL, any, 1);
        if (p == NULL)
            break;
        if (Actor_CanEquip_00049AD3(ai->m_actor, p, 0))
            return 1.0f;
        if (Actor_FindPickup_000B526E(ai->m_actor, 1, &off, 100.0f, NULL, 1, 1) != NULL)
            return 1.0f;
        break;
    }
    case 0x07: {
        // Pick up the nearest item.
        SX2APCActor* a = ai->m_actor;
        u8 anyWeapon = 1;
        u8 any = 0;
        if (a != g_apcGamePointers_002EEC54->m_player) {
            u32 f = ai->m_5D8;
            if (f & 0xD80000) {
                any = 1;
            } else if (f & 0x260000) {
                if (ai->m_fightAI != NULL && ai->m_fightAI->m_75 == 0)
                    any = 1;
                else
                    anyWeapon = 0;
            }
        }
        Vec3 off;
        off.x = 0.0f;
        off.y = 0.0f;
        off.z = 0.0f;
        SX2APCActor* p = Actor_FindPickup_000B526E(a, anyWeapon, &off, 150.0f, NULL, any, 1);
        if (p == NULL)
            break;
        u8 equip = 0;
        if (!Actor_CanEquip_00049AD3(ai->m_actor, p, 0)) {
            p = Actor_FindPickup_000B526E(ai->m_actor, 0, &off, 150.0f, NULL, 1, 1);
            if (p == NULL)
                break;
        } else {
            SX2APCActor* o = ai->m_actor;
            SX2APCActor* r = o->m_right;
            if (r != NULL) {
                equip = r->m_weaponFX->m_stats->m_pairable != 0;
                if (p->m_weaponFX == NULL || p->m_weaponFX->m_stats == NULL || p->m_weaponFX->m_stats->m_pairable == 0)
                    equip = 0;
                if (o != g_apcGamePointers_002EEC54->m_player && o->m_ai != NULL && o->m_ai->m_fightAI != NULL &&
                    o->m_ai->m_fightAI->m_75 == 0)
                    equip = 0;
            }
        }
        f32 r = Actor_PickUp_000B5B63(ai->m_actor, p, equip, 0, -1) != NULL ? 1.0f : 0.0f;
        return r;
    }
    case 0x08: {
        SX2APCFightAI* f = ai->m_fightAI;
        s8 d = (f->m_3B0 != 0 && !(f->m_3AC & 1)) ? f->m_91 : f->m_90;
        ai->m_878 = g_apcGamePointers_002EEC54->m_time + (f32)d;
        break;
    }
    case 0x09: {
        // Mark the weapon to drop (0x40000000); with two, the left's clip goes
        // into an empty right one first.
        u32 f = ai->m_5D8;
        if (!(f & 0xFE4000))
            break;
        SX2APCActor* it;
        if (f & 0x484000) {
            SX2APCActor* l = Actor_GetHeldLeft_000B4CF3(ai->m_actor);
            SX2APCActor* r = Actor_GetHeldRight_000B4D13(ai->m_actor);
            if (r != NULL && l->m_weaponFX->m_clip != 0 && r->m_weaponFX->m_clip == 0) {
                r->m_weaponFX->m_clip = l->m_weaponFX->m_clip;
                l->m_weaponFX->m_clip = 0;
            }
            it = l;
        } else {
            it = Actor_GetHeldRight_000B4D13(ai->m_actor);
        }
        __asm__("" : "+r"(it));     // tested although the clip move may have read through it
        if (it == NULL)
            break;
        if (it->m_header != NULL && it->m_header->m_category == 0x1E)
            break;
        it->m_flags |= 0x40000000;
        break;
    }
    case 0x0A: {
        SX2APCFightAI* f = ai->m_fightAI;
        if (f == NULL)
            break;
        u8 positive = ai->m_2B4 > 0.0f;
        x87 s = Cs_Stat_00021E6B(ai->m_actor->m_aiHeader, 0xB);
        x87 v = (s32)f->m_80;
        ai->m_2B4 = (f32)((v + v) * s);
        SX2APCAnimInst* an = ai->m_anim;
        f->m_430 |= an != NULL ? (s32)an->m_def->m_id : 0;
        SX2APCAI* t = ai->m_target;
        ai->m_fightAI->m_430 |=
            (t != NULL && t->m_anim != NULL) ? (u32)((s32)t->m_anim->m_def->m_id << 16) : 0;
        if (ai->m_actor->IsPlayer() && !positive && ai->m_2B4 > 0.0f)
            g_apcRimRunTime_0030F7B4.AddActorRim(0x70F03909, ai->m_actor, -1);
        break;
    }
    case 0x0B:
        // Debug flight: start it.
        if (g_apcDebugSettings_002EF594->m_314 == 4 && !(g_apcGamePointers_002EEC54->m_44E & 1)) {
            if (ai->m_actor->IsPlayer())
                g_apcGamePointers_002EEC54->m_44D |= 0x10;
            else
                g_apcGamePointers_002EEC54->m_44D |= 0x20;
            g_apcGamePointers_002EEC54->m_44D |= 8;
            g_apcGamePointers_002EEC54->m_player->m_aiHeader->m_B0 |= 0x8000;
            SX2APCCamera* cam = g_apcViewport_002EEC5C->m_cameras->FindCamera(10, 0, 20.0f);
            if (cam != NULL)
                cam->m_C0 = 0;
        }
        break;
    case 0x0C: {
        SX2APCAI* t = ai->m_668;
        if (t != NULL && t->m_264 == 0.0f)
            return 1.0f;
        break;
    }
    case 0x0E:
    case 0x43:
    case 0x44: {
        // Rounds in the clip of the right-hand item / held right / held left?
        SX2APCActor* it;
        if ((cmd & 0xFF) == 0x0E)
            it = ai->m_actor->m_right;
        else if ((cmd & 0xFF) == 0x43)
            it = Actor_HeldRight_000B5077(ai->m_actor);
        else
            it = Actor_HeldLeft_000B5059(ai->m_actor);
        if (it == NULL || it->m_weaponFX == NULL)
            break;
        if (it->m_weaponFX->m_clip != 0)
            return 1.0f;
        break;
    }
    case 0x0F:
        if (g_apcGamePointers_002EEC54->m_flags & 0x10)
            return 1.0f;
        break;
    case 0x11: {
        // Fire: the right-hand item's own handler for kept items (0x1E),
        // grenades (0x13) are thrown, else the hand whose turn it is fires
        // (twice for two 0x2D weapons).
        SX2APCActor* a = ai->m_actor;
        SX2APCActor* g = Actor_GetHeldRight_000B4D13(a);
        SX2APCActor* h = Actor_HeldRight_000B5077(a);
        if (g != NULL && g->m_header != NULL && g->m_header->m_category == 0x1E) {
            SX2APCItemFn fn = g->m_message;
            if (fn != NULL)
                fn(1, g, 0);
            break;
        }
        if (h != NULL && h->m_weaponFX->m_12C != 0)
            break;
        if (g != NULL && g->m_header->m_category == 0x13) {
            SX2APCActor* pl = g_apcGamePointers_002EEC54->m_player;
            if (a == pl && (pl->m_4C8 & 8)) {
                if (g->m_header->m_type == 0xB0)
                    break;
                Actor_PlayAction_000AC5A0(a, 0x65B, 0);
            } else if (g->m_header->m_type != 0xB0) {
                Actor_PlayAction_000AC5A0(a, 0x65B, 0);
            } else {
                Actor_PlayAction_000AC5A0(a, 0x1396, 0);
            }
            break;
        }
        if (!(ai->m_5D8 & 0xE0000))
            break;
        u32 anim = ai->ActiveAnimFlags();
        SX2APCActor* r = Actor_HeldRight_000B5077(ai->m_actor);
        SX2APCActor* l = Actor_HeldLeft_000B5059(ai->m_actor);
        u8 twice = 0;
        if (r != NULL && l != NULL && r->m_header->m_type == 0x2D && l->m_header->m_type == 0x2D)
            twice = 1;
        for (;;) {
            if (l == NULL || l->m_header == NULL || l->m_header->m_category == 1) {
                ai->m_actor->m_fireLeft = 0;
            } else {
                u8* fl = &ai->m_actor->m_fireLeft;
                *fl = *fl != 0;
                if (l->m_flags & 0x2000000)
                    ai->m_actor->m_fireLeft = 0;
                if (r->m_flags & 0x2000000)
                    ai->m_actor->m_fireLeft = 1;
            }
            __asm__("" : "+r"(r));  // tested below although read through above
            SX2APCActor* o = ai->m_actor;
            u8 fired = 0;
            if (o->m_fireLeft == 0) {
                if (r != NULL && r->m_message != NULL &&
                    (!(anim & 8) || (r->m_weaponFX->m_10 > 0.0f && r->m_weaponFX->m_clip > 0))) {
                    ai->m_24C = 0.0f;
                    if (o->m_lastShotFrame != g_apcGamePointers_002EEC54->m_frame) {
                        r->m_message(1, r, 0);
                        ai->m_actor->m_fireLeft = 1;
                        fired = 1;
                    }
                }
            } else if ((ai->m_5D8 & 0x80000) && !(anim & 0x10) && l != NULL && l->m_message != NULL &&
                       (!(anim & 4) || (l->m_weaponFX->m_10 > 0.0f && l->m_weaponFX->m_clip > 0))) {
                ai->m_24C = 0.0f;
                if (o->m_lastShotFrame != g_apcGamePointers_002EEC54->m_frame) {
                    l->m_message(1, l, 0);
                    ai->m_actor->m_fireLeft = 0;
                    fired = 1;
                }
            }
            if (fired) {
                ai->m_actor->m_lastShotFrame = g_apcGamePointers_002EEC54->m_frame;
                SX2APCActor* b = ai->m_actor;
                s32 n = b->m_488;
                if (!((f32)n >= g_apcFrameRate_002EECB4 * 5.0f)) {
                    b->m_47C = 1;
                    ai->m_actor->m_484 = 1;
                } else {
                    b->m_48C = b->m_480 - n;
                    ai->m_actor->m_480 = 0;
                }
                ai->m_actor->m_488 = 0;
            }
            if (!twice)
                break;
            ai->m_actor->m_lastShotFrame--;
            twice = 0;
        }
        break;
    }
    case 0x12: {
        // Stop firing.
        u32 f = ai->m_5D8;
        if (!(f & 0xE0000))
            break;
        if ((f & 0x80000) && !(ai->ActiveAnimFlags() & 0x14)) {
            SX2APCActor* l = Actor_HeldLeft_000B5059(ai->m_actor);
            if (l != NULL && l->m_message != NULL)
                l->m_message(3, l, 0);
        }
        if (ai->ActiveAnimFlags() & 0x18)
            break;
        SX2APCActor* r = Actor_HeldRight_000B5077(ai->m_actor);
        if (r != NULL && r->m_message != NULL)
            r->m_message(3, r, 0);
        break;
    }
    case 0x13: {
        SX2APCAIHeader* h = ai->m_actor->m_aiHeader;
        if (h != NULL)
            h->m_B4 |= 1;
        break;
    }
    case 0x14: {
        SX2APCAIHeader* h = ai->m_actor->m_aiHeader;
        if (h != NULL)
            h->m_B4 |= 2;
        break;
    }
    case 0x15: {
        SX2APCAIHeader* h = ai->m_actor->m_aiHeader;
        if (h != NULL && (h->m_B4 & 0x10000))
            return 1.0f;
        break;
    }
    case 0x18:
        if (ai->m_actor->m_focus >= 1.0f)
            return 1.0f;
        break;
    case 0x1D:
        // View fade (params: two floats and the frames; NULL resets it).
        if (ai == NULL ||
            (ai->m_actor == g_apcViewport_002EEC5C->m_viewActor && !(ai->m_5D4 & 0x400000))) {
            if (params == NULL)
                Render_ResetViewFade_000A7220(1);
            else
                Render_ClearViewFade_000A71CD(params[0], params[1], *(s32*)&params[2]);
        }
        break;
    case 0x54:
        // Hurt without the rumble (the amount copied).
        amount54 = *(s32*)params;
        params = (f32*)&amount54;
        goto hurt;
    case 0x1E: {
        // Hurt by params[0] (< 0: revive).
        gp = g_apcGamePointers_002EEC54;
        SX2APCActor* pl = gp->m_player;
        if ((ai->m_actor != pl || *(s32*)params < 0 || (ai->m_5D4 & 0x200)) &&
            g_apcDebugSettings_002EF594->m_314 == 3 && ai->m_actor != pl && *(s32*)params >= 0 &&
            !(ai->m_5D4 & 0x200)) {
            s32 n = *(s32*)params;
            f32 s = (f32)n * 0.02f;
            if (0.6f > s)
                s = 0.6f;
            if (s > 0.8f)
                s = 0.8f;
            s32 frames = (s32)((u32)n + (u32)n);    // wraps like the original's lea
            if (frames < 0x28)
                frames = 0x28;
            if (frames > 0x3C)
                frames = 0x3C;
            if (n == 0) {
                s = 1.0f;
                frames = 0x3C;
            }
            Ss_Rumble2_0002BC76(5, s, frames, 1, 1);
        }
    }
    hurt: {
        gp = g_apcGamePointers_002EEC54;
        SX2APCActor* pl = gp->m_player;
        if (ai->m_actor == pl) {
            if (g_apcDebugSettings_002EF594->m_B0 != 0 && *(s32*)params != 0)
                return 1.0f;
            if (g_apcPlayer_002CF220->IsFlag94Set(0x2E))
                return 1.0f;
        }
        gp = g_apcGamePointers_002EEC54;
        if ((gp->m_flags & 0x10) || (ai->m_actor == gp->m_player && (gp->m_player->m_aiHeader->m_B0 & 0x8000))) {
            if (ai->m_actor == gp->m_player)
                return 1.0f;
            if (gp->m_player->IsCloseAlly(ai->m_actor))
                return 1.0f;
        }
        if (g_apcDebugSettings_002EF594->m_D4 == 0 && !(ai->m_actor->m_flags & 0x40) &&
            (g_apcDebugSettings_002EF594->m_2C8 == 0 ||
             !g_apcGamePointers_002EEC54->m_player->IsCloseAlly(ai->m_actor))) {
            ai->m_actor->Hurt((f32) * (s32*)params);
            SX2APCAnimInst* an = ai->m_anim;
            ai->m_hitAnim = an != NULL ? an->m_def->m_id : 0;
            ai->m_hitFrame = an != NULL ? (s32)an->m_frame : 0;
        }
        SX2APCActor* a = ai->m_actor;
        if (a->m_health > (f32)a->m_ai->m_fightAI->m_28)
            a->ResetHealth();
        __asm__("" : "+r"(params));     // tested although read through above
        if (params != NULL && *(s32*)params < 0) {
            if (!(ai->m_actor->m_health > 0.0f))
                break;
            ai->m_5D4 &= 0xFFBFFDFF;
            ai->m_actor->m_flags &= ~0x10u;
            break;
        }
        f32* health = &ai->m_actor->m_health;
        if (!(0.0f >= *health))
            break;
        *health = 0.0f;
        if (ai->m_5D4 & 0x400000)
            break;
        SX2APCActor* d = ai->m_actor;
        SX2APCAIHeader* h = d->m_aiHeader;
        if (h != NULL && h->m_attacker != NULL)
            g_apcPlayer_002CF220->HandleCharacterDeath(d, h->m_attacker, *(s32*)params);
    }
    case 0x64: {
        // Die.
        gp = g_apcGamePointers_002EEC54;
        if (g_apcDebugSettings_002EF594->m_D4 != 0 && ai->m_actor != gp->m_player)
            break;
        SX2APCActor* pl = gp->m_player;
        if (pl != NULL && pl == ai->m_actor && g_apcPlayer_002CF220->IsFlag98Set(0x24)) {
            g_apcPlayer_002CF220->ClearFlag98(0x24);
            ai->StartAction(0x4045, -1, 1, 0);
            ai->m_actor->ResetHealth();
            ai->m_actor->RefillFocus();
            break;
        }
        ai->m_actor->m_health = 0.0f;
        if (focusBonus != 0) {
            if (focusBonus > 0x9C4)
                focusBonus = 0x9C4;
            if (focusBonus < 0x3E8)
                focusBonus = 0x3E8;
            s32 key = ai->m_actor->m_header->m_soundKey & 0xFF;
            if (key != 6 && key != 0) {
                SX2APCAI* k = ai->m_chainParent != NULL ? ai->m_chainParent : ai->m_650;
                if (k != NULL)
                    SX2AnimPlayerCallback(0x52, k, (f32*)&focusBonus);
            }
        }
        SX2APCAIHeader* h = ai->m_actor->m_aiHeader;
        if (h == NULL || !(h->m_2D8 & 0x2000)) {
            ai->m_5D4 |= 0x400000;
            if (ai->m_actor->IsPlayer()) {
                if (g_apcPlayer_002CF220->m_7A != 0)
                    g_apcRimRunTime_0030F7B4.AddActorRim((s32)0xEB7DB6A8, ai->m_actor, -1);
            } else {
                SX2APCActor* d = ai->m_actor;
                g_apcRimRunTime_0030F7B4.AddActorRim(d->m_header->m_type == 0x5C ? (s32)0x9A120FCC : (s32)0x8DA63A35,
                                                     d, -1);
            }
            AI_ClearPlayerMark_00086B0C(ai->m_actor);
        }
        if (g_apcDebugSettings_002EF594->m_314 != 3 && ai->m_actor == g_apcGamePointers_002EEC54->m_player) {
            struct {
                f32 a, b;
                s32 frames;
            } fade;
            fade.a = 0.99f;
            fade.b = 1.2f;
            fade.frames = 0x28;
            ai->m_message(0x1D, NULL, (f32*)&fade);
        }
        if (ai->m_actor->m_aiHeader == NULL)
            break;
        for (SX2APCActor* k = g_apcGamePointers_002EEC54->m_actors; k != NULL; k = k->m_next) {
            if (k->m_id == ai->m_hitBy) {
                g_apcPlayer_002CF220->HandleCharacterDeath(ai->m_actor, k, (s32)ai->m_hitDamage);
                break;
            }
        }
        break;
    }
    case 0x1F:
        return ai->m_actor->m_health;
    case 0x23: {
        u32 f = ai->m_5D8;
        if (!(f & 0xFE4000))
            break;
        if (f & 0x484000)
            Actor_DropLock_000B500B(Actor_HeldLeft_000B5059(ai->m_actor));
        SX2APCActor* r = Actor_HeldRight_000B5077(ai->m_actor);
        if (r != NULL)
            Actor_DropLock_000B500B(r);
        Actor_UpdateWeaponFlags_000B5780(ai->m_actor);
        return 1.0f;
    }
    case 0x24: {
        if (ai->m_5D8 & 0xFE4000)
            break;
        SX2APCActor* a = ai->m_actor;
        SX2APCActor* r = Actor_HeldRightGone_000B50AF(a);
        if (r != NULL) {
            s32 c = r->m_header->m_category;
            if (c == 0x11 || c == 0xD || c == 0x17 || c == 0x18 || c == 0x19) {
                Actor_SetHoldRecord_000B4D33(a, r, -1);
                Actor_ResetHoldPose_000B4F79(r);
                SX2APCActor* a2 = ai->m_actor;
                SX2APCActor* l = Actor_HeldLeftGone_000B5095(a2);
                if (l != NULL) {
                    s32 c2 = l->m_header->m_category;
                    if (c2 == 0xD || c2 == 0x17 || c2 == 1 || l->m_weaponFX->m_stats->m_pairable != 0) {
                        Actor_SetHoldRecord_000B4D33(a2, l, -1);
                        Actor_ResetHoldPose_000B4F79(l);
                    }
                }
            }
        }
        Actor_UpdateWeaponFlags_000B5780(ai->m_actor);
        break;
    }
    case 0x25:
        if (ai->m_actor->IsPlayer())
            ai->m_actor->UseFocus(18.0f);
        break;
    case 0x26: {
        // Heading to the target relative to the AI's (degrees, -180..180).
        if (((ai->m_5D4 & 4) || (g_apcGamePointers_002EEC54->m_44E & 1)) && ai->m_target != NULL) {
            Vec3 t = ai->m_target->m_pos;
            f32 dx = (f32)((x87)t.x - (x87)ai->m_pos.x);
            f32 dz = 0.0f - (t.z - ai->m_pos.z);
            f32 a = (f32) - (Atan2_00027528(dx, dz) * (x87)57.2957763671875f);
            a = (f32)((x87)a - Mat4_HeadingXDegrees_000680A4(ai->m_matrix));
            while (a > 180.0f)
                a -= 360.0f;
            while (-180.0f > a)
                a += 360.0f;
            return -(x87)a;
        }
        SX2APCActor* o = ai->m_actor;
        SX2APCAIHeader* h = o->m_aiHeader;
        if (h == NULL)
            break;
        Vec2 f;
        x87 hd = Actor_FlatFacing_00022DA9(&f, o)->HeadingDegreesUnit();
        return AngleWrap180_00017DEF((f32)((x87)h->m_heading - hd));
    }
    case 0x27: {
        // The point the AI moves to (a pointer).
        SX2APCActor* o = ai->m_actor;
        SX2APCAIHeader* h = o->m_aiHeader;
        const void* r = NULL;
        if (h != NULL) {
            if (h->m_brain == NULL)
                break;
            s32 st = h->m_90 != 0 ? h->m_90 : h->m_94;
            if (st == 5 && (g_apcGamePointers_002EEC54->m_6AC != 0 || (h->m_B0 & 0x8000)))
                break;
            if ((!o->IsPlayer() || (ai->m_actor->m_aiHeader->m_B0 & 0x8000)) && h->m_90 == 0 && h->m_94 == 0) {
                u8* q = ai->m_actor->m_3E0;
                if (q != NULL)
                    r = q + 0xC;
                else if (ai->m_target != NULL)
                    r = &ai->m_target->m_points[1];
                else
                    r = &h->m_7C;
            } else {
                r = &h->m_7C;
            }
        }
        return SX2APC_PointerResult(r);
    }
    case 0x28: {
        // Inside a trigger with id params[0] by test params[1]?
        ai->m_hitTrigger = NULL;
        ai->m_2A8 = 10000.0f;
        ai->m_2B0 = 10000.0f;
        if (!(ai->m_5D8 & 0x2000000))
            break;
        SX2APCZone* z = ai->m_actor->m_zone;
        if (!Ms_TestBit_00023ECE(z, *(s32*)params))
            break;
        SX2APCTrigger* t = z->m_triggers;
        for (s32 i = 0; i < ai->m_actor->m_zone->m_triggerCount; i++, t++) {
            if (t->m_flags & 0x40000000)
                break;
            if ((t->m_flags & 0xC0240) != 0x40040 || t->m_id != *(s32*)params)
                continue;
            if (SX2APC_TriggerTest(ai, t, *(s32*)&params[1])) {
                ai->m_hitTrigger = t;
                return 1.0f;
            }
        }
        break;
    }
    case 0x2A: {
        // Find the trigger with id params[0] (also under grouping triggers).
        s32 id = *(s32*)params;
        SX2APCZone* z = ai->m_actor->m_zone;
        SX2APCTrigger* t = NULL;
        if (Ms_TestBit_00023ECE(z, id)) {
            t = z->m_triggers;
            s32 n = z->m_triggerCount;
            s32 i;
            for (i = 0; i < n; i++, t++) {
                if (t->m_flags & 0x40000000) {
                    t = NULL;
                    break;
                }
                if ((t->m_flags & 0xC0240) == 0x40040 && t->m_id != 0) {
                    if (t->m_id == id)
                        break;
                    s32 j;
                    for (j = 0; j < t->m_subCount; j++) {
                        if (t->m_sub[j]->m_id == id)
                            break;
                    }
                    if (j < t->m_subCount) {
                        t = t->m_sub[j];
                        break;
                    }
                }
            }
            if (i == n)
                t = NULL;
        }
        ai->m_trigger = t;
        break;
    }
    case 0x2C: {
        if (ai->ActiveAnimFlags() & 0x1C)
            break;
        SX2APCActor* it = Actor_Get424_000B4D03(ai->m_actor);
        if (it != NULL && it->m_weaponFX->m_clip > 0)
            return 1.0f;
        break;
    }
    case 0x2D:
        ai->m_actor->m_flags |= 0x10000000;
        break;
    case 0x2E:
        return ai->m_298;
    case 0x2F:
        ai->m_298 = 0.0f;
        return 1.0f;
    case 0x30:
    case 0xE2:
    case 0xE3: {
        // Would the move params[0] kill the AI's chain member / target?
        SX2APCAI* t = (cmd & 0xFF) == 0x30 ? ai->m_chainNext : (cmd & 0xFF) == 0xE2 ? ai->m_668 : ai->m_664;
        s32 move = *(s32*)params;
        if (t == NULL || t->m_fightAI == NULL || (t->m_5D4 & 0x400000))
            return 1.0f;
        if (0.0f >= t->m_actor->m_health)
            return 1.0f;
        f32 v = 0.0f, b2 = 0.0f, b3 = 0.0f;
        u8 pl = ai->m_actor->IsPlayer();
        ai->m_fightAI->GetMoveParams(move, &v, &b2, &b3, pl);
        if (0.0f < t->m_actor->m_health - v)
            break;
        return 1.0f;
    }
    case 0x31: {
        SX2APCActor* r = Actor_HeldRight_000B5077(ai->m_actor);
        if (r != NULL && r->m_message != NULL)
            (void)(r->m_message(2, r, 0) == 0.0f);
        break;
    }
    case 0x32:
        if (ai->ActiveAnimFlags() & 0x1C)
            break;
        Actor_PlayAction_000AC5A0(ai->m_actor, 0x65B, 0);
        return 1.0f;
    case 0x33:
    case 0x34: {
        SX2APCActor* it = (cmd & 0xFF) == 0x33 ? ai->m_actor->m_right : ai->m_actor->m_left;
        if (it != NULL)
            it->m_weaponFX->m_10 = (f32) * (s32*)params;
        break;
    }
    case 0x35:
        if (!ai->m_actor->IsPlayer())
            return 1.0f;
        if (1.0f > ai->m_actor->m_focus)
            break;
        return 1.0f;
    case 0x36: {
        // Ready to reload?
        SX2APCActor* o = ai->m_actor;
        SX2APCAIHeader* h = o->m_aiHeader;
        if (h != NULL && (h->m_D8 & 0x32) && 500.0f > h->m_238)
            return 1.0f;
        __asm__("" : "+r"(h));
        if (h->m_target == NULL)
            break;
        SX2APCActor* t = o->m_aiHeader->m_target;
        if (240.0f > t->m_time - t->m_lastPickUp)
            return 1.0f;
        break;
    }
    case 0x3F: {
        SX2APCAI* t = ai->m_668;
        if (t == NULL || t == (SX2APCAI*)-1)
            break;
        if (t->m_actor->m_health <= 0.0f)
            return 1.0f;
        break;
    }
    case 0x40:
    case 0x41: {
        SX2APCAI* t = (cmd & 0xFF) == 0x40 ? ai->m_668 : ai->m_664;
        if (t == NULL || t == (SX2APCAI*)-1)
            return 100.0f;
        return t->m_actor->m_health;
    }
    case 0x42: {
        SX2APCActor* l = Actor_HeldLeft_000B5059(ai->m_actor);
        if (l != NULL && l->m_message != NULL)
            (void)(l->m_message(2, l, 0) == 0.0f);
        break;
    }
    case 0x47: {
        // Push background objects: from body point params[0] plus params[1..3]
        // (AI space) along params[5..7].
        Vec3 a = *(Vec3*)&params[1];
        const f32* m = ai->m_matrix;
        Vec3 pa, pd;
        pa.x = (m[4] * a.y + m[8] * a.z) + a.x * m[0];
        pa.y = (m[5] * a.y + m[9] * a.z) + m[1] * a.x;
        pa.z = (m[6] * a.y + m[10] * a.z) + m[2] * a.x;
        Vec3 d = *(Vec3*)&params[5];
        pd.x = (m[4] * d.y + m[8] * d.z) + d.x * m[0];
        pd.y = (m[5] * d.y + m[9] * d.z) + m[1] * d.x;
        pd.z = (m[6] * d.y + m[10] * d.z) + m[2] * d.x;
        const Vec3* bp = &ai->m_points[*(s32*)params];
        pa.x = pa.x + bp->x;
        pa.y = bp->y + pa.y;
        pa.z = bp->z + pa.z;
        Physics_BGImpulse_000C3740(g_apcGamePointers_002EEC54, ai->m_actor, params[4], 40.0f, &pa, 2.5f, &pd, 1, 0);
        return 1.0f;
    }
    case 0x4D:
        return (x87)ai->m_actor->m_health * 100.0f / ai->m_actor->m_header->m_maxHealth;
    case 0x4E: {
        // Particle effect params[1] at the AI's hardpoint params[0].
        s32 type = *(s32*)&params[1];
        if (g_apcDebugSettings_002EF594->m_2DC == 0 || type == -1)
            break;
        s32 hp = *(s32*)&params[0];
        s32 flags = *(s32*)&params[2];
        Mat4 m;
        if (!ai->GetHardpointMatrix(hp, &m, 0))
            return 1.0f;
        const Mat4* use = NULL;
        u32 mode = 0x40000000;
        if (!(flags & 0x200)) {
            mode = 0x48000000;
            use = &m;
        }
        SX2APCEmitter* e = g_apcEmitterCreate_002EF3E0(type, (const Vec3*)&m.m[12], 0, 0, use, mode,
                                                       ai->m_actor->m_zone, NULL);
        if (e != NULL) {
            e->m_owner = ai->m_actor;
            e->m_hardpoint = (s16)hp;
            e->m_1A8 = (s16)flags;
        }
        return 1.0f;
    }
    case 0x50: {
        // Ripple: size params[0], times / heights params[1..4].
        x87 size = *(s32*)params;
        Vec3 p = ai->m_pos;
        g_apcViewport_002EEC5C->m_postFX->m_ripple.StartWorld(&p, NULL, (f32)size, (f32)size,
                                                              (f32) * (s32*)&params[1], (f32) * (s32*)&params[3],
                                                              (f32) * (s32*)&params[2], (f32) * (s32*)&params[4]);
        break;
    }
    case 0x51:
        if (!(ai->m_actor->m_header->m_flags & 8))
            return 1.0f;
        break;
    case 0x52:
        ai->m_actor->AddFocus((f32) * (s32*)params * 0.01f);
        break;
    case 0x55:
    case 0x5B:
    case 0x5D: {
        // Take the item of the chain member (0x5D: parent) into the AI's hands.
        SX2APCAI* t = (cmd & 0xFF) == 0x5D ? ai->m_chainParent : ai->m_chainNext;
        if (t == NULL || !(t->m_5D8 & 0xFE4000))
            break;
        if (ai->m_5D8 & 0xFE4000)
            ai->m_message(0x23, ai, NULL);
        u8 left = 0;
        SX2APCActor* it;
        if (t->m_5D8 & 0x480000) {
            left = 1;
            it = Actor_GetHeldLeft_000B4CF3(t->m_actor);
        } else {
            it = Actor_GetHeldRight_000B4D13(t->m_actor);
        }
        ((SX2APCInventory*)t->m_actor->m_inventory)->RemoveItem(t->m_actor, it, 1, 0, 0);
        SX2APCActor* o = t->m_actor;
        Actor_Holster_000B58D2(o, it == o->m_left);
        if (it == NULL)
            break;
        Actor_Holster_000B58D2(t->m_actor, left);
        Actor_PickUp_000B5B63(ai->m_actor, it, 1, 1, *(s32*)params);
        return 1.0f;
    }
    case 0x56: {
        // Hold the right-hand weapon by kind params[1] (< 0: by category),
        // blending in from params[2].
        SX2APCActor* r = ai->m_actor->m_right;
        if (r == NULL)
            break;
        s32 kind = *(s32*)&params[1];
        if (kind < 0) {
            s32 c = r->m_header->m_category;
            if (c == 0x13)
                break;
            switch (c) {
            case 0xD:
                kind = 0;
                break;
            case 0x11: {
                SX2APCActor* l = ai->m_actor->m_left;
                kind = 0;
                if (l == NULL || l->m_weaponFX->m_stats->m_pairable == 0)
                    kind = 4;
                break;
            }
            case 0x17:
                kind = 1;
                break;
            case 0x18:
                kind = 2;
                break;
            case 0x19:
                kind = 3;
                break;
            }
        }
        f32 start = params[2];
        SX2APCAIHeader* h = r->m_aiHeader;
        h->m_prevBone = h->m_bone;
        r->m_aiHeader->m_prevHold = r->m_aiHeader->m_hold;
        h = r->m_aiHeader;
        ai->FindKeyedRecord(ai->m_holdRow, &h->m_hold, &h->m_bone, kind);
        r->m_aiHeader->m_blendStart = 0.0f;
        r->m_aiHeader->m_blend = 0.0f;
        r->m_aiHeader->m_50 = start;
        break;
    }
    case 0x57:
        return g_apcPlayer_002CF220->m_78 != 0 ? 1.0f : 0.0f;
    case 0x5E:
        if (ai->m_actor->m_aiHeader->m_2D4 & 0x40000)
            return 1.0f;
        break;
    case 0x63:
        if (g_apcDebugSettings_002EF594->m_314 == 4 && (g_apcGamePointers_002EEC54->m_44E & 1))
            return 1.0f;
        break;
    case 0x67: {
        // Hit chain member (cmd >> 8) & 0xF with move params[0], scale params[1].
        SX2APCAI* m = ai->m_chainNext;
        s32 n = ((s32)cmd >> 8) & 0xF;
        if (m == NULL)
            break;
        while (n != 0) {
            m = m->m_chainNext;
            n--;
            if (m == NULL)
                break;
        }
        if (m == NULL)
            break;
        s32 move = *(s32*)params;
        s32 kind = -1;
        f32 dmg = (f32)m->TakeHit((f32)ai->MoveDamage(move, params[1], &kind), ai, move);
        if (m->m_fightAI != NULL)
            m->m_fightAI->AdaptToDamage(kind);
        m->m_86C = 0.0f;
        m->m_hitMove = move;
        m->m_hitDamage = dmg;
        m->m_hitBy = ai->m_actor != NULL ? ai->m_actor->m_id : -1;
        SX2APCAIHeader* h = m->m_actor->m_aiHeader;
        if (h != NULL)
            h->OnHurt(ai->m_actor, (s32)dmg, 1);
        break;
    }
    case 0x71: {
        // Find a target near hardpoint params[0] (query from params[1..10]).
        f32 range = params[1];
        f32 q10 = params[2], q14 = params[3], q18 = params[4], q1C = params[5], q20 = params[6];
        s32 q00 = *(s32*)&params[7], q02 = *(s32*)&params[8], q28 = *(s32*)&params[9], q24 = *(s32*)&params[10];
        Vec3 hp;
        if (!ai->GetHardpointPos(*(s32*)params, &hp, 0))
            break;
        Vec3 pos = ai->m_pos;
        hp.x = hp.x - pos.x;
        hp.y = 0.0f;
        hp.z = hp.z - pos.z;
        x87 len = Vec3_Length_00019E36(&hp);
        f32 lenSq = (f32)(len * len);
        Vec3_Normalize_00056D17(&hp);
        Vec3 fw = *(Vec3*)&ai->m_matrix[8];
        fw.y = 0.0f;
        Vec3_Normalize_00056D17(&fw);
        f32 angle = (f32)Vec3_AngleXZDegrees_00068D46(&fw, &hp);
        if (angle > 0.0f)
            angle = angle - 180.0f;
        else if (0.0f > angle)
            angle = angle + 180.0f;
        SX2APCTargetQuery q;
        q.m_00 = (s16)q00;
        q.m_02 = (s16)q02;
        q.m_04 = 0.0f;
        q.m_rangeSq = range * range + lenSq;
        q.m_angle = 0.0f - angle;
        q.m_10 = q10;
        q.m_14 = q14;
        q.m_18 = q18;
        q.m_1C = q1C;
        q.m_20 = q20;
        q.m_24 = q24;
        q.m_28 = q28;
        SX2APCAI* t = ai->FindTarget(&q, NULL);
        ai->m_664 = t;
        if (t != NULL) {
            ai->m_5D8 |= 0x200;
            ai->m_target = t;
            return 1.0f;
        }
        ai->m_5D8 &= ~0x200u;
        break;
    }
    case 0x73: {
        // Enough focus for the player's power?
        if (!ai->m_actor->IsPlayer())
            return 1.0f;
        f32 cost;
        if (g_apcPlayer_002CF220->IsFlag98Set(0xE)) {
            cost = 50.0f;
        } else {
            if (!g_apcPlayer_002CF220->IsFlag98Set(0xD))
                return 1.0f;
            cost = 30.0f;
        }
        if (cost >= ai->m_actor->m_focus)
            break;
        return 1.0f;
    }
    case 0x7E:
    case 0x7F:
    case 0x80: {
        s32 v = (cmd & 0xFF) - 0x7D;
        s32* p = &ai->m_actor->m_aiHeader->m_32C;
        if (*p < v)
            *p = v;
        return 1.0f;
    }
    case 0x81:
    case 0x82:
    case 0x83:
    case 0x84:
    case 0x85: {
        // Is the right-hand item of category ...?
        static const s32 s_categories[5] = {0x18, 0xD, 0x11, 0x19, 0x17};
        if (ai->m_5D8 & 0xFE4000)
            break;
        SX2APCActor* it = ai->m_actor->m_right;
        if (it != NULL && it->m_header->m_category == s_categories[(cmd & 0xFF) - 0x81])
            return 1.0f;
        break;
    }
    case 0x86: {
        if (ai->m_5D8 & 0xFE4000)
            break;
        SX2APCActor* it = ai->m_actor->m_left;
        if (it == NULL)
            break;
        if (it->m_header->m_category == 0xD)
            return 1.0f;
        if (it->m_weaponFX->m_stats->m_pairable != 0)
            return 1.0f;
        break;
    }
    case 0x87: {
        if (ai->m_5D8 & 0xFE4000)
            break;
        SX2APCActor* it = ai->m_actor->m_left;
        if (it != NULL && it->m_header->m_category == 0x17)
            return 1.0f;
        break;
    }
    case 0x8B: {
        s32 s = AI_CorridorSlot_00085205(ai->m_actor);
        AI_SetCorridorSlot_0008574C(ai->m_actor->m_aiHeader, s == 0 ? 3 : s - 1);
        break;
    }
    case 0x8C:
        AI_SetCorridorSlot_0008574C(ai->m_actor->m_aiHeader, (AI_CorridorSlot_00085205(ai->m_actor) + 1) % 4);
        break;
    case 0x91: {
        // The point the AI looks at (a pointer).
        if ((ai->m_5D4 & 4) && ai->m_target != NULL)
            return SX2APC_PointerResult(&ai->m_target->m_pos);
        SX2APCActor* o = ai->m_actor;
        SX2APCAIHeader* h = o->m_aiHeader;
        const void* r = NULL;
        if (h != NULL) {
            if (o->m_header->m_flags & 0x20)
                r = &h->m_334;
            else if (o->m_3E0 != NULL)
                r = o->m_3E0 + 0xC;
            else
                r = &h->m_1C0;
        }
        return SX2APC_PointerResult(r);
    }
    case 0x94:
        if (ai->m_actor != g_apcGamePointers_002EEC54->m_player)
            return 1.0f;
        return (x87)(s32)g_apcPlayer_002CF220->IsFlag98Set((cmd >> 8) & 0xFF);
    case 0x95: {
        // Become a ragdoll.
        if (!(ai->m_5D4 & 0x400000) || !(ai->m_5F8 & 4) || ai->m_actor->m_controller->m_40 != NULL)
            break;
        if (ai->m_chainParent != NULL)
            ai->m_chainParent->Unchain();
        if (ai->m_chainNext != NULL)
            ai->Unchain();
        SX2APCActor* a = ai->m_actor;
        if (a->m_header->m_model->m_model == NULL) {
            a->m_94 = -1;
            break;
        }
        ai->m_250 = 0;
        ((SX2APCPhysics*)g_apcGamePointers_002EEC54->m_collisionWorld)->CreateRagdoll(a);
        break;
    }
    case 0x97: {
        ai->m_actor->m_aiHeader->m_A8 = 8;
        f32* p = &ai->m_248;
        if (*p != -0.1f)
            *p = -0.1f;
        break;
    }
    case 0x9A:
    case 0x9B: {
        SX2APCActor* it = (cmd & 0xFF) == 0x9A ? ai->m_actor->m_right : ai->m_actor->m_left;
        if (it != NULL)
            it->m_flags |= 0x2000000;
        break;
    }
    case 0x9C: {
        SX2APCActor** a = &ai->m_actor;
        if ((*a)->m_right == NULL)
            break;
        (*a)->m_right->m_flags |= 0x10000000;
        (*a)->m_right->m_490 = *(s32*)params;
        break;
    }
    case 0x9D: {
        SX2APCActor** a = &ai->m_actor;
        if ((*a)->m_left == NULL)
            break;
        (*a)->m_left->m_flags |= 0x10000000;
        (*a)->m_left->m_490 = *(s32*)params;
        break;
    }
    case 0xA4: {
        SX2APCActor* a = ai->m_actor;
        if (a->m_floorMaterial != NULL && (a->m_4C0 & 0x40))
            return 1.0f;
        break;
    }
    case 0xB8:
    case 0xB9: {
        // Heading of the floor slope (0xB9) / turn towards it plus params[0] (0xB8).
        SX2APCActor* a = ai->m_actor;
        if (a->m_floorMaterial == NULL || !(a->m_4C0 & 0x40))
            break;
        Vec3 n = a->m_floorNormal;
        n.y = 0.0f;
        Vec3_Normalize_00056D17(&n);
        x87 t = Vec3_AngleXZDegrees_00068D46(&n, (const Vec3*)&ai->m_matrix[8]) - 180.0f;
        f32 h = (f32)t;
        if ((cmd & 0xFF) == 0xB9) {
            if ((x87)-180.0f > t)
                h = h + 360.0f;
            return h;
        }
        h = h + params[0];
        while (-180.0f > h)
            h += 360.0f;
        while (h > 180.0f)
            h -= 360.0f;
        ai->TurnDegrees(h * 0.1f);
        break;
    }
    case 0xBC:
    case 0xBD:
    case 0xBE:
    case 0xBF:
    case 0xC0:
    case 0xC1:
    case 0xC2:
    case 0xC3:
        ai->m_actor->m_aiHeader->m_A8 = (cmd & 0xFF) - 0xB3;
        break;
    case 0xCD:
        g_apcPlayer_002CF220->m_08 = (cmd >> 8) & 0xFF;
        break;
    case 0xD6:
        ai->m_actor->m_aiHeader->TryMelee(NULL);
        return 1.0f;
    case 0xD7:
        ai->m_actor->m_aiHeader->EnterMelee(NULL);
        return 1.0f;
    case 0xD8:
        if (ai->m_5D8 & 0xFE4000)
            ai->m_actor->m_flags |= 0x10000000;
        break;
    case 0xDD:
        if (*(s32*)params == ai->m_actor->m_aiHeader->PathNodeId())
            return 1.0f;
        break;
    case 0xDE:
        ai->m_1FC = ai->m_actor->m_aiHeader->m_25C;
        return 1.0f;
    case 0xDF:
        if (ai->m_actor->m_aiHeader->NextPathNode())
            return 1.0f;
        break;
    case 0xE0: {
        // Take a hit with move params[0] (scale params[1]) from the chain.
        s32 move = *(s32*)params;
        f32 scale = params[1];
        SX2APCAI* by = ai->m_chainParent;
        if (by != NULL) {
            SX2APCAI* p = by;
            do {
                by = p;
                p = p->m_chainParent;
            } while (p != NULL);
        } else {
            by = ai->m_chainNext;
            if (by == NULL) {
                by = ai->m_688;
                if (by == NULL)
                    break;
            }
        }
        s32 kind = -1;
        x87 dmg = by->MoveDamage(move, scale, &kind);
        if (move == 0x33 && scale == 0.7f && (ai->m_5D8 & 0x8000))
            break;
        f32 r = (f32)ai->TakeHit((f32)dmg, by, move);
        if (ai->m_fightAI != NULL)
            ai->m_fightAI->AdaptToDamage(kind);
        ai->m_86C = 0.0f;
        ai->m_hitMove = move;
        ai->m_hitDamage = r;
        ai->m_hitBy = by->m_actor != NULL ? by->m_actor->m_id : -1;
        SX2APCAIHeader* h = ai->m_actor->m_aiHeader;
        if (h != NULL)
            h->OnHurt(by->m_actor, (s32)r, (ai->m_5F8 & 1) ? 0x10 : 1);
        break;
    }
    case 0xE1: {
        // Would the attacker's move params[0] kill the AI?
        s32 move = *(s32*)params;
        SX2APCAIHeader* h = ai->m_actor->m_aiHeader;
        if (h == NULL || h->m_attacker == NULL)
            break;
        SX2APCAI* by = h->m_attacker->m_ai;
        if (by == NULL || by->m_fightAI == NULL)
            break;
        f32 v = 0.0f, b2 = 0.0f, b3 = 0.0f;
        u8 pl = by->m_actor->IsPlayer();
        by->m_fightAI->GetMoveParams(move, &v, &b2, &b3, pl);
        if (0.0f < ai->m_actor->m_health - v)
            break;
        return 1.0f;
    }
    case 0xE4: {
        // Hit the target (+0x664) with move params[0], scale params[1].
        s32 move = *(s32*)params;
        s32 kind = -1;
        x87 dmg = ai->MoveDamage(move, params[1], &kind);
        if (ai->m_664 == NULL)
            break;
        f32 r = (f32)ai->m_664->TakeHit((f32)dmg, ai, move);
        if (ai->m_664->m_fightAI != NULL)
            ai->m_664->m_fightAI->AdaptToDamage(kind);
        ai->m_664->m_hitMove = move;
        ai->m_664->m_86C = 0.0f;
        ai->m_664->m_hitDamage = r;
        ai->m_664->m_hitBy = ai->m_actor != NULL ? ai->m_actor->m_id : -1;
        SX2APCAIHeader* h = ai->m_664->m_actor->m_aiHeader;
        if (h != NULL)
            h->OnHurt(ai->m_actor, (s32)r, 1);
        break;
    }
    case 0xE5: {
        // Pay the focus of move params[0].
        if (ai->m_5D4 & 0x200)
            break;
        SX2APCFightAI* f = ai->m_fightAI;
        if (f == NULL)
            break;
        f32 cost = 0.0f, v = 0.0f, b2 = 0.0f;
        f->GetMoveParams(*(s32*)params, &v, &cost, &b2, 0);
        ai->m_actor->UseFocus(cost);
        break;
    }
    case 0xE6:
    case 0xE7:
    case 0xE8: {
        // Does the AI (0xE6) / +0x668 (0xE7) / +0x664 (0xE8) hold a riot shield?
        SX2APCAI* t = ai;
        if ((cmd & 0xFF) != 0xE6) {
            t = (cmd & 0xFF) == 0xE7 ? ai->m_668 : ai->m_664;
            if (t == NULL)
                break;
        }
        SX2APCActor* l = t->m_actor->m_left;
        if (l != NULL && l->m_header->m_category == 1)
            return 1.0f;
        break;
    }
    case 0xE9: {
        // Particle effect params[1] at hardpoint params[0] of the right-hand item.
        s32 type = *(s32*)&params[1];
        if (g_apcDebugSettings_002EF594->m_2DC == 0 || type == -1)
            break;
        s32 hp = *(s32*)&params[0];
        s32 flags = *(s32*)&params[2];
        SX2APCActor* it = Actor_GetHeldRight_000B4D13(ai->m_actor);
        if (it == NULL)
            break;
        Mat4 m;
        if (!it->GetHardpointMatrix(hp, &m, 0))
            break;
        const Mat4* use = NULL;
        u32 mode = 0x40000000;
        if (!(flags & 0x200)) {
            mode = 0x48000000;
            use = &m;
        }
        SX2APCEmitter* e =
            g_apcEmitterCreate_002EF3E0(type, (const Vec3*)&m.m[12], 0, 0, use, mode, it->m_zone, NULL);
        if (e != NULL) {
            e->m_owner = it;
            e->m_hardpoint = (s16)hp;
            e->m_1A8 = (s16)flags;
        }
        break;
    }
    case 0xF1: {
        // Levitation: gather bodies in front of the AI (or the ones remembered)
        // and lift them.
        if (ai->m_actor->IsPlayer())
            g_apcPlayer_002CF220->m_08 = 3;
        SX2APCActor* a = ai->m_actor;
        SX2LevitateLaunchController* lc = (SX2LevitateLaunchController*)a->m_levitate;
        if (lc != NULL) {
            ((SX2APCLevitateObject*)lc)->m_steps = 0;
        } else {
            Vec3 c, e, dir;
            Vec3 fw = ai->m_20;
            f32 minus1 = -1.0f;
            __asm__("" : "+x"(minus1));
            c.x = ai->m_20.x * -100.0f + ai->m_30.x;
            c.y = ai->m_30.y + ai->m_20.y * -100.0f;
            c.z = ai->m_30.z + ai->m_20.z * -100.0f;
            dir.x = fw.x * minus1;
            dir.y = fw.y * minus1;
            dir.z = fw.z * minus1;
            e.x = c.x + dir.x * 200.0f;
            e.y = dir.y * 200.0f + (c.y + 200.0f);
            e.z = dir.z * 200.0f + c.z;
            u8 any = 0;
            f32 start;
            if (a->m_levEntity == NULL && a->m_levGroup == NULL) {
                SX2LevitateLaunchController* n = new (s_file, 0x135D) SX2LevitateLaunchController(
                    (SX2LevitateActor*)ai->m_actor, (SX2Physics*)g_apcGamePointers_002EEC54->m_collisionWorld,
                    ai->m_30.y + 200.0f, 1, &e, &dir);
                ai->m_actor->m_levitate = (SX2APCLevitateObject*)n;
                ((SX2LevitateLaunchController*)ai->m_actor->m_levitate)->CreateRegion(&c, 1000.0f, 1, 1, &dir, 90.0f);
                start = 0.3f;
            } else {
                Vec3 z0, z1;
                z1.x = 0.0f;
                z1.y = 0.0f;
                z1.z = 0.0f;
                z0.x = 0.0f;
                z0.y = 0.0f;
                z0.z = 0.0f;
                SX2LevitateLaunchController* n = new (s_file, 0x1309) SX2LevitateLaunchController(
                    (SX2LevitateActor*)ai->m_actor, (SX2Physics*)g_apcGamePointers_002EEC54->m_collisionWorld,
                    ai->m_30.y + 200.0f, 0, &z0, &z1);
                ai->m_actor->m_levitate = (SX2APCLevitateObject*)n;
                SX2APCLevGroup* g = ai->m_actor->m_levGroup;
                if (g != NULL) {
                    SX2APCLevEntity** list = g->m_entities;
                    for (s32 i = 0; i < g->m_count; i++) {
                        SX2APCLevRef** ref = (*list++)->m_ref;
                        SX2APCLevRef* rf;
                        SX2APCLevBody* b;
                        if (ref != NULL && (rf = *ref) != NULL && rf != (SX2APCLevRef*)-1 && rf != (SX2APCLevRef*)-2 &&
                            (b = rf->m_body) != NULL && b->m_44 != NULL) {
                            ((SX2LevitateLaunchController*)ai->m_actor->m_levitate)->AddBody((hkRigidBody*)b);
                            any = 1;
                        }
                        g = ai->m_actor->m_levGroup;
                    }
                    ai->m_actor->m_levGroup = NULL;
                }
                SX2APCActor* a2 = ai->m_actor;
                SX2APCLevEntity* en = a2->m_levEntity;
                if (en != NULL) {
                    SX2APCLevRef** ref = en->m_ref;
                    SX2APCLevRef* rf;
                    SX2APCLevBody* b;
                    if (ref != NULL && (rf = *ref) != NULL && rf != (SX2APCLevRef*)-1 && rf != (SX2APCLevRef*)-2 &&
                        (b = rf->m_body) != NULL && b->m_44 != NULL) {
                        ((SX2LevitateLaunchController*)a2->m_levitate)->AddBody((hkRigidBody*)b);
                        any = 1;
                    }
                    ai->m_actor->m_levEntity = NULL;
                }
                if (!any) {
                    Vec3 s;
                    s.x = 70.0f;
                    s.y = 70.0f;
                    s.z = 70.0f;
                    ((SX2LevitateLaunchController*)ai->m_actor->m_levitate)
                        ->AddBodiesInSphere(&c, 1000.0f, 1, 1, &s, 100.0f);
                }
                start = 0.1f;
            }
            ((SX2LevitateLaunchController*)ai->m_actor->m_levitate)->Start(start);
        }
        if (!ai->m_actor->IsPlayer())
            break;
        SX2APCActor* o = ai->m_actor;
        if (o->m_levitate->m_bodyCount > 0)
            o->m_4C8 |= 4;
        break;
    }
    case 0xF3: {
        // Launch the levitated bodies at the aim target (player), the target
        // (AI) or 1000 units ahead.
        SX2APCActor* a = ai->m_actor;
        if (a->m_levitate == NULL)
            return 1.0f;
        Vec3 t;
        if (a->IsPlayer()) {
            SX2APCPlayerTarget* o = g_apcPlayer_002CF220->m_D4;
            if (o != NULL && Vec3_Length_00019E36(&o->m_0C) > 0.0f) {
                t = o->m_0C;
                goto launch;
            }
        } else {
            SX2APCActor* tg = ai->m_actor->m_aiHeader->m_target;
            if (tg != NULL) {
                t.x = tg->m_pos.x;
                t.y = tg->m_pos.y;
                t.z = tg->m_pos.z;
                t.y = tg->m_pos.y + 20.0f;
                goto launch;
            }
        }
        {
            Vec3 o = ai->m_30;
            t.x = o.x + ai->m_20.x * -1000.0f;
            t.y = o.y + ai->m_20.y * -1000.0f;
            t.z = o.z + ai->m_20.z * -1000.0f;
        }
    launch:
        ((SX2LevitateLaunchController*)ai->m_actor->m_levitate)->Launch(&t, 0.0f);
        if (ai->m_actor->IsPlayer())
            g_apcPlayer_002CF220->SetPoint7C(&t);
        break;
    }
    case 0xF4:
        if (g_apcPlayer_002CF220->m_D8->m_28 != 3)
            return 1.0f;
        break;
    case 0xF5: {
        // A free FightCom slot of the target: its position into +0x1FC.
        SX2APCAIHeader* h = ai->m_actor->m_aiHeader;
        if (h == NULL)
            break;
        SX2APCActor* t = h->m_target;
        if (t == NULL || t->m_fightCom == NULL)
            break;
        memset(&ai->m_1FC, 0, 12);
        SX2APCFightCom* fc = t->m_fightCom;
        f32 r;
        s32 i;
        for (i = 0; i < 6; i++) {
            if (fc->m_slots[i].m_used != 0 && fc->m_slots[i].m_user == 0)
                break;
        }
        if (i < 6) {
            ai->m_1FC = fc->m_slots[i].m_pos;
            r = 1.0f;
        } else {
            r = 0.0f;
        }
        return r;
    }
    case 0xF6: {
        // Start RIM params[0] for the actor (0x20152326 at most every 30 frames).
        s32 id = *(s32*)params;
        s32 arg = *(s32*)&params[1];
        if (id == 0x20152326) {
            s32 frame = g_apcGamePointers_002EEC54->m_frame;
            s32* last = &ai->m_87C;
            if (frame - *last < 0x1E)
                return 1.0f;
            *last = frame;
        }
        g_apcRimRunTime_0030F7B4.AddActorRim(id, ai->m_actor, arg);
        return 1.0f;
    }
    case 0xF7:
        *(u16*)((u8*)&ai->m_actor->m_flags + 2) |= 0x1080;
        break;
    case 0xF9: {
        // Weapon sound (cmd >> 8) of the right-hand weapon (0x2E without one).
        u32 sub = (cmd >> 8) & 0xFF;
        s32 isPlayer = ai->m_actor->IsPlayer() == 1;
        u32 f = ai->m_5DC;
        u32 single = f & 1;
        s32 dual = (f & 2) && !(f & 4);
        SX2APCActor* w = Actor_HeldRight_000B5077(ai->m_actor);
        s32 idx = -1;
        if (w != NULL && w->m_weaponFX != NULL && w->m_weaponFX->m_stats != NULL)
            idx = ((s32)w->m_weaponFX->m_stats - (s32)g_apcWeaponStats_002EB714) / 0xF4;
        if (idx == -1)
            idx = 0x2E;
        const s16* snd = g_weaponSounds_003069D0[idx].m_sounds;
        s32 id;
        switch (sub) {
        case 0:
            if (single == 1)
                id = snd[0];
            else if (dual != 1)
                return 0.0f;
            else
                id = snd[3];
            break;
        case 1:
            if (single == 1)
                id = snd[1];
            else if (dual != 1)
                return 0.0f;
            else
                id = snd[4];
            break;
        case 2:
            if (single == 1)
                id = snd[2];
            else if (dual != 1)
                return 0.0f;
            else
                id = snd[5];
            break;
        case 0x32:
            id = snd[0];
            break;
        case 0x33:
            id = snd[1];
            break;
        case 0x34:
            id = snd[2];
            break;
        case 0x3C:
            id = snd[3];
            break;
        case 0x3D:
            id = snd[4];
            break;
        case 0x3E:
            id = snd[5];
            break;
        case 0x64:
            id = isPlayer == 1 ? snd[6] : snd[9];
            break;
        case 0x65:
            id = isPlayer == 1 ? snd[7] : snd[10];
            break;
        case 0x66:
            id = isPlayer == 1 ? snd[8] : snd[11];
            break;
        case 0xC8:
            id = snd[12];
            break;
        case 0xC9:
            id = snd[13];
            break;
        default:
            return 0.0f;
        }
        if (id == -1)
            break;
        CNP3* np3 = CSingleton<CNP3>::getInstance();
        s32 handle = -1;
        SX2APC_PlaySound(ai, np3, CSingleton<CNP3>::getInstance(), id, &handle);
        break;
    }
    case 0xFA: {
        // Body impact sounds (cmd >> 8) of the actor's kind, and a hit effect.
        u32 sub = (cmd >> 8) & 0xFF;
        s32 key = ai->m_actor->m_header->m_soundKey;
        const SX2APCBodySounds* rec = NULL;
        CNP3* np3 = CSingleton<CNP3>::getInstance();
        s32 handle = -1;
        for (u32 i = 0; i < g_bodyImpactSoundsCount_0030BF7C; i++) {
            if (g_bodyImpactSounds_0030BF78[i].m_key == key) {
                rec = &g_bodyImpactSounds_0030BF78[i];
                break;
            }
        }
        s32 a, b, c, fx;
        switch (sub) {
        case 0:
            a = rec->m_sounds[0];
            b = rec->m_sounds[1];
            c = -1;
            fx = 0xC4;
            break;
        case 1:
            a = rec->m_sounds[2];
            b = rec->m_sounds[3];
            c = -1;
            fx = 0xC4;
            break;
        case 2:
            a = rec->m_sounds[4];
            b = rec->m_sounds[5];
            c = -1;
            fx = 0xC4;
            break;
        case 3:
            a = rec->m_sounds[6];
            b = rec->m_sounds[7];
            fx = 0xC9;
            c = 0x477;
            break;
        case 4:
            a = rec->m_sounds[8];
            b = rec->m_sounds[9];
            fx = 0xC0;
            c = 0x2C5;
            break;
        case 5:
            a = rec->m_sounds[10];
            b = rec->m_sounds[11];
            fx = 0xC6;
            c = 0x2AA;
            break;
        default:
            return 0.0f;
        }
        if (a != -1)
            SX2APC_PlaySound(ai, np3, np3, a, &handle);
        if (b != -1)
            SX2APC_PlaySound(ai, np3, np3, b, &handle);
        if (c != -1)
            SX2APC_PlaySound(ai, np3, np3, c, &handle);
        if (fx == -1)
            break;
        SX2APCActor* o = ai->m_actor;
        Ss_PlayHitEffects_0002CD9D(fx, o->m_pos.x, o->m_pos.y, o->m_pos.z, ai, o, ai->m_6E8);
        break;
    }
    case 0xFB: {
        SX2APCAI* t = ai->m_664;
        if (t == NULL)
            return 1.0f;
        g_apcRimRunTime_0030F7B4.AddActorRim(*(s32*)params, t->m_actor, *(s32*)&params[1]);
        return 1.0f;
    }
    case 0xFC:
        AI_Bark_0008309E(ai->m_actor, (cmd >> 8) & 0xFF, NULL, *(s32*)params, 1);
        break;
    case 0xFD: {
        // Ribbon effect of the held weapon: params[0..3] and the animation.
        s32 c = *(s32*)&params[2];
        if (g_apcDebugSettings_002EF594->m_2DC == 0 || c == -1)
            break;
        s32 a = *(s32*)&params[0];
        s32 b = *(s32*)&params[1];
        s32 d = *(s32*)&params[3];
        SX2APCActor* it = Actor_GetHeldRight_000B4D13(ai->m_actor);
        if (it == NULL) {
            it = Actor_GetHeldLeft_000B4CF3(ai->m_actor);
            if (it == NULL)
                break;
        }
        if (it->m_weaponFX->m_ribbon == NULL) {
            it->m_weaponFX->m_ribbon = (SX2APCRibbon*)g_apcAlloc_002EFB00(0xE14, "RibbonFX");
            memset(it->m_weaponFX->m_ribbon, 0, 0xE14);
        }
        it->m_weaponFX->m_ribbon->m_a = a;
        it->m_weaponFX->m_ribbon->m_b = b;
        it->m_weaponFX->m_ribbon->m_c = d;
        it->m_weaponFX->m_ribbon->m_d = c;
        SX2APCAnimInst* an = ai->m_anim;
        it->m_weaponFX->m_ribbon->m_anim = an != NULL ? an->m_def->m_id : 0;
        break;
    }
    case 0x02:
    case 0x16:
    case 0x53:
    case 0x74:
        break;
    default:
        return SkAI_ScriptCommand_00077B79(cmd, ai, params);
    }
    return 0.0f;
}

// An item's message handler (actor +0x418; stored by the creator 0x000B1110):
// 0 is it firing (0x2000), 1 fire (0x8000), 2 stop (0x1008000), 3 mark a
// reload (0x10000) when the weapon is idle and its clip empty, or for the
// player's weapon when the clip is not full, there is a reserve, the owner can
// fire, its last pick-up is 180 time units ago and the owner's handler says it
// is not busy (0x36).
// PON_TEST: args={0|0|1|2|3|3|3|3|3|3|4|-1},0x41000000,int ret=double seeds=384
// PON_TEST: poke=0x41000088:{0|0x2000|0x12345678} poke=0x4100043C:0x42000000 poke=0x42000010:{0|0|0|0x3F800000|0x7FC00000}
// PON_TEST: poke=0x4200009C:{0|5|5|5|0x20} poke=0x42000128:0x43000000 poke=0x43000030:{10|10|3}
// PON_TEST: poke=0x002EEC54:0x46000000 poke=0x46000144:0x44000000 poke=0x410003F4:{0x44000000|0x44000000|0x44000000|0x45000000}
// PON_TEST: stub=0x0002B7FC:{0x47000000} poke=0x47000000:{0|1|1} poke=0x44000178:0x48000000 poke=0x480005D8:{0|0x20000|0x20000}
// PON_TEST: poke=0x44000098:{0x43480000|0x44160000|0x44160000|0x43BE0000} poke=0x4400045C:{0|0x43480000} stub=0x000B65AB:f{0|1|0|nan}
PON_FUNC(0x000BADBB) x87 SX2Item_Message(s32 cmd, SX2APCActor* item, s32 arg) {
    switch (cmd) {
    case 0:
        if (item->m_flags & 0x2000)
            return 1.0f;
        break;
    case 1:
        item->m_flags |= 0x8000;
        return 1.0f;
    case 2:
        item->m_flags |= 0x1008000;
        return 1.0f;
    case 3: {
        SX2APCWeaponFX* fx = item->m_weaponFX;
        if (fx->m_10 != 0.0f)
            return 1.0f;
        if (fx->m_clip != 0) {
            if (item->m_owner != g_apcGamePointers_002EEC54->m_player)
                return 1.0f;
            if ((s32)fx->m_clip >= fx->m_stats->m_clipSize)
                return 1.0f;
            if (*Ss_Weapon_Reserve_0002B7FC(item) == 0)
                return 1.0f;
            SX2APCActor* o = item->m_owner;
            SX2APCAI* oai = o->m_ai;
            if (!(oai->m_5D8 & 0xE0000))
                return 1.0f;
            if (!(o->m_time - o->m_lastPickUp > 180.0f))
                return 1.0f;
            if (SX2AnimPlayerCallback(0x36, oai, NULL) != 0.0f)
                return 1.0f;
        }
        item->m_flags |= 0x10000;
        return 1.0f;
    }
    }
    return 0.0f;
}

// A Vec3 and w (an inline helper of a header, emitted here; SG_Shader_Skeleton.cpp
// calls it).
// PON_TEST: conv=thiscall args=ptr,float ret=ptr seeds=16
PON_FUNC(0x000BAED0) SX2APCVec4* SX2APCVec4::Set(const Vec3* v, f32 w_) {
    x = v->x;
    y = v->y;
    z = v->z;
    w = w_;
    return this;
}

// ---- attachments -----------------------------------------------------------------------------

// 32 background objects attached to actors' hardpoints (.bss).
PON_DATA(0x00307130) SX2Attachment g_attachments[32];

// Frees a record (and clears the object's "attached" flag).
static inline void SX2Attachment_Clear(SX2Attachment* r) {
    r->m_active = 0;
    SX2APCBgObject* o = r->m_object;
    if (o != NULL && o->m_info != NULL && o->m_info->m_4C != NULL)
        o->m_info->m_4C->m_flags &= ~0x200000u;
    r->m_hardpoint = -1;
    r->m_object = NULL;
    r->m_actor = NULL;
    r->m_useOffset = 1;
}

// Moves the object to the actor's hardpoint (times the offset), keeping its
// own position with flag 2, and (without flag 1) its "asleep" flag in step
// with the actor's and its sector marked.
// PON_FIXTURE att: poke=0x4F000100:{0|1|2|3} poke=0x4F000104:int poke=0x4F000108:{0|0x42000000|0x42000000|0x42000000}
// PON_FIXTURE att: poke=0x4F00010C:{0|0x41000000|0x41000000|0x41000000} poke=0x4F000150:{0|0x100|0x101|1}
// PON_FIXTURE att: poke=0x41000088:{0|4|0x12345678} poke=0x42000050:{0|0x80|0xFFFFFFFF} stub=0x000C089E:{0|0x45000000}
// PON_FIXTURE att: poke=0x42000040:float poke=0x42000044:float poke=0x42000048:float
// PON_TEST: conv=thiscall ret=void seeds=192 use=att out=0x00110BEC:1:float out=0x00110BEC:1@4:float out=0x00110BEC:1@8:float
PON_FUNC(0x000BAF00) void SX2Attachment::Update() {
    if (m_actor == NULL || m_object == NULL)
        return;
    Mat4 m;
    m_actor->GetHardpointMatrix(m_hardpoint, &m, 0);
    if (m_useOffset) {
        Mat4 t(m_offset);
        t.Concatenate(&m);
        m = t;
    }
    m_object->m_matrix = m;
    if (m_flags & 2) {
        SX2APCBgObject* o = m_object;
        o->m_matrix.m[12] = o->m_pos.x;
        o->m_matrix.m[13] = o->m_pos.y;
        o->m_matrix.m[14] = o->m_pos.z;
        o->m_matrix.m[15] = 1.0f;
    }
    Vec3 p;
    m.TransformPoint(&g_vec3Zero_0030BFC0, &p);
    Vec3* q = &m_object->m_pos;
    q->x = p.x;
    q->y = p.y;
    q->z = p.z;
    if (m_flags & 1)
        return;
    u32 asleep = m_actor->m_flags & 4;
    SX2APCBgObject* o = m_object;
    if (asleep)
        o->m_flags |= 0x80;
    else
        o->m_flags &= ~0x80u;
    SX2APCLevelSector* s = Level_FindObjectSector_000C089E(m_object);
    if (s != NULL)
        s->m_flags |= 0x80000;
}

// Updates every attachment in use (per frame, from Render_DrawWorld).
// PON_FIXTURE recs: poke=0x00307138:{0|0x42000000} poke=0x0030713C:{0|0x41000000} poke=0x0030718C:{0|0x42000000}
// PON_FIXTURE recs: poke=0x00307190:{0|0x41000000} poke=0x003071E0:{0|0x42000000} poke=0x003071E4:{0|0x41000000}
// PON_FIXTURE recs: poke=0x00307234:{0|0x42000000} poke=0x00307238:{0|0x41000000} poke=0x00307288:{0|0x42000000}
// PON_FIXTURE recs: poke=0x0030728C:{0|0x41000000} poke=0x00307BB0:{0|0x42000000} poke=0x00307BB4:{0|0x41000000}
// PON_FIXTURE recs: poke=0x00307134:{1|2} poke=0x00307188:{1|2} poke=0x003071DC:{1|2} poke=0x00307230:{1|2}
// PON_FIXTURE recs: poke=0x00307180:{0|0x101} poke=0x003071D4:{0|0x101} poke=0x00307228:{0|0x101} poke=0x0030727C:{0|0x101}
// PON_FIXTURE recs: poke=0x42000064:{0|0x43000000|0x43000000} poke=0x4300004C:{0|0x44000000|0x44000000} poke=0x4400000C:int
// PON_TEST: ret=void seeds=64 use=recs
PON_FUNC(0x000BB020) void SX2Attachments_Update() {
    for (s32 i = 0; i < 32; i++) {
        SX2Attachment* r = &g_attachments[i];
        if (r->m_object != NULL && r->m_actor != NULL)
            r->Update();
    }
}

// Frees the attachments of an actor (SkAI_Destruct).
// PON_TEST: args={0x41000000|0x41000000|0} ret=void seeds=96 use=recs
PON_FUNC(0x000BB050) void SX2Attachments_Release(SX2APCActor* actor) {
    for (s32 i = 0; i < 32; i++) {
        SX2Attachment* r = &g_attachments[i];
        if (r->m_actor == actor)
            SX2Attachment_Clear(r);
    }
}

// Drops the objects attached to a freed actor (Actor_Free): they wake up.
// PON_TEST: args={0x41000000|0x41000000|0} ret=void seeds=96 use=recs stub=0x000C089E:{0|0x45000000}
// PON_TEST: poke=0x42000050:int
PON_FUNC(0x000BB180) void SX2Attachments_Drop(SX2APCActor* actor) {
    for (s32 i = 0; i < 32; i++) {
        SX2Attachment* r = &g_attachments[i];
        if (r->m_actor == actor) {
            r->m_object->m_flags |= 0x80;
            SX2APCLevelSector* s = Level_FindObjectSector_000C089E(r->m_object);
            if (s != NULL)
                s->m_flags |= 0x80000;
            SX2Attachment_Clear(r);
        }
    }
}

// Moves the attachments of `from` to `to` (a weapon emptied by its shot hands
// them to the projectile; WeaponStats.cpp).
// PON_TEST: args=0x40000100,{0x41000000|0} ret=void seeds=32 use=recs
PON_FUNC(0x000BB200) void SX2Attachments_Move(SX2APCActor* to, SX2APCActor* from) {
    for (s32 i = 0; i < 32; i++) {
        if (g_attachments[i].m_actor == from)
            g_attachments[i].m_actor = to;
    }
}

// Detaches `obj` from this hardpoint of `actor`.
// PON_TEST: conv=thiscall args={0x42000000|0x42000000|0},{0x41000000|0x41000000|0} ret=void seeds=128 use=recs
// PON_TEST: poke=0x4F000100:{1|2}
PON_FUNC(0x000BB230) void SX2ActorPart::Detach(SX2APCBgObject* obj, SX2APCActor* actor) {
    for (s32 i = 0; i < 32; i++) {
        SX2Attachment* r = &g_attachments[i];
        if (r->m_object == obj && r->m_actor == actor && r->m_hardpoint == m_hardpoint) {
            SX2Attachment_Clear(r);
            return;
        }
    }
}

// Hardpoint ("BRP") groups for critter flocks (SX3CritterFlock::SetTargetBRPGroup):
// four lists of 11 hardpoints ending with -1, two of 7, each followed by its
// length (.data). Names: hypotheses.
PON_DATA(0x002D4B40) s32 g_brpGroup0[12] = {9, 31, 30, 33, 42, 38, 27, 2, 40, 0, 24, -1};
PON_DATA(0x002D4B70) s32 g_brpGroup0Count = 12;
PON_DATA(0x002D4B74) s32 g_brpGroup1[12] = {9, 31, 30, 33, 42, 38, 27, 4, 39, 5, 23, -1};
PON_DATA(0x002D4BA4) s32 g_brpGroup1Count = 12;
PON_DATA(0x002D4BA8) s32 g_brpGroup3[12] = {8, 29, 28, 32, 41, 38, 27, 4, 39, 5, 23, -1};
PON_DATA(0x002D4BD8) s32 g_brpGroup3Count = 12;
PON_DATA(0x002D4BDC) s32 g_brpGroup2[12] = {8, 29, 28, 32, 41, 38, 27, 2, 40, 0, 24, -1};
PON_DATA(0x002D4C0C) s32 g_brpGroup2Count = 12;
PON_DATA(0x002D4C10) s32 g_brpGroup4[7] = {24, 0, 40, 2, 27, 114, 15};
PON_DATA(0x002D4C2C) s32 g_brpGroup4Count = 7;
PON_DATA(0x002D4C30) s32 g_brpGroup5[7] = {23, 5, 39, 4, 27, 114, 15};
PON_DATA(0x002D4C4C) s32 g_brpGroup5Count = 7;

// Length of hardpoint group `group` (0 for others).
// PON_TEST: args={0|1|2|3|4|5|6|-1} ret=int seeds=64
PON_FUNC(0x000BB2B0) s32 Hardpoints_GroupCount(s32 group) {
    switch (group) {
    case 0:
        return g_brpGroup0Count;
    case 1:
        return g_brpGroup1Count;
    case 2:
        return g_brpGroup2Count;
    case 3:
        return g_brpGroup3Count;
    case 4:
        return g_brpGroup4Count;
    case 5:
        return g_brpGroup5Count;
    }
    return 0;
}

// Hardpoint `i` of group `group` (no bound check; 0 for other groups).
// PON_TEST: args={0|1|2|3|4|5|6|-1},{0|3|6|7|8|9|10|11} ret=int seeds=128
PON_FUNC(0x000BB300) s32 Hardpoints_GroupEntry(s32 group, s32 i) {
    switch (group) {
    case 0:
        return g_brpGroup0[i];
    case 1:
        return g_brpGroup1[i];
    case 2:
        return g_brpGroup2[i];
    case 3:
        return g_brpGroup3[i];
    case 4:
        return g_brpGroup4[i];
    case 5:
        return g_brpGroup5[i];
    }
    return 0;
}

// Attaches `obj` to this hardpoint of `actor` in the first free record (all
// used: the first record is taken over); unless `noOffset`, the object keeps
// its place relative to the hardpoint (with its own position for flag 2).
// PON_TEST: conv=thiscall args={0x42000000|0x42000000|0},0x41000000,{0|1|0x100},{0|1|2|3|0x102} ret=void seeds=256
// PON_TEST: poke=0x4F000100:int poke=0x42000040:float poke=0x42000044:float poke=0x42000048:float
// PON_TEST: poke=0x42000064:{0|0x43000000|0x43000000} poke=0x4300004C:{0|0x44000000|0x44000000} poke=0x4400000C:int
// PON_FIXTURE full: poke=0x00307138:{0x42000000|0x42000000|0x42000000|0} poke=0x0030713C:{0x41000000|0x41000000|0x41000000|0} poke=0x0030718C:{0x42000000|0x42000000|0x42000000|0} poke=0x00307190:{0x41000000|0x41000000|0x41000000|0}
// PON_FIXTURE full: poke=0x003071E0:{0x42000000|0x42000000|0x42000000|0} poke=0x003071E4:{0x41000000|0x41000000|0x41000000|0} poke=0x00307234:{0x42000000|0x42000000|0x42000000|0} poke=0x00307238:{0x41000000|0x41000000|0x41000000|0}
// PON_FIXTURE full: poke=0x00307288:0x42000000 poke=0x0030728C:0x41000000 poke=0x003072DC:0x42000000 poke=0x003072E0:0x41000000 poke=0x00307330:0x42000000 poke=0x00307334:0x41000000 poke=0x00307384:0x42000000 poke=0x00307388:0x41000000
// PON_FIXTURE full: poke=0x003073D8:0x42000000 poke=0x003073DC:0x41000000 poke=0x0030742C:0x42000000 poke=0x00307430:0x41000000 poke=0x00307480:0x42000000 poke=0x00307484:0x41000000 poke=0x003074D4:0x42000000 poke=0x003074D8:0x41000000
// PON_FIXTURE full: poke=0x00307528:0x42000000 poke=0x0030752C:0x41000000 poke=0x0030757C:0x42000000 poke=0x00307580:0x41000000 poke=0x003075D0:0x42000000 poke=0x003075D4:0x41000000 poke=0x00307624:0x42000000 poke=0x00307628:0x41000000
// PON_FIXTURE full: poke=0x00307678:0x42000000 poke=0x0030767C:0x41000000 poke=0x003076CC:0x42000000 poke=0x003076D0:0x41000000 poke=0x00307720:0x42000000 poke=0x00307724:0x41000000 poke=0x00307774:0x42000000 poke=0x00307778:0x41000000
// PON_FIXTURE full: poke=0x003077C8:0x42000000 poke=0x003077CC:0x41000000 poke=0x0030781C:0x42000000 poke=0x00307820:0x41000000 poke=0x00307870:0x42000000 poke=0x00307874:0x41000000 poke=0x003078C4:0x42000000 poke=0x003078C8:0x41000000
// PON_FIXTURE full: poke=0x00307918:0x42000000 poke=0x0030791C:0x41000000 poke=0x0030796C:0x42000000 poke=0x00307970:0x41000000 poke=0x003079C0:0x42000000 poke=0x003079C4:0x41000000 poke=0x00307A14:0x42000000 poke=0x00307A18:0x41000000
// PON_FIXTURE full: poke=0x00307A68:0x42000000 poke=0x00307A6C:0x41000000 poke=0x00307ABC:0x42000000 poke=0x00307AC0:0x41000000 poke=0x00307B10:0x42000000 poke=0x00307B14:0x41000000 poke=0x00307B64:0x42000000 poke=0x00307B68:0x41000000
// PON_TEST: use=full
PON_FUNC(0x000BB380) void SX2ActorPart::Attach(SX2APCBgObject* obj, SX2APCActor* actor, u8 noOffset, u8 flags) {
    SX2Attachment* r = &g_attachments[0];
    for (s32 i = 0; i < 32; i++) {
        if (g_attachments[i].m_object == NULL || g_attachments[i].m_actor == NULL) {
            r = &g_attachments[i];
            break;
        }
    }
    r->m_hardpoint = m_hardpoint;
    r->m_object = obj;
    if (obj != NULL && obj->m_info != NULL && obj->m_info->m_4C != NULL)
        obj->m_info->m_4C->m_flags |= 0x200000;
    r->m_actor = actor;
    r->m_useOffset = noOffset == 0;
    r->m_active = 1;
    r->m_flags = flags;
    if (r->m_useOffset) {
        Mat4 a(obj->m_matrix);
        if (r->m_flags & 2) {
            a.m[12] = obj->m_pos.x;
            a.m[13] = obj->m_pos.y;
            a.m[14] = obj->m_pos.z;
        }
        Mat4 hp;
        r->m_actor->GetHardpointMatrix(r->m_hardpoint, &hp, 0);
        Mat4 inv(hp);
        inv.Invert();
        r->m_offset = a;
        r->m_offset.Concatenate(&inv);
    }
}
