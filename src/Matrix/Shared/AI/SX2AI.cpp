// SX2AI.cpp - Z:\M3\Code\Matrix\Shared\AI\SX2AI.cpp (__FILE__ of the brain
// allocation in AI_CreateHeader, 0x00089B8B). Functions 0x00089B8B-0x00097863.
// See SX2AI.h and docs/findings/SX2AI.md.
//
// Bounds: the file starts with AI_CreateHeader, whose .rdata ("AI_Brain", the
// path, "aiheader") follows AIHeader.cpp's last string; it ends before the
// SX3AIEntity destructor 0x00097864, the first function of the next file
// (its .rdata starts with its own FLT_EPSILON / FLT_MAX / pi at 0x002879AC
// and the SX3AIEntity vftable; its .data with the SX3AIEntity type descriptor
// 0x002D08BC, right after this file's last initialised word 0x002D08B8).
#include "SX2AI.h"

#include <pon/crt.h>

#include "unknown/SX3Collide.h"

// ---- externals ---------------------------------------------------------------------------------

#define SX2AI_FILE "Z:\\M3\\Code\\Matrix\\Shared\\AI\\SX2AI.cpp"

// Tracked operator new (SXAlloc.cpp, 0x00046D5B). Declared non-throwing so that
// clang tests the result before the constructor, as MSVC 7.1 does.
void* operator new(unsigned int size, const char* file, int line) throw();

// Empty in this build (a debug hook: names an object).
void SX2AI_DebugName_00023ECD(void* object, const char* name);
PON_REF(0x00023ECD, &SX2AI_DebugName_00023ECD);

PON_REF(0x0009CBDB, &SX3AIOverlord::AddBrain_0009CBDB);
PON_REF(0x0009C7CC, &SX3AIGroup::PickTarget_0009C7CC);
PON_REF(0x00084528, &SX2AIHeader::GetTargetVector);
PON_REF(0x00088A14, &SX2AIHeader::SetHeadMode);

// AIHeader.cpp
void AI_ResetHeader_000857D2(SX2AIHeader* h);
PON_REF(0x000857D2, &AI_ResetHeader_000857D2);
BOOL Actor_LOSBlocked_00085879(SX2AIActor* a, SX2AIActor* b, bool atFeet);
PON_REF(0x00085879, &Actor_LOSBlocked_00085879);
void AI_LeavePath_00085D77(SX2AIPathInfo* info, SX2AIActor* actor);
PON_REF(0x00085D77, &AI_LeavePath_00085D77);
s32 AI_CorridorSlotFor_00089A78(SX2AIHeader* h, SX2AIPath* path, Vec3 target, s32 a4);
PON_REF(0x00089A78, &AI_CorridorSlotFor_00089A78);

// Header helpers of other files.
bool __thiscall Vec3_IsZero_00059611(const Vec3* v);
PON_REF(0x00059611, &Vec3_IsZero_00059611);
Vec2* AI_FlatFacing_00022DA9(Vec2* out, SX2AIActor* actor);   // the actor's facing in the XZ plane
PON_REF(0x00022DA9, &AI_FlatFacing_00022DA9);

// ---- AI_CreateHeader -------------------------------------------------------------------------

// Gives the actor its "aiheader" (unless it has one): cleared, linked both
// ways; actors whose type has flag 1 also get an "AI_Brain" (on heap 0) unless
// `noBrain`, which outside level spawning joins the overlord (faction 6 for the
// player). Then the header's timers, head tracking and defaults are set.
// PON_FIXTURE create: poke=0x002EFB00:0x00046B8A stub=0x00046B8A:{0x40400000|0x40400000|0x40400000}
// PON_FIXTURE create: poke=0x4000016C:{0|0|0|0x40100000|0} poke=0x40000144:0x40200000
// PON_FIXTURE create: poke=0x40200000:{1|1|0|1|3|0xFE} poke=0x002EEC50:{0|0|1|0}
// PON_FIXTURE create: poke=0x002EEC54:0x40300000 poke=0x40300144:{0x40000000|0|0x40000000}
// PON_FIXTURE create: poke=0x403006AC:{0|1|0|2} stub=0x00046D5B:{0x40500000|0|0x40500000}
// PON_FIXTURE create: poke=0x40000060:{0|0x3F800000|0x80000000|0x7FC00000} poke=0x40000064:{0x3F000000|0}
// PON_TEST: args=0x40000000,{0|0|1|0} ret=void seeds=128 use=create
PON_FUNC(0x00089B8B) void AI_CreateHeader(SX2AIActor* actor, bool noBrain) {
    if (actor->header != NULL)
        return;
    SX2AIHeader* h = (SX2AIHeader*)g_pfnAlloc(0x360, "aiheader");
    memset(h, 0, 0x360);
    actor->header = h;
    h->actor = actor;
    if ((actor->typeInfo->flags & 1) && !noBrain) {
        actor->m_498 = 1;
        SXAlloc_SetThreadHeap(0, 0);
        h->brain = new (SX2AI_FILE, 0x21A6) SX3AIBrain(h);
        SXAlloc_SetThreadHeap(-1, 1);
        SX2AI_DebugName_00023ECD(h->brain, "AI_Brain");
        if (!g_aiSpawning_002EEC50)
            g_aiOverlord_002FBEA8.AddBrain_0009CBDB(h->brain, actor == SX2AI_PlayerActor() ? 6 : 0, 0);
    }
    h->m_1F4 = h->m_1F8 = h->m_1FC = h->m_1E0 = h->m_358 = h->m_35C = -10000;
    h->m_B8 = 0;
    h->m_BC = 0;
    AI_ResetHeader_000857D2(h);
    SX2AIActor* a = h->actor;
    h->m_315 = 1;
    h->m_314 = 1;
    Vec3* look = &h->lookAt;
    look->x = 0.0f - a->matrix[2][0];
    look->y = 0.0f - a->matrix[2][1];
    look->z = 0.0f - a->matrix[2][2];
    look->Normalize_00023E46();
    if (g_gamePointers->nimMode != 0)
        h->SetHeadMode(5, 0, 0);
    h->m_D4 = -1;
    h->m_304 = -1;
    h->m_308 = -1;
    h->m_2E0 = 100.0f;
    h->m_2E4 = 100.0f;
    h->m_1AC = 15;
    h->m_1A8 = 15;
    h->m_2DC = 200.0f;
    h->m_188 = 0;
}

// The nearest actor of the header's list whose flags match `mask`; each
// entry's line of sight is tested once (flag 0x40), blocked ones are skipped.
// PON_FIXTURE near: poke=0x4000016C:0x40100000 poke=0x401000DC:{0|1|2|3|5|-1}
// PON_FIXTURE near: poke=0x401000E0:{0x40200000|0|0x40200000} poke=0x401000E4:{0x41|1|0x40|0xFFFF}
// PON_FIXTURE near: poke=0x401000E8:{0x40300000|0x40300000|0} poke=0x401000EC:{0x40|3|0|0x8000}
// PON_FIXTURE near: poke=0x401000F0:{0x40400000|0x40200000} poke=0x401000F4:{0x10|0x41|0x8040}
// PON_FIXTURE near: poke=0x401000F8:{0x40200000|0x40400000} poke=0x401000FC:{0x41|0x40|1}
// PON_FIXTURE near: stub=0x00085879:{0|0|1|0|1} stub=0x001132E8:f{50|1e9|20|20|1e8|nan|3.5}
// PON_TEST: args=0x40000000,{1|0x41|0x40|0xFFFF|0x10000} ret=ptr seeds=192 use=near
PON_FUNC(0x00089D66) SX2AIActor* AI_NearestListed(SX2AIActor* actor, u32 mask) {
    SX2AIHeader* h = actor->header;
    f32 best = 1e8f;
    SX2AIActor* result = NULL;
    for (s32 i = 0; i < h->entryCount; i++) {
        SX2AIHeaderEntry* e = &h->entries[i];
        u16 flags = e->flags;
        if (!(mask & flags) || e->actor == NULL)
            continue;
        if (!(flags & 0x40)) {
            e->flags = flags | 0x40;
            if (Actor_LOSBlocked_00085879(actor, e->actor, false))
                continue;
        }
        x87 d = Vec3_DistanceSq(&actor->pos, &e->actor->pos);
        f32 df = (f32)d;
        if ((x87)best > d) {
            result = e->actor;
            best = df;
        }
    }
    return result;
}

