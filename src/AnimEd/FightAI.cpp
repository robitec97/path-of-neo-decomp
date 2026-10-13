// FightAI.cpp - Z:\M3\Code\AnimEd\FightAI.cpp (__FILE__ of the allocation in
// the creator 0x00062925, "NEWFightAI"), functions 0x00056CDB-0x000629AC:
// out-of-line header helpers, a cloth simulation (hypothesis: Neo's coat), the
// fight triangle ("FightCom", FightTriangle.h) and the melee fight AI
// ("FightAI", FightAI.h): moods, strategies, moves, block combos, the update
// and the creator. One translation unit: the .data / .bss globals of all parts
// are interleaved. See docs/findings/FightAI.md.
//
// Float code: scalar SSE, except values returned in ST0 (CRT sqrt / sin / acos,
// vector lengths, brain stats) that MSVC kept on the x87 stack, and double
// math; those are written with the x87 / double types so they round where the
// original rounds. Operand order and association of the SSE operations follow
// the original (they decide rounding and which NaN survives); FpKeep stops
// clang from rewriting a - b*c as a + (-b)*c.
#include "FightTriangle.h"

#include <pon/crt.h>

#include "Matrix/Shared/General/SX3Player.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"
#include "unknown/WeaponStats.h"

#define FIGHTAI_FILE "Z:\\M3\\Code\\AnimEd\\FightAI.cpp"

// ---- externals -------------------------------------------------------------------------
// Tracked operator new (SXAlloc.cpp, 0x00046D5B). Declared non-throwing so that
// the result is tested for NULL before the constructor runs, as MSVC does.
void* operator new(unsigned int size, const char* file, int line) throw();
void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)

extern "C" {
int rand();                                                     // 0x001F9A11 (symbols.d/Perlin.tsv)
int sprintf(char* buffer, const char* format, ...);             // 0x001FA2C8
}

// The empty function debug labels go to (DebugDrawSweep in SX3Collide.cpp).
void DebugLabel_00023ECD(void* object, const char* label);
PON_REF(0x00023ECD, &DebugLabel_00023ECD);

// Resets the brain's fight parameters when the mood layers are cleared (another file).
void Brain_ResetMood_000857D2(FightBrain* brain);
PON_REF(0x000857D2, &Brain_ResetMood_000857D2);

// A stat of the brain's class and the difficulty (table 0x002D09B8, another
// file); the float stays in ST0 (config/callee_types.d/FlightFight.tsv).
x87 Brain_GetStat_00021E6B(FightBrain* brain, s32 stat);
PON_REF(0x00021E6B, &Brain_GetStat_00021E6B);

// Seconds since the last frame (platform interface 0x002EEC88 + 0xA4).
extern f32 g_frameTime_002EED2C;
PON_REF(0x002EED2C, &g_frameTime_002EED2C);

// The frame-time scale of CanFight: viewport +0x2B0 over 0x002EECA4.
struct FightViewport {
    u8 m_000[0x2B0];
    f32 m_2B0;
};
extern FightViewport* g_fightViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_fightViewport_002EEC5C);
extern f32 g_fightFrameTime_002EECA4;
PON_REF(0x002EECA4, &g_fightFrameTime_002EECA4);

// Raises an actor event (hypothesis: 0x00086C6A sets bit `event` < 32 of the
// actor's AI events; another file).
void Actor_Event_00086C6A(FightActor* actor, s32 event, s32 a3);
PON_REF(0x00086C6A, &Actor_Event_00086C6A);

// The player's move scale: the player's FightAI mood +0x4A / 100, times its
// +0x5C / 100 while the player's AI has flag 0x100 (another file; a float in
// ST0, config/callee_types.d/FightAI.tsv).
x87 PlayerMoveScale_000AFE45();
PON_REF(0x000AFE45, &PlayerMoveScale_000AFE45);

// Whether actor `a` can reach `b` (mode 5; another file, hypothesis).
bool Actor_CanReach_00083602(FightActor* a, FightActor* b, s32 mode, s32 a4);
PON_REF(0x00083602, &Actor_CanReach_00083602);

// Actor function used for evades of class 0x300005 (another file).
void Actor_Fn_00086CE0(FightActor* actor);
PON_REF(0x00086CE0, &Actor_Fn_00086CE0);

// A word of the flight-fight file (FlightFight.cpp: g_flySmithChase), cleared
// by every performed move.
extern s32 g_fightAI_2F3AB8;
PON_REF(0x002F3AB8, &g_fightAI_2F3AB8);

// |a - b| (AITutorialScript.cpp); the CRT sqrt's ST0 result.
x87 __thiscall Vec3_Distance_00011030(const Vec3* self, const Vec3* other);
PON_REF(0x00011030, &Vec3_Distance_00011030);

// Defaults of the brain values a mood leaves at -2 (another file's data;
// 0x002D085C is set by RIM GLOBAL command 0x44).
extern f32 g_meleeVortexDefault_002D085C;   // 490
extern f32 g_brain318Default_002D0814;      // 240
PON_REF(0x002D085C, &g_meleeVortexDefault_002D085C);
PON_REF(0x002D0814, &g_brain318Default_002D0814);

extern "C" {
double sqrt(double x);  // 0x001F91A8 (config/symbols.d/VectorMath.tsv); result in ST0
double sin(double x);   // 0x001FA0A4
double cos(double x);   // 0x001F9FF4
}

// acos(x) with x clamped to [-1, 1] (another file); the CRT's ST0 result.
x87 Acos_00023F1D(f32 x);
PON_REF(0x00023F1D, &Acos_00023F1D);

// The empty function every debug-draw call reaches in this build (identical-code
// folding; it reads no argument).
void DebugDraw5_00023ECD(int kind, const Vec3* a, const Vec3* b, int c, f32 size);
PON_REF(0x00023ECD, &DebugDraw5_00023ECD);

// The compiler's array constructor helper (`vector constructor iterator`,
// __stdcall) and the folded empty constructor it is given for Vec3 arrays.
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
extern "C" void Vec3_EmptyCtor_000FA33B();
PON_REF(0x000FA33B, &Vec3_EmptyCtor_000FA33B);
// The slot constructor (0x00059644, below), by address.
extern "C" void FightSlot_Ctor_00059644();
PON_REF(0x00059644, &FightSlot_Ctor_00059644);

// Vector length sqrt(x*x + y*y + z*z) (thiscall, another file), in ST0.
x87 __thiscall Vec3_Length_00019E36(const Vec3* v);
PON_REF(0x00019E36, &Vec3_Length_00019E36);

// Counts the collision objects of `mask` within `radius` of `pos` (the level's
// collision world, gamepointers+0x1BC; hypothesis from the use).
s32 __thiscall CollisionWorld_Count_00104CD8(SXCollisionWorld* world, Vec3 pos, f32 radius, s32 mask);
PON_REF(0x00104CD8, &CollisionWorld_Count_00104CD8);

PON_REF(0x000A29C1, &NavMesh::FindPoly_000A29C1);
PON_REF(0x000A1DDB, &NavPoly::TestPath_000A1DDB);
PON_REF(0x000A07FF, &NavPoly::ProjectPoint_000A07FF);

// The navigation mesh and a counter it advances (read after every query).
extern NavMesh g_navMesh_00300830;
PON_REF(0x00300830, &g_navMesh_00300830);
extern s32 g_navStamp_00303AFC;
PON_REF(0x00303AFC, &g_navStamp_00303AFC);

// A float clang cannot see through: clang rewrites a - b*c as a + (-b)*c when
// it has -b at hand, which flips the sign of a NaN product; the original
// subtracts (subss keeps the NaN's sign).
static inline f32 FpKeep(f32 v) {
    __asm__("" : "+x"(v));
    return v;
}

// The empty debug-draw function in its nine-argument form.
void DebugDraw9_00023ECD(int kind, int a, const Vec3* p, f32 radius, f32 b, f32 c, int d, int e, f32 size);
PON_REF(0x00023ECD, &DebugDraw9_00023ECD);
// ... and with a colour as the fourth argument.
void DebugDrawColor_00023ECD(int kind, const Vec3* a, const Vec3* b, const u32* color, f32 size);
PON_REF(0x00023ECD, &DebugDrawColor_00023ECD);

// The wind (global object; 0x00136580 asks it for the wind at a point).
extern FightWind* g_wind_0030F890;
PON_REF(0x0030F890, &g_wind_0030F890);
PON_REF(0x00136580, &FightWind::Query_00136580);

// Quaternion from a matrix's rotation and matrix from a quaternion and a
// translation (thiscall, the fight code after this file).
void __thiscall Quat_FromMatrix_00067D16(Quat* q, const Mat4* m);
PON_REF(0x00067D16, &Quat_FromMatrix_00067D16);
void __thiscall Mat4_FromQuatTrans_000690D0(Mat4* m, const Quat* q, const Vec3* t);
PON_REF(0x000690D0, &Mat4_FromQuatTrans_000690D0);

// The frame of a segment (another file, cdecl): translation `from`, z axis
// towards `to`, x and y from cross products, normalized with 0x00056D17.
void Mat4_FromSegment_00068BB2(Mat4* out, const Vec3* from, const Vec3* to);
PON_REF(0x00068BB2, &Mat4_FromSegment_00068BB2);

// Mat4 identity (thiscall, the fight code after this file; Camera.h calls it
// CFightingCam::InitState_00068257).
void __thiscall Mat4_SetIdentity_00068257(Mat4* m);
PON_REF(0x00068257, &Mat4_SetIdentity_00068257);

// ---- data ------------------------------------------------------------------------------
// .data, in address order.
// ClothStep: a ground capsule for level 7, load point 0 (half length, height, radius).
PON_DATA(0x002CF9F4) f32 g_clothGroundHalfLength = 500.0f;
PON_DATA(0x002CF9F8) f32 g_clothGroundY = -1.0f;
PON_DATA(0x002CF9FC) f32 g_clothGroundRadius = 25000.0f;
// Slot distances by direction (ints; FightCom::SlotOffset).
PON_DATA(0x002CFA0C) s32 g_fightSlotDistNear = 240;
PON_DATA(0x002CFA10) s32 g_fightSlotDistFar = 340;
PON_DATA(0x002CFA14) s32 g_fightSlotDistFront = 180;
PON_DATA(0x002CFA20) s32 g_fightFrontSlotRange = 305;   // FightCom::DirectFighters: slot 0 farther than this
PON_DATA(0x002CFA24) s32 g_fightSlotGoalRange = 80;      // ... a move goal nearer than this to the slot
PON_DATA(0x002CFA28) s32 g_strategyTimeout_2CFA28 = 60;   // RunStrategy gives up after this much frame time (m_434)
PON_DATA(0x002CFA2C) s32 g_fightAxisCheckFrames = 30;    // FightCom::Rebuild: frames between axis checks
PON_DATA(0x002CFA30) f32 g_fightOffAxisDegrees = 35.0f;    // FightCom::IsOffAxis
PON_DATA(0x002CFA34) s32 g_fightDebugLineShorten = -40;    // FightCom::BuildSlotTriangle (debug lines)
PON_DATA(0x002CFA38) f32 g_fightSlotTriWidth = 220.0f;     // FightCom::UpdateSlot
PON_DATA(0x002CFA3C) f32 g_fightSlotTriDepth = 550.0f;
PON_DATA(0x002CFA40) f32 g_fightOuterSlotWait = 10.0f;     // frames an outer slot waits after an update
PON_DATA(0x002CFA48) f32 g_slotRetries_2CFA48 = 2.0f;   // MayAttack goes to a free slot after this many failed tries
PON_DATA(0x002CFA4C) f32 g_strategyGrappleReach_2CFA4C = 65.0f;   // added to m_3B4[1] for grapple events
PON_DATA(0x002CFA50) f32 g_fightAIDisarmStun_2CFA50 = 150.0f;   // stun after a disarm (ReactToGrapple / ReactToStrike)
PON_DATA(0x002CFA54) f32 g_fightAI_2CFA54 = 5.0f;   // a fighter acts only when FightAI::m_490 is above it
PON_DATA(0x002CFA58) f32 g_fightAI_2CFA58 = 15.0f;  // compared with the opponent's +0x290 (ReactToGrapple)
PON_DATA(0x002CFA5C) f32 g_minAttackDelay_2CFA5C = 800.0f;   // m_43C is raised to this while the AI waits
// Initial values of FightAI::m_3B4 (tunables, .data).
PON_DATA(0x002CFA64) f32 g_fightAI3B4_0 = 306.0f;
PON_DATA(0x002CFA68) f32 g_fightAI3B4_4 = 320.0f;
PON_DATA(0x002CFA6C) f32 g_fightAI3B4_1 = 230.0f;
PON_DATA(0x002CFA70) f32 g_fightAI3B4_2 = 560.0f;
PON_DATA(0x002CFA74) f32 g_fightAI3B4_11 = -30.0f;
PON_DATA(0x002CFA78) f32 g_fightAI3B4_10 = 50.0f;
PON_DATA(0x002CFA7C) f32 g_fightMaxMoveDistance_2CFA7C = 600.0f;   // no move beyond this distance (DecideMove)

// .bss, in address order.
// ClothStep's function-local statics: the first group's settings, read once
// (MSVC's guard bits in s_clothInit: 1 damping, 2 iterations, 4 gravity, 8 blend
// base, 0x10 blend scale, 0x20 the wind copy, 0x40 a static without effect), and
// the wind (written by the wind query).
PON_DATA(0x002F39D0) Vec3 s_clothWind;
PON_DATA(0x002F39DC) Vec3 s_clothWindCopy;
PON_DATA(0x002F39E8) f32 s_clothBlendScale;
PON_DATA(0x002F39EC) f32 s_clothBlendBase;
PON_DATA(0x002F39F0) Vec3 s_clothGravity;
PON_DATA(0x002F39FC) s32 s_clothIterations;
PON_DATA(0x002F3A00) f32 s_clothDamping;
PON_DATA(0x002F3A04) u32 s_clothInit;
// The mood sheet: g_moodCount records of 0x1C4 bytes (loaded by other code,
// 0x0003FC81 in SX2Game.cpp).
PON_DATA(0x002F3A08) FightMood* g_moodTable;
PON_DATA(0x002F3A0C) s32 g_moodCount;
// The strategy sheet: g_strategyCount records of 0x28 bytes (loaded by other code,
// 0x0003FCE7 in SX2Game.cpp).
PON_DATA(0x002F3A18) FightStrategy* g_strategies;
PON_DATA(0x002F3A1C) s32 g_strategyCount;

// The move sequences: g_moveSequenceCount records of 0x18 bytes (loaded by
// other code, 0x0003FD23 in SX2Game.cpp).
PON_DATA(0x002F3A20) FightMoveSequence* g_moveSequences;
PON_DATA(0x002F3A24) s32 g_moveSequenceCount;

// Never written in this build (hypothesis: a debug switch): while set, Rebuild
// does not re-seed the triangle's axis when it re-places every slot.
PON_DATA(0x002F3A28) u8 s_fightKeepAxis;

// Rotations of the slot directions (FightCom::SlotOffset): sin / cos of
// 120, -120, 180, -60 and 60 degrees, set by the file's dynamic initializers
// (0x00218EAA-0x00218F8B; outside the reconstructed code range, so written as
// plain initializers here).
static const f32 kRad120 = 2.0943951f;
static const f32 kRad60 = 1.0471976f;
static const f32 kRad180 = 3.1415927f;
PON_DATA(0x002F3A30) f32 g_cos60 = (f32)cos(kRad60);
PON_DATA(0x002F3A34) f32 g_sin120 = (f32)sin(kRad120);
PON_DATA(0x002F3A38) f32 g_sin180 = (f32)sin(kRad180);
PON_DATA(0x002F3A3C) f32 g_cosMinus120 = (f32)cos(-kRad120);
PON_DATA(0x002F3A40) f32 g_sin60 = (f32)sin(kRad60);
PON_DATA(0x002F3A44) f32 g_sinMinus60 = (f32)sin(-kRad60);
PON_DATA(0x002F3A48) f32 g_sinMinus120 = (f32)sin(-kRad120);
PON_DATA(0x002F3A4C) f32 g_cosMinus60 = (f32)cos(-kRad60);
PON_DATA(0x002F3A50) f32 g_cos180 = (f32)cos(kRad180);
PON_DATA(0x002F3A54) f32 g_cos120 = (f32)cos(kRad120);

// ---- test fixtures -----------------------------------------------------------------------
// `this` (a FightAI) is 0x4F000100; its owner (actor AI) 0x4E000000, the actor
// 0x4D000000 (class 0x4D800000), brain 0x4C000000, agent 0x4B000000. The mood
// table is at 0x48000000 (entries 0x1C4 apart: 0x48000000, 0x480001C4,
// 0x48000388, 0x4800054C).
// PON_FIXTURE owner: poke=0x4F000100:0x4E000000 poke=0x4E00041C:0x4D000000 poke=0x4D000144:0x4D800000
// PON_FIXTURE owner: poke=0x4D00016C:0x4C000000 poke=0x4C00005C:0x4B000000 poke=0x4D000178:0x4E000000
// PON_FIXTURE table: poke=0x002F3A08:0x48000000 poke=0x002F3A0C:{0|1|2|3|3|3}
// PON_FIXTURE table: poke=0x48000010:{0x8D|7|0x42} poke=0x48000014:{0|1|6|2|3}
// PON_FIXTURE table: poke=0x480001D4:{0x8D|7|0x42} poke=0x480001D8:{0|1|6|2|3}
// PON_FIXTURE table: poke=0x48000398:{0x8D|7|0x42} poke=0x4800039C:{0|1|6|2|3}
// `this` is 0x4F000100, pointer arguments 0x40000100 + i * 0x100000.
// Vector components: 0, +-1, 0.5, 0.7071, -3, 1.1 (inexact products), 8192 and
// +-2^35 (sums that round), NaN, a denormal, -0.
// PON_FIXTURE self: poke=0x4F000100:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x46000000|0x51000000|0xD1000000|0x7FC00000|1|0x80000000}
// PON_FIXTURE self: poke=0x4F000104:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x46000000|0x51000000|0xD1000000|0x7FC00000|1|0x80000000}
// PON_FIXTURE self: poke=0x4F000108:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x46000000|0x51000000|0xD1000000|0x7FC00000|1|0x80000000}
// PON_FIXTURE a: poke=0x40000100:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x46000000|0x51000000|0xD1000000|0x7FC00000|1|0x80000000}
// PON_FIXTURE a: poke=0x40000104:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x46000000|0x51000000|0xD1000000|0x7FC00000|1|0x80000000}
// PON_FIXTURE a: poke=0x40000108:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x46000000|0x51000000|0xD1000000|0x7FC00000|1|0x80000000}

// ==== header helpers (out-of-line copies) ===================================================
// Mat4 assignment through the x87 stack (16 fld/fstp), returning this.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00056CDB) Mat4* __thiscall Mat4_Assign_00056CDB(Mat4* self, const Mat4* src) {
    for (s32 i = 0; i < 16; i++)
        self->m[i] = src->m[i];
    return self;
}

// x*x + y*y + z*z on the x87 stack (unrounded).
// PON_TEST: conv=thiscall ret=double use=self
PON_FUNC(0x00056CF8) x87 __thiscall Vec3_LengthSq_00056CF8(const Vec3* v) {
    x87 x = v->x, y = v->y, z = v->z;
    return x * x + y * y + z * z;
}

// Normalizes in place; a zero vector becomes (1, 0, 0).
// The CRT sqrt runs for real (no NaN inputs: its error path cannot run here).
// PON_TEST: conv=thiscall ret=void execute=0x00019E36,0x001F91A8 seeds=128
// PON_TEST: poke=0x4F000100:{0|0|0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x46000000|0x51000000|1|0x80000000}
// PON_TEST: poke=0x4F000104:{0|0|0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x46000000|0x51000000|1|0x80000000}
// PON_TEST: poke=0x4F000108:{0|0|0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x46000000|0x51000000|1|0x80000000}
PON_FUNC(0x00056D17) void __thiscall Vec3_Normalize_00056D17(Vec3* v) {
    f32 len = (f32)Vec3_Length_00019E36(v);
    Vec3 r;
    if (len != 0.0f) {
        f32 inv = 1.0f / len;
        r.x = v->x * inv;
        r.y = v->y * inv;
        r.z = v->z * inv;
    } else {
        r.x = 1.0f;
        r.y = 0.0f;
        r.z = 0.0f;
    }
    *v = r;
}

// PON_TEST: args=ptr ret=void poke=0x40000100:{0|1|2|3|4|0x80000000|0x7FFFFFFF|0xFFFFFFFF}
PON_FUNC(0x00056D97) void ClampMin3_00056D97(s32* value) {
    if (*value < 3)
        *value = 3;
}

// ==== capsule against bone spans ===========================================================
// Pushes bone spans out of the capsule `start`-`end` (radius `radius`): the
// group's points are moved into the capsule's frame (local z along the axis,
// FightPoint::local; *end is replaced by its local position), then the spans
// from the group's last span downwards (at most spanCount, until one has flags set)
// are tested against the end sphere, the start sphere and the cylinder. A hit
// adds its depth to *depth and moves both points (local and world positions)
// out to the surface, shared by the span's weights around where along the span
// the overlap lies. Without anyDirection a push against point a's m_18 axis is
// reversed and scaled by -0.3 (adding 0.3 x depth).
// "cap": start (0, 0, 0) / end (0, 0, 100) or tilted, radius 10..50; the group
// at 0x40300100 (spans 0x4E000000, links 0x4E100000 -> points 0-3).
// (weighted towards a span whose upper end lies inside the end sphere short of
// its centre: points 2 and 3 at (-30, 6.5, 99) and (-6, 6.5, 100.5), radius 10)
// PON_FIXTURE cap: poke=0x40000100:{0|0|0|0x41200000} poke=0x40000104:0 poke=0x40000108:{0|0|0|0xC1200000}
// PON_FIXTURE cap: poke=0x40100100:{0|0|0|0x41A00000} poke=0x40100104:{0|0|0|0x40A00000}
// PON_FIXTURE cap: poke=0x40100108:{0x42C80000|0x42C80000|0x42C80000|0x3C23D70A|0}
// PON_FIXTURE cap: poke=0x40300100:{1|1|2|3} poke=0x40300104:0x4E000000 poke=0x40300110:{2|3|4} poke=0x40300114:0x4E100000
// PON_FIXTURE cap: poke=0x4E100000:0 poke=0x4E100050:1 poke=0x4E1000A0:2 poke=0x4E1000F0:3
// PON_FIXTURE cap: poke=0x4E000000:{0|0|0|1} poke=0x4E000004:{0x3F000000|0x3F800000|0x3E99999A} poke=0x4E000008:{0x3F000000|0x3F800000|0x3F333333}
// PON_FIXTURE cap: poke=0x4E00000C:{2|2|0|1} poke=0x4E000010:{3|3|1|2}
// PON_FIXTURE cap: poke=0x4E000018:{0|0|1} poke=0x4E00001C:{0x3F000000|0x3F800000} poke=0x4E000020:{0x3F000000|0x40000000}
// PON_FIXTURE cap: poke=0x4E000024:{2|3|0} poke=0x4E000028:{3|0|1}
// PON_FIXTURE cap: poke=0x4E000030:0 poke=0x4E000034:{0x3F800000|0x3F000000} poke=0x4E000038:{0x3F800000|0x3E800000}
// PON_FIXTURE cap: poke=0x4E00003C:{1|3} poke=0x4E000040:{0|2}
// PON_FIXTURE cap: poke=0x40400100:{0x40A00000|0x41F00000|0} poke=0x40400104:{0x40400000|0|0x41200000} poke=0x40400108:{0x42480000|0x42F00000|0xC1200000}
// PON_FIXTURE cap: poke=0x40400130:{0xC1000000|0x40000000|0x42200000} poke=0x40400134:{0x40000000|0xC0A00000} poke=0x40400138:{0x42F00000|0x42480000|0x40A00000}
// PON_FIXTURE cap: poke=0x40400160:{0xC1F00000|0xC1F00000|0xC1F00000|0x41F00000|0x3F800000} poke=0x40400164:{0x40D00000|0x40D00000|0x40D00000|0|0x40400000}
// PON_FIXTURE cap: poke=0x40400168:{0x42C60000|0x42C60000|0x42C60000|0xC1200000|0x42C80000|0x43200000}
// PON_FIXTURE cap: poke=0x40400190:{0xC0C00000|0xC0C00000|0xC0C00000|0x41A00000} poke=0x40400194:{0x40D00000|0x40D00000|0x40D00000|0xC1A00000}
// PON_FIXTURE cap: poke=0x40400198:{0x42C90000|0x42C90000|0x42C90000|0x42700000|0xC1F00000}
// PON_FIXTURE cap: poke=0x40400118:{0x3F800000|0xBF800000|0} poke=0x4040011C:{0|0x3F800000} poke=0x40400120:{0|0xBF800000}
// PON_FIXTURE cap: poke=0x40400148:{0x3F800000|0xBF800000|0} poke=0x4040014C:{0|0x3F800000} poke=0x40400150:{0|0x3F800000}
// PON_FIXTURE cap: poke=0x40400178:{0xBF800000|0x3F800000} poke=0x4040017C:0 poke=0x40400180:{0|0x3F800000}
// PON_FIXTURE cap: poke=0x40500100:{0|0x3F800000} poke=0x002EF594:0x4D100000 poke=0x4D1001B8:{0|0|1}
// PON_TEST: args=ptr,ptr,{0x41200000|0x41200000|0x41A00000|0x42480000|0x41F00000},ptr,ptr,ptr,{0|1|0x100},{1|1|2|3|0|-1}
// PON_TEST: ret=void use=cap seeds=2048
// PON_TEST: execute=0x00068BB2,0x00068257,0x00056D17,0x00019E36,0x001F91A8
PON_FUNC(0x00056DA5) void PushBonesOutOfCapsule(const Vec3* start, Vec3* end, f32 radius, const FightBoneGroup* group,
                                                FightPoint* pts, f32* depth, u8 anyDirection, s32 spanCount) {
    if (g_debugSettings->m_1B8 != 0) {
        DebugDraw9_00023ECD(2, 0, start, radius, 0.0f, 0.0f, 0, 0, 5.0f);
        DebugDraw9_00023ECD(2, 0, end, radius, 0.0f, 0.0f, 0, 0, 5.0f);
        DebugDraw5_00023ECD(2, start, end, 0, 5.0f);
    }
    Mat4 m;
    Mat4_FromSegment_00068BB2(&m, start, end);
    Vec3 o = *start;

    // The group's points and the end in the capsule's frame.
    const FightBoneLink* link = group->links;
    for (s32 k = group->count; k > 0; k--, link++) {
        FightPoint* p = &pts[link->point];
        f32 dx = p->pos.x - o.x;
        f32 dz = p->pos.z - o.z;
        f32 dy = p->pos.y - o.y;
        p->local.x = m.m[0] * dx + m.m[2] * dz + m.m[1] * dy;
        p->local.y = m.m[6] * dz + m.m[5] * dy + m.m[4] * dx;
        p->local.z = m.m[10] * dz + m.m[9] * dy + m.m[8] * dx;
    }
    {
        f32 dz = end->z - o.z;
        f32 dx = end->x - o.x;
        f32 dy = end->y - o.y;
        f32 x = m.m[0] * dx + m.m[2] * dz + m.m[1] * dy;
        f32 y = m.m[6] * dz + m.m[5] * dy + m.m[4] * dx;
        f32 z = m.m[10] * dz + m.m[9] * dy + m.m[8] * dx;
        end->x = x;
        end->y = y;
        end->z = z;
    }
    Vec3 e = *end;
    f32 len = e.z;
    if (1e-4f > e.z)
        len = 1e-4f;
    f32 lenR = len + radius;
    f32 negR = 0.0f - radius;
    f32 r2 = radius * radius;

    const FightBoneSpan* span = &group->spans[group->spanCount - 1];
    for (s32 k = spanCount - 1; k >= 0; k--, span--) {
        if (span->flags != 0)
            return;
        FightPoint* a = &pts[span->a];
        FightPoint* b = &pts[span->b];
        Vec3 lo, hi;
        bool swapped;
        if (a->local.z > b->local.z) {
            if (b->local.z > lenR || negR > a->local.z)
                continue;
            lo = b->local;
            hi = a->local;
            swapped = true;
        } else {
            if (a->local.z > lenR || negR > b->local.z)
                continue;
            lo = a->local;
            hi = b->local;
            swapped = false;
        }
        f32 best = 0.0f;
        f32 tmin = 1.0f;
        f32 tmax = 0.0f;
        Vec3 near;
        bool hit = false;

        // The sphere at the end.
        if (hi.z >= len) {
            f32 dz = hi.z - lo.z;
            f32 dy = hi.y - lo.y;
            f32 dx = hi.x - lo.x;
            Vec3 q = lo;
            f32 dd = dz * dz + dy * dy + dx * dx;
            q.z = q.z - len;
            f32 inv = 1.0f / dd;
            f32 t = 0.0f - (dx * q.x + dz * q.z + q.y * dy) * inv;
            f32 tc = t;
            if (0.0f > tc)
                tc = 0.0f;
            if (tc > 1.0f)
                tc = 1.0f;
            f32 cx = dx * tc + q.x;
            f32 cy = dy * tc + q.y;
            f32 cz = dz * tc + q.z;
            f32 dsq = cy * cy + cz * cz + cx * cx;
            if (r2 > dsq) {
                if (0.001f > dsq)
                    continue;
                f32 f = dsq / r2;
                best = f;
                f32 h = (f32)(sqrt((double)((1.0L - f) * inv)) * radius);
                near.x = cx;
                near.y = cy;
                near.z = cz;
                hit = true;
                tmin = t - h;
                tmax = (f32)((x87)h + t);
                if (dz * tmin + lo.z > len)
                    goto response;
            } else if (cz > 0.0f) {
                continue;
            }
        }
        // The sphere at the start.
        if (0.0f >= lo.z) {
            f32 dz = hi.z - lo.z;
            f32 dy = hi.y - lo.y;
            f32 dx = hi.x - lo.x;
            f32 dd = dz * dz + dy * dy + dx * dx;
            f32 inv = 1.0f / dd;
            f32 t = 0.0f - (dy * lo.y + dz * lo.z + dx * lo.x) * inv;
            f32 tc = t;
            if (0.0f > tc)
                tc = 0.0f;
            if (tc > 1.0f)
                tc = 1.0f;
            f32 cx = dx * tc + lo.x;
            f32 cy = dy * tc + lo.y;
            f32 cz = dz * tc + lo.z;
            f32 dsq = cy * cy + cz * cz + cx * cx;
            if (r2 > dsq) {
                if (0.001f > dsq)
                    continue;
                f32 f = dsq / r2;
                if (f > best) {
                    best = f;
                    near.x = cx;
                    near.y = cy;
                    near.z = cz;
                }
                f32 h = (f32)(sqrt((double)((1.0L - f) * inv)) * radius);
                f32 t0 = t - h;
                f32 t1 = (f32)((x87)h + t);
                if (tmin > t0)
                    tmin = t0;
                if (t1 > tmax)
                    tmax = t1;
                hit = true;
                if (0.0f > dz * tmax + lo.z)
                    goto response;
            } else if (0.0f > cz) {
                continue;
            }
        }
        // The cylinder: the part of the span between the planes z = 0 and z = len.
        if (len > lo.z && hi.z > 0.0f) {
            f32 u, p0x, p0y;
            if (0.0f > lo.z) {
                u = (0.0f - lo.z) / (hi.z - lo.z);
                p0x = (hi.x - lo.x) * u + lo.x;
                p0y = (hi.y - lo.y) * u + lo.y;
            } else {
                p0x = lo.x;
                p0y = lo.y;
                u = 0.0f;
            }
            f32 v, p1x, p1y;
            if (hi.z > len) {
                v = (len - lo.z) / (hi.z - lo.z);
                p1x = (hi.x - lo.x) * v + lo.x;
                p1y = (hi.y - lo.y) * v + lo.y;
            } else {
                p1x = hi.x;
                p1y = hi.y;
                v = 1.0f;
            }
            f32 ey = p1y - p0y;
            f32 ex = p1x - p0x;
            f32 ee = ey * ey + ex * ex;
            f32 inv = 1.0f / ee;
            f32 t = 0.0f - (ey * p0y + ex * p0x) * inv;
            f32 tc = t;
            if (0.0f > tc)
                tc = 0.0f;
            if (tc > 1.0f)
                tc = 1.0f;
            f32 cy = ey * tc + p0y;
            f32 cx = ex * tc + p0x;
            f32 dsq = cy * cy + cx * cx;
            if (r2 > dsq) {
                if (0.001f > dsq)
                    continue;
                f32 invR2 = 1.0f / r2;
                f32 f = invR2 * dsq;
                if (f > best) {
                    near.x = cx;
                    best = f;
                    near.y = cy;
                    near.z = 0.0f;
                }
                f32 qy = ey * t + p0y;
                f32 qx = ex * t + p0x;
                x87 qq = (x87)qy * qy + (x87)qx * qx;
                f32 w = v - u;
                f32 zt = w * t + u;
                f32 h = (f32)(sqrt((double)((1.0L - qq * invR2) * inv)) * radius * w);
                f32 t0 = zt - h;
                if (u > t0)
                    t0 = u;
                f32 t1 = h + zt;
                if (t1 > v)
                    t1 = v;
                if (tmin > t0)
                    tmin = t0;
                if (t1 > tmax)
                    tmax = t1;
                if (t0 > 1.0f || 0.0f > t1)
                    continue;
                goto response;
            }
        }
        if (!hit)
            continue;

    response:
        if (0.0f > tmin)
            tmin = 0.0f;
        if (tmax > 1.0f)
            tmax = 1.0f;
        if (tmin > 1.0f)
            tmin = 1.0f;
        if (0.0f > tmax)
            tmax = 0.0f;
        {
            f32 s = (f32)sqrt((double)best);
            f32 k = 1.0f / s - 1.0f;
            f32 pz = near.z * k;
            f32 py = near.y * k;
            f32 px = near.x * k;
            f32 wx = px * m.m[0] + py * m.m[4] + pz * m.m[8];
            f32 wy = py * m.m[5] + pz * m.m[9] + m.m[1] * px;
            f32 wz = py * m.m[6] + pz * m.m[10] + m.m[2] * px;
            if (!anyDirection) {
                const Vec3* n = &pts[span->a].m_18;
                f32 dot = n->z * wz + n->y * wy + wx * n->x;
                if (!(dot > 0.0f)) {
                    *depth = s * 0.3f + *depth;
                    py = py * -0.3f;
                    px = px * -0.3f;
                    pz = pz * -0.3f;
                    wx = wx * -0.3f;
                    wy = wy * -0.3f;
                    wz = wz * -0.3f;
                    goto apply;
                }
            }
            *depth = *depth + s;
        apply:
            f32 t1;
            if (swapped) {
                f32 t0 = tmin;
                tmin = 1.0f - tmax;
                t1 = 1.0f - t0;
            } else {
                t1 = tmax;
            }
            f32 mid = span->w0 / (span->w1 + span->w0) * (t1 - tmin) + tmin;
            f32 m5 = mid - 0.5f;
            f32 ga = m5 * mid * 2.0f;
            f32 gb = (mid - 1.0f) * m5 * 2.0f;
            f32 invW1 = 1.0f / span->w1;
            f32 kb = (1.0f - gb) * invW1;
            f32 ka = (1.0f - ga) * invW1;
            a->local.x = px * span->w0 * ka + a->local.x;
            a->local.y = py * span->w0 * ka + a->local.y;
            a->local.z = pz * span->w0 * ka + a->local.z;
            b->local.x = px * span->w1 * kb + b->local.x;
            b->local.y = py * span->w1 * kb + b->local.y;
            b->local.z = pz * span->w1 * kb + b->local.z;
            f32 ax = wx * span->w0 * ka;
            f32 ay = wy * span->w0 * ka;
            f32 az = wz * span->w0 * ka;
            a->pos.x = a->pos.x + ax;
            a->pos.y = a->pos.y + ay;
            a->pos.z = a->pos.z + az;
            f32 bx = wx * span->w1 * kb;
            f32 by = wy * span->w1 * kb;
            f32 bz = wz * span->w1 * kb;
            b->pos.x = b->pos.x + bx;
            b->pos.y = by + b->pos.y;
            b->pos.z = bz + b->pos.z;
        }
    }
}

