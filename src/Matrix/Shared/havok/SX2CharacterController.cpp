// SX2CharacterController.cpp - Z:\M3\Code\Matrix\Shared\havok\SX2CharacterController.cpp
// (0x000FC687-0x000FF0B4; __FILE__ uses at 0x000FC8A2 and 0x000FF05F).
//
// Bounds: the file's .rdata starts at 0x0029EDD4 (the per-file FLT_EPSILON /
// FLT_MAX / pi constants of every Havok-including file), holds the vftables of
// hkCdPointCollector, SX2AnimatedCollector, SX2PhantomLimbCollider,
// SX2CharacterPhantom and SX2PenetrationPointCollector, the __FILE__ string and
// constants up to 0x0029EF0F; the next file's constants follow at 0x0029EF10.
// The code starts with the out-of-line operator delete of memory class 0x22
// (0x000FC687, used only by this file's unwind funclets; SX2BuoyancyAction.cpp
// ends at 0x000FC67B) and ends with 0x000FF05F; 0x000FF0B5 (a Havok agent
// registration list) is the next file, whose .rdata is empty. Its .data:
// 0x002D6630-0x002D6638 and 0x002D6764; .bss: three collectors at 0x0030BC40,
// 0x0030BCA0 and 0x0030BCB0 (dynamic initializers 0x002191BF/D5/EB register
// their destructors with atexit).
//
// See SX2CharacterController.h for the classes; what is known and what is
// hypothesis is noted there and in docs/findings/SX2CharacterController.md.
#include "Matrix/Shared/havok/SX2CharacterController.h"

#include <pon/crt.h>

#include "unknown/RimTrace.h"

#define SX2CHARACTERCONTROLLER_FILE "Z:\\M3\\Code\\Matrix\\Shared\\havok\\SX2CharacterController.cpp"

// ---- externals ------------------------------------------------------------------------------
// The folded empty function, called as a compiled-out debug hook.
void DebugHook_00023ECD();
PON_REF(0x00023ECD, &DebugHook_00023ECD);

// Game matrix -> Havok matrix (SX2CharacterRigidBody's file; returns the Mat4 by
// value through `result`, which it returns).
Mat4* GameMatrixToHavok_0010A81F(Mat4* result, const Mat4* game);
PON_REF(0x0010A81F, &GameMatrixToHavok_0010A81F);

// Distance between two points, unrounded in ST0 (another file; thiscall on the first).
x87 __thiscall Vec3_Distance_00011030(const Vec3* a, const Vec3* b);
PON_REF(0x00011030, &Vec3_Distance_00011030);

// CRT square root and absolute value (config/symbols.tsv) with their result
// left unrounded in ST0, as the original uses it.
x87 Sqrt_x87(double x) __asm__("_sqrt");
x87 Fabs_x87(double x) __asm__("_fabs");

// s16 table indexed by brain->m_5C->m_98 + property 0x8B070F * 10 (another file).
extern s16 g_s16Table_002FD2EC[];
PON_REF(0x002FD2EC, &g_s16Table_002FD2EC);
// The grenade stats records (WeaponStats.h); +0x1330 is an int (a damage, hypothesis).
extern u8* g_grenadeStats_002EB710;
PON_REF(0x002EB710, &g_grenadeStats_002EB710);
extern s32 g_hurtType_002D0668;       // 0x1E in the image
PON_REF(0x002D0668, &g_hurtType_002D0668);

// hkWorldObject::getProperty (0x000FA412) with its hidden result pointer
// explicit: this file reads the value back through the returned EAX.
hkPropertyValue* __thiscall hkWorldObject_getProperty_000FA412(const hkWorldObject* self, hkPropertyValue* result,
                                                                u32 key);
PON_REF(0x000FA412, &hkWorldObject_getProperty_000FA412);

// The current viewport (SXCamera.h; 0x002EEC5C); +0x2B0 is a float the
// controller scales by 1/60 (a frame time, hypothesis).
struct SX2ViewportFrameView {
    u8 m_000[0x2B0];
    f32 m_2B0;
};
extern SX2ViewportFrameView* g_viewport_002EEC5C;
PON_REF(0x002EEC5C, &g_viewport_002EEC5C);

// A Havok global vector (0x0037B7C0, library .bss; zero in use, hypothesis).
extern hkVector4 g_hkVector4_0037B7C0;
PON_REF(0x0037B7C0, &g_hkVector4_0037B7C0);

// Statistics in the platform interface (struct at 0x002EEC88).
extern s32 g_statPenetrationPoints_002EF6E4;
PON_REF(0x002EF6E4, &g_statPenetrationPoints_002EF6E4);
extern s32 g_statCharacterSteps_002EF6D4;
PON_REF(0x002EF6D4, &g_statCharacterSteps_002EF6D4);

// Set while Step runs the phantom's own penetration query (another file's
// flag? used by 0x0010091D too; hypothesis: "query in progress").
extern u8 g_characterQuery_0030BE30;
PON_REF(0x0030BE30, &g_characterQuery_0030BE30);

// Collision layer masks of the character query (read by SX2CollisionFilter,
// 0x000FF686, and other files; their definition is not in this file, hypothesis).
extern u32 g_collisionMaskA_0030BE20;
PON_REF(0x0030BE20, &g_collisionMaskA_0030BE20);
extern u32 g_collisionMaskB_0030BE24;
PON_REF(0x0030BE24, &g_collisionMaskB_0030BE24);

// GamePointers (0x002EEC54): the player's actor at +0x144.
struct SX2GamePointersPlayerView {
    u8 m_000[0x144];
    void* m_playerActor;
};
extern SX2GamePointersPlayerView* g_gamePointersPlayer_002EEC54;
PON_REF(0x002EEC54, &g_gamePointersPlayer_002EEC54);
// DebugSettings (0x002EF594): +0x314 is the level type (4 skips the move of
// actors with +0x170 set).
struct SX2DebugSettingsView {
    u8 m_000[0x314];
    s32 m_314;
};
extern SX2DebugSettingsView* g_debugSettingsView_002EF594;
PON_REF(0x002EF594, &g_debugSettingsView_002EF594);

// ---- this file's data ---------------------------------------------------------------------------
PON_DATA(0x0030BC40) SX2AnimatedCollector g_animatedCollector;
PON_DATA(0x0030BCA0) SX2PhantomLimbCollider g_phantomLimbCollider;
PON_DATA(0x0030BCB0) SX2PenetrationPointCollector g_penetrationCollector;
// Tunables of the type 3/4 push (.data).
PON_DATA(0x002D6630) f32 g_pushSpeedScale = 75.0f;
PON_DATA(0x002D6634) f32 g_pushSpinScale = 0.3f;
PON_DATA(0x002D6638) f32 g_pushMaxForce = 400.0f;
// Lift per depth on flat floors (Move).
PON_DATA(0x002D6764) f32 g_floorLift_002D6764 = 0.1f;

// ---- helpers ------------------------------------------------------------------------------------
static inline hkQuadReal Splat(f32 s) {
    return (hkQuadReal){s, s, s, s};
}
// The dot product of the first three lanes, summed as the original: z + (y + x).
static inline f32 Dot3(hkQuadReal a, hkQuadReal b) {
    hkQuadReal p = a * b;
    return p[2] + (p[1] + p[0]);
}
// 1/sqrt(x) by the SSE estimate refined with one Newton step, as the
// original's inline normalisation: (0.5 r) (3 - (x r) r).
static inline f32 RsqrtNewton(f32 x) {
    hkQuadReal v = {x, 0.0f, 0.0f, 0.0f};
    f32 r = __builtin_ia32_rsqrtss(v)[0];
    return 0.5f * r * (3.0f - x * r * r);
}
static inline f32 RsqrtEstimate(f32 x) {
    hkQuadReal v = {x, 0.0f, 0.0f, 0.0f};
    return __builtin_ia32_rsqrtss(v)[0];
}
static inline f32 SqrtSS(f32 x) {
    hkQuadReal v = {x, 0.0f, 0.0f, 0.0f};
    return __builtin_ia32_sqrtss(v)[0];
}
// Appends an element; the storage grows by the library helper when full.
template <class T>
static inline void PushBack(hkArray<T>& a, const T& value) {
    if (a.m_size == (a.m_capacityAndFlags & 0x7FFFFFFF))
        hkArray_reserveMore_00184D90(&a, sizeof(T));
    a.m_data[a.m_size++] = value;
}
// Hides a constant from the optimiser: the original multiplies by -1.0 (which
// keeps a NaN's sign) where clang would flip the sign bit.
static inline f32 Opaque(f32 v) {
    __asm__("" : "+x"(v));
    return v;
}

// ---- test fixtures --------------------------------------------------------------------------------
// "mem": the Havok memory manager is a pool allocator (vftable 0x002B045C) at 0x4E000000.
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "ctl": `this` is a controller: actor 0x40400100 (controller pointer back to
// `this`, AI 0x40500100, scale), physics 0x40600100 (world 0x40700100, m_08),
// capsule 0x40800100, phantom 0x40900100 (or NULL), ragdoll 0x40A00100 (or NULL).
// PON_FIXTURE ctl: poke=0x4F000144:0x40400100 poke=0x40400568:0x4F000100 poke=0x40400278:0x40500100
// PON_FIXTURE ctl: poke=0x4F000148:0x40600100 poke=0x40600110:0x40700100 poke=0x40600108:{0x3D088889|0x3F800000}
// PON_FIXTURE ctl: poke=0x4F000138:0x40800100 poke=0x404002AC:{0x3F800000|0x3FA66666|0x3E4CCCCD}
// "capsule": the AI's matrix (rotation about y and a translation) and capsule
// points; the capsule's current end points near or far from them.
// PON_FIXTURE capsule: poke=0x40500140:{0x3F800000|0x3F3504F3} poke=0x40500148:{0|0xBF3504F3} poke=0x40500150:0
// PON_FIXTURE capsule: poke=0x40500154:0x3F800000 poke=0x40500160:{0|0x3F3504F3} poke=0x40500168:{0x3F800000|0x3F3504F3}
// PON_FIXTURE capsule: poke=0x405003C4:{0|0x41200000} poke=0x405003C8:{0x41F00000|0x42C80000} poke=0x405003CC:{0|0xC0A00000}
// PON_FIXTURE capsule: poke=0x405003D0:{0|0x41200000|0x3C23D70A} poke=0x405003D4:{0x42B40000|0x41F00000} poke=0x405003D8:{0|0xC0A00000}
// PON_FIXTURE capsule: poke=0x40800110:{0|0x3E99999A} poke=0x40800114:{0x3E99999A|0} poke=0x40800118:{0|0x3DCCCCCD}
// PON_FIXTURE capsule: poke=0x40800120:{0|0xBE99999A} poke=0x40800124:{0x3F666666|0x3E99999A} poke=0x40800128:{0|0x3DCCCCCD}
// PON_FIXTURE capsule: poke=0x4080010C:{0x3E4CCCCD|0x3D4CCCCD}

// Out-of-line operator delete of the memory class 0x22 (the capsule shape's
// allocator); only this file's unwind funclets call it.
// PON_TEST: args=ptr ret=void use=mem poke=0x40000104:{0x30|0xD0}
PON_FUNC(0x000FC687) void hkShape_OperatorDelete_000FC687(void* p) {
    g_hkMemory_0037B1A0->deallocateChunk(p, ((hkReferencedObject*)p)->m_memSizeAndFlags, 0x22);
}

// ---- SX2AnimatedCollector -------------------------------------------------------------------------
// 0x000FC6A1 is ~hkCdPointCollector (also ~SX2AnimatedCollector and
// ~SX2PhantomLimbCollider, folded): config/generated_functions.d.

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000FC6A8) SX2AnimatedCollector::SX2AnimatedCollector() {}