// Signed angle (degrees) between the actor's facing and the direction to
// `other`, both in the XZ plane; returned unrounded in ST0.
// PON_TEST: args=0x40000000,0x40100000 ret=double seeds=96
// PON_TEST: poke=0x400000CC:{0|0x3F800000|0xC2C80000} poke=0x400000D4:{0|0x41200000}
// PON_TEST: poke=0x401000CC:{0|0x42C80000} poke=0x401000D4:{0|0xC1200000|0x7FC00000}
PON_FUNC(0x00089E20) x87 AI_AngleToActor(SX2AIActor* actor, SX2AIActor* other) {
    Vec2 tmp;
    Vec2 d;
    d.x = other->pos.x - actor->pos.x;
    d.y = other->pos.z - actor->pos.z;
    Vec2* f = AI_FlatFacing_00022DA9(&tmp, actor);
    Vec2 facing;
    facing.x = f->x;
    facing.y = f->y;
    Vec2_Normalize(&d);
    Vec2_Normalize(&facing);
    return Vec2_SignedAngleDegrees(&d, &facing);
}

// Moves the actor into the corridor of `path`: leaves the corridor it is in
// (if listed there), links an "A2Hide" record at the head of the path's list,
// and picks a corridor slot towards its target (the target vector, a squad
// target, else a point behind the path as seen from the actor).
// PON_FIXTURE hide: poke=0x002EFB00:0x00046B8A stub=0x00046B8A:{0x40600000|0x40600000|0x40600000}
// PON_FIXTURE hide: poke=0x4010016C:0x40200000 poke=0x402002C8:{0|0x40300000|0x40300000|0x40300000}
// PON_FIXTURE hide: poke=0x40300038:0x40400000 poke=0x404000C8:{0|0x40500000|0x40500000}
// PON_FIXTURE hide: poke=0x40500000:{0x40100000|7|0x40100000} poke=0x4050000C:{0|0x40500010|0}
// PON_FIXTURE hide: poke=0x40500010:{0x40100000|0} poke=0x4050001C:0
// PON_FIXTURE hide: poke=0x40000038:0x40400000 poke=0x40000004:{0x41200000|0xC1A00000}
// PON_FIXTURE hide: poke=0x40000008:{0x3F800000|0} poke=0x4000000C:{0x42C80000|0x3DCCCCCD}
// PON_FIXTURE hide: poke=0x402001B8:{0|0|0x40700000|0} poke=0x402001B4:{0|0x40700000|0|0}
// PON_FIXTURE hide: poke=0x4020005C:{0x40800000|0|0x40800000|0x40800000} poke=0x4080009C:{0x40900000|0|0x40900000}
// PON_FIXTURE hide: stub=0x0009C7CC:{0x40A00000|0} poke=0x40A00280:0x40B00000 poke=0x40B00060:0x40100000
// PON_FIXTURE hide: stub=0x00059611:{1|0|1} stub=0x00084528:0x40C00000
// PON_TEST: args=0x40000000,0x40100000 ret=void seeds=192 use=hide
PON_FUNC(0x00089E9B) void AI_EnterCorridor(SX2AIPath* path, SX2AIActor* actor) {
    SX2AIPath* old = actor->header->path;
    if (old != NULL && old->info->HasActor(actor))
        AI_LeavePath_00085D77(old->info, actor);
    SX2AIPathLink* link = (SX2AIPathLink*)g_pfnAlloc(0x10, "A2Hide");
    SX2AIPathInfo* info = path->info;
    memset(link, 0, 0x10);
    link->slot = -1;
    link->actor = actor;
    link->next = info->links;
    info->links = link;
    actor->header->path = path;
    SX2AIHeader* h = actor->header;
    Vec3 target;
    target.x = 0.0f;
    target.y = 0.0f;
    target.z = 0.0f;
    const Vec3* src;
    Vec3 tmp;
    if (h->m_1B8 != NULL || h->m_1B4 != NULL) {
        src = h->GetTargetVector(&tmp);
    } else {
        SX3AIBrain* brain = h->brain;
        if (brain == NULL || brain->group == NULL)
            goto picked;
        SX3AIBrain* other = actor->header->brain->group->PickTarget_0009C7CC(actor->header->brain, 0, 0.0f, 0);
        if (other == NULL)
            goto picked;
        src = &other->owner->actor->pos;
    }
    target.x = src->x;
    target.y = src->y;
    target.z = src->z;
picked:
    Vec3 aim;
    if (Vec3_IsZero_00059611(&target)) {
        aim.x = path->pos.x + (path->pos.x - actor->pos.x) * 2.0f;
        aim.y = path->pos.y + (path->pos.y - actor->pos.y) * 2.0f;
        aim.z = path->pos.z + (path->pos.z - actor->pos.z) * 2.0f;
    } else {
        aim = target;
    }
    actor->header->corridorSlot = AI_CorridorSlotFor_00089A78(actor->header, path, aim, 0);
}

// ---- data -------------------------------------------------------------------------------------
// .data 0x002D0890-0x002D08B8 (after AIHeader.cpp's 0x002D088C; the next file
// starts with the SX3AIEntity type descriptor 0x002D08BC). Tunables of the
// target scoring (0x0008A059) and the aim code.
PON_DATA(0x002D0890) f32 g_aiScoreViewWeight = 20.0f;   // divided by the view angle
PON_DATA(0x002D0894) f32 g_aiScoreDistWeight = 40.0f;   // times the distance term
PON_DATA(0x002D0898) f32 g_aiScoreDirWeight = 30.0f;    // divided by the direction angle
PON_DATA(0x002D089C) f32 g_aiScoreDistBias = 2.0f;      // squared and subtracted from distance^2 / 10000
PON_DATA(0x002D08A0) f32 g_aiScoreMinAngle = 7.0f;      // angles below it count as it

// AIHeader.cpp's tunable: the steepest angle (degrees) at which the player
// locks on actors above it.
extern f32 g_ai_2D0810;
PON_REF(0x002D0810, &g_ai_2D0810);

// ---- target scoring ---------------------------------------------------------------------------

// An object the player can lock on (0x90 bytes, in the viewport's lists).
struct SX2AILockObject {
    u8 m_00[0x30];
    Vec3 pos;                   // 0x30
    u8 m_3C[4];
    Vec3 aim;                   // 0x40: the point aimed at
    u8 m_4C[4];
    u32 flags;                  // 0x50: 0x10000 lockable, 0x80 not
    u8 m_54[0x90 - 0x54];
};
PON_SIZE(SX2AILockObject, 0x90);
struct SX2AIObjectList {
    u8 m_00[0x30];
    s32 count;                  // 0x30
    u8 m_34[0x68 - 0x34];
    SX2AILockObject* objects;   // 0x68
};
// The current viewport (g_viewport), its camera blender at +0x2AC.
struct SX2AIViewport {
    u8 m_000[0x2AC];
    struct SX2AICamBlender* blender;    // 0x2AC
    u8 m_2B0[0x2E4 - 0x2B0];
    s32 listCount;              // 0x2E4
    u8 m_2E8[4];
    SX2AIObjectList* lists[1];  // 0x2EC
};
PON_OFFSET(SX2AIViewport, lists, 0x2EC);
struct SX2AIBlendState {
    u8 m_00[0x1C];
    f32 m_1C;                   // 0x1C: above 0.5 the view is reversed (hypothesis)
};
// A camera of the blender (AnimEd\Camera.cpp's CFlightCam for id 9, hypothesis).
struct SX2AICamera {
    u8 m_00[0xF1];
    u8 m_F1;                    // 0xF1
    u8 m_F2;                    // 0xF2
};
struct SX2AICamBlender {
    u8 m_00[8];
    Mat4 matrix;                // 0x08: the camera's matrix
    u8 m_48[0xA4 - 0x48];
    SX2AIBlendState* m_A4;      // 0xA4
    Vec3 camPos;                // 0xA8: the camera position (AIHeader.h, hypothesis)
    u8 m_B4[0xDC - 0xB4];
    u8 m_DC;                    // 0xDC: set while a cut camera runs (AIHeader.h, hypothesis)