// ==== bone frames ===========================================================================
// One matrix per bone from marker points: the x axis aims from the bone's point
// at point `aim` (with `aim2` > 0 the sum of both directions, < 0 from point
// -aim2 - 1 instead), the y axis is x cross the second direction (`up`, `up2`
// alike), z = x cross y; the y axis is also stored in the bone point's m_18.
// Bones without `aim` or `up` get the identity; the translation is the bone's
// point. Point indices in aim / up are 1-based.
// "bones": two groups (0x4E000000) of up to three links (0x4E100000, 0x4E200000);
// points 0-3 at 0x40000100 (0x30 bytes each).
// PON_FIXTURE bones: poke=0x40100110:{1|1|2|0} poke=0x40100114:0x4E000000
// PON_FIXTURE bones: poke=0x4E000010:{1|2|3|0} poke=0x4E000014:0x4E100000 poke=0x4E000090:{1|2} poke=0x4E000094:0x4E200000
// PON_FIXTURE bones: poke=0x4E100000:{0|1|2} poke=0x4E100008:{1|2|3|4|0} poke=0x4E10000C:{0|1|3|-1|-2|-4}
// PON_FIXTURE bones: poke=0x4E100010:{2|3|4|1|0} poke=0x4E100014:{0|2|4|-1|-3}
// PON_FIXTURE bones: poke=0x4E100050:{1|3} poke=0x4E100058:{1|2|4} poke=0x4E10005C:{0|2|-3}
// PON_FIXTURE bones: poke=0x4E100060:{3|4|0} poke=0x4E100064:{0|1|-2}
// PON_FIXTURE bones: poke=0x4E1000A0:{2|0} poke=0x4E1000A8:{3|1} poke=0x4E1000AC:{0|4|-1} poke=0x4E1000B0:{1|2} poke=0x4E1000B4:{0|3|-4}
// PON_FIXTURE bones: poke=0x4E200000:{3|0} poke=0x4E200008:{2|4} poke=0x4E20000C:{0|1|-3} poke=0x4E200010:{4|1} poke=0x4E200014:{0|-2|3}
// PON_FIXTURE bones: poke=0x4E200050:{1|2} poke=0x4E200058:{4|3} poke=0x4E20005C:{0|-1} poke=0x4E200060:{2|3} poke=0x4E200064:{0|1}
// PON_FIXTURE bones: poke=0x40000100:{0|0x42C80000|0x3F8CCCCD} poke=0x40000104:{0|0x41200000} poke=0x40000108:{0|0xC2480000|0x46000000}
// PON_FIXTURE bones: poke=0x40000130:{0x42C80000|0x3F800000} poke=0x40000134:{0x42C80000|0} poke=0x40000138:{0|0x42480000}
// PON_FIXTURE bones: poke=0x40000160:{0|0xC2C80000|0x51000000} poke=0x40000164:{0x43480000|0x3F000000} poke=0x40000168:{0x42C80000|0}
// PON_FIXTURE bones: poke=0x40000190:{0x41200000|0x3F3504F3} poke=0x40000194:{0|0xC1200000} poke=0x40000198:{0x3F3504F3|0x42C80000|0xD1000000}
// PON_TEST: args=ptr,ptr,ptr ret=void use=bones seeds=512 execute=0x00056D17,0x00019E36,0x001F91A8
PON_FUNC(0x00057A47) void BuildBoneMatrices(FightPoint* pts, const FightSkeleton* skel, Mat4* out) {
    for (s32 g = 0; g < skel->count; g++) {
        const FightBoneGroup* group = &skel->groups[g];
        const FightBoneLink* e = group->links;
        for (s32 k = 0; k < group->count; k++, e++) {
            Mat4* m = &out[e->point];
            Vec3* x = (Vec3*)&m->m[0];
            Vec3* y = (Vec3*)&m->m[4];
            Vec3* z = (Vec3*)&m->m[8];
            if (e->aim == 0 || e->up == 0) {
                Mat4_SetIdentity_00068257(m);
            } else {
                m->m[3] = 0.0f;
                m->m[7] = 0.0f;
                m->m[11] = 0.0f;
                m->m[15] = 1.0f;
                *x = pts[e->aim - 1].pos;
                if (e->aim2 != 0) {
                    if (e->aim2 < 0) {
                        const Vec3* q = &pts[-e->aim2 - 1].pos;
                        x->x = x->x - q->x;
                        x->y = x->y - q->y;
                        x->z = x->z - q->z;
                        goto aimDone;
                    }
                    const Vec3* q = &pts[e->aim2 - 1].pos;
                    x->x = x->x + q->x;
                    x->y = q->y + x->y;
                    x->z = q->z + x->z;
                    const Vec3* r = &pts[e->point].pos;
                    x->x = x->x - r->x;
                    x->y = x->y - r->y;
                    x->z = x->z - r->z;
                }
                {
                    const Vec3* r = &pts[e->point].pos;
                    x->x = x->x - r->x;
                    x->y = x->y - r->y;
                    x->z = x->z - r->z;
                }
            aimDone:
                *z = pts[e->up - 1].pos;
                if (e->up2 != 0) {
                    if (e->up2 < 0) {
                        const Vec3* q = &pts[-e->up2 - 1].pos;
                        z->x = z->x - q->x;
                        z->y = z->y - q->y;
                        z->z = z->z - q->z;
                        goto upDone;
                    }
                    const Vec3* q = &pts[e->up2 - 1].pos;
                    z->x = z->x + q->x;
                    z->y = q->y + z->y;
                    z->z = q->z + z->z;
                    const Vec3* r = &pts[e->point].pos;
                    z->x = z->x - r->x;
                    z->y = z->y - r->y;
                    z->z = z->z - r->z;
                }
                {
                    const Vec3* r = &pts[e->point].pos;
                    z->x = z->x - r->x;
                    z->y = z->y - r->y;
                    z->z = z->z - r->z;
                }
            upDone:
                Vec3_Normalize_00056D17(x);
                y->x = z->z * x->y - FpKeep(z->y * x->z);
                y->y = z->x * x->z - FpKeep(z->z * x->x);
                y->z = z->y * x->x - FpKeep(z->x * x->y);
                Vec3_Normalize_00056D17(y);
                pts[e->point].m_18 = *y;
                z->x = y->z * x->y - FpKeep(y->y * x->z);
                z->y = y->x * x->z - FpKeep(y->z * x->x);
                z->z = x->x * y->y - FpKeep(y->x * x->y);
            }
            *(Vec3*)&m->m[12] = pts[e->point].pos;
        }
    }
}

// ==== quaternion slerp ======================================================================
// Spherical interpolation from a to b (through the shorter arc: b is negated
// when the dot product is negative); linear when the quaternions are within
// 1e-5. The weights come from the x87 results of acos and sin (the angle is
// also rounded to float for the products).
// PON_FIXTURE qa: poke=0x40000100:{0|0x3F800000|0x3F3504F3|0xBF000000|0x3E99999A|0x7FC00000} poke=0x40000104:{0|0x3F3504F3|0x3F000000|0xBE99999A}
// PON_FIXTURE qa: poke=0x40000108:{0|0x3F000000|0xBF3504F3|0x3F800000} poke=0x4000010C:{0x3F800000|0x3F3504F3|0x3F000000|0|0xBF800000}
// PON_FIXTURE qb: poke=0x40100100:{0|0x3F800000|0xBF3504F3|0x3F000000|0x3E99999A} poke=0x40100104:{0|0x3F3504F3|0xBF000000|0x3E99999A}
// PON_FIXTURE qb: poke=0x40100108:{0|0x3F000000|0x3F3504F3|0xBF800000|0x7FC00000} poke=0x4010010C:{0x3F800000|0xBF3504F3|0x3F000000|0|0x3F7FFFEF}
// PON_TEST: conv=thiscall args=ptr,ptr,{0|0x3F800000|0x3F000000|0x3E99999A|0x3F4CCCCD|0x7FC00000|0xBF000000} ret=void
// PON_TEST: use=qa use=qb seeds=256
PON_FUNC(0x00057DBB) void __thiscall Quat_Slerp_00057DBB(Quat* self, const Quat* a, const Quat* b, f32 t) {
    f32 dot = a->z * b->z + a->y * b->y + b->w * a->w + a->x * b->x;
    bool flip;
    if (0.0f > dot) {
        dot = 0.0f - dot;
        flip = true;
    } else {
        flip = false;
    }
    f32 w0, w1;
    if (1.0f - dot > 1e-5f) {
        x87 angle = Acos_00023F1D(dot);
        f32 angleF = (f32)angle;
        x87 s = sin((double)angle);
        f32 inv = (f32)(1.0L / s);
        w0 = (f32)(sin((double)((1.0L - t) * angleF)) * inv);
        w1 = (f32)(sin((double)((x87)angleF * t)) * inv);
    } else {
        w0 = 1.0f - t;
        w1 = t;
    }
    if (flip)
        w1 = 0.0f - w1;
    self->x = a->x * w0 + b->x * w1;
    self->y = a->y * w0 + w1 * b->y;
    self->z = a->z * w0 + w1 * b->z;
    self->w = b->w * w1 + w0 * a->w;
}

// ==== cloth ================================================================================
// Bind pose of bone `bone` -> world: p = bones[bone] * (R * (v - offset)), with
// the association orders of the original's inline expansions (they differ).
#define CLOTH_SUB(a, b) ((a) - FpKeep(b))

// One cloth update: places the collision capsules on the skeleton; while
// *settle counts down, the particles are reset to their bind positions (with a
// previous position that keeps them moving with the skeleton); otherwise the
// particles follow the root's movement (blended by how much it turned), then
// `iterations` (+1 when dt > 3) Verlet steps run: integration with damping,
// gravity and wind (along each particle's m_18), pinned particles put back on
// their bones, the span constraints, and the capsules (interpolated over the
// step) pushing the cloth out. *depth, *stretch and *windWork sum the last
// step's capsule depth, constraint corrections and wind.
// "cloth": one group (0x4E000000) of three links (0x4E100000: particles 0-2 on
// bones 0-2, link 2 pinned) and the pin list, two spans (0x4E200000), one
// capsule (0x4E300000); bind pose 0x4E400000 (rotations 0x4E500000, offsets
// 0x4E600000); bones (arg 7) identity-like matrices with translations.
// PON_FIXTURE cloth: poke=0x40200110:{1|1|2} poke=0x40200114:0x4E000000
// PON_FIXTURE cloth: poke=0x4E000000:2 poke=0x4E000004:0x4E200000 poke=0x4E000008:{1|1|0} poke=0x4E00000C:0x4E300000
// PON_FIXTURE cloth: poke=0x4E000010:{3|2|0} poke=0x4E000014:0x4E100000 poke=0x4E000018:{1|0} poke=0x4E00001C:0x4E700000
// PON_FIXTURE cloth: poke=0x4E000060:{0x3D4CCCCD|0x3E4CCCCD} poke=0x4E000064:0x3F800000 poke=0x4E000068:{0x3E99999A|0x3F000000|0x3DCCCCCD}
// PON_FIXTURE cloth: poke=0x4E00006C:{0x3F000000|0x3F19999A|0x3DCCCCCD} poke=0x4E000070:{1|2} poke=0x4E000074:0 poke=0x4E000078:{0xBF800000|0xC0000000} poke=0x4E00007C:0
// PON_FIXTURE cloth: poke=0x4E700000:2
// PON_FIXTURE cloth: poke=0x4E000080:1 poke=0x4E000084:0x4E200018 poke=0x4E000088:0 poke=0x4E000090:{1|0} poke=0x4E000094:0x4E100050
// PON_FIXTURE cloth: poke=0x4E000098:0
// PON_FIXTURE cloth: poke=0x4E100000:0 poke=0x4E100018:{0x415B3333|0x41200000} poke=0x4E10001C:{0x42C23333|0x424D3333} poke=0x4E100020:{0x3FD9999A|0xC131999A}
// PON_FIXTURE cloth: poke=0x4E100048:{0|1} poke=0x4E10004C:{0|0|1}
// PON_FIXTURE cloth: poke=0x4E100050:1 poke=0x4E100068:{0x41AF3333|0x41A00000} poke=0x4E10006C:{0x427D3333|0x42700000} poke=0x4E100070:{0x40833333|0x41200000}
// PON_FIXTURE cloth: poke=0x4E100098:{1|2} poke=0x4E10009C:0
// PON_FIXTURE cloth: poke=0x4E1000A0:2 poke=0x4E1000B8:{0x415B3333|0x42053333|0} poke=0x4E1000BC:{0x3F8CCCCD|0x42426666|0x42200000} poke=0x4E1000C0:{0x42053333|0x40133333|0}
// PON_FIXTURE cloth: poke=0x4E1000E8:{2|1|1} poke=0x4E1000EC:{1|0}
// PON_FIXTURE cloth: poke=0x4E200000:{0|1|0|9} poke=0x4E200004:{0x3F000000|0x3F800000} poke=0x4E200008:{0x3F000000|0x3E800000}
// PON_FIXTURE cloth: poke=0x4E20000C:0 poke=0x4E200010:1 poke=0x4E200014:{0x42C80000|0x43480000|0x41200000}
// PON_FIXTURE cloth: poke=0x4E200018:{1|0|1} poke=0x4E20001C:{0x3F000000|0x3F800000} poke=0x4E200020:{0x3F000000|0x3F400000}
// PON_FIXTURE cloth: poke=0x4E200024:1 poke=0x4E200028:2 poke=0x4E20002C:{0x43C80000|0x41200000}
// PON_FIXTURE cloth: poke=0x4E300000:{0x3E99999A|0} poke=0x4E300004:{0x42C23333|0x4247999A} poke=0x4E300008:{0x3FD9999A|0} poke=0x4E30000C:{0x41A00000|0x42700000}
// PON_FIXTURE cloth: poke=0x4E300010:{0x4198CCCD|0} poke=0x4E300014:{0x411B3333|0x41200000} poke=0x4E300018:{0x42653333|0} poke=0x4E30001C:{0|1} poke=0x4E300020:{1|2}
// PON_FIXTURE cloth: poke=0x4E400018:0x4E500000 poke=0x4E400020:0x4E600000
// PON_FIXTURE cloth: poke=0x4E500000:0x3F800000 poke=0x4E500004:0 poke=0x4E500008:0 poke=0x4E50000C:0 poke=0x4E500010:0x3F800000
// PON_FIXTURE cloth: poke=0x4E500014:0 poke=0x4E500018:0 poke=0x4E50001C:0 poke=0x4E500020:0x3F800000
// PON_FIXTURE cloth: poke=0x4E500024:0x3F19999A poke=0x4E500028:0x3F23D70A poke=0x4E50002C:0x3EF5C28F poke=0x4E500030:0xBF4CCCCD
// PON_FIXTURE cloth: poke=0x4E500034:0x3EF5C28F poke=0x4E500038:0x3EB851EC poke=0x4E50003C:0 poke=0x4E500040:0xBF19999A poke=0x4E500044:0x3F4CCCCD
// PON_FIXTURE cloth: poke=0x4E500048:0x3F800000 poke=0x4E50004C:0 poke=0x4E500050:0 poke=0x4E500054:0 poke=0x4E500058:0x3F800000
// PON_FIXTURE cloth: poke=0x4E50005C:0 poke=0x4E500060:0 poke=0x4E500064:0 poke=0x4E500068:0x3F800000
// PON_FIXTURE cloth: poke=0x4E600000:{0x3E99999A|0} poke=0x4E600004:{0x40BCCCCD|0x41200000} poke=0x4E600008:{0xC0533333|0} poke=0x4E60000C:{0x4124CCCD|0} poke=0x4E600010:0x42C96666
// PON_FIXTURE cloth: poke=0x4E600014:{0x3F666666|0} poke=0x4E600018:{0x4141999A|0} poke=0x4E60001C:{0x42480000|0x4247999A} poke=0x4E600020:{0xC0F66666|0x40A00000}
// PON_FIXTURE cloth: poke=0x40500100:0x3F800000 poke=0x40500104:0 poke=0x40500108:0 poke=0x4050010C:0 poke=0x40500110:0
// PON_FIXTURE cloth: poke=0x40500114:0x3F800000 poke=0x40500118:0 poke=0x4050011C:0 poke=0x40500120:0 poke=0x40500124:0
// PON_FIXTURE cloth: poke=0x40500128:0x3F800000 poke=0x4050012C:0 poke=0x40500130:{0|0x41200000} poke=0x40500134:0 poke=0x40500138:{0|0xC1200000} poke=0x4050013C:0x3F800000
// PON_FIXTURE cloth: poke=0x40600100:0x3F800000 poke=0x40600104:0 poke=0x40600108:0 poke=0x4060010C:0 poke=0x40600110:0
// PON_FIXTURE cloth: poke=0x40600114:0x3F800000 poke=0x40600118:0 poke=0x4060011C:0 poke=0x40600120:0 poke=0x40600124:0
// PON_FIXTURE cloth: poke=0x40600128:0x3F800000 poke=0x4060012C:0 poke=0x40600130:0x40A00000 poke=0x40600134:0x42C80000 poke=0x40600138:0 poke=0x4060013C:0x3F800000
// PON_FIXTURE cloth: poke=0x40600140:0x3EB851EC poke=0x40600144:0x3EF5C28F poke=0x40600148:0xBF4CCCCD poke=0x4060014C:0 poke=0x40600150:0xBF4CCCCD
// PON_FIXTURE cloth: poke=0x40600154:0x3F19999A poke=0x40600158:0 poke=0x4060015C:0 poke=0x40600160:0x3EF5C28F poke=0x40600164:0x3F23D70A
// PON_FIXTURE cloth: poke=0x40600168:0x3F19999A poke=0x4060016C:0 poke=0x40600170:0x4121999A poke=0x40600174:0x42493333 poke=0x40600178:0x40B66666 poke=0x4060017C:0x3F800000
// PON_FIXTURE cloth: poke=0x40600180:0 poke=0x40600184:0 poke=0x40600188:0x3F800000 poke=0x4060018C:0 poke=0x40600190:0
// PON_FIXTURE cloth: poke=0x40600194:0x3F800000 poke=0x40600198:0 poke=0x4060019C:0 poke=0x406001A0:0xBF800000 poke=0x406001A4:0
// PON_FIXTURE cloth: poke=0x406001A8:0 poke=0x406001AC:0 poke=0x406001B0:{0|0x41200000} poke=0x406001B4:0x42F00000 poke=0x406001B8:{0|0x41A00000} poke=0x406001BC:0x3F800000
// PON_FIXTURE cloth: poke=0x40000100:{0|0x41200000} poke=0x40000104:{0x42C80000|0x42700000} poke=0x40000108:{0|0x40A00000}
// PON_FIXTURE cloth: poke=0x4000010C:{0|0x41100000} poke=0x40000110:{0x42C80000|0x42B40000} poke=0x40000114:{0|0x40800000}
// PON_FIXTURE cloth: poke=0x40000118:{0|0x3F800000} poke=0x4000011C:0 poke=0x40000120:{0x3F800000|0}
// PON_FIXTURE cloth: poke=0x40000130:{0x41200000|0x41A00000} poke=0x40000134:{0x42A00000|0x42700000} poke=0x40000138:{0|0x7FC00000|0x41200000}
// PON_FIXTURE cloth: poke=0x4000013C:{0x41200000|0x41900000} poke=0x40000140:{0x42A00000|0x42800000} poke=0x40000144:0
// PON_FIXTURE cloth: poke=0x40000148:0x3F800000 poke=0x4000014C:0 poke=0x40000150:0
// PON_FIXTURE cloth: poke=0x40000160:{0x41F00000|0} poke=0x40000164:{0x42480000|0x42200000} poke=0x40000168:{0x40A00000|0}
// PON_FIXTURE cloth: poke=0x4000016C:{0x41F00000|0x41E00000} poke=0x40000170:0x42480000 poke=0x40000174:0x40A00000
// PON_FIXTURE cloth: poke=0x40000178:0 poke=0x4000017C:0x3F800000 poke=0x40000180:0
// PON_FIXTURE cloth: poke=0x40300100:{0|0|1|2} poke=0x002F3A04:{0|0x7F|0x7F|0x3} poke=0x002F3A00:{0x3D4CCCCD|0x3E000000}
// PON_FIXTURE cloth: poke=0x002F39FC:{1|2} poke=0x002F39F0:{0|0x3F800000} poke=0x002F39F4:{0xBF800000|0xC0000000} poke=0x002F39F8:0
// PON_FIXTURE cloth: poke=0x002F39EC:{0x3E99999A|0x3F000000|0x3DCCCCCD} poke=0x002F39E8:{0x3F000000|0x3F4CCCCD|0x3DCCCCCD}
// PON_FIXTURE cloth: poke=0x0030F890:{0|0x4D300000|0x4D300000} poke=0x002F39D0:{0|0x3F800000} poke=0x002F39D4:0 poke=0x002F39D8:{0|0xBF000000}
// PON_FIXTURE cloth: poke=0x002EEC54:0x4D000000 poke=0x4D000120:{7|7|1} poke=0x4D000124:{0|1}
// PON_TEST: args=ptr,ptr,{0x40200100|0x40200100|0},ptr,{0x3F800000|0x3F000000|0x40800000|0x40400000},ptr,ptr,int,{0x4E400000},ptr,ptr,ptr
// PON_TEST: ret=void use=cloth seeds=512 stub=0x00136580:{0|1|1}
// PON_TEST: execute=0x00067D16,0x000690D0,0x00067A31,0x00067731,0x00057DBB,0x00023F1D,0x001FA764,0x001FA0A4,0x001F91A8
PON_FUNC(0x00057F17) void ClothStep(FightPoint* pts, FightCapsuleState* caps, const FightSkeleton* skel, s32* settle,
                                    f32 dt, Mat4* prevRoot, Mat4* bones, s32, const FightBind* bind, f32* depth,
                                    f32* stretch, f32* windWork) {
    if (skel == NULL)
        return;
    *depth = 0.0f;
    *stretch = 0.0f;
    *windWork = 0.0f;
    const FightBoneGroup* g0 = skel->groups;
    if (!(s_clothInit & 1)) {
        s_clothInit |= 1;
        s_clothDamping = g0->damping;
    }
    if (!(s_clothInit & 2)) {
        s_clothInit |= 2;
        s_clothIterations = g0->iterations;
    }
    if (!(s_clothInit & 4)) {
        s_clothInit |= 4;
        s_clothGravity = g0->gravity;
    }
    if (!(s_clothInit & 8)) {
        s_clothInit |= 8;
        s_clothBlendBase = g0->blendBase;
    }
    if (!(s_clothInit & 0x10)) {
        s_clothInit |= 0x10;
        s_clothBlendScale = g0->blendScale;
    }
    if (!(s_clothInit & 0x20)) {
        s_clothInit |= 0x20;
        s_clothWindCopy.x = 0.0f;
        s_clothWindCopy.y = 0.0f;
        s_clothWindCopy.z = 0.0f;
    }
    if (!(s_clothInit & 0x40))
        s_clothInit |= 0x40;
    f32 windStrength = g0->windStrength;
    Vec3 p0 = pts[0].pos;
    if (g_wind_0030F890 == NULL ||
        g_wind_0030F890->Query_00136580(&p0, 100.0f, windStrength, &s_clothWind, 0, 0x400, 0) == 0) {
        s_clothWind.x = 0.0f;
        s_clothWind.y = 0.0f;
        s_clothWind.z = 0.0f;
    }
    Vec3 wind = s_clothWind;
    s_clothWindCopy = wind;
    Vec3 gravity = s_clothGravity;

    // The capsules on the skeleton.
    for (s32 g = 0; g < skel->count; g++) {
        FightCapsuleState* cs = caps;
        for (s32 k = 0; k < skel->groups[g].capsuleCount; k++, cs++) {
            const FightCapsule* c = &skel->groups[g].capsules[k];
            Vec3 ea = c->a;
            Vec3 eb = c->b;
            f32 wa[3], wb[3];
            {
                s32 bone = c->boneA;
                const Vec3* o = &bind->offsets[bone];
                f32 dx = ea.x - o->x;
                f32 dy = ea.y - o->y;
                f32 dz = ea.z - o->z;
                const f32* r = bind->rot[bone];
                f32 x = r[2] * dz + r[1] * dy + r[0] * dx;
                f32 y = r[3] * dx + r[5] * dz + r[4] * dy;
                f32 z = r[6] * dx + r[8] * dz + r[7] * dy;
                const f32* m = bones[bone].m;
                wa[0] = m[4] * y + m[8] * z + m[0] * x + m[12];
                wa[1] = m[5] * y + m[1] * x + m[9] * z + m[13];
                wa[2] = m[6] * y + m[2] * x + m[10] * z + m[14];
            }
            {
                s32 bone = c->boneB;
                const Vec3* o = &bind->offsets[bone];
                f32 dy = eb.y - o->y;
                f32 dz = eb.z - o->z;
                f32 dx = eb.x - o->x;
                const f32* r = bind->rot[bone];
                f32 x = r[2] * dz + r[1] * dy + r[0] * dx;
                f32 y = r[3] * dx + r[5] * dz + r[4] * dy;
                f32 z = r[6] * dx + r[8] * dz + r[7] * dy;
                const f32* m = bones[bone].m;
                wb[0] = m[4] * y + m[8] * z + m[0] * x + m[12];
                wb[1] = m[5] * y + m[1] * x + m[9] * z + m[13];
                wb[2] = m[6] * y + m[2] * x + m[10] * z + m[14];
            }
            cs->prevA = cs->a;
            cs->prevB = cs->b;
            cs->a.x = wa[0];
            cs->a.y = wa[1];
            cs->a.z = wa[2];
            cs->b.x = wb[0];
            cs->b.y = wb[1];
            cs->b.z = wb[2];
        }
    }

    if (*settle != 0) {
        // Settling: the particles sit on their bind positions.
        *settle = *settle - 1;
        for (s32 g = 0; g < skel->count; g++) {
            const FightBoneGroup* group = &skel->groups[g];
            const FightBoneLink* link = group->links;
            if (group->count > 0) {
                f32 k = (1.0f - dt) / dt;
                for (s32 j = 0; j < group->count; j++, link++) {
                    FightPoint* p = &pts[link->point];
                    p->prev = p->pos;
                    p->pos = link->rest;
                    const Vec3* o = &bind->offsets[link->bone];
                    p->pos.x = p->pos.x - o->x;
                    p->pos.y = p->pos.y - o->y;
                    p->pos.z = p->pos.z - o->z;
                    const f32* r = bind->rot[link->bone];
                    f32 x = r[1] * p->pos.y + r[2] * p->pos.z + r[0] * p->pos.x;
                    f32 y = r[3] * p->pos.x + r[4] * p->pos.y + r[5] * p->pos.z;
                    f32 z = r[6] * p->pos.x + r[7] * p->pos.y + r[8] * p->pos.z;
                    p->pos.x = x;
                    p->pos.y = y;
                    p->pos.z = z;
                    const f32* m = bones[link->bone].m;
                    f32 wx = m[8] * z + m[4] * p->pos.y + m[0] * p->pos.x + m[12];
                    f32 wy = m[1] * p->pos.x + m[9] * p->pos.z + m[5] * p->pos.y + m[13];
                    f32 wz = m[2] * p->pos.x + m[10] * p->pos.z + m[6] * p->pos.y + m[14];
                    p->pos.x = wx;
                    p->pos.z = wz;
                    p->pos.y = wy;
                    f32 px = CLOTH_SUB(p->prev.x, (wx - p->prev.x) * k);
                    p->prev.y = CLOTH_SUB(p->prev.y, (wy - p->prev.y) * k);
                    p->prev.x = px;
                    p->prev.z = CLOTH_SUB(p->prev.z, (wz - p->prev.z) * k);
                }
            }
        }
        for (s32 g = 0; g < skel->count; g++) {
            if (skel->groups[g].capsuleCount > 0) {
                f32 k = (1.0f - dt) / dt;
                FightCapsuleState* cs = caps;
                for (s32 j = 0; j < skel->groups[g].capsuleCount; j++, cs++) {
                    f32 dx = cs->a.x - cs->prevA.x;
                    f32 dy = cs->a.y - cs->prevA.y;
                    f32 dz = cs->a.z - cs->prevA.z;
                    cs->prevA.x = CLOTH_SUB(cs->prevA.x, dx * k);
                    cs->prevA.y = CLOTH_SUB(cs->prevA.y, dy * k);
                    cs->prevA.z = CLOTH_SUB(cs->prevA.z, dz * k);
                    dx = cs->b.x - cs->prevB.x;
                    dy = cs->b.y - cs->prevB.y;
                    dz = cs->b.z - cs->prevB.z;
                    f32 bx = CLOTH_SUB(cs->prevB.x, dx * k);
                    cs->prevB.y = CLOTH_SUB(cs->prevB.y, dy * k);
                    cs->prevB.x = bx;
                    cs->prevB.z = CLOTH_SUB(cs->prevB.z, dz * k);
                }
            }
        }
        Mat4_Assign_00056CDB(prevRoot, &bones[2]);
        return;
    }

    // The root's movement since the last update, blended by how much it turned.
    const Mat4* root = &bones[2];
    f32 c = (root->m[6] * prevRoot->m[6] + prevRoot->m[10] * root->m[10] + root->m[5] * prevRoot->m[5] +
             prevRoot->m[9] * root->m[9] + root->m[2] * prevRoot->m[2] + root->m[1] * prevRoot->m[1] +
             root->m[4] * prevRoot->m[4] + prevRoot->m[8] * root->m[8] + prevRoot->m[0] * root->m[0]) *
            0.333f;
    f32 blend = (1.0f - c * c * c) * s_clothBlendScale / dt + s_clothBlendBase;
    if (0.2f > blend)
        blend = 0.2f;
    if (blend > 0.8f)
        blend = 0.8f;
    s32 steps = s_clothIterations;
    if (dt > 3.0f)
        steps++;
    f32 fsteps = (f32)steps;
    f32 step = 1.0f - dt / fsteps;
    Quat qNow, qPrev, q;
    Quat_FromMatrix_00067D16(&qNow, root);
    Quat_FromMatrix_00067D16(&qPrev, prevRoot);
    Quat_Slerp_00057DBB(&q, &qPrev, &qNow, blend);
    Vec3 t;
    t.x = (root->m[12] - prevRoot->m[12]) * blend + prevRoot->m[12];
    t.y = (root->m[13] - prevRoot->m[13]) * blend + prevRoot->m[13];
    t.z = (root->m[14] - prevRoot->m[14]) * blend + prevRoot->m[14];
    Mat4 r;
    Mat4_FromQuatTrans_000690D0(&r, &q, &t);
    const f32* pm = prevRoot->m;
    for (s32 g = 0; g < skel->count; g++) {
        const FightBoneGroup* group = &skel->groups[g];
        const FightBoneLink* link = group->links;
        for (s32 j = 0; j < group->count; j++, link++) {
            if (link->pinned)
                continue;
            FightPoint* p = &pts[link->point];
            {
                Vec3 v = p->prev;
                f32 dy = v.y - pm[13];
                f32 dz = v.z - pm[14];
                f32 dx = v.x - pm[12];
                f32 lx = dz * pm[2] + dy * pm[1] + pm[0] * dx;
                f32 ly = dx * pm[4] + dz * pm[6] + dy * pm[5];
                f32 lz = dz * pm[10] + dy * pm[9] + dx * pm[8];
                p->prev.x = r.m[8] * lz + r.m[0] * lx + r.m[4] * ly + r.m[12];
                p->prev.y = r.m[9] * lz + r.m[5] * ly + r.m[1] * lx + r.m[13];
                p->prev.z = r.m[10] * lz + r.m[6] * ly + r.m[2] * lx + r.m[14];
            }
            {
                f32 dx = p->pos.x - pm[12];
                f32 dy = p->pos.y - pm[13];
                f32 dz = p->pos.z - pm[14];
                f32 lx = dz * pm[2] + dy * pm[1] + pm[0] * dx;
                f32 ly = dx * pm[4] + dz * pm[6] + dy * pm[5];
                f32 lz = dz * pm[10] + dy * pm[9] + dx * pm[8];
                p->pos.x = r.m[8] * lz + lx * r.m[0] + r.m[4] * ly + r.m[12];
                p->pos.y = r.m[9] * lz + r.m[5] * ly + r.m[1] * lx + r.m[13];
                p->pos.z = r.m[10] * lz + r.m[6] * ly + r.m[2] * lx + r.m[14];
            }
        }
        // The capsules' previous ends (the first group's count, for every group).
        Vec3* e = &caps->prevA;
        for (s32 i = 0; i < skel->groups->capsuleCount * 2; i++, e = (Vec3*)((u8*)e + 0x18)) {
            Vec3 v = *e;
            f32 dy = v.y - pm[13];
            f32 dz = v.z - pm[14];
            f32 dx = v.x - pm[12];
            f32 lx = dz * pm[2] + dy * pm[1] + pm[0] * dx;
            f32 ly = dx * pm[4] + dz * pm[6] + dy * pm[5];
            f32 lz = dz * pm[10] + dy * pm[9] + dx * pm[8];
            e->x = lz * r.m[8] + lx * r.m[0] + r.m[4] * ly + r.m[12];
            e->y = lz * r.m[9] + r.m[5] * ly + r.m[1] * lx + r.m[13];
            e->z = lz * r.m[10] + r.m[6] * ly + r.m[2] * lx + r.m[14];
        }
    }
    Mat4_Assign_00056CDB(prevRoot, &bones[2]);

    f32 damping = 1.0f - s_clothDamping;
    for (s32 it = 0; it < steps; it++) {
        f32 f = ((f32)it + 1.0f) / fsteps;
        *windWork = 0.0f;
        *stretch = 0.0f;
        *depth = 0.0f;
        // Verlet integration with damping, gravity and wind.
        for (s32 g = 0; g < skel->count; g++) {
            const FightBoneGroup* group = &skel->groups[g];
            const FightBoneLink* link = group->links;
            for (s32 j = 0; j < group->count; j++, link++) {
                if (link->pinned)
                    continue;
                FightPoint* p = &pts[link->point];
                Vec3 q0 = p->prev;
                Vec3 p1 = p->pos;
                f32 vz = (p1.z - q0.z) * step;
                f32 vx = (p1.x - q0.x) * step;
                f32 nx = CLOTH_SUB(p1.x, vx);
                f32 nz = CLOTH_SUB(p1.z, vz);
                p->prev.x = nx;
                p->prev.z = nz;
                f32 vy = (p1.y - q0.y) * step;
                f32 ny = CLOTH_SUB(p1.y, vy);
                p->prev.y = ny;
                p->pos.x = nx;
                p->pos.y = ny;
                p->pos.z = nz;
                f32 x = (nx - CLOTH_SUB(q0.x, vx)) * damping + p->pos.x + gravity.x;
                f32 y = (ny - CLOTH_SUB(q0.y, vy)) * damping + p->pos.y + gravity.y;
                f32 z = (nz - CLOTH_SUB(q0.z, vz)) * damping + p->pos.z + gravity.z;
                x87 w = fabs((double)((x87)wind.z * p->m_18.z + (x87)wind.y * p->m_18.y + (x87)wind.x * p->m_18.x));
                f32 wf = (f32)w;
                *windWork = (f32)(w + *windWork);
                p->pos.x = wind.x * wf + x;
                p->pos.y = wind.y * wf + y;
                p->pos.z = wind.z * wf + z;
            }
        }
        // Pinned particles back on their bones.
        for (s32 g = 0; g < skel->count; g++) {
            const FightBoneGroup* group = &skel->groups[g];
            for (s32 j = 0; j < group->pinnedCount; j++) {
                const FightBoneLink* link = &group->links[group->pinned[j]];
                FightPoint* p = &pts[link->point];
                p->pos = link->rest;
                const Vec3* o = &bind->offsets[link->bone];
                p->pos.x = p->pos.x - o->x;
                p->pos.y = p->pos.y - o->y;
                p->pos.z = p->pos.z - o->z;
                const f32* rr = bind->rot[link->bone];
                f32 x = rr[2] * p->pos.z + rr[1] * p->pos.y + p->pos.x * rr[0];
                f32 y = rr[5] * p->pos.z + rr[4] * p->pos.y + rr[3] * p->pos.x;
                f32 z = rr[8] * p->pos.z + rr[7] * p->pos.y + rr[6] * p->pos.x;
                p->pos.x = x;
                p->pos.y = y;
                p->pos.z = z;
                const f32* m = bones[link->bone].m;
                f32 wx = m[8] * z + m[4] * p->pos.y + m[0] * p->pos.x + m[12];
                f32 wy = m[9] * z + m[5] * p->pos.y + m[1] * p->pos.x + m[13];
                f32 wz = m[10] * p->pos.z + m[6] * p->pos.y + m[2] * p->pos.x + m[14];
                p->pos.z = wz;
                p->pos.x = wx;
                p->pos.y = wy;
            }
        }
        // Constraints and capsules.
        for (s32 g = 0; g < skel->count; g++) {
            const FightBoneGroup* group = &skel->groups[g];
            const FightBoneSpan* span = group->spans;
            for (s32 i = 0; i < group->spanCount; i++, span++) {
                u32 type = span->flags & 7;
                if (type == 0) {
                    FightPoint* b = &pts[span->b];
                    f32 w0 = span->w0;
                    FightPoint* a = &pts[span->a];
                    f32 dx = b->pos.x - a->pos.x;
                    f32 dy = b->pos.y - a->pos.y;
                    f32 dz = b->pos.z - a->pos.z;
                    f32 ax = a->pos.x;
                    f32 s = span->rest / (dz * dz + dy * dy + dx * dx + span->rest) - 0.5f;
                    dy = dy * s;
                    dz = dz * s;
                    dx = dx * s;
                    a->pos.x = CLOTH_SUB(ax, span->w0 * dx);
                    a->pos.y = CLOTH_SUB(a->pos.y, span->w0 * dy);
                    a->pos.z = CLOTH_SUB(a->pos.z, w0 * dz);
                    dy = dy * span->w1;
                    dz = dz * span->w1;
                    dx = dx * span->w1;
                    b = &pts[span->b];
                    b->pos.x = b->pos.x + dx;
                    b->pos.y = dy + b->pos.y;
                    b->pos.z = dz + b->pos.z;
                    *stretch = dz * dz + dy * dy + dx * dx + *stretch;
                } else if (type == 1) {
                    FightPoint* b = &pts[span->b];
                    f32 bx = b->pos.x, by = b->pos.y, bz = b->pos.z;
                    FightPoint* a = &pts[span->a];
                    f32 dy = by - a->pos.y;
                    f32 dz = bz - a->pos.z;
                    f32 dx = bx - a->pos.x;
                    f32 s = span->rest / (dz * dz + dy * dy + dx * dx + span->rest) - 0.5f;
                    if (s > 0.0f) {
                        f32 ax = a->pos.x;
                        dx = dx * s;
                        dy = dy * s;
                        dz = dz * s;
                        a->pos.x = CLOTH_SUB(ax, span->w0 * dx);
                        a->pos.y = CLOTH_SUB(a->pos.y, span->w0 * dy);
                        a->pos.z = CLOTH_SUB(a->pos.z, span->w0 * dz);
                        b = &pts[span->b];
                        dx = dx * span->w1;
                        dy = dy * span->w1;
                        dz = dz * span->w1;
                        b->pos.x = dx + b->pos.x;
                        b->pos.y = dy + b->pos.y;
                        b->pos.z = dz + b->pos.z;
                    }
                }
            }
            // The spans a capsule tests: from the last one down to the first
            // without flags.
            s32 n = group->spanCount;
            for (s32 i = 0; i < group->spanCount; i++) {
                if (group->spans[i].flags == 0) {
                    n -= i;
                    break;
                }
            }
            const FightCapsuleState* cs = caps;
            for (s32 k = 0; k < group->capsuleCount; k++, cs++) {
                f32 radius = skel->groups[g].capsules[k].radius;
                Vec3 a;
                a.x = (cs->a.x - cs->prevA.x) * f + cs->prevA.x;
                a.y = cs->prevA.y + f * (cs->a.y - cs->prevA.y);
                a.z = cs->prevA.z + f * (cs->a.z - cs->prevA.z);
                Vec3 b;
                b.x = (cs->b.x - cs->prevB.x) * f + cs->prevB.x;
                b.y = cs->prevB.y + f * (cs->b.y - cs->prevB.y);
                b.z = cs->prevB.z + f * (cs->b.z - cs->prevB.z);
                PushBonesOutOfCapsule(&a, &b, radius, group, pts, depth, radius > 35.0f, n);
            }
            if (g_gamePointers->level == 7 && g_gamePointers->loadpoint == 0) {
                Vec3 a, b;
                a.x = bones[0].m[12];
                a.y = g_clothGroundY - g_clothGroundRadius;
                a.z = bones[0].m[14] - g_clothGroundHalfLength;
                b.x = bones[0].m[12];
                b.y = a.y;
                b.z = bones[0].m[14] + g_clothGroundHalfLength;
                PushBonesOutOfCapsule(&a, &b, g_clothGroundRadius, group, pts, depth, 1, n);
            }
        }
    }
}