// Remembers the first contact with a new body: the contact position and the
// body's velocity there without its component along the contact normal. The
// body is the owner of body A's root collidable, or of body B's when A's
// belongs to a phantom.
// PON_TEST: conv=thiscall args=0x40000100 ret=void seeds=96
// PON_TEST: poke=0x40000120:0x40100100 poke=0x40000124:0x40200100 poke=0x4010010C:{0|0x40100200}
// PON_TEST: poke=0x4010020C:0 poke=0x40100118:{2|1} poke=0x40100218:{2|1} poke=0x4020010C:{0|0x40200200} poke=0x4020020C:0
// PON_TEST: poke=0x40200118:{1|2} poke=0x40200220:0x40380100 poke=0x40100120:0x40300100 poke=0x40100220:0x40300100 poke=0x40200120:0x40380100
// PON_TEST: poke=0x4F000150:{0|0x40300100|0x40380100} poke=0x4030013C:0x40480100 poke=0x4038013C:0x40480100
// PON_TEST: poke=0x40480100:0x002B2620 poke=0x40000110:{0x3F800000|0xBF3504F3} poke=0x40000114:{0x3F3504F3|0}
// PON_TEST: poke=0x40000118:{0x3E800000|0x3F800000} poke=0x4F000130:{0x40A00000|0xC1200000} poke=0x4F000134:{0x3F000000|0x3DCCCCCD}
// PON_TEST: poke=0x4F000138:{0x3F7FFFFF|0x42C80000} poke=0x4F00013C:{0|0x7FC00000}
PON_FUNC(0x000FC6BE) void SX2AnimatedCollector::addCdPoint(const hkCdPoint& point) {
    const hkCollidable* root = hkGetRootCollidable(point.m_cdBodyA);
    if (root->m_type == 2)
        root = hkGetRootCollidable(point.m_cdBodyB);
    hkWorldObject* body = root->m_owner;
    if (m_body != body) {
        m_normalY = ((const u32*)&point)[5];
        m_body = body;
        m_position = point.m_position;
        ((hkEntity*)body)->m_motion->getPointVelocity(m_position, m_velocity);
        hkQuadReal normal = point.m_normal.m_quad;
        m_normalPart.m_quad = normal;
        f32 d = Dot3(m_velocity.m_quad, normal);
        m_normalPart.m_quad = Splat(d) * m_normalPart.m_quad;
        m_velocity.m_quad = m_velocity.m_quad - m_normalPart.m_quad;
    }
}

// ---- SX2PhantomLimbCollider ---------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000FC76F) SX2PhantomLimbCollider::SX2PhantomLimbCollider() : m_08(1) {}

// Finds, for a penetrating contact, the root collidables of both bodies but
// does nothing with them (whatever used them was compiled out): no effect.
// PON_TEST: conv=thiscall args=0x40000100 ret=void
// PON_TEST: poke=0x40000120:0x40100100 poke=0x40000124:0x40200100 poke=0x4010010C:{0|0x40100200}
// PON_TEST: poke=0x4010020C:0 poke=0x40100118:{2|1} poke=0x40100218:{2|1} poke=0x4020010C:{0|0x40200200} poke=0x4020020C:0
// PON_TEST: poke=0x4000010C:{0xBF800000|0x3F800000|0}
PON_FUNC(0x000FC789) void SX2PhantomLimbCollider::addCdPoint(const hkCdPoint& point) {
    if (0.0f - point.m_position.m_quad[3] > 0.0f) {
        const hkCollidable* root = hkGetRootCollidable(point.m_cdBodyA);
        if (root->m_type == 2)
            hkGetRootCollidable(point.m_cdBodyB);
    }
}

// ---- SX2PenetrationPointCollector (small methods) ------------------------------------------------------
// Prepares a query: `up` is +1 or -1 (the actor's gravity direction), the
// contact summary and the move result are cleared.
// PON_TEST: conv=thiscall args=float ret=void poke=0x4F000178:0x40000100
PON_FUNC(0x000FC7C6) void SX2PenetrationPointCollector::Reset(f32 up) {
    m_up = up;
    m_prevDepth = 0.0f;
    m_maxDepth = 0.0f;
    m_prevFloorDepth = 0.0f;
    m_floorUp = 0.0f;
    m_floorDepth = -1.0f;
    m_result->m_floorMaterial = 0;
    m_result->m_wallMaterial = 0;
    m_result->m_floorMaterial2 = 0;
    m_result->m_wallMaterial2 = 0;
    m_result->m_onGround = 0;
    m_result->m_hitWall = 0;
    m_hit = 0;
    m_fastBody = 0;
    m_earlyOutDistance = 3.40282346638528859812e+38f;
}

// Keeps the previous query's deepest penetration (and its normal) and floor
// depth when they were deeper.
// PON_TEST: conv=thiscall ret=void poke=0x4F000164:{0x3F800000|0|0x7FC00000} poke=0x4F000168:{0x3F000000|0x40000000}
// PON_TEST: poke=0x4F00016C:{0x3F800000|0xBF800000} poke=0x4F000170:{0|0x3F800000|0x7FC00000}
PON_FUNC(0x000FC839) void SX2PenetrationPointCollector::KeepDeepest() {
    if (m_prevDepth > m_maxDepth) {
        m_deepestNormal = m_normal;
        m_maxDepth = m_prevDepth;
    }
    if (m_prevFloorDepth > m_floorDepth)
        m_floorDepth = m_prevFloorDepth;
}

// ---- SX2CharacterPhantom ---------------------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x000FC864) SX2CharacterPhantom::SX2CharacterPhantom(const hkShapePhantomCinfo* info)
    : hkCachingShapePhantom(info) {}

// ---- SX2Physics methods ------------------------------------------------------------------------------------
// They are SX2Physics members (SX2RigidBody.h declares the class); written as
// thiscall functions with the fields read through SX2PhysicsFields.

// Updates the actor's ragdoll, if it has one (m_08 and the second argument).
// PON_TEST: conv=thiscall args=0x40400100,int ret=void poke=0x40400568:0x40500100
// PON_TEST: poke=0x40500140:{0x40600100|0} poke=0x4F000108:{0x3F800000|0x3D088889}
PON_FUNC(0x000FC87C) void __thiscall SX2Physics_UpdateRagdoll(SX2Physics* self, SX2CharacterActor* actor, s32 a2) {
    SX2CharacterRagdoll* ragdoll = actor->m_controller->m_ragdoll;
    if (ragdoll)
        ragdoll->Update_0010BE05(((SX2PhysicsFields*)self)->m_08, a2);
}

// Gives the actor's controller a ragdoll (once).
// PON_TEST: conv=thiscall args=0x40400100 ret=void poke=0x40400568:0x40500100 poke=0x40500140:{0|0|0x40600100}
// PON_TEST: stub=0x00046D5B:{0x40700100|0x40700100|0}
PON_FUNC(0x000FC8A2) void __thiscall SX2Physics_CreateRagdoll(SX2Physics* self, SX2CharacterActor* actor) {
    SX2CharacterController* controller = actor->m_controller;
    if (!controller->m_ragdoll)
        controller->m_ragdoll = new (SX2CHARACTERCONTROLLER_FILE, 0x288) SX2CharacterRagdoll(actor, self);
}

// Deactivates the actor's active ragdoll.
// PON_TEST: conv=thiscall args={0x40400100|0x40400100|0} ret=void poke=0x40400568:{0x40500100|0x40500100|0}
// PON_TEST: poke=0x40500140:{0x40600100|0x40600100|0} poke=0x40600114:{1|0|1}
PON_FUNC(0x000FC900) void __thiscall SX2Physics_DeactivateRagdoll(SX2Physics* self, SX2CharacterActor* actor) {
    if (actor && actor->m_controller && actor->m_controller->m_ragdoll && actor->m_controller->m_ragdoll->m_14)
        actor->m_controller->m_ragdoll->Deactivate_0010B698();
}

// ---- SX2CharacterController (small methods) ------------------------------------------------------------------
// Sets the capsule radius from the actor's scale: (scale + 1 + extra - 0.4) / 100.
// PON_TEST: conv=thiscall args=float ret=void use=ctl
PON_FUNC(0x000FC929) void SX2CharacterController::SetCapsuleTop(f32 extra) {
    m_capsule->m_radius = (m_actor->m_scale + 1.0f + extra - 0.4f) * 0.01f;
}

// Moves the phantom to the matrix's translation (the vector's w is left as it is).
// PON_TEST: conv=thiscall args=ptr ret=void use=ctl poke=0x4F00013C:0x40900100 deref=0x001ACA30:0:12
PON_FUNC(0x000FC95D) void SX2CharacterController::SetPhantomPosition(const Mat4* matrix) {
    hkVector4 position;
    position.m_quad[0] = matrix->m[12];
    position.m_quad[1] = matrix->m[13];
    position.m_quad[2] = matrix->m[14];
    m_phantom->setPosition_001ACA30(position);
}