    SX2AICamera* FindCamera(s32 id, bool create, f32 blend);   // 0x00054C97 (AnimEd\Camera.cpp)
};
PON_REF(0x00054C97, &SX2AICamBlender::FindCamera);
extern SX2AIViewport* g_aiViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_aiViewport_002EEC5C);

// Mat4 methods returning a Vec3 (hidden result pointer, returned in EAX).
Vec3* __thiscall Mat4_NormalizedColumn2_001120C6(const Mat4* m, Vec3* out);
PON_REF(0x001120C6, &Mat4_NormalizedColumn2_001120C6);
Vec3* __thiscall Mat4_GetTranslation_00110AB3(const Mat4* m, Vec3* out);
PON_REF(0x00110AB3, &Mat4_GetTranslation_00110AB3);
x87 Acos_00023F1D(f32 x);           // acos of the clamped value, in ST0 (radians)
PON_REF(0x00023F1D, &Acos_00023F1D);

// How well `actor` suits as a target for `from` (hypothesis: the player's
// target choice): the angle between the camera's view and the actor, the
// distance, and the angle between `dir` and the direction from `from` to the
// actor; both angles count at least g_aiScoreMinAngle, and the direction term
// is left out while the camera blender runs camera 9. Arguments 1, 2 and 5
// are not used.
// PON_FIXTURE score: poke=0x002EEC5C:0x40500000 poke=0x405002AC:0x40600000
// PON_FIXTURE score: out=0x001120C6:0@0:{0x3F800000|0|0x3F3504F3|0xBF800000} out=0x001120C6:0@4:{0|0x3F000000}
// PON_FIXTURE score: out=0x001120C6:0@8:{0|0x3F800000|0x3F3504F3|0x3DCCCCCD}
// PON_FIXTURE score: stub=0x00110AB3:0x40700000 poke=0x40700000:{0|0x41200000} poke=0x40700008:{0|0xC1200000|0x42C80000}
// PON_FIXTURE score: poke=0x401000CC:{0|0x42C80000|0x43960000} poke=0x401000D0:{0|0x41A00000} poke=0x401000D4:{0|0xC2480000|0x44FA0000}
// PON_FIXTURE score: poke=0x402000CC:{0x42C80000|0|0x40000000|0x44FA0000} poke=0x402000D0:{0|0x40400000} poke=0x402000D4:{0x42480000|0|0x3F800000}
// PON_FIXTURE score: poke=0x40300000:{0x3F800000|0|0x3F3504F3|0xBF800000} poke=0x40300004:{0|0x3F800000|0x3F3504F3}
// PON_FIXTURE score: stub=0x00023F1D:f{0|0.1|1.5707963267948966|3.14159|0.05|2.5|nan} stub=0x00054C97:{0|1|0}
// PON_TEST: args=int,int,0x40100000,0x40300000,ptr,0x40200000 ret=float seeds=192 use=score
PON_FUNC(0x0008A059) f32 AI_TargetScore(s32 unused1, s32 unused2, SX2AIActor* from, const Vec2* dir, void* unused5,
                                        SX2AIActor* actor) {
    const Mat4* cam = &g_aiViewport_002EEC5C->blender->matrix;
    Vec3 fwd;
    Mat4_NormalizedColumn2_001120C6(cam, &fwd);
    fwd.y = 0.0f;
    fwd.z = 0.0f - fwd.z;
    fwd.Normalize_00023E46();
    Vec3 tmp;
    Vec3* camPos = Mat4_GetTranslation_00110AB3(cam, &tmp);
    Vec3 to;
    to.x = actor->pos.x - camPos->x;
    to.z = actor->pos.z - camPos->z;
    to.y = 0.0f;
    to.Normalize_00023E46();
    x87 a = Acos_00023F1D(fwd.x * to.x + to.z * fwd.z + to.y * fwd.y) * (x87)57.2957763671875f;
    f32 viewAngle = (f32)a;
    if ((x87)g_aiScoreMinAngle > a)
        viewAngle = g_aiScoreMinAngle;
    f32 dx = actor->pos.x - from->pos.x;
    f32 dy = actor->pos.y - from->pos.y;
    f32 dz = actor->pos.z - from->pos.z;
    f32 d = (dy * dy + dx * dx + dz * dz) * 9.9999997e-05f - g_aiScoreDistBias * g_aiScoreDistBias;
    f32 dist = 1.0f / d;
    if (0.0f > dist)
        dist = 1.0f;
    Vec2 v;
    v.x = dx;
    v.y = dz;
    v.Normalize_00022716();
    x87 b = Acos_00023F1D(dir->y * v.y + dir->x * v.x) * (x87)57.2957763671875f;
    f32 dirAngle = (f32)b;
    if ((x87)g_aiScoreMinAngle > b)
        dirAngle = g_aiScoreMinAngle;
    if (dirAngle > 90.0f)
        dirAngle = g_aiScoreDirWeight;
    f32 score;
    if (g_aiViewport_002EEC5C->blender->FindCamera(9, false, 1.0f) != NULL)
        score = g_aiScoreDistWeight * dist;
    else
        score = g_aiScoreDirWeight / dirAngle + g_aiScoreDistWeight * dist;
    return score + g_aiScoreViewWeight / viewAngle;
}

// ---- alerting ---------------------------------------------------------------------------------

PON_REF(0x0009D177, &SX3AIOverlord::Next_0009D177);
PON_REF(0x0009C2D5, &SX3AIBrain::Hates_0009C2D5);
PON_REF(0x0009C34F, &SX3AIBrain::Knows_0009C34F);
PON_REF(0x0009C524, &SX3AIOpinions::Add_0009C524);
PON_REF(0x0009C547, &SX3AIOpinions::AddF_0009C547);
PON_REF(0x000AF083, &SX2AIActor::IsPlayer_000AF083);
PON_REF(0x00083751, &SX2AIHeader::IsRecent);
PON_REF(0x0008444F, &SX2AIHeader::GetPosition);
PON_REF(0x00087D92, &SX2AIHeader::SetTarget);
x87 Vec3_DistanceSq_00017DC0(const Vec3* a, const Vec3* b);   // header copy, in ST0
PON_REF(0x00017DC0, &Vec3_DistanceSq_00017DC0);