// ==== fight triangle: vector helpers ==========================================================
// sqrt(x*x + z*z): the SSE sum is rounded to float, the CRT result stays in ST0.
// PON_TEST: conv=thiscall ret=double use=self execute=0x001F91A8
PON_FUNC(0x0005959A) x87 __thiscall Vec3_LengthXZ_0005959A(const Vec3* v) {
    f32 sq = v->x * v->x + v->z * v->z;
    return sqrt(sq);
}

// PON_TEST: conv=thiscall args=ptr ret=double use=self use=a execute=0x001F91A8
PON_FUNC(0x000595CF) x87 __thiscall Vec3_DistanceXZ_000595CF(const Vec3* v, const Vec3* other) {
    f32 dx = v->x - other->x;
    f32 dz = v->z - other->z;
    f32 sq = dx * dx + dz * dz;
    return sqrt(sq);
}

// PON_TEST: conv=thiscall ret=bool poke=0x4F000100:{0|0|0|0x80000000|1|0x7FC00000}
// PON_TEST: poke=0x4F000104:{0|0|0|0x80000000|0x3F800000|0x7FC00000} poke=0x4F000108:{0|0|0|0x80000000|0xBF800000|0x7FC00000}
PON_FUNC(0x00059611) bool __thiscall Vec3_IsZero_00059611(const Vec3* v) {
    return v->x == 0.0f && v->y == 0.0f && v->z == 0.0f;
}

// The slot's default constructor (see FightTriangle.h).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00059644) FightSlot* __thiscall FightSlot_Construct(FightSlot* self) {
    VectorConstructorIterator_00011087(self->tri, sizeof(Vec3), 3, (void*)&Vec3_EmptyCtor_000FA33B);
    return self;
}

// PON_TEST: conv=thiscall args={-1|0|1|2|3|4|5|6|7|0x7FFFFFFE} ret=void
PON_FUNC(0x0005965D) void FightCom::Clear(u32 mask) {
    if (mask == 0xFFFFFFFF) {
        memset(slots, 0, sizeof(slots));
        return;
    }
    for (s32 i = 0; i < 6; i++) {
        if (mask & 1)
            slots[i].occupant = NULL;
        if (mask & 2) {
            slots[i].pos.x = 0.0f;
            slots[i].pos.y = 0.0f;
            slots[i].pos.z = 0.0f;
        }
        if (mask & 4) {
            m_waiting[i] = NULL;
            slots[i].m_08 = 0;
        }
    }
}

// True when p and q lie on the same side of the line a-b (the cross products
// (b - a) x (p - a) and (b - a) x (q - a) do not point apart). A bool in the
// original; its caller compares the byte with 1 (`== true`), so it is a u8 here.
// PON_TEST: args=float,float,float,float,float,float,float,float,float,float,float,float ret=bool
// PON_TEST: seeds=128
PON_FUNC(0x000596CD) u8 SameSideOfLine(Vec3 p, Vec3 q, Vec3 a, Vec3 b) {
    f32 ey = b.y - a.y;
    f32 ez = b.z - a.z;
    f32 py = p.y - a.y;
    f32 pz = p.z - a.z;
    f32 ex = b.x - a.x;
    f32 px = p.x - a.x;
    f32 cpx = pz * ey - py * ez;
    f32 cpy = ez * px - pz * ex;
    f32 cpz = py * ex - px * ey;
    f32 qx = q.x - a.x;
    f32 qy = q.y - a.y;
    f32 qz = q.z - a.z;
    f32 cqz = qy * ex - qx * ey;
    f32 cqy = ez * qx - qz * ex;
    f32 cqx = qz * ey - qy * ez;
    f32 dot = cqz * cpz + cqy * cpy + cqx * cpx;
    return dot >= 0.0f;
}

// True when p lies in the triangle a, b, c, all projected onto the XZ plane.
// SameSideOfLine is stubbed (any byte, only 1 counts) or executed.
// PON_TEST: args=float,float,float,float,float,float,float,float,float,float,float,float ret=bool seeds=64
// PON_TEST: stub=0x000596CD:{0|1|1|1|2|0xFF}
PON_FUNC(0x000597B8) bool PointInTriangleXZ(Vec3 p, Vec3 a, Vec3 b, Vec3 c) {
    Vec3 p0 = {p.x, 0.0f, p.z};
    Vec3 a0 = {a.x, 0.0f, a.z};
    Vec3 b0 = {b.x, 0.0f, b.z};
    Vec3 c0 = {c.x, 0.0f, c.z};
    if (SameSideOfLine(p0, a0, b0, c0) != 1)
        return false;
    if (SameSideOfLine(p0, b0, a0, c0) != 1)
        return false;
    if (SameSideOfLine(p0, c0, a0, b0) != 1)
        return false;
    return true;
}

// ==== fight triangle (1/2) ==================================================================
// "triangle": the actor at 0x4E000000 (position (100, 0, 50)), slot positions
// around it, NaN / zero cases per seed.
// PON_FIXTURE tri: poke=0x4F000100:0x4E000000 poke=0x4E0000CC:0x42C80000 poke=0x4E0000D0:{0|0x41200000} poke=0x4E0000D4:0x42480000
// PON_FIXTURE tri: poke=0x4F000126:{0x43480000|0x42C80000|0x3F8CCCCD|0x7FC00000|0xC3480000} poke=0x4F00012A:{0|0x41200000|0x7FC00000}
// PON_FIXTURE tri: poke=0x4F00012E:{0x43480000|0x42480000|0x46000000|0xC2F00000}
// PON_FIXTURE tri: poke=0x4F00016A:{0x43480000|0x42C80000|0x3F8CCCCD|0xC3480000} poke=0x4F00016E:{0|0x41200000}
// PON_FIXTURE tri: poke=0x4F000172:{0x43480000|0x42480000|0x46000000|0xC2F00000}

// Places the slot's triangle: a corner opposite the slot across the actor
// (tri[0]) and two corners `depth` apart across the line actor-slot, `width` / 2
// beyond the slot. With the debug flag it draws the triangle, the long edges
// shortened by g_fightDebugLineShorten.
// PON_TEST: conv=thiscall args={0|1},float,float ret=void use=tri seeds=128
// PON_TEST: poke=0x002EF594:0x4D000000 poke=0x4D0001F0:{0|1}
PON_FUNC(0x00059952) void FightCom::BuildSlotTriangle(s32 i, f32 width, f32 depth) {
    FightSlot* s = &slots[i];
    Vec3 o;
    o.x = m_actor->pos.x;
    o.y = s->pos.y;
    o.z = m_actor->pos.z;
    Vec3 d;
    d.x = s->pos.x - o.x;
    d.y = s->pos.y - s->pos.y;
    d.z = s->pos.z - o.z;
    f32 len = (f32)Vec3_LengthXZ_0005959A(&d);
    d.Normalize_00023E46();
    f32 hw = (f32)(width * 0.5);
    f32 hd = (f32)(depth * 0.5);
    Vec3 c;
    c.x = s->pos.x + d.x * hw;
    c.y = s->pos.y + d.y * hw;
    c.z = s->pos.z + d.z * hw;
    // d x (0, 1, 0), multiplications by 1 folded
    Vec3 n;
    n.x = d.y * 0.0f - FpKeep(d.z);
    n.y = d.z * 0.0f - FpKeep(d.x * 0.0f);
    n.z = d.x - FpKeep(d.y * 0.0f);
    s->tri[0].x = o.x - FpKeep(d.x * len);
    s->tri[0].y = o.y - FpKeep(d.y * len);
    s->tri[0].z = o.z - FpKeep(d.z * len);
    s->tri[1].x = n.x * hd + c.x;
    s->tri[1].y = n.y * hd + c.y;
    s->tri[1].z = n.z * hd + c.z;
    s->tri[2].x = c.x - FpKeep(n.x * hd);
    s->tri[2].y = c.y - FpKeep(n.y * hd);
    s->tri[2].z = c.z - FpKeep(n.z * hd);
    if (g_debugSettings->m_1F0 != 0) {
        DebugDraw5_00023ECD(1, &s->tri[1], &s->tri[2], 0, 5.0f);
        Vec3 e;
        e.x = s->tri[0].x - s->tri[1].x;
        e.y = s->tri[0].y - s->tri[1].y;
        e.z = s->tri[0].z - s->tri[1].z;
        e.Normalize_00023E46();
        f32 f = len - (f32)g_fightDebugLineShorten;
        Vec3 p1;
        p1.x = s->tri[1].x + e.x * f;
        p1.y = s->tri[1].y + e.y * f;
        p1.z = s->tri[1].z + e.z * f;
        e.x = s->tri[0].x - s->tri[2].x;
        e.y = s->tri[0].y - s->tri[2].y;
        e.z = s->tri[0].z - s->tri[2].z;
        e.Normalize_00023E46();
        f = len - (f32)g_fightDebugLineShorten;
        Vec3 p2;
        p2.x = s->tri[2].x + e.x * f;
        p2.y = s->tri[2].y + e.y * f;
        p2.z = s->tri[2].z + e.z * f;
        DebugDraw5_00023ECD(1, &p1, &s->tri[1], 0, 5.0f);
        DebugDraw5_00023ECD(1, &s->tri[2], &p2, 0, 5.0f);
        DebugDraw5_00023ECD(1, &p1, &p2, 0, 5.0f);
    }
}

// Collision objects of type 0xE within `radius` of `pos`.
// PON_TEST: conv=thiscall args=float,float,float,float ret=int poke=0x002EEC54:0x4D000000
// PON_TEST: poke=0x4D0001BC:{0x4C000000|0}
PON_FUNC(0x00059CDA) s32 FightCom::CountObstacles(Vec3 pos, f32 radius) {
    return CollisionWorld_Count_00104CD8(g_gamePointers->collisionWorld, pos, radius, 0xE);
}

// True when another fighting actor (AI with a FightAI and a brain, not dead /
// excluded, brain timer reached) has this actor's AI as its m_39C.
// Actors: 0x4E000000 -> 0x4E001000 -> 0x4E002000 (or shorter); one of them may be
// this triangle's actor.
// PON_FIXTURE others: poke=0x002EEC54:0x4D000000 poke=0x4D00014C:{0x4E000000|0x4E000000|0}
// PON_FIXTURE others: poke=0x4E000080:{0x4E001000|0x4E001000|0} poke=0x4E001080:{0x4E002000|0} poke=0x4E002080:0
// PON_FIXTURE others: poke=0x4F000100:{0x4E000000|0x4E001000|0x4E005000}
// PON_FIXTURE others: poke=0x4E000178:{0x4C000000|0} poke=0x4E001178:{0x4C001000|0x4C001000|0} poke=0x4E002178:0x4C002000
// PON_FIXTURE others: poke=0x4C000864:0x4B000000 poke=0x4C001864:{0x4B001000|0x4B001000|0} poke=0x4C002864:0x4B002000
// PON_FIXTURE others: poke=0x4E00016C:0x4A000000 poke=0x4E00116C:{0x4A001000|0x4A001000|0} poke=0x4E00216C:0x4A002000
// PON_FIXTURE others: poke=0x4C0005D4:{0|0|0x200} poke=0x4C0015D4:{0|0|0x400000|0x10} poke=0x4C0025D4:0
// PON_FIXTURE others: poke=0x4E005178:{0x4C001000|0x4C002000}
// PON_FIXTURE others: poke=0x4B00039C:{0x4C001000|0} poke=0x4B00139C:{0x4C001000|0x4C002000|0} poke=0x4B00239C:{0x4C002000|0x4C001000}
// PON_TEST: conv=thiscall ret=bool use=others seeds=256 stub=0x00083751:{1|1|1|0|2}
PON_FUNC(0x00059D1C) bool FightCom::IsTargetOfOthers() {
    FightActor* a = (FightActor*)g_gamePointers->m_14C;
    while (a != NULL) {
        FightActor* next = a->next;
        if (a != m_actor) {
            FightActorAI* ai = a->ai;
            if (ai != NULL && ai->fightAI != NULL && a->m_brain != NULL && !(ai->m_flags5D4 & 0x400200) &&
                a->m_brain->TimeReached_00083751(0x14) &&
                ai->fightAI->m_39C == m_actor->ai)
                return true;
        }
        a = next;
    }
    return false;
}

// Moves slot i onto the nav mesh: when its polygon is the actor's own and the
// straight path to it stays on the mesh, the slot gets the mesh point and (every
// sixth update) is dropped when obstacles are near; its triangle is rebuilt.
// Otherwise the slot is invalid. Outer slots wait g_fightOuterSlotWait frames.
// PON_FIXTURE slot: poke=0x4E00016C:0x4A000000 poke=0x4A00005C:0x49000000 poke=0x4E0001A0:0x48000000
// PON_FIXTURE slot: poke=0x4F0002CD:{0|1|2|0x80} poke=0x4F0002CE:{0|1|2} poke=0x4F0002D0:{0|1}
// PON_TEST: conv=thiscall args={0|1|3|4|5},{0x47000000|0} ret=void use=tri use=slot seeds=256
// PON_TEST: stub=0x000A29C1:{0x47000000|0x47000000|0x47000000|0x47001000|0}
// PON_TEST: stub=0x000A1DDB:{0|0|1} stub=0x000A07FF:this stub=0x00059CDA:{0|0|1|-1}
// PON_TEST: poke=0x47000000:0x43480000 poke=0x47000004:0x41200000 poke=0x47000008:0x42F00000 poke=0x4700007C:77
PON_FUNC(0x00059D9A) void FightCom::UpdateSlot(s32 i, NavPoly* actorPoly) {
    FightSlot* s = &slots[i];
    s->claim = -1;
    s->claimChoice = -1;
    FightBrain* brain = m_actor->m_brain;
    bool otherPoly = false;
    NavPoly* poly = g_navMesh_00300830.FindPoly_000A29C1(((FightComTeam*)m_actor->m_team)->id, s->pos, 0, 1);
    s32 stamp = g_navStamp_00303AFC;
    if (poly == NULL)
        return;
    s32 layer = -1;
    if (actorPoly == poly)
        layer = brain->agent->m_25C;
    else
        otherPoly = true;
    // A direction that is normalized but not used: its storage takes the result below.
    Vec3 d;
    d.x = s->pos.x - m_actor->pos.x;
    d.y = s->pos.y - m_actor->pos.y;
    d.z = s->pos.z - m_actor->pos.z;
    d.Normalize_00023E46();
    if (!otherPoly && poly->TestPath_000A1DDB(&m_actor->pos, &s->pos, layer, stamp) == 0) {
        s32 stamp2 = g_navStamp_00303AFC;
        s->pos = *poly->ProjectPoint_000A07FF(&d, &s->pos, stamp2);
        s->valid = 1;
        s->m_3C = poly->m_7C;
        s->m_40 = stamp2;
        s8* wait = &m_navWait[i];
        if (*wait == 0) {
            if (CountObstacles(s->pos, 50.0f) > 0)
                s->valid = 0;
            *wait = 6;
        } else {
            *wait = (s8)(*wait - 1);
            if (*wait <= 0)
                *wait = 0;
        }
        if (s->valid) {
            BuildSlotTriangle(i, g_fightSlotTriWidth, g_fightSlotTriDepth);
            return;
        }
        memset(s->tri, 0, sizeof(s->tri));
    } else {
        memset(s->tri, 0, sizeof(s->tri));
        s->valid = 0;
    }
    if (i >= 3)
        s->wait = g_fightOuterSlotWait;
}

// The offset of slot direction i from (x, y, z) rotated about Y (1: 120, 2: -120,
// 3: 180, 4: -60, 5: 60 degrees; 0 and others: unrotated) and scaled by that
// direction's distance (inner 240, outer 340, front 180).
// PON_FIXTURE rot: poke=0x002F3A30:0x3F000000 poke=0x002F3A34:0x3F5DB3D7 poke=0x002F3A38:0xB3BBBD2E
// PON_FIXTURE rot: poke=0x002F3A3C:0xBF000000 poke=0x002F3A40:0x3F5DB3D7 poke=0x002F3A44:0xBF5DB3D7
// PON_FIXTURE rot: poke=0x002F3A48:0xBF5DB3D7 poke=0x002F3A4C:0x3F000000 poke=0x002F3A50:0xBF800000 poke=0x002F3A54:0xBF000000
// PON_TEST: conv=thiscall args=ptr,{0|1|2|3|4|5|6|-1},float,float,float ret=void use=rot seeds=128
PON_FUNC(0x00059F89) void FightCom::SlotOffset(Vec3* out, s32 i, f32 x, f32 y, f32 z) {
    s32 dist = g_fightSlotDistFront;
    f32 rx = x;
    f32 rz = z;
    f32 s, c;
    switch (i) {
    case 1:
        s = g_sin120;
        c = g_cos120;
        dist = g_fightSlotDistNear;
        goto rotate;
    case 2:
        s = g_sinMinus120;
        c = g_cosMinus120;
        dist = g_fightSlotDistNear;
        goto rotate;
    case 3:
        s = g_sin180;
        c = g_cos180;
        dist = g_fightSlotDistFar;
        goto rotate;
    case 4:
        s = g_sinMinus60;
        c = g_cosMinus60;
        dist = g_fightSlotDistFar;
        goto rotate;
    case 5:
        s = g_sin60;
        c = g_cos60;
        dist = g_fightSlotDistFar;
    rotate:
        rx = z * s + c * x;
        rz = z * c - s * x;
        break;
    }
    f32 f = (f32)dist;
    out->x = f * rx;
    out->y = y * f;
    out->z = rz * f;
}

// True when `dir` is more than g_fightOffAxisDegrees (35) from m_1F1 (when set).
// PON_FIXTURE axis: poke=0x4F0002F1:{0|0x3F800000|0x3F3504F3|0x7FC00000} poke=0x4F0002F5:{0|0|0x3F800000}
// PON_FIXTURE axis: poke=0x4F0002F9:{0|0x3F3504F3|0xBF800000}
// PON_TEST: conv=thiscall args=float,float,float ret=bool use=axis seeds=128
// PON_TEST: execute=0x00059611 stub=0x00112D8F:{0x42200000|0xC2200000|0x420C0000|0xC20C0000|0|0x7FC00000|0x420C0001}
PON_FUNC(0x0005A073) bool FightCom::IsOffAxis(Vec3 dir) {
    if (!Vec3_IsZero_00059611(&m_1F1)) {
        f32 a = (f32)Vec3_SignedAngleDegrees(&m_1F1, &dir);
        if (-g_fightOffAxisDegrees > a || a > g_fightOffAxisDegrees)
            return true;
    }
    return false;
}

// "occ": occupants of the six slots (0: free).
// PON_FIXTURE occ: poke=0x4F00011C:{0|0|7} poke=0x4F000160:{0|0|8} poke=0x4F0001A4:{0|0|9}
// PON_FIXTURE occ: poke=0x4F0001E8:{0|0|10} poke=0x4F00022C:{0|0|11} poke=0x4F000270:{0|0|12}

// Moves the first taken slot into slot 0 when that is free, then fills free
// slots 1 and 2 from the outer slots by swapping.
// PON_TEST: conv=thiscall ret=void use=occ seeds=256
PON_FUNC(0x0005A0C3) void FightCom::CompactSlots() {
    FightSlot tmp;
    FightSlot_Construct(&tmp);
    if (slots[0].occupant == NULL) {
        for (s32 i = 1; i < 6; i++) {
            if (slots[i].occupant != NULL) {
                memcpy(&slots[0], &slots[i], sizeof(FightSlot));
                memset(&slots[i], 0, sizeof(FightSlot));
                break;
            }
        }
    }
    if (slots[1].occupant == NULL) {
        if (slots[5].occupant != NULL) {
            memcpy(&tmp, &slots[1], sizeof(FightSlot));
            memcpy(&slots[1], &slots[5], sizeof(FightSlot));
            memcpy(&slots[5], &tmp, sizeof(FightSlot));
        } else if (slots[3].occupant != NULL) {
            memcpy(&tmp, &slots[1], sizeof(FightSlot));
            memcpy(&slots[1], &slots[3], sizeof(FightSlot));
            memcpy(&slots[3], &tmp, sizeof(FightSlot));
        } else if (slots[4].occupant != NULL) {
            if (slots[2].occupant == NULL) {
                memcpy(&tmp, &slots[2], sizeof(FightSlot));
                memcpy(&slots[2], &slots[4], sizeof(FightSlot));
                memcpy(&slots[4], &tmp, sizeof(FightSlot));
            } else {
                memcpy(&tmp, &slots[1], sizeof(FightSlot));
                memcpy(&slots[1], &slots[4], sizeof(FightSlot));
                memcpy(&slots[4], &tmp, sizeof(FightSlot));
            }
        }
    }
    if (slots[2].occupant == NULL) {
        if (slots[4].occupant != NULL) {
            memcpy(&tmp, &slots[2], sizeof(FightSlot));
            memcpy(&slots[2], &slots[4], sizeof(FightSlot));
            memcpy(&slots[4], &tmp, sizeof(FightSlot));
        } else if (slots[3].occupant != NULL) {
            memcpy(&tmp, &slots[2], sizeof(FightSlot));
            memcpy(&slots[2], &slots[3], sizeof(FightSlot));
            memcpy(&slots[3], &tmp, sizeof(FightSlot));
        } else if (slots[5].occupant != NULL) {
            memcpy(&tmp, &slots[2], sizeof(FightSlot));
            memcpy(&slots[2], &slots[5], sizeof(FightSlot));
            memcpy(&slots[5], &tmp, sizeof(FightSlot));
        }
    }
}

// Rotates the arrangement so that slot `first` (when taken) becomes slot 0,
// keeping the inner and outer triangles in order.
// PON_TEST: conv=thiscall args={0|1|2|3|4|5|6},int ret=void use=occ seeds=128
PON_FUNC(0x0005A260) void FightCom::RotateSlots(s32 first, FightActor*) {
    FightSlot tmp[6];
    for (s32 i = 0; i < 6; i++)
        FightSlot_Construct(&tmp[i]);
    memcpy(tmp, slots, sizeof(slots));
    if (slots[first].occupant == NULL)
        return;
#define FIGHT_SLOTS_FROM(a, b, c, d, e, f)                       \
    memcpy(&slots[0], &tmp[a], sizeof(FightSlot));               \
    memcpy(&slots[1], &tmp[b], sizeof(FightSlot));               \
    memcpy(&slots[2], &tmp[c], sizeof(FightSlot));               \
    memcpy(&slots[3], &tmp[d], sizeof(FightSlot));               \
    memcpy(&slots[4], &tmp[e], sizeof(FightSlot));               \
    memcpy(&slots[5], &tmp[f], sizeof(FightSlot))
    switch (first) {
    case 1: FIGHT_SLOTS_FROM(1, 2, 0, 4, 5, 3); break;
    case 2: FIGHT_SLOTS_FROM(2, 0, 1, 5, 3, 4); break;
    case 3: FIGHT_SLOTS_FROM(3, 4, 5, 0, 2, 1); break;
    case 4: FIGHT_SLOTS_FROM(4, 5, 3, 1, 2, 0); break;
    case 5: FIGHT_SLOTS_FROM(5, 3, 4, 2, 0, 1); break;
    }
#undef FIGHT_SLOTS_FROM
}

// PON_TEST: conv=thiscall args={0|7|8|9|10|11|12} ret=int use=occ seeds=128
PON_FUNC(0x0005A4BB) s32 FightCom::FindSlot(FightActor* occupant) {
    for (s32 i = 0; i < 6; i++) {
        if (slots[i].occupant == occupant)
            return i;
    }
    return -1;
}

// Ranks the free valid slots by squared XZ distance to `actor` (insertion sort,
// ties and zero distances in arrival order), then lists the inner slots before
// the outer ones and returns (and stores) the mean distance (0/0 when none).
// PON_FIXTURE free: poke=0x4F000125:{0|1|1} poke=0x4F000169:{0|1|1} poke=0x4F0001AD:{0|1|1}
// PON_FIXTURE free: poke=0x4F0001F1:{0|1|1} poke=0x4F000235:{0|1|1} poke=0x4F000279:{0|1|1}
// PON_FIXTURE free: poke=0x4F0001EE:{0x43480000|0x42C80000|0x3F8CCCCD|0x42C80000} poke=0x4F0001F6:{0x43480000|0x42480000|0}
// PON_FIXTURE free: poke=0x4F000232:{0x43480000|0x42C80000|0xC2C80000|0x7FC00000} poke=0x4F00023A:{0x43480000|0x42480000|0}
// PON_FIXTURE free: poke=0x4F0001AE:{0x43480000|0x42C80000|0xC2C80000} poke=0x4F0001B6:{0x43480000|0x42480000|0}
// PON_FIXTURE free: poke=0x4F000276:{0x43480000|0x42C80000|0x46000000} poke=0x4F00027E:{0x43480000|0x42480000|0}
// PON_FIXTURE free: poke=0x400000CC:0x42C80000 poke=0x400000D4:0x42480000
// The insertion loop always finds a place: when slot i is ranked at most i
// entries are written (the entries are cleared first), so e[5] is still 0 and
// the loop's fall-through (0x0005A574) cannot run.
// PON_TEST: conv=thiscall args=ptr,ptr ret=float use=tri use=free use=occ seeds=256 dead=0x0005A574-0x0005A574
PON_FUNC(0x0005A4D7) f32 FightCom::RankFreeSlots(FightActor* actor, FightSlotRanking* out) {
    f32 ax = actor->pos.x;
    f32 az = actor->pos.z;
    memset(out->e, 0, sizeof(out->e));
    for (s32 i = 0; i < 6; i++) {
        FightSlot* s = &slots[i];
        f32 x = s->pos.x;
        f32 z = s->pos.z;
        if (s->valid == 0 || s->occupant != NULL)
            continue;
        f32 dx = x - ax;
        f32 dz = z - az;
        f32 d = dx * dx + dz * dz;
        s32 j;
        for (j = 0; j < 6; j++) {
            if (out->e[j].distSq == 0.0f)
                goto insert;
            if (out->e[j].distSq >= d) {
                if (j < 5) {
                    for (s32 k = 4; k >= j; k--)
                        memcpy(&out->e[k + 1], &out->e[k], sizeof(FightSlotRank));
                }
                goto insert;
            }
        }
        continue;
    insert:
        out->e[j].distSq = d;
        out->e[j].index = i;
    }
    FightSlotRank outer[3];
    FightSlotRank inner[3];
    s32 nOuter = 0;
    s32 nInner = 0;
    for (s32 k = 0; k < 6; k++) {
        s32 index = out->e[k].index;
        if (index > 2) {
            outer[nOuter].distSq = out->e[k].distSq;
            outer[nOuter].index = index;
            nOuter++;
        } else if (out->e[k].distSq != 0.0f) {
            inner[nInner].index = index;
            inner[nInner].distSq = out->e[k].distSq;
            nInner++;
        }
    }
    for (s32 k = 0; k < 6; k++) {
        out->e[k].index = -1;
        out->e[k].distSq = 0.0f;
    }
    for (s32 k = 0; k < nInner; k++)
        memcpy(&out->e[k], &inner[k], sizeof(FightSlotRank));
    for (s32 k = 0; k < nOuter; k++)
        memcpy(&out->e[nInner + k], &outer[k], sizeof(FightSlotRank));
    s32 n = nInner + nOuter;
    f32 sum = 0.0f;
    for (s32 k = 0; k < n; k++)
        sum = out->e[k].distSq + sum;
    f32 average = sum / (f32)n;
    out->average = average;
    return average;
}

// ==== FightAI: damage adaptation ===============================================================
// One step: value += step, at most 100 - cap.
static inline void FightAI_Adapt(f32* value, s8 step, s8 cap) {
    f32 v = (f32)step + *value;
    f32 limit = (f32)(100 - cap);
    *value = v;
    if (v > limit)
        *value = limit;
}

// A hit of damage type `type` raises that type's adaptation by the mood's step,
// capped by 100 minus another mood byte (types 3, 7 and others: nothing).
// PON_TEST: conv=thiscall args={0|1|2|3|4|5|6|7|8|9|10|11|-1} ret=void seeds=256
// PON_FIXTURE adapt: poke=0x4F0001A4:{0x05050505|0x7F7F7F7F|0xFDFDFDFD|0x64646464} poke=0x4F0001A8:{0x05050505|0x7F7F7F7F|0xFDFDFDFD|0x64646464}
// PON_FIXTURE adapt: poke=0x4F0001AC:{0x05050505|0x7F7F7F7F|0xFDFDFDFD|0x64646464}
// PON_FIXTURE adapt: poke=0x4F00018C:{0|0x32323232|0x80808080|0x7F7F7F7F} poke=0x4F000194:{0|0x32323232|0x80808080|0x7F7F7F7F}
// PON_FIXTURE adapt: poke=0x4F000198:{0|0x32323232|0x80808080|0x7F7F7F7F} poke=0x4F00019C:{0|0x32323232|0x80808080|0x7F7F7F7F}
// PON_FIXTURE adapt: poke=0x4F0001A0:{0|0x32323232|0x80808080|0x7F7F7F7F}
// PON_FIXTURE adapt: poke=0x4F00055C:{0|0x42C80000|0x42480000|0x7FC00000} poke=0x4F000560:{0|0x42C80000|0x42480000|0x7FC00000}
// PON_FIXTURE adapt: poke=0x4F000564:{0|0x42C80000|0x42480000|0x7FC00000} poke=0x4F000568:{0|0x42C80000|0x42480000|0x7FC00000}
// PON_FIXTURE adapt: poke=0x4F00056C:{0|0x42C80000|0x42480000|0x7FC00000} poke=0x4F000570:{0|0x42C80000|0x42480000|0x7FC00000}
// PON_FIXTURE adapt: poke=0x4F000574:{0|0x42C80000|0x42480000|0x7FC00000} poke=0x4F000578:{0|0x42C80000|0x42480000|0x7FC00000}
// PON_FIXTURE adapt: poke=0x4F00057C:{0|0x42C80000|0x42480000|0x7FC00000}
// PON_TEST: use=adapt
PON_FUNC(0x0005A6BD) void FightAI::AdaptToDamage(s32 type) {
    switch (type) {
    case 0: FightAI_Adapt(&m_damageAdapt[1], m_mood.m_94, m_mood.m_7D); break;
    case 1: FightAI_Adapt(&m_damageAdapt[0], m_mood.m_95, m_mood.m_7F); break;
    case 2: FightAI_Adapt(&m_damageAdapt[2], m_mood.m_96, m_mood.m_88); break;
    case 4: FightAI_Adapt(&m_damageAdapt[4], m_mood.m_97, m_mood.m_90); break;
    case 5: FightAI_Adapt(&m_damageAdapt[3], m_mood.m_98, m_mood.m_91); break;
    case 6: FightAI_Adapt(&m_damageAdapt[5], m_mood.m_99, m_mood.m_93); break;
    case 8: FightAI_Adapt(&m_damageAdapt[6], m_mood.m_9A, m_mood.m_8C); break;
    case 9: FightAI_Adapt(&m_damageAdapt[7], m_mood.m_9B, m_mood.m_8E); break;
    case 10: FightAI_Adapt(&m_damageAdapt[8], m_mood.m_9C, m_mood.m_84); break;
    }
}
// ==== moods ===============================================================================
// Copies the merged mood to the actor: health limit, brain and agent values,
// and the agent flags the script layer does not lock.

// Sets or clears agent flag `bit` from a mood byte; the agent is told when the
// flag changed.
static inline void FightAgent_SetFlag(FightAgent* agent, u32 bit, s8 on) {
    if (on && !((agent->m_flags330 >> bit) & 1)) {
        agent->m_flags330 |= 1u << bit;
        agent->FlagsChanged_00097AA5();
    } else if (!on && ((agent->m_flags330 >> bit) & 1)) {
        agent->m_flags330 &= ~(1u << bit);
        agent->FlagsChanged_00097AA5();
    }
}

// PON_FIXTURE apply: use=owner poke=0x4D00016C:{0x4C000000|0x4C000000|0x4C000000|0}
// PON_FIXTURE apply: poke=0x4C00005C:{0x4B000000|0x4B000000|0x4B000000|0} poke=0x4E00041C:{0x4D000000|0x4D000000|0x4D000000|0}
// PON_FIXTURE apply: poke=0x4F000498:{0|0|0xFFFFFFFF|0x4740C362} poke=0x4B000330:int
// PON_FIXTURE apply: poke=0x4F000144:{0x00010000|0xFFFE0005|0x0000FFFE|0xFFFEFFFE} poke=0x4F000148:{0x0001FFFE|0xFFFF0003}
// PON_FIXTURE apply: poke=0x4F00015C:{0x00000101|0x00010000|0x01010101|0} poke=0x4F00016C:{0x01000100|0x00010001|0|0x01010101}
// PON_FIXTURE apply: poke=0x4F000170:{0x01000100|0x00010001|0|0x01010101} poke=0x4F000174:{0x01000100|0x00010001|0|0x01010101}
// PON_FIXTURE apply: poke=0x4F000178:{0x01000100|0x00010001|0|0x01010101} poke=0x4F00015E:{0x0000FF00|0x00000500|0}
// PON_TEST: conv=thiscall ret=void use=apply seeds=128
PON_FUNC(0x0005A932) void FightAI::ApplyMood() {
    FightActor* actor = m_owner->actor;
    if (actor == NULL)
        return;
    FightBrain* brain = actor->m_brain;
    if (brain == NULL)
        return;
    FightAgent* agent = brain->agent;
    if (agent == NULL)
        return;
    actor->maxHealth = (f32)m_mood.hpMax;
    actor->Fn_000B4C89((f32)m_mood.m_24);
    agent->m_238 = m_mood.m_41;
    agent->m_239 = m_mood.m_40;
    agent->weaponPickupPercent = m_mood.m_47;
    agent->m_2D8 = m_mood.m_4E;
    agent->m_2D4 = m_mood.m_30;
    brain->m_210 = (f32)m_mood.m_2A * 0.01f;
    brain->m_0C8 = (f32)m_mood.m_2E;
    brain->m_0C0 = (f32)m_mood.m_2C;
    brain->m_0C4 = (f32)m_mood.m_3C * 0.01f;
    agent->m_2E0 = (f32)m_mood.m_3E * 0.01f;
    brain->meleeVortex = m_mood.m_36 != -2 ? (f32)m_mood.m_36 : g_meleeVortexDefault_002D085C;
    brain->m_318 = m_mood.m_38 != -2 ? (f32)m_mood.m_38 : g_brain318Default_002D0814;
    brain->m_320 = (f32)m_mood.m_3A;
    if (m_mood.m_4F > 0)
        brain->motionLevel = m_mood.m_4F;
    if (!(m_scriptLocks & 0x100))
        FightAgent_SetFlag(agent, 8, m_mood.m_5E);
    if (!(m_scriptLocks & 0x40))
        FightAgent_SetFlag(agent, 6, m_mood.m_63);
    if (!(m_scriptLocks & 0x20))
        FightAgent_SetFlag(agent, 5, m_mood.m_5C);
    if (!(m_scriptLocks & 0x2))
        FightAgent_SetFlag(agent, 1, m_mood.m_5D);
    if (!(m_scriptLocks & 0x80))
        FightAgent_SetFlag(agent, 7, m_mood.m_60);
    if (!(m_scriptLocks & 0x40000))
        FightAgent_SetFlag(agent, 18, m_mood.m_61);
    if (!(m_scriptLocks & 0x200))
        FightAgent_SetFlag(agent, 9, m_mood.m_62);
    if (!(m_scriptLocks & 0x2000000))
        FightAgent_SetFlag(agent, 25, m_mood.m_64);
    if (!(m_scriptLocks & 0x4000000))
        FightAgent_SetFlag(agent, 26, m_mood.m_6B);
    if (!(m_scriptLocks & 0x8000))
        FightAgent_SetFlag(agent, 15, m_mood.m_67);
    if (!(m_scriptLocks & 0x1000000))
        FightAgent_SetFlag(agent, 24, m_mood.m_69);
    if (!(m_scriptLocks & 0x4000))
        FightAgent_SetFlag(agent, 14, m_mood.m_42);
    if (!(m_scriptLocks & 0x20000))
        FightAgent_SetFlag(agent, 17, m_mood.m_66);
    if (!(m_scriptLocks & 0x10000))
        FightAgent_SetFlag(agent, 16, m_mood.m_6A);
    if (!(m_scriptLocks & 0x400000))
        FightAgent_SetFlag(agent, 22, m_mood.m_5F);
}

// Rebuilds the merged mood: the base mood, then each mood layer from the
// bottom, then the script layer; every field that is not -1 in a layer
// overrides the field. HpMax also lowers the actor's health (or sets it when
// `setHealth`). Three statements of the original copy a neighbouring field
// (marked "original").
// "merge": the script layer's fields are -1 or not at random.
// PON_FIXTURE merge: poke=0x4F0002EC:{0xFFFFFFFF|100|-5|0x7FFFFFFF|0xFFFFFFFF|0|0} poke=0x4F0002F0:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0002F4:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0002F8:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F0002FC:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000300:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000304:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000308:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00030C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000310:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000314:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000318:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00031C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000320:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000324:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000328:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00032C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000330:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000334:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000338:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00033C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000340:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000344:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000348:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00034C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000350:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000354:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000358:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00035C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000360:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000364:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000368:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00036C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000370:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000374:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000378:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00037C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000380:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000384:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000388:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00038C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000390:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000394:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000398:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00039C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003A0:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003A4:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003A8:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F0003AC:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003B0:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003B4:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003B8:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F0003BC:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003C0:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003C4:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003C8:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F0003CC:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003D0:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003D4:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003D8:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F0003DC:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003E0:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003E4:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003E8:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F0003EC:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003F0:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003F4:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003F8:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F0003FC:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000400:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000404:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000408:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00040C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000410:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000414:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000418:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00041C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000420:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000424:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000428:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00042C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000430:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000434:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000438:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00043C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000440:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000444:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000448:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00044C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000450:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000454:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000458:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00045C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000460:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000464:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000468:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00046C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000470:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000474:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000478:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00047C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000480:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000484:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000488:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00048C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000490:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000494:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
#define FIGHT_MOOD_MERGE(f) \
    if (src.f != -1)        \
    dst.f = src.f