// PON_TEST: conv=thiscall ret=void use=ctl poke=0x4F00013C:{0x40900100|0}
PON_FUNC(0x000FC99B) void SX2CharacterController::RemovePhantom() {
    if (m_phantom) {
        hkWorld_removePhantom_001A8D10(((SX2PhysicsFields*)m_physics)->m_world, m_phantom);
        m_phantom = NULL;
        m_capsule = NULL;
    }
}

// True when the actor can have a ragdoll (AI +0x250 != -1) and its ragdoll is not active.
// PON_TEST: conv=thiscall ret=bool use=ctl poke=0x4F000144:{0x40400100|0x40400100|0}
// PON_TEST: poke=0x40500350:{0|-1|5} poke=0x4F000140:{0x40A00100|0x40A00100|0} poke=0x40A00114:{0|1}
PON_FUNC(0x000FC9BB) bool SX2CharacterController::IsRagdollIdle() {
    if (m_actor && m_actor->m_ai->m_250 != -1 && m_ragdoll)
        return m_ragdoll->m_14 == 0;
    return false;
}

// PON_TEST: conv=thiscall args={0x40000100|0x4F000100} ret=ptr
PON_FUNC(0x000FC9E3) SX2CharacterMoveResult& SX2CharacterMoveResult::operator=(const SX2CharacterMoveResult& other) {
    m_hitWall = other.m_hitWall;
    m_onGround = other.m_onGround;
    m_floorMaterial = other.m_floorMaterial;
    m_wallMaterial = other.m_wallMaterial;
    m_floorMaterial2 = other.m_floorMaterial2;
    m_wallMaterial2 = other.m_wallMaterial2;
    m_wallNormal = other.m_wallNormal;
    m_floorNormal = other.m_floorNormal;
    m_wallPosition = other.m_wallPosition;
    return *this;
}

// ---- coordinate conversions ----------------------------------------------------------------------------------------
// 0x000FCA44 is hkCdPointCollector's deleting destructor (generated).

// Havok -> game point: (-z, y, x, w) * 100.
// PON_TEST: args=ptr,ptr ret=ptr poke=0x40100100:{0x7FC00001|0x3F8CCCCD|0xC2C80001|0} poke=0x40100104:{0x3DCCCCCD|0x7F800000}
// PON_TEST: poke=0x40100108:{0xFFC00002|0x3EAAAAAB|0x80000000|0x7F7FFFFF} poke=0x4010010C:{0x3F800000|0x7FC00003}
PON_FUNC(0x000FCA6A) hkVector4* HavokToGamePoint(hkVector4* result, const hkVector4* v) {
    hkVector4 t = *v;
    f32 x = t.m_quad[0];
    t.m_quad[0] = t.m_quad[2] * Opaque(-1.0f);
    t.m_quad[2] = x;
    result->m_quad = Splat(100.0f) * t.m_quad;
    return result;
}

// Game -> Havok point: (z, y, -x, w) / 100.
// PON_TEST: args=ptr,ptr ret=ptr poke=0x40100100:{0x7FC00001|0x3F8CCCCD|0xC2C80001|0} poke=0x40100104:{0x3DCCCCCD|0x7F800000}
// PON_TEST: poke=0x40100108:{0xFFC00002|0x3EAAAAAB|0x80000000|0x7F7FFFFF} poke=0x4010010C:{0x3F800000|0x7FC00003}
PON_FUNC(0x000FCABB) hkVector4* GameToHavokPoint(hkVector4* result, const hkVector4* v) {
    hkVector4 t = *v;
    f32 z = t.m_quad[2];
    t.m_quad[2] = t.m_quad[0] * Opaque(-1.0f);
    t.m_quad[0] = z;
    result->m_quad = Splat(0.01f) * t.m_quad;
    return result;
}
// 0x000FCB0C, 0x000FCB31, 0x000FCB56: deleting destructors (generated).

// Only Havok's destructor runs.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000FCB7E) SX2CharacterPhantom::~SX2CharacterPhantom() {}

// Removes the actor's ragdoll from the world, then the controller's phantom.
// PON_TEST: conv=thiscall args=0x40400100 ret=void poke=0x40400568:0x40500100 poke=0x40500140:{0x40600100|0}
// PON_TEST: poke=0x4050013C:{0x40900100|0} poke=0x40500148:0x40700100 poke=0x40700110:0x40800100
PON_FUNC(0x000FCB83) void __thiscall SX2Physics_RemoveRagdoll(SX2Physics* self, SX2CharacterActor* actor) {
    SX2CharacterController* controller = actor->m_controller;
    if (controller->m_ragdoll) {
        controller->m_ragdoll->Remove_0010BDDF();
        controller->RemovePhantom();
    }
}

// PON_TEST: conv=thiscall ret=void use=ctl poke=0x4F000140:{0x40A00100|0} poke=0x4F00013C:{0x40900100|0}
PON_FUNC(0x000FCBA5) SX2CharacterController::~SX2CharacterController() {
    if (m_ragdoll)
        delete m_ragdoll;
    if (m_phantom)
        RemovePhantom();
    m_actor->m_controller = NULL;
}

// Places the capsule's end points: the AI's two capsule points (actor space)
// rotated by the actor's matrix and converted to Havok space, each pulled back
// to within `radius` of the capsule's current end point; the upper one lifted
// by 0.001 (and by 0.02 more, with a warning, when both coincide). Returns the
// larger squared distance (radius^2 for a clamped point). The radius itself is
// then set from the actor's scale.
// PON_TEST: conv=thiscall args=float ret=float seeds=128 use=ctl use=capsule
// PON_TEST: args={0x3F800000|0x3DCCCCCD|0x40A00000|0}
// PON_TEST: execute=0x000FCABB execute=0x001F91A8 deref=0x000FCABB:1:12
PON_FUNC(0x000FCBD8) x87 SX2CharacterController::SetupCapsule(f32 radius) {
    hkVector4 in, tmp;
    const f32* m = m_actor->m_ai->m_matrix.m;
    const Vec3* a = &m_actor->m_ai->m_capsuleA;
    in.m_quad[0] = m[8] * a->z + m[4] * a->y + m[0] * a->x;
    in.m_quad[1] = m[9] * a->z + m[5] * a->y + m[1] * a->x;
    in.m_quad[2] = m[10] * a->z + m[6] * a->y + m[2] * a->x;
    hkVector4 pa = *GameToHavokPoint(&tmp, &in);
    m = m_actor->m_ai->m_matrix.m;
    const Vec3* b = &m_actor->m_ai->m_capsuleB;
    in.m_quad[0] = m[8] * b->z + m[4] * b->y + m[0] * b->x;
    in.m_quad[1] = m[9] * b->z + m[1] * b->x + m[5] * b->y;
    in.m_quad[2] = m[10] * b->z + m[2] * b->x + m[6] * b->y;
    hkVector4 pb = *GameToHavokPoint(&tmp, &in);
    pb.m_quad[1] = pb.m_quad[1] + 0.001f;

    hkQuadReal d = pa.m_quad - m_capsule->m_vertexA.m_quad;
    f32 distSq = Dot3(d, d);
    f32 radiusSq = radius * radius;
    f32 result = distSq;
    if (distSq > radiusSq) {
        f32 s = (f32)(radius / Sqrt_x87(distSq));
        hkQuadReal va = m_capsule->m_vertexA.m_quad;
        pa.m_quad = Splat(s) * (pa.m_quad - va) + va;
        result = radiusSq;
    }
    d = pb.m_quad - m_capsule->m_vertexB.m_quad;
    f32 distSqB = Dot3(d, d);
    if (distSqB > radiusSq) {
        f32 s = (f32)(radius / Sqrt_x87(distSqB));
        hkQuadReal vb = m_capsule->m_vertexB.m_quad;
        pb.m_quad = Splat(s) * (pb.m_quad - vb) + vb;
        distSqB = radiusSq;
    }
    if (distSqB > result)
        result = distSqB;
    d = pb.m_quad - pa.m_quad;
    if (Dot3(d, d) <= 1e-8f) {
        pb.m_quad = pb.m_quad + (hkQuadReal){0.0f, 0.02f, 0.0f, 0.0f};
        RimTrace("Character capsule is equivalent to a sphere could cause issues when processing collisions.\n");
    }
    m_capsule->m_vertexA = pa;
    ((u32*)&m_capsule->m_vertexA)[3] = *(u32*)&m_capsule->m_radius;
    m_capsule->m_vertexB = pb;
    ((u32*)&m_capsule->m_vertexB)[3] = *(u32*)&m_capsule->m_radius;
    SetCapsuleTop(0.0f);
    return (x87)result;
}

// The controller's position from the actor's (AI matrix translation, w = 1).
// PON_TEST: conv=thiscall ret=void use=ctl deref=0x000FCABB:1:16
// PON_TEST: poke=0x405001B0:{0x42C80000|0xC3480000} poke=0x405001B4:{0x41200000|0x3F800001} poke=0x405001B8:{0|0x447A0000}
PON_FUNC(0x000FCF5A) void SX2CharacterController::SetPositionFromActor() {
    hkVector4 position;
    const f32* t = &m_actor->m_ai->m_matrix.m[12];
    position.m_quad[0] = t[0];
    position.m_quad[1] = t[1];
    position.m_quad[2] = t[2];
    position.m_quad[3] = 1.0f;
    hkVector4 tmp;
    m_position = *GameToHavokPoint(&tmp, &position);
}