// Alerts the brains that hate `h`'s brain (hypothesis: a noise `h` makes):
// every living one within `range` (not blocked by bit 4, not a player unless
// the header allows it) that knows of `h` raises its opinion of `h` by
// `level` (2 less if it acted within 5 updates) and, unless blocked by bit 10
// or out of its melee reach after a recent action, targets `h` when its group
// picks `h`. If none was alerted, the nearest such brain is (opinion only, and
// targeting only if `alertNearest`), with the level of the last brain checked.
// Returns the number alerted (1 for the nearest).
// PON_FIXTURE alert: poke=0x4000005C:0x40100000 poke=0x40000060:0x40200000
// PON_FIXTURE alert: stub=0x0009D177:{0x40300000|0x40400000|0x40500000|0} stub=0x0009C2D5:{1|1|0|1|1}
// PON_FIXTURE alert: poke=0x40300280:0x40600000 poke=0x40400280:0x40700000 poke=0x40500280:0x40600000
// PON_FIXTURE alert: poke=0x40600060:0x40800000 poke=0x40700060:0x40900000 poke=0x40800178:0x40A00000
// PON_FIXTURE alert: poke=0x40900178:0x40B00000 poke=0x40A005D4:{0|0|0x200|0} poke=0x40B005D4:{0|0x200|0}
// PON_FIXTURE alert: poke=0x40300084:{0|0x10|0|0x400} poke=0x4030008C:{0|0|0x400|0x10}
// PON_FIXTURE alert: poke=0x40400084:{0|0|0x400|0x10} poke=0x4040008C:{0|0x10|0|0}
// PON_FIXTURE alert: poke=0x40500084:{0x400|0|0} poke=0x4050008C:{0|0|0x10}
// PON_FIXTURE alert: stub=0x000AF083:{0|1|0|0} poke=0x406000B1:{0|0x80} poke=0x407000B1:{0x80|0}
// PON_FIXTURE alert: stub=0x0008444F:0x40C00000 stub=0x00017DC0:f{100|2500|1e6|50.5|nan}
// PON_FIXTURE alert: stub=0x00083751:{0|1|0|1|1|0} stub=0x0009C34F:{1|1|0|1}
// PON_FIXTURE alert: poke=0x4060031C:{0x41200000|0x42C80000} poke=0x4070031C:{0x447A0000|0x40000000}
// PON_FIXTURE alert: stub=0x0009C7CC:{0x40100000|0|0x40100000}
// PON_TEST: args=0x40000000,{0x42C80000|0x42700000|0|0x4E6E6B28},{3|1|5|-2},{1|0|1} ret=int seeds=256 use=alert
PON_FUNC(0x0008A297) s32 AI_AlertEnemies(SX2AIHeader* h, f32 range, s32 level, bool alertNearest) {
    f32 rangeSq = range * range;
    f32 best = 2.73e37f;
    s32 count = 0;
    SX3AIBrain* nearest = NULL;
    s32 lv;
    SX3AIBrain* b = g_aiOverlord_002FBEA8.Next_0009D177(NULL);
    if (b == NULL)
        return count;
    do {
        if (b->owner->actor->ai->m_5D4 & 0x200)
            goto next;
        if (!b->Hates_0009C2D5(h->brain))
            goto next;
        if (AI_Blocked(b, 4))
            goto next;
        if (b->owner->actor->IsPlayer_000AF083() && !(b->owner->m_B1 & 0x80))
            goto next;
        {
            Vec3 p;
            x87 d = Vec3_DistanceSq_00017DC0(&h->actor->pos, b->owner->GetPosition(&p));
            f32 df = (f32)d;
            if ((x87)best > d) {
                best = df;
                nearest = b;
            }
            lv = level;
            if (b->owner->IsRecent(5))
                lv -= 2;
            if (lv < 1 || !(rangeSq > df) || AI_Blocked(b, 4))
                goto next;
        }
        if (!b->Knows_0009C34F(h, -1, 1000))
            goto next;
        b->opinions.Add_0009C524(h, lv / 2);
        b->opinions.AddF_0009C547(h, (s32)(((f32)lv + 0.6f) * 0.5f));
        count++;
        b->opinions.Add_0009C524(h, lv);
        if (AI_Blocked(b, 10))
            goto next;
        if (b->owner->IsRecent(30)) {
            f32 reach = b->owner->m_31C;
            if (Vec3_DistanceSq_00017DC0(&b->owner->actor->pos, &h->actor->pos) > (x87)reach * reach)
                goto next;
        }
        if (b->group->PickTarget_0009C7CC(b, 0, 0.0f, h) == h->brain)
            b->owner->SetTarget(h->actor, false);
    next:
        b = g_aiOverlord_002FBEA8.Next_0009D177(b);
    } while (b != NULL);
    if (count != 0 || nearest == NULL)
        return count;
    if (AI_Blocked(nearest, 4))
        return count;
    if (!nearest->Knows_0009C34F(h, -1, 1000))
        return count;
    nearest->opinions.Add_0009C524(h, lv / 2);
    nearest->opinions.AddF_0009C547(h, lv);
    if (!AI_Blocked(nearest, 10) && alertNearest) {
        if (nearest->owner->IsRecent(30)) {
            f32 reach = nearest->owner->m_31C;
            if (Vec3_DistanceSq_00017DC0(&nearest->owner->actor->pos, &h->actor->pos) > (x87)reach * reach)
                goto done;
        }
        if (nearest->group->PickTarget_0009C7CC(nearest, 0, 0.0f, h) == h->brain)
            nearest->owner->SetTarget(h->actor, false);
    }
done:
    count = 1;
    return count;
}

// The player object (CSX3Player, 0x002CF220), the field used here.
struct SX2AIPlayerMark {
    u8 type;                    // 1 an actor, 2 an object
    u8 m_1[3];
    void* id;                   // the actor or object
};
struct SX2AIPlayer {
    u8 m_000[0x124];
    SX2AIPlayerMark marks[15];  // 0x124: lock candidates, best first
    s32 markIndex;              // 0x19C: next candidate to try
    u8 m_1A0;                   // 0x1A0: rebuild the candidates
    u8 m_1A1;                   // 0x1A1: candidates to try
    u8 m_1A2;                   // 0x1A2
    u8 m_1A3;                   // 0x1A3: switching targets (hypothesis)
    u8 m_1A4;                   // 0x1A4: the switch direction (hypothesis)
};
PON_OFFSET(SX2AIPlayer, marks, 0x124);
PON_OFFSET(SX2AIPlayer, markIndex, 0x19C);
PON_OFFSET(SX2AIPlayer, m_1A4, 0x1A4);
extern SX2AIPlayer* g_aiPlayer_002CF220;
PON_REF(0x002CF220, &g_aiPlayer_002CF220);

// Another target score of `target` for `actor` (hypothesis: the side the
// player steers to): the angle at `actor` between `point` and `target`
// (wrapped by 180 into -180..180, the wrap of the original) and the heading
// of `target` relative to the actor's facing. While the blender runs camera 9
// with flag 0xF1 / 0xF2, targets outside -70..5 / -5..70 degrees score 0.
// Otherwise: when `target` lies on the side `left` asks for, 1 / angle (0 if
// the player's +0x1A2 is set); on the other side the angle itself (0 unless
// +0x1A2 is set). Returned unrounded in ST0.
// PON_FIXTURE side: poke=0x400000CC:{0|0x41200000|0xC2C80000} poke=0x400000D4:{0|0x42480000|0x3F800000}
// PON_FIXTURE side: poke=0x40000060:{0|0x3F800000|0xBF800000|0x3F3504F3} poke=0x40000068:{0x3F800000|0|0x3F3504F3}
// PON_FIXTURE side: poke=0x401000CC:{0x42C80000|0xC2C80000|0} poke=0x401000D4:{0x42C80000|0|0x41200000|0xC3480000}
// PON_FIXTURE side: stub=0x00023F1D:f{0.5|2.0|3.1|-4.0|nan|7.0|-1.0} stub=0x00112C99:f{10|-170|179.5|-30|200|-400|1e3}
// PON_FIXTURE side: poke=0x002EEC5C:0x40500000 poke=0x405002AC:0x40600000 poke=0x406000DC:{0|1|1|1|0}
// PON_FIXTURE side: stub=0x00054C97:{0x40700000|0|0x40700000} poke=0x407000F1:{1|0|0|1} poke=0x407000F2:{0|1|0}
// PON_FIXTURE side: poke=0x002CF220:0x40800000 poke=0x408001A2:{0|1|0|0|1}
// PON_TEST: args=0x40000000,{0|0x42C80000|0xC1200000},{0|0x41A00000},{0x42480000|0|0x7FC00000},0x40100000,{0|1|0x100|1}
// PON_TEST: ret=double seeds=256 use=side
PON_FUNC(0x0008A5D0) x87 AI_SideScore(SX2AIActor* actor, Vec3 point, SX2AIActor* target, bool left) {
    Vec3 a;
    a.x = actor->pos.x - point.x;
    a.z = actor->pos.z - point.z;
    a.y = 0.0f;
    a.Normalize_00023E46();
    Vec3 b;
    b.x = actor->pos.x - target->pos.x;
    b.z = actor->pos.z - target->pos.z;
    b.y = 0.0f;
    b.Normalize_00023E46();
    x87 ang = Acos_00023F1D(b.z * a.z + b.x * a.x + b.y * a.y) * (x87)57.2957763671875f;
    f32 cross = a.z * b.x - b.z * a.x;
    bool side = cross > 0.0f;
    f32 angle = (f32)ang;
    while (-180.0f > angle)
        angle += 180.0f;
    while (angle > 180.0f)
        angle -= 180.0f;
    Vec2 d1;
    d1.x = target->pos.x - actor->pos.x;
    d1.y = target->pos.z - actor->pos.z;
    Vec2 d2;
    d2.x = 0.0f - actor->matrix[2][0];
    d2.y = 0.0f - actor->matrix[2][2];
    f32 h1 = (f32)d1.HeadingDegrees();
    f32 diff = (f32)((x87)h1 - d2.HeadingDegrees());
    while (diff > 180.0f)
        diff -= 180.0f;
    while (-180.0f > diff)
        diff += 180.0f;
    SX2AICamBlender* blender = g_aiViewport_002EEC5C->blender;
    if (blender->m_DC != 0) {
        SX2AICamera* cam = blender->FindCamera(9, false, 1.0f);
        if (cam != NULL) {
            if (cam->m_F1 != 0) {
                if (diff > 5.0f || -70.0f > diff)
                    return 0.0f;
            } else if (cam->m_F2 != 0) {
                if (diff > 70.0f || -5.0f > diff)
                    return 0.0f;
            }
        }
    }
    if (left ? !side : side) {
        if (g_aiPlayer_002CF220->m_1A2 == 0)
            return 0.0f;
        return angle;
    }
    if (g_aiPlayer_002CF220->m_1A2 != 0)
        return 0.0f;
    return (x87)1.0 / angle;
}