// PON_TEST: conv=thiscall args=bool ret=void use=owner,merge seeds=256
// PON_TEST: poke=0x4F000104:{0x48000000|0x48000000|0x48000000|0} poke=0x4F0004F4:{0|1|2|0xFF}
// PON_TEST: poke=0x4F0004F8:0x480001C4 poke=0x4F0004FC:0x48000388 poke=0x4D0003C0:{0x43480000|0x40000000|0x7FC00000|0x80000000|0x80000000}
PON_FUNC(0x0005AF0F) void FightAI::UpdateMood(bool setHealth) {
    if (m_baseMood == NULL)
        return;
    memcpy(&m_mood, m_baseMood, sizeof(FightMood));
    for (s32 i = 0; i < m_moodCount + 1; i++) {
        FightMood src;
        memcpy(&src, i < m_moodCount ? m_moodStack[i] : &m_scriptMood, sizeof(FightMood));
        FightMood& dst = m_mood;
        if (src.hpMax != -1) {
            dst.hpMax = src.hpMax;
            f32 hp = (f32)src.hpMax;
            f32* health = &m_owner->actor->health;
            if (*health > hp || setHealth)
                *health = hp;
        }
        FIGHT_MOOD_MERGE(m_1C);
        FIGHT_MOOD_MERGE(m_20);
        FIGHT_MOOD_MERGE(m_24);
        FIGHT_MOOD_MERGE(m_28);
        FIGHT_MOOD_MERGE(m_40);
        FIGHT_MOOD_MERGE(m_41);
        FIGHT_MOOD_MERGE(m_42);
        FIGHT_MOOD_MERGE(m_44);
        FIGHT_MOOD_MERGE(m_47);
        FIGHT_MOOD_MERGE(m_48);
        FIGHT_MOOD_MERGE(m_49);
        FIGHT_MOOD_MERGE(m_2C);
        FIGHT_MOOD_MERGE(m_2E);
        FIGHT_MOOD_MERGE(m_3C);
        FIGHT_MOOD_MERGE(m_2A);
        FIGHT_MOOD_MERGE(m_30);
        FIGHT_MOOD_MERGE(m_4E);
        FIGHT_MOOD_MERGE(m_32);
        FIGHT_MOOD_MERGE(m_34);
        FIGHT_MOOD_MERGE(m_4A);
        FIGHT_MOOD_MERGE(m_4C);
        FIGHT_MOOD_MERGE(m_50);
        FIGHT_MOOD_MERGE(m_51);
        FIGHT_MOOD_MERGE(m_52);
        FIGHT_MOOD_MERGE(m_54);
        FIGHT_MOOD_MERGE(m_56);
        FIGHT_MOOD_MERGE(m_58);
        FIGHT_MOOD_MERGE(m_59);
        FIGHT_MOOD_MERGE(m_5A);
        FIGHT_MOOD_MERGE(m_5B);
        FIGHT_MOOD_MERGE(m_5C);
        FIGHT_MOOD_MERGE(m_5D);
        FIGHT_MOOD_MERGE(m_5E);
        FIGHT_MOOD_MERGE(m_5F);
        FIGHT_MOOD_MERGE(m_60);
        FIGHT_MOOD_MERGE(m_61);
        FIGHT_MOOD_MERGE(m_62);
        FIGHT_MOOD_MERGE(m_63);
        FIGHT_MOOD_MERGE(m_64);
        FIGHT_MOOD_MERGE(m_65);
        FIGHT_MOOD_MERGE(m_66);
        FIGHT_MOOD_MERGE(m_67);
        FIGHT_MOOD_MERGE(m_69);
        FIGHT_MOOD_MERGE(m_6A);
        FIGHT_MOOD_MERGE(m_74);
        FIGHT_MOOD_MERGE(m_76);
        FIGHT_MOOD_MERGE(m_78);
        FIGHT_MOOD_MERGE(m_7A);
        FIGHT_MOOD_MERGE(m_7C);
        FIGHT_MOOD_MERGE(m_7D);
        FIGHT_MOOD_MERGE(m_7E);
        FIGHT_MOOD_MERGE(m_7F);
        FIGHT_MOOD_MERGE(m_83);
        FIGHT_MOOD_MERGE(m_85);
        FIGHT_MOOD_MERGE(m_87);
        FIGHT_MOOD_MERGE(m_88);
        FIGHT_MOOD_MERGE(m_8B);
        FIGHT_MOOD_MERGE(m_8C);
        FIGHT_MOOD_MERGE(m_8D);
        FIGHT_MOOD_MERGE(m_8E);
        FIGHT_MOOD_MERGE(m_8F);
        FIGHT_MOOD_MERGE(m_90);
        FIGHT_MOOD_MERGE(m_91);
        FIGHT_MOOD_MERGE(m_92);
        FIGHT_MOOD_MERGE(m_93);
        FIGHT_MOOD_MERGE(m_AA);
        FIGHT_MOOD_MERGE(m_AB);
        FIGHT_MOOD_MERGE(m_A8);
        FIGHT_MOOD_MERGE(m_AC);
        FIGHT_MOOD_MERGE(m_AE);
        FIGHT_MOOD_MERGE(m_AF);
        FIGHT_MOOD_MERGE(m_B0);
        FIGHT_MOOD_MERGE(m_B1);
        FIGHT_MOOD_MERGE(m_B2);
        FIGHT_MOOD_MERGE(m_B3);
        FIGHT_MOOD_MERGE(moves[0].value);
        FIGHT_MOOD_MERGE(moves[0].m_2);
        FIGHT_MOOD_MERGE(moves[0].m_3);
        FIGHT_MOOD_MERGE(moves[1].value);
        FIGHT_MOOD_MERGE(moves[1].m_2);
        FIGHT_MOOD_MERGE(moves[1].m_3);
        FIGHT_MOOD_MERGE(moves[2].value);
        FIGHT_MOOD_MERGE(moves[2].m_2);
        FIGHT_MOOD_MERGE(moves[2].m_3);
        FIGHT_MOOD_MERGE(moves[3].value);
        FIGHT_MOOD_MERGE(moves[3].m_2);
        FIGHT_MOOD_MERGE(moves[3].m_3);
        FIGHT_MOOD_MERGE(moves[4].value);
        FIGHT_MOOD_MERGE(moves[4].m_2);
        FIGHT_MOOD_MERGE(moves[4].m_3);
        FIGHT_MOOD_MERGE(moves[5].value);
        FIGHT_MOOD_MERGE(moves[5].m_2);
        FIGHT_MOOD_MERGE(moves[5].m_3);
        FIGHT_MOOD_MERGE(moves[6].value);
        FIGHT_MOOD_MERGE(moves[6].m_2);
        FIGHT_MOOD_MERGE(moves[6].m_3);
        FIGHT_MOOD_MERGE(moves[7].value);
        FIGHT_MOOD_MERGE(moves[7].m_2);
        FIGHT_MOOD_MERGE(moves[7].m_3);
        FIGHT_MOOD_MERGE(moves[8].value);
        FIGHT_MOOD_MERGE(moves[8].m_2);
        FIGHT_MOOD_MERGE(moves[8].m_3);
        FIGHT_MOOD_MERGE(moves[9].value);
        FIGHT_MOOD_MERGE(moves[9].m_2);
        FIGHT_MOOD_MERGE(moves[9].m_3);
        FIGHT_MOOD_MERGE(moves[10].value);
        FIGHT_MOOD_MERGE(moves[10].m_2);
        FIGHT_MOOD_MERGE(moves[10].m_3);
        FIGHT_MOOD_MERGE(moves[11].value);
        FIGHT_MOOD_MERGE(moves[11].m_2);
        FIGHT_MOOD_MERGE(moves[11].m_3);
        FIGHT_MOOD_MERGE(moves[12].value);
        FIGHT_MOOD_MERGE(moves[12].m_2);
        FIGHT_MOOD_MERGE(moves[12].m_3);
        FIGHT_MOOD_MERGE(moves[13].value);
        FIGHT_MOOD_MERGE(moves[13].m_2);
        FIGHT_MOOD_MERGE(moves[13].m_3);
        FIGHT_MOOD_MERGE(moves[14].value);
        FIGHT_MOOD_MERGE(moves[14].m_2);
        FIGHT_MOOD_MERGE(moves[14].m_3);
        FIGHT_MOOD_MERGE(moves[15].value);
        FIGHT_MOOD_MERGE(moves[15].m_2);
        FIGHT_MOOD_MERGE(moves[15].m_3);
        FIGHT_MOOD_MERGE(moves[16].value);
        FIGHT_MOOD_MERGE(moves[16].m_2);
        FIGHT_MOOD_MERGE(moves[16].m_3);
        FIGHT_MOOD_MERGE(moves[17].value);
        FIGHT_MOOD_MERGE(moves[17].m_2);
        FIGHT_MOOD_MERGE(moves[17].m_3);
        FIGHT_MOOD_MERGE(moves[18].value);
        FIGHT_MOOD_MERGE(moves[18].m_2);
        FIGHT_MOOD_MERGE(moves[18].m_3);
        FIGHT_MOOD_MERGE(moves[19].value);
        FIGHT_MOOD_MERGE(moves[19].m_2);
        FIGHT_MOOD_MERGE(moves[19].m_3);
        FIGHT_MOOD_MERGE(moves[20].value);
        FIGHT_MOOD_MERGE(moves[20].m_2);
        FIGHT_MOOD_MERGE(moves[20].m_3);
        FIGHT_MOOD_MERGE(moves[21].value);
        FIGHT_MOOD_MERGE(moves[21].m_2);
        FIGHT_MOOD_MERGE(moves[21].m_3);
        FIGHT_MOOD_MERGE(moves[22].value);
        FIGHT_MOOD_MERGE(moves[22].m_2);
        FIGHT_MOOD_MERGE(moves[22].m_3);
        FIGHT_MOOD_MERGE(moves[23].value);
        FIGHT_MOOD_MERGE(moves[23].m_2);
        FIGHT_MOOD_MERGE(moves[23].m_3);
        FIGHT_MOOD_MERGE(moves[24].value);
        FIGHT_MOOD_MERGE(moves[24].m_2);
        FIGHT_MOOD_MERGE(moves[24].m_3);
        FIGHT_MOOD_MERGE(moves[25].value);
        FIGHT_MOOD_MERGE(moves[25].m_2);
        FIGHT_MOOD_MERGE(moves[25].m_3);
        FIGHT_MOOD_MERGE(moves[26].value);
        FIGHT_MOOD_MERGE(moves[26].m_2);
        FIGHT_MOOD_MERGE(moves[26].m_3);
        FIGHT_MOOD_MERGE(moves[27].value);
        FIGHT_MOOD_MERGE(moves[27].m_2);
        FIGHT_MOOD_MERGE(moves[27].m_3);
        FIGHT_MOOD_MERGE(moves[28].value);
        FIGHT_MOOD_MERGE(moves[28].m_2);
        FIGHT_MOOD_MERGE(moves[28].m_3);
        FIGHT_MOOD_MERGE(moves[29].value);
        FIGHT_MOOD_MERGE(moves[29].m_2);
        FIGHT_MOOD_MERGE(moves[29].m_3);
        FIGHT_MOOD_MERGE(moves[30].value);
        FIGHT_MOOD_MERGE(moves[30].m_2);
        FIGHT_MOOD_MERGE(moves[30].m_3);
        FIGHT_MOOD_MERGE(moves[31].value);
        FIGHT_MOOD_MERGE(moves[31].m_2);
        FIGHT_MOOD_MERGE(moves[31].m_3);
        FIGHT_MOOD_MERGE(moves[32].value);
        FIGHT_MOOD_MERGE(moves[32].m_2);
        FIGHT_MOOD_MERGE(moves[32].m_3);
        FIGHT_MOOD_MERGE(moves[33].value);
        FIGHT_MOOD_MERGE(moves[33].m_2);
        FIGHT_MOOD_MERGE(moves[33].m_3);
        FIGHT_MOOD_MERGE(moves[34].value);
        FIGHT_MOOD_MERGE(moves[34].m_2);
        FIGHT_MOOD_MERGE(moves[34].m_3);
        FIGHT_MOOD_MERGE(moves[35].value);
        FIGHT_MOOD_MERGE(moves[35].m_2);
        FIGHT_MOOD_MERGE(moves[35].m_3);
        FIGHT_MOOD_MERGE(moves[36].value);
        FIGHT_MOOD_MERGE(moves[36].m_2);
        FIGHT_MOOD_MERGE(moves[36].m_3);
        FIGHT_MOOD_MERGE(moves[37].value);
        FIGHT_MOOD_MERGE(moves[37].m_2);
        FIGHT_MOOD_MERGE(moves[37].m_3);
        FIGHT_MOOD_MERGE(moves[38].value);
        FIGHT_MOOD_MERGE(moves[38].m_2);
        FIGHT_MOOD_MERGE(moves[38].m_3);
        FIGHT_MOOD_MERGE(moves[39].value);
        FIGHT_MOOD_MERGE(moves[39].m_2);
        FIGHT_MOOD_MERGE(moves[39].m_3);
        FIGHT_MOOD_MERGE(moves[40].value);
        FIGHT_MOOD_MERGE(moves[40].m_2);
        FIGHT_MOOD_MERGE(moves[40].m_3);
        FIGHT_MOOD_MERGE(moves[41].value);
        FIGHT_MOOD_MERGE(moves[41].m_2);
        FIGHT_MOOD_MERGE(moves[41].m_3);
        FIGHT_MOOD_MERGE(moves[42].value);
        FIGHT_MOOD_MERGE(moves[42].m_2);
        FIGHT_MOOD_MERGE(moves[42].m_3);
        FIGHT_MOOD_MERGE(moves[43].value);
        FIGHT_MOOD_MERGE(moves[43].m_2);
        FIGHT_MOOD_MERGE(moves[43].m_3);
        FIGHT_MOOD_MERGE(moves[44].value);
        FIGHT_MOOD_MERGE(moves[44].m_2);
        FIGHT_MOOD_MERGE(moves[44].m_3);
        FIGHT_MOOD_MERGE(moves[45].value);
        FIGHT_MOOD_MERGE(moves[45].m_2);
        FIGHT_MOOD_MERGE(moves[45].m_3);
        if (src.moves[46].value != -1)
            dst.moves[46].value = src.moves[44].value;   // original: copies moves[44]
        if (src.moves[46].m_2 != -1)
            dst.moves[46].m_2 = src.moves[45].m_2;       // original: copies moves[45]
        FIGHT_MOOD_MERGE(moves[46].m_3);
        FIGHT_MOOD_MERGE(moves[47].value);
        FIGHT_MOOD_MERGE(moves[47].m_2);
        FIGHT_MOOD_MERGE(moves[47].m_3);
        FIGHT_MOOD_MERGE(moves[48].value);
        FIGHT_MOOD_MERGE(moves[48].m_2);
        FIGHT_MOOD_MERGE(moves[48].m_3);
        FIGHT_MOOD_MERGE(moves[49].value);
        FIGHT_MOOD_MERGE(moves[49].m_2);
        FIGHT_MOOD_MERGE(moves[49].m_3);
        FIGHT_MOOD_MERGE(moves[50].value);
        FIGHT_MOOD_MERGE(moves[50].m_2);
        FIGHT_MOOD_MERGE(moves[50].m_3);
        FIGHT_MOOD_MERGE(moves[51].value);
        FIGHT_MOOD_MERGE(moves[51].m_2);
        FIGHT_MOOD_MERGE(moves[51].m_3);
        FIGHT_MOOD_MERGE(moves[52].value);
        FIGHT_MOOD_MERGE(moves[52].m_2);
        FIGHT_MOOD_MERGE(moves[52].m_3);
        FIGHT_MOOD_MERGE(moves[53].value);
        FIGHT_MOOD_MERGE(moves[53].m_2);
        FIGHT_MOOD_MERGE(moves[53].m_3);
        FIGHT_MOOD_MERGE(moves[54].value);
        FIGHT_MOOD_MERGE(moves[54].m_2);
        FIGHT_MOOD_MERGE(moves[54].m_3);
        FIGHT_MOOD_MERGE(moves[55].value);
        FIGHT_MOOD_MERGE(moves[55].m_2);
        FIGHT_MOOD_MERGE(moves[55].m_3);
        FIGHT_MOOD_MERGE(moves[56].value);
        FIGHT_MOOD_MERGE(moves[56].m_2);
        FIGHT_MOOD_MERGE(moves[56].m_3);
        FIGHT_MOOD_MERGE(moves[57].value);
        FIGHT_MOOD_MERGE(moves[57].m_2);
        FIGHT_MOOD_MERGE(moves[57].m_3);
        FIGHT_MOOD_MERGE(moves[58].value);
        FIGHT_MOOD_MERGE(moves[58].m_2);
        FIGHT_MOOD_MERGE(moves[58].m_3);
        FIGHT_MOOD_MERGE(moves[59].value);
        FIGHT_MOOD_MERGE(moves[59].m_2);
        FIGHT_MOOD_MERGE(moves[59].m_3);
        FIGHT_MOOD_MERGE(moves[60].value);
        FIGHT_MOOD_MERGE(moves[60].m_2);
        FIGHT_MOOD_MERGE(moves[60].m_3);
        FIGHT_MOOD_MERGE(moves[61].value);
        FIGHT_MOOD_MERGE(moves[61].m_2);
        FIGHT_MOOD_MERGE(moves[61].m_3);
        FIGHT_MOOD_MERGE(moves[62].value);
        FIGHT_MOOD_MERGE(moves[62].m_2);
        FIGHT_MOOD_MERGE(moves[62].m_3);
        FIGHT_MOOD_MERGE(moves[63].value);
        FIGHT_MOOD_MERGE(moves[63].m_2);
        FIGHT_MOOD_MERGE(moves[63].m_3);
        FIGHT_MOOD_MERGE(moves[64].value);
        FIGHT_MOOD_MERGE(moves[64].m_2);
        FIGHT_MOOD_MERGE(moves[64].m_3);
        FIGHT_MOOD_MERGE(moves[65].value);
        FIGHT_MOOD_MERGE(moves[65].m_2);
        FIGHT_MOOD_MERGE(moves[65].m_3);
        FIGHT_MOOD_MERGE(moves[66].value);
        FIGHT_MOOD_MERGE(moves[66].m_2);
        FIGHT_MOOD_MERGE(moves[66].m_3);
        FIGHT_MOOD_MERGE(moves[67].value);
        FIGHT_MOOD_MERGE(moves[67].m_2);
        FIGHT_MOOD_MERGE(moves[67].m_3);
        FIGHT_MOOD_MERGE(m_68);
        FIGHT_MOOD_MERGE(m_6C);
        FIGHT_MOOD_MERGE(m_6D);
        FIGHT_MOOD_MERGE(m_6E);
        FIGHT_MOOD_MERGE(m_71);
        FIGHT_MOOD_MERGE(m_82);
        FIGHT_MOOD_MERGE(m_86);
        FIGHT_MOOD_MERGE(m_89);
        FIGHT_MOOD_MERGE(m_8A);
        FIGHT_MOOD_MERGE(m_4F);
        FIGHT_MOOD_MERGE(m_36);
        FIGHT_MOOD_MERGE(m_38);
        FIGHT_MOOD_MERGE(m_3A);
        FIGHT_MOOD_MERGE(m_43);
        FIGHT_MOOD_MERGE(m_45);
        FIGHT_MOOD_MERGE(m_46);
        FIGHT_MOOD_MERGE(m_94);
        FIGHT_MOOD_MERGE(m_9D);
        FIGHT_MOOD_MERGE(m_95);
        FIGHT_MOOD_MERGE(m_9E);
        FIGHT_MOOD_MERGE(m_96);
        FIGHT_MOOD_MERGE(m_9F);
        FIGHT_MOOD_MERGE(m_97);
        FIGHT_MOOD_MERGE(m_A0);
        FIGHT_MOOD_MERGE(m_98);
        FIGHT_MOOD_MERGE(m_A1);
        if (src.m_99 != -1) {
            dst.m_99 = src.m_99;
            dst.m_43 = src.m_43;    // original: also copies m_43 (even when it is -1)
        }
        FIGHT_MOOD_MERGE(m_9A);
        FIGHT_MOOD_MERGE(m_A3);
        FIGHT_MOOD_MERGE(m_9B);
        FIGHT_MOOD_MERGE(m_A4);
        FIGHT_MOOD_MERGE(m_3E);
        FIGHT_MOOD_MERGE(m_80);
        FIGHT_MOOD_MERGE(m_81);
        FIGHT_MOOD_MERGE(m_6F);
        FIGHT_MOOD_MERGE(m_84);
        FIGHT_MOOD_MERGE(m_9C);
        FIGHT_MOOD_MERGE(m_A6);
        FIGHT_MOOD_MERGE(m_AD);
    }
    ApplyMood();
}
#undef FIGHT_MOOD_MERGE

// Adds `bits` to the fight messages (RIM "SetFightMessage", gameRimExeAI.h).
// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x0005C200) void FightAI::SetFightMessage(u32 bits) {
    m_fightMessages |= bits;
}

// Whether mood table entry `index` is a base mood (kind 0, 1 or 6).
// PON_TEST: conv=thiscall args={0|1|2} ret=bool use=table
PON_FUNC(0x0005C20D) bool FightAI::IsBaseMood(s32 index) {
    s32 kind = g_moodTable[index].kind;
    return kind == 0 || kind == 6 || kind == 1;
}

// Index of the table entry whose id is m_moodType, -1 if there is none. The
// argument is not used (callers pass the type they look for, which is not
// always m_moodType).
// PON_TEST: conv=thiscall args=int ret=int use=table poke=0x4F0004A4:{0x8D|7|0x42|5}
PON_FUNC(0x0005C238) s32 FightAI::FindBaseMoodIndex(s32 type) {
    for (s32 i = 0; i < g_moodCount; i++) {
        if (g_moodTable[i].id == m_moodType)
            return i;
    }
    return -1;
}

// Points m_baseMood at the table entry of m_moodType (0x8D when unset and
// `useDefault`). An entry that is not a base mood is refused (with
// `useDefault`: replaced by the default; that lookup is not checked).
// "Couldn't assign default mood" prints the requested type.
// PON_FIXTURE basemood: use=owner,table poke=0x4F0004A4:{-1|0x8D|7|0x42|5}
// IsBaseMood is executed: the original keeps the index in EDX across that
// call (/GL knows the callee leaves EDX alone).
// PON_TEST: conv=thiscall args=bool ret=bool use=basemood seeds=256 execute=0x0005C238,0x0005C20D
// PON_TEST: poke=0x4F000100:{0x4E000000|0x4E000000|0x4E000000|0} poke=0x4E00041C:{0x4D000000|0x4D000000|0x4D000000|0}
PON_FUNC(0x0005C26A) bool FightAI::SetBaseMood(bool useDefault) {
    m_baseMood = NULL;
    if (m_moodType == -1) {
        if (!useDefault)
            return false;
        m_moodType = 0x8D;
    }
    s32 type = m_moodType;
    s32 index = FindBaseMoodIndex(type);
    if (index == -1) {
        if (!useDefault) {
            RimTrace("Couldn't find mood for type %d.\n", type);
            return false;
        }
        index = FindBaseMoodIndex(0x8D);
        if (index == -1) {
            RimTrace("Couldn't assign default mood (%d).\n", type);
            return false;
        }
    } else if (!IsBaseMood(index)) {
        if (m_owner == NULL)
            return false;
        FightActor* actor = m_owner->actor;
        if (actor == NULL)
            return false;
        RimTrace("WARNING: trying to assign mood ID %d to %s as base.\n", type, actor->m_class->name);
        if (!useDefault)
            return false;
        RimTrace("- Defaulting base.\n");
        index = FindBaseMoodIndex(0x8D);
    }
    m_baseMood = &g_moodTable[index];
    UpdateMood(true);
    return m_baseMood != NULL;
}

// Chooses the base mood from the actor's class: the low byte is the category,
// the whole value selects a class of it (values as in the original; some
// repeat the category's default).
// PON_TEST: conv=thiscall ret=void use=owner seeds=512 stub=0x0005C26A:{0|1}
// PON_TEST: args={0|1|2|0x2A0002|0x2B0002|3|0x10003|0x20003|0x30003|0x40003|0x50003|0x60003|0x70003|0x80003|0x90003|0xA0003|0xB0003|0xC0003|4|0x1D0004|0x1C0004|0x1E0004|0x1F0004|0x310004|5|0x2D0005|0x2E0005|0x2F0005|0x300005|6|0xA0006|0xB0006|0xC0006|0xD0006|0xE0006|0xF0006|0x100006|0x110006|0x120006|0x140006|0x150006|0x160006|0x180006|0x190006|0x1A0006|0x3D0006|7|0x200007|0x210007|0x220007|0x230007|0x370007|0x3B0007|0x320007|0x330007|0x340007|0x350007|0x360007|0x380007|0x390007|0x3A0007|0x3C0007|8|0x250008|0x260008|0x270008|0x280008|9|0x3B0009|0x3C0009|0x3E0009|0x3F0009|0x400009|0x420009|0x430009|0x440009|10|0x45000A|0x46000A|0x47000A|0x48000A|11|0x1FF}
PON_FUNC(0x0005C35F) void FightAI::SetBaseMoodForClass(u32 actorClass) {
    m_owner->actor->IsPlayer_000AF083();
    m_moodType = 0x8D;
    switch (actorClass & 0xFF) {
    case 1:
        RimTrace("warning: actorclass of %s is set to none.\n", m_owner->actor->m_class->name);
        break;
    case 2:
        m_moodType = 0x42;
        if (actorClass == 0x2A0002)
            m_moodType = 0x43;
        else if (actorClass == 0x2B0002)
            m_moodType = 0x44;
        break;
    case 3:
        m_moodType = 6;
        if (actorClass == 0x10003)
            m_moodType = 6;
        else if (actorClass == 0x20003 || actorClass == 0x30003)
            m_moodType = 5;
        else if (actorClass == 0x40003)
            m_moodType = 7;
        else if (actorClass == 0x50003)
            m_moodType = 8;
        else if (actorClass == 0x60003)
            m_moodType = 0;
        else if (actorClass == 0x70003)
            m_moodType = 1;
        else if (actorClass == 0x80003)
            m_moodType = 2;
        else if (actorClass == 0x90003)
            m_moodType = 3;
        else if (actorClass == 0xA0003)
            m_moodType = 4;
        else if (actorClass == 0xB0003)
            m_moodType = 6;
        break;
    case 4:
        m_moodType = 0x16;
        if (actorClass == 0x1D0004)
            m_moodType = 0xA;
        else if (actorClass == 0x1C0004)
            m_moodType = 0x17;
        else if (actorClass == 0x1E0004)
            m_moodType = 0xC;
        else if (actorClass == 0x1F0004)
            m_moodType = 0xB;
        else if (actorClass == 0x310004)
            m_moodType = 0x24;
        break;
    case 5:
        m_moodType = 0x49;
        if (actorClass == 0x2D0005)
            m_moodType = 0x4A;
        else if (actorClass == 0x2E0005)
            m_moodType = 0x4E;
        else if (actorClass == 0x2F0005)
            m_moodType = 0x4F;
        else if (actorClass == 0x300005)
            m_moodType = 0x54;
        break;
    case 6:
        m_moodType = 0x80;
        if (actorClass == 0xA0006)
            m_moodType = 0x6F;
        else if (actorClass == 0xB0006)
            m_moodType = 0x70;
        else if (actorClass == 0xC0006)
            m_moodType = 0x71;
        else if (actorClass == 0xD0006)
            m_moodType = 0x7E;
        else if (actorClass == 0xE0006)
            m_moodType = 0x77;
        else if (actorClass == 0xF0006)
            m_moodType = 0x68;
        else if (actorClass == 0x100006)
            m_moodType = 0x69;
        else if (actorClass == 0x110006)
            m_moodType = 0x6A;
        else if (actorClass == 0x120006)
            m_moodType = 0x6B;
        else if (actorClass == 0x140006)
            m_moodType = 0x7B;
        else if (actorClass == 0x150006)
            m_moodType = 0x81;
        else if (actorClass == 0x160006)
            m_moodType = 0x7F;
        else if (actorClass == 0x180006)
            m_moodType = 0x7D;
        else if (actorClass == 0x190006)
            m_moodType = 0x7C;
        else if (actorClass == 0x1A0006)
            m_moodType = 0x8D;
        else if (actorClass == 0x3D0006)
            m_moodType = 0x86;
        break;
    case 7:
        m_moodType = 0x3E;
        if (actorClass == 0x200007)
            m_moodType = 0x3E;
        else if (actorClass == 0x210007)
            m_moodType = 0x37;
        else if (actorClass == 0x220007)
            m_moodType = 0x38;
        else if (actorClass == 0x230007)
            m_moodType = 0x39;
        else if (actorClass == 0x370007)
            m_moodType = 0x61;
        else if (actorClass == 0x3B0007)
            m_moodType = 0x62;
        else if (actorClass == 0x320007)
            m_moodType = 0x59;
        else if (actorClass == 0x330007)
            m_moodType = 0x5A;
        else if (actorClass == 0x340007)
            m_moodType = 0x5B;
        else if (actorClass == 0x350007)
            m_moodType = 0x5E;
        else if (actorClass == 0x360007)
            m_moodType = 0x5F;
        else if (actorClass == 0x380007)
            m_moodType = 0x64;
        else if (actorClass == 0x390007)
            m_moodType = 0x65;
        else if (actorClass == 0x3A0007)
            m_moodType = 4;
        break;
    case 8:
        m_moodType = 0x26;
        if (actorClass == 0x250008)
            m_moodType = 0x27;
        else if (actorClass == 0x260008)
            m_moodType = 0x31;
        else if (actorClass == 0x270008)
            m_moodType = 0x32;
        else if (actorClass == 0x280008)
            m_moodType = 0x33;
        break;
    case 9:
        m_moodType = 0x8D;
        if (actorClass == 0x3B0009)
            m_moodType = 0x84;
        else if (actorClass == 0x3C0009)
            m_moodType = 0x85;
        else if (actorClass == 0x3E0009)
            m_moodType = 0x88;
        else if (actorClass == 0x3F0009)
            m_moodType = 0x89;
        else if (actorClass == 0x400009)
            m_moodType = 0x8A;
        else if (actorClass == 0x420009)
            m_moodType = 0x8F;
        else if (actorClass == 0x430009)
            m_moodType = 0x90;
        else if (actorClass == 0x440009)
            m_moodType = 0x8E;
        break;
    case 10:
        m_moodType = 0x96;
        if (actorClass == 0x45000A)
            m_moodType = 0x94;
        else if (actorClass == 0x46000A)
            m_moodType = 0x95;
        else if (actorClass == 0x47000A)
            m_moodType = 0x96;
        break;
    }
    if (!SetBaseMood(true))
        RimTrace("Couldn't assign a base mood for %s. Check the moodsheet (excel)\n", m_owner->actor->m_class->name);
}

// Position of the mood layer with mood id `id` (bottom = 0); -2 when it is the
// base mood, -1 when it is neither.
// PON_TEST: conv=thiscall args={0x8D|7|0x42|5} ret=int use=table seeds=128
// PON_TEST: poke=0x4F000104:{0x48000000|0x480001C4} poke=0x4F0004F4:{0|1|2|3|0xFF}
// PON_TEST: poke=0x4F0004F8:0x48000388 poke=0x4F0004FC:0x480001C4 poke=0x4F000500:0x48000000
PON_FUNC(0x0005C9E2) s32 FightAI::FindMoodLayer(s32 id) {
    for (s32 i = 0; i < m_moodCount; i++) {
        if (id == m_moodStack[i]->id)
            return i;
    }
    return (m_baseMood->id != id) - 2;
}

// The table entry with mood id `id` (its index through `index` when given), or NULL.
// PON_TEST: conv=thiscall args={0x8D|7|0x42|5},{0|0x40100100} ret=ptr use=table
PON_FUNC(0x0005CA20) FightMood* FightAI::FindMood(s32 id, s32* index) {
    for (s32 i = 0; i < g_moodCount; i++) {
        if (g_moodTable[i].id == id) {
            if (index != NULL)
                *index = i;
            return &g_moodTable[i];
        }
    }
    return NULL;
}

// ==== strategies ==========================================================================
// The group a strategy belongs to for this fight: (groupA << 16) | groupB; 0
// for type 7, without groups or when the opponent has no fight triangle; -1
// when the group's side does not match m_444 (groupA 1 needs m_444 set,
// groupB 1 needs it clear).
// PON_TEST: conv=thiscall args=ptr ret=int seeds=128 poke=0x4F00049C:{0x4E000000|0x4E000000|0x4E000000|0}
// PON_TEST: poke=0x4E00041C:0x4D000000 poke=0x4D0004A8:{0x4C000000|0x4C000000|0}
// PON_TEST: poke=0x40000114:{0x00000007|0x00010000|0x00000100|0x00010100|0x00020300|0x00000000|0x00FF0100}
// PON_TEST: poke=0x4F000544:{0|0|1}
PON_FUNC(0x0005CA67) s32 FightAI::StrategyGroup(const FightStrategy* strategy) {
    if (strategy->type == 7)
        return 0;
    s8 a = strategy->groupA;
    s8 b = strategy->groupB;
    s32 group = ((s32)a << 16) | b;
    if (group == 0 || m_39C->actor->fightCom == NULL)
        return 0;
    if ((a == 1 && m_444 == 0) || (b == 1 && m_444 != 0))
        return -1;
    return group;
}

// The mood's chance byte for a move kind (-1 for kinds without one).
// PON_TEST: conv=thiscall args={0|1|2|3|4|5|6|7|8|9|10|12|14|15|-1} ret=int seeds=128
PON_FUNC(0x0005CAC8) s32 FightAI::MoveMoodChance(s32 kind) {
    switch (kind) {
    case 4:
        return m_mood.m_8F;
    case 0:
        return m_mood.m_7C;
    case 1:
        return m_mood.m_7E;
    case 2:
        return m_mood.m_87;
    case 6:
        return m_mood.m_92;
    case 8:
        return m_mood.m_8B;
    }
    if (kind > 9 && kind < 15)
        return m_mood.m_85;
    return -1;
}

// When the opponent's FightAI has fight message 0x20 and its AI flag 0x800,
// this AI waits (m_49C 4, m_438 1) and false is returned. The test that would
// clear the opponent's message 0x20 can never pass (bit 0x20 is known to be
// set), so its two instructions are dead: dead=0x5CB64-0x5CB6C.
// PON_TEST: conv=thiscall ret=bool seeds=64 dead=0x5CB64-0x5CB6C poke=0x4F00049C:0x4E000000
// PON_TEST: poke=0x4E000864:0x4F800000 poke=0x4F800440:{0|0x20|0x10020|0xFFFFFFDF} poke=0x4E0005D4:{0|0x800|0xFFFFF7FF|0x800}
PON_FUNC(0x0005CB37) bool FightAI::CheckOpponentMessage20() {
    FightAI** opponent = &m_39C->fightAI;
    u32 messages = (*opponent)->m_fightMessages;
    if ((messages & 0x20) && (m_39C->m_flags5D4 & 0x800)) {
        if (!(messages & 0x10020))
            (*opponent)->m_fightMessages &= ~0x20u;
        m_49C = 4;
        m_490 = 0.0f;
        m_438 = 1;
        return false;
    }
    return true;
}

// PON_TEST: conv=thiscall args={3|4|5|6|7|0|-1} ret=bool
PON_FUNC(0x0005CB94) bool FightAI::IsMoveKind4To6(s32 kind) {
    return kind == 4 || kind == 6 || kind == 5;
}

// PON_TEST: conv=thiscall args={1|3|100|7} ret=int
PON_FUNC(0x0005CBB0) s32 FightAI::RandomBelow(s32 n) {
    return rand() % n;
}

// Once per opponent action (m_481) while the opponent's +0x26C timer is 0:
// rolls the mood's chance (+0x93 against opponents with AI flag 0x800 outside
// level type 4, else +0x88; against the player with AI flag 0x100 scaled by
// brain stat 0x17 * mood +0x6E / 100) plus the damage adaptation, and starts
// move 10-12 (in level type 4 with tie-up flag 8: move 10, after actor event
// 0xF). Name: hypothesis (moves 10-12 are the strategy kinds 0xF/0xE/0xC).
// PON_TEST: conv=thiscall ret=bool seeds=512 use=owner poke=0x4F00049C:0x4E800000 poke=0x4E80041C:0x4D800000
// PON_TEST: poke=0x4E80026C:{0|0|0x3F800000|0x7FC00000} poke=0x4F000580:{0|0|0x100|0x0101} stub=0x000AF083:{0|1}
// PON_TEST: poke=0x4E8005D4:{0|0x100|0x800|0x900} poke=0x002EF594:0x41800000 poke=0x41800314:{0|0|4}
// PON_TEST: poke=0x4F00017C:{0|0x00640000|0x00320000|0x009C0000} poke=0x4F000198:{0|0x0A|0x64|0x64|0xC0}
// PON_TEST: poke=0x4F0001A0:{0|0x0A000000|0x64000000|0x9C000000} poke=0x4F000564:{0|0x41200000|0x7FC00000} poke=0x4F000570:{0|0x41200000}
// PON_TEST: stub=0x001F9A11:{0|1|5|50|99|0x7FFF}
// PON_TEST: poke=0x002EEC54:0x41000000 poke=0x41000520:{0|8}
PON_FUNC(0x0005CBBF) bool FightAI::TryDodge_0005CBBF() {
    FightActorAI* opponent = m_39C;
    if (opponent->m_26C != 0.0f || m_481 != 0)
        return false;
    m_438 = -1;
    m_481 = 1;
    f32 scale = 1.0f;
    if (opponent->actor->IsPlayer_000AF083() && (m_39C->m_flags5D4 & 0x100))
        scale = (f32)(Brain_GetStat_00021E6B(m_owner->actor->m_brain, 0x17) * ((x87)m_mood.m_6E * (x87)0.01f));
    s32 chance;
    f32* adapt;
    if ((m_39C->m_flags5D4 & 0x800) && g_debugSettings->m_314 != 4) {
        chance = m_mood.m_93;
        adapt = &m_damageAdapt[5];
    } else {
        chance = m_mood.m_88;
        adapt = &m_damageAdapt[2];
    }
    scale = (f32)chance * scale;
    if (!(scale > 0.0f))
        return false;
    s32 r = rand() % 100;
    if (!(*adapt + scale >= (f32)r))
        return false;
    s32 move;
    if (g_debugSettings->m_314 == 4) {
        Actor_Event_00086C6A(m_owner->actor, 0xF, 0);
        if (g_gamePointers->tieUpFlags & 8) {
            move = 0;
            goto start;
        }
    }
    move = rand() % 3;
start:
    m_438 = move + 10;
    m_49C = 7;
    m_490 = 0.0f;
    return true;
}

// A held gun of the opponent (not one that is itself held) loses its health
// (-1): the disarm of ReactToGrapple / ReactToStrike.
static inline void FightAI_DisarmGun(FightActor* weapon) {
    if (weapon != NULL && Weapon_IsGun(weapon->m_class->type, TRUE) && !(weapon->m_flags88 & 4))
        weapon->health = -1.0f;
}