// For each dynamic body the last move touched: when the actor is strong
// enough (AI +0x294 > 1) and is not the player in state +0x474, hurts the
// actor (effect 0x63B, damage from the grenade stats scaled down for light
// bodies) unless the body's property 0x8B070F selects a table entry <= -300;
// then clears the body's "touched" flag and, unless its object's flag bit 1 is
// set, calls 0x001A6310 on it with SX2Physics +0xF4.
// PON_TEST: conv=thiscall ret=void seeds=128 use=ctl poke=0x0030BD38:0x40B00100 poke=0x0030BD3C:{0|1|2}
// PON_TEST: poke=0x40B00100:0x40C00100 poke=0x40B00104:0x40D00100 poke=0x40500394:{0x40000000|0x3F800000|0x3F000000}
// PON_TEST: stub=0x000AF083:{0|1|1} poke=0x40400574:{0|1} stub=0x000FA44A:0x4E000200 poke=0x4E000200:{0|1}
// PON_TEST: stub=0x000FA412:0x4E000300 poke=0x4E000300:{0|1|2} poke=0x4040026C:0x40E00100 poke=0x40E0015C:0x40F00100 poke=0x40F00198:{0|1}
// PON_TEST: poke=0x002FD2EC:{0xFED4|0xFED5} poke=0x002FD300:{0x8000|5} poke=0x002FD2FE:{0|0xFE00}
// PON_TEST: poke=0x40C0013C:0x40880100 poke=0x40D0013C:0x40880100 poke=0x4088012C:{0|0x3E000000|0x3C000000}
// PON_TEST: poke=0x002EB710:0x41000000 poke=0x41001430:{100|7|-3} poke=0x405006F0:0x41100000
// PON_TEST: poke=0x40C001D8:{0|1} poke=0x40D001D8:{1|0} poke=0x40C00100:0x0029FB64 poke=0x40D00100:0x0029FB64
// PON_TEST: stub=0x0010D630:0x41200100 poke=0x41200180:0x41300100 poke=0x41300120:{0|0x40000000|0x40400000|0x3F800000}
// PON_TEST: poke=0x406001F4:{5|0x123} execute=0x000FA33E deref=0x41100000:2:4
PON_FUNC(0x000FCFBD) void SX2CharacterController::HurtTouchedBodies() {
    for (s32 i = 0; i < g_penetrationCollector.m_bodies.m_size; i++) {
        SX2CharacterAI* ai = m_actor->m_ai;
        if (ai && ai->m_294 > 1.0f && !(m_actor->IsPlayer_000AF083() && m_actor->m_474)) {
            hkBool has;
            if (*g_penetrationCollector.m_bodies.m_data[i]->hasProperty(&has, 0x8B070F)) {
                hkPropertyValue v;
                u32 value = hkWorldObject_getProperty_000FA412(g_penetrationCollector.m_bodies.m_data[i], &v, 0x8B070F)->m_data;
                s32 base = m_actor->m_brain->m_5C->m_98;
                if (g_s16Table_002FD2EC[base + value * 10] <= -300)
                    continue;
            }
            m_actor->m_ai->PlayEffect_00080328(0x63B, 20.0f, -180.0f);
            f32 mass = (f32)g_penetrationCollector.m_bodies.m_data[i]->m_motion->getMass();
            f32 damage = (f32)*(s32*)(g_grenadeStats_002EB710 + 0x1330);
            if (6.0f > (x87)mass)
                damage *= 0.1f;
            else if (31.0f > mass)
                damage *= 0.25f;
            s32 amount = (s32)damage;
            SX2CharacterAI* hurt = m_actor->m_ai;
            hurt->m_hurt(g_hurtType_002D0668, hurt, &amount);
        }
        SX2ObjectBody* body = (SX2ObjectBody*)g_penetrationCollector.m_bodies.m_data[i];
        if (body->m_touched) {
            body->m_touched = 0;
            SX2ObjectBody* b = (SX2ObjectBody*)g_penetrationCollector.m_bodies.m_data[i];
            SX2LoadedObject* object = (SX2LoadedObject*)b->GetLoadedObject();
            if (!((s32)object->m_80->m_flags & 2))
                hkEntity_Fn_001A6310(g_penetrationCollector.m_bodies.m_data[i], ((SX2PhysicsFields*)m_physics)->m_F4);
        }
    }
}

// Turns the contacts of the last penetration query (positions, velocities,
// normals of g_penetrationCollector) into a correction: for every contact
// moving fast enough, a push direction (away from the contact point, or along
// the velocity when the point is at the position), scaled velocities for
// steep contacts, a lift from ceiling contacts, and the components against
// the current displacement removed when `moving`; `move` is rebuilt from the
// last such contact. Returns whether any contact counted (else the stored
// velocity is cleared); the result is damped by the frame time and the
// velocity change, and the lift added.
// PON_FIXTURE pen: poke=0x0030BD68:0x40B00100 poke=0x0030BD74:0x40C00100 poke=0x0030BD80:0x40D00100
// PON_FIXTURE pen: poke=0x40B00100:{0x3F800000|0|0x3DCCCCCD} poke=0x40B00104:{0x3F000000|0xBF800000} poke=0x40B00108:{0|0x40000000}
// PON_FIXTURE pen: poke=0x40B0010C:{0x3C23D70A|0x3F000000} poke=0x40C00100:{0x3F800000|0x38D1B717|0}
// PON_FIXTURE pen: poke=0x40C00104:{0xBF000000|0|0x3E800000} poke=0x40C00108:{0x3E99999A|0|0xC0000000}
// PON_FIXTURE pen: poke=0x40D00104:{0x3F800000|0x3E000000|0xBF6B851F|0xBF800000|0x3F347AE1|0x3F34FDF4} poke=0x40D00100:{0|0x3F000000}
// PON_FIXTURE pen: poke=0x40D00108:{0x3F000000|0} poke=0x40B00110:{0x3F800001|0x3E800000} poke=0x40B00114:{0x3F000000|0x40000000}
// PON_FIXTURE pen: poke=0x40B00118:{0|0xBF800000} poke=0x40C00110:{0x3F000000|0} poke=0x40C00114:{0xBF800000|0x40400000}
// PON_FIXTURE pen: poke=0x40C00118:{0x3E800000|0} poke=0x40D00110:{0|0x3F800000} poke=0x40D00114:{0xBF7FFFFF|0x3F3504F3}
// PON_FIXTURE pen: poke=0x40D00118:{0x3E800000|0} poke=0x0030BD6C:{0|1|2|2|2}
// PON_FIXTURE pen: poke=0x0037B7C0:{0|0x3C23D70A} poke=0x0037B7C4:{0|0x3D4CCCCD} poke=0x0037B7C8:0 poke=0x0037B7CC:0
// PON_FIXTURE pen: poke=0x002EEC5C:0x40E00100 poke=0x40E003B0:{0x3F800000|0x40000000}
// PON_TEST: conv=thiscall args=0x40000100,0x40100100,{0|1},0x40200100 ret=bool seeds=160 use=pen
// PON_TEST: poke=0x40100100:{0|0x3F800000} poke=0x40100104:{0|0x3F000000} poke=0x40100108:{0|0x3E800000}
// PON_TEST: poke=0x40200100:{0x3F800000|0xBF800000|0} poke=0x40200104:{0|0x3F800000} poke=0x40200108:{0x3F000000|0xBF000000}
// PON_TEST: poke=0x4F000120:{0x3F800000|0} poke=0x4F000124:{0|0x3E800000} poke=0x4F000128:{0x3D4CCCCD|0}
// PON_TEST: execute=0x001F9F1B
PON_FUNC(0x000FD163) bool SX2CharacterController::ResolvePenetrations(hkVector4* move, const hkVector4* position,
                                                                    bool moving, const hkVector4* displacement) {
    move->m_quad[0] = 0.0f;
    move->m_quad[1] = 1e-4f;
    move->m_quad[2] = 0.0f;
    move->m_quad[3] = 0.0f;
    hkVector4 lift = g_hkVector4_0037B7C0;
    u8 any = 0;
    hkVector4 v, vdir;
    for (s32 i = 0; i < g_penetrationCollector.m_positions.m_size; i++) {
        v = g_penetrationCollector.m_velocities.m_data[i];
        hkQuadReal vv = v.m_quad * v.m_quad;
        f32 speedSq = vv[2] + (vv[1] + vv[0]);
        if (!(speedSq > 1e-4f))
            continue;
        hkQuadReal toPoint = g_penetrationCollector.m_positions.m_data[i].m_quad - position->m_quad;
        hkQuadReal tt = toPoint * toPoint;
        f32 distSq = tt[2] + (tt[1] + tt[0]);
        hkQuadReal dir;
        if (distSq > 1e-4f) {
            f32 lenSq = tt[2] + (tt[1] + tt[0]);
            dir = Splat(RsqrtNewton(lenSq)) * toPoint;
        } else {
            f32 lenSq = vv[2] + (vv[1] + vv[0]);
            dir = Splat(RsqrtNewton(lenSq)) * v.m_quad;
        }
        f32 normalY = g_penetrationCollector.m_normals.m_data[i].m_quad[1];
        vdir.m_quad = v.m_quad * Splat(RsqrtEstimate(vv[2] + (vv[1] + vv[0])));
        if (0.707 > (double)normalY) {
            f32 c = Dot3(dir, vdir.m_quad);
            f32 absC = (f32)Fabs_x87(c);
            v.m_quad = Splat(absC) * v.m_quad;
        }
        if (!(Dot3(v.m_quad, v.m_quad) > 1e-4f))
            continue;
        if (-0.707 > (double)vdir.m_quad[1]) {
            f32 h = g_penetrationCollector.m_positions.m_data[i].m_quad[3] - 0.01f;
            lift.m_quad = lift.m_quad + Splat(h) * g_penetrationCollector.m_normals.m_data[i].m_quad;
        }
        if (moving) {
            hkQuadReal d = displacement->m_quad;
            f32 a = Dot3(d, v.m_quad);
            f32 b = Dot3(d, lift.m_quad);
            if (0.0f > a)
                v.m_quad = v.m_quad + Splat(0.0f - a) * d;
            if (0.0f > b)
                lift.m_quad = lift.m_quad + Splat(0.0f - b) * d;
        }
        hkQuadReal m = move->m_quad;
        hkQuadReal mm = m * m;
        f32 lenSq = mm[2] + (mm[1] + mm[0]);
        f32 s = RsqrtNewton(lenSq);
        f32 len = lenSq * s;
        move->m_quad = Splat(s) * move->m_quad;
        f32 d = Dot3(v.m_quad, move->m_quad);
        if ((x87)len > Fabs_x87(d))
            move->m_quad = Splat(len) * move->m_quad + (v.m_quad + Splat(d) * move->m_quad);
        else
            *move = v;
        any = 1;
    }
    if (!any) {
        m_velocity.m_quad = Splat(0.0f);
        return any;
    }
    if (move->m_quad[1] > 0.0f)
        move->m_quad[1] = 0.0f;
    move->m_quad = Splat(g_viewport_002EEC5C->m_2B0 * (1.0f / 60.0f)) * move->m_quad;
    hkQuadReal old = m_velocity.m_quad;
    m_velocity = *move;
    hkQuadReal change = Splat(g_viewport_002EEC5C->m_2B0 * (1.0f / 60.0f)) * (move->m_quad - old);
    move->m_quad = move->m_quad + change + lift.m_quad;
    return any;
}

