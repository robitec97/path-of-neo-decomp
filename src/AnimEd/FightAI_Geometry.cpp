// FightAI_Geometry.cpp - the first part of Z:\M3\Code\AnimEd\FightAI.cpp
// (0x00056CDB-0x0005A931: header helpers, fight geometry and the fight
// triangle's helpers) and the fight triangle's methods that lie between the
// FightAI functions (0x0005E854-0x0005F718, 0x00061373). Written apart while
// FightAI.cpp is reconstructed; see FightTriangle.h.
//
// Float code: scalar SSE, except values returned in ST0 (CRT sqrt / sin / acos,
// vector lengths) that MSVC kept on the x87 stack, and double math; those are
// written with the x87 / double types so they round where the original rounds.
// Operand order of the SSE operations follows the original (it decides which
// NaN survives).
#include "AnimEd/FightTriangle.h"

#include <pon/crt.h>

#include "unknown/RimTrace.h"

// ---- externals -------------------------------------------------------------------------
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

// The current viewport (its +0x2B0 is this frame's time) and the platform's
// nominal frame time.
extern u8* g_fightViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_fightViewport_002EEC5C);
extern f32 g_fightFrameTime_002EECA4;
PON_REF(0x002EECA4, &g_fightFrameTime_002EECA4);

// The empty debug-draw function in its nine-argument form.
void DebugDraw9_00023ECD(int kind, int a, const Vec3* p, f32 radius, f32 b, f32 c, int d, int e, f32 size);
PON_REF(0x00023ECD, &DebugDraw9_00023ECD);
// ... and with a colour as the fourth argument.
void DebugDrawColor_00023ECD(int kind, const Vec3* a, const Vec3* b, const u32* color, f32 size);
PON_REF(0x00023ECD, &DebugDrawColor_00023ECD);

// Mat4 identity (thiscall, the fight code after this file; Camera.h calls it
// CFightingCam::InitState_00068257).
void __thiscall Mat4_SetIdentity_00068257(Mat4* m);
PON_REF(0x00068257, &Mat4_SetIdentity_00068257);

// Vector distance |a - b| (thiscall, another file), the CRT sqrt's ST0 result.
x87 __thiscall Vec3_Distance_00011030(const Vec3* a, const Vec3* b);
PON_REF(0x00011030, &Vec3_Distance_00011030);

// FightAI.cpp's tunable (5.0): a fighter AI moves only after this much time (m_490).
extern f32 g_fightAI_2CFA54;
PON_REF(0x002CFA54, &g_fightAI_2CFA54);

// ---- data --------------------------------------------------------------------------------
// Slot distances by direction (ints; FightCom::SlotOffset).
PON_DATA(0x002CFA0C) s32 g_fightSlotDistNear = 240;
PON_DATA(0x002CFA10) s32 g_fightSlotDistFar = 340;
PON_DATA(0x002CFA14) s32 g_fightSlotDistFront = 180;
PON_DATA(0x002CFA20) s32 g_fightFrontSlotRange = 305;   // FightCom::DirectFighters: slot 0 farther than this
PON_DATA(0x002CFA24) s32 g_fightSlotGoalRange = 80;      // ... a move goal nearer than this to the slot
PON_DATA(0x002CFA2C) s32 g_fightAxisCheckFrames = 30;    // FightCom::Rebuild: frames between axis checks
PON_DATA(0x002CFA30) f32 g_fightOffAxisDegrees = 35.0f;    // FightCom::IsOffAxis
PON_DATA(0x002CFA34) s32 g_fightDebugLineShorten = -40;    // FightCom::BuildSlotTriangle (debug lines)
PON_DATA(0x002CFA38) f32 g_fightSlotTriWidth = 220.0f;     // FightCom::UpdateSlot
PON_DATA(0x002CFA3C) f32 g_fightSlotTriDepth = 550.0f;
PON_DATA(0x002CFA40) f32 g_fightOuterSlotWait = 10.0f;     // frames an outer slot waits after an update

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

// ---- test fixtures ----------------------------------------------------------------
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

// This frame's time in units of the nominal frame, clamped to 0.5..2.
static inline f32 FightFrameScale() {
    f32 t = *(f32*)(g_fightViewport_002EEC5C + 0x2B0) / g_fightFrameTime_002EECA4;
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