// The chance scale against the player: brain stat 0x17 times mood +0x6E / 100
// (x87, rounded once), 1 otherwise.
// PON_FIXTURE react: use=owner poke=0x4F00049C:0x4E800000 poke=0x4E80041C:0x4D800000 stub=0x000AF083:{0|1}
// PON_FIXTURE react: poke=0x4E8005D4:{0|0x100|0x800|0x900|0x200000} poke=0x002EF594:0x41800000 poke=0x41800314:{0|0|4}
// PON_FIXTURE react: poke=0x4F00017C:{0|0x00640000|0x00320000|0x009C0000}
// PON_FIXTURE react: stub=0x001F9A11:{0|1|5|10|10|20|50|99|0x7FFF} poke=0x4D000144:0x4D900000 poke=0x4D900044:{0x2E0005|0x2E0005|0x13}
// PON_FIXTURE react: stub=0x0005C9E2:{-1|0|1} poke=0x4D800420:{0|0x4D400000} poke=0x4D80041C:{0|0x4D500000}
// PON_FIXTURE react: poke=0x4D400144:0x4DA00000 poke=0x4D500144:0x4DA00000 poke=0x4D400088:{0|4} poke=0x4D500088:{0|4}
// PON_FIXTURE react: stub=0x00049856:{0|1} poke=0x4F000558:{0x41200000|0|0x7FC00000|0x42C80000}
// PON_FIXTURE react: poke=0x4F00055C:{0|0x41200000|0x42C80000} poke=0x4F000560:{0|0x41200000|0x42C80000}
// PON_FIXTURE react: poke=0x4F000568:{0|0x41200000|0x42C80000} poke=0x4F00056C:{0|0x41200000|0x42C80000}
// PON_FIXTURE react: poke=0x4F000574:{0|0x41200000|0x42C80000} poke=0x4F000578:{0|0x41200000|0x42C80000}

// Twice in a row (m_480) while the opponent's +0x268 timer is 0 (and the
// opponent is linked only to this AI, or for AI opponents fights this actor):
// class 0x2E0005 with mood layer 0x50 disarms the player and stuns him; else
// the mood's chance (+0x8E against AI flag 0x200000, +0x91 against 0x800
// outside level type 4, else +0x7F) plus the damage adaptation starts move 1
// with actor event 0x12.
// PON_TEST: conv=thiscall ret=bool seeds=1024 use=react
// PON_TEST: poke=0x4E800268:{0|0|0|0x3F800000|0x7FC00000} poke=0x4E800290:{0|0x41700000|0x41800000|0x7FC00000}
// PON_TEST: poke=0x4E800680:{0|0|0x4E000000|0x4E400000} poke=0x4E800684:{0|0|0x4E000000|0x4E400000}
// PON_TEST: poke=0x4F0004A0:{0x4D000000|0x4D000000|0} poke=0x4F000580:{0|1|1|2|0x7F}
// PON_TEST: poke=0x4F00018C:{0|0x0A000000|0x64000000|0x9C000000} poke=0x4F00019C:{0|0x000A0000|0x00640000|0x009C0000}
// PON_TEST: poke=0x4F0001A0:{0|0x0A00|0x6400|0x9C00}
PON_FUNC(0x0005CD29) bool FightAI::ReactToGrapple_0005CD29() {
    FightActorAI* opponent = m_39C;
    if (opponent->m_268 != 0.0f)
        return false;
    if (g_debugSettings->m_314 != 4 && opponent->m_290 >= g_fightAI_2CFA58)
        return false;
    if (opponent->actor->IsPlayer_000AF083()) {
        FightActorAI* o = m_39C;
        if (o->master != NULL && o->master != m_owner)
            return false;
        if (o->slave != NULL && o->slave != m_owner)
            return false;
    } else if (m_3A0 != m_owner->actor) {
        return false;
    }
    if (m_480 >= 2)
        return false;
    f32 scale = 1.0f;
    if (m_39C->actor->IsPlayer_000AF083() && (m_39C->m_flags5D4 & 0x100))
        scale = (f32)(Brain_GetStat_00021E6B(m_owner->actor->m_brain, 0x17) * ((x87)m_mood.m_6E * (x87)0.01f));
    m_480++;
    if (m_480 < 2)
        return false;
    m_438 = -1;
    s32 count;
    if (m_owner->actor->m_class->charType == 0x2E0005 && FindMoodLayer(0x50) != -1 &&
        m_39C->actor->IsPlayer_000AF083()) {
        FightAI_DisarmGun(m_39C->actor->weapon420);
        FightAI_DisarmGun(m_39C->actor->weapon41C);
        m_39C->stun = g_fightAIDisarmStun_2CFA50;
        count = 1;
        m_438 = 1;
        m_49C = 0xE;
    } else {
        s32 chance;
        f32* adapt;
        u32 flags = m_39C->m_flags5D4;
        if (flags & 0x200000) {
            chance = m_mood.m_8E;
            adapt = &m_damageAdapt[7];
            count = 9;
        } else if ((flags & 0x800) && g_debugSettings->m_314 != 4) {
            chance = m_mood.m_91;
            adapt = &m_damageAdapt[3];
            count = 5;
        } else {
            chance = m_mood.m_7F;
            adapt = &m_damageAdapt[0];
            count = 1;
        }
        scale = (f32)chance * scale;
        if (!(scale > 0.0f))
            return false;
        s32 r = rand() % 100;
        if (!(*adapt + scale >= (f32)r))
            return false;
        m_438 = 1;
        Actor_Event_00086C6A(m_owner->actor, 0x12, 0);
        m_49C = 8;
    }
    m_498 = count;
    m_490 = 0.0f;
    return true;
}

// Once per opponent action (m_484 = its animation's id) while the opponent's
// +0x260 timer is 0: class 0x2E0005 with mood layer 0x50 disarms the player;
// else the mood's block chance (+0x8C against AI flag 0x200000, +0x90 against
// 0x800 outside level type 4, else +0x7D, which also counts the block chain
// m_488) plus the damage adaptation blocks (move 0), or the evade chance +0x83
// starts move 10-12 (only without the opponent's fight triangle or m_444).
// PON_TEST: conv=thiscall ret=bool seeds=1024 use=react
// PON_TEST: poke=0x4E800260:{0|0|0|0x3F800000|0x7FC00000} poke=0x4F000584:{0|0|0|3} poke=0x4E0001C8:{0|0|1}
// PON_TEST: poke=0x4E8006D4:0x4C900000 poke=0x4C900034:{0|0x4CA00000|0x4CA00000} poke=0x4CA00000:{0x00070000|0x00010000}
// PON_TEST: poke=0x4F00018C:{0|0x0A00|0x6400|0x9C00} poke=0x4F000190:{0|0x0A000000|0x64000000|0x9C000000}
// PON_TEST: poke=0x4F00019C:{0|0x0A|0x64|0x9C} poke=0x4F0001A0:{0|0x0A|0x64|0x9C}
// PON_TEST: poke=0x4D8004A8:{0|0|0x4C000000} poke=0x4F000544:{0|0|1} poke=0x4F000588:{0|5}
PON_FUNC(0x0005D00E) bool FightAI::ReactToStrike_0005D00E() {
    FightActorAI* opponent = m_39C;
    if (opponent->m_260 != 0.0f || m_484 != 0 || m_owner->m_1C8 != 0)
        return false;
    s32 r = rand() % 100;
    FightAnimAction* action = m_39C->animState->action;
    s32 id = action != NULL ? action->id : 1;
    m_438 = -1;
    f32 scale = 1.0f;
    m_484 = id;
    if (m_39C->actor->IsPlayer_000AF083() && (m_39C->m_flags5D4 & 0x100))
        scale = (f32)(Brain_GetStat_00021E6B(m_owner->actor->m_brain, 0x17) * ((x87)m_mood.m_6E * (x87)0.01f));
    if (m_owner->actor->m_class->charType == 0x2E0005 && FindMoodLayer(0x50) != -1 &&
        m_39C->actor->IsPlayer_000AF083()) {
        FightAI_DisarmGun(m_39C->actor->weapon420);
        FightAI_DisarmGun(m_39C->actor->weapon41C);
        m_39C->stun = g_fightAIDisarmStun_2CFA50;
        m_438 = 0;
        m_498 = 0;
        m_49C = 0xE;
        m_490 = 0.0f;
        return true;
    }
    f32 evade = (f32)m_mood.m_83 * scale;
    u32 flags = m_39C->m_flags5D4;
    bool counted = false;
    f32 chance;
    f32* adapt;
    s32 count;
    if (flags & 0x200000) {
        chance = (f32)m_mood.m_8C;
        adapt = &m_damageAdapt[6];
        count = 8;
    } else if ((flags & 0x800) && g_debugSettings->m_314 != 4) {
        chance = (f32)m_mood.m_90;
        adapt = &m_damageAdapt[4];
        count = 4;
    } else {
        chance = (f32)m_mood.m_7D;
        adapt = &m_damageAdapt[1];
        count = 0;
        counted = true;
    }
    chance = scale * chance;
    if (chance > 0.0f && *adapt + chance >= (f32)r) {
        m_438 = 0;
        m_49C = 9;
        m_490 = 0.0f;
        m_498 = count;
        if (counted) {
            m_488++;
            m_454 = m_488;
        }
        return true;
    }
    if (m_39C->actor->fightCom == NULL || m_444 == 0) {
        if (evade > 0.0f && evade >= (f32)r) {
            s32 move = rand() % 3;
            m_49C = 0xA;
            m_498 = count;
            m_438 = move + 10;
            m_490 = 0.0f;
            return true;
        }
    }
    return false;
}

// The parameters of move `move` from the merged mood: its value (scaled by the
// mood's +0x4A percent, or with `scaleByPlayer` by the player's scale
// 0x000AFE45 except for categories 2 and 6) and its two bytes; returns the
// move's category (0 for unknown moves). The switch of the original names the
// move records: moves 0x32-0x42 use records 0x33-0x43 and move 0x43 record
// 0x32; moves 0x19 and 0x32 take their second byte from record 0.
#define FIGHTAI_MOVE(k, rec, rec2, cat)            \
    case k:                                         \
        *value = (f32)m_mood.moves[rec].value;      \
        *b3 = (f32)m_mood.moves[rec].m_3;           \
        b2 = m_mood.moves[rec2].m_2;                \
        category = cat;                             \
        break;
// PON_TEST: conv=thiscall args={0x0|0x1|0x2|0x3|0x4|0x5|0x6|0x7|0x8|0x9|0xa|0xb|0xc|0xd|0xe|0xf|0x10|0x11|0x12|0x13|0x14|0x15|0x16|0x17|0x18|0x19|0x1a|0x1b|0x1c|0x1d|0x1e|0x1f|0x20|0x21|0x22|0x23|0x24|0x25|0x26|0x27|0x28|0x29|0x2a|0x2b|0x2c|0x2d|0x2e|0x2f|0x30|0x31|0x32|0x33|0x34|0x35|0x36|0x37|0x38|0x39|0x3a|0x3b|0x3c|0x3d|0x3e|0x3f|0x40|0x41|0x42|0x43|0x44|0x45|-1|0x7FFFFFFF},ptr,ptr,ptr,bool
// PON_TEST: ret=int seeds=1024
// PON_TEST: poke=0x4F000168:{0|0x00640000|0x00320000|0xFF9C0000}
PON_FUNC(0x0005D31A) s32 FightAI::GetMoveParams(s32 move, f32* value, f32* b3, f32* b2out, bool scaleByPlayer) {
    s32 category = 0;
    s32 b2;
    *value = 0.0f;
    *b3 = 0.0f;
    *b2out = 0.0f;
    switch (move) {
    FIGHTAI_MOVE(0x00, 0, 0, 0);
    FIGHTAI_MOVE(0x01, 1, 1, 0);
    FIGHTAI_MOVE(0x02, 2, 2, 0);
    FIGHTAI_MOVE(0x03, 3, 3, 0);
    FIGHTAI_MOVE(0x04, 4, 4, 0);
    FIGHTAI_MOVE(0x05, 5, 5, 0);
    FIGHTAI_MOVE(0x06, 6, 6, 0);
    FIGHTAI_MOVE(0x07, 7, 7, 0);
    FIGHTAI_MOVE(0x08, 8, 8, 4);
    FIGHTAI_MOVE(0x09, 9, 9, 4);
    FIGHTAI_MOVE(0x0A, 10, 10, 4);
    FIGHTAI_MOVE(0x0B, 11, 11, 0);
    FIGHTAI_MOVE(0x0C, 12, 12, 0);
    FIGHTAI_MOVE(0x0D, 13, 13, 0);
    FIGHTAI_MOVE(0x0E, 14, 14, 0);
    FIGHTAI_MOVE(0x0F, 15, 15, 0);
    FIGHTAI_MOVE(0x10, 16, 16, 0);
    FIGHTAI_MOVE(0x11, 17, 17, 0);
    FIGHTAI_MOVE(0x12, 18, 18, 0);
    FIGHTAI_MOVE(0x13, 19, 19, 0);
    FIGHTAI_MOVE(0x14, 20, 20, 0);
    FIGHTAI_MOVE(0x15, 21, 21, 0);
    FIGHTAI_MOVE(0x16, 22, 22, 0);
    FIGHTAI_MOVE(0x17, 23, 23, 0);
    FIGHTAI_MOVE(0x18, 24, 24, 0);
    FIGHTAI_MOVE(0x19, 25, 0, 0);   // original: m_2 of move record 0
    FIGHTAI_MOVE(0x1A, 26, 26, 0);
    FIGHTAI_MOVE(0x1B, 27, 27, 0);
    FIGHTAI_MOVE(0x1C, 28, 28, 0);
    FIGHTAI_MOVE(0x1D, 29, 29, 0);
    FIGHTAI_MOVE(0x1E, 30, 30, 4);
    FIGHTAI_MOVE(0x1F, 31, 31, 4);
    FIGHTAI_MOVE(0x20, 32, 32, 4);
    FIGHTAI_MOVE(0x21, 33, 33, 0);
    FIGHTAI_MOVE(0x22, 34, 34, 0);
    FIGHTAI_MOVE(0x23, 35, 35, 0);
    FIGHTAI_MOVE(0x24, 36, 36, 0);
    FIGHTAI_MOVE(0x25, 37, 37, 0);
    FIGHTAI_MOVE(0x26, 38, 38, 0);
    FIGHTAI_MOVE(0x27, 39, 39, 0);
    FIGHTAI_MOVE(0x28, 40, 40, 0);
    FIGHTAI_MOVE(0x29, 41, 41, 4);
    FIGHTAI_MOVE(0x2A, 42, 42, 4);
    FIGHTAI_MOVE(0x2B, 43, 43, 4);
    FIGHTAI_MOVE(0x2C, 44, 44, -1);
    FIGHTAI_MOVE(0x2D, 45, 45, -1);
    FIGHTAI_MOVE(0x2E, 46, 46, -1);
    FIGHTAI_MOVE(0x2F, 47, 47, -1);
    FIGHTAI_MOVE(0x30, 48, 48, 1);
    FIGHTAI_MOVE(0x31, 49, 49, 1);
    FIGHTAI_MOVE(0x32, 51, 0, 1);   // original: m_2 of move record 0
    FIGHTAI_MOVE(0x33, 52, 52, 1);
    FIGHTAI_MOVE(0x34, 53, 53, 5);
    FIGHTAI_MOVE(0x35, 54, 54, 5);
    FIGHTAI_MOVE(0x36, 55, 55, 2);
    FIGHTAI_MOVE(0x37, 56, 56, 2);
    FIGHTAI_MOVE(0x38, 57, 57, 2);
    FIGHTAI_MOVE(0x39, 58, 58, 6);
    FIGHTAI_MOVE(0x3A, 59, 59, 6);
    FIGHTAI_MOVE(0x3B, 60, 60, 6);
    FIGHTAI_MOVE(0x3C, 61, 61, 8);
    FIGHTAI_MOVE(0x3D, 62, 62, 8);
    FIGHTAI_MOVE(0x3E, 63, 63, 8);
    FIGHTAI_MOVE(0x3F, 64, 64, 9);
    FIGHTAI_MOVE(0x40, 65, 65, 9);
    FIGHTAI_MOVE(0x41, 66, 66, 9);
    FIGHTAI_MOVE(0x42, 67, 67, -1);
    FIGHTAI_MOVE(0x43, 50, 50, 1);
    default:
        goto scale;
    }
    *b2out = (f32)b2;
scale:
    if (!scaleByPlayer || category == 2 || category == 6)
        *value = (f32)m_mood.m_4A * *value * 0.01f;
    else
        *value = (f32)(PlayerMoveScale_000AFE45() * (x87)*value);
    return category;
}
#undef FIGHTAI_MOVE

// Whether the AI cannot act now: check 1 its own timers (+0x260-0x270, the
// last one not in level type 4), check 2 a running animation or (AI actors)
// m_490 not above g_fightAI_2CFA54, check 4 (AI actors) m_3B0 == 1; -1: all.
// PON_FIXTURE ai: poke=0x4F000100:0x4E000000 poke=0x4E00041C:0x4D000000 poke=0x002EF594:0x41800000
// PON_FIXTURE ai: poke=0x41800314:{0|4} poke=0x4E0006D4:{0|0x4C800000} poke=0x4C800060:{0|1}
// PON_FIXTURE aitimers: poke=0x4E000260:{0|0x3F800000|0x3F800000|0x7FC00000} poke=0x4E000264:{0|0x3F800000|0x3F800000}
// PON_FIXTURE aitimers: poke=0x4E000268:{0|0x3F800000|0x3F800000} poke=0x4E00026C:{0|0x3F800000|0x3F800000|0x80000000}
// PON_FIXTURE aitimers: poke=0x4E000270:{0|0x3F800000|0x3F800000}
// PON_TEST: conv=thiscall args={-1|1|2|4|6|0|0xFFFFFFF8} ret=bool use=ai,aitimers seeds=256
// PON_TEST: poke=0x4F000590:{0|0x40A00000|0x40A00001|0x7FC00000} poke=0x4F0004B0:{0|1|2} stub=0x000AF083:{0|1}
PON_FUNC(0x0005DF94) bool FightAI::IsBusy(u32 checks) {
    if (checks == 0xFFFFFFFF || (checks & 1)) {
        FightActorAI* ai = m_owner;
        if (ai->m_260 == 0.0f || ai->m_264 == 0.0f || ai->m_268 == 0.0f || ai->m_26C == 0.0f)
            return true;
        if (g_debugSettings->m_314 != 4 && ai->m_270 == 0.0f)
            return true;
    }
    if (checks == 0xFFFFFFFF || (checks & 2)) {
        FightActorAI* ai = m_owner;
        if (ai->animState != NULL && ai->animState->m_60 != 0)
            return true;
        if (!ai->actor->IsPlayer_000AF083() && g_fightAI_2CFA54 >= m_490)
            return true;
    }
    if (checks == 0xFFFFFFFF || (checks & 4)) {
        if (!m_owner->actor->IsPlayer_000AF083() && m_3B0 == 1)
            return true;
    }
    return false;
}

// Clears the pending counters m_480 / m_481 / m_484 once the opponent's
// matching timers ran out (all of them when `all`).
// PON_TEST: conv=thiscall args=bool ret=void seeds=256 poke=0x4F000100:0x4E000000
// PON_TEST: poke=0x4F00049C:{0x4E800000|0x4E800000|0x4E800000|0} poke=0x4F000580:{0|0x0101|0x0100|0x01|0xFFFF}
// PON_TEST: poke=0x4F000584:{0|1|7|-1} poke=0x4E800268:{0|0x3F800000|0x7FC00000} poke=0x4E80026C:{0|0x3F800000}
// PON_TEST: poke=0x4E800260:{0|0|0x3F800000|0x7FC00000} poke=0x4E000674:{0|1} poke=0x4E0006D4:0x4C800000
// PON_TEST: poke=0x4C800044:{0|8} poke=0x4E8006D4:0x4C900000 poke=0x4C900034:0x4CA00000 poke=0x4CA00000:{0x00070000|0x00010000}
PON_FUNC(0x0005E086) void FightAI::ClearPending(bool all) {
    if (!all) {
        FightActorAI* opponent = m_39C;
        if (opponent != NULL) {
            if (m_480 > 0 && opponent->m_268 != 0.0f)
                m_480 = 0;
            if (m_481 > 0 && opponent->m_26C != 0.0f)
                m_481 = 0;
            if (m_484 <= 0)
                return;
            if (opponent->m_260 == 0.0f &&
                (m_owner->m_674 == 0 || !(m_owner->animState->m_flags44 & 8)) &&
                m_484 == opponent->animState->action->id)
                return;
            m_484 = 0;
            return;
        }
    }
    m_480 = 0;
    m_481 = 0;
    m_484 = 0;
}

// The move kind a strategy kind uses (-1: none).
// PON_TEST: conv=thiscall args={0xB|0x22|0x23|0x12|0x24|0x25|0x13|0x26|0xF|0xE|0xC|0xD|0|0x27|-1} ret=int seeds=128
PON_FUNC(0x0005E13A) s32 FightAI::StrategyToMoveKind(s32 strategy) {
    switch (strategy) {
    case 0xB:
        return 0;
    case 0x22:
        return 4;
    case 0x23:
        return 6;
    case 0x12:
    case 0x24:
    case 0x25:
        return 1;
    case 0x13:
        return 2;
    case 0x26:
        return 8;
    case 0xF:
        return 10;
    case 0xE:
        return 11;
    case 0xC:
        return 12;
    case 0xD:
        return 13;
    }
    return -1;
}

// The actor flags (+0xA0, AI +0x5E0) a strategy kind sets (-1: none).
// PON_TEST: conv=thiscall args={0xB|0x22|0x23|0x12|0x24|0x25|0x13|0x26|0xF|0xE|0xC|0xD|0|0x27|-1} ret=int seeds=128
PON_FUNC(0x0005E1AC) u32 FightAI::StrategyToActorFlags(s32 strategy) {
    switch (strategy) {
    case 0xB:
    case 0x26:
        return 0x10000;
    case 0x22:
        return 0x10400;
    case 0x23:
        return 0x20400;
    case 0x12:
    case 0x24:
    case 0x25:
        return 0x800;
    case 0x13:
        return 0x20000;
    case 0xF:
        return 0x4001;
    case 0xE:
        return 0x4002;
    case 0xC:
        return 0x4004;
    case 0xD:
        return 0x4008;
    }
    return 0xFFFFFFFF;
}

// Forgets the current move.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0005E234) void FightAI::ResetMove() {
    m_438 = -1;
    m_3B0 = 0;
    m_4B0 = 0;
    m_3B2 = 0;
    m_3B1 = 0;
    m_420 = 0;
    m_421 = 0;
    m_488 = 0;
    m_480 = 0;
    m_481 = 0;
    m_484 = 0;
}

// Counts the delay m_43C (milliseconds) down while the opponent is fightable
// and the AI could act; true when no delay is left. In level 12, load point 2
// m_450 is set; outside level type 4 the AI does not wait in modes 1 and 3.
// PON_FIXTURE gpdbg: poke=0x002EEC54:0x41000000 poke=0x002EF594:0x41800000 poke=0x41800314:{0|0|4}
// PON_FIXTURE gpdbg: poke=0x41000120:{12|12|3} poke=0x41000124:{2|2|0}
// PON_FIXTURE opp: poke=0x4F00049C:{0x4E800000|0x4E800000|0x4E800000|0} poke=0x4E8005D4:{0|0x400|0x400}
// PON_FIXTURE opp: poke=0x4E8002B8:{0|0x3F800000} poke=0x4E80041C:0x4D800000 poke=0x4D8004A8:{0|0|0x4C000000}
// PON_FIXTURE opp: poke=0x4E800294:{0x3F800000|0x3F800000|0|0x7FC00000}
// PON_TEST: conv=thiscall ret=bool seeds=512 use=owner,gpdbg,opp,ai,aitimers stub=0x000AF083:{0|1}
// PON_TEST: poke=0x4F0004A8:{0|1|3|2} poke=0x4F000550:{0|1|2} poke=0x4E0005D4:{0|0|0x800|0x4000|0x400}
// PON_TEST: poke=0x4F00053C:{0x447A0000|0x41200000|0x41200000|0|0xC1200000|0x7FC00000} poke=0x002EED2C:{0x3C888889|0x3D000000|0x7FC00000}
// PON_TEST: poke=0x4F000590:{0|0x41000000|0x7FC00000} poke=0x4F0004B0:{0|1|2}
// PON_TEST: poke=0x4E000260:{0x3F800000|0x3F800000|0x3F800000|0} poke=0x4E000264:{0x3F800000|0x3F800000|0x3F800000|0}
// PON_TEST: poke=0x4E000268:{0x3F800000|0x3F800000|0x3F800000|0} poke=0x4E00026C:{0x3F800000|0x3F800000|0x3F800000|0}
// PON_TEST: poke=0x4E000270:{0x3F800000|0x3F800000|0x3F800000|0}
PON_FUNC(0x0005E27A) bool FightAI::CheckAttackDelay() {
    bool special = g_gamePointers->level == 12 && g_gamePointers->loadpoint == 2;
    if (g_debugSettings->m_314 == 4) {
        if (special)
            m_450 = 1;
    } else if (special) {
        m_450 = 1;
    } else if (m_3A8 == 1 || m_3A8 == 3) {
        return false;
    }
    FightActorAI* opponent = m_39C;
    FightActorAI* ai = m_owner;
    u32 flags = ai->m_flags5D4;
    bool fightable = true;
    if (opponent == NULL || ((opponent->m_flags5D4 & 0x400) && opponent->stun == 0.0f) ||
        (opponent->actor->fightCom != NULL && m_450 != 1) || opponent->m_294 == 0.0f)
        fightable = false;
    s32 levelType = g_debugSettings->m_314;
    if (levelType != 4 && (flags & 0x4800))
        fightable = false;
    if (!(m_43C > 0.0f))
        return true;
    if (!fightable)
        return false;
    if (ai->m_260 == 0.0f || ai->m_264 == 0.0f || ai->m_268 == 0.0f || ai->m_26C == 0.0f)
        return false;
    if (levelType != 4 && ai->m_270 == 0.0f)
        return false;
    if (ai->animState != NULL && ai->animState->m_60 != 0)
        return false;
    if (!ai->actor->IsPlayer_000AF083() && g_fightAI_2CFA54 >= m_490)
        return false;
    if (!m_owner->actor->IsPlayer_000AF083() && m_3B0 == 1)
        return false;
    if (flags & 0x400)
        return false;
    m_43C = m_43C - g_frameTime_002EED2C * 1000.0f;
    if (0.0f >= m_43C) {
        m_43C = 0.0f;
        return true;
    }
    return false;
}

// Drops the strategy when the AI has flag 0x400 and clears m_3AC bit 2 with
// flags 0x400 / 0x800000; without m_3A0 the pending counters are cleared. The
// current move (m_438) is dropped unless the AI can act. ResetMove is executed:
// the original keeps the flags in EDX across that call.
// PON_TEST: conv=thiscall ret=bool seeds=512 use=owner,ai,aitimers execute=0x0005E234 stub=0x000AF083:{0|1}
// PON_TEST: poke=0x4E0005D4:{0|0|0x400|0x800000|0x800400} poke=0x4F0004AC:{0|4|0xFFFFFFFF} poke=0x4F0004A0:{0|1}
// PON_TEST: poke=0x4F000538:{-1|0|0|5} poke=0x4F000590:{0|0x41000000|0x7FC00000} poke=0x4F0004B0:{0|1|2}
PON_FUNC(0x0005E45E) bool FightAI::CheckMove() {
    u32 flags = m_owner->m_flags5D4;
    u32 waiting = flags & 0x400;
    if (waiting) {
        ResetMove();
        m_strategy = NULL;
        if (m_3AC & 4)
            m_3AC &= ~4u;
    }
    if (flags & 0x800000) {
        if (m_3AC & 4)
            m_3AC &= ~4u;
    }
    if (m_3A0 == NULL) {
        m_488 = 0;
        m_480 = 0;
        m_481 = 0;
        m_484 = 0;
    }
    if (m_438 == -1)
        return true;
    if (waiting == 0) {
        FightActorAI* ai = m_owner;
        if (ai->m_260 != 0.0f && ai->m_264 != 0.0f && ai->m_268 != 0.0f && ai->m_26C != 0.0f &&
            (g_debugSettings->m_314 == 4 || ai->m_270 != 0.0f) &&
            (ai->animState == NULL || ai->animState->m_60 == 0) &&
            (ai->actor->IsPlayer_000AF083() || !(g_fightAI_2CFA54 >= m_490))) {
            if (m_owner->actor->IsPlayer_000AF083() || m_3B0 != 1)
                return true;
        }
    }
    m_438 = -1;
    return true;
}

// While m_428 is positive, counts frames in m_42C up to the mood's +0x76 * 0.03
// (x87 double compare), then clears both.
// PON_TEST: conv=thiscall ret=bool seeds=128 poke=0x4F000528:{0|1|-1|5} poke=0x4F00052C:{0|2|29|99|-5}
// PON_TEST: poke=0x4F000184:{0|0x00640000|0x03E80000|0xFC180000|0x03E70000}
PON_FUNC(0x0005E5A2) bool FightAI::CountDown428() {
    if (m_428 > 0) {
        m_42C++;
        if ((f64)m_42C >= (f64)m_mood.m_76 * 0.03)
            m_428 = 0, m_42C = 0;
    }
    return true;
}

// Sends the actor to the first free valid slot (1-3) of the opponent's fight
// triangle whose position is set (AI command 5); returns the slot or -1. The
// agent bytes +0x264 / +0x265 take the low bytes of the slot's +0x3C / +0x40
// of every free slot looked at.
// PON_TEST: conv=thiscall ret=int seeds=256 use=owner poke=0x4F00049C:{0x4E800000|0x4E800000|0x4E800000|0}
// PON_TEST: poke=0x4E80041C:0x4D800000 poke=0x4D8004A8:{0x4C400000|0x4C400000|0}
// PON_TEST: poke=0x4C400060:{0|0|1} poke=0x4C400068:{0x0100|0x0000|0x0100} poke=0x4C40006A:{0|0x3F800000}
// PON_TEST: poke=0x4C4000A4:{0|0|1} poke=0x4C4000AC:{0x0100|0x0000} poke=0x4C4000AE:{0|0x3F800000}
// PON_TEST: poke=0x4C4000E8:{0|1} poke=0x4C4000F0:{0x0100|0x0100|0x0000} poke=0x4C4000F2:{0|0x3F800000}
// PON_TEST: execute=0x00059611
PON_FUNC(0x0005E5ED) s32 FightAI::GoToFreeSlot() {
    if (m_39C == NULL)
        return -1;
    FightCom* com = m_39C->actor->fightCom;
    if (com == NULL)
        return -1;
    for (s32 i = 1; i < 4; i++) {
        FightSlot* slot = &com->slots[i];
        if (slot->occupant == NULL && slot->valid) {
            m_owner->actor->m_brain->agent->m_264 = (u8)slot->m_3C;
            m_owner->actor->m_brain->agent->m_265 = (u8)slot->m_40;
            if (!Vec3_IsZero_00059611(&slot->pos)) {
                m_owner->actor->m_brain->agent->EnqueueAt_00099AEB(slot->pos, 5, 0);
                return i;
            }
        }
    }
    return -1;
}

// PON_TEST: conv=thiscall args=ptr ret=bool poke=0x4000036C:{0|0x80000000|0x3F800000|0x7FC00000}
PON_FUNC(0x0005E6AE) bool FightAI::IsIdle26C(FightActorAI* ai) {
    return ai->m_26C == 0.0f;
}

// True when the AI's animation runs with +0x268 below the other three timers,
// when it is linked (master / slave) or when +0x268 is 0.
// PON_FIXTURE timers4: poke=0x40000360:{0|0x3F800000|0x40000000|0x7FC00000} poke=0x40000364:{0|0x3F800000|0x40000000|0x7FC00000}
// PON_FIXTURE timers4: poke=0x40000368:{0|0x3F800000|0x40000000|0x7FC00000|0x80000000} poke=0x4000036C:{0|0x3F800000|0x40000000|0x7FC00000}
// PON_TEST: conv=thiscall args=ptr ret=bool seeds=1024 poke=0x400007D4:{0|0x4C800000|0x4C800000} poke=0x4C800060:{0|1|1}
// PON_TEST: poke=0x40000780:{0|0|0|1} poke=0x40000784:{0|0|0|1} poke=0x40000368:{0x3F800000|0x3F800000|0|0x7FC00000}
// PON_TEST: poke=0x40000360:{0x40000000|0x40000000|0x3F800000|0|0x7FC00000} poke=0x40000364:{0x40000000|0x40000000|0x3F800000|0|0x7FC00000}
// PON_TEST: poke=0x4000036C:{0x40000000|0x40000000|0x3F800000|0|0x7FC00000}
PON_FUNC(0x0005E6D0) bool FightAI::Fn_0005E6D0(FightActorAI* ai) {
    if (ai->animState != NULL && ai->animState->m_60 != 0 && ai->m_264 > ai->m_268 && ai->m_260 > ai->m_268 &&
        ai->m_26C > ai->m_268)
        return true;
    if (ai->master != NULL || ai->slave != NULL)
        return true;
    return ai->m_268 == 0.0f;
}

// For the player's AI while its animation runs with +0x260 not above the other
// three timers: whether +0x1F4 reaches the level of the highest player flag
// 8..5 that is set (flag 8: 5, ..., flag 5: 2).
// PON_TEST: conv=thiscall args=ptr ret=bool seeds=256 use=timers4 poke=0x400007D4:{0|0x4C800000|0x4C800000} poke=0x4C800060:{0|1|1}
// PON_TEST: poke=0x4000051C:{0x4D000000|0x4D000000|0} poke=0x002EEC54:0x41000000 poke=0x41000144:0x4D000000
// PON_TEST: poke=0x400002F4:{0|1|2|3|4|5|6} stub=0x00047D78:{0|0|1}
PON_FUNC(0x0005E740) bool FightAI::Fn_0005E740(FightActorAI* ai) {
    if (ai->animState != NULL && ai->animState->m_60 != 0 && !(ai->m_260 > ai->m_264) && !(ai->m_260 > ai->m_268) &&
        !(ai->m_260 > ai->m_26C) && ai->actor == (FightActor*)g_gamePointers->playerActor) {
        s32 level = ai->m_1F4;
        if (level != 0) {
            s32 need = 5;
            for (s32 flag = 8; flag >= 5; flag--, need--) {
                if (g_pPlayer->IsFlag98Set(flag))
                    return level >= need;
            }
        }
    }
    return false;
}

// ==== the actor AI's FightAI ===============================================================
// PON_TEST: conv=thiscall ret=void poke=0x4F000964:{0|0x4E000000}
PON_FUNC(0x0005E7C6) void FightActorAI::DeleteFightAI() {
    if (fightAI != NULL)
        delete fightAI;
    fightAI = NULL;
}

// PON_TEST: conv=thiscall args=int ret=void poke=0x4F000964:{0|0x4E000000}
PON_FUNC(0x0005E7DF) void FightActorAI::SetFightMoodForClass(u32 actorClass) {
    if (fightAI != NULL)
        fightAI->SetBaseMoodForClass(actorClass);
}

// Puts the actor into fight mode (hypothesis): AI flag 4, fight message 8.
// PON_TEST: conv=thiscall ret=void seeds=128 poke=0x4F000964:{0|0x4E000000|0x4E000000}
// PON_TEST: poke=0x4F0006D4:{0|0|4|0x200|0x400000|0x00400600} poke=0x4F0006D8:{0|0x20000|0xFFFDFFFF|0xFFFFFFFF}
// PON_TEST: poke=0x002EEC54:0x41000000 poke=0x410001D0:{0|0|8|0xF7} poke=0x4F00051C:0x4D000000
PON_FUNC(0x0005E7F1) void FightActorAI::StartFight_0005E7F1() {
    if ((m_flags5D4 & 0x400600) == 0 && fightAI != NULL && !(g_gamePointers->m_1D0 & 8)) {
        m_flags5D4 |= 4;
        fightAI->m_fightMessages = 8;
        rand();
        if (m_flags5D8 & 0x20000) {
            m_flags5E0 |= 0x40000;
            actor->m_flagsA0 |= 0x40000;
        }
    }
}

// ==== fight triangle (2/2) ==================================================================
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x0005E854) FightCom::FightCom(FightActor* actor) {
    VectorConstructorIterator_00011087(slots, sizeof(FightSlot), 6, (void*)&FightSlot_Ctor_00059644);
    m_1EC = -1;
    m_1D4 = 0.0f;
    m_1D8 = 0.0f;
    m_1DC = 0.0f;
    m_slotRange[0] = 140.0f;
    m_slotRange[1] = 180.0f;
    m_slotRange[2] = 180.0f;
    m_slotRange[3] = 240.0f;
    m_actor = actor;
    m_1E0 = 6.0f;
    m_slotRange[4] = 250.0f;
    m_1CC = 0;
    m_1E4 = 25.0f;
    m_1F0 = 1;
    m_1E8 = 1;
    m_slotRange[5] = 260.0f;
    memset(m_navWait, 0, sizeof(m_navWait));
    Clear(0xFFFFFFFF);
}

// This frame's time in units of the nominal frame, clamped to 0.5..2.
static inline f32 FightFrameScale() {
    f32 t = g_fightViewport_002EEC5C->m_2B0 / g_fightFrameTime_002EECA4;
    if (0.5f > t)
        return 0.5f;
    if (t > 2.0f)
        return 2.0f;
    return t;
}

static const f32 kFightPi = 0x1.921fb6p+1f;           // 3.14159274
static const f32 kFightInv180 = 0x1.6c16c2p-8f;       // 1 / 180

