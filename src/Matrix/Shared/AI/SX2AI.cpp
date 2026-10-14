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

// ---- target scoring ---------------------------------------------------------------------------

// The camera blender of the current viewport (g_viewport +0x2AC), its matrix at +8.
struct SX2AIViewport {
    u8 m_000[0x2AC];
    struct SX2AICamBlender* blender;    // 0x2AC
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
    u8 m_48[0xDC - 0x48];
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
struct SX2AIPlayer {
    u8 m_000[0x1A2];
    u8 m_1A2;                   // 0x1A2
};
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