// The ragdoll root body's position, in game space.
// PON_TEST: conv=thiscall args=ptr ret=void use=ctl poke=0x4F000140:0x40A00100 poke=0x40A0012C:0x40B00100
// PON_TEST: poke=0x40B00114:0x40C00100 deref=0x000FCA6A:1:16
PON_FUNC(0x000FD6C0) void SX2CharacterController::GetRagdollPosition(Vec3* out) {
    hkVector4 p = *(const hkVector4*)(m_ragdoll->m_root->m_collidable.m_motion + 0x50);
    hkVector4 tmp;
    hkVector4 g = *HavokToGamePoint(&tmp, &p);
    out->x = g.m_quad[0];
    out->y = g.m_quad[1];
    out->z = g.m_quad[2];
}

// Out-of-line ~hkArray<hkVector4> (only unwind funclets use it).
// PON_TEST: conv=thiscall ret=void use=mem poke=0x4F000108:{0|8|0x80000004|-1}
PON_FUNC(0x000FD71C) void __thiscall hkArrayVector4_Destroy_000FD71C(hkArray<hkVector4>* array) {
    if (array->m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(array->m_data, (array->m_capacityAndFlags & 0x7FFFFFFF) << 4,
                                             HK_MEMCLASS_ARRAY);
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000FD740) SX2PenetrationPointCollector::SX2PenetrationPointCollector() {
    m_moving = 0;
    m_fastBody = 0;
    m_bodies.m_data = NULL;
    m_bodies.m_size = 0;
    m_bodies.m_capacityAndFlags = 0x80000000;
    m_bodyPoints.m_data = NULL;
    m_bodyPoints.m_size = 0;
    m_bodyPoints.m_capacityAndFlags = 0x80000000;
    m_bodyVelocities.m_data = NULL;
    m_bodyVelocities.m_size = 0;
    m_bodyVelocities.m_capacityAndFlags = 0x80000000;
    m_keyframed.m_data = NULL;
    m_keyframed.m_size = 0;
    m_keyframed.m_capacityAndFlags = 0x80000000;
    m_positions.m_data = NULL;
    m_positions.m_size = 0;
    m_positions.m_capacityAndFlags = 0x80000000;
    m_velocities.m_data = NULL;
    m_velocities.m_size = 0;
    m_velocities.m_capacityAndFlags = 0x80000000;
    m_normals.m_data = NULL;
    m_normals.m_size = 0;
    m_normals.m_capacityAndFlags = 0x80000000;
    m_speed = 0.0f;
    m_displacement.m_quad = Splat(0.0f);
}

// The material of a contact's body B: from the level mesh's tables when B is
// a level triangle (shape key set, parent shape = the level shape).
static inline bool IsLevelTriangle(const hkCollidable* b) {
    return b->m_shapeKey != (u32)-1 &&
           b->m_parent->m_shape == g_gamePointersView_002EEC54->m_collision->m_mesh->GetShape_000F584B();
}

// One contact of the character's capsule. Bodies of type 3/4 are pushed (when
// m_pushes), type 8 bodies are pushed and, when moving fast, remembered;
// keyframed bodies are recorded (position with negated distance, velocity,
// normal) for ResolvePenetrations; the contact normal bends the accumulated
// normal; floor (m_up * normal.y > 0.6068) and wall (> -0.707) contacts fill
// the move result.
// PON_FIXTURE pt: poke=0x40000100:{0x3F800000|0xBF000000} poke=0x40000104:{0x3F000000|0} poke=0x40000108:{0|0x40000000}
// PON_FIXTURE pt: poke=0x4000010C:{0xBD000000|0xBF800000|0x3C000000|0} poke=0x40000110:{0|0xBE99999A|0x3F3504F3}
// PON_FIXTURE pt: poke=0x40000114:{0x3F800000|0x3F800000|0x3F3504F3|0xBF800000|0x3E000000|0xBF4CCCCD} poke=0x40000118:{0|0x3F000000}
// PON_FIXTURE pt: poke=0x40000120:0x40100100 poke=0x40000124:0x40200100 poke=0x4010010C:{0|0x40100200} poke=0x40100118:{1|2}
// PON_FIXTURE pt: poke=0x4010020C:0 poke=0x40100218:{1|2} poke=0x40100220:0x40300100
// PON_FIXTURE pt: poke=0x40100120:0x40300100 poke=0x4020010C:0x40200200 poke=0x4020020C:0 poke=0x40200218:1
// PON_FIXTURE pt: poke=0x40200220:0x40300100 poke=0x40200104:{-1|3|5} poke=0x40200200:{0x40700100|0x40700200}
// PON_FIXTURE body: poke=0x403001A0:{8|8|3|4|8|1} poke=0x4030013C:0x40400100 poke=0x40400100:0x002B2620
// PON_FIXTURE body: poke=0x403001D8:{1|0} poke=0x403001DC:{1|0} poke=0x403001E0:{0x41200000|0x3F800000}
// PON_FIXTURE body: poke=0x4040012C:{0x3E000000|0} poke=0x40400140:{0x40C00000|0x3F800000} poke=0x40400144:{0|0x40400000}
// PON_FIXTURE body: poke=0x40300100:{0x0029FB64|0x0029FA9C} poke=0x40300134:{0|1|1} poke=0x40300130:0x40500100
// PON_FIXTURE body: poke=0x40500100:{0x000000C9|0x000000C9|0x8B070F} poke=0x40500104:3
// PON_FIXTURE col: poke=0x4F000184:{0|1} poke=0x4F000185:{0|1} poke=0x4F000164:{0x3F800000|0} poke=0x4F000168:{0|0x3F000000}
// PON_FIXTURE col: poke=0x4F000170:{0xBF800000|0x3F800000} poke=0x4F000174:{0|0x3F7FFFFF} poke=0x4F000180:{0x3F800000|0xBF800000}
// PON_FIXTURE col: poke=0x4F000178:0x40600100 poke=0x4F00017C:{1|1|0} poke=0x4F000160:{0|1|1} poke=0x4F000140:{0x3E800000|0|0x3A83126F|0x41200000}
// PON_FIXTURE body: poke=0x40400180:{0x3F800000|0xBF800000|0} poke=0x40400188:{0x3F000000|0xBF800000} poke=0x40400194:{0x3F800000|0xBE800000}
// PON_FIXTURE col: poke=0x4F000130:{0x3F1D70A4|0|0x3F1D70A4} poke=0x4F000134:{0xBF4CCCCD|0xBF800000|0xBF4CCCCD|0x3F800000}
// PON_FIXTURE col: poke=0x4F000138:{0x3EAAAAAB|0|0x3EAAAAAB}
// PON_FIXTURE col: poke=0x4F000150:{0x3F800000|0|0xBF800000} poke=0x4F000158:{0|0x3F800000} poke=0x4F0001CC:{1|2|0x80000002}
// PON_FIXTURE col: poke=0x4F00018C:{0|1} poke=0x4F000190:{0|8|0x80000004} poke=0x4F000188:0x40800100
// PON_FIXTURE col: poke=0x4F0001C8:{1|2} poke=0x4F0001C4:0x40900100 poke=0x0030BE30:{0|0|1}
// PON_FIXTURE lvl: poke=0x002EEC54:0x40A00100 poke=0x40A002BC:0x40A00200 poke=0x40A00204:0x40A00300
// PON_FIXTURE lvl: poke=0x40A0032C:0x40700100 poke=0x40A00328:0x40B00100 poke=0x40A00330:0x40B00200
// PON_TEST: conv=thiscall args=0x40000100 ret=void seeds=1024 use=pt use=body use=col use=lvl
// PON_TEST: execute=0x001F9F1B execute=0x000FA33E execute=0x000FA370 execute=0x001A61F0 execute=0x000FE23F execute=0x000FCA6A
// PON_TEST: stub=0x001ACCA0:{6|2|6|7} execute=0x001B38E0 execute=0x000FA44A execute=0x000F584B deref=0x001B4040:0:16 deref=0x001B40C0:0:16
PON_FUNC(0x000FD7D9) void SX2PenetrationPointCollector::addCdPoint(const hkCdPoint& point) {
    m_hit = 1;
    g_statPenetrationPoints_002EF6E4++;
    f32 depth = 0.0f - point.m_position.m_quad[3];
    const hkCollidable* root = hkGetRootCollidable(point.m_cdBodyA);
    if (root->m_type == 2)
        root = hkGetRootCollidable(point.m_cdBodyB);
    SX2RigidBody* body = (SX2RigidBody*)root->m_owner;
    s32 type = body->m_type;
    if (type == 4 || type == 3) {
        if (!m_pushes)
            return;
        f32 force = 0.0f;
        f32 mass = (f32)body->m_motion->getMass();
        if (!((x87)mass > 0.0L))
            return;
        if (m_moving) {
            if (m_speed > 0.0f) {
                f32 t = m_speed * g_pushSpeedScale;
                f32 cap = g_pushMaxForce;
                if (!(cap > t))
                    t = cap;
                force = t * (mass * (1.0f / 15.0f));
            }
        } else {
            f32 k = (f32)(Fabs_x87(-10.0) * 5.0f);
            f32 e;
            if ((x87)0.125f > Fabs_x87(point.m_position.m_quad[3]))
                e = (f32)Fabs_x87(point.m_position.m_quad[3]);
            else
                e = 0.125f;
            force = (e * 20.0f + 1.0f) * k;
        }
        hkVector4 n = point.m_normal;
        n.m_quad[1] = n.m_quad[1] * 0.1f;
        hkVector4 impulse;
        impulse.m_quad = Splat(0.0f - force) * n.m_quad;
        body->activateIfInIsland();
        body->m_motion->applyForceAtPoint(impulse, point.m_position);
        if (!m_moving)
            return;
        if (!(m_speed > 0.001f))
            return;
        hkBool spins;
        if (!*body->hasProperty(&spins, 0xC9))
            return;
        hkQuadReal up = {0.0f, 1.0f, 0.0f, 0.0f};
        __asm__("" : "+x"(up));
        hkMotionEx* motion = (hkMotionEx*)body->m_motion;
        hkQuadReal axis = motion->m_80.m_quad;
        hkQuadReal axisZXY = __builtin_shufflevector(axis, axis, 2, 0, 1, 3);
        hkQuadReal axisYZX = __builtin_shufflevector(axis, axis, 1, 2, 0, 3);
        f32 dd = Dot3(motion->m_90.m_quad, up);
        x87 absDd = Fabs_x87(dd);
        hkQuadReal cross = __builtin_shufflevector(up, up, 1, 2, 0, 3) * axisZXY -
                           __builtin_shufflevector(up, up, 2, 0, 1, 3) * axisYZX;
        f32 side = Dot3(m_displacement.m_quad, cross);
        f32 spin = g_pushSpinScale * (f32)absDd;
        if (side > 0.0f)
            spin = spin * force * Opaque(-1.0f);
        else
            spin = spin * force;
        hkVector4 torque;
        torque.m_quad = Splat(spin) * axis;
        body->activateIfInIsland();
        ((hkMotionEx*)body->m_motion)->applyAngularImpulse(torque);
        return;
    }
    if (type == 8) {
        SX2ObjectBody* object = (SX2ObjectBody*)body;
        if (!m_fastBody && object->m_canBreak) {
            hkVector4 pv;
            body->m_motion->getPointVelocity(point.m_position, pv);
            hkQuadReal q = Splat(100.0f) * pv.m_quad;
            if (Dot3(q, q) > object->m_breakSpeedSq)
                m_fastBody = 1;
        }
        if (body->m_motion->getMass() > 0.0L) {
            if (object->m_touched) {
                hkQuadReal lv = body->m_motion->m_linearVelocity.m_quad;
                if (Dot3(lv, lv) > 25.0f) {
                    s32 index = -1;
                    for (s32 j = 0; j < m_bodies.m_size; j++) {
                        if (m_bodies.m_data[j] == body) {
                            index = j;
                            break;
                        }
                    }
                    if (index == -1) {
                        PushBack(m_bodies, (hkRigidBody*)body);
                        PushBack(m_bodyPoints, point.m_position);
                        hkMotion* motion = body->m_motion;
                        PushBack(m_bodyVelocities, motion->m_linearVelocity);
                    }
                }
            }
            f32 k = (f32)(Fabs_x87(-10.0) * 5.0f);
            f32 e;
            if ((x87)0.125f > Fabs_x87(point.m_position.m_quad[3]))
                e = (f32)Fabs_x87(point.m_position.m_quad[3]);
            else
                e = 0.125f;
            f32 force = (e * 5.0f + 1.0f) * k;
            hkVector4 impulse;
            impulse.m_quad = Splat(0.0f - force) * point.m_normal.m_quad;
            body->activateIfInIsland();
            body->m_motion->applyForceAtPoint(impulse, point.m_position);
        }
    }
    if (body->m_motion->getType() == 6) {
        PushBack(m_keyframed, (hkRigidBody*)body);
        hkVector4 p = point.m_position;
        p.m_quad[3] = 0.0f - p.m_quad[3];
        PushBack(m_positions, p);
        hkVector4 pv;
        body->m_motion->getPointVelocity(point.m_position, pv);
        PushBack(m_velocities, pv);
        PushBack(m_normals, point.m_normal);
    }
    if (!g_characterQuery_0030BE30 && m_prevDepth > depth) {
        hkQuadReal n = point.m_normal.m_quad;
        f32 dt = m_normal.m_quad[1] * n[1] + m_normal.m_quad[2] * n[2] + m_normal.m_quad[0] * n[0];
        if (0.0f > dt) {
            f32 ny = n[1] * dt;
            f32 nz = n[2] * dt;
            f32 nx = n[0] * dt;
            m_normal.m_quad[0] = m_normal.m_quad[0] - nx;
            m_normal.m_quad[1] = m_normal.m_quad[1] - ny;
            m_normal.m_quad[2] = m_normal.m_quad[2] - nz;
            f32 len = SqrtSS(Dot3(m_normal.m_quad, m_normal.m_quad));
            if (len > 0.0f) {
                m_normal.m_quad = Splat(1.0f / len) * m_normal.m_quad;
                m_prevDepth = len * m_prevDepth;
            } else {
                m_prevDepth = 0.0f;
            }
        }
    }
    if (depth > m_maxDepth) {
        m_deepestNormal = point.m_normal;
        m_maxDepth = depth;
    }
    f32 up = m_up * point.m_normal.m_quad[1];
    if (up > 0.6068f) {
        if (up > m_floorUp) {
            hkVector4 n = point.m_normal;
            hkVector4 tmp;
            hkVector4 g = *HavokToGameDirection(&tmp, &n);
            m_result->m_floorNormal.x = g.m_quad[0];
            m_result->m_floorNormal.y = g.m_quad[1];
            m_result->m_floorNormal.z = g.m_quad[2];
            m_floorUp = up;
        }
        if (depth > m_floorDepth)
            m_floorDepth = depth;
        m_result->m_onGround = 1;
        if (IsLevelTriangle(point.m_cdBodyB)) {
            SX2LevelMesh* mesh = g_gamePointersView_002EEC54->m_collision->m_mesh;
            m_result->m_floorMaterial = mesh->m_materials[point.m_cdBodyB->m_shapeKey];
            mesh = g_gamePointersView_002EEC54->m_collision->m_mesh;
            m_result->m_floorMaterial2 = mesh->m_materials2[point.m_cdBodyB->m_shapeKey];
        } else {
            m_result->m_floorMaterial = body->vf15();
        }
        hkVector4* velocity = &m_animatedVelocity;
        velocity->m_quad = Splat(0.0f);
        if (body->m_type == 8) {
            if (body->m_motion->getType() == 6)
                *velocity = m_velocities.m_data[m_velocities.m_size - 1];
            else
                body->m_motion->getPointVelocity(point.m_position, *velocity);
            hkQuadReal n = point.m_normal.m_quad;
            f32 d = Dot3(velocity->m_quad, n);
            velocity->m_quad = velocity->m_quad - Splat(d) * n;
        }
        return;
    }
    if (!(up > -0.707f))
        return;
    if (IsLevelTriangle(point.m_cdBodyB)) {
        SX2LevelMesh* mesh = g_gamePointersView_002EEC54->m_collision->m_mesh;
        m_result->m_wallMaterial = mesh->m_materials[point.m_cdBodyB->m_shapeKey];
        mesh = g_gamePointersView_002EEC54->m_collision->m_mesh;
        m_result->m_wallMaterial2 = mesh->m_materials2[point.m_cdBodyB->m_shapeKey];
    } else {
        m_result->m_wallMaterial = body->vf15();
    }
    m_result->m_hitWall = 1;
    hkVector4 n = point.m_normal;
    hkVector4 tmp;
    hkVector4 g = *HavokToGameDirection(&tmp, &n);
    m_result->m_wallNormal.x = g.m_quad[0];
    m_result->m_wallNormal.y = g.m_quad[1];
    m_result->m_wallNormal.z = g.m_quad[2];
    hkVector4 p = point.m_position;
    hkVector4 tmp2;
    hkVector4 gp = *HavokToGamePoint(&tmp2, &p);
    m_result->m_wallPosition.x = gp.m_quad[0];
    m_result->m_wallPosition.y = gp.m_quad[1];
    m_result->m_wallPosition.z = gp.m_quad[2];
}

// Havok -> game direction: (-z, y, x, w).
// PON_TEST: args=ptr,ptr ret=ptr poke=0x40100100:{0x7FC00001|0x3F8CCCCD|0xC2C80001|0} poke=0x40100104:{0x3DCCCCCD|0x7F800000}
// PON_TEST: poke=0x40100108:{0xFFC00002|0x3EAAAAAB|0x80000000|0x7F7FFFFF} poke=0x4010010C:{0x3F800000|0x7FC00003}
PON_FUNC(0x000FE23F) hkVector4* HavokToGameDirection(hkVector4* result, const hkVector4* v) {
    hkVector4 t = *v;
    f32 x = t.m_quad[0];
    t.m_quad[0] = t.m_quad[2] * Opaque(-1.0f);
    t.m_quad[2] = x;
    *result = t;
    return result;
}

// Frees an array's storage (unless not owned) and leaves it empty, not owning.
template <class T>
static inline void ClearAndDeallocate(hkArray<T>& a) {
    if ((a.m_capacityAndFlags & 0x80000000) == 0)
        g_hkMemory_0037B1A0->deallocateChunk(a.m_data, (a.m_capacityAndFlags & 0x7FFFFFFF) * sizeof(T),
                                             HK_MEMCLASS_ARRAY);
    a.m_data = NULL;
    a.m_size = 0;
    a.m_capacityAndFlags = 0x80000000;
}
// The array's destructor as inlined into ~SX2PenetrationPointCollector.
template <class T>
static inline void Deallocate(hkArray<T>& a) {
    if ((a.m_capacityAndFlags & 0x80000000) == 0)
        g_hkMemory_0037B1A0->deallocateChunk(a.m_data, (a.m_capacityAndFlags & 0x7FFFFFFF) * sizeof(T),
                                             HK_MEMCLASS_ARRAY);
}

// PON_FIXTURE arrays: poke=0x4F000190:{0x80000000|4|0x7FFFFFFF} poke=0x4F00019C:{4|0x80000010|0}
// PON_FIXTURE arrays: poke=0x4F0001A8:{0x80000000|2} poke=0x4F0001B4:{3|0x80000000} poke=0x4F0001C0:{0x80000001|7}
// PON_FIXTURE arrays: poke=0x4F0001CC:{1|0x80000000} poke=0x4F0001D8:{0x80000000|9}
// PON_TEST: conv=thiscall ret=void use=mem use=arrays
PON_FUNC(0x000FE27E) void SX2PenetrationPointCollector::ClearBodies() {
    ClearAndDeallocate(m_bodies);
    ClearAndDeallocate(m_bodyPoints);
    ClearAndDeallocate(m_bodyVelocities);
}

// PON_TEST: conv=thiscall ret=void use=mem use=arrays
PON_FUNC(0x000FE334) void SX2PenetrationPointCollector::ClearContacts() {
    ClearAndDeallocate(m_keyframed);
    ClearAndDeallocate(m_positions);
    ClearAndDeallocate(m_velocities);
    ClearAndDeallocate(m_normals);
}

// PON_TEST: conv=thiscall ret=void use=mem use=arrays
PON_FUNC(0x000FE41F) SX2PenetrationPointCollector::~SX2PenetrationPointCollector() {
    Deallocate(m_normals);
    Deallocate(m_velocities);
    Deallocate(m_positions);
    Deallocate(m_keyframed);
    Deallocate(m_bodyVelocities);
    Deallocate(m_bodyPoints);
    Deallocate(m_bodies);
}

// One move of the phantom from `from` to `to` (Havok space): up to four times,
// query the phantom's penetrations (the controller's own query, then the pair
// function against the level background), clamp the deepest penetration to a
// size from the actor's scale and push the target out along the deepest
// normal, keeping the step's length (the component of the lost length is
// added back perpendicular to the normal). The first pass also asks
// ResolvePenetrations for a correction of moving contacts, added at the end.
// The result is stored in *out; the touched bodies are processed. Always
// returns false.
// PON_FIXTURE step: poke=0x4060010C:0x40600200 poke=0x40600110:0x40700100 poke=0x40600114:{0x40B00100|0x40B00100|0}
// PON_FIXTURE step: poke=0x4F00013C:0x40900100 poke=0x4090010C:0x40C00100 poke=0x40B0010C:0x40C00200
// PON_FIXTURE step: poke=0x40C00100:0x002B1698 poke=0x40C00200:0x002B1698 poke=0x407001C8:0x40D00100
// PON_FIXTURE step: poke=0x407001CC:0x40D10000 poke=0x40D0228C:0x00ABC000 poke=0x40500330:{0x3F800000|0xBF800000}
// PON_FIXTURE step: poke=0x002EEC5C:0x40E00100 poke=0x40E003B0:{0x3F800000|0x3F000000} poke=0x40900100:0x0029EE08
// PON_TEST: conv=thiscall args=0x40000100,0x40100100,0x40200100 ret=bool seeds=128 use=ctl use=mem use=step
// PON_TEST: poke=0x404002AC:{0x41200000|0x40A00000|0x3F800000} execute=0x000FC839
// PON_TEST: poke=0x40000100:{0|0x3F800000} poke=0x40000104:{0|0x3E800000} poke=0x40000108:0
// PON_TEST: poke=0x40100100:{0x3F000000|0x40000000} poke=0x40100104:{0|0x3E800000} poke=0x40100108:{0x3F000000|0}
// PON_TEST: deref=0x00ABC000:3:0xE0 deref=0x001ACA30:0:16 deref=0x000FD163:0:16 deref=0x000FD163:1:16 deref=0x000FD163:3:16
// PON_TEST: stub=0x0019C090:0 stub=0x000FD163:{0|1}
// PON_TEST: poke=0x0030BD18:{0x3F800000|0x3C23D70A|0} poke=0x0030BD20:{0x3F800000|0} poke=0x0030BCD0:{0x3F800000|0}
// PON_TEST: poke=0x0030BCD4:{0|0x3F800000} poke=0x0030BCD8:{0x3E800000|0} poke=0x0030BD34:{0|1}
PON_FUNC(0x000FE5A5) bool SX2CharacterController::Step(const hkVector4* from, const hkVector4* to, hkVector4* out) {
    SX2PhysicsFields* physics = (SX2PhysicsFields*)m_physics;
    if (!physics->m_background)
        return false;
    hkVector4 start = *from;
    hkVector4 target = *to;
    hkVector4 delta;
    delta.m_quad = target.m_quad - start.m_quad;
    f32 len = SqrtSS(Dot3(delta.m_quad, delta.m_quad));
    f32 speed = (len - 0.01f) / g_viewport_002EEC5C->m_2B0;
    hkWorldView* world = (hkWorldView*)physics->m_world;
    hkCollisionDispatcherView* dispatcher = world->m_dispatcher;
    s32 typeB = physics->m_background->m_collidable.m_shape->getType();
    s32 typeA = m_phantom->m_collidable.m_shape->getType();
    hkGetPenetrationsFunc getPenetrations = dispatcher->m_getPenetrations[typeA * 32 + typeB];
    speed = speed * 60.0f;
    hkVector4 correction = g_hkVector4_0037B7C0;
    u8 corrected = 0;
    SX2PenetrationPointCollector* g = &g_penetrationCollector;
    for (s32 i = 0; i < 4; i++) {
        g_statCharacterSteps_002EF6D4++;
        f32 up = 0.0f > m_actor->m_ai->m_230 ? -1.0f : 1.0f;
        g->Reset(up);
        m_phantom->setPosition_001ACA30(target);
        g->m_speed = speed;
        g_characterQuery_0030BE30 = 1;
        g->m_moving = 1;
        g->m_displacement = delta;
        m_phantom->getPenetrations(g);
        g->m_normal = g->m_deepestNormal;
        g->m_prevDepth = g->m_maxDepth;
        g->m_maxDepth = 0.0f;
        g->m_prevFloorDepth = g->m_floorDepth;
        g->m_moving = 0;
        g_characterQuery_0030BE30 = 0;
        g->m_floorDepth = -1.0f;
        g->m_hit = 0;
        getPenetrations(&m_phantom->m_collidable, &((SX2PhysicsFields*)m_physics)->m_background->m_collidable,
                        world->m_collisionInput, g);
        u8 hit = g->m_hit;
        hkVector4 deepest = g->m_deepestNormal;
        g->KeepDeepest();
        f32 limit = m_actor->m_scale * 0.005f - 0.01f;
        f32 depth = g->m_maxDepth;
        if (depth > limit) {
            depth = limit;
            g->m_maxDepth = depth;
        }
        f32 excess = depth - 0.01f;
        if (i == 0) {
            corrected = ResolvePenetrations(&correction, &start, hit != 0, &deepest);
            g->ClearContacts();
        }
        if (!(excess > 0.001f)) {
            if (corrected)
                target.m_quad = target.m_quad + correction.m_quad;
            *out = target;
            HurtTouchedBodies();
            g->ClearContacts();
            g->ClearBodies();
            return false;
        }
        hkQuadReal t = target.m_quad;
        f32 push = excess + 1e-4f;
        hkQuadReal d0 = t - start.m_quad;
        f32 len0 = SqrtSS(Dot3(d0, d0));
        hkQuadReal n = g->m_deepestNormal.m_quad;
        t = t + Splat(push) * n;
        hkQuadReal d1 = t - start.m_quad;
        f32 len1 = SqrtSS(Dot3(d1, d1));
        target.m_quad = t;
        if (len0 > len1) {
            hkQuadReal v = Splat((len0 - len1) / len0) * d0;
            hkQuadReal nYZX = __builtin_shufflevector(n, n, 1, 2, 0, 3);
            hkQuadReal nZXY = __builtin_shufflevector(n, n, 2, 0, 1, 3);
            hkQuadReal c1 = __builtin_shufflevector(v, v, 1, 2, 0, 3) * nZXY - __builtin_shufflevector(v, v, 2, 0, 1, 3) * nYZX;
            hkQuadReal c2 = __builtin_shufflevector(c1, c1, 1, 2, 0, 3) * nZXY - __builtin_shufflevector(c1, c1, 2, 0, 1, 3) * nYZX;
            target.m_quad = t + c2;
        }
        start.m_quad = t;
    }
    if (corrected)
        start.m_quad = start.m_quad + correction.m_quad;
    m_phantom->setPosition_001ACA30(start);
    *out = start;
    HurtTouchedBodies();
    g->ClearContacts();
    g->ClearBodies();
    return false;
}

// Moves the character to the matrix's position (game space, converted to
// Havok): the capsule is resized (smaller for the player), the move is split
// into steps no longer than the capsule allows (the first one shortened by the
// capsule size), the final position slightly lifted on flat floors with deep
// contacts, and written back to the matrix and m_position. Sets the collision
// layer masks 0x0030BE20/24 around the move (0x3000 for the player's
// controller, else 0x5000; 0xF000 after). Returns the contact summary.
// PON_TEST: conv=thiscall args=ptr,float,0x40200100 ret=ptr seeds=128 use=ctl
// PON_TEST: poke=0x002EEC54:0x40A00100 poke=0x40A00244:{0x40400100|0x40F00100} poke=0x40400568:{0x4F000100|0x40F00100}
// PON_TEST: poke=0x4F000110:{0|0x3F800000} poke=0x4F000114:{0|0x40000000} poke=0x4F000118:{0x3F000000|0}
// PON_TEST: poke=0x002EF594:0x40B00100 poke=0x40B00414:{4|0|4} poke=0x40400270:{0|1}
// PON_TEST: execute=0x00011030 execute=0x001F91A8 execute=0x0011012B execute=0x001101ED
// PON_TEST: poke=0x404002AC:{0x41200000|0x40A00000|0x3F800000} stub=0x0010A81F:0x40C00100 poke=0x40C00130:{0x42C80000|0} poke=0x40C00134:{0x41200000|0x3F800000} poke=0x40C00138:{0|0x40400000}
// PON_TEST: poke=0x0030BD20:{0xBF800000|0x3F800000|0xBA83126F} poke=0x0030BD24:{0x3F800000|0x3F000000|0x3F7FBE77}
// PON_TEST: deref=0x000FE5A5:0:16 deref=0x000FE5A5:1:16 deref=0x00011030:0:12 deref=0x000FCA6A:1:16
// (Added by the leftovers pass.) The floor lift after the last Step runs only when
// a contact callback has set the result's m_onGround through
// g_penetrationCollector.m_result, which points at this function's local. "floor":
// Step runs its own body (shallow=) and, in two thirds of the runs, the phantom
// is the collector itself (0x0030BCB0: vftable 0x40F00100 whose slot 11 is
// addCdPoint, also run shallow), so the phantom query hands the collector's own
// fields to addCdPoint as one contact: a floor (normal.y 0x0030BCC4 times m_up
// 0x0030BD30) of body 0x41200100 (type 1 or 5, motion type 2, not a level
// triangle). Step ends the query with m_floorDepth = -1; m_floorUp is the poked
// value or the contact's. SetupCapsule returns capsule sizes (in Havok units) that
// keep the step loop short (a random large one made it walk back and forth for
// tens of thousands of steps), and -1 to skip it.
// PON_FIXTURE floor: use=step poke=0x4F00013C:{0x40900100|0x0030BCB0|0x0030BCB0}
// PON_FIXTURE floor: poke=0x0030BCB0:0x40F00100 poke=0x40F0012C:0x000FD7D9 poke=0x0030BCBC:0x40C00100
// PON_FIXTURE floor: poke=0x0030BCD0:0x41000100 poke=0x4100010C:0 poke=0x41000118:{1|2} poke=0x41000120:0x41200100
// PON_FIXTURE floor: poke=0x0030BCD4:0x41100100 poke=0x41100104:0xFFFFFFFF poke=0x4110010C:0 poke=0x41100120:0x41200100
// PON_FIXTURE floor: poke=0x41200100:0x0029FB64 poke=0x412001A0:{1|5} poke=0x4120013C:0x41300100
// PON_FIXTURE floor: poke=0x41300100:0x41300200 poke=0x41300218:0x001ACCA0 stub=0x001ACCA0:2
// PON_FIXTURE floor: poke=0x0030BD30:{0x3F800000|0x3F800000|0xBF800000}
// PON_FIXTURE floor: poke=0x0030BCC4:{0x3F800000|0x3F7FDF3B|0x3F7D70A4|0xBF800000}
// PON_FIXTURE floor: poke=0x002D6764:{0x3DCCCCCD|0x3F800000|0x3E4CCCCD}
// PON_FIXTURE floor: shallow=0x000FE5A5 shallow=0x000FD7D9 execute=0x000FE23F
// PON_FIXTURE floor: stub=0x000FCBD8:f{0.001|0.002|0.0005|-1}
// PON_TEST: use=floor deref=0x000FC9E3:0:2 seeds=256
PON_FUNC(0x000FE9E3) SX2CharacterMoveResult* SX2CharacterController::Move(SX2CharacterMoveResult* result, f32 dt,
                                                                        Mat4* matrix) {
    bool isPlayerController = this == ((SX2CharacterActor*)g_gamePointersPlayer_002EEC54->m_playerActor)->m_controller;
    g_collisionMaskB_0030BE24 = 0x40001000;
    g_collisionMaskA_0030BE20 = 0x3000;
    if (!isPlayerController)
        g_collisionMaskA_0030BE20 = 0x5000;
    SX2CharacterMoveResult contacts;
    contacts.m_onGround = 0;
    contacts.m_hitWall = 0;
    contacts.m_floorMaterial = 0;
    contacts.m_wallMaterial = 0;
    Mat4 m(*matrix);
    Mat4 tmp;
    m = *GameMatrixToHavok_0010A81F(&tmp, &m);
    g_penetrationCollector.m_pushes = m_actor == g_gamePointersPlayer_002EEC54->m_playerActor;
    f32 radius = m_actor->m_scale * 0.2f;
    if (m_actor != g_gamePointersPlayer_002EEC54->m_playerActor)
        radius = m_actor->m_scale * 0.4f;
    f32 capsule = (f32)(SetupCapsule(radius * 0.01f) * 100.0f);
    hkVector4* position = &m_position;
    hkVector4 current = *position;
    hkVector4 start = *position;
    hkVector4 target;
    target.m_quad[0] = m.m[12];
    target.m_quad[1] = m.m[13];
    target.m_quad[2] = m.m[14];
    target.m_quad[3] = 0.0f;
    g_penetrationCollector.m_result = &contacts;
    f32 dist = (f32)(Vec3_Distance_00011030((const Vec3*)&target, (const Vec3*)&start) * 100.0f);
    if (!(g_debugSettingsView_002EF594->m_314 == 4 && m_actor->m_170)) {
        f32 maxStep = radius * 10.0f;
        if (dist > maxStep) {
            target.m_quad = Splat(maxStep / dist) * (target.m_quad - start.m_quad) + start.m_quad;
            dist = maxStep;
        }
        if (dist > radius - capsule) {
            f32 shorten = capsule;
            do {
                hkVector4 mid;
                mid.m_quad = Splat((radius - shorten) / dist) * (target.m_quad - start.m_quad) + start.m_quad;
                Step(&start, &mid, &current);
                start = current;
                hkQuadReal change = current.m_quad - mid.m_quad;
                target.m_quad = target.m_quad + change;
                current.m_quad = change;
                dist = (f32)(Vec3_Distance_00011030((const Vec3*)&target, (const Vec3*)&start) * 100.0f);
                shorten = 0.0f;
            } while ((x87)dist > (x87)radius);
        }
        Step(&start, &target, &current);
        if (contacts.m_onGround && -0.001f > g_penetrationCollector.m_floorDepth &&
            g_penetrationCollector.m_floorUp > 0.999f)
            current.m_quad[1] = (g_penetrationCollector.m_floorDepth - 0.03f) * g_floorLift_002D6764 + current.m_quad[1];
    }
    *position = current;
    HavokToGamePoint(&current, position);   // the original reuses the slot and reads it
    matrix->m[12] = current.m_quad[0];
    matrix->m[13] = current.m_quad[1];
    matrix->m[14] = current.m_quad[2];
    g_collisionMaskA_0030BE20 = 0xF000;
    g_collisionMaskB_0030BE24 = 0x4001000;
    *result = contacts;
    return result;
}

// Deletes the actor's controller.
// PON_TEST: conv=thiscall args=0x40400100 ret=void poke=0x40400568:{0x40500100|0}
PON_FUNC(0x000FE584) void __thiscall SX2Physics_DeleteCharacterController(SX2Physics* self, SX2CharacterActor* actor) {
    SX2CharacterController* controller = actor->m_controller;
    if (controller) {
        // delete controller (written out: clang would pick the aligned operator delete)
        controller->~SX2CharacterController();
        operator delete(controller);
    }
}
// 0x000FED24: SX2PenetrationPointCollector's deleting destructor (generated).

// Moves the actor's controller with the physics step (m_08); the result is returned by value.
// PON_TEST: conv=thiscall args=ptr,0x40400100,ptr ret=ptr poke=0x40400568:0x40500100 poke=0x4F000108:{0x3F800000|0x3D088889}
PON_FUNC(0x000FED4C) SX2CharacterMoveResult* __thiscall SX2Physics_MoveCharacter(SX2Physics* self,
        SX2CharacterMoveResult* result, SX2CharacterActor* actor, Mat4* matrix) {
    actor->m_controller->Move(result, ((SX2PhysicsFields*)self)->m_08, matrix);
    return result;
}

// Out-of-line ~hkShapePhantomCinfo: the world-object info's destructor (0x000FB18E).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000FED71) void __thiscall hkShapePhantomCinfo_Destroy_000FED71(hkShapePhantomCinfo* self) {
    self->~hkShapePhantomCinfo();
}