// Re-places the triangle around the actor, facing its target (the player: the
// slot-0 occupant; others: their FightAI opponent) or away from its facing.
// With m_1F0 clear the facing turns towards the target by m_1E0 degrees per
// update (m_1D4, kept within -180..180) instead of at once. Slot waits count
// down by the frame scale. The first update places every slot, later ones one
// slot each (m_1EC); every g_fightAxisCheckFrames frames a turn of more than 35
// degrees frees slots 1-5 and starts over. False without actor, brain or AI.
// "rb": actor 0x4E000000 (brain 0x4A000000 -> agent 0x49000000, AI 0x4C000000 ->
// FightAI 0x4B000000 -> opponent AI 0x4C001000 -> actor 0x4E001000), the player
// pointer, the slot-0 occupant, the frame clock and the angle state.
// PON_FIXTURE rb: poke=0x4F000100:{0x4E000000|0x4E000000|0x4E000000|0x4E000000|0}
// PON_FIXTURE rb: poke=0x4E00016C:{0x4A000000|0x4A000000|0x4A000000|0} poke=0x4E000178:{0x4C000000|0x4C000000|0x4C000000|0}
// PON_FIXTURE rb: poke=0x4A00005C:0x49000000 poke=0x49000244:0x47000000
// PON_FIXTURE rb: poke=0x4C000864:0x4B000000 poke=0x4B00039C:{0x4C001000|0x4C001000|0} poke=0x4C00141C:{0x4E001000|0}
// PON_FIXTURE rb: poke=0x4E00116C:{0|0x4A001000} poke=0x4F00011C:{0x4E001000|0|0x4E001000}
// PON_FIXTURE rb: poke=0x002EEC54:0x4D000000 poke=0x4D000144:{0|0|0x4E000000} poke=0x4D000004:{0|30|60|7|-30}
// PON_FIXTURE rb: poke=0x4E0000CC:0x42C80000 poke=0x4E0000D0:0x41200000 poke=0x4E0000D4:0x42480000
// PON_FIXTURE rb: poke=0x4E0010CC:{0x43480000|0x42C80000|0xC3480000} poke=0x4E0010D4:{0x43480000|0xC2480000|0x42480000}
// PON_FIXTURE rb: poke=0x4E000060:{0x3F800000|0|0x3F3504F3} poke=0x4E000068:{0|0x3F800000|0xBF3504F3}
// PON_FIXTURE rb: poke=0x002EEC5C:0x4D200000 poke=0x4D2002B0:{0x3D088889|0x3C888889|0x3D888889|0x3E088889} poke=0x002EECA4:0x3D088889
// PON_FIXTURE rb: poke=0x4F0002F0:{0|0|1} poke=0x4F0002E8:{0|1} poke=0x4F0002EC:{-1|-1|0|3|5}
// PON_FIXTURE rb: poke=0x4F0002D4:{0|0x41F00000|0xC2B40000|0x43300000|0xC3300000|0x42340000|0x7FC00000}
// PON_FIXTURE rb: poke=0x4F0002D8:{0|0x41F00000|0xC2B40000|0x7FC00000}
// PON_FIXTURE rb: poke=0x4F0002E0:{0x40C00000|0x41200000} poke=0x4F0002E4:{0x41C80000|0x42B40000|0}
// PON_FIXTURE rb: poke=0x4F0002F1:{0|0x3F800000|0x3F3504F3} poke=0x4F0002F5:0 poke=0x4F0002F9:{0|0x3F3504F3}
// PON_FIXTURE rb: poke=0x4F000120:{0|0x3F800000|0x40400000} poke=0x4F000164:{0|0x3F000000} poke=0x4F0001EC:{0|0x40000000}
// PON_FIXTURE rb: poke=0x002EF594:0x4D100000 poke=0x4D1001F0:{0|1} poke=0x4D100314:0 poke=0x002F3A28:{0|0|1}
// PON_TEST: conv=thiscall ret=bool use=rb use=rot seeds=1024
// PON_TEST: execute=0x000AF083,0x00059F89,0x00023E46,0x001F91A8 stub=0x00083751:{1|1|0|2}
// PON_TEST: stub=0x00112D8F:{0x42B40000|0xC2B40000|0x43200000|0xC3200000|0x41200000|0|0x7FC00000|0x41F00000|0xC1F00000}
// PON_TEST: stub=0x0005A073:{0|1|2}
PON_FUNC(0x0005E940) bool FightCom::Rebuild() {
    if (m_actor == NULL)
        return false;
    f32 scale = FightFrameScale();
    bool isPlayer = m_actor->IsPlayer_000AF083();
    FightBrain* brain = m_actor->m_brain;
    FightActorAI* ai = m_actor->ai;
    if (brain == NULL || ai == NULL)
        return false;
    FightActor* target;
    if (isPlayer) {
        target = slots[0].occupant;
    } else {
        FightActorAI* opponent = ai->fightAI->m_39C;
        target = opponent != NULL ? opponent->actor : NULL;
    }
    bool hasTarget = target != NULL &&
                     (target->m_brain == NULL || target->m_brain->TimeReached_00083751(45));
    Vec3 fwd = {0.0f, 0.0f, 1.0f};
    Vec3 side = {0.0f, 0.0f, 1.0f};
    Vec3 apos = m_actor->pos;
    Vec3 dir;
    if (!hasTarget) {
        dir.x = 0.0f - m_actor->dir.x;
        dir.z = 0.0f - m_actor->dir.z;
    } else {
        dir.x = target->pos.x - m_actor->pos.x;
        dir.z = target->pos.z - m_actor->pos.z;
    }
    dir.y = 0.0f;
    dir.Normalize_00023E46();
    for (s32 i = 0; i < 6; i++) {
        if (slots[i].wait > 0.0f) {
            f32 v = slots[i].wait - scale;
            slots[i].wait = v;
            if (0.0f >= v)
                slots[i].wait = 0.0f;
        }
    }
    Vec3 front;
    front.x = dir.x * 150.0f + apos.x;
    front.y = dir.y * 150.0f + apos.y;
    front.z = dir.z * 150.0f + apos.z;
    if (m_1F0 == 0) {
        m_1DC = (f32)Vec3_SignedAngleDegrees(&fwd, &dir);
        if (m_1D4 != 0.0f) {
            f32 sn = (f32)sin((double)((x87)m_1D4 * -kFightInv180 * kFightPi));
            f32 cs = (f32)cos((double)((x87)m_1D4 * -kFightInv180 * kFightPi));
            f32 z = fwd.z * cs - FpKeep(fwd.x * sn);
            fwd.x = (f32)((x87)fwd.z * sn + (x87)fwd.x * cs);
            fwd.z = z;
        }
        fwd.y = 0.0f;
        fwd.Normalize_00023E46();
        if (m_1E8 != 0) {
            m_1D8 = m_1D4;
        } else {
            // A side vector, rotated by m_1D8 and normalized but not used: its
            // storage takes the slot offsets below.
            if (m_1D8 != 0.0f) {
                f32 sn = (f32)sin((double)((x87)m_1D8 * kFightInv180 * kFightPi));
                x87 cs = cos((double)((x87)m_1D8 * kFightInv180 * kFightPi));
                // (0, 0, 1) rotated: the products with 1 folded
                side.x = (f32)(0.0L * cs + sn);
                side.z = (f32)(cs - (x87)sn * 0.0L);
            }
            side.y = 0.0f;
            side.Normalize_00023E46();
        }
        // Turn m_1D4 towards the target heading m_1DC by m_1E0 degrees when they
        // differ by more than m_1E4 (the short way round).
        if (0.0f > m_1DC) {
            if (m_1D4 > 0.0f) {
                f32 gap = (m_1DC + 180.0f) + (180.0f - m_1D4);
                if (gap > 180.0f)
                    goto decrease;
                if (gap > m_1E4)
                    goto increase;
                goto wrap;
            }
            if ((x87)fabs((double)((x87)m_1D4 - m_1DC)) > (x87)m_1E4) {
                if (m_1D4 > m_1DC)
                    goto decrease;
                goto increase;
            }
            goto wrap;
        } else {
            if (0.0f > m_1D4) {
                f32 gap = (180.0f - m_1DC) + (m_1D4 + 180.0f);
                if (gap > 180.0f)
                    goto increase;
                if (gap > m_1E4)
                    goto decrease;
                goto wrap;
            }
            if ((x87)fabs((double)((x87)m_1D4 - m_1DC)) > (x87)m_1E4) {
                if (m_1DC > m_1D4)
                    goto increase;
                goto decrease;
            }
            goto wrap;
        }
    decrease:
        m_1D4 = m_1D4 - m_1E0;
        goto wrap;
    increase:
        m_1D4 = m_1E0 + m_1D4;
    wrap:
        if (m_1D4 > 180.0f)
            m_1D4 = m_1D4 - 180.0f - 180.0f;
        else if (-180.0f > m_1D4)
            m_1D4 = m_1D4 + 180.0f + 180.0f;
    } else {
        fwd = dir;
    }
    Vec3 axis = fwd;
    if (m_1EC == -1) {
        if (s_fightKeepAxis == 0)
            m_1F1 = axis;
        for (s32 i = 0; i < 6; i++) {
            Vec3 off;
            SlotOffset(&off, i, axis.x, axis.y, axis.z);
            slots[i].pos.x = off.x + apos.x;
            slots[i].pos.y = off.y + apos.y;
            slots[i].pos.z = off.z + apos.z;
            UpdateSlot(i, brain->agent->m_244);
        }
        m_1EC = 0;
    } else {
        Vec3 off;
        SlotOffset(&off, m_1EC, axis.x, axis.y, axis.z);
        FightSlot* s = &slots[m_1EC];
        s->pos.x = off.x + apos.x;
        s->pos.y = off.y + apos.y;
        s->pos.z = off.z + apos.z;
        UpdateSlot(m_1EC, brain->agent->m_244);
        m_1EC++;
        if (m_1EC >= 6)
            m_1EC = 0;
    }
    if (g_gamePointers->m_004 % g_fightAxisCheckFrames == 0) {
        if (IsOffAxis(axis)) {
            if (g_debugSettings->m_1F0 != 0)
                RimTrace("Resetting fight triangle g:%d\n", g_gamePointers->m_004);
            for (s32 i = 1; i < 6; i++)
                slots[i].occupant = NULL;
            m_1EC = -1;
        }
        m_1F1 = axis;
    }
    if (g_debugSettings->m_1F0 != 0) {
        u32 color = 0xFF32FF50;
        DebugDrawColor_00023ECD(1, &apos, &front, &color, 1.0f);
        DebugDraw9_00023ECD(1, 0, &front, 20.0f, 2.0f, 20.0f, 0, 0, 5.0f);
        DebugDraw9_00023ECD(1, 0, &slots[0].pos, 50.0f, 2.0f, 50.0f, 0, 0, 5.0f);
    }
    return true;
}

// Assigns the fighters around this actor to the triangle's positions: the
// actor's own opponent gets slot 0 (the triangle turns so that its slot comes
// first); occupants that stopped fighting this actor (dead, excluded, timer, not
// targeting it, position invalid) leave; the other fighters are ranked by their
// mean distance to the free positions and claim their nearest positions, a
// claim going to the fighter whose next choice is farther. Fighters left over
// wait (m_waiting); each fighter's FightAI records its slot (m_444, 6: waiting).
// "ps": this actor 0x4E000000 (brain 0x4A000000, AI 0x4C000000) and three other
// fighters 0x4E001000-0x4E003000 in the actor list (AI 0x4C00k000, FightAI
// 0x4B00k000, brain 0x4A00k000), slot occupants and claims, positions around
// (100, 0, 50).
// PON_FIXTURE ps: poke=0x4F000100:{0x4E000000|0x4E000000|0x4E000000|0x4E000000|0}
// PON_FIXTURE ps: poke=0x4E00016C:{0x4A000000|0x4A000000|0x4A000000|0} poke=0x4E000178:{0x4C000000|0x4C000000|0x4C000000|0}
// PON_FIXTURE ps: poke=0x4E0000CC:0x42C80000 poke=0x4E0000D0:0 poke=0x4E0000D4:0x42480000 poke=0x4C00041C:0x4E000000
// PON_FIXTURE ps: poke=0x4C000660:{0|0x4C001000|0x4C002000|0x4C003000} poke=0x4A0001B4:{0|0x4E001000|0x4E003000}
// PON_FIXTURE ps: poke=0x002EEC54:0x4D000000 poke=0x4D000144:{0|0|0|0x4E000000|0x4E001000}
// PON_FIXTURE ps: poke=0x4D00014C:{0x4E001000|0x4E001000|0x4E001000|0x4E002000|0|0x4E004000|0x4E004000}
// PON_FIXTURE ps: poke=0x4E001080:{0x4E002000|0x4E002000|0x4E000000} poke=0x4E002080:{0x4E003000|0} poke=0x4E003080:0 poke=0x4E000080:{0x4E003000|0}
// PON_FIXTURE ps: poke=0x4E001178:{0x4C001000|0x4C001000|0} poke=0x4E002178:0x4C002000 poke=0x4E003178:0x4C003000
// PON_FIXTURE ps: poke=0x4E00116C:0x4A001000 poke=0x4E00216C:0x4A002000 poke=0x4E00316C:0x4A003000
// PON_FIXTURE ps: poke=0x4C00141C:0x4E001000 poke=0x4C00241C:0x4E002000 poke=0x4C00341C:0x4E003000
// PON_FIXTURE ps: poke=0x4C001864:{0x4B001000|0x4B001000|0x4B001000|0} poke=0x4C002864:{0x4B002000|0x4B002000|0x4B002000|0x4B001000} poke=0x4C003864:{0x4B003000|0x4B003000|0x4B001000}
// PON_FIXTURE ps: poke=0x4C0015D4:{0|0|0|0x200} poke=0x4C0025D4:{0|0|0x400000} poke=0x4C0035D4:0
// PON_FIXTURE ps: poke=0x4C001660:{0|0|0x4C000000|0x4C002000} poke=0x4C002660:{0|0x4C000000} poke=0x4C003660:0
// PON_FIXTURE ps: poke=0x4B00139C:{0x4C000000|0x4C000000|0x4C000000|0|0x4C002000} poke=0x4B00239C:{0x4C000000|0x4C000000|0}
// PON_FIXTURE ps: poke=0x4B00339C:0x4C000000 poke=0x4B000444:{-1|0|6|2}
// PON_FIXTURE ps: poke=0x4B001444:{-1|0|6|1} poke=0x4B002444:{-1|6|2} poke=0x4B003444:{-1|3|6} poke=0x4B001450:{0|1} poke=0x4B002450:{1|2}
// PON_FIXTURE ps: poke=0x4E0013C0:{0x42C80000|0x42C80000|0|0x7FC00000} poke=0x4E0023C0:0x42C80000 poke=0x4E0033C0:{0x42C80000|0xBF800000}
// PON_FIXTURE ps: poke=0x4E0010CC:{0x43480000|0x42C80000|0x43960000} poke=0x4E0010D4:{0x43480000|0x42480000|0}
// PON_FIXTURE ps: poke=0x4E0020CC:{0x42C80000|0x43480000|0xC2C80000} poke=0x4E0020D4:{0x43160000|0xC2480000|0x42480000}
// PON_FIXTURE ps: poke=0x4E0030CC:{0|0x43160000|0x42C80000} poke=0x4E0030D4:{0x43960000|0x42480000|0xC3480000}
// PON_FIXTURE ps: poke=0x4F00011C:{0|0|0x4E001000|0x4E002000} poke=0x4F000160:{0|0|0x4E002000|0x4E003000}
// PON_FIXTURE ps: poke=0x4F0001A4:{0|0|0|0x4E003000} poke=0x4F0001E8:{0|0|0x4E001000} poke=0x4F00022C:0 poke=0x4F000270:{0|0x4E002000}
// PON_FIXTURE ps: poke=0x4F000125:{0x0100|0x0101|0x0001} poke=0x4F000169:{0x0100|0x0101} poke=0x4F0001AD:{0x0100|0x0101|0}
// PON_FIXTURE ps: poke=0x4F0001F1:{0x0100|0x0101|0} poke=0x4F000235:{0x0100|0x0101} poke=0x4F000279:{0x0100|0x0101|0}
// PON_FIXTURE ps: poke=0x4F000126:{0x43480000|0x43160000} poke=0x4F00012E:{0x42480000|0x43160000}
// PON_FIXTURE ps: poke=0x4F00016A:{0x42C80000|0x43960000} poke=0x4F000172:{0x43480000|0x42C80000}
// PON_FIXTURE ps: poke=0x4F0001AE:{0x42480000|0x42C80000} poke=0x4F0001B6:{0|0xC2C80000}
// PON_FIXTURE ps: poke=0x4F0001F2:{0x43C80000|0x42C80000} poke=0x4F0001FA:{0x42480000|0x43C80000}
// PON_FIXTURE ps: poke=0x4F000236:{0xC2C80000|0x42C80000} poke=0x4F00023E:{0x42480000|0xC2C80000}
// PON_FIXTURE ps: poke=0x4F00027A:{0x42C80000|0x43160000} poke=0x4F000282:{0xC3480000|0x42480000}
// PON_FIXTURE ps: poke=0x4F000156:{0xFFFF|0xFFFF|0x0500|0x0201} poke=0x4F00019A:{0xFFFF|0xFFFF|0x0300}
// PON_FIXTURE ps: poke=0x4F0001DE:{0xFFFF|0xFFFF|0x0100} poke=0x4F000222:{0xFFFF|0x0200}
// PON_FIXTURE ps: poke=0x4F000266:{0xFFFF|0x0005} poke=0x4F0002AA:{0xFFFF|0x0400}
// "many": a second actor list of seven fighters 0x4E004000-0x4E00A000 (more than
// the six rankings hold). The aliased FightAI (two fighters sharing 0x4B001000)
// reaches the counter reset of a waiting fighter whose slot index was just set.
// PON_FIXTURE many: poke=0x4E004080:0x4E005000 poke=0x4E004178:0x4C004000 poke=0x4E00416C:0x4A004000 poke=0x4C004864:0x4B004000 poke=0x4C0045D4:0 poke=0x4C004660:0
// PON_FIXTURE many: poke=0x4E005080:0x4E006000 poke=0x4E005178:0x4C005000 poke=0x4E00516C:0x4A005000 poke=0x4C005864:0x4B005000 poke=0x4C0055D4:0 poke=0x4C005660:0
// PON_FIXTURE many: poke=0x4E006080:0x4E007000 poke=0x4E006178:0x4C006000 poke=0x4E00616C:0x4A006000 poke=0x4C006864:0x4B006000 poke=0x4C0065D4:0 poke=0x4C006660:0
// PON_FIXTURE many: poke=0x4E007080:0x4E008000 poke=0x4E007178:0x4C007000 poke=0x4E00716C:0x4A007000 poke=0x4C007864:0x4B007000 poke=0x4C0075D4:0 poke=0x4C007660:0
// PON_FIXTURE many: poke=0x4E008080:0x4E009000 poke=0x4E008178:0x4C008000 poke=0x4E00816C:0x4A008000 poke=0x4C008864:0x4B008000 poke=0x4C0085D4:0 poke=0x4C008660:0
// PON_FIXTURE many: poke=0x4E009080:0x4E00A000 poke=0x4E009178:0x4C009000 poke=0x4E00916C:0x4A009000 poke=0x4C009864:0x4B009000 poke=0x4C0095D4:0 poke=0x4C009660:0
// PON_FIXTURE many: poke=0x4E00A080:0x00000000 poke=0x4E00A178:0x4C00A000 poke=0x4E00A16C:0x4A00A000 poke=0x4C00A864:0x4B00A000 poke=0x4C00A5D4:0 poke=0x4C00A660:0
// After CompactSlots an empty slot 0 means every slot is empty, and a waiting
// fighter's m_444 is 6 (set for every unplaced ranking; only occupants get other
// values), so the refill never sees m_444 == 0: 0x0005F70B-0x0005F70E cannot run.
// PON_TEST: conv=thiscall ret=void use=ps use=many seeds=1536 dead=0x0005F70B-0x0005F70E
// PON_TEST: execute=0x000AF083,0x0005A4D7,0x0005A4BB,0x0005A260,0x0005A0C3,0x0005965D,0x00023E46,0x001F91A8
// PON_TEST: stub=0x00083751:{1|1|1|1|0|2}
PON_FUNC(0x0005F0B2) void FightCom::PlaceSlots() {
    m_1CC = 0;
    if (m_actor == NULL)
        return;
    FightBrain* brain = m_actor->m_brain;
    FightActorAI* ai = m_actor->ai;
    if (brain == NULL || ai == NULL)
        return;
    FightSlotRanking ranks[6];
    memset(ranks, 0, sizeof(ranks));
    Clear(4);

    // The actor's own opponent (when it fights back) takes slot 0.
    FightActorAI* oppAI = ai->m_660;
    if (oppAI == NULL) {
        FightActor* a = brain->m_1B4;
        oppAI = a != NULL ? a->ai : NULL;
    }
    if (oppAI != NULL) {
        if (oppAI->actor->m_brain->TimeReached_00083751(45) || oppAI->actor->IsPlayer_000AF083()) {
            if (oppAI->actor->IsPlayer_000AF083() ||
                (oppAI->fightAI != NULL && oppAI->fightAI->m_39C != NULL && oppAI->fightAI->m_39C->actor == m_actor)) {
                FightActor* opp = oppAI->actor;
                s32 k = FindSlot(opp);
                if (slots[0].occupant != opp) {
                    if (k != -1) {
                        RotateSlots(k, opp);
                        m_1F1.x = oppAI->actor->pos.x - m_actor->pos.x;
                        m_1F1.y = oppAI->actor->pos.y - m_actor->pos.y;
                        m_1F1.z = oppAI->actor->pos.z - m_actor->pos.z;
                        m_1F1.y = 0.0f;
                        m_1F1.Normalize_00023E46();
                    } else {
                        slots[0].occupant = opp;
                    }
                    m_1D4 = m_1DC;
                }
            }
        }
    }
    if (!m_actor->IsPlayer_000AF083()) {
        FightActor* o = slots[0].occupant;
        if (o == NULL || (o->ai->m_flags5D4 & 0x400200))
            slots[0].occupant = NULL;
    }

    // Occupants stay while they still fight this actor.
    for (s32 i = 0; i < 6; i++) {
        FightSlot* s = &slots[i];
        if (s->occupant == NULL || s->occupant->ai == NULL)
            continue;
        FightAI* f = s->occupant->ai->fightAI;
        if (f == NULL)
            continue;
        f->m_448 = f->m_444;
        bool keep = true;
        if (!s->occupant->m_brain->TimeReached_00083751(45))
            keep = false;
        FightActor* o = s->occupant;
        FightActorAI* oai = o->ai;
        if (oai->m_flags5D4 & 0x400200)
            keep = false;
        if (0.0f >= o->health)
            keep = false;
        FightActorAI* t = oai->fightAI->m_39C;
        if (t == NULL || t->actor != m_actor)
            keep = false;
        if (s->valid == 0 && i != 0)
            keep = false;
        if (!keep) {
            s->occupant = NULL;
            s->m_08 = 0;
            f->m_444 = -1;
        } else {
            f->m_444 = i;
            s->m_08 = f->m_450 == 1;
        }
    }

    // Rank the other fighters (not in a slot, targeting nobody else) by the mean
    // distance to the free positions.
    for (FightActor* a = (FightActor*)g_gamePointers->m_14C; a != NULL;) {
        FightActor* next = a->next;
        if (FindSlot(a) == -1 && a != m_actor && a->ai != NULL) {
            a->ai->fightAI->m_444 = -1;
            if (!(a->ai->m_flags5D4 & 0x400200) && a->m_brain->TimeReached_00083751(45) &&
                !(a->ai->m_flags5D4 & 0x400200)) {
                FightActorAI* t = a->ai->m_660;
                if (t == NULL || t->actor == m_actor) {
                    FightSlotRanking r;
                    RankFreeSlots(a, &r);
                    r.placed = 0;
                    r.actor = a;
                    s32 at = -1;
                    for (s32 j = 0; j < 6; j++) {
                        if (ranks[j].actor == NULL) {
                            at = j;
                            break;
                        }
                        if (ranks[j].average >= r.average) {
                            if (j < 5) {
                                for (s32 k = 4; k >= j; k--)
                                    memcpy(&ranks[k + 1], &ranks[k], sizeof(FightSlotRanking));
                            }
                            at = j;
                            break;
                        }
                    }
                    if (at != -1)
                        memcpy(&ranks[at], &r, sizeof(FightSlotRanking));
                }
            }
        }
        a = next;
    }

    // Each ranked fighter claims its nearest free position; a position already
    // claimed goes to the fighter whose next choice is farther, the other one
    // moves on to its next choice.
    for (s32 k = 0; k < 6; k++) {
        if (ranks[k].placed != 0 || ranks[k].actor == NULL)
            continue;
        if (ranks[k].e[0].index == -1) {
            ranks[k].placed = 0;
            continue;
        }
        s32 r = k;
        s32 p = 0;
        for (;;) {
            s32 index = ranks[r].e[p].index;
            if (index == -1) {
                ranks[r].placed = 0;
                break;
            }
            FightSlot* s = &slots[index];
            if (s->claim == -1) {
                s->claim = (s8)r;
                s->claimChoice = (s8)p;
                ranks[r].placed = 1;
                break;
            }
            s32 o = s->claim;
            s32 op = s->claimChoice;
            if (p == 5) {
                ranks[r].placed = 0;
                break;
            }
            if (op == 5) {
                if (ranks[r].e[p].distSq > ranks[o].e[5].distSq) {
                    ranks[r].placed = 0;
                    p++;
                    continue;
                }
                ranks[o].placed = 0;
                ranks[r].placed = 1;
                s->claim = (s8)r;
                s->claimChoice = (s8)p;
                break;
            }
            if (ranks[r].e[p + 1].distSq > ranks[o].e[op + 1].distSq) {
                ranks[o].placed = 0;
                ranks[r].placed = 1;
                s->claim = (s8)r;
                s->claimChoice = (s8)p;
                r = o;
                p = op + 1;
                continue;
            }
            p++;
        }
    }

    // Free valid positions take their claimant.
    for (s32 i = 0; i < 6; i++) {
        if (ranks[i].actor != NULL && ranks[i].placed == 0)
            ranks[i].actor->ai->fightAI->m_444 = 6;
        FightSlot* s = &slots[i];
        if (s->occupant == NULL && s->claim != -1 && s->valid != 0) {
            FightActor* a = ranks[s->claim].actor;
            if (a != NULL) {
                ranks[s->claim].placed = 1;
                s->occupant = a;
                s->claim = -1;
                s->claimChoice = -1;
                a->ai->fightAI->m_444 = i;
            }
        }
    }
    CompactSlots();

    // The fighters left over wait; every fighter counts placements in a row.
    s32 n = 0;
    for (s32 i = 0; i < 6; i++) {
        if (ranks[i].placed == 0) {
            FightActor* a = ranks[i].actor;
            m_waiting[n] = a;
            if (a != NULL) {
                FightAI* f = a->ai->fightAI;
                s32 prev = f->m_444;
                f->m_448 = prev;
                if (prev == 6)
                    f->m_44C++;
                else
                    f->m_44C = 0;
                n++;
            }
        }
        FightActor* o = slots[i].occupant;
        if (o != NULL) {
            FightAI* f = o->ai->fightAI;
            s32 prev = f->m_444;
            f->m_448 = prev;
            f->m_444 = i;
            if (prev == i)
                f->m_44C++;
            else
                f->m_44C = 0;
            m_1CC++;
        }
    }
    if (slots[0].occupant == NULL && n > 0) {
        slots[0].occupant = m_waiting[0];
        for (s32 j = 0; j < n - 1; j++)
            m_waiting[j] = m_waiting[j + 1];
        FightAI* f = slots[0].occupant->ai->fightAI;
        s32 prev = f->m_444;
        f->m_448 = prev;
        if (prev == 0)
            f->m_44C++;
        else
            f->m_44C = 0;
    }
}

// Sends the fighters to their positions: waiting fighters whose brain is in
// state 5 get the agent call 0x00097945; each occupant that may act (AI timers
// set, not busy, time since its last move, not stunned or attacking: fields
// +0x488, +0xB8, +0xBC, AI flags 0x4C00, +0x674) and whose position is valid is
// sent to the slot (EnqueueAt) unless it is inside the slot's triangle near its
// move goal; slot 0's fighter only when it is farther than 305. The fighter's
// FightAI m_450 says whether it is in place. Without an occupant in slot 0 the
// actor gives up the fight flag (player: AI flag 4; others: fight message 1).
// "df": fighters 0x4E001000 (slot 0) and 0x4E002000 (slot 1) with AI, FightAI
// (owner -> AI timers), brain (+0x315, +0x214) and agent 0x49000000; a waiting
// fighter 0x4E003000.
// PON_FIXTURE df: poke=0x4F000100:0x4E000000 poke=0x4E000178:0x4C000000 poke=0x4C0006D4:{0|0|0x48000000}
// PON_FIXTURE df: poke=0x48000060:{0|1} poke=0x4C000864:0x4B000000 poke=0x4E0000CC:0x42C80000 poke=0x4E0000D4:0x42480000
// PON_FIXTURE df: poke=0x002EEC54:0x4D000000 poke=0x4D000144:{0|0|0x4E000000|0x4E001000}
// PON_FIXTURE df: poke=0x002EF594:0x4D100000 poke=0x4D100314:{0|0|0|4} poke=0x4D1001F0:{0|1}
// PON_FIXTURE df: poke=0x4F000104:{0|0x4E003000} poke=0x4F000108:{0|0x4E003000} poke=0x4F000110:0
// PON_FIXTURE df: poke=0x4F000114:0 poke=0x4F000118:0 poke=0x4F00010C:0
// PON_FIXTURE df: poke=0x4E00316C:0x4A003000 poke=0x4A003315:{5|1|0} poke=0x4A00305C:0x49003000
// PON_FIXTURE df: poke=0x4F00011C:{0x4E001000|0x4E001000|0} poke=0x4F000160:{0x4E002000|0x4E002000|0}
// PON_FIXTURE df: poke=0x4F0001A4:0 poke=0x4F0001E8:0 poke=0x4F00022C:0 poke=0x4F000270:0
// PON_FIXTURE df: poke=0x4F000125:{0x0101|0x0101|0} poke=0x4F000169:{0x0101|0x0101|0x0100}
// PON_FIXTURE df: poke=0x4F000126:{0x43480000|0|0x43C80000} poke=0x4F00012A:0 poke=0x4F00012E:{0x42480000|0|0x43C80000}
// PON_FIXTURE df: poke=0x4F00016A:{0x42C80000|0|0x43480000} poke=0x4F00016E:0 poke=0x4F000172:{0x43160000|0|0xC2C80000}
// PON_FIXTURE df: poke=0x4F000158:{7|0x101} poke=0x4F00015C:{9|0x202}
// PON_FIXTURE df: poke=0x4F0001B4:{0x43200000|0x41200000|0x7FC00000} poke=0x4F0001B8:{0x43340000|0x40000000}
// PON_FIXTURE df: poke=0x4E001178:0x4C001000 poke=0x4E002178:0x4C002000 poke=0x4C001864:0x4B001000 poke=0x4C002864:0x4B002000
// PON_FIXTURE df: poke=0x4B001000:0x4C001000 poke=0x4B002000:0x4C002000 poke=0x4C00141C:0x4E001000 poke=0x4C00241C:0x4E002000
// PON_FIXTURE df: poke=0x4C001260:{0x3F800000|0x3F800000|0x3F800000|0} poke=0x4C001264:{0x3F800000|0x7FC00000}
// PON_FIXTURE df: poke=0x4C001268:{0x3F800000|0x3F800000|0} poke=0x4C00126C:{0x3F800000|0x3F800000|0}
// PON_FIXTURE df: poke=0x4C001270:{0x3F800000|0x3F800000|0} poke=0x4C002260:0x3F800000 poke=0x4C002264:{0x3F800000|0}
// PON_FIXTURE df: poke=0x4C002268:0x3F800000 poke=0x4C00226C:0x3F800000 poke=0x4C002270:{0x3F800000|0}
// PON_FIXTURE df: poke=0x4C0016D4:{0|0|0x48001000} poke=0x48001060:{0|1} poke=0x4C0026D4:0
// PON_FIXTURE df: poke=0x4B001490:{0x41200000|0x41200000|0x40000000|0x7FC00000} poke=0x4B002490:{0x41200000|0x40A00000}
// PON_FIXTURE df: poke=0x4B0013B0:{0|0|1} poke=0x4B0023B0:{0|1} poke=0x4B001488:{0|0|0|1} poke=0x4B002488:0
// PON_FIXTURE df: poke=0x4E0010B8:{0|0|-1|1} poke=0x4E0010BC:{0|0|1} poke=0x4E0020B8:0 poke=0x4E0020BC:{0|0|-5}
// PON_FIXTURE df: poke=0x4C0015D4:{0|0|0x400|0x4000} poke=0x4C0025D4:{0|0x800} poke=0x4C001674:{0|0|1} poke=0x4C002674:0
// PON_FIXTURE df: poke=0x4B0013A8:{0|1|2|3} poke=0x4B0023A8:{0|1|3}
// PON_FIXTURE df: poke=0x4E00116C:0x4A001000 poke=0x4E00216C:0x4A002000 poke=0x4A001315:{5|1|5|0} poke=0x4A002315:{1|5|2}
// PON_FIXTURE df: poke=0x4A00105C:0x49001000 poke=0x4A00205C:0x49002000
// PON_FIXTURE df: poke=0x4A001214:{0x43480000|0x42480000} poke=0x4A001218:0 poke=0x4A00121C:{0x42480000|0x43480000}
// PON_FIXTURE df: poke=0x4A002214:{0x42C80000|0x43C80000} poke=0x4A002218:0 poke=0x4A00221C:{0x43160000|0x42480000}
// PON_FIXTURE df: poke=0x4E0010CC:{0x43480000|0x43960000|0x42C80000} poke=0x4E0010D0:0 poke=0x4E0010D4:{0x42480000|0x43960000|0xC3480000}
// PON_FIXTURE df: poke=0x4E0020CC:{0x42C80000|0x43160000} poke=0x4E0020D0:0 poke=0x4E0020D4:{0x43160000|0x42C80000}
// PON_TEST: conv=thiscall ret=void use=df use=tri seeds=1536
// PON_TEST: execute=0x000AF083,0x000595CF,0x001F91A8,0x00059611,0x00011030,0x000597B8,0x000596CD
// PON_TEST: stub=0x000836DE:{1|1|1|0|2}
PON_FUNC(0x0005F719) void FightCom::DirectFighters() {
    if (slots[0].occupant == NULL) {
        FightAnimState* st = m_actor->ai->animState;
        if (st != NULL && st->m_60 != 0)
            return;
        if (m_actor->IsPlayer_000AF083())
            m_actor->ai->m_flags5D4 &= ~4u;
        else
            m_actor->ai->fightAI->m_fightMessages |= 1;
    }
    u32 color = 0xFFFF5032;
    Vec3 apos = m_actor->pos;
    for (s32 i = 0; i < 6; i++) {
        FightActor* w = m_waiting[i];
        if (w != NULL) {
            Vec3 wpos = w->pos;
            Vec3_Distance_00011030(&wpos, &apos);
            FightBrain* wb = w->m_brain;
            if (wb->m_315 == 5)
                wb->agent->Fn_00097945(0, 0, 0);
        }
        FightSlot* s = &slots[i];
        FightActor* o = s->occupant;
        if (o == NULL)
            continue;
        FightAI* of = o->ai->fightAI;
        of->m_444 = i;
        FightAI* f = o->ai->fightAI;
        FightActorAI* fo = f->m_owner;
        if (fo->m_260 == 0.0f || fo->m_264 == 0.0f || fo->m_268 == 0.0f || fo->m_26C == 0.0f)
            continue;
        if (g_debugSettings->m_314 != 4 && fo->m_270 == 0.0f)
            continue;
        if (fo->animState != NULL && fo->animState->m_60 != 0)
            continue;
        if (!fo->actor->IsPlayer_000AF083() && g_fightAI_2CFA54 >= f->m_490)
            continue;
        if (!f->m_owner->actor->IsPlayer_000AF083() && f->m_3B0 == 1)
            continue;
        FightActorAI* oai = o->ai;
        if (oai->fightAI->m_488 != 0 || o->m_0B0[2] > 0 || o->m_0B0[3] > 0 || (oai->m_flags5D4 & 0x4C00) ||
            oai->m_674 != 0)
            continue;
        if (i != 0 && s->valid == 0)
            continue;
        Vec3 opos = o->pos;
        f32 dist = (f32)Vec3_DistanceXZ_000595CF(&opos, &apos);
        s32 mode = o->ai->fightAI->m_3A8;
        bool free = !(mode == 2 || mode == 3);
        u8 ready = o->m_brain->Fn_000836DE();
        s8 state = o->m_brain->m_315;
        bool moving = state == 5 || state == 1;
        if (i == 0)
            of->m_450 = 1;
        if (!free || !ready || !moving)
            continue;
        f32 range = m_slotRange[i];
        u8 inTri = 1;
        u8 farFront;
        u8 inRange;
        if (i == 0 && dist >= (f32)g_fightFrontSlotRange) {
            farFront = 1;
            inRange = 0;
        } else {
            farFront = 0;
            inRange = i != 0 && range >= dist;
        }
        u8 isZero = Vec3_IsZero_00059611(&s->pos);
        if (i != 0) {
            bool nearGoal = (x87)g_fightSlotGoalRange > Vec3_Distance_00011030(&s->pos, &o->m_brain->m_214);
            inTri = PointInTriangleXZ(o->pos, s->tri[0], s->tri[1], s->tri[2]);
            if (nearGoal)
                goto inPlace;
        }
        if (isZero)
            goto inPlace;
        if (!inRange && inTri && !farFront)
            goto inPlace;
        if (g_debugSettings->m_1F0 != 0)
            DebugDrawColor_00023ECD(1, &opos, &s->pos, &color, 1.0f);
        o->m_brain->agent->m_264 = (u8)s->m_3C;
        o->m_brain->agent->m_265 = (u8)s->m_40;
        if (!Vec3_IsZero_00059611(&s->pos))
            o->m_brain->agent->EnqueueAt_00099AEB(s->pos, 5, 0);
        of->m_450 = 0;
        continue;
    inPlace:
        of->m_450 = 1;
    }
}

// ==== FightAI: script layer, messages, strategies, moves ======================================
// Clears the script layer (every field -1, no locks), names it "ScriptAI".
// PON_TEST: conv=thiscall args=bool ret=void
PON_FUNC(0x0005FBC9) void FightAI::ResetScriptMood(bool update) {
    memset(&m_scriptMood, -1, sizeof(FightMood));
    m_scriptLocks = 0;
    m_scriptMood.kind = 2;
    sprintf(m_scriptMood.name, "ScriptAI");
    m_scriptMood.id = 0xFFF1;
    if (update)
        UpdateMood(false);
}