// ---- weapon locks ----------------------------------------------------------------------------

SX2AIActor* Actor_Weapon_000B5077(SX2AIActor* actor);      // +0x420 unless NULL or its +0x88 has 4
PON_REF(0x000B5077, &Actor_Weapon_000B5077);
SX2AIActor* Actor_Weapon2_000B5059(SX2AIActor* actor);     // +0x41C, the same way
PON_REF(0x000B5059, &Actor_Weapon2_000B5059);
Vec3* AI_AimPoint_000866BC(Vec3* out, SX2AIActor* actor, f32 t);   // AIHeader.cpp (Vec3 result)
PON_REF(0x000866BC, &AI_AimPoint_000866BC);
struct SX2AIPlayerObject {
    u8 m_000[0xD4];
    SX2AIAimData* m_D4;         // 0x0D4
    void SetStoredData_00048467(const SX2AIAimData* data);     // SX3Player.cpp
};
PON_REF(0x00048467, &SX2AIPlayerObject::SetStoredData_00048467);

// Points the actor's weapons at `target` (`atActor`) or at the object
// `object`: each weapon's aim data gets the target and its aim point (0.75 of
// the way up an actor, the object's +0x40), and actor +0x3E0 / +0x3E4 point
// at the aim data of the first / second weapon (the first also sets actor
// +0x88 bit 0x400). A first weapon whose state has +0x12C set is used even
// when Actor_Weapon would refuse it. While the actor's +0x4C8 has bit 4 (the
// player, hypothesis) only an actor target is taken, through the player
// object's stored aim data.
// PON_FIXTURE lock: stub=0x000B5077:{0x40100000|0|0x40100000|0} stub=0x000B5059:{0x40200000|0x40200000|0}
// PON_FIXTURE lock: poke=0x40000420:{0|0x40300000|0x40300000} poke=0x4030043C:{0x40400000|0|0x40400000}
// PON_FIXTURE lock: poke=0x4040012C:{1|0|1} poke=0x400004C8:{0|4|0|0|0xFFFFFFFB}
// PON_FIXTURE lock: poke=0x401003E8:{0x40500000|0|0x40500000} poke=0x402003E8:{0x40600000|0x40600000|0}
// PON_FIXTURE lock: poke=0x403003E8:{0x40700000|0x40700000|0} stub=0x000866BC:0x40800000
// PON_FIXTURE lock: poke=0x40800000:0x3F800000 poke=0x40800004:0x40000000 poke=0x40800008:0x40400000
// PON_FIXTURE lock: poke=0x002CF220:0x40900000 poke=0x409000D4:0x40A00000
// PON_FIXTURE lock: deref=0x00048467:0@0:0x18 deref=0x00048467:0@0x6C:8
// PON_TEST: args={0x40000000|0x40000000|0x40000000|0},0x40B00000,0x40C00000,{1|0|1|0x100} ret=void seeds=192
// PON_TEST: use=lock
PON_FUNC(0x0008A845) void AI_LockWeapons(SX2AIActor* actor, SX2AIActor* target, u8* object, bool atActor) {
    SX2AIActor* w = Actor_Weapon_000B5077(actor);
    SX2AIActor* w2 = Actor_Weapon2_000B5059(actor);
    SX2AI_OPAQUE(actor);
    if (actor != NULL && actor->weapon != NULL && actor->weapon->weaponState != NULL &&
        actor->weapon->weaponState->m_12C != 0)
        w = actor->weapon;
    Vec3 tmp;
    if (actor->m_4C8 & 4) {
        if (!atActor)
            return;
        SX2AIAimData data;
        Vec3* p = AI_AimPoint_000866BC(&tmp, target, 0.75f);
        data.targetPos = *p;
        data.m_70 = NULL;
        data.object = NULL;
        data.m_6C = target;
        data.flags = 1;
        data.target = target;
        ((SX2AIPlayerObject*)g_aiPlayer_002CF220)->SetStoredData_00048467(&data);
        actor->m_3E0 = ((SX2AIPlayerObject*)g_aiPlayer_002CF220)->m_D4;
        return;
    }
    if (atActor) {
        if (w != NULL && w->aim != NULL) {
            w->aim->target = target;
            Vec3* p = AI_AimPoint_000866BC(&tmp, target, 0.75f);
            w->aim->targetPos = *p;
            actor->m_3E0 = w->aim;
            actor->m_3E0->m_6C = target;
            actor->m_3E0->m_70 = NULL;
            w->aim->object = NULL;
            actor->m_3E0->flags = 1;
            actor->m_3E0->flags &= ~2u;
            actor->m_88 |= 0x400;
        }
        if (w2 != NULL && w2->aim != NULL) {
            w2->aim->target = target;
            Vec3* p = AI_AimPoint_000866BC(&tmp, target, 0.75f);
            w2->aim->targetPos = *p;
            actor->m_3E4 = w2->aim;
            actor->m_3E4->m_6C = target;
            actor->m_3E4->m_70 = NULL;
            w2->aim->object = NULL;
            actor->m_3E4->flags = 1;
            actor->m_3E4->flags &= ~2u;
        }
        return;
    }
    if (w != NULL && w->aim != NULL) {
        w->aim->object = object;
        w->aim->targetPos = *(Vec3*)(object + 0x40);
        actor->m_3E0 = w->aim;
        actor->m_3E0->m_6C = NULL;
        actor->m_3E0->m_70 = object;
        w->aim->target = NULL;
        actor->m_3E0->flags = 2;
        actor->m_3E0->flags &= ~1u;
        actor->m_88 |= 0x400;
    }
    if (w2 != NULL && w2->aim != NULL) {
        w2->aim->object = object;
        w2->aim->targetPos = *(Vec3*)(object + 0x40);
        actor->m_3E4 = w2->aim;
        actor->m_3E4->m_6C = NULL;
        actor->m_3E4->m_70 = object;
        w2->aim->target = NULL;
        actor->m_3E4->flags = 2;
        actor->m_3E4->flags &= ~1u;
    }
}

// ---- the player's lock-on target ---------------------------------------------------------------