// Builds the capsule (a 0.001 radius placeholder, end points (0,0,0) and
// (0,0.001,0)), the phantom at the matrix's position (in Havok space) tagged
// with the actor (property 0x55C585), sizes the capsule from the actor, adds the
// phantom to the world and drops the creation references.
// PON_TEST: conv=thiscall args=ptr ret=void use=ctl use=mem stub=0x00182EE0:{0x40C00100|0x40D00100}
// PON_TEST: deref=0x000FC864:0:92 deref=0x00185B00:0:16 deref=0x00185B00:1:16 deref=0x001AB8D0:1:4
// PON_TEST: poke=0x40C00106:{1|2} poke=0x40D00106:{1|3} poke=0x40C00100:0x002B0A00 poke=0x40D00100:0x0029EE08
PON_FUNC(0x000FED76) void SX2CharacterController::Init(const Mat4* matrix) {
    Mat4 m(*matrix);
    Mat4 tmp;
    m = *GameMatrixToHavok_0010A81F(&tmp, &m);
    m_position.m_quad[0] = m.m[12];
    m_position.m_quad[1] = m.m[13];
    m_position.m_quad[2] = m.m[14];
    hkShapePhantomCinfo info;
    memset((void*)&info, 0, sizeof(info));
    hkVector4 top, bottom;
    bottom.m_quad = Splat(0.0f);
    top.m_quad = (hkQuadReal){0.0f, 0.001f, 0.0f, 0.0f};
    hkCapsuleShape* capsule = new hkCapsuleShape(bottom, top, 0.001f);
    info.m_rotation[0].m_quad = (hkQuadReal){1.0f, 0.0f, 0.0f, 0.0f};
    info.m_rotation[1].m_quad = (hkQuadReal){0.0f, 1.0f, 0.0f, 0.0f};
    info.m_rotation[2].m_quad = (hkQuadReal){0.0f, 0.0f, 1.0f, 0.0f};
    hkVector4 position;
    position.m_quad[0] = m.m[12];
    position.m_quad[1] = m.m[13];
    position.m_quad[2] = m.m[14];
    info.m_00 = 5;
    m_capsule = capsule;
    info.m_shape = capsule;
    info.m_translation = position;
    m_phantom = new SX2CharacterPhantom(&info);
    hkPropertyValue actor;
    actor.m_data = (u32)m_actor;
    m_phantom->addProperty_001AB8D0(0x55C585, actor);
    SetupCapsule(m_actor->m_scale * 0.5f * 0.01f);
    m_physics->m_world->addPhantom_001A8BE0(m_phantom);
    SetPhantomPosition(&m);
    m_capsule->removeReference();
    m_phantom->removeReference();
}

// PON_TEST: conv=thiscall args=0x40400100,0x40600100 ret=ptr poke=0x40400278:0x40500100
PON_FUNC(0x000FEFF0) SX2CharacterController::SX2CharacterController(SX2CharacterActor* actor, SX2Physics* physics) {
    m_30 = 400.0f;
    m_34 = 0.9f;
    m_physics = physics;
    m_04 = 0.5f;
    m_actor = actor;
    m_ragdoll = NULL;
    m_phantom = NULL;
    m_capsule = NULL;
    m_position.m_quad = Splat(0.0f);
    m_velocity.m_quad = Splat(0.0f);
    Init(&actor->m_ai->m_matrix);
}

// Creates the actor's controller.
// PON_TEST: conv=thiscall args=0x40400100 ret=void stub=0x00046D5B:{0x40700100|0x40700100|0}
PON_FUNC(0x000FF05F) void __thiscall SX2Physics_CreateCharacterController(SX2Physics* self, SX2CharacterActor* actor) {
    DebugHook_00023ECD();
    actor->m_controller = new (SX2CHARACTERCONTROLLER_FILE, 0x262) SX2CharacterController(actor, self);
}