// Per frame: advances m_48C by the frame scale; counts the hit-reaction delay
// m_458 down and, when the actor was hit (+0xB0 flag 0x400, not by damage types
// 0x36-0x38), rolls the mood's reaction chance (+0x68 with AI flag 0x800, else
// +0x89) for actor event 10 and waits 10 frames. Then fight message 1 ends the
// fight ("Interesting. %d is leaving FightAI.") and message 2 makes the AI wait
// (m_49C 3).
// PON_TEST: conv=thiscall ret=void seeds=512 use=owner poke=0x002EEC5C:0x41400000
// PON_TEST: poke=0x414002B0:{0x3C888889|0x3D888889|0x3B888889} poke=0x002EECA4:0x3C888889
// PON_TEST: poke=0x4F000558:{0|0|1|2|-3} poke=0x4E000868:{0|0x36|0x38|0x39|0x35} poke=0x4D0000B0:{0|0x400|0x400|0xFFFFFBFF}
// PON_TEST: poke=0x4E0005D4:{0|0x800} poke=0x4F000178:{0|0x32|0x64|0xFF} poke=0x4F000198:{0|0x3200|0x6400|0xFF00}
// PON_TEST: stub=0x001F9A11:{0|50|99|7|0x7FFF} poke=0x4F000540:{0|0|1|2|3|0xFFFFFFFC|0x10001}
// PON_TEST: poke=0x002EF594:0x41800000 poke=0x418002CC:{0|4} poke=0x4C000314:{0|5|0x105}
PON_FUNC(0x0005FC1E) void FightAI::HandleMessages() {
    f32 scale = g_fightViewport_002EEC5C->m_2B0 / g_fightFrameTime_002EECA4;
    if (0.5f > scale)
        scale = 0.5f;
    else if (scale > 2.0f)
        scale = 2.0f;
    m_48C = scale + m_48C;
    if (m_458 > 0) {
        m_458--;
        if (m_458 <= 0)
            m_458 = 0;
    }
    FightActorAI* ai = m_owner;
    if ((ai->lastDamageType < 0x36 || ai->lastDamageType > 0x38) && (ai->actor->m_0B0[0] & 0x400)) {
        if (m_458 == 0) {
            if (ai->m_flags5D4 & 0x800) {
                if (m_mood.m_68 > 0 && rand() % 100 <= m_mood.m_68)
                    Actor_Event_00086C6A(m_owner->actor, 10, 0);
            } else {
                if (m_mood.m_89 > 0 && rand() % 100 <= m_mood.m_89)
                    Actor_Event_00086C6A(m_owner->actor, 10, 0);
            }
            m_458 = 10;
        }
        m_owner->actor->m_0B0[0] = 0;
    }
    u32 messages = m_fightMessages;
    if (messages == 0)
        return;
    if (messages & 1) {
        if (g_debugSettings->m_2CC == 4)
            RimTrace("Interesting. %d is leaving FightAI.", m_owner->actor->id);
        FightBrain* brain = m_owner->actor->m_brain;
        if (brain->m_314 == 5)
            brain->agent->Fn_00097945(0, 0, 0);
        m_owner->m_flags5D4 &= ~4u;
        m_3B0 = 0;
        m_4B0 = 0;
        m_3B2 = 0;
        m_3B1 = 0;
        m_488 = 0;
        m_480 = 0;
        m_481 = 0;
        m_484 = 0;
        m_fightMessages = 0;
    } else if (messages & 2) {
        m_fightMessages = messages & ~2u;
        m_4B0 = 1;
        m_49C = 3;
        m_490 = 0.0f;
        m_438 = 1;
    }
}

// Removes the mood layer with mood id `id`; -1 removes all layers and resets
// the script layer. For the base mood's id (FindMoodLayer: -2) the original
// shifts from slot -1, i.e. it moves the count byte's word into m_3B4[15]
// and the bottom layer's pointer over the count byte.
// PON_TEST: conv=thiscall args={-1|-1|0x8D|7|0x42|5} ret=void use=owner,table seeds=256 execute=0x0005C9E2
// PON_TEST: poke=0x4F000104:{0x48000000|0x48000000|0x48000000|0} poke=0x4F0004F4:{0|1|2|3}
// PON_TEST: poke=0x4F0004F8:0x48000388 poke=0x4F0004FC:{0x480001C4|0} poke=0x4F000500:0x48000000
// PON_TEST: poke=0x4F000100:{0x4E000000|0x4E000000|0x4E000000|0} poke=0x4E00041C:{0x4D000000|0x4D000000|0x4D000000|0}
PON_FUNC(0x0005FE0C) void FightAI::RemoveMoodLayer(s32 id) {
    if (m_baseMood == NULL)
        return;
    if (id == -1) {
        memcpy(&m_mood, m_baseMood, sizeof(FightMood));
        for (s32 i = 0; i < 10; i++)
            m_moodStack[i] = NULL;
        m_moodCount = 0;
        if (m_owner != NULL && m_owner->actor != NULL)
            Brain_ResetMood_000857D2(m_owner->actor->m_brain);
        ResetScriptMood(true);
        return;
    }
    s32 pos = FindMoodLayer(id);
    if (m_moodCount == 0 || pos == -1)
        return;
    if (m_moodCount == 1) {
        for (s32 i = 0; i < 10; i++)
            m_moodStack[i] = NULL;
        m_moodCount = 0;
    } else {
        for (s32 i = pos + 1; i < m_moodCount; i++) {
            if (m_moodStack[i] == NULL)
                break;
            m_moodStack[i - 1] = m_moodStack[i];
        }
        m_moodCount--;
        m_moodStack[m_moodCount] = NULL;
    }
    UpdateMood(false);
}

// Picks a strategy of `type` for the actor's class: the table is scanned while
// the entries match the class (byte test, then the whole mask) and belong to
// one group; entries with a positive weight for the mood's phase (+0x6D) are
// candidates (at most 16 fit). The candidates are sorted by weight (insertion
// sort, 4-byte memcpy moves), the weights scaled to percent and one is drawn
// from the heaviest down. The "phase is out of bound" message cannot appear:
// every candidate has a positive weight, so the total is never 0
// (dead=0x6009C-0x600B7), and the last candidate is always taken (dead=0x60155).
// PON_FIXTURE strat: poke=0x002F3A18:0x47000000 poke=0x002F3A1C:{0|1|2|2|2|3|4|5|6}
// PON_FIXTURE strat: poke=0x47000010:{0x13|0x13|0x13|0x113|0x03} poke=0x47000014:{0x0F|0x0F|0x0F|0x0003|0x07}
// PON_FIXTURE strat: poke=0x47000020:{0x03020100|0x03020100|0x7F000500|0xFF0000FF} poke=0x47000024:{0x00050009|0x7FFF0003|0xFFFF0000}
// PON_FIXTURE strat: poke=0x47000038:{0x13|0x13|0x13|0x23|0x113} poke=0x4700003C:{0x0F|0x0F|0x0F|0x0003}
// PON_FIXTURE strat: poke=0x47000048:{0x04030200|0x04030200|0x01000300|0x02020200} poke=0x4700004C:{0x00010002|0x00040000|0x00020002}
// PON_FIXTURE strat: poke=0x47000060:{0x13|0x13|0x03} poke=0x47000064:{0x0F|0x0F|0x0003}
// PON_FIXTURE strat: poke=0x47000070:{0x05040300|0x02000100} poke=0x47000074:{0x00030004|0x00010001}
// PON_FIXTURE strat: poke=0x47000088:{0x13|0x13|0x113} poke=0x4700008C:{0x0F|0x0F}
// PON_FIXTURE strat: poke=0x47000098:{0x01010100|0x09090900} poke=0x4700009C:{0x00020002|0x00090009}
// PON_FIXTURE strat: poke=0x470000B0:{0x13|0x113} poke=0x470000B4:{0x0F|0x03}
// PON_FIXTURE strat: poke=0x470000C0:{0x01010100|0x09090900} poke=0x470000C4:{0x00020002|0x00090009}
// PON_FIXTURE strat: poke=0x470000D8:{0x13|0x13} poke=0x470000DC:{0x0F|0x0F}
// PON_FIXTURE strat: poke=0x470000E8:{0x04040400|0x02020200} poke=0x470000EC:{0x00030003|0x00030003}
// PON_TEST: conv=thiscall args={0xF|0xF|0xF|3} ret=bool use=owner,strat seeds=2048 dead=0x6009C-0x600B7,0x60155
// PON_TEST: poke=0x4D800044:{0x13|0x13|0x13|0x113|0x03} poke=0x4F00017C:{0|0|0|0x100|0x200|0x300|0x400|0x500}
// PON_TEST: stub=0x0005CA67:{0|0|0|0|0|-1|0x10001|5} stub=0x001F9A11:{0|1|20|33|40|49|50|60|66|66|66|67|80|98|99|0x7FFF}
PON_FUNC(0x0005FEEE) bool FightAI::PickStrategy(s32 type) {
    u32 classMask = m_owner->actor->m_class->charType;
    m_strategy = NULL;
    s32 count = 0;
    FightStrategy* candidates[16];
    memset(candidates, 0, sizeof(candidates));
    s32 phase = m_mood.m_6D;
    s32 group = -1;
    bool found = false;
    s32 total = 0;
    for (s32 i = 0; i < g_strategyCount; i++) {
        FightStrategy* st = &g_strategies[i];
        if ((u8)(classMask & st->classMask) == 0 || (classMask == st->classMask && st->type != type)) {
            if (found)
                break;
            continue;
        }
        if (classMask != st->classMask)
            continue;
        s32 g = StrategyGroup(st);
        if (g == -1) {
            if (group != -1)
                break;
            continue;
        }
        if (group == -1)
            group = g;
        else if (group != g)
            break;
        found = true;
        s32 w;
        if (phase == 0)
            w = st->weight0;
        else if (phase == 1)
            w = st->weight1;
        else if (phase == 2)
            w = st->weight2;
        else if (phase == 3)
            w = st->weight3;
        else if (phase == 4)
            w = st->weight4;
        else
            continue;
        if (w > 0)
            candidates[count++] = st;
    }
    if (count == 0)
        return false;
    struct Order {
        s16 index;
        s16 weight;
    } order[20];
    for (s32 j = 0; j < count; j++) {
        s32 w;
        if (phase == 0)
            w = candidates[j]->weight0;
        else if (phase == 1)
            w = candidates[j]->weight1;
        else if (phase == 2)
            w = candidates[j]->weight2;
        else if (phase == 3)
            w = candidates[j]->weight3;
        else if (phase == 4)
            w = candidates[j]->weight4;
        else
            break;
        total += w;
        s32 k;
        for (k = 0; k < j; k++) {
            if (order[k].weight > w)
                break;
        }
        if (k < j) {
            for (s32 m = j; m > k; m--)
                memcpy(&order[m], &order[m - 1], 4);
            order[k].index = (s16)j;
            order[k].weight = (s16)w;
        } else {
            order[j].weight = (s16)w;
            order[j].index = (s16)j;
        }
    }
    if (total == 0) {
        RimTrace("Entity ID %d is tring to pick a strategy, but his phase is out of bound (%d)\n", m_owner->actor->id,
                 phase);
        return false;
    }
    f32 scale = 100.0f / (f32)total;
    s32 r = rand() % 100;
    s32 sum = 0;
    for (s32 n = count - 1; n >= 0; n--) {
        f32 v = (f32)order[n].weight * scale;
        order[n].weight = (s16)(s32)v;
        sum += (s32)v;
        if (sum >= r || n == 0) {
            m_strategy = candidates[order[n].index];
            return true;
        }
    }
    return false;
}

// While the opponent is stunned (and no move runs) picks a strategy of type
// 0xF once (m_3AC bit 0) and starts it: the strategy's actor flags go to the
// actor (+0xA0) and its AI (+0x5E0). Returns false when one started.
// ResetMove is executed: the original keeps the flags in EDX across that call.
// PON_TEST: conv=thiscall ret=bool seeds=256 use=owner execute=0x0005E234
// PON_TEST: poke=0x4F00049C:0x4E800000 poke=0x4E8002B8:{0|0x3F800000|0x3F800000|0x7FC00000}
// PON_TEST: poke=0x4F0004B0:{0|0|1} poke=0x4F0004AC:{0|0|1|0xFFFFFFFE} stub=0x0005FEEE:{0|1|1}
// PON_TEST: poke=0x4F000108:0x47000000 stub=0x0005E1AC:{-1|0x800|0x10400|0x4001}
PON_FUNC(0x0006016D) bool FightAI::ChooseStrategy() {
    if (m_39C->stun > 0.0f && m_3B0 == 0) {
        if (!(m_3AC & 1) && PickStrategy(0xF)) {
            u32 flags = StrategyToActorFlags(m_strategy->events[0]);
            if (flags != 0xFFFFFFFF) {
                ResetMove();
                m_owner->actor->m_0B0[0] = 0;
                m_owner->actor->m_0B0[1] = 0;
                m_owner->actor->m_0B0[2] = 0;
                m_owner->actor->m_0B0[3] = 0;
                m_434 = 0.0f;
                m_3B0 = 1;
                m_4B1 = 1;
                if (flags == 0x800)
                    m_4B1 = 0;
                m_owner->actor->m_flagsA0 |= flags;
                m_owner->m_flags5E0 |= flags;
                m_3AC |= 1;
                return false;
            }
            m_strategy = NULL;
        }
    } else if (m_3AC & 1) {
        m_3AC &= ~1u;
    }
    return true;
}

// A random value from the mood's +0x7A to +0x78, both scaled by brain stats 9
// and 10 (not in level 5, load point 0); the sum is returned unrounded in ST0.
// PON_TEST: conv=thiscall ret=double seeds=256 use=owner poke=0x002EEC54:0x41000000
// PON_TEST: poke=0x41000120:{5|5|3} poke=0x41000124:{0|1} poke=0x4F000188:{0x00640014|0x0014000A|0x00050005|0xFFF60064}
PON_FUNC(0x00060270) x87 FightAI::RandomStatRange() {
    FightBrain* brain = m_owner->actor->m_brain;
    f32 lo = (f32)m_mood.m_7A;
    f32 loScaled = (f32)(Brain_GetStat_00021E6B(brain, 9) * lo);
    f32 hi = (f32)m_mood.m_78;
    f32 hiScaled = (f32)(Brain_GetStat_00021E6B(brain, 10) * hi);
    f32 range;
    if (g_gamePointers->level == 5 && g_gamePointers->loadpoint == 0) {
        loScaled = lo;
        range = hi - loScaled;
    } else {
        range = hiScaled - loScaled;
    }
    s32 r;
    if (range == 0.0f)
        r = 0;
    else
        r = RandomBelow((s32)range);
    return (x87)r + loScaled;
}

// Picks the next move from move sequence `sequence` (-1: the mood's +0x6C;
// only the low byte counts): draws the attack delay (m_43C, m_494) first; the
// moves are tried in order with their mood chance, strikes and grapples only
// in range (m_3B4[0] / [1]) and on the same plane (height difference within
// m_3B4[11]..m_3B4[10]); off the plane only moves 4-6, or a forced jumpstrike
// (4) / aerial killing blow (6), else the actor goes to a free triangle slot.
// Against an opponent with a fight triangle and m_444 the mood's +0x7C chance
// gives move 0. Returns true when a move was chosen (m_438).
// PON_FIXTURE seqs: poke=0x002F3A20:0x46000000 poke=0x002F3A24:{0|1|2|2}
// PON_FIXTURE seqs: poke=0x46000000:{0|1|4|0xE} poke=0x46000004:{1|0|5|0xE|2} poke=0x46000008:{0|1|6|7}
// PON_FIXTURE seqs: poke=0x4600000C:{0|1|4|0xE} poke=0x46000010:{1|0|2|8} poke=0x46000014:{0|1|10|12}
// PON_FIXTURE seqs: poke=0x46000018:{0|1|4} poke=0x4600001C:{1|0|0xE} poke=0x46000020:{1|5}
// PON_FIXTURE seqs: poke=0x46000024:{0|1|4} poke=0x46000028:{1|0|0xE} poke=0x4600002C:{1|6}
// PON_TEST: conv=thiscall args={-1|-1|0|1|2|0x101|-2} ret=bool seeds=4096 use=owner,react
// PON_TEST: use=seqs stub=0x0005CB37:{1|1|1|0}
// PON_TEST: poke=0x4F0004B0:{0|0|0|1} poke=0x4F0004B1:{0|0|0x0100|0x0001} poke=0x4E00026C:{0|0x3F800000}
// PON_TEST: poke=0x4F000584:{0|0|0|1} poke=0x4B000084:{0|0|0x08000000|0x10000000} poke=0x4B00008C:{0|0|0x10000000}
// PON_TEST: poke=0x4F0005A4:{2|2|2|0} poke=0x4F00017C:{0|1|2|0xFF} poke=0x4F000544:{0|0|1}
// PON_TEST: poke=0x4D8000D0:{0|0x42C80000|0xC2C80000|0xC2C80000|0x43960000|0x42480000|0xC1F00000} poke=0x4D0000D0:0 poke=0x418002B4:{0|1}
// PON_TEST: poke=0x4F000198:{0x0A0A0A0A|0x64646464|0} poke=0x4F00019C:{0x0A0A0A0A|0x64646464|0}
// PON_TEST: poke=0x4F0001A0:{0x0A0A0A0A|0x64646464|0} poke=0x4F00018C:{0x0A0A0A0A|0x64646464|0}
// PON_TEST: poke=0x4F000190:{0x0A0A0A0A|0x64646464|0} poke=0x4F000194:{0x0A0A0A0A|0x64646464|0}
// PON_TEST: poke=0x4F0004DC:{0x42480000|0x42480000|0x7FC00000} poke=0x4F0004E0:{0xC1F00000|0xC1F00000|0x7FC00000}
// PON_TEST: poke=0x4F0004B4:{0x43990000|0x447A0000|0} poke=0x4F0004B8:{0x43660000|0x447A0000|0} stub=0x0005E5ED:{-1|1}
// PON_TEST: execute=0x0005CAC8,0x0005CB94
PON_FUNC(0x00060325) bool FightAI::DecideMove(s32 sequence) {
    m_438 = -1;
    x87 delay = RandomStatRange();
    m_43C = (f32)delay;
    m_494 = (f32)delay;
    m_4A0 = 0;
    m_owner->m_1F4 = 0;
    if (m_3B0 != 0)
        return false;
    if (m_3B1 != 0) {
        if (m_owner->m_26C == 0.0f)
            return true;
        m_3B1 = 0;
    }
    if (m_484 != 0)
        return false;
    m_4B1 = 0;
    bool canMove = true;
    if (g_debugSettings->m_314 != 4) {
        FightActorAI* ai = m_owner;
        if (ai != NULL && ai->actor != NULL && ai->actor->m_brain != NULL) {
            FightAgent* agent = ai->actor->m_brain->agent;
            if ((agent->m_08C | agent->m_084) & 0x08000000)
                return false;
        }
        FightAgent* agent = ai->actor->m_brain->agent;
        canMove = !((agent->m_08C | agent->m_084) & 0x10000000);
    }
    if (m_4A4 == 0 || !CheckOpponentMessage20())
        return false;
    s8 index = (s8)(sequence == -1 ? m_mood.m_6C : sequence);
    if (index < 0 || index >= g_moveSequenceCount)
        return false;
    FightMoveSequence* seq = &g_moveSequences[index];
    if (seq == NULL)
        return false;
    FightActor* opponent = m_39C->actor;
    FightActor* self = m_owner->actor;
    f32 dy = opponent->pos.y - self->pos.y;
    f32 dist = (f32)Vec3_Distance_00011030(&self->pos, &opponent->pos);
    bool opponentFlag800 = (m_39C->m_flags5D4 >> 11) & 1;
    bool offPlane = dy > m_3B4[10] || m_3B4[11] > dy;
    if (dist >= g_fightMaxMoveDistance_2CFA7C) {
        if (g_debugSettings->m_314 == 4)
            m_43C = 0.0f;
        return false;
    }
    if (canMove) {
        if (m_39C->actor->fightCom != NULL && m_444 != 0 && m_mood.m_82 == 0) {
            s32 r = rand() % 100;
            s8 chance = m_mood.m_7C;
            if (chance > 0 && chance >= r) {
                m_49C = 6;
                m_438 = 0;
                m_490 = 0.0f;
                return true;
            }
        } else {
            for (s32 i = 0; i < 6; i++) {
                s32 move = seq->moves[i];
                s32 chance = MoveMoodChance(move);
                if (chance == 0)
                    continue;
                if (offPlane && !opponentFlag800 && !IsMoveKind4To6(move))
                    continue;
                if (move == 1) {
                    if (dist >= m_3B4[1] || offPlane)
                        continue;
                } else if (move == 0) {
                    if (dist >= m_3B4[0] || offPlane)
                        continue;
                } else if (move == 0xE) {
                    if (g_debugSettings->m_314 == 4)
                        continue;
                    move = 10;
                }
                s32 r = rand() % 100;
                if (chance >= r) {
                    if (g_debugSettings->m_2B4 != 0)
                        RimTrace("Actor %d decided to do move %d\n", m_owner->actor->id, move);
                    m_49C = 5;
                    m_438 = move;
                    m_490 = 0.0f;
                    return true;
                }
            }
            if (offPlane && !opponentFlag800) {
                if (m_mood.m_8F > 0 && dy > 0.0f) {
                    if (g_debugSettings->m_2B4 != 0)
                        RimTrace("Actor %d forced to do a jumpstrike because enemy is not on same plane\n",
                                 m_owner->actor->id);
                    m_49C = 5;
                    m_438 = 4;
                    m_490 = 0.0f;
                    return true;
                }
                if (m_mood.m_92 > 0) {
                    if (g_debugSettings->m_2B4 != 0)
                        RimTrace("Actor %d forced to do an aerial killing blow because enemy is not on same plane\n",
                                 m_owner->actor->id);
                    m_49C = 5;
                    m_438 = 6;
                    m_490 = 0.0f;
                    return true;
                }
                GoToFreeSlot();
            }
        }
    }
    if (g_debugSettings->m_2B4 != 0)
        RimTrace("Actor %d couldn't pick a move\n", m_owner->actor->id);
    m_438 = -1;
    return false;
}

// Lets the damage adaptation (AdaptToDamage) wear off: each value above 0
// loses its mood byte * 0.001 per call and stops at 0.
#define FIGHTAI_DECAY(i, rate)                                     \
    if (m_damageAdapt[i] > 0.0f) {                                 \
        f32 v = m_damageAdapt[i] - (f32)(rate) * 0.001f;          \
        m_damageAdapt[i] = v;                                      \
        if (0.0f >= v)                                             \
            m_damageAdapt[i] = 0.0f;                               \
    }
// PON_FIXTURE decay: poke=0x4F000568:{0|0x42C80000|0x3A83126F|0x3C000000|0x7FC00000} poke=0x4F00056C:{0|0x42C80000|0x3A83126F|0x3C000000}
// PON_FIXTURE decay: poke=0x4F000570:{0|0x42C80000|0x3A83126F|0x3C000000} poke=0x4F000574:{0|0x42C80000|0x3A83126F|0xBF800000}
// PON_FIXTURE decay: poke=0x4F000578:{0|0x42C80000|0x3A83126F|0x3C000000} poke=0x4F00057C:{0|0x42C80000|0x3A83126F|0x3C000000}
// PON_TEST: conv=thiscall ret=void seeds=256 use=decay
// PON_TEST: poke=0x4F0001AC:{0|0x05FF6432|0x7F810101|0x01010101|0x64646464}
// PON_TEST: poke=0x4F0001B0:{0|0x05FF6432|0x7F810101|0x80000101|0x01010101|0x64646464}
// PON_TEST: poke=0x4F0001B4:{0|0x05FF6432|0x7F810101|0x80000101|0x00010001|0x00640064}
// PON_TEST: poke=0x4F00055C:{0|0x42C80000|0x3A83126F|0x3C000000|0x7FC00000} poke=0x4F000560:{0|0x42C80000|0x3A83126F|0x3C000000}
// PON_TEST: poke=0x4F000564:{0|0x42C80000|0x3A83126F|0x3C000000}
PON_FUNC(0x00060739) void FightAI::DecayDamageAdapt() {
    FIGHTAI_DECAY(0, m_mood.m_9E)
    FIGHTAI_DECAY(1, m_mood.m_9D)
    FIGHTAI_DECAY(2, m_mood.m_9F)
    FIGHTAI_DECAY(3, m_mood.m_A1)
    FIGHTAI_DECAY(4, m_mood.m_A0)
    FIGHTAI_DECAY(5, m_mood.m_A2)
    FIGHTAI_DECAY(6, m_mood.m_A3)
    FIGHTAI_DECAY(7, m_mood.m_A4)
    FIGHTAI_DECAY(8, m_mood.m_A6)
}
#undef FIGHTAI_DECAY

// Whether the AI may fight this frame; first adds the frame scale (viewport
// +0x2B0 / 0x002EECA4, clamped to 0.5-2) to m_490. Not for the player's actor,
// dead (health <= 0) or busy AIs, nor in level type 4 while RIM flags 0x203000
// are set; the player's actor with flag 0x40000 also loses AI flag 4.
// PON_TEST: conv=thiscall ret=bool seeds=1024 use=owner poke=0x4F000104:{0x48000000|0x48000000|0x48000000|0x48000000|0}
// PON_TEST: poke=0x4F000100:{0x4E000000|0x4E000000|0x4E000000|0x4E000000|0} poke=0x002EEC5C:0x41400000
// PON_TEST: poke=0x414002B0:{0x3C888889|0x3D888889|0x3B888889|0x7FC00000} poke=0x002EECA4:{0x3C888889|0x3C888889|0}
// PON_TEST: poke=0x4F000590:{0|0x41000000|0x7FC00000} poke=0x002EF594:0x41800000 poke=0x41800314:{0|0|4|4}
// PON_TEST: poke=0x002EEC54:0x41000000 poke=0x4100044C:{0|0|0x1000|0x200000} poke=0x41000144:{0|0x4D000000|0x4D000000}
// PON_TEST: poke=0x4D0000A0:{0|0x40000} poke=0x4E00041C:{0x4D000000|0x4D000000|0x4D000000|0}
// PON_TEST: poke=0x4D00016C:{0x4C000000|0x4C000000|0x4C000000|0} poke=0x4B00031C:{0|0|1} poke=0x4B000008:{0|0|0xC00000|0x400000}
// PON_TEST: poke=0x4E0005D4:{0|0|0|0x200|0x400004|4} poke=0x4D0003C0:{0x42C80000|0x42C80000|0x42C80000|0|0x7FC00000|0xBF800000}
// PON_TEST: poke=0x4E000268:{0|0|0x3F800000|0x7FC00000} poke=0x4E000260:{0|0x3F800000|0x7FC00000}
PON_FUNC(0x00060932) bool FightAI::CanFight() {
    if (m_baseMood == NULL)
        return false;
    FightActorAI* ai = m_owner;
    if (ai == NULL)
        return false;
    f32 scale = g_fightViewport_002EEC5C->m_2B0 / g_fightFrameTime_002EECA4;
    if (0.5f > scale)
        scale = 0.5f;
    else if (scale > 2.0f)
        scale = 2.0f;
    m_490 += scale;
    s32 levelType = g_debugSettings->m_314;
    if (levelType == 4 && (g_gamePointers->rimFlags & 0x203000))
        return false;
    FightActor* actor = ai->actor;
    FightActor* player = (FightActor*)g_gamePointers->playerActor;
    if (actor == player && (actor->m_flagsA0 & 0x40000)) {
        ai->m_flags5D4 &= ~4u;
        return false;
    }
    if (actor == NULL || actor->m_brain == NULL || actor == player)
        return false;
    FightAgent* agent = actor->m_brain->agent;
    if (agent->m_31C != 0)
        return false;
    if (ai->m_flags5D4 & 0x400200)
        return false;
    if (0.0f >= actor->health)
        return false;
    if (levelType != 4)
        return !(agent->m_00A & 0xC0);
    if (ai->m_268 != 0.0f)
        return true;
    return ai->m_260 != 0.0f;
}

// Runs the picked strategy (m_3B0 set): each call raises the strategy's next
// actor event (m_4B1 counts the steps; -1 ends the strategy). The strategy is
// dropped when the opponent is gone, out of reach (600, or for strike / grapple
// events m_3B4[4] / m_3B4[1] + 65 and the same plane), its +0x264 timer is 0,
// the AI has flags 0x800400, or (while the actor's +0xB0 / +0xB4 are not
// positive) after g_strategyTimeout_2CFA28 frame time. Without m_3B0 only a
// pending grapple (m_3AC bit 2) is finished. ResetMove is executed: the
// original keeps a pointer in EDX across that call.
// PON_TEST: conv=thiscall ret=bool seeds=4096 use=owner,react execute=0x0005E234,0x0005E6AE,0x0005DF94
// PON_TEST: poke=0x4F0004B0:{0|1|1|1|1} poke=0x4F0005B1:{0|0|0|0|1|2|3|4|5|6|7|8|9|10} poke=0x4E80026C:{0|0x3F800000|0x3F800000}
// PON_TEST: poke=0x4F0004AC:{0|2|3|0x12|0x22|0x13} poke=0x4E0005D4:{0|0|0|0x400} poke=0x4E800264:{0x3F800000|0x3F800000|0}
// PON_TEST: poke=0x4F000108:{0x47000000|0x47000000|0x47000000|0} poke=0x47000014:{0x0B000000|0x12000000|0x24000000|0xFF000000}
// PON_TEST: poke=0x47000018:{0x2125FF0B|0x12210B24|0x0BFF2112} poke=0x4700001C:{0x12FF0B21|0xFF250B12}
// PON_TEST: poke=0x47000020:{0xFF|0x0B|0x12} poke=0x4D0000B0:{0|1|1|-1} poke=0x4D0000B4:{0|0|1}
// PON_TEST: poke=0x4F000534:{0|0x42700000|0x42C80000|0x7FC00000} poke=0x002EEC5C:0x41400000 poke=0x414002B0:{0x3F800000|0x42700000}
// PON_TEST: poke=0x4E000268:{0|0|0x3F800000} poke=0x4E000260:{0x3F800000|0} poke=0x4E000264:{0x3F800000|0}
// PON_TEST: poke=0x4E00026C:{0x3F800000|0} poke=0x4E000270:{0x3F800000|0}
// PON_TEST: poke=0x4D8000D0:{0|0x42C80000|0xC2C80000} poke=0x4D0000D0:0 poke=0x4F0004DC:0x42480000 poke=0x4F0004E0:0xC1F00000
// PON_TEST: poke=0x4F0004B8:{0x43660000|0|0x447A0000} poke=0x4F0004C4:{0x43A00000|0|0x447A0000}
PON_FUNC(0x00060A3C) bool FightAI::RunStrategy() {
    u32 aiFlags = m_owner->m_flags5D4;
    if (m_3B0 == 0) {
        if (g_debugSettings->m_314 == 4)
            return false;
        FightActorAI* ai = m_owner;
        if (!(ai->actor->m_0B0[0] > 0) && !(ai->actor->m_0B0[1] > 0))
            return false;
        if (!(m_3AC & 2) || ai->m_268 != 0.0f)
            return false;
        m_3AC &= ~2u;
        f32 dist = (f32)Vec3_Distance_00011030(&ai->actor->pos, &m_39C->actor->pos);
        FightActor* self = m_owner->actor;
        f32 dy = m_39C->actor->pos.y - self->pos.y;
        bool offPlane = dy > m_3B4[10] || m_3B4[11] > dy;
        if (dist >= m_3B4[1] + g_strategyGrappleReach_2CFA4C || offPlane) {
            self->m_0B0[0] = 0;
            m_owner->actor->m_0B0[1] = 0;
            m_owner->actor->m_0B0[2] = 0;
            m_owner->actor->m_0B0[3] = 0;
            ResetMove();
            m_strategy = NULL;
            return false;
        }
        if (m_3AC & 0x10) {
            Actor_Event_00086C6A(self, 0x24, 0);
            m_3AC &= ~0x10u;
        } else if (m_3AC & 0x20) {
            Actor_Event_00086C6A(self, 0x25, 0);
            m_3AC &= ~0x20u;
        } else {
            Actor_Event_00086C6A(self, 0x12, 0);
        }
        return true;
    }
    m_438 = -1;
    if (g_debugSettings->m_314 != 4 && IsIdle26C(m_39C)) {
        s8 saved = m_481;
        ResetMove();
        m_3AC &= ~1u;
        m_481 = saved;
        m_strategy = NULL;
        m_owner->actor->m_0B0[0] = 0;
        m_owner->actor->m_0B0[1] = 0;
        m_owner->actor->m_0B0[2] = 0;
        m_owner->actor->m_0B0[3] = 0;
    }
    f32 dist = (f32)Vec3_Distance_00011030(&m_owner->actor->pos, &m_39C->actor->pos);
    FightActorAI* opponent = m_39C;
    FightActorAI* ai = m_owner;
    FightActor* self = ai->actor;
    f32 dy = opponent->actor->pos.y - self->pos.y;
    if (opponent == NULL || (aiFlags & 0x800400) || m_strategy == NULL || dist >= g_fightMaxMoveDistance_2CFA7C ||
        opponent->m_264 == 0.0f) {
        ResetMove();
        m_3AC &= ~1u;
        m_strategy = NULL;
        return false;
    }
    if (!(self->m_0B0[0] > 0) && !(self->m_0B0[1] > 0)) {
        if (!IsBusy(1))
            m_434 = g_fightViewport_002EEC5C->m_2B0 + m_434;
        if (m_434 >= (f32)g_strategyTimeout_2CFA28) {
            m_434 = 0.0f;
            ResetMove();
            m_strategy = NULL;
        }
        return true;
    }
    u8 step = m_4B1;
    s32 event = 0;
    m_434 = 0.0f;
    if (step < 10)
        event = m_strategy->events[step];
    if (g_debugSettings->m_314 != 4 && (m_3AC & 2) && ai->m_268 == 0.0f) {
        u32 flags = m_3AC & ~2u;
        m_3AC = flags;
        if (step == 0) {
            if (flags & 1) {
                Actor_Event_00086C6A(ai->actor, event, 0);
                m_4B1++;
                return true;
            }
            if (dist >= m_3B4[1] + g_strategyGrappleReach_2CFA4C) {
                ResetMove();
                m_strategy = NULL;
                return false;
            }
            if (flags & 0x10) {
                Actor_Event_00086C6A(ai->actor, 0x24, 0);
                m_3AC &= ~0x10u;
            } else if (flags & 0x20) {
                Actor_Event_00086C6A(ai->actor, 0x25, 0);
                m_3AC &= ~0x20u;
            } else {
                Actor_Event_00086C6A(ai->actor, 0x12, 0);
            }
            return true;
        }
    }
    bool offPlane = dy > m_3B4[10] || m_3B4[11] > dy;
    if (event == 0xB || event == 0x21) {
        if (dist >= m_3B4[4] || offPlane) {
            ResetMove();
            m_strategy = NULL;
            return true;
        }
    } else if (event == 0x12 || event == 0x24 || event == 0x25) {
        if (dist >= m_3B4[1] + g_strategyGrappleReach_2CFA4C || offPlane) {
            ResetMove();
            m_strategy = NULL;
            return true;
        }
    }
    if (event != -1) {
        Actor_Event_00086C6A(ai->actor, event, 0);
    } else {
        ai->actor->m_0B0[0] = 0;
        m_owner->actor->m_0B0[1] = 0;
        m_strategy = NULL;
    }
    m_4B1++;
    return true;
}

// Fight message 8 starts the fight ("WOO-HOO - %d is entering FightAI"):
// unless m_4AC (or, in level type 4, gamepointers +0x5B8 is 1 or 4) a
// strategy of type 7 is picked and its move started; message 0x10 picks a
// strategy of type 0xE (move kind 0xC, no move number). Returns false when a
// move started. The move kind / chance helpers are executed: the original
// keeps the strategy in EDX across those calls.
// PON_TEST: conv=thiscall ret=bool seeds=512 use=owner execute=0x0005E13A,0x0005CAC8
// PON_TEST: poke=0x4F000540:{0|8|0x10|0x18|0xFFFFFFFF} poke=0x002EF594:0x41800000 poke=0x418002CC:{0|4}
// PON_TEST: poke=0x41800314:{0|0|4} poke=0x002EEC54:0x41000000 poke=0x410005B8:{0|1|4} poke=0x4F0005AC:{0|0|1}
// PON_TEST: stub=0x0005FEEE:{0|1|1} poke=0x4F000108:0x47000000 poke=0x47000014:{0x0B000000|0x22000000|0x0C000000|0x01000000}
// PON_TEST: poke=0x4F00018C:{0|0x0101|0xFF00|0x0100} poke=0x4F000194:{0|0x01000000|0xFF000000} poke=0x4F00019C:{0|0x01000000}
PON_FUNC(0x00060F2C) bool FightAI::EnterFight() {
    if (m_fightMessages & 8) {
        if (g_debugSettings->m_2CC == 4)
            RimTrace("WOO-HOO - %d is entering FightAI. Let the ass kicking commence.\n", m_owner->actor->id);
        m_fightMessages &= ~8u;
        if (g_debugSettings->m_314 == 4) {
            s32 v = g_gamePointers->m_5B8;
            if (v == 1 || v == 4)
                return true;
        }
        if (m_4AC == 0 && PickStrategy(7)) {
            FightStrategy* strategy = m_strategy;
            s32 kind = StrategyToMoveKind(strategy->events[0]);
            if (kind != -1) {
                if (MoveMoodChance(kind) <= 0) {
                    m_strategy = NULL;
                    return true;
                }
                m_49C = 1;
                m_490 = 0.0f;
                m_438 = kind;
                m_434 = 0.0f;
                m_3B0 = 1;
                m_4B1 = 1;
                u32 flags = StrategyToActorFlags(strategy->events[0]);
                m_owner->actor->m_flagsA0 |= flags;
                m_owner->m_flags5E0 |= flags;
                return false;
            }
            m_strategy = NULL;
        }
    }
    u32 messages = m_fightMessages;
    if (!(messages & 0x10))
        return true;
    m_fightMessages = messages & ~0x10u;
    if (!PickStrategy(0xE))
        return true;
    s32 kind = StrategyToMoveKind(m_strategy->events[0]);
    if (kind == -1 || MoveMoodChance(kind) <= 0) {
        m_strategy = NULL;
        return true;
    }
    m_49C = 0xC;
    m_490 = 0.0f;
    m_434 = 0.0f;
    m_3B0 = 1;
    m_4B1 = 0;
    return false;
}