x87 AI_Atan2_00027528(f32 y, f32 x);        // in ST0 (radians)
PON_REF(0x00027528, &AI_Atan2_00027528);
extern "C" double sqrt(double x);           // CRT 0x001F91A8; result in ST0
x87 __thiscall AI_Vec3Length_00019E36(const Vec3* v);
PON_REF(0x00019E36, &AI_Vec3Length_00019E36);
// SX3Collide_Sweep (0x00047263) with all 13 words the callers here push.
SX3Collide* SX2AI_Sweep_00047263(Vec3* start, Vec3* end, f32 radius, s32 a4, s32 a5, s32 a6, SX3Collide* c,
                                 s32 mask, s32 mask2, s32 a10, s32 a11, s32 a12, s32 a13);
PON_REF(0x00047263, &SX2AI_Sweep_00047263);
extern s32 g_aiPlatformWord0_002EEC88;      // first word of the platform interface (a frame count, hypothesis)
PON_REF(0x002EEC88, &g_aiPlatformWord0_002EEC88);

// Set by AI_FindLockTarget: 1 when an actor was locked, 0 for an object.
PON_DATA(0x002D08A4) u8 g_aiLockedActor = 1;

struct SX2AIScored {
    void* ptr;
    f32 score;
};
// Inserts into a list sorted by descending score (15 entries).
static inline void SX2AI_InsertScored(SX2AIScored* list, void* ptr, f32 score) {
    s32 i;
    for (i = 0; i < 15; i++)
        if (score > list[i].score)
            break;
    if (i == 15)
        return;
    if (i < 14)
        for (s32 j = 14; j > i; j--)
            list[j] = list[j - 1];
    list[i].score = score;
    list[i].ptr = ptr;
}