// Whether the AI may start an attack now: every fighter on the opponent's
// fight triangle can act, the AI has no flags 0x4800 (outside level type 4),
// the opponent is not busy (Fn_0005E6D0 / Fn_0005E740 / +0x26C timer / flag
// 0x4000 / flag 0x400 unstunned) and the path to it is clear (nav test, else
// 0x00083602) and not blocked (0x0006D63C). Otherwise the attack delay m_43C
// is raised to at least 800, or with the opponent's triangle (and no m_444)
// every second failure sends the AI to a free slot. IsIdle26C is executed:
// the original keeps m_39C in EDX across that call.
// PON_FIXTURE rivals: poke=0x4D8004A8:{0x4C400000|0x4C400000|0} poke=0x4C40001C:{0|0x4C600000}
// PON_FIXTURE rivals: poke=0x4C400060:{0|0x4C600000} poke=0x4C4000A4:0 poke=0x4C4000E8:0 poke=0x4C40012C:0
// PON_FIXTURE rivals: poke=0x4C400170:0 poke=0x4C4001B4:0 poke=0x4C600178:0x4C700000 poke=0x4C700864:0x4C800100
// PON_FIXTURE rivals: poke=0x4C800100:0x4C700000 poke=0x4C700260:{0x3F800000|0x3F800000|0} poke=0x4C700264:0x3F800000
// PON_FIXTURE rivals: poke=0x4C700268:0x3F800000 poke=0x4C70026C:0x3F800000 poke=0x4C700270:{0x3F800000|0}
// PON_FIXTURE rivals: poke=0x4C7006D4:0 poke=0x4C70041C:0x4C600000 poke=0x4C800590:{0x41000000|0} poke=0x4C8004B0:{0|1}
// PON_TEST: conv=thiscall ret=bool seeds=2048 use=owner,react,rivals execute=0x0005E6AE
// PON_TEST: stub=0x0005E6D0:{0|0|0|1} stub=0x0005E740:{0|0|0|1} poke=0x4E0005D4:{0|0|0|0x800}
// PON_TEST: poke=0x4E80026C:{0x3F800000|0x3F800000|0x3F800000|0} poke=0x4E8005D4:{0|0|0x4000|0x400|0x800}
// PON_TEST: poke=0x4E8002B8:{0|0x3F800000} poke=0x4E80041C:{0x4D800000|0x4D800000|0x4D800000|0}
// PON_TEST: poke=0x4B000244:{0|0x4BC00000} stub=0x000A1DDB:{0|1} stub=0x00083602:{0|1} stub=0x0006D63C:{0|0|1}
// PON_TEST: poke=0x4F000544:{0|0|1} poke=0x4F0005A0:{0|1|5} poke=0x4F00053C:{0|0x44480000|0x447A0000|0x7FC00000}
PON_FUNC(0x000610A6) bool FightAI::MayAttack() {
    if (m_39C->actor->fightCom != NULL) {
        for (s32 i = 0; i < 6; i++) {
            FightActor* occupant = m_39C->actor->fightCom->slots[i].occupant;
            if (occupant == NULL)
                continue;
            FightAI* other = occupant->ai->fightAI;
            FightActorAI* ai = other->m_owner;
            if (ai->m_260 == 0.0f || ai->m_264 == 0.0f || ai->m_268 == 0.0f || ai->m_26C == 0.0f)
                return false;
            if (g_debugSettings->m_314 != 4 && ai->m_270 == 0.0f)
                return false;
            if (ai->animState != NULL && ai->animState->m_60 != 0)
                return false;
            if (!ai->actor->IsPlayer_000AF083() && g_fightAI_2CFA54 >= other->m_490)
                return false;
            if (!other->m_owner->actor->IsPlayer_000AF083() && other->m_3B0 == 1)
                return false;
        }
    }
    if (g_debugSettings->m_314 != 4 && (m_owner->m_flags5D4 & 0x4800))
        return false;
    FightActorAI* opponent = m_39C;
    if (!Fn_0005E6D0(opponent) && !Fn_0005E740(opponent)) {
        FightActorAI* o = m_39C;
        if (!IsIdle26C(o) && !(o->m_flags5D4 & 0x4000) && !((o->m_flags5D4 & 0x400) && o->stun == 0.0f)) {
            FightActor* target = o->actor;
            if (target == NULL)
                return false;
            FightActor* self = m_owner->actor;
            if (self == NULL || self->m_brain == NULL)
                return false;
            FightAgent* agent = self->m_brain->agent;
            bool clear;
            if (agent->m_244 != NULL &&
                agent->m_244->TestPath_000A1DDB(&self->pos, &target->pos, agent->m_25C, -1) == 0) {
                clear = true;
            } else {
                clear = Actor_CanReach_00083602(m_owner->actor, m_39C->actor, 5, 0);
                if (!clear)
                    goto noPath;
            }
            if (m_owner->Fn_0006D63C(m_39C, 0))
                clear = false;
            if (clear)
                return true;
        noPath:
            if (m_39C->actor->fightCom != NULL && m_444 == 0) {
                m_4A0++;
                if ((f32)m_4A0 >= g_slotRetries_2CFA48) {
                    GoToFreeSlot();
                    m_4A0 = 0;
                }
                return false;
            }
            goto delay;
        }
    }
    if (m_39C->actor->fightCom != NULL && m_444 == 0)
        return false;
delay:
    if (g_minAttackDelay_2CFA5C >= m_43C)
        m_43C = g_minAttackDelay_2CFA5C;
    return false;
}

// ==== fight triangle update ==================================================================
// Per update: while another fighter targets this actor, rebuilds the triangle
// (0x0005E940), every fifth frame re-places and ranks the slots, and counts the
// slots' waits down; otherwise forgets every slot (and the player's 0x4 AI flag).
// "upd": the actor 0x4E000000 (frame counter, AI 0x4C000000 with flags).
// PON_FIXTURE upd: poke=0x4F000100:0x4E000000 poke=0x4E000094:{0|5|7|-5|10} poke=0x4E000178:0x4C000000
// PON_FIXTURE upd: poke=0x4C0005D4:{0|4|0xFFFFFFFF|0x10} poke=0x002EEC54:0x4D000000 poke=0x4D000144:{0x4E000000|0}
// PON_FIXTURE upd: poke=0x002EF594:0x4D100000 poke=0x4D100314:{0|0|0|4}
// PON_FIXTURE upd: poke=0x4F000120:{0|0x3F800000|0x3F000000|0x7FC00000|0xBF800000} poke=0x4F000164:{0|0x41200000|0x80000000}
// PON_FIXTURE upd: poke=0x4F0001A8:{0|0x3F800000} poke=0x4F0001EC:{0|0x40000000} poke=0x4F000230:{0x3F800001|0} poke=0x4F000274:{0|0x7F800000}
// PON_TEST: conv=thiscall ret=void use=upd seeds=256 execute=0x000AF083 stub=0x00059D1C:{0|1|1|2}
PON_FUNC(0x00061373) void FightCom::Update() {
    if (g_debugSettings->m_314 == 4)
        return;
    if (!IsTargetOfOthers()) {
        if (m_actor->IsPlayer_000AF083() && (m_actor->ai->m_flags5D4 & 4))
            m_actor->ai->m_flags5D4 &= ~4u;
        m_1EC = -1;
        m_1CC = 0;
        memset(slots, 0, sizeof(slots));
        memset(m_waiting, 0, sizeof(m_waiting));
        return;
    }
    Rebuild();
    if (m_actor->m_094 % 5 == 0) {
        PlaceSlots();
        DirectFighters();
    }
    for (s32 i = 0; i < 6; i++) {
        if (slots[i].wait > 0.0f)
            slots[i].wait = slots[i].wait - 1.0f;
    }
}

// ==== FightAI: construction, mood layers, moves, update, creator =============================
// Constructor: no mood layers, the script layer reset, base mood `moodType`
// (the default when -1).
// PON_TEST: conv=thiscall args={-1|0x8D|7},ptr ret=ptr poke=0x002EEC54:0x41000000
// PON_TEST: poke=0x41000120:{12|12|3} poke=0x41000124:{2|2|1}
PON_FUNC(0x00061435) FightAI::FightAI(s32 moodType, FightActorAI* owner) {
    m_owner = owner;
    m_moodType = moodType;
    m_3B0 = 0;
    m_4B0 = 0;
    m_3B2 = 0;
    m_3B1 = 0;
    m_newMood = NULL;
    m_baseMood = NULL;
    m_39C = NULL;
    m_strategy = NULL;
    m_3A8 = 0;
    m_4A4 = 2;
    m_3AC = 0;
    for (s32 i = 0; i < 16; i++)
        m_3B4[i] = 250.0f;
    m_3B4[0] = g_fightAI3B4_0;
    m_3B4[4] = g_fightAI3B4_4;
    m_3B4[1] = g_fightAI3B4_1;
    m_3B4[2] = g_fightAI3B4_2;
    m_3B4[10] = g_fightAI3B4_10;
    m_3B4[11] = g_fightAI3B4_11;
    if (g_gamePointers->level == 12 && g_gamePointers->loadpoint == 2) {
        m_3B4[0] = 700.0f;
        m_3B4[1] = 700.0f;
        m_3B4[10] = 300.0f;
        m_3B4[11] = -300.0f;
    }
    memset(&m_mood, 0, sizeof(FightMood));
    memset(&m_moodCount, 0, 0x50);      // 0x3F4-0x443: mood layers up to the fight messages
    memset(m_damageAdapt, 0, 0x48);     // 0x45C-0x4A3
    memset(&m_444, 0, 0x18);            // 0x444-0x45B
    memset(&m_4B1, 0, 1);
    m_438 = -1;
    m_498 = -1;
    m_434 = 0.0f;
    ResetScriptMood(false);
    SetBaseMood(true);
}

// Adds mood `id` from the table as the top mood layer (a layer it already is
// moves to the top). A base mood replaces the base instead: the layers are
// removed and, with `setHealth`, the actor's health is set to its HpMax. The
// original passes the mood's id to IsBaseMood, which takes a table index.
// PON_TEST: conv=thiscall args={0x8D|7|0x42|5|9},bool ret=void use=owner,table seeds=256
// PON_TEST: execute=0x0005C9E2,0x0005CA20,0x0005C20D
// PON_TEST: poke=0x4F000104:{0x48000000|0x48000000|0x48000000|0} poke=0x4F0004F4:{0|1|2|3|10}
// PON_TEST: poke=0x4F0004F8:0x48000388 poke=0x4F0004FC:0x480001C4 poke=0x4F000500:0x48000000
PON_FUNC(0x000615C2) void FightAI::AddMoodLayer(s32 id, bool setHealth) {
    if (m_baseMood == NULL)
        return;
    if (m_moodCount == 10) {
        RimTrace("Reached max nr of moods for character\n");
        return;
    }
    s32 pos = FindMoodLayer(id);
    if (pos >= 0) {
        RimTrace("MOOD: assigning mood %d to actor EntityID %d that was already assigned. Bumping it to the top...\n",
                 id, m_owner->actor->id);
        if (pos == m_moodCount - 1)
            return;
        m_newMood = m_moodStack[pos];
        for (s32 i = pos; i < m_moodCount - 1; i++)
            m_moodStack[i] = m_moodStack[i + 1];
        m_moodStack[m_moodCount - 1] = m_newMood;
    } else {
        m_newMood = FindMood(id, &id);
        if (m_newMood != NULL) {
            if (IsBaseMood(m_newMood->id)) {
                m_moodCount = 0;
                m_baseMood = &g_moodTable[id];
                RimTrace("MOOD: assigning a BASE mood (%d) to %s (ID: %d). Not invalid, but is it really what you "
                         "wanted to do?\n",
                         m_baseMood->id, m_owner->actor->m_class->name, m_owner->actor->id);
                RemoveMoodLayer(-1);
                UpdateMood(true);
                if (setHealth)
                    m_owner->actor->health = (f32)m_mood.hpMax;
                return;
            }
            m_moodStack[m_moodCount] = m_newMood;
            m_moodCount++;
        }
    }
    UpdateMood(true);
}

// Performs move `move` (0 strike, 1 grapple, 2 killing blow, 4 jumpstrike,
// 5 aerial grapple, 6 aerial killing blow, 10-14 evade) by setting the actor
// (+0xA0) and AI (+0x5E0) move flags; strikes and grapples need range
// (m_3B4[0] / [1]) unless m_3B2, the jumpstrike m_3B4[4]. Without a target
// (AI +0x660, or brain +0x1B4 for non-players) fight message 1 ends the fight.
// A pick of strategy `move` happens first when none runs. The second argument
// is not used. The harness counts three argument words for the evade message
// (its push analysis is misled by the `push 4; pop edi` before the shared
// tail); RimTrace reads only the id, so the third word is masked.
// PON_TEST: conv=thiscall args={-1|0|1|2|3|4|5|6|10|11|12|13|14|15},int ret=void seeds=4096 use=owner,react
// PON_TEST: poke=0x4E000660:{0|0x4E800000|0x4E800000} stub=0x000AF083:{0|1} poke=0x4C0001B4:{0|0x4D800000}
// PON_TEST: poke=0x4B000084:{0|0|0x08000000} poke=0x4B00008C:{0|0x08000000|0} poke=0x4F0004B0:{0|0|1}
// PON_TEST: poke=0x4F0004B2:{0|0|1} poke=0x4F0005B0:{0|0|1} stub=0x0005FEEE:{0|1} poke=0x418002B4:{0|1}
// PON_TEST: poke=0x4F0004B4:{0x43990000|0|0x7FC00000} poke=0x4F0004B8:{0x43660000|0} poke=0x4F0004C4:{0x43A00000|0}
// PON_TEST: poke=0x4F000544:{0|1|2|3} poke=0x4E0005E8:{0|0|0x2A} poke=0x4D900044:{0x13|0x300005|0x1F|0x10|0x18}
// PON_TEST: poke=0x4D000060:{0x3F800000|0|0x80000000} poke=0x4D000068:{0|0x3F800000|0xBF800000}
// PON_TEST: poke=0x4B000244:0x4BC00000 stub=0x000A1DDB:{0|1} execute=0x00023E46,0x00019E36,0x001F91A8
// PON_TEST: argmask=0x00117227:2:0 deref=0x000A1DDB:1:12 poke=0x4D8004A8:{0x4C400000|0x4C400000|0}
// PON_TEST: poke=0x4F00053C:{0x3DCCCCCD|0x4B800001|0x44480000|0x7FC00000} poke=0x4D0000CC:{0x3DCCCCCD|0x447A0000}
// PON_TEST: poke=0x4D0000D4:{0x3F800000|0xC47A0000} poke=0x4D0000D0:{0|0x41200000}
PON_FUNC(0x00061725) void FightAI::PerformMove(s32 move, s32 unused) {
    m_owner->actor->m_flagsA0 &= 0xFFF8B7FF;
    m_owner->m_flags5E0 &= 0xFFF8B7FF;
    m_3AC &= ~2u;
    FightActorAI* ai = m_owner;
    FightActor* target = ai->m_660 != NULL ? ai->m_660->actor : NULL;
    if (target == NULL) {
        if (ai->actor->IsPlayer_000AF083() || (target = m_owner->actor->m_brain->m_1B4) == NULL) {
            m_fightMessages |= 1;
            return;
        }
    }
    f32 dist = (f32)Vec3_Distance_00011030(&m_owner->actor->pos, &target->pos);
    if (g_debugSettings->m_314 != 4) {
        FightActorAI* a = m_owner;
        if (a != NULL && a->actor != NULL && a->actor->m_brain != NULL &&
            ((a->actor->m_brain->agent->m_08C | a->actor->m_brain->agent->m_084) & 0x08000000))
            return;
    }
    if (m_3B0 == 0) {
        if (move == -1)
            return;
        if (m_3B2 == 0 && m_4B0 == 0 && PickStrategy(move)) {
            m_434 = 0.0f;
            m_3B0 = 1;
        }
    }
    if (move == -1)
        return;
    switch (move) {
    case 2:
        if (g_debugSettings->m_2B4 != 0)
            RimTrace("Actor %d successfully performs killing blow\n", m_owner->actor->id);
        m_owner->actor->m_flagsA0 |= 0x20000;
        m_owner->m_flags5E0 |= 0x20000;
        m_owner->actor->m_flagsA0 &= ~0x400u;
        m_owner->m_flags5E0 &= ~0x400u;
        m_3B1 = 1;
        break;
    case 1:
        if (dist > m_3B4[1] && m_3B2 == 0)
            break;
        if (g_debugSettings->m_2B4 != 0)
            RimTrace("Actor %d successfully performs grapple\n", m_owner->actor->id);
        m_owner->actor->m_flagsA0 |= 0x800;
        m_owner->m_flags5E0 |= 0x800;
        m_owner->actor->m_flagsA0 &= ~0x400u;
        m_owner->m_flags5E0 &= ~0x400u;
        m_3AC |= 2;
        if (m_3B2 != 0)
            Actor_Event_00086C6A(m_owner->actor, 0x12, 1);
        break;
    case 0:
        if (dist > m_3B4[0] && m_3B2 == 0)
            break;
        if (g_debugSettings->m_2B4 != 0)
            RimTrace("Actor %d successfully performs strike\n", m_owner->actor->id);
        m_owner->actor->m_flagsA0 |= 0x10000;
        Actor_Event_00086C6A(m_owner->actor, 0x29, 1);
        m_owner->m_flags5E0 |= 0x10000;
        m_owner->actor->m_flagsA0 &= ~0x400u;
        m_owner->m_flags5E0 &= ~0x400u;
        if (m_39C->actor->fightCom != NULL && (m_444 == 1 || m_444 == 2))
            m_43C = (f32)(rand() % 2000) + m_43C + 1000.0f;
        break;
    case 4:
        if (dist > m_3B4[4])
            break;
        if (g_debugSettings->m_2B4 != 0)
            RimTrace("Actor %d successfully performs jumpstrike\n", m_owner->actor->id);
        m_owner->actor->m_flagsA0 |= 0x10400;
        m_owner->m_flags5E0 |= 0x10400;
        break;
    case 5:
        if (g_debugSettings->m_2B4 != 0)
            RimTrace("Actor %d successfully performs aerial grapple\n", m_owner->actor->id);
        m_owner->actor->m_flagsA0 |= 0xC00;
        m_owner->m_flags5E0 |= 0xC00;
        break;
    case 6:
        if (g_debugSettings->m_2B4 != 0)
            RimTrace("Actor %d successfully performs aerial killing blow\n", m_owner->actor->id);
        m_owner->actor->m_flagsA0 |= 0x20400;
        m_owner->m_flags5E0 |= 0x20400;
        m_3B1 = 1;
        break;
    case 10:
    case 11:
    case 12:
    case 13:
    case 14: {
        FightActor* self = m_owner->actor;
        u32 cls = self->m_class->charType;
        if (cls == 0x300005) {
            Actor_Fn_00086CE0(self);
            break;
        }
        u32 dir = 0;
        if (m_owner->m_5E8 == 0x2A) {
            dir = 1;
        } else if (move == 10) {
            dir = (cls & 0xF) != 0 ? 4 : 1;
        } else if (move == 11) {
            dir = 4;
            if (g_debugSettings->m_314 != 4) {
                FightActor* a = m_owner->actor;
                Vec3 back;
                back.x = 0.0f - a->dir.x;
                back.y = 0.0f;
                back.z = 0.0f - a->dir.z;
                back.Normalize_00023E46();
                a = m_owner->actor;
                Vec3 to;
                to.x = back.x * 250.0f + a->pos.x;
                to.z = a->pos.z + back.z * 250.0f;
                to.y = a->pos.y + back.y * 250.0f;
                FightAgent* agent = a->m_brain->agent;
                s32 blocked = agent->m_244->TestPath_000A1DDB(&a->pos, &to, agent->m_25C, -1);
                dir = blocked != 0 ? 4 : 2;
            }
        } else if (move == 12) {
            dir = 4;
        } else if (move == 13) {
            dir = 8;
        }
        if (g_debugSettings->m_2B4 != 0)
            RimTrace("Actor %d successfully performs evade\n", m_owner->actor->id);
        if (m_3B2 != 0 && g_debugSettings->m_314 == 4)
            dir = 0;
        m_owner->actor->m_flagsA0 |= dir | 0x4000;
        m_owner->m_flags5E0 |= dir | 0x4000;
        m_fightMessages |= 0x10;
        break;
    }
    }
    g_fightAI_2F3AB8 = 0;
}

// Block combos (m_488 counts the chain): a hit while the actor's +0xB4 flag
// 0x100 is set may end the chain (mood +0x84 plus damage adaptation, against
// the player with AI flag 0x100 scaled by mood +0x6E / 100: actor event 0x28);
// the chain is reset while the opponent's FightAI can act or its +0x260 timer
// reached 85. While it runs (and the opponent's action changed) it is
// continued with a counter strike (event 0x29, "block combo chain %d executed")
// or broken off by an evade (mood +0x8A: events 0xC / 0xD); at the mood's
// length +0x71 the AI decides a move of sequence 2. Otherwise one of the
// reactions (ReactToStrike when this AI is the opponent's partner,
// TryDodge_0005CBBF, ReactToGrapple_0005CD29) is performed at once. The
// opponent's action is read before its pointers are tested for NULL (the
// first page faults on the Xbox), so the fallback id 1 cannot be reached:
// dead=0x61F99-0x61F9B.
// PON_TEST: conv=thiscall ret=bool seeds=4096 use=owner,react,rivals dead=0x61F99-0x61F9B
// PON_TEST: poke=0x4D0000B4:{0|0|0x100|0x101} poke=0x4D0000B0:{0|0|1} poke=0x4D0000BC:{0|0|0x200}
// PON_TEST: poke=0x4F000588:{0|0|1|2|2|5|5|6|7|-1|-1} poke=0x4F000180:{0x00000000|0x00000300|0x00000600|0x00000100}
// PON_TEST: poke=0x4F000194:{0|0x0A|0x64} poke=0x4F000198:{0|0x000A0000|0x00640000} poke=0x4F00057C:{0|0x41200000}
// PON_TEST: poke=0x4E800864:{0x4C800100|0x4C800100|0x4F000100} poke=0x4E800260:{0|0x3F800000|0x42AA0000|0x42C80000}
// PON_TEST: poke=0x4E8001F4:{0|1} poke=0x4E8006D4:0x4C900000 poke=0x4C900034:0x4CA00000 poke=0x4CA00000:{0x00070000|0x00010000}
// PON_TEST: poke=0x4E0001C8:{0|7} poke=0x4F0004A0:{0x4D000000|0x4D000000|0} poke=0x4E0005D4:{0|0|0x800000|0x400|0x800|0x4000}
// PON_TEST: poke=0x4E8005D4:{0|0|0x800000|0x100} poke=0x4F0004AC:{0|0|4} poke=0x4E000270:{0|0x3F800000}
// PON_TEST: poke=0x4E800668:{0|0x4E000000} poke=0x4E000684:{0|0x4E800000} stub=0x0005D00E:{0|1} stub=0x0005CBBF:{0|1}
// PON_TEST: stub=0x0005CD29:{0|0|1} stub=0x00060325:{0|1}
PON_FUNC(0x00061D03) bool FightAI::BlockCombo() {
    u32 aiFlags = m_owner->m_flags5D4;
    if (m_owner->actor->m_0B0[1] & 0x100) {
        f32 scale = 1.0f;
        if (m_39C->actor->IsPlayer_000AF083() && (m_39C->m_flags5D4 & 0x100))
            scale = (f32)m_mood.m_6E * 0.01f;
        f32 chance = ((f32)m_mood.m_84 + m_damageAdapt[8]) * scale;
        s32 r = rand() % 100;
        if (chance >= (f32)r) {
            m_488 = 0;
            m_438 = -1;
            m_3B0 = 0;
            m_3B2 = 0;
            m_4B1 = 0;
            Actor_Event_00086C6A(m_owner->actor, 0x28, 0);
            return true;
        }
        m_owner->actor->m_0B0[1] &= ~0x100;
    }
    if (m_488 != 0) {
        FightAI* other = m_39C->fightAI;
        FightActorAI* oai = other->m_owner;
        bool reset;
        if (oai->m_260 == 0.0f || oai->m_264 == 0.0f || oai->m_268 == 0.0f || oai->m_26C == 0.0f ||
            (g_debugSettings->m_314 != 4 && oai->m_270 == 0.0f) ||
            (oai->animState != NULL && oai->animState->m_60 != 0) ||
            (!oai->actor->IsPlayer_000AF083() && g_fightAI_2CFA54 >= other->m_490) ||
            (!other->m_owner->actor->IsPlayer_000AF083() && other->m_3B0 == 1))
            reset = m_39C->m_260 >= 85.0f;
        else
            reset = true;
        if (reset) {
            m_488 = 0;
            m_484 = 0;
        }
        if (m_39C->m_1F4 == 0)
            m_484 = 0;
    }
    s32 chain = m_488;
    if (chain > 0) {
        FightActorAI* ai = m_owner;
        bool evading = (ai->actor->m_0B0[3] & 0x200) != 0;
        if (!(aiFlags & 0x400) && (g_debugSettings->m_314 == 4 || !(aiFlags & 0x4800)) && chain < m_mood.m_71 &&
            m_3A0 != NULL && m_3A0->ai == ai) {
            FightActorAI* opponent = m_39C;
            if (ai->m_1C8 == opponent->animState->action->id)
                return true;
            m_484 = (opponent->animState != NULL && opponent->animState->action != NULL)
                        ? opponent->animState->action->id
                        : 1;
            FightActor* a = ai->actor;
            if (!(a->m_0B0[0] > 0) && !(a->m_0B0[1] > 0)) {
                if (opponent->m_260 != 0.0f || (opponent->m_flags5D4 & 0x800000) || !(ai->m_flags5D4 & 0x800000))
                    return true;
                ai->m_flags5E0 |= 0x10000;
                m_owner->actor->m_flagsA0 |= 0x10000;
            } else if (m_488 > 1 && g_debugSettings->m_314 != 4 && !(ai->m_flags5D4 & 0x800) && m_mood.m_8A > 0) {
                s32 r = rand() % 100;
                if (r <= m_mood.m_8A) {
                    m_438 = -1;
                    m_3B0 = 0;
                    m_3B2 = 0;
                    m_488 = 0;
                    m_4B1 = 0;
                    m_owner->actor->m_0B0[2] = 0;
                    m_owner->actor->m_0B0[3] = 0;
                    Actor_Event_00086C6A(m_owner->actor, r % 2 == 0 ? 0xC : 0xD, 0);
                    m_fightMessages |= 0x10;
                    return true;
                }
            }
            Actor_Event_00086C6A(m_owner->actor, 0x29, 0);
            m_488++;
            RimTrace("block combo chain %d executed by EntityID %d (last %d) g:%d\n", m_488, m_owner->actor->id, m_454,
                     g_gamePointers->m_004);
            m_454 = m_488;
            return true;
        }
        if (evading)
            return true;
        if (chain >= m_mood.m_71) {
            m_488 = -1;
            DecideMove(2);
            m_438 = -1;
            if (m_mood.m_71 == 6)
                m_488 = 0;
        } else {
            m_488 = 0;
        }
        ClearPending(false);
        return true;
    }
    if (chain == -1) {
        FightAI* other = m_39C->fightAI;
        FightActorAI* oai = other->m_owner;
        if (oai->m_260 != 0.0f && oai->m_264 != 0.0f && oai->m_268 != 0.0f && oai->m_26C != 0.0f &&
            (g_debugSettings->m_314 == 4 || oai->m_270 != 0.0f) &&
            (oai->animState == NULL || oai->animState->m_60 == 0) &&
            (oai->actor->IsPlayer_000AF083() || !(g_fightAI_2CFA54 >= other->m_490)) &&
            (other->m_owner->actor->IsPlayer_000AF083() || other->m_3B0 != 1))
            m_488 = 0;
    }
    if (!(m_3AC & 4) && m_owner->m_270 == 0.0f)
        m_3AC |= 4;
    bool ok = !(g_debugSettings->m_314 != 4 && (aiFlags & 0x4800));
    if ((aiFlags & 0x400) || !ok || (m_3AC & 4))
        return false;
    FightActorAI* opponent = m_39C;
    FightActorAI* ai = m_owner;
    if (!((opponent->m_668 == ai || (ai->slave != NULL && ai->slave == opponent)) && m_488 == 0 &&
          ReactToStrike_0005D00E()) &&
        !TryDodge_0005CBBF() && !ReactToGrapple_0005CD29())
        return false;
    m_3B2 = 1;
    m_3B0 = 0;
    m_48C = 0.0f;
    PerformMove(m_438, 0);
    m_3B2 = 0;
    return true;
}

// Chooses the opponent (m_39C: the AI of brain +0x1B4's actor, else of the AI
// target's actor) and the actor the opponent fights (m_3A0); a dead or busy
// (0x400200) opponent ends the fight for this AI. While the AI is short-stunned
// it may evade once (mood +0x8A, move 13). Counts the other fighters on the
// same opponent (m_4AC; their moves are reset when they are dead, busy or
// not fighting) and returns false while one of them moves or cannot act.
// PON_TEST: conv=thiscall ret=bool seeds=1024 use=owner,react
// PON_TEST: poke=0x4C0001B4:{0|0x4D800000|0x4D800000} poke=0x4E000660:{0|0x4E800000|0x4E800000} poke=0x4D800178:0x4E800000
// PON_TEST: poke=0x4E800660:{0|0x4E000000} poke=0x4D80016C:0x4C800000 poke=0x4C8001B4:{0|0x4D000000|0x4D400000}
// PON_TEST: stub=0x000AF083:{0|1} poke=0x4E8005D4:{0|0|0|0x200} poke=0x4E800260:{0|0x40200000|0x40400000}
// PON_TEST: poke=0x4E0002B4:{0|0|0x3F800000} poke=0x4F000582:{0|0|1} poke=0x4E0005D4:{0|0|0x400}
// PON_TEST: poke=0x4F000198:{0|0x000A0000|0x00640000} poke=0x4E8002B4:{0|0x3F800000} poke=0x4E8002B8:{0|0x3F800000}
// PON_TEST: poke=0x4F0004B0:{0|0|1} poke=0x4D8004A8:{0|0x4C400000}
// PON_TEST: poke=0x002EEC54:0x41000000 poke=0x4100014C:{0|0x4C600000} poke=0x4C600080:{0|0x4D000000|0x4C680000}
// PON_TEST: poke=0x4C680080:0 poke=0x4D000080:0 poke=0x4C600178:{0|0x4C700000|0x4C700000} poke=0x4C680178:{0x4C700000|0x4E000000}
// PON_TEST: poke=0x4C700864:{0|0x4C800100|0x4C800100} poke=0x4C7005D4:{4|4|0|0x200} poke=0x4C6003C0:{0x42C80000|0x42C80000|0}
// PON_TEST: poke=0x4C6803C0:0x42C80000 poke=0x4C80049C:{0x4E800000|0x4E800000|0} poke=0x4C800538:{-1|-1|0}
// PON_TEST: poke=0x4C800100:0x4C700000 poke=0x4C700260:{0x3F800000|0x3F800000|0} poke=0x4C700264:0x3F800000
// PON_TEST: poke=0x4C700268:0x3F800000 poke=0x4C70026C:0x3F800000 poke=0x4C700270:0x3F800000 poke=0x4C7006D4:{0|0x4C900000} poke=0x4C900060:{0|1}
// PON_TEST: poke=0x4C70041C:0x4C600000 poke=0x4C800590:{0x41000000|0} poke=0x4C8004B0:{0|1} stub=0x0005E6D0:{0|0|1}
// PON_TEST: stub=0x00061725:0
PON_FUNC(0x0006230E) bool FightAI::SelectOpponent() {
    FightActorAI* ai = m_owner;
    u32 flags = ai->m_flags5D4;
    m_39C = NULL;
    FightActor* target = ai->actor->m_brain->m_1B4;
    if (target == NULL)
        target = ai->m_660 != NULL ? ai->m_660->actor : NULL;
    if (target != NULL) {
        m_39C = target->ai;
        FightActorAI* opponent = m_39C;
        FightActor* fights;
        if (target->IsPlayer_000AF083())
            fights = opponent->m_660 != NULL ? opponent->m_660->actor : NULL;
        else
            fights = opponent->actor->m_brain->m_1B4;
        m_3A0 = fights;
        if (fights == NULL)
            m_3A0 = opponent->actor->m_brain->m_1B4;
        if (opponent->actor->IsPlayer_000AF083() && m_3A0 == NULL)
            m_3A0 = m_owner->actor;
        opponent = m_39C;
        if (!(opponent->m_flags5D4 & 0x400200)) {
            if (opponent->m_260 > 2.5f)
                m_owner->m_1C8 = 0;
            ai = m_owner;
            if (ai->shortStun > 0.0f) {
                if ((flags & 0x4C00) || m_482 != 0)
                    return false;
                if (m_3A0 == ai->actor && m_39C->m_260 == 0.0f) {
                    s32 r = rand() % 100;
                    if (r <= m_mood.m_8A) {
                        m_owner->shortStun = 0.0f;
                        m_49C = 0xB;
                        m_490 = 0.0f;
                        m_438 = 0xD;
                        m_3B2 = 1;
                        PerformMove(0xD, 0);
                        m_3B2 = 0;
                    }
                    m_482 = 1;
                }
                ResetMove();
                m_strategy = NULL;
                return false;
            }
            opponent = m_39C;
            m_482 = 0;
            if ((opponent->shortStun > 0.0f || opponent->stun > 0.0f) && m_3B0 == 0) {
                if (opponent->actor->fightCom != NULL)
                    m_444 = 0;
                else
                    m_43C = 0.0f;
            }
            m_4AC = 0;
            FightActor* a = (FightActor*)g_gamePointers->m_14C;
            while (a != NULL) {
                FightActorAI* aai = a->ai;
                FightActor* next = a->next;
                if (aai != NULL && aai->fightAI != NULL && aai != m_owner) {
                    FightAI* other = aai->fightAI;
                    u32 f = aai->m_flags5D4;
                    if ((f & 0x400200) || 0.0f >= a->health) {
                        other->ResetMove();
                    } else if (other->m_39C == m_39C) {
                        if (!(f & 4)) {
                            other->ResetMove();
                        } else {
                            m_4AC++;
                            FightAI* fighter = aai->fightAI;
                            if (fighter->m_438 != -1)
                                return false;
                            FightActorAI* fai = fighter->m_owner;
                            if (fai->m_260 == 0.0f || fai->m_264 == 0.0f || fai->m_268 == 0.0f || fai->m_26C == 0.0f)
                                return false;
                            if (g_debugSettings->m_314 != 4 && fai->m_270 == 0.0f)
                                return false;
                            if (fai->animState != NULL && fai->animState->m_60 != 0)
                                return false;
                            if (!fai->actor->IsPlayer_000AF083() && g_fightAI_2CFA54 >= fighter->m_490)
                                return false;
                            if (!fighter->m_owner->actor->IsPlayer_000AF083() && fighter->m_3B0 == 1)
                                return false;
                            if (Fn_0005E6D0(aai))
                                return false;
                        }
                    }
                }
                a = next;
            }
            return true;
        }
        ai = m_owner;
        m_39C = NULL;
    }
    ai->m_flags5D4 &= ~4u;
    m_438 = -1;
    m_3B0 = 0;
    m_480 = 0;
    m_481 = 0;
    m_484 = 0;
    return false;
}

// The per-frame update (not while gamepointers flag 0x10 is set, nor in level
// type 4 with RIM flag 0x10000): messages, opponent, block combos, entering
// the fight, strategies, then a move when the attack delay ran out and the AI
// may attack. CountDown428 is executed: the original calls RunStrategy with
// the ECX that CountDown428 left (it does not change it).
// PON_TEST: conv=thiscall args=int ret=void seeds=2048 use=owner,react execute=0x0005E5A2
// PON_TEST: poke=0x002EEC54:0x41000000 poke=0x41000000:{0|0|0|0x10} poke=0x4100044C:{0|0|0x10000}
// PON_TEST: stub=0x00060932:{0|1|1|1} stub=0x0006230E:{0|1|1|1} stub=0x00061D03:{0|0|0|1} stub=0x00060F2C:{0|1|1|1}
// PON_TEST: stub=0x0006016D:{0|1|1|1} stub=0x00060A3C:{0|0|0|1} stub=0x0005E27A:{0|1|1|1} stub=0x000610A6:{0|1|1}
// PON_TEST: stub=0x00060325:{0|1} stub=0x0005E45E:1 stub=0x0005FC1E:0 stub=0x0005E234:0 stub=0x00061725:0
// PON_TEST: poke=0x4E0002B8:{0|0|0|0x3F800000} poke=0x4F0005B0:{0|0|0|1} poke=0x4F00049C:{0x4E800000|0x4E800000|0}
// PON_TEST: poke=0x4D8004A8:{0|0x4C400000} poke=0x4F000544:{0|1} poke=0x4F00053C:{0|0x44480000|0x447A0000}
// PON_TEST: poke=0x4E000260:{0x3F800000|0x3F800000|0x3F800000|0} poke=0x4E000264:{0x3F800000|0x3F800000|0}
// PON_TEST: poke=0x4E000268:{0x3F800000|0x3F800000|0} poke=0x4E00026C:{0x3F800000|0x3F800000|0}
// PON_TEST: poke=0x4E000270:{0x3F800000|0x3F800000|0} poke=0x4E0006D4:{0|0|0x4C900000} poke=0x4C900060:{0|1}
// PON_TEST: poke=0x4F000590:{0x41000000|0x41000000|0} poke=0x4F0004B0:{0|0|1}
PON_FUNC(0x000626CE) void FightAI::Update(s32 mode) {
    if (g_gamePointers->m_000 & 0x10)
        return;
    if (g_debugSettings->m_314 == 4 && (g_gamePointers->rimFlags & 0x10000))
        return;
    HandleMessages();
    m_3A8 = mode;
    if (!CanFight()) {
        ResetMove();
        m_strategy = NULL;
        return;
    }
    if (!SelectOpponent()) {
        ResetMove();
        m_strategy = NULL;
        if (m_39C != NULL && m_39C->actor->fightCom != NULL && m_444 != 0 && g_minAttackDelay_2CFA5C >= m_43C)
            m_43C = g_minAttackDelay_2CFA5C;
        return;
    }
    CheckMove();
    if (m_owner->stun > 0.0f) {
        ResetMove();
        m_strategy = NULL;
        return;
    }
    if (BlockCombo() || !EnterFight() || !ChooseStrategy())
        return;
    CountDown428();
    if (RunStrategy())
        return;
    if (m_4B0 != 0) {
        m_49C = 2;
        m_490 = 0.0f;
        PerformMove(m_438, 0);
        m_4B0 = 0;
        return;
    }
    ClearPending(false);
    if (!CheckAttackDelay())
        return;
    FightActorAI* ai = m_owner;
    if (ai->m_260 == 0.0f || ai->m_264 == 0.0f || ai->m_268 == 0.0f || ai->m_26C == 0.0f)
        return;
    if (g_debugSettings->m_314 != 4 && ai->m_270 == 0.0f)
        return;
    if (ai->animState != NULL && ai->animState->m_60 != 0)
        return;
    if (!ai->actor->IsPlayer_000AF083() && g_fightAI_2CFA54 >= m_490)
        return;
    if (!m_owner->actor->IsPlayer_000AF083() && m_3B0 == 1)
        return;
    if (MayAttack() && DecideMove(-1))
        PerformMove(m_438, 0);
}

// Replaces the actor AI's FightAI by a new one ("NEWFightAI").
// PON_TEST: conv=thiscall ret=void poke=0x4F000964:{0|0x4E000000} stub=0x00046D5B:{0|0x4E100000|0x4E100000}
PON_FUNC(0x00062925) void FightActorAI::CreateFightAI() {
    if (fightAI != NULL)
        DeleteFightAI();
    SXAlloc_SetThreadHeap(0, 0);
    fightAI = new (FIGHTAI_FILE, 0x1501) FightAI(-1, this);
    SXAlloc_SetThreadHeap(-1, 1);
    DebugLabel_00023ECD(fightAI, "NEWFightAI");
}