// Lock-on target of the player's actor (hypothesis from the use of the
// player object's candidate list). Every 30th frame (or when asked by +0x1A0)
// the candidates are rebuilt: hostile visible actors scored by AI_TargetScore
// (or, while switching targets, by the side they lie on, AI_SideScore), not
// too high above, and lockable objects of the viewport's lists (by distance or
// side); actors first unless switching, then merged by score. The candidates
// are then tried three per call (objects need a clear line from 150 above
// the actor). Results: *outActor / *outObject and *outType 1 (actor) or 2
// (object), 3 when the list ran out while switching, 4 while candidates are
// left; 0 otherwise. Returns 1 only when the actor's AI adopted a target
// (its +0x660), which is returned at once.
// PON_FIXTURE lockon: poke=0x002CF220:0x40100000 poke=0x401001A4:{0|1|0|1}
// PON_FIXTURE lockon: poke=0x401001A0:{1|0x01000001|0x100|0x01000100|0x10100|0|0x10001|0x01010101|0x01000001}
// PON_FIXTURE lockon: poke=0x00002EEC88:{30|1|0|60} poke=0x40000178:0x40200000 poke=0x402005D4:{0|0x900|0x104|0x800|4}
// PON_FIXTURE lockon: poke=0x40200660:{0|0x40300000|0} poke=0x4030041C:0x40400000
// PON_FIXTURE lockon: poke=0x40000088:{0|0|0|0x10} poke=0x400000A0:{0|0x800000|0}
// PON_FIXTURE lockon: poke=0x4000016C:0x40500000 poke=0x4050005C:0x40600000
// PON_FIXTURE lockon: stub=0x000B5077:0x40700000 stub=0x000B5059:0 poke=0x40000420:{0|0x41B00000|0x41B00000}
// PON_FIXTURE lockon: poke=0x41B0043C:{0x41C00000|0} poke=0x41C0012C:{0|1|1}
// PON_FIXTURE lockon: poke=0x002EEC5C:0x40800000 poke=0x408002AC:0x40900000 poke=0x409000A4:0x40A00000
// PON_FIXTURE lockon: poke=0x40A0001C:{0|0x3F800000|0x3E000000} poke=0x409000A8:0x41200000
// PON_FIXTURE lockon: out=0x001120C6:0@0:{0x3F800000|0} out=0x001120C6:0@4:0 out=0x001120C6:0@8:{0|0xBF800000}
// PON_FIXTURE lockon: poke=0x002EEC54:0x40B00000 poke=0x40B0014C:{0x41000000|0x41000000|0}
// PON_FIXTURE lockon: poke=0x41000080:{0x41100000|0x41100000|0} poke=0x41100080:{0x41200000|0}
// PON_FIXTURE lockon: poke=0x41200080:0 poke=0x41000498:{1|1|0} poke=0x41100498:1 poke=0x41200498:1
// PON_FIXTURE lockon: poke=0x41000088:{0x40000|0|0x40010} poke=0x41100088:0x40000 poke=0x41200088:{0x44000|0x10}
// PON_FIXTURE lockon: poke=0x41000178:0x41300000 poke=0x41100178:0x41300000 poke=0x41200178:0x41300000
// PON_FIXTURE lockon: poke=0x413005D4:{0|0|0x200} poke=0x410004C8:{1|1|0x11} poke=0x411004C8:1 poke=0x412004C8:{1|0}
// PON_FIXTURE lockon: stub=0x000AF083:{0|0|0|1|0} poke=0x41000144:0x41400000 poke=0x41100144:0x41500000
// PON_FIXTURE lockon: poke=0x41200144:0x41400000 poke=0x4140002C:0xB7 poke=0x4150002C:{3|0xB7}
// PON_FIXTURE lockon: poke=0x410000D0:{0|0x43C80000} poke=0x411000D0:{0x43960000|0} poke=0x412000D0:0x42C80000
// PON_FIXTURE lockon: poke=0x410000CC:{0x42C80000|0} poke=0x411000CC:{0x44160000|0x3F800000} poke=0x411000D4:{0|0x43480000}
// PON_FIXTURE lockon: stub=0x0027528:f{0.5|1.4|0.1} stub=0x001F91A8:f{100|0|500|10}
// PON_FIXTURE lockon: stub=0x00113E24:f{1|-1|0.5|0|-0.25} stub=0x0009C2D5:{1|1|0|1}
// PON_FIXTURE lockon: stub=0x0008A059:f{5|0|2.5|-1|0.5|9|-3} stub=0x0008A5D0:f{0|3|-2|8}
// PON_FIXTURE lockon: poke=0x400003E0:{0x41600000|0x41600000|0x41600000|0} poke=0x41600000:{1|2|3}
// PON_FIXTURE lockon: poke=0x41600004:{0x41700000|0x41900000} poke=0x41600008:{0x41200000|0x41100000}
// PON_FIXTURE lockon: poke=0x408002E4:{1|2|0} poke=0x408002EC:0x41800000 poke=0x408002F0:0x41800000
// PON_FIXTURE lockon: poke=0x41800030:{2|1|0} poke=0x41800068:0x41900000
// PON_FIXTURE lockon: poke=0x41900050:{0x10000|0x10080|0} poke=0x419000E0:{0x10000|0x10000}
// PON_FIXTURE lockon: stub=0x00023F1D:f{1|3.5|-4|0.5} stub=0x00019E36:f{100|0.5|7}
// PON_FIXTURE lockon: poke=0x40100124:{1|2|0|1} poke=0x40100128:{0x41000000|0x41900000|0x41000000}
// PON_FIXTURE lockon: poke=0x4010012C:{2|1|0} poke=0x40100130:{0x41900000|0|0x41100000}
// PON_FIXTURE lockon: poke=0x4010019C:{0|1|14|15|13} stub=0x00047263:0x41A00000
// PON_FIXTURE lockon: poke=0x41A000BC:{0|1|1} poke=0x41A000E0:{0x41900000|0}
// PON_TEST: args=0x40000000,int,0x40C00000,0x40C00010,0x40C00020 ret=bool seeds=512 use=lockon
// PON_TEST: dead=0x0008B778-0x0008B77E
PON_FUNC(0x0008AAE7) bool AI_FindLockTarget(SX2AIActor* actor, s32 unused, SX2AIActor** outActor, void** outObject,
                                            s32* outType) {
    SX2AIActorAI* ai = actor->ai;
    if (!g_aiPlayer_002CF220->m_1A3 && ai != NULL && (ai->m_5D4 & 4) && ai->m_660 != NULL) {
        if (outActor != NULL)
            *outActor = ai->m_660->actor;
        if (outType != NULL)
            *outType = 1;
        return true;
    }
    SX2AIActor* w = Actor_Weapon_000B5077(actor);
    SX2AIActor* w2 = Actor_Weapon2_000B5059(actor);
    SX2AI_OPAQUE(actor);
    if (actor != NULL && actor->weapon != NULL && actor->weapon->weaponState != NULL &&
        actor->weapon->weaponState->m_12C != 0)
        w = actor->weapon;
    u8 switchLeft = 0;      // [ebp-8]
    u8 switchRight = 0;     // [ebp-2]
    u8 objects = 0;         // [ebp-3]
    if (actor->ai->m_5D4 & 0x100)
        objects = 1;
    SX2AIPlayer* player = g_aiPlayer_002CF220;
    if (player->m_1A3 != 0) {
        if (player->m_1A4 != 0)
            switchLeft = 1;
        else
            switchRight = 1;
    }
    actor->m_88 |= 0x2000000;
    if (g_aiPlayer_002CF220->m_1A0 == 0 && g_aiPlatformWord0_002EEC88 % 30 == 0 && !(actor->m_A0 & 0x800000))
        g_aiPlayer_002CF220->m_1A0 = 1;
    SX2AIHeader* h = actor->header;
    Vec2 facing;
    facing.x = 0.0f - actor->matrix[2][0];
    facing.y = 0.0f - actor->matrix[2][2];
    f32 actorScore = 0.0f;
    f32 objectScore = 0.0f;
    void* lockObject = NULL;
    SX2AIActor* lockActor = NULL;
    SX2AIScored objectList[15];
    SX2AIScored actorList[15];
    Vec3 p;                 // the lock's point (left as it was when the lock has none)
    Vec2 unusedA;
    Vec2 unusedB;
    if (actor->m_88 & 0x10)
        goto done;
    for (s32 i = 0; i < 15; i++) {
        objectList[i].ptr = NULL;
        objectList[i].score = 0.0f;
        actorList[i].ptr = NULL;
        actorList[i].score = 0.0f;
    }
    if (g_aiPlayer_002CF220->m_1A0 != 0) {
        Vec3 camFwd;
        Mat4_NormalizedColumn2_001120C6(&g_aiViewport_002EEC5C->blender->matrix, &camFwd);
        camFwd.z = 0.0f - camFwd.z;
        u8 flip = 0;
        if (g_aiViewport_002EEC5C->blender->m_A4->m_1C > 0.5f)
            flip = 1;
        s32 found = 0;
        for (SX2AIActor* a = (SX2AIActor*)g_gamePointers->m_14C; a != NULL; a = a->next) {
            a->m_88 &= ~0x4000u;
            if (!a->m_498 || (a->m_88 & 0x10) || (a->ai->m_5D4 & 0x400200) || (a->m_4C8 & 0x10) ||
                !(a->m_4C8 & 1) || a->IsPlayer_000AF083())
                continue;
            Vec3 d;
            d.x = a->pos.x - actor->pos.x;
            d.y = a->pos.y - actor->pos.y;
            d.z = a->pos.z - actor->pos.z;
            if (a->typeInfo->m_2C != 0xB7 && d.y > 200.0f) {
                f32 flat = (f32)sqrt((f64)d.z * d.z + (f64)d.x * d.x);
                if (AI_Atan2_00027528(d.y, flat) * (x87)0.31830987334251404f * (x87)180.0f > (x87)g_ai_2D0810)
                    continue;
            }
            f32 dot = (f32)Vec3_Dot(&camFwd, &d);
            f32 v = flip ? 0.0f - dot : dot;
            a->m_88 |= 0x4000;
            if (0.0f > v && !(actor->ai->m_5D4 & 0x800))
                continue;
            if (!h->brain->Hates_0009C2D5(a->header->brain))
                continue;
            f32 score;
            if ((switchLeft || switchRight) && !flip) {
                SX2AIAimData* lock = actor->m_3E0;
                if (lock == NULL)
                    return false;
                if (lock->target == a)
                    continue;
                SX2AI_OPAQUE(lock);
                if (lock == NULL)
                    return false;
                if ((lock->flags & 1) && lock->target != NULL) {
                    p = lock->target->pos;
                } else if ((lock->flags & 2) && lock->object != NULL) {
                    p = ((SX2AILockObject*)lock->object)->pos;
                }
                score = (f32)AI_SideScore(actor, p, a, switchLeft);
            } else {
                score = AI_TargetScore((s32)w, (s32)w2, actor, &facing, &unusedA, a);
            }
            if (score != 0.0f) {
                found++;
                SX2AI_InsertScored(actorList, a, score);
            }
        }
        bool pending = false;
        if (objects && (switchLeft || switchRight))
            pending = true;
        if (found == 0 && !pending) {
            Vec3 cam = g_aiViewport_002EEC5C->blender->camPos;
            for (SX2AIActor* a = (SX2AIActor*)g_gamePointers->m_14C; a != NULL; a = a->next) {
                if (!(a->m_88 & 0x4000))
                    continue;
                Vec3 d;
                d.x = a->pos.x - cam.x;
                d.y = a->pos.y - cam.y;
                d.z = a->pos.z - cam.z;
                if (0.0 > Vec3_Dot(&camFwd, &d))
                    continue;
                if (!h->brain->Hates_0009C2D5(a->header->brain))
                    continue;
                f32 score;
                if ((switchLeft || switchRight) && !flip) {
                    SX2AIAimData* lock = actor->m_3E0;
                    if (lock == NULL || lock->target == a)
                        continue;
                    if ((lock->flags & 1) && lock->target != NULL) {
                        p = lock->target->pos;
                    } else if ((lock->flags & 2) && lock->object != NULL) {
                        p = ((SX2AILockObject*)lock->object)->pos;
                    }
                    score = (f32)AI_SideScore(actor, p, a, switchLeft);
                } else {
                    score = AI_TargetScore((s32)w, (s32)w2, actor, &facing, &unusedB, a);
                }
                if (score != 0.0f)
                    SX2AI_InsertScored(actorList, a, score);
            }
        }
        if (objects) {
            SX2AIObjectList** lists = g_aiViewport_002EEC5C->lists;
            s32 nLists = g_aiViewport_002EEC5C->listCount;
            for (; nLists > 0; nLists--, lists++) {
                SX2AILockObject* o = (*lists)->objects;
                for (s32 n = (*lists)->count; n > 0; n--, o++) {
                    f32 score = 0.0f;
                    if (!(o->flags & 0x10000) || (s8)o->flags < 0)
                        continue;
                    f32 k = g_aiViewport_002EEC5C->blender->m_A4->m_1C;
                    if ((switchRight || switchLeft) && 0.25f > k) {
                        SX2AIAimData* lock = actor->m_3E0;
                        if (lock != NULL) {
                            void* lockObj = lock->object;
                            if (lockObj == o)
                                continue;
                            f32 px, pz;
                            if ((lock->flags & 1) && lock->target != NULL) {
                                px = lock->target->pos.x;
                                pz = lock->target->pos.z;
                            } else if ((lock->flags & 2) && lockObj != NULL) {
                                px = ((SX2AILockObject*)lockObj)->pos.x;
                                pz = ((SX2AILockObject*)lockObj)->pos.z;
                            } else {
                                continue;
                            }
                            f32 ox = o->pos.x;
                            f32 oz = o->pos.z;
                            Vec3 A;
                            A.x = actor->pos.x - px;
                            A.z = actor->pos.z - pz;
                            A.y = 0.0f;
                            A.Normalize_00023E46();
                            Vec3 B;
                            B.x = actor->pos.x - ox;
                            B.z = actor->pos.z - oz;
                            B.y = 0.0f;
                            B.Normalize_00023E46();
                            f32 angle = (f32)(Acos_00023F1D(B.x * A.x + B.z * A.z + B.y * A.y) *
                                              (x87)57.2957763671875f);
                            bool side = A.z * B.x - B.z * A.x > 0.0f;
                            while (-180.0f > angle)
                                angle += 180.0f;
                            while (angle > 180.0f)
                                angle -= 180.0f;
                            if (switchLeft ? !side : side) {
                                if (g_aiPlayer_002CF220->m_1A2 != 0)
                                    score = angle;
                            } else {
                                if (g_aiPlayer_002CF220->m_1A2 == 0)
                                    score = 1.0f / angle;
                            }
                        }
                    } else {
                        Vec3 d;
                        d.x = actor->pos.x - o->pos.x;
                        d.y = actor->pos.y - o->pos.y;
                        d.z = actor->pos.z - o->pos.z;
                        score = (f32)((x87)1.0f / AI_Vec3Length_00019E36(&d));
                    }
                    SX2AI_InsertScored(objectList, o, score);
                }
            }
        }
        for (s32 i = 0; i < 15; i++) {
            g_aiPlayer_002CF220->marks[i].id = NULL;
            g_aiPlayer_002CF220->marks[i].type = 0;
        }
        g_aiPlayer_002CF220->markIndex = 0;
        if (g_aiPlayer_002CF220->m_1A3 == 0) {
            for (s32 i = 0; i < 15 && actorList[i].ptr != NULL && g_aiPlayer_002CF220->markIndex < 15; i++) {
                g_aiPlayer_002CF220->marks[g_aiPlayer_002CF220->markIndex].id = actorList[i].ptr;
                g_aiPlayer_002CF220->marks[g_aiPlayer_002CF220->markIndex].type = 1;
                g_aiPlayer_002CF220->markIndex++;
            }
            for (s32 i = 0; i < 15 && objectList[i].ptr != NULL && g_aiPlayer_002CF220->markIndex < 15; i++) {
                g_aiPlayer_002CF220->marks[g_aiPlayer_002CF220->markIndex].id = objectList[i].ptr;
                g_aiPlayer_002CF220->marks[g_aiPlayer_002CF220->markIndex].type = 2;
                g_aiPlayer_002CF220->markIndex++;
            }
        } else {
            u8 stop = 0;
            SX2AIScored* pa = actorList;
            SX2AIScored* po = objectList;
            do {
                void* a = pa->ptr;
                void* o = po->ptr;
                if (a == NULL) {
                    if (o == NULL) {
                        stop = 1;
                        g_aiPlayer_002CF220->m_1A3 = 0;
                        goto check;
                    }
                    goto takeObject;
                }
                if ((o == NULL && a != NULL) || pa->score >= po->score) {
                    g_aiPlayer_002CF220->marks[g_aiPlayer_002CF220->markIndex].id = a;
                    pa++;
                    g_aiPlayer_002CF220->marks[g_aiPlayer_002CF220->markIndex].type = 1;
                    goto next;
                }
                if (!(po->score > pa->score))
                    goto check;
            takeObject:
                g_aiPlayer_002CF220->marks[g_aiPlayer_002CF220->markIndex].id = o;
                po++;
                g_aiPlayer_002CF220->marks[g_aiPlayer_002CF220->markIndex].type = 2;
            next:
                g_aiPlayer_002CF220->markIndex++;
            check:
                if (g_aiPlayer_002CF220->markIndex >= 15)
                    stop = 1;
            } while (!stop);
        }
        g_aiPlayer_002CF220->m_1A0 = 0;
        g_aiPlayer_002CF220->m_1A1 = 1;
        g_aiPlayer_002CF220->markIndex = 0;
    }
    if (g_aiPlayer_002CF220->m_1A1 != 0) {
        for (s32 k = 0; k < 3; k++, g_aiPlayer_002CF220->markIndex++) {
            SX2AIPlayer* pl = g_aiPlayer_002CF220;
            s32 idx = pl->markIndex;
            if (idx >= 15) {
                pl->m_1A0 = 1;
                g_aiPlayer_002CF220->m_1A1 = 0;
                if (g_aiPlayer_002CF220->m_1A2 == 0 && g_aiPlayer_002CF220->m_1A3 == 0) {
                    g_aiPlayer_002CF220->markIndex = 0;
                    SX2AIActor* best = NULL;
                    f32 bestScore = 0.0f;
                    for (SX2AIActor* a = (SX2AIActor*)g_gamePointers->m_14C; a != NULL; a = a->next) {
                        if (a->IsPlayer_000AF083() || !a->m_498 || (a->m_88 & 0x10) ||
                            (a->ai->m_5D4 & 0x400200) || !(a->m_4C8 & 1) || !(a->m_88 & 0x40000))
                            continue;
                        if (!h->brain->Hates_0009C2D5(a->header->brain))
                            continue;
                        if (a->typeInfo->m_2C != 0xB7) {
                            Vec3 d;
                            d.x = a->pos.x - actor->pos.x;
                            d.z = a->pos.z - actor->pos.z;
                            d.y = a->pos.y - actor->pos.y;
                            if (d.y > 200.0f) {
                                x87 flat = sqrt((f64)d.z * d.z + (f64)d.x * d.x);
                                if (flat == 0.0)
                                    continue;
                                if (AI_Atan2_00027528(d.y, (f32)flat) * (x87)0.31830987334251404f * (x87)180.0f >
                                    (x87)g_ai_2D0810)
                                    continue;
                            }
                        }
                        f32 score = AI_TargetScore((s32)w, (s32)w2, actor, &facing, &unusedB, a);
                        if (best == NULL) {
                            bestScore = score;
                            best = a;
                        } else if (score > bestScore) {
                            best = a;
                            bestScore = score;
                        }
                    }
                    if (best == NULL)
                        return false;
                    *outActor = best;
                    *outType = 1;
                    return false;
                }
                if (g_aiPlayer_002CF220->m_1A2 != 0) {
                    g_aiPlayer_002CF220->m_1A3 = 0;
                    g_aiPlayer_002CF220->m_1A2 = 0;
                }
                if (g_aiPlayer_002CF220->m_1A3 != 0) {
                    g_aiPlayer_002CF220->m_1A3 = 0;
                    g_aiPlayer_002CF220->m_1A2 = 0;
                    actor->m_4C8 |= 2;
                }
                *outType = 3;
                return false;
            }
            void* id = pl->marks[idx].id;
            if (id == NULL)
                continue;
            u8 type = pl->marks[idx].type;
            if (type == 1) {
                lockActor = (SX2AIActor*)id;
                actorScore = 10.0f;
            } else if (type == 2) {
                SX2AILockObject* o = (SX2AILockObject*)id;
                Vec3 from;
                from.x = actor->pos.x;
                from.y = actor->pos.y + 150.0f;
                from.z = actor->pos.z;
                Vec3 to = o->aim;
                SX3Collide* hit = SX2AI_Sweep_00047263(&from, &to, 0.0f, 0, 0, 0, SX3Collide_GetDefault(), 0xF000,
                                                       0x20001000, 0, 0, 0, 0);
                if ((hit->flags & 1) && (void*)hit->firstHit[0] != o)
                    continue;
                lockObject = o;
                objectScore = 10.0f;
            } else {
                continue;
            }
            if (g_aiPlayer_002CF220->m_1A3 != 0) {
                g_aiPlayer_002CF220->m_1A2 = 0;
                g_aiPlayer_002CF220->m_1A3 = 0;
            }
            goto done;
        }
        if (g_aiPlayer_002CF220->markIndex < 15) {
            g_aiPlayer_002CF220->m_1A1 = 1;
            *outType = 4;
            return false;
        }
    }
done:
    if (actor->m_A0 & 0x800000)
        actor->ai->m_5D4 |= 0x80000;
    if (actorScore != 0.0f) {
        g_aiLockedActor = 1;
        if (lockActor == NULL)
            return false;
        *outActor = lockActor;
        *outType = 1;
        return false;
    }
    if (objectScore == 0.0f)
        return false;
    if (!objects)
        return false;
    g_aiLockedActor = 0;
    if (lockObject == NULL)
        return false;
    *outObject = lockObject;
    *outType = 2;
    return false;
}
