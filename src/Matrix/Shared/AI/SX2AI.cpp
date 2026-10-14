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
// The viewport's camera state (+0x288).
struct SX2AICameraState {
    u8 m_000[0x2D4];
    s32 mode;                   // 0x2D4: 3 and 4 aim along the camera (AIHeader.h), 5 too (farther)
};
struct SX2AIViewport {
    u8 m_000[0x240];
    f32 m_240;                  // 0x240: the camera's view direction (x, y, z at a stride of 0x10)
    u8 m_244[0x250 - 0x244];
    f32 m_250;                  // 0x250
    u8 m_254[0x260 - 0x254];
    f32 m_260;                  // 0x260
    u8 m_264[0x27C - 0x264];
    Vec3 camPos;                // 0x27C: the camera position
    SX2AICameraState* camera;   // 0x288
    u8 m_28C[0x2AC - 0x28C];
    struct SX2AICamBlender* blender;    // 0x2AC
    f32 m_2B0;                  // 0x2B0: the update's time step (divided by g_aiFrameTime_002EECA4)
    u8 m_2B4[0x2E4 - 0x2B4];
    s32 listCount;              // 0x2E4
    u8 m_2E8[4];
    SX2AIObjectList* lists[1];  // 0x2EC
};
PON_OFFSET(SX2AIViewport, lists, 0x2EC);
struct SX2AIBlendState {
    u8 m_00[0x18];
    f32 m_18;                   // 0x18: past +-0.2 the player switches targets (a stick, hypothesis)
    f32 m_1C;                   // 0x1C: above 0.5 the view is reversed (hypothesis); above 0.25 switches too
};
// A camera of the blender (AnimEd\Camera.cpp's CFlightCam for id 9, hypothesis).
struct SX2AICamera {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void GetView(Vec3* target, Vec3* eye, f32* fov, f32* roll);    // slot 7 (CBaseCamera: 0x0004CD05)
    u8 m_04[0xF1 - 4];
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
    u8 m_1A5[3];
    s32 m_1A8;                  // 0x1A8: 0 free aim, else locked on (2 and 3 keep the lock's aim; SX3Player.h)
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
// PON_FIXTURE lockon: poke=0x401001A0:{1|0x01000001|0x100|0x01000100|0x10100|0|0x10001|0x01010101|0x01010001|0x100|0x01000001|0x01000001}
// PON_FIXTURE lockon: poke=0x002EEC88:{30|1|7|60|1|1} poke=0x40000178:0x40200000 poke=0x402005D4:{0|0x900|0x104|0x800|4|0x100|0x100}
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
// PON_FIXTURE lockon: poke=0x41000088:{0x40000|0x40000|0x40010|0} poke=0x41100088:0x40000 poke=0x41200088:{0x44000|0x10}
// PON_FIXTURE lockon: poke=0x41000178:0x41300000 poke=0x41100178:0x41300000 poke=0x41200178:0x41300000
// PON_FIXTURE lockon: poke=0x413005D4:{0|0|0x200} poke=0x410004C8:{1|1|0x11} poke=0x411004C8:1 poke=0x412004C8:{1|0}
// PON_FIXTURE lockon: stub=0x000AF083:{0|0|0|1|0} poke=0x41000144:0x41400000 poke=0x41100144:0x41500000
// PON_FIXTURE lockon: poke=0x41200144:0x41500000 poke=0x4140002C:0xB7 poke=0x4150002C:{3|0xB7|3}
// PON_FIXTURE lockon: poke=0x410000D0:{0|0x43C80000} poke=0x411000D0:{0x43960000|0x43960000|0} poke=0x412000D0:0x43C80000
// PON_FIXTURE lockon: poke=0x400000D0:0
// PON_FIXTURE lockon: poke=0x410000CC:{0x42C80000|0} poke=0x411000CC:{0x44160000|0x3F800000} poke=0x411000D4:{0|0x43480000}
// PON_FIXTURE lockon: stub=0x0027528:f{0.5|1.4|0.1} stub=0x001F91A8:f{100|0|500|10}
// PON_FIXTURE lockon: stub=0x00113E24:f{1|-1|0.5|0|-0.25|2|3} stub=0x0009C2D5:{1|1|0|1|1|1}
// PON_FIXTURE lockon: stub=0x0008A059:f{5|0|2.5|-1|0.5|9|-3} stub=0x0008A5D0:f{0|3|-2|8|0}
// PON_FIXTURE lockon: poke=0x400003E0:{0x41600000|0x41600000|0x41600000|0} poke=0x41600000:{1|2|3}
// PON_FIXTURE lockon: poke=0x41600004:{0x41700000|0x41900000} poke=0x41600008:{0x41200000|0x41100000}
// PON_FIXTURE lockon: poke=0x408002E4:{1|2|0} poke=0x408002EC:0x41800000 poke=0x408002F0:0x41800000
// PON_FIXTURE lockon: poke=0x41800030:{2|1|0|16|16} poke=0x41800068:0x41900000
// PON_FIXTURE lockon: poke=0x41900170:0x10000 poke=0x41900200:0x10000 poke=0x41900290:0x10000 poke=0x41900320:0x10000
// PON_FIXTURE lockon: poke=0x419003B0:0x10000 poke=0x41900440:0x10000 poke=0x419004D0:0x10000 poke=0x41900560:0x10000
// PON_FIXTURE lockon: poke=0x419005F0:0x10000 poke=0x41900680:0x10000 poke=0x41900710:0x10000 poke=0x419007A0:0x10000
// PON_FIXTURE lockon: poke=0x41900830:0x10000 poke=0x419008C0:0x10000
// PON_FIXTURE lockon: poke=0x41900050:{0x10000|0x10080|0} poke=0x419000E0:{0x10000|0x10000}
// PON_FIXTURE lockon: stub=0x00023F1D:f{1|3.5|-4|0.5} stub=0x00019E36:f{100|0.5|7|0.01|0.4}
// PON_FIXTURE lockon: poke=0x40100124:{1|2|0|1} poke=0x40100128:{0x41000000|0x41900000|0x41000000}
// PON_FIXTURE lockon: poke=0x4010012C:{2|1|0} poke=0x40100130:{0x41900000|0|0x41100000}
// PON_FIXTURE lockon: poke=0x4010019C:{0|1|14|15|13|15} stub=0x00047263:0x41A00000
// PON_FIXTURE lockon: poke=0x41A000BC:{0|1|1} poke=0x41A000E0:{0x41900000|0}
// PON_TEST: args=0x40000000,int,0x40C00000,0x40C00010,0x40C00020 ret=bool seeds=2048 use=lockon
// PON_TEST: dead=0x0008B778-0x0008B77E deref=0x0008A059:3:8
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

// ---- aiming ------------------------------------------------------------------------------------

void AI_CreateAimData_00085E89(SX2AIActor* actor);      // AIHeader.cpp: "aimdata"
PON_REF(0x00085E89, &AI_CreateAimData_00085E89);
// AIHeader.cpp: aims a weapon's aim data at `target` (or the point), true when it can.
bool AI_AimWeapon_000862E3(SX2AIAimData* aim, SX2AIActor* target, Vec3* targetPos, s32* id, SX2AIActor* weapon,
                           SX2AIActor* shooter, Vec3* out);
PON_REF(0x000862E3, &AI_AimWeapon_000862E3);
extern "C" double fabs(double x);           // CRT 0x001F9F1B (transparent)
extern s32 g_aiPlatform_002EED68;           // platform interface +0xE0: bit 31 / 0x800000 allow choosing targets
PON_REF(0x002EED68, &g_aiPlatform_002EED68);
extern DebugSettings* g_debugSettings;
PON_REF(0x002EF594, &g_debugSettings);

// Updates where the actor (or the owner of a weapon actor) aims, once per
// update (actor +0x88 bit 0x2000000 marks it done; then the "weapon locked"
// bit 0x400 is returned). A locked-on player keeps a dead-flagged (0x10)
// target only while the header's +0x244 angle is below 180 degrees (or when
// the AI allows it, +0x5D5 bit 3), otherwise the lock is dropped. Targets:
// the header's listed actors scored by AI_TargetScore (best and second best)
// when the actor chooses (+0x88 bit 0x20000), else the header's target; then
// both weapons aim at the best one (the player's second weapon at the second
// best when the scores are within a factor of two). Without a target the
// weapons stop aiming and the player aims along the camera (modes 3-5) or its
// facing, at whatever a sweep hits. Returns whether a target is aimed at (the
// player) or the weapon-locked bit (others).
// PON_FIXTURE aim: poke=0x40000000:{0|0|0|0x41F00000} poke=0x400003F4:{0|0x40100000|0}
// PON_FIXTURE aim: poke=0x40000088:{0x20000|0x20400|0x2000000|0|0x20410} poke=0x40100088:{0x20400|0x20000|0}
// PON_FIXTURE aim: poke=0x400000A0:{0x800000|0|0x800000} poke=0x401000A0:{0x800000|0}
// PON_FIXTURE aim: poke=0x400003E0:{0x40200000|0|0x40200000} poke=0x401003E0:{0x40200000|0}
// PON_FIXTURE aim: poke=0x40200008:{0x40300000|0|0x40300000} poke=0x40300088:{0x10|0|0x10}
// PON_FIXTURE aim: poke=0x40000178:0x40400000 poke=0x40100178:0x40400000 poke=0x404005D4:{0|0x800|0x800}
// PON_FIXTURE aim: poke=0x404005D8:{0|0x4000000|0} poke=0x4000016C:0x40500000 poke=0x4010016C:0x40500000
// PON_FIXTURE aim: poke=0x40500244:{0x42C80000|0x43960000|0xC3480000}
// PON_FIXTURE aim: stub=0x000B5077:{0x40600000|0|0x40600000} stub=0x000B5059:{0x40700000|0|0x40700000|0}
// PON_FIXTURE aim: poke=0x406003E8:0x40800000 poke=0x407003E8:0x40900000 poke=0x40800060:{0x3F800000|0|0xBF800000}
// PON_FIXTURE aim: poke=0x40900060:{0|0x40000000} poke=0x400003E8:{0x40A00000|0} poke=0x401003E8:{0x40A00000|0x40A00000|0}
// PON_FIXTURE aim: poke=0x40A00000:{0|4|0} poke=0x002EED68:{0|0x80000000|0x80800000|5}
// PON_FIXTURE aim: poke=0x405000DC:{2|1|3|0} poke=0x405000E0:{0x40B00000|0x40C00000} poke=0x405000E4:{3|1|0|2}
// PON_FIXTURE aim: poke=0x405000E8:{0x40C00000|0x40B00000|0} poke=0x405000EC:{2|4|0x10002}
// PON_FIXTURE aim: poke=0x405000F0:{0x40D00000|0x40C00000} poke=0x405000F4:{8|2}
// PON_FIXTURE aim: poke=0x40B00088:{0|0x14|0} poke=0x40C00088:0 poke=0x40D00088:{0|4}
// PON_FIXTURE aim: poke=0x40B00144:0x40E00000 poke=0x40C00144:0x40F00000 poke=0x40D00144:0x40E00000
// PON_FIXTURE aim: poke=0x40E00000:{1|1|0} poke=0x40F00000:1 poke=0x40E0002C:{0xB7|3|0xB2} poke=0x40F0002C:{3|0xB2}
// PON_FIXTURE aim: poke=0x40B0016C:0x41000000 poke=0x40C0016C:0x41000000 poke=0x40D0016C:0x41000000
// PON_FIXTURE aim: poke=0x410000B8:{0|0x80|0} poke=0x405001B4:{0x40C00000|0|0x40B00000}
// PON_FIXTURE aim: stub=0x0008A059:f{5|0|2|11|4.5|1|30|4.5|4} poke=0x40B00178:{0x41100000|0} poke=0x40C00178:{0x41100000|0}
// PON_FIXTURE aim: poke=0x40D00178:{0|0x41100000}
// PON_FIXTURE aim: stub=0x000862E3:{1|0|1} poke=0x002EEC54:0x41200000 poke=0x41200144:{0x40000000|0|0x40100000}
// PON_FIXTURE aim: poke=0x002EEC5C:0x41300000 poke=0x41300288:0x41400000 poke=0x414002D4:{0|3|4|5|1}
// PON_FIXTURE aim: poke=0x002EF594:0x41500000 poke=0x41500398:{0|0|1} stub=0x00047263:0x41600000
// PON_FIXTURE aim: poke=0x416000BC:{0|1} poke=0x416000DC:{0x3F800000|0|0xBF800000} poke=0x416000E0:{0|0x41700000}
// PON_FIXTURE aim: poke=0x416000CC:{0x3F800000|0x3E000000} poke=0x416000C0:{0x45000000|0x447A0000}
// PON_FIXTURE aim: poke=0x40000070:0x41200000 poke=0x40000060:{0x3F800000|0} poke=0x40000068:{0|0x3F800000}
// The second best is never above twice the best (it is at most the best, which
// is positive whenever there is a second), so the swap 0x0008C072-0x0008C07A
// cannot run.
// The aim point handed to AI_AimWeapon is stale stack when there is no target
// but the aim data has flag 4, so only the id is compared (deref); the aim
// point was checked with deref=0x000862E3:2:12 on a run without that path.
// PON_TEST: args={0x40000000|0x40000000|0x40000000|0},{0|0x41800000} ret=bool seeds=2048 use=aim
// PON_TEST: deref=0x000862E3:3:4 deref=0x0008A059:3:8
// PON_TEST: dead=0x0008C072-0x0008C07A
PON_FUNC(0x0008BABB) bool AI_UpdateAim(SX2AIActor* actor, Vec3* out) {
    SX2AIActor* best = NULL;
    SX2AIActor* second = NULL;
    if (actor == NULL)
        return false;
    SX2AIActor* a = actor->owner;
    if (a == NULL)
        a = actor;
    u32 f = a->m_88;
    if (f & 0x2000000)
        return (f >> 10) & 1;
    f |= 0x2000000;
    a->m_88 = f;
    SX2AIAimData* lock;
    if ((f & 0x20400) == 0x20400 && (a->m_A0 & 0x800000) && (lock = a->m_3E0) != NULL && lock->target != NULL) {
        SX2AIActor* t = lock->target;
        best = t;
        if (!(t->m_88 & 0x10)) {
            a->m_88 = f & ~0x400u;
            lock->flags &= ~0x10u;
            a->m_3E0 = NULL;
            a->m_3E4 = NULL;
        } else if ((f & 0x20000) && (a->ai->m_5D4 & 0x800)) {
            lock->flags |= 0x10;
            a->m_3E4 = NULL;
        } else if (180.0 > fabs((f64)a->header->m_244)) {
            a->m_3E0->flags |= 0x10;
            a->m_3E4 = NULL;
        }
    } else {
        a->m_88 = f & ~0x400u;
    }
    SX2AIActor* w = Actor_Weapon_000B5077(a);
    SX2AIActor* w2 = Actor_Weapon2_000B5059(a);
    SX2AIHeader* h = a->header;
    f32 bestScore = 0.0f;
    f32 secondScore = 0.0f;
    s32 bestId = 0;
    s32 secondId = 0;
    Vec3 local;
    local.x = 0.0f;
    local.y = 0.0f;
    local.z = 0.0f;
    GamePointers* gp = g_gamePointers;
    if (out == NULL)
        out = &local;
    if (a->aim == NULL)
        AI_CreateAimData_00085E89(a);
    s32* idp = (s32*)&actor;    // AI_TargetScore's id output is the actor parameter's slot
    Vec2 facing;
    facing.x = 0.0f - a->matrix[2][0];
    facing.y = 0.0f - a->matrix[2][2];
    Vec3 aimPt;
    if (a->m_88 & 0x10)
        goto check;
    if (!(a->m_88 & 0x20000) || (g_aiPlatform_002EED68 < 0 && !(g_aiPlatform_002EED68 & 0x800000))) {
        SX2AIActor* t = h->m_1B4;
        if (t == NULL)
            goto check;
        best = t;
    } else {
        for (s32 i = 0; i < h->entryCount; i++) {
            SX2AIHeaderEntry* e = &h->entries[i];
            if (e->flags == 0 || (e->flags & 1))
                continue;
            SX2AIActor* t = e->actor;
            if (t == NULL || (t->m_88 & 0x14) || !(t->typeInfo->flags & 1) || (t->header->m_B8 & 0x80))
                continue;
            f32 score = AI_TargetScore((s32)w, (s32)w2, a, &facing, idp, t);
            if ((x87)score > (x87)bestScore && score != 0.0f) {
                secondScore = bestScore;
                secondId = bestId;
                second = best;
                bestScore = score;
                bestId = *idp;
                best = t;
            } else if (score > secondScore && score != 0.0f) {
                secondScore = score;
                second = t;
                secondId = *idp;
            }
        }
    }
    if (bestScore != 0.0f)
        goto chosen;
check:
    if (a->ai->m_5D8 & 0x4000000) {
        a->m_3E0 = NULL;
        a->m_3E4 = NULL;
        h->m_1B4 = NULL;
        best = NULL;
        second = NULL;
    }
chosen:
    if (best != NULL) {
        if (best->ai == NULL) {
            aimPt = best->m_120;
        } else if (best->typeInfo->m_2C == 0xB7 || best->typeInfo->m_2C == 0xB2) {
            aimPt.x = best->pos.x;
            aimPt.y = best->pos.y + 100.0f;
            aimPt.z = best->pos.z;
        } else {
            SX2AIActorAI* ai = best->ai;
            aimPt.x = (ai->m_754.x + ai->eye.x) * 0.5f;
            aimPt.y = (ai->m_754.y + ai->eye.y) * 0.5f;
            aimPt.z = (ai->m_754.z + ai->eye.z) * 0.5f;
        }
    } else if (!(a->aim->flags & 4)) {
        goto none;
    }
    if (second != NULL) {
        if (bestScore > secondScore * 2.0f) {
            second = NULL;
        } else if (secondScore > bestScore * 2.0f) {
            best = second;
            bestId = secondId;
        }
    }
    {
        s32 slot = 0;
        if (a != (SX2AIActor*)gp->playerActor) {
            if (w != NULL) {
                if (AI_AimWeapon_000862E3(w->aim, best, &aimPt, &bestId, w, a, out)) {
                    a->m_3E0 = w->aim;
                    slot = 1;
                } else {
                    best = NULL;
                }
            }
            if (w2 != NULL && AI_AimWeapon_000862E3(w2->aim, best, &aimPt, &bestId, w2, a, out))
                (&a->m_3E0)[slot] = w2->aim;
            return (a->m_88 >> 10) & 1;
        }
        if (w != NULL) {
            if (AI_AimWeapon_000862E3(w->aim, best, &aimPt, &bestId, w, a, out)) {
                a->m_3E0 = w->aim;
                slot = 1;
            } else {
                best = NULL;
            }
        }
        if (w2 != NULL) {
            bool ok;
            if (second != NULL)
                ok = AI_AimWeapon_000862E3(w2->aim, second, &second->m_120, &secondId, w2, a, out);
            else if (best != NULL)
                ok = AI_AimWeapon_000862E3(w2->aim, best, &aimPt, &bestId, w2, a, out);
            else
                goto aimed;
            if (ok)
                (&a->m_3E0)[slot] = w2->aim;
            else
                best = NULL;
        }
    aimed:
        s32 mode = g_aiViewport_002EEC5C->camera->mode;
        if (best != NULL && mode != 4 && mode != 3 && mode != 5)
            return true;
    }
none:
    if (w != NULL) {
        w->m_88 &= ~0x400u;
        w->aim->target = NULL;
        if (w->aim->m_60 > 0.0f)
            w->aim->m_60 = 0.0f;
    }
    if (w2 != NULL) {
        w2->m_88 &= ~0x400u;
        w2->aim->target = NULL;
        if (w2->aim->m_60 > 0.0f)
            w2->aim->m_60 = 0.0f;
    }
    if (a != (SX2AIActor*)gp->playerActor)
        return false;
    {
        SX2AIViewport* vp = g_aiViewport_002EEC5C;
        s32 mode = vp->camera->mode;
        if (mode == 4 || mode == 3 || *(s32*)((u8*)g_debugSettings + 0x398) != 0) {
            f32 k = 3000.0f;
            if (mode == 5)
                k = 10000.0f;
            Vec3 from = vp->camPos;
            Vec3 to;
            to.x = vp->m_240 * k + from.x;
            to.y = vp->m_250 * k + from.y;
            to.z = vp->m_260 * k + from.z;
            SX3Collide* hit = SX2AI_Sweep_00047263(&from, &to, 0.0f, 0, 0, 0, NULL, 0xF001, 0x20001000, 0, 0, 0, 0);
            if (!(hit->flags & 1)) {
                hit->firstHitPos = to;
                hit->firstHit[0] = 0;
            }
            if (w == NULL)
                return false;
            bestId = 0;
            AI_AimWeapon_000862E3(a->aim, NULL, &hit->firstHitPos, &bestId, w, a, out);
            SX2AIAimData* own = a->aim;
            a->m_3E0 = w->aim;
            own->object = (void*)hit->firstHit[0];
            if (hit->firstHit[0] != 0)
                a->aim->flags = 2;
            else
                a->aim->flags = 0;
            return true;
        }
        Vec3 from = *(Vec3*)((u8*)actor + 0x70);
        Vec3 to;
        to.x = from.x - a->matrix[2][0] * 20000.0f;
        to.y = from.y;
        to.z = from.z - a->matrix[2][2] * 20000.0f;
        SX3Collide* hit = SX2AI_Sweep_00047263(&from, &to, 0.0f, 0, 1, 0, NULL, 0xF001, 0x20001000, 0, 0, 0, 0);
        if (!(hit->firstT > 0.0f) || w == NULL)
            return false;
        bestId = 0;
        AI_AimWeapon_000862E3(a->aim, NULL, &hit->firstHitPos, &bestId, w, a, out);
        if (2000.0f > hit->t * hit->length) {
            a->m_3E0 = a->aim;
            a->aim->flags = 2;
            a->aim->object = (void*)hit->firstHit[0];
        } else {
            a->m_3E0 = w->aim;
        }
        return true;
    }
}

// ---- blasts ------------------------------------------------------------------------------------

PON_REF(0x0008000B, &SX2AIActorAI::Fn_0008000B);
PON_REF(0x000615C2, &SX2AIFightAI::AddMoodLayer);
PON_REF(0x000AF0A2, &SX2AIActor::Fn_000AF0A2);
PON_REF(0x000629AD, &SX3AIBrain::SetFlags_000629AD);
PON_REF(0x00097D67, &SX3AIBrain::Fn_00097D67);
PON_REF(0x0009A7EB, &SX3AIBrain::Fn_0009A7EB);
x87 AI_Stat_00021E6B(SX2AIHeader* h, s32 row);          // a stat of the actor, in ST0
PON_REF(0x00021E6B, &AI_Stat_00021E6B);
x87 AI_ScaledStat_00083485(SX2AIActor* actor);          // AIHeader.cpp, in ST0
PON_REF(0x00083485, &AI_ScaledStat_00083485);
s32 AI_RandomRange_0004BDF5(s32 lo, s32 hi);            // SXCamera.cpp's Random_Range
PON_REF(0x0004BDF5, &AI_RandomRange_0004BDF5);
void AI_ActorEvent_000A54E5(SX2AIActor* actor, s32 id, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7);
PON_REF(0x000A54E5, &AI_ActorEvent_000A54E5);
f32 Actor_Hurt_000B65AB(s32 type, SX2AIActorAI* ai, s32* amount);   // result dropped here
PON_REF(0x000B65AB, &Actor_Hurt_000B65AB);
void Pad_Rumble_0003A682(s32 a1, f32 strength, s32 a3, bool a4, s32 a5);
PON_REF(0x0003A682, &Pad_Rumble_0003A682);
struct SX2AIShake {             // the viewport's +0x4BC -> +0x94 (camera shake, hypothesis)
    void Start_000A9FDA(f32 a1, f32 a2, f32 a3, s32 a4);
};
PON_REF(0x000A9FDA, &SX2AIShake::Start_000A9FDA);
extern s32 g_hurtType_002D0668;
PON_REF(0x002D0668, &g_hurtType_002D0668);

// A blast of `radius` at `source` (or at `center` when there is none): every
// living actor within it takes damage falling off with the squared distance
// (at least minDamage; scaled by the source's owner's stat 0x16, by
// playerScale for gp's player else otherScale, by AI_ScaledStat and, when the
// actor's FightAI avoids it (chance +0x55 of 80), by +0x56 percent). The
// player is spared when the blast's line to it (and to 25 units either side)
// is blocked. Friends of the source's owner without master/slave links get
// 3/4 of the radius. Blasts of class 0xF knock actors facing them over
// (-225..135 degrees), class 0x10 sets +0x464; the player gets rumble and a
// camera shake.
// PON_FIXTURE blast: poke=0x40000000:0 poke=0x4000014C:{0x41000000|0x41000000|0} poke=0x40000144:{0x41000000|0}
// PON_FIXTURE blast: poke=0x41000080:{0x41100000|0} poke=0x41100080:0 poke=0x41000178:{0x41200000|0x41200000|0}
// PON_FIXTURE blast: poke=0x41100178:0x41300000 poke=0x412005D4:{0|0x200|0x100|0x800000} poke=0x413005D4:{0|0x100}
// PON_FIXTURE blast: poke=0x40100144:0x41400000 poke=0x4140002C:{0xF|0x10|3|0xF} poke=0x401003F8:{0x41500000|0}
// PON_FIXTURE blast: poke=0x4150016C:{0x41600000|0} poke=0x4160005C:0x41700000 poke=0x4100016C:{0x41800000|0}
// PON_FIXTURE blast: poke=0x4110016C:0x41800000 poke=0x4180005C:0x41900000 stub=0x0009C2D5:{0|1|0}
// PON_FIXTURE blast: poke=0x41200680:{0|0x1000} poke=0x41200684:{0|0|4} poke=0x41300680:0 poke=0x41300684:0
// PON_FIXTURE blast: poke=0x410000CC:{0x41200000|0x43480000} poke=0x410000D0:0 poke=0x410000D4:{0|0x42C80000}
// PON_FIXTURE blast: poke=0x411000CC:{0x44FA0000|0x40000000} poke=0x411000D0:0x41200000 poke=0x411000D4:0
// PON_FIXTURE blast: poke=0x401000CC:0 poke=0x401000D0:0 poke=0x401000D4:{0|0x42200000}
// PON_FIXTURE blast: execute=0x0011319D execute=0x001132C5 execute=0x00113207
// PON_FIXTURE blast: stub=0x000AF083:{0|1|0|1} stub=0x00047263:0x41A00000 poke=0x41A000DC:{0|0x3F800000|0x3F000000}
// PON_FIXTURE blast: stub=0x001F91A8:f{10|100|7} out=0x00022DA9:0@0:{0x3F800000|0|0xBF800000} out=0x00022DA9:0@4:{0|0x3F800000}
// PON_FIXTURE blast: stub=0x00112D1D:f{10|200|-200|400|-500|90|-100|130|-220} stub=0x000AF0A2:{0|0|1|0}
// PON_FIXTURE blast: poke=0x41200864:0x41B00000 poke=0x41300864:0x41B00000 poke=0x41B00054:{0x00003200|0|0x00501400|0x000A7F00}
// PON_FIXTURE blast: stub=0x0004BDF5:{10|70|40} stub=0x00097D67:{0|1|0} poke=0x41000498:{1|1|0} poke=0x41100498:1
// PON_FIXTURE blast: poke=0x41900334:{0|0x400000|0x800000|0} poke=0x40100438:{0x41C00000|0|0x41C00000}
// PON_FIXTURE blast: poke=0x41C0006C:{0x41D00000|0} poke=0x41D0002C:{5|200} poke=0x41D00058:7
// PON_FIXTURE blast: poke=0x41D0005C:{0x3F800000|0x40000000} poke=0x41D00060:3 poke=0x41D00064:{0|1}
// PON_FIXTURE blast: poke=0x002EEC54:0x41E00000 poke=0x41E00144:{0x41000000|0x41100000|0}
// PON_FIXTURE blast: stub=0x00021E6B:f{1.5|0.5|1} stub=0x00083485:f{0|0.25|-1|0.5}
// PON_FIXTURE blast: poke=0x002EEC5C:0x41F00000 poke=0x41F004BC:0x42000000 deref=0x000B65AB:2:4
// PON_TEST: args=0x40000000,{0x40100000|0x40100000|0},{0x43480000|0x447A0000|0x41200000},{0x42C80000|0x41200000},{0|0x41200000},{0|0x42C80000},{0x40A00000|0},{0x41A00000|0x40A00000|0x7F7FFFFF},{0x3F800000|0x40000000},{0x3F000000|0x3F800000},{0x123|0}
// PON_TEST: ret=void seeds=768 use=blast
PON_FUNC(0x0008C340) void AI_Explosion(GamePointers* gp, SX2AIActor* source, f32 radius, f32 damage, Vec3 center,
                                       f32 minDamage, f32 playerScale, f32 otherScale, s32 attacker) {
    for (SX2AIActor* a = (SX2AIActor*)gp->m_14C; a != NULL; a = a->next) {
        if (a->ai == NULL || (a->ai->m_5D4 & 0x200))
            continue;
        f32 r = radius;
        SX2AI_OPAQUE(source);
        if (source != NULL && source->m_3F8 != NULL && source->m_3F8->header != NULL && a->header != NULL &&
            !source->m_3F8->header->brain->Hates_0009C2D5(a->header->brain) && a->ai->m_684 == NULL &&
            a->ai->m_680 == NULL)
            r = radius * 0.75f;
        r = r * r;
        Vec3 d;
        Vec3 c;
        Vec3* pos = &a->pos;
        SX2AI_OPAQUE(source);
        if (source != NULL) {
            Vec3_SubTo(&d, pos, &source->pos);
            c = source->pos;
        } else {
            Vec3_SubTo(&d, pos, &center);
            c = center;
        }
        x87 lsq = Vec3_LengthSq(&d);
        f32 distSq = (f32)lsq;
        if (!((x87)r > lsq))
            continue;
        if (a->IsPlayer_000AF083()) {
            Vec3 to;
            to.x = pos->x;
            to.y = a->pos.y + 100.0f;
            to.z = a->pos.z;
            SX3Collide* hit = SX2AI_Sweep_00047263(&c, &to, 0.0f, 0, 1, 0, NULL, 0xF001, 0x20001000, 0, 0, 0, 0);
            if (hit->firstT > 0.0f) {
                Vec3 dir;
                dir.x = to.x - c.x;
                dir.y = to.y - c.y;
                dir.z = to.z - c.z;
                dir.Normalize_00023E46();
                dir.y = dir.y * 25.0f;
                dir.x = dir.x * 25.0f;
                dir.z = dir.z * 25.0f;
                to.y = a->pos.y;
                to.x = dir.x + pos->x;
                to.z = a->pos.z + dir.z;
                hit = SX2AI_Sweep_00047263(&c, &to, 0.0f, 0, 1, 0, NULL, 0xF001, 0x20001000, 0, 0, 0, 0);
                if (hit->firstT > 0.0f) {
                    to.x = pos->x - dir.x;
                    to.y = a->pos.y;
                    to.z = a->pos.z - dir.z;
                    hit = SX2AI_Sweep_00047263(&c, &to, 0.0f, 0, 1, 0, NULL, 0xF001, 0x20001000, 0, 0, 0, 0);
                    if (hit->firstT > 0.0f)
                        continue;
                }
            }
        }
        Vec3_Scale(&d, (f32)((x87)1.0f / sqrt((f64)distSq)));
        Vec2 back;
        back.x = 0.0f - d.x;
        back.y = 0.0f - d.z;
        Vec2 face;
        AI_FlatFacing_00022DA9(&face, a);
        f32 angle = (f32)Vec2_SignedAngleDegrees(&back, &face);
        while (angle > 180.0f)
            angle -= 360.0f;
        while (-180.0f > angle)
            angle += 360.0f;
        a->ai->m_6A0 = angle;
        a->ai->m_6A8 = angle;
        a->ai->m_69C = angle;
        u8 avoided = 0;
        if (a->Fn_000AF0A2()) {
            avoided = 1;
        } else {
            f32 chance = (f32)a->ai->fightAI->m_55;
            if (chance > 0.0f && chance > (f32)AI_RandomRange_0004BDF5(0, 0x50) &&
                (avoided = a->header->brain->Fn_00097D67(source)) != 0) {
                a->m_A0 |= 0x80000;
            } else if (a->m_498) {
                s32 cls = source->typeInfo->m_2C;
                if (cls == 0xF) {
                    if (135.0f > angle && angle > -225.0f && !(a->header->brain->m_334 & 0x400000)) {
                        a->ai->Fn_0008000B(attacker, 0, 0, 0);
                        if (a->ai->m_680 != NULL)
                            a->ai->Fn_0008000B(attacker, 0, 0, 0);
                        a->header->brain->SetFlags_000629AD(0x400000);
                        a->header->brain->SetFlags_000629AD(0x200000);
                        AI_ActorEvent_000A54E5(a, 0x2A, 0xAA, 0x400000, 0, 0, 0);
                        if (a->ai != NULL) {
                            a->ai->fightAI->AddMoodLayer(0xD9, true);
                            AI_ActorEvent_000A54E5(a, 0x33, 0xAA, 0xD9, 0, 0, 0);
                        }
                    }
                } else if (cls == 0x10) {
                    SX2AIBlast* blast = source->m_438->blast;
                    if (a == (SX2AIActor*)g_gamePointers->playerActor) {
                        a->m_464 = (f32)blast->m_2C;
                    } else {
                        s32 v = blast->m_2C;
                        if (!(a->header->brain->m_334 & 0x800000)) {
                            a->m_464 = (f32)v;
                            a->ai->Fn_0008000B(attacker, 0, 0, 0);
                            if (a->ai->m_680 != NULL)
                                a->ai->Fn_0008000B(attacker, 0, 0, 0);
                            a->header->brain->Fn_0009A7EB(source, attacker);
                            a->header->brain->SetFlags_000629AD(0x800000);
                            a->header->brain->SetFlags_000629AD(0x200000);
                            AI_ActorEvent_000A54E5(a, 0x2A, v, 0x800000, 0, 0, 0);
                            if (a->ai != NULL) {
                                a->ai->fightAI->AddMoodLayer(0xD8, true);
                                AI_ActorEvent_000A54E5(a, 0x33, v, 0xD8, 0, 0, 0);
                            }
                        }
                    }
                }
            }
        }
        f32 frac = distSq / r;
        f32 dmg = damage;
        SX2AI_OPAQUE(source);
        if (source != NULL && source->m_3F8 != NULL && source->m_3F8->header != NULL)
            dmg = (f32)(AI_Stat_00021E6B(source->m_3F8->header, 0x16) * (x87)damage);
        f32 k = 1.0f - frac;
        f32 v = k * dmg;
        if (minDamage > v)
            v = minDamage;
        if ((SX2AIActor*)gp->playerActor == a)
            v = v * playerScale;
        else
            v = v * otherScale;
        SX2AIActorAI* ai = a->ai;
        s32 amount = (s32)(v * 0.0099999998f);
        if (ai != NULL) {
            f32 s = (f32)AI_ScaledStat_00083485(a);
            if (s > 0.0f)
                amount = (s32)((1.0f - s) * (f32)amount);
            if (avoided)
                amount = (s32)((1.0f - (f32)ai->fightAI->m_56 * 0.0099999998f) * (f32)amount);
        }
        s32 cls = source->typeInfo->m_2C;
        if (cls != 0xF) {
            SX2AIActor* pl = (SX2AIActor*)g_gamePointers->playerActor;
            if (a != pl || cls != 0x10 || ((pl->ai->m_5D4 & 0x800000) && !(pl->ai->m_5D4 & 0x100)))
                Actor_Hurt_000B65AB(g_hurtType_002D0668, ai, &amount);
        }
        SX2AIBlast* blast;
        if (source->m_438 != NULL && (blast = source->m_438->blast) != NULL &&
            a == (SX2AIActor*)g_gamePointers->playerActor) {
            f32 kk = k;
            Pad_Rumble_0003A682(blast->m_58, blast->m_5C * k, blast->m_60, blast->m_64 != 0, 0);
            f32 z;
            if (source->typeInfo->m_2C == 0xF && 135.0f > angle && angle > -225.0f)
                z = 25500.0f;
            else
                z = 0.0f;
            f32 x = blast->m_5C * kk;
            ((SX2AIShake*)((u8*)*(void**)((u8*)g_aiViewport_002EEC5C + 0x4BC) + 0x94))
                ->Start_000A9FDA(x * 10.0f, x * 100.0f, z, blast->m_60);
        }
    }
}

PON_REF(0x000AF515, &SX2AIActor::Fn_000AF515);

// The RIM command ActorImpulse (gameRimExeAI.cpp's name): a push of `radius`
// from `source` (or `center`) on every actor with an AI (only the player when
// `playerOnly`; not the player when `skipPlayer` or gamepointers' first byte
// has 0x10; not those `source`'s 0x000AF515 accepts when `checkSource`): the
// actor gets the push direction (+0x114) and the angle it came from, is
// knocked over (message 0x931 beyond half the radius unless its brain's
// +0x334 bit 22 is set, 0x63B within it) unless its FightAI avoids it, and
// takes damage as in AI_Explosion unless `damage` is -1 (`damageForPlayer`,
// unless -1, replaces it for the player and every actor after it). Returns
// the player's falloff (1 - distance^2 / radius^2), 0 if not reached.
// PON_FIXTURE push: poke=0x4000014C:{0x41000000|0x41000000|0} poke=0x40000144:{0x41000000|0}
// PON_FIXTURE push: poke=0x41000080:{0x41100000|0} poke=0x41100080:0 poke=0x41000178:{0x41200000|0x41200000|0}
// PON_FIXTURE push: poke=0x41100178:0x41300000 poke=0x40100144:0x41400000 poke=0x401003F8:{0x41500000|0}
// PON_FIXTURE push: poke=0x4150016C:{0x41600000|0} poke=0x4160005C:0x41700000 poke=0x4100016C:{0x41800000|0}
// PON_FIXTURE push: poke=0x4110016C:0x41800000 poke=0x4180005C:0x41900000 stub=0x0009C2D5:{0|1|0}
// PON_FIXTURE push: poke=0x41200680:{0|0x41300000} poke=0x41200684:{0|0|4} poke=0x41300680:0 poke=0x41300684:0
// PON_FIXTURE push: poke=0x410000CC:{0x41200000|0x43480000} poke=0x410000D0:0 poke=0x410000D4:{0|0x42C80000}
// PON_FIXTURE push: poke=0x411000CC:{0x44FA0000|0x40000000|0x3F800000} poke=0x411000D0:0x41200000 poke=0x411000D4:0
// PON_FIXTURE push: poke=0x401000CC:{0|0x3F800000} poke=0x401000D0:{0|0x41200000} poke=0x401000D4:{0|0x42200000}
// PON_FIXTURE push: execute=0x0011319D execute=0x001132C5 execute=0x00113207
// PON_FIXTURE push: stub=0x000AF083:{0|1|0|1} stub=0x00047263:0x41A00000 poke=0x41A000DC:{0|0x3F800000|0x3F000000}
// PON_FIXTURE push: stub=0x001F91A8:f{10|100|7} out=0x00022DA9:0@0:{0x3F800000|0|0xBF800000} out=0x00022DA9:0@4:{0|0x3F800000}
// PON_FIXTURE push: stub=0x00112D1D:f{10|200|-200|400|-500|90|-100} stub=0x000AF0A2:{0|0|1|0}
// PON_FIXTURE push: poke=0x41200864:0x41B00000 poke=0x41300864:0x41B00000 poke=0x41B00054:{0x00003200|0|0x00501400|0x000A7F00}
// PON_FIXTURE push: stub=0x0004BDF5:{10|70|40} stub=0x00097D67:{0|1|0} poke=0x41000498:{1|1|0} poke=0x41100498:1
// PON_FIXTURE push: poke=0x41900334:{0|0x400000|0} poke=0x002EEC54:0x41E00000 poke=0x41E00144:{0x41000000|0x41100000|0}
// PON_FIXTURE push: poke=0x41E00000:{0|0x10|0} stub=0x000AF515:{0|1|0}
// PON_FIXTURE push: stub=0x00021E6B:f{1.5|0.5|1} stub=0x00083485:f{0|0.25|-1|0.5} deref=0x000B65AB:2:4
// PON_TEST: args=0x40000000,{0x40100000|0x40100000|0},{0x43480000|0x447A0000|0x41200000},{0x42C80000|0x41200000|0xBF800000},{0|0x41200000},{0|0x42C80000},{0x40A00000|0},{-1|-1|50},{0|0|1},{0x41A00000|0x40A00000|0x7F7FFFFF},{0x3F800000|0x40000000},{0x3F000000|0x3F800000},{0|0|1|0x100},{0|1|0}
// PON_TEST: ret=double seeds=768 use=push
PON_FUNC(0x0008CBAB) f32 AI_ActorImpulse(GamePointers* gp, SX2AIActor* source, f32 radius, f32 damage, Vec3 center,
                                         s32 damageForPlayer, bool playerOnly, f32 minDamage, f32 playerScale,
                                         f32 otherScale, bool skipPlayer, bool checkSource) {
    f32 result = 0.0f;
    for (SX2AIActor* a = (SX2AIActor*)gp->m_14C; a != NULL; a = a->next) {
        if (playerOnly && a != (SX2AIActor*)g_gamePointers->playerActor)
            continue;
        if (a->ai == NULL)
            continue;
        f32 r = radius;
        f32 r2 = radius * 0.5f;
        u8 skip = 0;
        SX2AI_OPAQUE(source);
        if (source != NULL && source->m_3F8 != NULL && source->m_3F8->header != NULL && a->header != NULL &&
            a->m_498 && !source->m_3F8->header->brain->Hates_0009C2D5(a->header->brain) && a->ai->m_684 == NULL &&
            a->ai->m_680 == NULL) {
            r = radius * 0.75f;
            r2 = r2 * 0.75f;
        }
        r = r * r;
        r2 = r2 * r2;
        if (skipPlayer && a == (SX2AIActor*)g_gamePointers->playerActor)
            skip = 1;
        SX2AI_OPAQUE(source);
        if (checkSource && source != NULL && source->Fn_000AF515(a))
            skip = 1;
        if (a == (SX2AIActor*)g_gamePointers->playerActor && (*(u8*)g_gamePointers & 0x10))
            skip = 1;
        if (skip)
            continue;
        Vec3 d;
        Vec3 c;
        Vec3* pos = &a->pos;
        SX2AI_OPAQUE(source);
        if (source != NULL) {
            Vec3_SubTo(&d, pos, &source->pos);
            c = source->pos;
        } else {
            Vec3_SubTo(&d, pos, &center);
            c = center;
        }
        f32 distSq = (f32)Vec3_LengthSq(&d);
        if (distSq == 0.0f)
            distSq = 1.0f;
        if (!(r > distSq))
            continue;
        if (a->IsPlayer_000AF083()) {
            Vec3 to;
            to.x = pos->x;
            to.y = a->pos.y + 100.0f;
            to.z = a->pos.z;
            SX3Collide* hit = SX2AI_Sweep_00047263(&c, &to, 0.0f, 0, 1, 0, NULL, 0xF001, 0x20001000, 0, 0, 0, 0);
            if (hit->firstT > 0.0f) {
                Vec3 dir;
                dir.x = to.x - c.x;
                dir.y = to.y - c.y;
                dir.z = to.z - c.z;
                dir.Normalize_00023E46();
                dir.y = dir.y * 25.0f;
                dir.x = dir.x * 25.0f;
                dir.z = dir.z * 25.0f;
                to.x = pos->x + dir.x;
                to.y = a->pos.y;
                to.z = a->pos.z + dir.z;
                hit = SX2AI_Sweep_00047263(&c, &to, 0.0f, 0, 1, 0, NULL, 0xF001, 0x20001000, 0, 0, 0, 0);
                if (hit->firstT > 0.0f) {
                    to.x = pos->x - dir.x;
                    to.y = a->pos.y;
                    to.z = a->pos.z - dir.z;
                    hit = SX2AI_Sweep_00047263(&c, &to, 0.0f, 0, 1, 0, NULL, 0xF001, 0x20001000, 0, 0, 0, 0);
                    if (hit->firstT > 0.0f)
                        continue;
                }
            }
        }
        Vec3_Scale(&d, (f32)((x87)1.0f / sqrt((f64)distSq)));
        Vec2 back;
        back.x = 0.0f - d.x;
        back.y = 0.0f - d.z;
        Vec2 face;
        AI_FlatFacing_00022DA9(&face, a);
        f32 angle = (f32)Vec2_SignedAngleDegrees(&back, &face);
        while (angle > 180.0f)
            angle -= 360.0f;
        while (-180.0f > angle)
            angle += 360.0f;
        a->m_114.x = d.x;
        a->m_114.y = 0.75f;
        a->m_114.z = d.z;
        a->ai->m_6A0 = angle;
        a->ai->m_6A8 = angle;
        a->ai->m_69C = angle;
        u8 avoided = 0;
        if (a->Fn_000AF0A2()) {
            avoided = 1;
        } else {
            f32 chance = (f32)a->ai->fightAI->m_55;
            if (chance > 0.0f && chance > (f32)AI_RandomRange_0004BDF5(0, 0x50) &&
                (avoided = a->header->brain->Fn_00097D67(source)) != 0) {
                a->m_A0 |= 0x80000;
            } else {
                s32 id;
                if (distSq > r2) {
                    if (a->header->brain->m_334 & 0x400000)
                        goto hurt;
                    id = 0x931;
                } else {
                    id = 0x63B;
                }
                a->ai->Fn_0008000B(id, 0, 0, 0);
                SX2AIActorAI* master = (SX2AIActorAI*)a->ai->m_680;
                if (master != NULL)
                    master->Fn_0008000B(id, 0, 0, 0);
            }
        }
    hurt:
        if (damageForPlayer != -1 && a == (SX2AIActor*)g_gamePointers->playerActor)
            damage = (f32)damageForPlayer;
        f32 k = 1.0f - distSq / r;
        f32 dmg = k * damage;
        SX2AI_OPAQUE(source);
        if (source != NULL && source->m_3F8 != NULL && source->m_3F8->header != NULL)
            dmg = (f32)(AI_Stat_00021E6B(source->m_3F8->header, 0x16) * (x87)dmg);
        if (minDamage > dmg)
            dmg = minDamage;
        if ((SX2AIActor*)gp->playerActor == a)
            dmg = dmg * playerScale;
        else
            dmg = dmg * otherScale;
        SX2AIActorAI* ai = a->ai;
        s32 amount = (s32)(dmg * 0.0099999998f);
        if (ai != NULL) {
            f32 s = (f32)AI_ScaledStat_00083485(a);
            if (s > 0.0f)
                amount = (s32)((1.0f - s) * (f32)amount);
            if (avoided)
                amount = (s32)((1.0f - (f32)ai->fightAI->m_56 * 0.0099999998f) * (f32)amount);
        }
        if (a == (SX2AIActor*)g_gamePointers->playerActor)
            result = k;
        if (damage != -1.0f)
            Actor_Hurt_000B65AB(g_hurtType_002D0668, ai, &amount);
    }
    return result;
}

// ---- melee and bookkeeping (aiheader methods) --------------------------------------------------

PON_REF(0x000836DE, &SX2AIHeader::CanActAlone);
PON_REF(0x00083B15, &SX2AIHeader::Flinch);
PON_REF(0x0008790F, &SX2AIHeader::MeleeOff);
PON_REF(0x0005E7F1, &SX2AIActorAI::StartFight_0005E7F1);
PON_REF(0x0006FB8A, &SX2AIActorAI::UpdateFightAI_0006FB8A);
PON_REF(0x0009C298, &SX3AIBrain::Notify_0009C298);
PON_REF(0x0009BF82, &SX3AIBrain::ClearFlags_0009BF82);
PON_REF(0x00097B2A, &SX3AIBrain::Fn_00097B2A);
PON_REF(0x00097945, &SX3AIBrain::SetMove_00097945);
PON_REF(0x0009AA64, &SX3AIBrain::Event_0009AA64);
PON_REF(0x00097EE0, &SX3AIBrain::Fn_00097EE0);
PON_REF(0x0009C11E, &SX3AIOpinions::Remove_0009C11E);
PON_REF(0x0009C457, &SX3AIOpinions::Add_0009C457);
PON_REF(0x0009C570, &SX3AIOpinions::Fn_0009C570);
bool AI_Bark_0008309E(SX2AIActor* actor, s32 event, SX2AIActor* target, s32 a4, BOOL noWait);   // AIHeader.cpp
PON_REF(0x0008309E, &AI_Bark_0008309E);
void RimTrace(const char* fmt, ...);        // 0x00117227
PON_REF(0x00117227, &RimTrace);

// .bss of SX2AI.cpp (statics of its functions, in address order; AIHeader.cpp's end at 0x002FBE3E).
PON_DATA(0x002FBE40) s32 g_aiNoMelee;       // UpdateMelee: while set the fight mode keeps "no melee"

// Puts the actor into melee with `target` (unless the brain's +0x330 bit 21
// forbids it; a new target only unless blocked by bit 10): the brain's
// navigation is told (0x00097B2A), its movement stopped when not busy, the
// FightAI started, and bark 7 played.
// PON_FIXTURE melee: poke=0x4F00015C:0x40000000 poke=0x40000330:{0|0x200000|0} poke=0x4F0002B4:{0x40100000|0|0x40200000}
// PON_FIXTURE melee: poke=0x40000084:{0|0x400|0} poke=0x4000008C:{0|0|0x400} poke=0x40000008:{0|0x100|0xF00|0x1000}
// PON_FIXTURE melee: poke=0x4F000160:0x40300000 poke=0x40300178:0x40400000 poke=0x404005D4:{0|0x80|0x81}
// PON_TEST: conv=thiscall this=0x4F000100 args={0x40100000|0|0x40500000} ret=void seeds=128 use=melee
PON_FUNC(0x0008D271) void SX2AIHeader::EnterMelee(SX2AIActor* target) {
    SX3AIBrain* b = brain;
    if (b->m_330 & 0x200000)
        return;
    if (target != NULL && m_1B4 != target) {
        if (AI_Blocked(b, 10))
            return;
        SetTarget(target, false);
    }
    brain->Fn_00097B2A(1, 0);
    if (!(brain->flags & 0xF00))
        brain->SetMove_00097945(0, 0, 0);
    actor->ai->StartFight_0005E7F1();
    if (actor->ai->m_5D4 & 0x80)
        actor->m_A0 |= 0x1000;
    AI_Bark_0008309E(actor, 7, NULL, 0, 0);
}

// Enters melee with `target` when the actor may act alone, its melee state
// (+0x315) is not 0 or 10, the brain is not in state 3 or forbidding melee,
// it has a reach or vortex, is not held back (+0x33C with block 13, unless
// state +0x314 is 5) and has courage. Returns whether it did.
// PON_FIXTURE trymelee: stub=0x000836DE:{1|1|0|1} poke=0x4F000414:{0x0501|0x0A01|0x0105|0x0001|0x0201}
// PON_FIXTURE trymelee: poke=0x4F00015C:0x40000000 poke=0x400002A8:{0|3|1|0} poke=0x40000330:{0|0x200000|0}
// PON_FIXTURE trymelee: poke=0x4F000418:{0|0x43700000|0x7FC00000} poke=0x4F00041C:{0|0x43F50000|0}
// PON_FIXTURE trymelee: poke=0x4000033C:{0|1|0x100|1} poke=0x40000084:{0|0x2000|0} poke=0x4000008C:{0x2000|0}
// PON_FIXTURE trymelee: poke=0x40000238:{0x3C28|0|0x3C01}
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr ret=bool seeds=192 use=trymelee
PON_FUNC(0x0008D319) bool SX2AIHeader::TryMelee(SX2AIActor* target) {
    if (!CanActAlone())
        return false;
    u8 s = m_315;
    if (s == 0 || s == 10)
        return false;
    SX3AIBrain* b = brain;
    if (b->state == 3 || (b->m_330 & 0x200000))
        return false;
    if (m_318 == 0.0f && m_31C == 0.0f)
        return false;
    if (b->m_33C != 0 && AI_Blocked(b, 13) && m_314 != 5)
        return false;
    if (b->courageFlag == 0)
        return false;
    EnterMelee(target);
    return true;
}

// Per-update melee: leaves melee in brain state 3 (fight mode 3); otherwise
// complains about actors without reach and vortex, and runs the FightAI in
// mode 1 (attack), 2 (defend: blocked by bit 13, busy moving or acting) or 3
// (both), 0 when neither; mode 3 also when the actor acted in the last update.
// PON_FIXTURE upmelee: poke=0x4F00015C:0x40000000 poke=0x400002A8:{0|3|1|0} stub=0x00083751:{0|1|1}
// PON_FIXTURE upmelee: poke=0x4F000418:{0|0x43700000|0x7FC00000} poke=0x4F00041C:{0|0x43F50000|0}
// PON_FIXTURE upmelee: poke=0x40000084:{0|0x2000|0x8000000|0} poke=0x4000008C:{0|0x8000000|0x2000|0}
// PON_FIXTURE upmelee: poke=0x40000490:{1|2|1} poke=0x40000494:{1|1} poke=0x40000008:{0|0x300|0|0}
// PON_FIXTURE upmelee: poke=0x4000033C:{0|1|0} poke=0x4F000414:{0x0500|0x0100} poke=0x002FBE40:{0|0|1}
// PON_FIXTURE upmelee: poke=0x4F000160:0x40300000 poke=0x40300178:0x40400000
// PON_TEST: conv=thiscall this=0x4F000100 ret=bool seeds=256 use=upmelee
PON_FUNC(0x0008D3C5) bool SX2AIHeader::UpdateMelee() {
    if (brain->state == 3) {
        MeleeOff(0);
        actor->ai->UpdateFightAI_0006FB8A(3);
        return false;
    }
    if (m_318 == 0.0f && m_31C == 0.0f) {
        RimTrace("A character that should not be able to enter melee is in melee. d'oh!\n");
        MeleeOff(0);
    }
    SX3AIBrain* b = brain;
    u8 attack = 0;
    if (AI_Blocked(b, 27))
        attack = 1;
    u8 defend;
    if (AI_Blocked(b, 13) || b->m_490 != b->m_494)
        defend = 1;
    else
        defend = 0;
    if (b->flags & 0xF00) {
        defend = 1;
        attack = 1;
    }
    if (b->m_33C != 0 && m_315 != 5)
        attack = 1;
    if (g_aiNoMelee != 0)
        attack = 0;
    s32 mode = 0;
    if (attack)
        mode = defend ? 3 : 1;
    else if (defend)
        mode = 2;
    if (!IsRecent(1))
        mode = 3;
    actor->ai->UpdateFightAI_0006FB8A(mode);
    return true;
}

// Drops every reference the header keeps to `who` (target, preferred and
// second targets, +0x1D8/+0x1DC, the pickup it goes for, the brain's opinion,
// head tracking, the brain's +0x6D0 link, +0x310 and the actor's bark target).
// PON_FIXTURE forget: poke=0x4F0002B4:{0x40000000|0|0x40000000} poke=0x4F0002B8:{0|0x40000000|0x40100000}
// PON_FIXTURE forget: poke=0x4F0002BC:{0x40000000|0} poke=0x4F0002D8:{0x40000000|0} poke=0x4F0002DC:{0|0x40000000}
// PON_FIXTURE forget: poke=0x4F00040C:{0x40000000|0} poke=0x4F00015C:{0x40200000|0x40200000|0} poke=0x4000016C:0x40300000
// PON_FIXTURE forget: poke=0x4F000188:{0x40000000|0|0x40000000} poke=0x4F000190:{4|2|4} poke=0x4F000194:{4|0|1}
// PON_FIXTURE forget: poke=0x402006DA:{1|0|2|1} poke=0x402006D0:{0x40000000|0x40000000|0} poke=0x4F000410:{0x40000000|0}
// PON_FIXTURE forget: poke=0x40200008:{0x200000|0} poke=0x4F000160:0x40400000 poke=0x404004B8:{0x40000000|0}
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000000 ret=void seeds=192 use=forget
PON_FUNC(0x0008D4EE) void SX2AIHeader::Forget(SX2AIActor* who) {
    if (m_1B4 == who) {
        brain->Event_0009AA64(0xA, 0, NULL, NULL);
        SetTarget(NULL, true);
    }
    SX2AIActor* t = m_1B8;
    if (t == NULL)
        t = m_1B4;
    if (t == who)
        m_1B8 = NULL;
    if (m_1BC == who)
        m_1BC = NULL;
    if (m_1D8 == who)
        m_1D8 = NULL;
    if (m_1DC == who)
        m_1DC = NULL;
    if (m_30C == who)
        brain->SetMove_00097945(0, 0, 0);
    SX3AIBrain* b = brain;
    SX2AI_OPAQUE(b);
    if (b != NULL)
        b->opinions.Remove_0009C11E(who->header);
    if (lookActor == who) {
        s32 mode = headMode;
        lookActor = NULL;
        if (mode == 4) {
            headSaved = 0;
            headMode = 0;
        }
        if (headSaved == 4)
            headSaved = 0;
    }
    b = brain;
    u8 c = b->m_6DA;
    if (c != 0 && c == 1 && b->m_6D0 == who) {
        b->m_6D0 = NULL;
        b->m_6CC = 0;
        b->m_6DA = 0;
    }
    if (m_310 == who) {
        m_310 = NULL;
        if (brain->flags & 0x200000)
            brain->Fn_00097EE0();
    }
    if (actor->barkTarget == who) {
        actor->barkTarget = NULL;
        actor->barkTime = 0;
        actor->barkWaiting = 0;
        actor->barkEvent = 0;
    }
}

// The actor was attacked by `attacker` (second argument unused): unless dead
// or ignoring it (AI +0x5D6 bit 6), a non-allied attacker is remembered
// (+0x1F0), targeted when there is none, and flinched from; the brain's
// flags 8 and 0x20 are cleared; an attacker of another, non-allied faction
// sets +0x1F8 to the level time, the AI's +0x5D6 bit 0 and, with option
// 0x4000, the virtual pad bits 0x1010.
// PON_FIXTURE attacked: poke=0x4F000160:0x40000000 poke=0x40000498:{1|1|0|1} poke=0x40000178:{0x40100000|0x40100000|0}
// PON_FIXTURE attacked: poke=0x401005D4:{0|0x400000|0} poke=0x4020016C:{0x40300000|0x40300000|0}
// PON_FIXTURE attacked: poke=0x4030005C:0x40400000 poke=0x4F00015C:0x40500000 stub=0x0009C298:{0|1|0|0}
// PON_FIXTURE attacked: poke=0x4F0002B4:{0|0x40600000} poke=0x40500084:{0|0x400|0} poke=0x4050008C:0
// PON_FIXTURE attacked: poke=0x40500008:{0|0x10} poke=0x40500088:{0|8|0x20|0x28} poke=0x40500098:{1|2}
// PON_FIXTURE attacked: poke=0x40400098:{1|3} poke=0x40500330:{0x4000|0} poke=0x002EEC54:0x40700000 poke=0x407006B0:{77|5}
// PON_TEST: conv=thiscall this=0x4F000100 args={0x40200000|0x40200000|0},int ret=void seeds=192 use=attacked
PON_FUNC(0x0008D61F) void SX2AIHeader::OnAttacked(SX2AIActor* attacker, s32 unused) {
    if (!actor->m_498)
        return;
    SX2AIActorAI* ai = actor->ai;
    if (ai == NULL || (ai->m_5D4 & 0x400000))
        return;
    SX2AI_OPAQUE(attacker);
    if (attacker != NULL && attacker->header != NULL && !brain->Notify_0009C298(attacker->header->brain)) {
        SX2AIActor* t = m_1B4;
        m_1F0 = attacker;
        if (t == NULL && !AI_Blocked(brain, 10))
            SetTarget(attacker, false);
        if (!(brain->flags & 0x10))
            Flinch(attacker->header, 8);
    }
    if (brain->m_88 & 8)
        brain->ClearFlags_0009BF82(8);
    if (brain->m_88 & 0x20)
        brain->ClearFlags_0009BF82(0x20);
    SX3AIBrain* other = attacker->header->brain;
    SX3AIBrain* b = brain;
    if (b->faction == other->faction)
        return;
    if (b->Notify_0009C298(other))
        return;
    m_1F8 = SX2AI_LevelTime();
    actor->ai->m_5D4 |= 0x10000;
    b = brain;
    if (b->m_330 & 0x4000)
        b->pad |= 0x1010;
}

// `other` was seen attacking (hypothesis): the brain remembers it (opinion
// record with its position, 10), the actor flinches, and without a target
// (and not blocked by bit 10) targets it and sets brain flag 2.
// PON_FIXTURE seen: poke=0x40000060:0x40100000 poke=0x401000CC:0x3F800000 poke=0x401000D0:0x40000000
// PON_FIXTURE seen: poke=0x401000D4:0x40400000 poke=0x4F00015C:0x40200000 poke=0x40200084:{0|0x400|0}
// PON_FIXTURE seen: poke=0x4020008C:{0|0|0x400} poke=0x4F0002B4:{0|0x40300000|0}
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000000 ret=void seeds=128 use=seen
PON_FUNC(0x0008D745) void SX2AIHeader::OnSeenAttack(SX2AIHeader* other) {
    brain->opinions.Add_0009C457(other, other->actor->pos, 10, 0);
    brain->opinions.Fn_0009C570(other);
    Flinch(other, 10);
    if (!AI_Blocked(brain, 10) && m_1B4 == NULL) {
        SetTarget(other->actor, false);
        brain->SetFlags_000629AD(2);
    }
}

PON_REF(0x0002E030, &SX2AIHeader::YawTo_0002E030);
PON_REF(0x000833DF, &SX2AIActor::ChestHeight_000833DF);
PON_REF(0x00098C1E, &SX3AIBrain::TargetVector_00098C1E);

// Looks at `p`: the look vector (+0x250), its length, the yaw to it, the
// resulting heading and the pitch (90 - its angle to the up axis).
// PON_FIXTURE look: stub=0x0008444F:0x40000000 poke=0x40000000:{0|0x41200000} poke=0x40000004:{0|0x3F800000}
// PON_FIXTURE look: poke=0x40000008:{0|0xC1200000} poke=0x4F000160:0x40100000
// PON_FIXTURE look: stub=0x00023E46:f{10|0|3.5} stub=0x0002E030:f{45|-30.25|180} stub=0x00022DA9:0x40200000
// PON_FIXTURE look: stub=0x00112CEF:f{10|-170.5|0} stub=0x00023F1D:f{0|1.5|3.1}
// PON_TEST: conv=thiscall this=0x4F000100 args={0x41200000|0},{0x42C80000|0x3F800000},{0|0xC2480000} ret=void
// PON_TEST: seeds=128 use=look
PON_FUNC(0x0008D7D5) void SX2AIHeader::SetLookPoint(Vec3 p) {
    Vec3 d;
    Vec3* pos = GetPosition(&d);
    f32 x = p.x - pos->x;
    f32 y = p.y - pos->y;
    f32 z = p.z - pos->z;
    lookVector.x = x;
    lookVector.y = y;
    lookVector.z = z;
    d.x = x;
    d.y = lookVector.y;
    d.z = z;
    lookDistance = (f32)d.Normalize_00023E46();
    m_244 = (f32)YawTo_0002E030(&p);
    Vec2 tmp;
    lookHeading = (f32)(AI_FlatFacing_00022DA9(&tmp, actor)->HeadingDegreesUnit() + (x87)m_244);
    lookPitch = (f32)((x87)90.0f - Acos_00023F1D(d.y) * (x87)57.2957763671875f);
}

// Updates the look point: without a target 1000 units ahead of the actor
// (the player keeps its point); the player looks at the target; others at
// where their brain believes the target is (also kept for the current
// target), else 1000 units ahead (kept without looking). The look point is
// raised by the target's chest height.
// PON_FIXTURE uplook: poke=0x4F000160:0x40000000 stub=0x000AF083:{0|1|0} poke=0x40000060:{0x3F800000|0}
// PON_FIXTURE uplook: poke=0x40000064:{0|0x3F000000} poke=0x40000068:{0xBF800000|0x3F800000}
// PON_FIXTURE uplook: poke=0x4F0002C0:0x41200000 poke=0x4F0002C4:0x41A00000 poke=0x4F0002C8:0x41F00000
// PON_FIXTURE uplook: stub=0x0008444F:0x40100000 poke=0x40100000:0x42C80000 poke=0x40100004:0x40000000 poke=0x40100008:0
// PON_FIXTURE uplook: poke=0x402000CC:0x40400000 poke=0x402000D0:0x40800000 poke=0x402000D4:0x40A00000
// PON_FIXTURE uplook: poke=0x4020016C:0x40300000 poke=0x4F00015C:0x40400000 stub=0x00098C1E:{1|0|1}
// PON_FIXTURE uplook: out=0x00098C1E:1@0:{0x3F800000|0x42C80000} out=0x00098C1E:1@4:0x40000000 out=0x00098C1E:1@8:0
// PON_FIXTURE uplook: poke=0x4F0002B4:{0x40200000|0} stub=0x000833DF:f{100|62.25|0}
// PON_TEST: conv=thiscall this=0x4F000100 args={0|0x40200000|0x40200000} ret=void seeds=192 use=uplook
PON_FUNC(0x0008D896) void SX2AIHeader::UpdateLook(SX2AIActor* target) {
    if (target == NULL) {
        if (actor->IsPlayer_000AF083()) {
            SetLookPoint(lookPoint);
            return;
        }
        SX2AIActor* a = actor;
        lookPoint.x = 0.0f - a->matrix[2][0];
        lookPoint.z = 0.0f - a->matrix[2][2];
        lookPoint.y = 0.0f - a->matrix[2][1];
        lookPoint.x = lookPoint.x * 1000.0f;
        lookPoint.y = lookPoint.y * 1000.0f;
        lookPoint.z = lookPoint.z * 1000.0f;
        Vec3 tmp;
        Vec3* pos = GetPosition(&tmp);
        lookPoint.x = pos->x + lookPoint.x;
        lookPoint.y = pos->y + lookPoint.y;
        lookPoint.z = pos->z + lookPoint.z;
        SetLookPoint(lookPoint);
        return;
    }
    Vec3 p = lookPoint;
    if (actor->IsPlayer_000AF083()) {
        p = target->pos;
    } else if (!brain->TargetVector_00098C1E(target->header, &p)) {
        SX2AIActor* a = actor;
        Vec3 v;
        v.x = (0.0f - a->matrix[2][0]) * 1000.0f;
        v.y = (0.0f - a->matrix[2][1]) * 1000.0f;
        v.z = (0.0f - a->matrix[2][2]) * 1000.0f;
        Vec3 tmp;
        Vec3* pos = GetPosition(&tmp);
        f32 x = v.x + pos->x;
        f32 y = pos->y + v.y;
        f32 z = pos->z + v.z;
        lookPoint.x = x;
        lookPoint.y = y;
        lookPoint.z = z;
        return;
    } else if (target == m_1B4) {
        lookPoint = p;
    }
    p.y = (f32)(target->ChestHeight_000833DF() + (x87)p.y);
    SetLookPoint(p);
}

// ---- engaging, path nodes, corridors -----------------------------------------------------------

PON_REF(0x000844BD, &SX2AIHeader::GetEyePosition);
PON_REF(0x00088911, &SX2AIHeader::AngleTo);
PON_REF(0x00097D02, &SX3AIBrain::Event_00097D02);
PON_REF(0x00099E77, &SX3AIBrain::GoTo_00099E77);
bool Actor_CanReach_00083602(SX2AIActor* a, SX2AIActor* b, s32 range, bool fallback);   // AIHeader.cpp
PON_REF(0x00083602, &Actor_CanReach_00083602);
struct SX2AIPathNode* PathNext_000A2980(struct SX2AIPathNode* node, struct SX2AIPathNode* prev);   // SX3NavMesh.cpp
PON_REF(0x000A2980, &PathNext_000A2980);
x87 AI_WrapDegrees_00017DEF(f32 degrees);       // into -180..180, in ST0
PON_REF(0x00017DEF, &AI_WrapDegrees_00017DEF);
bool AI_ActorAnim_000AC5A0(SX2AIActor* actor, s32 id, s32 a3);    // plays animation `id` (hypothesis); false when not
PON_REF(0x000AC5A0, &AI_ActorAnim_000AC5A0);
void AI_SetCorridorSlot_0008574C(SX2AIHeader* h, s32 slot);    // AIHeader.cpp
PON_REF(0x0008574C, &AI_SetCorridorSlot_0008574C);
bool Actor_WeaponCheck_00049DAC(SX2AIActor* actor);    // WeaponStats.cpp
PON_REF(0x00049DAC, &Actor_WeaponCheck_00049DAC);

// A path node (0x3C bytes per AIHeader.h): position at +0x38.
struct SX2AIPathNode {
    u8 m_00[0x38];
    Vec3 pos;                   // 0x38
};

// Whether the actor can engage `t`: not a disabled one (+0x88 bit 4), not the
// unreachable player (debugsettings +0xF4), not blocked by bit 0; unless the
// brain's option 1 is set, `t` must lie within the field of view (+0xC8
// degrees, 12 more while flinched) except when it is the target being
// tracked (brain flags 0x10 and 2 without 8); option 2 then accepts at once,
// else `t` must lie within +0xC0 and be reachable (Actor_CanReach, range 3).
// PON_FIXTURE engage: poke=0x40000088:{0|4|0} poke=0x002EF594:0x40100000 poke=0x401000F4:{0|1|0}
// PON_FIXTURE engage: poke=0x002EEC54:0x40200000 poke=0x40200144:{0x40000000|0} poke=0x4F00015C:0x40300000
// PON_FIXTURE engage: poke=0x40300084:{0|1|0|0} poke=0x4030008C:{0|0|0x100|0} poke=0x40300330:{0|1|2|0|3}
// PON_FIXTURE engage: poke=0x40300008:{0|0x12|0x1A|0x10|2} poke=0x4F0002B4:{0x40000000|0}
// PON_FIXTURE engage: poke=0x4000016C:0x40400000 out=0x000844BD:0@0:0x3F800000 out=0x000844BD:0@4:0x40000000
// PON_FIXTURE engage: out=0x000844BD:0@8:0x40400000 stub=0x00088911:f{10|-70|60.5|nan|-200}
// PON_FIXTURE engage: poke=0x4F0001C8:{0x427C0000|0x42C80000} poke=0x4F0001C0:{0x45FA0000|0x41200000}
// PON_FIXTURE engage: poke=0x4F000160:0x40500000 stub=0x00017DC0:f{100|1e9|64000000} stub=0x00083602:{1|0|1}
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000000 ret=bool seeds=256 use=engage
PON_FUNC(0x0008DB0C) bool SX2AIHeader::CanEngage(SX2AIActor* t) {
    if (t->m_88 & 4)
        return false;
    if (*(s32*)((u8*)g_debugSettings + 0xF4) != 0 && t == (SX2AIActor*)g_gamePointers->playerActor)
        return false;
    SX3AIBrain* b = brain;
    if (((u8)b->m_8C | (u8)b->m_84) & 1)
        return false;
    if (!(b->m_330 & 1)) {
        u32 f = b->flags;
        if (!((f & 0x10) && (f & 2) && t == m_1B4 && !(f & 8))) {
            Vec3 eye;
            t->header->GetEyePosition(&eye);
            x87 angle = AngleTo(eye);
            f32 limit = m_C8;
            if (brain->flags & 0x10)
                limit = m_C8 + 12.0f;
            if (!((x87)limit > fabs((f64)angle)))
                return false;
        }
    }
    if (brain->m_330 & 2)
        return true;
    f32 r = reach;
    if (Vec3_DistanceSq_00017DC0(&actor->pos, &t->pos) > (x87)r * r)
        return false;
    return Actor_CanReach_00083602(actor, t, 3, false) ? true : false;
}

// Moves on to path node `node`: the next node after it becomes the target
// node (+0x25C its position), the yaw to it is the actor's turn (+0xAC), its
// heading is kept wrapped (+0x240), animation 0x327B is requested and the
// brain gets event 3.
// PON_FIXTURE node: stub=0x000A2980:0x40000000 poke=0x40000038:{0x3F800000|0x41200000} poke=0x4000003C:0x40000000
// PON_FIXTURE node: poke=0x40000040:{0|0xC2C80000} stub=0x0002E030:f{30|-45.5|170} poke=0x4F000160:0x40100000
// PON_FIXTURE node: out=0x00022DA9:0@0:{0x3F800000|0} out=0x00022DA9:0@4:{0|0x3F800000}
// PON_FIXTURE node: stub=0x00112CEF:f{10|175|-90} stub=0x00017DEF:f{40|-170|0} poke=0x4F00015C:0x40200000
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40300000 ret=void seeds=96 use=node
PON_FUNC(0x0008DC29) void SX2AIHeader::SetPathNode(SX2AIPathNode* n) {
    node = n;
    nextNode = PathNext_000A2980(n, NULL);
    nodePos = nextNode->pos;
    Vec3 p = nextNode->pos;
    x87 yaw = YawTo_0002E030(&p);
    m_23C = (f32)yaw;
    actor->turn = (f32)yaw;
    Vec2 facing;
    AI_FlatFacing_00022DA9(&facing, actor);
    m_240 = (f32)AI_WrapDegrees_00017DEF((f32)(facing.HeadingDegreesUnit() + (x87)m_23C));
    AI_ActorAnim_000AC5A0(actor, 0x327B, 0);
    brain->Event_00097D02(3);
}

// Every fourth update (staggered by the AI's number) an armed actor with a
// target moves to the corridor slot towards it: the middle of the slot's
// side plus 30 times the slot's point offset. Unarmed actors that are free
// stop moving instead (returns true). Returns whether a move was made.
// PON_FIXTURE shift: stub=0x00049DAC:{1|0|1|1} poke=0x4F00015C:0x40000000 poke=0x40000084:{0|0x2000|0}
// PON_FIXTURE shift: poke=0x4000008C:0 poke=0x40000008:{0|0x100|0} poke=0x002EEC54:0x40100000
// PON_FIXTURE shift: poke=0x40100004:{4|5|8|1} poke=0x40000094:{0|1|0} poke=0x4F0002B4:{0x40200000|0|0x40200000}
// PON_FIXTURE shift: poke=0x402000CC:0x41200000 poke=0x402000D0:0x41A00000 poke=0x402000D4:0x41F00000
// PON_FIXTURE shift: poke=0x4F0003C8:0x40300000 poke=0x40300038:0x40400000 stub=0x00089A78:{1|2|3|0|-1}
// PON_FIXTURE shift: poke=0x4F000400:{2|1|0} deref=0x00099E77:0:12
// PON_FIXTURE shift: poke=0x40400000:0x3F800000 poke=0x4040000C:0x40000000 poke=0x40400018:0x40400000
// PON_FIXTURE shift: poke=0x40400024:0x40800000 poke=0x40400004:0x41200000 poke=0x40400010:0xC1200000
// PON_FIXTURE shift: poke=0x4040001C:0x3F000000 poke=0x40400028:0x41A00000 poke=0x40400008:0x42C80000
// PON_FIXTURE shift: poke=0x40400014:0x42480000 poke=0x40400020:0x3E800000 poke=0x4040002C:0xC2C80000
// PON_FIXTURE shift: poke=0x40400080:0x3F800000 poke=0x40400090:0xBF800000 poke=0x404000A0:0x3F000000
// PON_FIXTURE shift: poke=0x404000B0:0x40000000 poke=0x40400084:0x3DCCCCCD poke=0x40400094:0
// PON_FIXTURE shift: poke=0x404000A4:0x40400000 poke=0x404000B4:0x3F800000
// PON_TEST: conv=thiscall this=0x4F000100 ret=bool seeds=256 use=shift
PON_FUNC(0x0008DCEE) bool SX2AIHeader::ShiftCorridorSlot() {
    if (!Actor_WeaponCheck_00049DAC(actor) && !AI_Blocked(brain, 13) && !(brain->flags & 0xF00)) {
        brain->SetMove_00097945(0, 0, 0);
        return true;
    }
    if ((*(s32*)((u8*)g_gamePointers + 4) ^ brain->id) & 3)
        return false;
    SX2AIActor* t = m_1B4;
    if (t == NULL)
        return false;
    s32 slot = AI_CorridorSlotFor_00089A78(this, path, t->pos, 0);
    if (slot == corridorSlot || slot == -1)
        return false;
    AI_SetCorridorSlot_0008574C(this, slot);
    SX2AIPathInfo* info = path->info;
    s32 next = (slot + 1) % 4;
    Vec3 mid;
    mid.x = (info->corners[next].x + info->corners[slot].x) * 0.5f;
    mid.y = (info->corners[next].y + info->corners[slot].y) * 0.5f;
    mid.z = (info->corners[next].z + info->corners[slot].z) * 0.5f;
    SX2AIPathPoint* pt = &path->info->points[slot];
    mid.x = pt->x * 30.0f + mid.x;
    mid.y = pt->y * 30.0f + mid.y;
    mid.z = pt->z * 30.0f + mid.z;
    brain->GoTo_00099E77(&mid, 4);
    return true;
}

// ---- cover -------------------------------------------------------------------------------------

PON_REF(0x00098C7F, &SX3AIBrain::Accepts_00098C7F);
bool AI_PathUsable(SX2AIPath* path, SX2AIHeader* h);              // SX2AI.cpp, below (0x00096238)
SX2AIPath* AI_FindPath(SX2AIHeader* h, struct SX2AIZone* team, Vec3 from, Vec3 aim, s32 mode, f32 radius, s32 unused);   // below (0x0009686F)
s32 AI_CorridorSlot_00085205(SX2AIActor* actor);                  // AIHeader.cpp
PON_REF(0x00085205, &AI_CorridorSlot_00085205);

// The point to take cover at: the `hint` path when it is usable and the brain
// accepts its position, else a path found from `from` (or the actor) away
// from the target (or the look point), in `mode` (-1: by the brain's courage:
// 3 from 90, 1 from 60, else 0); the actor enters the path's corridor and the
// result is its corridor slot's point (middle of the slot's side plus 51
// times the slot offset); (0, 0, 0) when there is none.
// PON_FIXTURE cover: out=0x0008444F:0@0:{0x41200000|0} out=0x0008444F:0@4:0x40000000 out=0x0008444F:0@8:0xC1200000
// PON_FIXTURE cover: stub=0x0008444F:0x40000000 poke=0x40000000:0x3F800000 poke=0x40000004:0x40400000 poke=0x40000008:0
// PON_FIXTURE cover: poke=0x4F0002B4:{0x40100000|0} poke=0x401000CC:0x42C80000 poke=0x401000D0:0 poke=0x401000D4:0x41F00000
// PON_FIXTURE cover: poke=0x4F0002C0:0x41000000 poke=0x4F0002C4:0x41100000 poke=0x4F0002C8:0x41200000
// PON_FIXTURE cover: stub=0x00096238:{1|0|1|1} poke=0x40200000:{0|0x100|0} poke=0x40200038:{0x40300000|0x40300000|0}
// PON_FIXTURE cover: poke=0x40200004:0x40A00000 poke=0x40200008:0x40C00000 poke=0x4020000C:0x40E00000
// PON_FIXTURE cover: poke=0x4F00015C:0x40400000 stub=0x00098C7F:{1|0|1} poke=0x40400238:{100|70|30}
// PON_FIXTURE cover: stub=0x0009686F:{0x40200000|0|0x40500000} poke=0x40500038:0x40300000
// PON_FIXTURE cover: poke=0x4F0003C8:{0x40200000|0|0x40500000} poke=0x4F000160:0x40600000 poke=0x406001A0:0x40700000
// PON_FIXTURE cover: stub=0x00085205:{1|3|-1|0} poke=0x40300000:0x3F800000 poke=0x4030000C:0x40000000
// PON_FIXTURE cover: poke=0x40300018:0x40400000 poke=0x40300024:0x40800000 poke=0x40300004:0x41200000
// PON_FIXTURE cover: poke=0x40300010:0xC1200000 poke=0x4030001C:0x3F000000 poke=0x40300028:0x41A00000
// PON_FIXTURE cover: poke=0x40300008:0x42C80000 poke=0x40300014:0x42480000 poke=0x40300020:0x3E800000
// PON_FIXTURE cover: poke=0x4030002C:0xC2C80000 poke=0x40300080:0x3F800000 poke=0x40300090:0xBF800000
// PON_FIXTURE cover: poke=0x403000A0:0x3F000000 poke=0x403000B0:0x40000000 poke=0x40300084:0x3DCCCCCD
// PON_FIXTURE cover: poke=0x40300094:0 poke=0x403000A4:0x40400000 poke=0x403000B4:0x3F800000
// PON_FIXTURE cover: poke=0x40300088:0x3F800000 poke=0x40300098:0x40000000 poke=0x403000A8:0xBF800000 poke=0x403000B8:0
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40800000,{-1|-1|2|0},{0x40200000|0|0x40200000},{0x44160000|0x43480000},{0|0x40900000}
// PON_TEST: ret=ptr seeds=256 use=cover poke=0x40900000:0x41700000 poke=0x40900004:0x41800000 poke=0x40900008:0x41880000
PON_FUNC(0x0008DE6F) Vec3* SX2AIHeader::FindCoverPoint(Vec3* out, s32 mode, SX2AIPath* hint, f32 radius, Vec3* from) {
    SX2AIPath* found = NULL;
    SX2AIPath* p = hint;
    Vec3 tmp;
    GetPosition(&tmp);
    Vec3 src;
    if (from != NULL)
        src = *from;
    else
        src = tmp;
    SX2AIActor* t = m_1B4;
    s32 m = 0;
    Vec3 aim;
    if (t != NULL) {
        aim = lookPoint;
    } else {
        Vec3 tmp2;
        aim = *GetPosition(&tmp2);
    }
    if (hint != NULL) {
        if (AI_PathUsable(hint, this) && !(hint->flags & 0x100) && hint->info != NULL &&
            brain->Accepts_00098C7F(&hint->pos, 4, 0.0f)) {
            found = hint;
        } else {
            p = NULL;
        }
        if (p != NULL)
            goto have;
        src = hint->pos;
    } else if (mode != -1) {
        m = mode;
    } else if (t != NULL) {
        aim = t->pos;
        s8 c = (s8)brain->courageFlag;
        if (c >= 90)
            m = 3;
        else
            m = c >= 60;
    } else {
        Vec3 tmp2;
        aim = *GetPosition(&tmp2);
        m = 0;
    }
    found = AI_FindPath(this, (SX2AIZone*)actor->team, src, aim, m, radius, 2);
have:
    if (found != NULL) {
        if (found != path)
            AI_EnterCorridor(found, actor);
        if (path != NULL) {
            SX2AIActor* a = actor;
            s32 slot = AI_CorridorSlot_00085205(a);
            if (slot != -1) {
                SX2AIPathInfo* info = path->info;
                s32 next = (slot + 1) % 4;
                f32 mx = info->corners[next].x + info->corners[slot].x;
                f32 my = info->corners[next].y + info->corners[slot].y;
                f32 mz = info->corners[next].z + info->corners[slot].z;
                SX2AIPathPoint* pt = &path->info->points[slot];
                out->x = pt->x * 51.0f + mx * 0.5f;
                out->y = pt->y * 51.0f + my * 0.5f;
                out->z = pt->z * 51.0f + mz * 0.5f;
                return out;
            }
            AI_LeavePath_00085D77(found->info, a);
        }
    }
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    return out;
}

PON_REF(0x00089515, &SX2AIHeader::EngageOnPath);
PON_REF(0x00083571, &SX2AIHeader::IsOnCeiling);
PON_REF(0x000691DA, &SX2AIHeader::ExtendTime_000691DA);
PON_REF(0x00086DED, &SX2AIHeader::WantsReload);
PON_REF(0x000853D7, &SX2AIPath::SlotPoint);
PON_REF(0x00099AEB, &SX3AIBrain::EnqueueAt_00099AEB);
PON_REF(0x00097BA6, &SX3AIBrain::HasAction_00097BA6);
PON_REF(0x0009A12C, &SX3AIBrain::Action_0009A12C);
PON_REF(0x00097888, &SX3AIBrain::SetSlot_00097888);
f32 Vec3_CrossSignXZ_000832F9(const Vec3* a, const Vec3* b);    // AIHeader.cpp: +1 / -1
PON_REF(0x000832F9, &Vec3_CrossSignXZ_000832F9);

// Takes cover in the current corridor: engages from it when it can; without
// a slot the brain is sent to the slot towards the target (no cover yet);
// otherwise the cover animation `anim` is played (by default, or for
// 0x2907 / 0x2F41, the one for the side the target is on and whether the
// actor hangs from the ceiling), and the brain is set up for the cover
// (flag 0x20, a random exposure time, a reload if wanted, timers, event 3).
// PON_FIXTURE takecover: poke=0x4F0003C8:{0x40000000|0x40000000|0} stub=0x00089515:{0|0|1}
// PON_FIXTURE takecover: poke=0x4F000160:0x40100000 stub=0x00085205:{-1|2|0} stub=0x00084528:0x40200000
// PON_FIXTURE takecover: out=0x00084528:0@0:0x41200000 out=0x00084528:0@4:0x40000000 out=0x00084528:0@8:0x42C80000
// PON_FIXTURE takecover: stub=0x00089A78:{1|-1|3} poke=0x40000038:0x40300000 poke=0x4F000414:{0x0105|0xFF02}
// PON_FIXTURE takecover: poke=0x40300000:0x3F800000 poke=0x4030000C:0x40000000 poke=0x40300018:0x40400000
// PON_FIXTURE takecover: poke=0x40300024:0x40800000 poke=0x40300004:0x41200000 poke=0x40300010:0xC1200000
// PON_FIXTURE takecover: poke=0x4030001C:0x3F000000 poke=0x40300028:0x41A00000 poke=0x40300008:0x42C80000
// PON_FIXTURE takecover: poke=0x40300014:0x42480000 poke=0x40300020:0x3E800000 poke=0x4030002C:0xC2C80000
// PON_FIXTURE takecover: poke=0x40300090:0x3F800000 poke=0x403000A0:0xBF800000 poke=0x403000B0:0x3F000000
// PON_FIXTURE takecover: poke=0x40300094:0x40000000 poke=0x403000A4:0x3DCCCCCD poke=0x403000B4:0
// PON_FIXTURE takecover: poke=0x40300098:0x40400000 poke=0x403000A8:0x3F800000 poke=0x403000B8:0x41200000
// PON_FIXTURE takecover: poke=0x40000004:0x40A00000 poke=0x40000008:0x40C00000 poke=0x4000000C:0x40E00000
// PON_FIXTURE takecover: stub=0x000853D7:0x40400000 stub=0x000832F9:f{1|-1} stub=0x00083571:{0|1|1|0}
// PON_FIXTURE takecover: poke=0x4F00015C:0x40500000 stub=0x000AC5A0:{1|0|1} poke=0x4F000408:{-1|900|-1}
// PON_FIXTURE takecover: poke=0x4F000404:{-1|300} stub=0x0004BDF5:{700|50|99} poke=0x40500330:{0|0x40|0}
// PON_FIXTURE takecover: stub=0x00086DED:{0|1|1} stub=0x00097BA6:{0|1|0} poke=0x002EEC54:0x40600000 poke=0x406006B0:{123|7}
// PON_TEST: conv=thiscall this=0x4F000100 args={0|0x2907|0x2F41|0x1234|-5} ret=bool seeds=256 use=takecover
PON_FUNC(0x0008E153) bool SX2AIHeader::TakeCover(s32 anim) {
    if (path == NULL)
        return false;
    if (EngageOnPath(path, NULL))
        return true;
    s32 slot = AI_CorridorSlot_00085205(actor);
    Vec3 tv;
    GetTargetVector(&tv);
    if (slot == -1) {
        s32 s = AI_CorridorSlotFor_00089A78(this, path, tv, 0);
        if (s == -1)
            return false;
        AI_SetCorridorSlot_0008574C(this, s);
        SX2AIPathInfo* info = path->info;
        s32 next = (s + 1) % 4;
        f32 mz = info->corners[next].z + info->corners[s].z;
        f32 my = info->corners[next].y + info->corners[s].y;
        f32 mx = info->corners[next].x + info->corners[s].x;
        SX2AIPathPoint* pt = &path->info->points[s];
        Vec3 dest;
        dest.x = mx * 0.5f + pt->x * 30.0f;
        dest.y = my * 0.5f + pt->y * 30.0f;
        dest.z = mz * 0.5f + pt->z * 30.0f;
        brain->EnqueueAt_00099AEB(dest, (s8)m_314, NULL);
        return false;
    }
    s32 id = anim;
    if (anim <= 0 || anim == 0x2907 || anim == 0x2F41) {
        Vec3 d;
        d.x = tv.x - path->pos.x;
        d.y = tv.y - path->pos.y;
        d.z = tv.z - path->pos.z;
        d.Normalize_00023E46();
        if (Vec3_CrossSignXZ_000832F9(path->SlotPoint(&tv, slot), &d) > 0.0f) {
            u8 on = IsOnCeiling();
            if (anim <= 0)
                id = on ? 0x2F40 : 0x1724;
            else
                id = on ? 0x2F3F : 0x2908;
        } else {
            u8 on = IsOnCeiling();
            if (anim <= 0)
                id = on ? 0x2F42 : 0x1725;
            else
                id = on ? 0x2F41 : 0x2907;
        }
    }
    brain->pad |= 0x800000;
    if (!AI_ActorAnim_000AC5A0(actor, id, 0))
        return false;
    brain->SetFlags_000629AD(0x20);
    s32 hi = m_308 == -1 ? 0x4E2 : m_308;
    s32 lo = m_304 == -1 ? 0x276 : m_304;
    brain->m_284 = (f32)AI_RandomRange_0004BDF5(lo, hi);
    ExtendTime_000691DA(2);
    if ((brain->m_330 & 0x40) || WantsReload(0x19, 1)) {
        if (!brain->HasAction_00097BA6(0x17))
            brain->Action_0009A12C(0x17, 0, 1, 0);
    }
    brain->m_288 = SX2AI_LevelTime();
    brain->m_290 = SX2AI_LevelTime();
    brain->SetSlot_00097888(0, -1);
    brain->m_29C = AI_RandomRange_0004BDF5(0x28, 0x78);
    brain->search = 0;
    brain->Event_00097D02(3);
    return true;
}

PON_REF(0x00085637, &SX3AIBrain::IsPastTarget);
PON_REF(0x0009C71A, &SX3AIGroup::Fn_0009C71A);
PON_REF(0x000834CB, &SX2AIHeader::UnloadWeapon);
x87 AI_ClipFill_00085E40(SX2AIActor* actor);           // AIHeader.cpp: clip fill fraction, in ST0
PON_REF(0x00085E40, &AI_ClipFill_00085E40);
Vec3* AI_CorridorPoint_00085242(Vec3* out, SX2AIActor* actor);    // AIHeader.cpp (Vec3 result)
PON_REF(0x00085242, &AI_CorridorPoint_00085242);

static inline SX2AIActor* SX2AI_TargetOf(SX2AIHeader* h) {
    return h->m_1B8 != NULL ? h->m_1B8 : h->m_1B4;
}

// One step of a brain in cover: a recently hurt, timid actor (search step 1,
// 2 or above 3, courage below 80, not blocked by bit 9) ducks (pad 0x801) for
// 120 - 100 * courage updates (at least 30) and returns 1; half-empty clips
// may be unloaded. Then the actor's position along its corridor direction is
// compared with the enemy the group picks (else its target): when that one is
// past the corridor the actor turns to it, targets it (opinion +100, bark
// 0x38) and returns -2 unless blocked by bit 14 (0 then); otherwise a
// preferred target behind the corridor is dropped for the target. Returns -1
// when there is nobody to face, 0 otherwise.
// PON_FIXTURE coverstep: poke=0x4F000380:0x40000000 poke=0x40000060:0x40100000 poke=0x401000CC:0x41200000
// PON_FIXTURE coverstep: poke=0x401000D0:0x40000000 poke=0x401000D4:0xC1200000 poke=0x4F0003AC:{0|1|3|2}
// PON_FIXTURE coverstep: poke=0x002EEC54:0x40200000 poke=0x402006B0:{100|1000} poke=0x400001F8:{80|990}
// PON_FIXTURE coverstep: poke=0x4F000338:{0x14|0x5A|0x0114|0x0100} poke=0x4F000184:{0|0x200|0} poke=0x4F00018C:0
// AI_ClipFill runs for real: callers keep EDX across it (/GL).
// PON_FIXTURE coverstep: execute=0x00085E40 poke=0x40100420:{0x40900000|0} poke=0x4090043C:0x40A00000
// PON_FIXTURE coverstep: poke=0x40900144:0x40B00000 poke=0x40B00028:0 poke=0x40A0009C:{2|6|10|11|12}
// PON_FIXTURE coverstep: poke=0x40A00128:0x40C00000 poke=0x40C00030:12 stub=0x0004BDF5:{90|-10|50}
// PON_FIXTURE coverstep: out=0x00085242:0@0:{0x3F800000|0} out=0x00085242:0@4:0 out=0x00085242:0@8:{0|0x3F800000}
// PON_FIXTURE coverstep: poke=0x4F00019C:0x40300000 stub=0x0009C71A:{0x40400000|0|0} poke=0x40400280:0x40500000
// PON_FIXTURE coverstep: poke=0x400001B8:{0|0x40600000|0} poke=0x400001B4:{0x40700000|0|0|0x40600000}
// PON_FIXTURE coverstep: poke=0x4060016C:0x40500000 poke=0x4070016C:0x40800000 poke=0x40500060:{0x40600000|0x40700000}
// PON_FIXTURE coverstep: poke=0x405001B4:{0x40100000|0} poke=0x4F000184:{0|0x4000|0x400|0}
// PON_FIXTURE coverstep: out=0x00098C1E:1@0:{0x3F800000|0x41A00000} out=0x00098C1E:1@4:0 out=0x00098C1E:1@8:{0x40000000|0}
// PON_FIXTURE coverstep: stub=0x00085637:{1|0|1|0} stub=0x00113376:f{100|1e6|89999} stub=0x0009C34F:{1|1|0}
// A callee may drop the preferred target meanwhile (the original reads it again):
// PON_FIXTURE coverstep: out=0x0009C34F:*0x400001B8:{0x40600000|0x40600000|0}
// PON_TEST: conv=thiscall this=0x4F000100 ret=int seeds=768 use=coverstep
PON_FUNC(0x0008E48E) s32 SX3AIBrain::CoverStep() {
    SX2AIHeader* h = owner;
    Vec3 me = h->actor->pos;
    s32 st = search;
    if (st != 0 && st != 3 && SX2AI_LevelTime() - h->m_1F8 < 50) {
        s8 c = (s8)courageFlag;
        if (c < 80 && !AI_Blocked(this, 9)) {
            pad |= 0x801;
            s32 t = 120 - c * 100;
            if (t < 30)
                t = 30;
            SetSlot_00097888(0, t);
            return 1;
        }
    }
    if (m_2B8 != 0 && st == 0) {
        x87 fill = AI_ClipFill_00085E40(h->actor);
        f32 f = (f32)fill;
        if ((x87)0.5f > fill) {
            h->UnloadWeapon(true);
        } else if (0.92000002f > f) {
            if (AI_RandomRange_0004BDF5(-0x40, 0x64) > (s32)(f * 100.0f))
                owner->UnloadWeapon(true);
        }
    }
    Vec3 cp;
    AI_CorridorPoint_00085242(&cp, owner->actor);
    SX2AIHeader* other = NULL;
    SX3AIBrain* r = group->Fn_0009C71A(this, 0);
    if (r != NULL) {
        other = r->owner;
    } else {
        h = owner;
        if (h->m_1B8 == NULL && h->m_1B4 == NULL) {
            if (!AI_Blocked(this, 14))
                return -1;
        } else {
            other = SX2AI_TargetOf(h)->header;
        }
    }
    SX2AIActor* a = owner->actor;
    f32 mine = a->pos.y * cp.y + a->pos.z * cp.z + a->pos.x * cp.x;
    Vec3 tv;
    TargetVector_00098C1E(other, &tv);
    if (IsPastTarget(other, 0.0f)) {
        if (other == NULL)
            return -2;
        owner->OnSeenAttack(other);
        TargetVector_00098C1E(other, &tv);
        if (other->actor != SX2AI_TargetOf(owner) && !((x87)90000.0f > Vec3_DistanceSqXZ(&me, &tv))) {
            h = owner;
            if (other->actor == SX2AI_TargetOf(h))
                return 0;
            if (other->m_1B4 != h->actor)
                return 0;
            return -2;
        }
        if (other->actor != owner->m_1B4) {
            if (!AI_Blocked(this, 10))
                owner->SetTarget(other->actor, false);
            opinions.Add_0009C524(other, 100);
            AI_Bark_0008309E(owner->actor, 0x38, NULL, 0, 0);
        }
        if (AI_Blocked(this, 14))
            return 0;
        return -2;
    }
    if (AI_Blocked(this, 10))
        return 0;
    h = owner;
    SX2AIActor* t = h->m_1B4;
    if (SX2AI_TargetOf(h) == t || t == NULL)
        return 0;
    SX2AIHeader* o = t->header;
    TargetVector_00098C1E(o, &tv);
    f32 d = tv.y * cp.y + tv.z * cp.z + tv.x * cp.x;
    if (!Knows_0009C34F(o, -1, 0x2D))
        o = NULL;
    if (o == NULL || !(mine > d))
        return 0;
    o = SX2AI_TargetOf(owner)->header;
    TargetVector_00098C1E(o, &tv);
    d = tv.y * cp.y + tv.z * cp.z + tv.x * cp.x;
    if (!Knows_0009C34F(o, -1, 0x2D))
        o = NULL;
    if (o == NULL || !(mine > d))
        return 0;
    owner->m_1B8 = owner->m_1B4;
    return 0;
}

// ---- the cover state machine -------------------------------------------------------------------

PON_REF(0x00083540, &SX2AIHeader::WeaponIsReady);
PON_REF(0x0008359F, &SX2AIHeader::HasLongWeapon);
PON_REF(0x0008446F, &SX2AIHeader::GetPosition2);
PON_REF(0x000853AD, &SX2AIHeader::NextCorridorSlot);
PON_REF(0x00087857, &SX2AIHeader::TryThrowGrenade);
PON_REF(0x0008926E, &SX2AIHeader::StrafeInCorridor);
PON_REF(0x000852C0, &SX2AIPath::SlotUsable);
PON_REF(0x00085302, &SX2AIPath::SlotUsed);
PON_REF(0x00085333, &SX2AIPath::IsNarrow);
PON_REF(0x0008542C, &SX2AIPath::SlotW);
PON_REF(0x00098BC5, &SX3AIBrain::Sees_00098BC5);
PON_REF(0x000996C9, &SX3AIBrain::CanChangeAim_000996C9);
x87 Grenade_GetStat14_00049A37(s32 type);               // WeaponStats.cpp: blast radius, in ST0
PON_REF(0x00049A37, &Grenade_GetStat14_00049A37);
bool AI_ThrowTimingOk_00087261(SX2AIActor* thrower, SX2AIActor* target);             // AIHeader.cpp
PON_REF(0x00087261, &AI_ThrowTimingOk_00087261);
bool AI_GrenadeAllowed_00086E1F(SX2AIActor* thrower, SX2AIActor* target, s32 a3);    // AIHeader.cpp
PON_REF(0x00086E1F, &AI_GrenadeAllowed_00086E1F);
SX2AIActor* AI_NextActor_000ABA35(SX2AIActor* after);  // the actors in turn (NULL: first; hypothesis)
PON_REF(0x000ABA35, &AI_NextActor_000ABA35);

// .data 0x002D0840-0x002D0854: inside AIHeader.cpp's .data, but read only here.
PON_DATA(0x002D0840) s32 g_aiCoverRetreatMax = 60;      // UpdateCover: retreat time (20..)
PON_DATA(0x002D0844) s32 g_aiCoverExposeMax = 420;      // UpdateCover: exposure time (64.., 75.., 40..)
PON_DATA(0x002D0848) s32 g_aiCoverWaitMax = 40;         // UpdateCover: wait time (20..)
PON_DATA(0x002D084C) s32 g_ai_2D084C = 100;             // not referenced
PON_DATA(0x002D0850) f32 g_aiCoverSlotMargin = 90.0f;   // UpdateCover: gain needed to change slots
PON_DATA(0x002D0854) f32 g_aiCoverExposure = 80.0f;     // UpdateCover: how far past the side point counts as exposed

// One update of a brain behind cover (states in +0x2AC: 0 hiding, 1/2/8
// exposed, 3 shooting, 4-6 moving sideways, 7 leaving, 9 waiting). The
// actor leaves the cover (state 7, then a strafe or a move ahead) when it
// is out of the corridor, unarmed, in a grenade's blast, its path is
// closed or it waited too long; otherwise each state decides when to
// peek out, shoot, reload, change slots or throw grenades, signalling the
// animation through the virtual pad bits (+0x320). Returns whether the
// actor stays in cover.
// AI_ClipFill, WeaponIsReady, AI_ThrowTimingOk and SlotW run for real:
// callers keep EDX across them (/GL). The 65000-update wait 0x0008EA36 needs courage
// below 10 after courage below 20 was handled, so it cannot run.
// PON_FIXTURE ucover: execute=0x00085E40 execute=0x00083540 execute=0x00087261
// PON_FIXTURE ucover: poke=0x4F000380:0x40000000 poke=0x400003C8:{0x40100000|0x40100000|0x40100000|0}
// PON_FIXTURE ucover: out=0x0008446F:0@0:0x41200000 out=0x0008446F:0@4:0x3F800000 out=0x0008446F:0@8:{0x42C80000|0}
// PON_FIXTURE ucover: poke=0x40000060:0x40200000 stub=0x00085205:{1|-1|2|0|3} poke=0x40200178:0x40300000
// PON_FIXTURE ucover: poke=0x403005D4:{0x80|0x80|0x80|0} poke=0x4F000184:{0|0x4000|0x200|0x800|0xFFF00|0|0|0|0}
// PON_FIXTURE ucover: poke=0x4F00018C:0 poke=0x002EEC54:0x40400000 poke=0x404006B0:{1000|500|2000}
// PON_FIXTURE ucover: poke=0x400001B4:{0x40500000|0x40500000|0} poke=0x4050016C:0x40600000
// PON_FIXTURE ucover: stub=0x00098BC5:{1|0} poke=0x405000CC:0x40A00000
// PON_FIXTURE ucover: poke=0x4F000384:{0x43480000|0x44FA0000|0} poke=0x40000308:{-1|-1|300} poke=0x40000304:{-1|-1|100}
// PON_FIXTURE ucover: poke=0x4F000338:{0x50|0x1E|0x0A|0x46|0x05} stub=0x0004BDF5:{10|90|40|0|99}
// PON_FIXTURE ucover: poke=0x4F000108:{0|0x10|0x200000|8|0x200008|8} poke=0x40200420:{0x40700000|0x40700000|0x40700000|0}
// PON_FIXTURE ucover: poke=0x4070043C:0x40800000 poke=0x40700144:0x40900000 poke=0x40900028:0 poke=0x40700088:{0|0|0|4}
// PON_FIXTURE ucover: poke=0x4080009C:{10|2|12|0|1} poke=0x40800128:0x40B00000 poke=0x40B00030:12
// PON_FIXTURE ucover: stub=0x00049DAC:{1|1|0|1} poke=0x40000310:{0|0x40C00000|0x40C00000} poke=0x40C00144:0x40D00000
// PON_FIXTURE ucover: stub=0x00049A37:f{100|500|20} stub=0x00017DC0:f{100|1e6|40000|30000} poke=0x40C000CC:0
// PON_FIXTURE ucover: poke=0x4F000420:{0|0x200|0} poke=0x40100000:{0|0x100|0} poke=0x4F000388:{5000|900|100|5000}
// PON_FIXTURE ucover: poke=0x4F0003AC:{0|0|1|2|3|3|4|5|6|7|8|9|0|6} poke=0x401001A0:0 poke=0x400001F8:{900|100|1990|0}
// PON_FIXTURE ucover: poke=0x40200060:{0x3F800000|0} poke=0x40200064:0 poke=0x40200068:{0|0xBF800000}
// PON_FIXTURE ucover: out=0x00085242:0@0:{0x3F800000|0} out=0x00085242:0@4:0 out=0x00085242:0@8:{0|0x3F800000}
// PON_FIXTURE ucover: stub=0x00085242:0x40E00000 poke=0x40E00000:0x3F000000 poke=0x40E00004:0 poke=0x40E00008:0x3F000000
// PON_FIXTURE ucover: stub=0x000832F9:f{1|-1} stub=0x0008E48E:{0|0|1|-1|0|-2|0|0}
// PON_FIXTURE ucover: poke=0x4F000390:{100|900} poke=0x4F00039C:{50|1500}
// PON_FIXTURE ucover: stub=0x000853AD:{1|2|0} stub=0x00085302:{0|1|0} stub=0x00085333:{0|1} stub=0x000852C0:{0|1|0}
// PON_FIXTURE ucover: out=0x00084528:0@0:{0x41200000|0xC2C80000} out=0x00084528:0@4:0 out=0x00084528:0@8:{0x42C80000|0}
// PON_FIXTURE ucover: stub=0x00084528:0x40F00000 poke=0x40F00000:0x41A00000 poke=0x40F00004:0 poke=0x40F00008:0x41F00000
// PON_FIXTURE ucover: stub=0x0008444F:0x41000000 poke=0x41000000:{0|0x42C80000} poke=0x41000004:0 poke=0x41000008:{0|0x43480000}
// PON_FIXTURE ucover: stub=0x00089A78:{1|3|0|2} execute=0x0008542C poke=0x4120008C:{0x41200000|0x42480000}
// PON_FIXTURE ucover: poke=0x4120009C:{0x43480000|0x41200000} poke=0x412000AC:0x42480000 poke=0x412000BC:{0|0x43480000}
// PON_FIXTURE ucover: stub=0x000853D7:0x41100000 poke=0x41100000:{0x3F800000|0} poke=0x41100004:0
// PON_FIXTURE ucover: poke=0x41100008:{0|0x3F800000} poke=0x40100038:0x41200000
// PON_FIXTURE ucover: poke=0x41200000:{0x43FA0000|0} poke=0x4120000C:{0x43FA0000|0x41200000} poke=0x41200018:0x43FA0000
// PON_FIXTURE ucover: poke=0x41200024:{0x43FA0000|0} poke=0x41200008:0x43FA0000 poke=0x41200014:{0x43FA0000|0}
// PON_FIXTURE ucover: poke=0x41200020:0x43FA0000 poke=0x4120002C:0x43FA0000 poke=0x41200004:0 poke=0x41200010:0
// PON_FIXTURE ucover: poke=0x4120001C:0 poke=0x41200028:0
// PON_FIXTURE ucover: stub=0x000996C9:{0|1|0|0} stub=0x00083602:{0|1|0} stub=0x0009C34F:{1|0|0|1}
// PON_FIXTURE ucover: out=0x00098C1E:1@0:{0x42C80000|0} out=0x00098C1E:1@4:0 out=0x00098C1E:1@8:{0|0x42C80000}
// PON_FIXTURE ucover: stub=0x0008359F:{0|1} poke=0x40500178:0x40300000 poke=0x4050016C:0x40600000
// PON_FIXTURE ucover: poke=0x40600000:0 poke=0x4F000194:{0|0x10} poke=0x40400004:{9|1|25} poke=0x40000324:{0|2}
// PON_FIXTURE ucover: stub=0x00087857:{1|0} stub=0x00086E1F:{1|0|1} stub=0x000ABA35:{0x41300000|0|0x41300000|0}
// PON_FIXTURE ucover: stub=0x001140BD:{0|1|0} poke=0x400001C0:0x41200000 poke=0x400001C4:0 poke=0x400001C8:0x42C80000
// PON_FIXTURE ucover: poke=0x400001B8:{0|0x40500000}
// PON_TEST: conv=thiscall this=0x4F000100 ret=bool seeds=10000 use=ucover dead=0x0008EA36-0x0008EA36
PON_FUNC(0x0008E8C0) bool SX3AIBrain::UpdateCover() {
    SX2AIHeader* h = owner;
    u8 stop = 0;
    u8 flag = 0;
    Vec3 pos2;
    h->GetPosition2(&pos2);
    if (h->path == NULL) {
        pad |= 0x200;
        return false;
    }
    SX2AIActor* a = h->actor;
    if (AI_CorridorSlot_00085205(a) == -1)
        stop = 1;
    if (!(a->ai->m_5D4 & 0x80))
        return false;
    if (((m_8C | m_84) & 0xFFF00) == 0xFFF00)
        return true;
    s32 now = SX2AI_LevelTime();
    SX2AIActor* t = h->m_1B4;
    if (t != NULL && !Knows_0009C34F(t->header, 10, 300) && !Sees_00098BC5(owner->m_1B4)) {
        SX2AIActor* tt = owner->m_1B4;
        opinions.Add_0009C457(owner->m_1B4->header, tt->pos, 9, 0);
    }
    s32 wait = (s32)m_284;
    if (owner->m_308 == -1 && owner->m_304 == -1) {
        s8 c = (s8)courageFlag;
        if (c > 40) {
            wait = ((140 - c) * wait) / 200;
        } else if (c < 20) {
            s32 base = wait >= 600 ? wait : 600;
            wait = AI_RandomRange_0004BDF5(0, 180) + base;
        } else if (c < 10) {
            wait = 65000;
        }
    }
    if (!(flags & 0x10)) {
        SX2AIHeader* o = owner;
        if ((x87)0.89999998f > AI_ClipFill_00085E40(o->actor))
            o->UnloadWeapon(true);
        SetSlot_00097888(9, -1);
        pad |= 1;
    }
    if (!Actor_WeaponCheck_00049DAC(owner->actor) && !AI_Blocked(this, 14))
        stop = 1;
    if ((flags & 0x200000) && owner->m_310 != NULL && !AI_Blocked(this, 14)) {
        f32 r = (f32)(Grenade_GetStat14_00049A37(owner->m_310->typeInfo->m_2C) + (x87)100.0f);
        if ((x87)r * r > Vec3_DistanceSq_00017DC0(&owner->m_310->pos, &pos2)) {
            pad |= 0x40000;
            stop = 1;
        }
    }
    if (pad & 0x200)
        stop = 1;
    SX2AIHeader* o = owner;
    if (o->path->flags & 0x100) {
        pad |= 0x40000;
        stop = 1;
    }
    if (!AI_Blocked(this, 14) && now > m_288 + wait)
        stop = 1;
    if (!stop) {
        if (!o->WeaponIsReady()) {
            o->actor->m_A0 |= 0x1000000;
            Event_00097D02(3);
            return true;
        }
    } else {
        search = 7;
    }
    Vec3 back;
    back.x = 0.0f - o->actor->matrix[2][0];
    back.y = 0.0f - o->actor->matrix[2][1];
    back.z = 0.0f - o->actor->matrix[2][2];
    Vec3 cp;
    AI_CorridorPoint_00085242(&cp, o->actor);
    u8 side = 1;
    if (!(Vec3_CrossSignXZ_000832F9(&cp, &back) > 0.0f))
        side = 0;
    {
        s32 st = search;
        if (st == 0 || st == 8 || st == 2 || st == 3) {
            s32 r = CoverStep();
            if (r < 0) {
                stop = 1;
                search = 7;
                goto dispatch;
            }
            if (r == 1)
                return true;
        }
        if (stop)
            search = 7;
    }
dispatch:
    switch (search) {
    case 0:
        if (stop)
            goto leave;
        if (now > m_290 + g_aiCoverWaitMax && !AI_Blocked(this, 9)) {
            s32 r = AI_RandomRange_0004BDF5(0, 100);
            s8 c = (s8)courageFlag;
            if ((c >> 2) + r < 50) {
                u32 f8C = m_8C;
                u32 f84 = m_84;
                if (!((u8)((u8)(f84 >> 11) | (u8)(f8C >> 11)) & 1)) {
                    SX2AIHeader* oh = owner;
                    if (now - oh->m_1F8 > 50 || c >= 70) {
                        if (AI_ClipFill_00085E40(oh->actor) > (x87)0.079999998f) {
                            if ((u8)((u8)(f84 >> 9) | (u8)(f8C >> 9)) & 1)
                                goto expose;
                            SX2AIPath* p = oh->path;
                            if (p->SlotUsed(oh->NextCorridorSlot(side)) || p->IsNarrow()) {
                                SetSlot_00097888(8, AI_RandomRange_0004BDF5(0x4B, g_aiCoverExposeMax));
                                pad |= 0x400000;
                                return true;
                            }
                            goto expose;
                        }
                    }
                }
            }
            SX2AIActor* tt = owner->m_1B4;
            if (tt != NULL && !Knows_0009C34F(tt->header, 10, 50) && now - owner->m_1F8 > 15) {
                m_290 = now;
                s32 r2 = AI_RandomRange_0004BDF5(0x14, g_aiCoverRetreatMax);
                m_29C = r2;
                u8 x;
                if (flags & 8)
                    x = side != 0;
                else
                    x = side == 0;
                SX2AIHeader* oh = owner;
                SX2AIPath* p = oh->path;
                u8 y = x == 0;
                u8 sel;
                if (p->SlotUsable(oh->NextCorridorSlot(y)))
                    sel = x;
                else if (p->SlotUsed(oh->NextCorridorSlot(x)))
                    sel = y;
                else
                    goto expose;
                search = sel ? 5 : 6;
                if (sel ? side != 0 : side == 0) {
                    pad |= 0x8000000;
                    m_29C = r2 + 10;
                    Event_00097D02(3);
                }
                if (sel)
                    SetSlot_00097888(5, -1);
                else
                    SetSlot_00097888(6, -1);
                return true;
            }
        }
    expose: {
        Vec3 tv;
        owner->GetTargetVector(&tv);
        f32 tdot = tv.x * cp.x + tv.y * cp.y + tv.z * cp.z;
        SX2AIHeader* oh = owner;
        Vec3 tmp;
        Vec3* p = oh->GetPosition(&tmp);
        f32 pz = p->z;
        f32 px = p->x;
        f32 py = p->y;
        f32 nx = cp.y * 0.0f - cp.z;
        f32 ny = cp.z * 0.0f - cp.x * 0.0f;
        f32 nz = cp.x - cp.y * 0.0f;
        if (!side) {
            nx = nx * -1.0f;
            ny = ny * -1.0f;
            nz = nz * -1.0f;
        }
        if (nx * px + nz * pz + ny * py - 25.0f > nx * tv.x + nz * tv.z + ny * tv.y) {
            if (oh->path->SlotUsed(oh->NextCorridorSlot(side == 0))) {
                pad |= 0x8000000;
                Event_00097D02(3);
                if (side)
                    pad |= 0x40000000;
                else
                    pad |= 0x80000000;
                return true;
            }
        }
        s32 slot = AI_CorridorSlot_00085205(oh->actor);
        s32 opp = (slot + 2) % 4;
        oh = owner;
        Vec3 tv2;
        oh->GetTargetVector(&tv2);
        s32 s2 = AI_CorridorSlotFor_00089A78(oh, oh->path, tv2, 1 << opp);
        if (s2 != slot) {
            SX2AIHeader* hb = owner;
            SX2AIPath* path = hb->path;
            f32 a1 = (f32)((x87)tdot - path->SlotW(slot));
            Vec3 b1;
            Vec3* sp = path->SlotPoint(&b1, s2);
            Vec3 b2;
            Vec3* tq = hb->GetTargetVector(&b2);
            f32 d2 = (f32)((x87)sp->z * tq->z + (x87)sp->y * tq->y + (x87)sp->x * tq->x);
            hb = owner;
            if ((x87)a1 - (x87)g_aiCoverSlotMargin > (x87)d2 - hb->path->SlotW(s2)) {
                s32 n1 = (slot + 1) % 4;
                s32 dst = s2;
                u8 fl;
                if (n1 == s2) {
                    fl = 1;
                } else if (opp == s2) {
                    fl = 1;
                    dst = n1;
                } else {
                    fl = 0;
                }
                if (fl ? side == 0 : side != 0)
                    pad |= 0x10000000;
                else
                    pad |= 0x20000000;
                s32 k = dst;
                if (fl)
                    k = (dst + 1) % 4;
                Vec3 c = hb->path->info->corners[k];
                Vec3 b3;
                Vec3* q0 = hb->GetPosition(&b3);
                f32 dx = q0->x - c.x;
                f32 dy = q0->y - c.y;
                f32 dz = q0->z - c.z;
                Vec3 b4;
                Vec3* q = hb->path->SlotPoint(&b4, dst);
                f32 v = q->z * dz + q->y * dy + dx * q->x;
                if (0.0f - v > g_aiCoverExposure) {
                    pad |= 0x8000;
                    return true;
                }
                Event_00097D02(3);
                return true;
            }
        }
        SX2AIHeader* hc = owner;
        if (now - hc->m_1F8 > 50 && AI_ClipFill_00085E40(hc->actor) > (x87)0.01) {
            if (search == 8 || AI_Blocked(this, 9))
                return true;
            SetSlot_00097888(8, -1);
            pad |= 0x400000;
            m_29C = AI_RandomRange_0004BDF5(0x40, g_aiCoverExposeMax);
            return true;
        }
        hc->StrafeInCorridor(side);
        return true;
    }
    case 1:
    case 2:
    case 8:
        if (now - owner->m_1F8 < 50 && (s8)courageFlag < 70) {
            pad |= 0x800;
            flag = 1;
        }
        // fall through
    case 3: {
        s32 r = CoverStep();
        if (r < 0)
            goto leave;
        if (r == 1)
            goto done;
        SX2AIHeader* oh = owner;
        u8 reach = 0;
        if ((x87)0.01 > AI_ClipFill_00085E40(oh->actor))
            flag = 1;
        if (oh->m_1B4 == NULL && !CanChangeAim_000996C9())
            flag = 1;
        if (!flag) {
            SX2AIActor* tt = owner->m_1B4;
            if (tt != NULL && now > m_29C + m_290) {
                if ((x87)0.1 > AI_ClipFill_00085E40(owner->actor))
                    flag = 1;
                if (Knows_0009C34F(tt->header, 10, 12)) {
                    reach = 1;
                } else if (Actor_CanReach_00083602(owner->actor, owner->m_1B4, 8, false)) {
                    reach = 1;
                } else if ((x87)32400.0f > Vec3_DistanceSq_00017DC0(&pos2, &owner->m_34C)) {
                    flag = 1;
                }
                if (flag)
                    goto decide;
            }
            if (search == 3) {
                Vec3 tv;
                TargetVector_00098C1E(owner->m_1B4->header, &tv);
                f32 ta = tv.x * cp.x + tv.y * cp.y + tv.z * cp.z;
                f32 tb = pos2.x * cp.x + pos2.y * cp.y + pos2.z * cp.z;
                if (tb > ta && Knows_0009C34F(owner->m_1B4->header, -1, 0x19))
                    flag = 1;
            }
        }
    decide:
        if (CanChangeAim_000996C9())
            flag = 0;
        if (flag) {
            if (reach)
                goto exposeLong;
            SetSlot_00097888(0, AI_RandomRange_0004BDF5(0x14, g_aiCoverWaitMax));
            if (!AI_Blocked(this, 9))
                pad |= 1;
            f32 fill = (f32)AI_ClipFill_00085E40(owner->actor);
            s32 rr = AI_RandomRange_0004BDF5(0, 0x64);
            if (rr < 100 - (s32)(s64)((x87)fill * (x87)100.0f))
                owner->UnloadWeapon(true);
            goto done;
        }
        if (reach) {
        exposeLong:
            SetSlot_00097888(8, AI_RandomRange_0004BDF5(0x19, 0x32));
            goto done;
        }
        if (AI_Blocked(this, 11))
            goto done;
        {
            SX2AIActor* t2 = owner->m_1B4;
            if (t2 == NULL || !Knows_0009C34F(t2->header, 9, 0x32)) {
                reach = 0;
            } else {
                u8 x = 1;
                if (owner->HasLongWeapon())
                    x = 0;
                reach = Actor_CanReach_00083602(owner->actor, owner->m_1B4, 7, x);
                if (reach) {
                    SX2AIActor* tgt = owner->m_1B4;
                    SX2AIActor* me = owner->actor;
                    if (AI_ThrowTimingOk_00087261(me, tgt) && AI_GrenadeAllowed_00086E1F(me, tgt, -1))
                        reach = 1;
                    else
                        reach = 0;
                }
            }
        }
        if (!(((*(s32*)((u8*)g_gamePointers + 4) + 7) ^ id) & 0x10) && owner->grenades > 0) {
            if (owner->TryThrowGrenade())
                reach = 0;
        }
        if (reach)
            pad |= 0x40;
        goto done;
    }
    case 4:
    case 5:
    case 6: {
        SX2AIHeader* oh = owner;
        s32 hurt = oh->m_1F8;
        flag = 0;
        if (now < hurt + 8)
            flag = 1;
        if (now > m_29C + m_290) {
            if (now <= hurt + 50) {
                flag = 1;
                goto waitMore;
            }
            Vec3 tv;
            oh->GetTargetVector(&tv);
            Vec3 tmp;
            Vec3* p = owner->GetPosition(&tmp);
            f32 pz = p->z;
            f32 px = p->x;
            f32 py = p->y;
            f32 nx = cp.y * 0.0f - cp.z;
            f32 nz = cp.x - cp.y * 0.0f;
            f32 ny = cp.z * 0.0f - cp.x * 0.0f;
            if (!side) {
                nx = nx * -1.0f;
                ny = ny * -1.0f;
                nz = nz * -1.0f;
            }
            if (nz * tv.z + ny * tv.y + nx * tv.x > nz * pz + ny * py + nx * px - 75.0f) {
                SetSlot_00097888(8, AI_RandomRange_0004BDF5(0x28, g_aiCoverExposeMax));
                pad |= 0x400000;
                goto done;
            }
            goto waitShort;
        }
    waitMore:
        if (flag) {
        waitShort:
            SetSlot_00097888(0, AI_RandomRange_0004BDF5(0x14, g_aiCoverWaitMax));
            goto done;
        }
        if (search == 5)
            pad |= 0x2000000;
        else
            pad |= 0x4000000;
        oh->m_330 = 1;
        goto done;
    }
    case 7:
        stop = 1;
        goto done;
    case 9:
        if (owner->m_1B4 != NULL)
            SetSlot_00097888(0, -1);
        if (now > m_290 + 0x78 && !AI_Blocked(this, 14) && (s8)courageFlag > 9)
            SetSlot_00097888(7, -1);
        stop = 1;
        goto done;
    default:
        goto done;
    }
done:
    if (!stop)
        return true;
leave:
    SetSlot_00097888(7, -1);
    flag = 1;
    if (AI_Blocked(this, 14))
        return true;
    pad |= 0x200;
    Event_00097D02(3);
    {
        SX2AIHeader* hl = owner;
        Vec3 tmp;
        Vec3* p = hl->GetPosition(&tmp);
        f32 lx = hl->lookPoint.x - p->x;
        f32 ly = hl->lookPoint.y - p->y;
        f32 lz = hl->lookPoint.z - p->z;
        Vec3 cp2;
        AI_CorridorPoint_00085242(&cp2, hl->actor);
        f32 dot = cp2.z * lz + cp2.y * ly + cp2.x * lx;
        if ((s8)courageFlag <= 70)
            goto extend;
        if (hl->m_1B8 == NULL && hl->m_1B4 == NULL && !(flags & 0x200000))
            goto extend;
        if (!(0.0f > dot))
            goto extend;
        if (now - hl->m_1F8 >= 120 && !(flags & 0x200000)) {
            if (AI_RandomRange_0004BDF5(0, 0x64) >= 0x1E)
                goto signal;
        }
        {
            SX2AIHeader* hm = owner;
            Vec3 from;
            hm->GetPosition2(&from);
            from.x = back.x * 70.0f + from.x;
            from.y = from.y + back.y * 70.0f;
            from.z = from.z + back.z * 70.0f;
            Vec3 b5;
            Vec3* q = AI_CorridorPoint_00085242(&b5, hm->actor);
            Vec3 m;
            m.x = ((0.0f - q->x) + back.x) * 0.5f;
            m.y = ((0.0f - q->y) + back.y) * 0.5f;
            m.z = (back.z + (0.0f - q->z)) * 0.5f;
            for (SX2AIActor* x = AI_NextActor_000ABA35(NULL); x != NULL; x = AI_NextActor_000ABA35(x)) {
                if (x != owner->actor && Vec3_InCone(&x->pos, &from, &m, 55.0f, 125.0f))
                    goto signal;
            }
            pad |= 0x40000;
            flag = 0;
        }
    signal:
        if (side)
            pad |= 0x80000000;
        else
            pad |= 0x40000000;
        Event_00097D02(3);
        if (!flag)
            return false;
    extend:
        owner->ExtendTime_000691DA(4);
        return false;
    }
}

// ---- perception --------------------------------------------------------------------------------

// The player looks at the actor it is locked on (lock +0x6C), everybody else
// keeps its look point.
// PON_FIXTURE plook: poke=0x002EEC54:0x40100000 poke=0x40100144:{0x40000000|0|0x40000000}
// PON_FIXTURE plook: poke=0x4000016C:0x40200000 poke=0x400003E0:{0x40300000|0x40300000|0}
// PON_FIXTURE plook: poke=0x4030006C:{0x40400000|0} poke=0x402001C0:0x3F800000 poke=0x402001C4:0x40000000
// PON_FIXTURE plook: poke=0x402001C8:0x40400000
// PON_TEST: args=0x40000000 ret=void seeds=96 use=plook
PON_FUNC(0x0008F9AB) void AI_UpdateLookOf(SX2AIActor* actor) {
    SX2AIHeader* h = actor->header;
    if (actor == SX2AI_PlayerActor() && actor->m_3E0 != NULL && actor->m_3E0->m_6C != NULL) {
        h->UpdateLook(actor->m_3E0->m_6C);
        return;
    }
    h->SetLookPoint(h->lookPoint);
}

extern s32 g_aiDifficulty_002EF598;         // the difficulty (gameRimExeGlobal.cpp, hypothesis)
PON_REF(0x002EF598, &g_aiDifficulty_002EF598);
extern u8 g_aiPlatform_002EED6A;            // platform interface +0xE2: bit 7: field of view from the camera
PON_REF(0x002EED6A, &g_aiPlatform_002EED6A);

// Rebuilds the actor's sense list (header +0xD8..+0x180, at most 20): every
// other living actor within reach (+0xC0) is seen when it lies within the
// field of view (+0xC8 / 11 degrees from the actor's facing, or from the
// camera's view when the platform asks for it), else heard when within its
// noise (AI +0x6C4 x 100) or 0.7 x the sum of both hearing distances. Seen
// entries note being the target, choosing targets, adopted targets; heard
// ones count the updates heard (from the previous list, +`frames`; 0x100
// beyond 60). The sight counter is meant to count likewise against a
// difficulty-dependent limit, but tests entry flag 2, which nothing sets,
// so it stays 0 (0x0008FE90-0x0008FEFB cannot run). +0x1A4 counts the
// updates without any enemy seen or heard.
// PON_FIXTURE sense: poke=0x4000016C:0x40100000 poke=0x401000C0:{0x447A0000|0x43480000} poke=0x401000C8:{0x42FC0000|0x41F00000}
// PON_FIXTURE sense: poke=0x002EF598:{0|1|2|3} poke=0x401000DC:{2|0|1|3} poke=0x401000E0:0x41000000 poke=0x401000E4:{0x07000001|0x3D000004}
// PON_FIXTURE sense: poke=0x401000E8:0x41100000 poke=0x401000EC:{0xFF000004|0x05000001} poke=0x401000F0:0x41200000 poke=0x401000F4:0x01000004
// PON_FIXTURE sense: poke=0x400003F4:{0|0x41200000} poke=0x40200000:0 poke=0x4020014C:{0x41000000|0x40000000}
// PON_FIXTURE sense: poke=0x41000080:0x40000000 poke=0x40000080:0x41100000 poke=0x41100080:0x41200000 poke=0x41200080:0
// PON_FIXTURE sense: poke=0x002EF594:0x40300000 poke=0x403000F4:{0|0|1} poke=0x002EEC54:0x40400000 poke=0x404001D0:{0|8|0}
// PON_FIXTURE sense: poke=0x41000088:{0x20000000|0x20020000|0x20020800|0x20000010|0x22020800|0x22020800}
// PON_FIXTURE sense: poke=0x41100088:{0x20020000|0x20000000|0|0x20000010} poke=0x41200088:{0x20000000|0x20020000}
// PON_FIXTURE sense: poke=0x41000144:0x40500000 poke=0x41100144:0x40500000 poke=0x41200144:{0x40500000|0x40600000}
// PON_FIXTURE sense: poke=0x40500000:1 poke=0x40600000:0 poke=0x400000CC:0 poke=0x400000D0:0 poke=0x400000D4:0
// PON_FIXTURE sense: poke=0x410000CC:{0x42C80000|0x44FA0000} poke=0x410000D0:0 poke=0x410000D4:{0|0x43480000}
// PON_FIXTURE sense: poke=0x411000CC:0x43160000 poke=0x411000D0:0x41200000 poke=0x411000D4:{0x42480000|0x447A0000}
// PON_FIXTURE sense: poke=0x412000CC:{0x43C80000|0x41200000} poke=0x412000D0:0 poke=0x412000D4:0
// PON_FIXTURE sense: stub=0x001F91A8:f{100|250|10|600} poke=0x002EED6A:{0|0x80|0} stub=0x00089E20:f{5|45|-120|0}
// PON_FIXTURE sense: stub=0x0002DFFA:0x40700000 poke=0x40700000:0x3F800000 poke=0x40700004:0 poke=0x40700008:0
// PON_FIXTURE sense: poke=0x002EEC5C:0x40800000 poke=0x4080027C:0 poke=0x40800280:0 poke=0x40800284:0
// PON_FIXTURE sense: poke=0x40800258:{0|0x3F800000} poke=0x4080025C:0 poke=0x40800260:{0x3F800000|0}
// PON_FIXTURE sense: stub=0x00023F1D:f{0.1|1.5|3.0} poke=0x401001B4:{0x41000000|0|0x41100000}
// PON_FIXTURE sense: poke=0x41000178:{0x40900000|0x40900000|0} poke=0x41100178:{0x40900000|0x40A00000} poke=0x41200178:0x40900000
// PON_FIXTURE sense: poke=0x409005D4:{0x100004|0x100004|4|0} poke=0x40900660:{0|0x40000000} poke=0x40900680:{0|1|0}
// PON_FIXTURE sense: poke=0x409006C4:{0x40400000|0} poke=0x40A006C4:0x3F800000 poke=0x400001AC:0x43480000
// PON_FIXTURE sense: poke=0x411001AC:{0x43480000|0} poke=0x412001AC:0x43C80000 poke=0x410001AC:0
// PON_FIXTURE sense: poke=0x4110016C:0x40B00000 poke=0x4120016C:0x40B00000 poke=0x4100016C:0x40B00000
// PON_FIXTURE sense: poke=0x40B0005C:0x40C00000 poke=0x4120016C:0x40B00000 stub=0x0009C298:{0|1}
// PON_FIXTURE sense: poke=0x401001A4:{5|100}
// PON_TEST: args=0x40200000,0x40000000,{1|30|70} ret=void seeds=1536 use=sense dead=0x0008FE90-0x0008FEFB
PON_FUNC(0x0008F9FF) void AI_UpdatePerception(GamePointers* gp, SX2AIActor* actor, s32 frames) {
    SX2AIHeader* h = actor->header;
    f32 range = h->reach;
    f32 fov = h->m_C8;
    f32 limitScale = 120.0f;
    switch (g_aiDifficulty_002EF598) {
    case 0:
        limitScale = 240.0f;
        break;
    case 1:
        limitScale = 120.0f;
        break;
    case 2:
        limitScale = 30.0f;
        break;
    }
    s32 oldCount = h->entryCount;
    SX2AIHeaderEntry old[20];
    if (oldCount != 0)
        memcpy(old, h->entries, oldCount * 8);
    h->senseFlags = 0;
    SX2AIActor* self = actor->owner;
    if (self == NULL)
        self = actor;
    f32 rangeSq = range * range;
    SX2AIActor* a = (SX2AIActor*)gp->m_14C;
    for (s32 i = 0; i < h->entryCount; i++) {
        h->entries[i].actor = NULL;
        h->entries[i].hear = 0;
        h->entries[i].flags = 0;
        h->entries[i].sight = 0;
    }
    h->entryCount = 0;
    for (; a != NULL; a = a->next) {
        if (h->entryCount >= 20)
            break;
        if (a == actor)
            continue;
        if ((*(s32*)((u8*)g_debugSettings + 0xF4) != 0 || (*((u8*)g_gamePointers + 0x1D0) & 8)) &&
            (a->m_88 & 0x20000))
            continue;
        if (a == self || !(a->m_88 & 0x20000000) || !(a->typeInfo->flags & 1))
            continue;
        f32 dx = a->pos.x - actor->pos.x;
        f32 dy = a->pos.y - actor->pos.y;
        f32 dz = a->pos.z - actor->pos.z;
        f32 dsq = dz * dz + dy * dy + dx * dx;
        if (!(rangeSq > dsq))
            continue;
        f32 dist = (f32)sqrt((f64)dsq);
        f32 closeness = 1.0f - dist / range;
        x87 angle;
        if (!(g_aiPlatform_002EED6A & 0x80)) {
            angle = AI_AngleToActor(actor, a);
        } else {
            SX2AIViewport* vp = g_aiViewport_002EEC5C;
            Vec3 v;
            v.x = 0.0f;
            v.y = 0.0f;
            v.z = -1.0f;
            Vec3 r;
            Vec3* rp = ((Mat4*)((u8*)vp + 0x238))->InvTransform_0002DFFA(&r, &v);
            v.x = rp->x;
            v.y = rp->y;
            v.z = rp->z;
            vp = g_aiViewport_002EEC5C;
            v.x = v.x - vp->camPos.x;
            v.y = v.y - vp->camPos.y;
            v.z = v.z - vp->camPos.z;
            v.y = 0.0f;
            Vec3 w;
            w.x = a->pos.x - vp->camPos.x;
            w.z = a->pos.z - vp->camPos.z;
            w.y = 0.0f;
            v.Normalize_00023E46();
            w.Normalize_00023E46();
            Vec3* f0 = (Vec3*)((u8*)g_aiViewport_002EEC5C + 0x258);
            v.x = f0->x;
            v.y = f0->y;
            f32 fz = f0->z;
            v.y = 0.0f;
            v.z = 0.0f - fz;
            v.Normalize_00023E46();
            angle = Acos_00023F1D(w.x * v.x + w.z * v.z + w.y * v.y) * (x87)57.2957763671875f;
        }
        SX2AIHeaderEntry* e;
        if ((x87)fov > fabs((f64)angle) * (x87)11.0f && range > dist) {
            e = &h->entries[h->entryCount];
            e->actor = a;
            e->flags = 0;
            u32 bits;
            if (a->m_88 & 0x10) {
                bits = 0x400;
                goto setBits;
            }
            h->senseFlags |= 1;
            e->flags |= 1;
            if (h->m_1B4 != NULL && h->m_1B4 == a) {
                h->senseFlags |= 0x10;
                h->entries[h->entryCount].flags |= 0x10;
            }
            {
                u32 f = a->m_88;
                if (f & 0x20000) {
                    if ((f & 0x800) && (f & 0x2000000) && (a->ai->m_5D4 & 0x100000)) {
                        h->senseFlags |= 0x200;
                        h->entries[h->entryCount].flags |= 0x200;
                    }
                    h->senseFlags |= 0x1000;
                    h->entries[h->entryCount].flags |= 0x1000;
                    SX2AIActorAI* ai = a->ai;
                    if (((ai->m_5D4 & 4) && ai->m_660 != NULL) || ai->m_680 != NULL) {
                        bits = 0x2000;
                        e = &h->entries[h->entryCount];
                    setBits:
                        h->senseFlags |= bits;
                        e->flags |= bits;
                    }
                }
            }
            e = &h->entries[h->entryCount];
            if (oldCount != 0 && (e->flags & 2)) {
                s32 j;
                for (j = 0; j < oldCount; j++)
                    if (old[j].actor == a)
                        break;
                if (j < oldCount) {
                    s32 n = old[j].sight + frames;
                    if (n > (s32)((1.0f - closeness) * limitScale)) {
                        h->senseFlags |= 0x80;
                        e->flags |= 0x80;
                    }
                    if (n > 255)
                        n = 255;
                    h->entries[h->entryCount].sight = (u8)n;
                } else {
                    e->sight = 0;
                }
            } else {
                h->entries[h->entryCount].sight = 0;
            }
        } else {
            f32 hear = 0.0f;
            if (a->ai != NULL)
                hear = a->ai->m_6C4 * 100.0f;
            if (!(hear > dist) && !((a->m_1AC + actor->m_1AC) * 0.69999999f > dist))
                continue;
            e = &h->entries[h->entryCount];
            e->actor = a;
            e->flags = 0;
            if (h->m_1B4 == a && !self->header->brain->Notify_0009C298(a->header->brain)) {
                h->senseFlags |= 0x20;
                h->entries[h->entryCount].flags |= 0x20;
            } else {
                h->senseFlags |= 4;
                h->entries[h->entryCount].flags |= 4;
            }
            s32 j;
            if (oldCount != 0) {
                for (j = 0; j < oldCount; j++)
                    if (old[j].actor == a)
                        break;
                if (j < oldCount) {
                    s32 n = old[j].hear + frames;
                    if (n > 60) {
                        h->senseFlags |= 0x100;
                        h->entries[h->entryCount].flags |= 0x100;
                    }
                    if (n > 255)
                        n = 255;
                    h->entries[h->entryCount].hear = (u8)n;
                    goto counted;
                }
            }
            h->entries[h->entryCount].hear = 0;
        }
    counted:
        h->entryCount++;
    }
    if (!(h->senseFlags & 6))
        h->m_1A4 += frames;
    else
        h->m_1A4 = 0;
}

// ---- the per-update header work ----------------------------------------------------------------

PON_REF(0x00083A70, &SX2AIHeader::Backward);
PON_REF(0x0008376D, &SX2AIHeader::UpdateEngaged);
PON_REF(0x00086776, &SX2AIHeader::FindNearestAttacker);
PON_REF(0x00099754, &SX3AIBrain::Fn_00099754);
PON_REF(0x0009BCEF, &SX3AIBrain::Fn_0009BCEF);
PON_REF(0x0009FE6D, &SX2AINavRoute::Reset_0009FE6D);
PON_REF(0x000A0921, &SX2AINavMesh::FindPoly_000A0921);
PON_REF(0x000A29C1, &SX2AINavMeshManager::FindMesh_000A29C1);
extern SX2AINavMeshManager g_navMeshes_00300830;
PON_REF(0x00300830, &g_navMeshes_00300830);
extern s32 g_navLastPoly_00303AFC;          // the poly FindMesh found (SX3NavMesh.cpp, hypothesis)
PON_REF(0x00303AFC, &g_navLastPoly_00303AFC);
struct SX2AIHeadTrack {
    void Update_00088A2F(SX2AIHeader* h, Vec3 eye, Vec3 dir);  // AIHeader.cpp (AIHeadTrack::Update)
};
PON_REF(0x00088A2F, &SX2AIHeadTrack::Update_00088A2F);

// The header's part of an AI update (unless the actor is dead): head
// tracking, clearing the "recently attacked" mark after 60 updates, the
// adopted target, the nav mesh poly the actor stands on (found again on its
// team's mesh when lost), the nearest usable path (corridor) to enter,
// attackers and engagement, and every 32nd update the brain's noise
// (AI_AlertEnemies). While the player's header has +0xB1 bit 7 set, only the
// adopted target and the path are updated.
// PON_FIXTURE uphdr: poke=0x40000060:0x40100000 poke=0x401000CC:0x41200000 poke=0x401000D0:0 poke=0x401000D4:0x42C80000
// PON_FIXTURE uphdr: poke=0x40100178:0x40200000 poke=0x402005D4:{0|0x10004|0x200|0x800|4|0x10000}
// PON_FIXTURE uphdr: poke=0x002EEC54:0x40300000 poke=0x40300144:0x40400000 poke=0x4040016C:0x40500000
// PON_FIXTURE uphdr: poke=0x405000B1:{0|0|0x80} poke=0x4000005C:0x40600000 stub=0x00099754:{1|0|1}
// PON_FIXTURE uphdr: poke=0x40600008:{0|0x100} poke=0x40600490:{1|2} poke=0x40600494:2
// PON_FIXTURE uphdr: out=0x00083A70:0@0:0x3F800000 out=0x00083A70:0@4:0 out=0x00083A70:0@8:0xBF800000
// PON_FIXTURE uphdr: poke=0x400001F8:{0|900|2000} poke=0x403006B0:{1000|50}
// PON_FIXTURE uphdr: poke=0x40200660:{0|0x40700000} poke=0x4070041C:0x40800000 poke=0x400001B4:{0|0x40800000}
// PON_FIXTURE uphdr: poke=0x40600244:{0|0x40900000} poke=0x4060025C:{7|0xFFFF} stub=0x000A0921:{0|5|-1}
// PON_FIXTURE uphdr: poke=0x401001A0:0x40A00000 poke=0x40A00004:3 stub=0x000A29C1:{0x40B00000|0}
// PON_FIXTURE uphdr: poke=0x40B0007C:0x40C00000 poke=0x00303AFC:{9|0x12345}
// PON_FIXTURE uphdr: out=0x0008444F:0@0:0x41200000 out=0x0008444F:0@4:0 out=0x0008444F:0@8:0x42C80000
// PON_FIXTURE uphdr: poke=0x40A00054:{3|0|1|2} poke=0x40A00084:0x40D00000
// PON_FIXTURE uphdr: poke=0x40D00000:{0|0x100} poke=0x40D00038:{0x40E00000|0} poke=0x40D00010:{0x42C80000|0}
// PON_FIXTURE uphdr: poke=0x40D0003C:{0|0x100} poke=0x40D00074:{0x40E00000|0x40E00000} poke=0x40D0004C:0x41200000
// PON_FIXTURE uphdr: poke=0x40D00078:0 poke=0x40D000B0:0x40E00000 poke=0x40D00088:0x41A00000
// PON_FIXTURE uphdr: stub=0x00113376:f{100|1e6|40000|90000} stub=0x001F91A8:f{10|100|300}
// PON_FIXTURE uphdr: poke=0x400002C8:{0|0x40D00000|0x40D0003C|0x40F00000} poke=0x40F00038:0x40E00000
// PON_FIXTURE uphdr: poke=0x40600094:{0|32|5} poke=0x40300004:{0|64|1} poke=0x406002D4:{0|300} poke=0x406002D8:5
// PON_TEST: args=0x40000000 ret=void seeds=512 use=uphdr
PON_FUNC(0x0009006B) void AI_UpdateHeader(SX2AIHeader* h) {
    SX2AIActor* a = h->actor;
    Vec3 pos = a->pos;
    h->m_B6 = 0;
    if (a->ai->m_5D4 & 0x200)
        return;
    u8 quiet = 0;
    if (SX2AI_PlayerActor()->header->m_B1 & 0x80) {
        quiet = 1;
    } else {
        if (h->brain->Fn_00099754() && !(h->brain->flags & 0x100) && h->brain->m_490 != h->brain->m_494)
            h->brain->Fn_0009BCEF();
        Vec3 dir;
        h->Backward(&dir);
        ((SX2AIHeadTrack*)((u8*)h + 0x64))->Update_00088A2F(h, h->actor->pos, dir);
        if (h->m_1F8 + 60 < SX2AI_LevelTime()) {
            SX2AIActorAI* ai = h->actor->ai;
            if (ai->m_5D4 & 0x10000)
                ai->m_5D4 &= ~0x10000u;
        }
    }
    SX2AIActor* act = h->actor;
    SX2AIActorAI* ai = act->ai;
    if ((ai->m_5D4 & 4) && ai->m_660 != NULL) {
        SX2AIActor* t = ai->m_660->actor;
        if (h->m_1B4 != t)
            h->m_1B4 = t;
    }
    if (!quiet && !(act->ai->m_5D4 & 0x800)) {
        SX3AIBrain* b = h->brain;
        s32 r;
        if (b->navMesh == NULL || (r = b->navMesh->FindPoly_000A0921(pos, h->brain->navPoly, 0)) <= 0) {
            SX2AINavMesh* mesh = g_navMeshes_00300830.FindMesh_000A29C1(h->actor->team->id, pos, 0, 1);
            if (mesh != NULL) {
                h->brain->navMesh = mesh;
                h->brain->navRoute.Reset_0009FE6D(mesh->polys);
                r = g_navLastPoly_00303AFC;
            } else {
                r = 0;
            }
        }
        h->brain->navPoly = (s16)r;
    }
    SX2AITeam* team = h->actor->team;
    f32 best = 2.73e37f;
    SX2AIPath* bestPath = NULL;
    Vec3 hp;
    h->GetPosition(&hp);
    s32 n = team->pathCount;
    SX2AIPath* p = team->paths;
    if (n > 0) {
        do {
            if (!(p->flags & 0x100) && p->info != NULL) {
                f32 r = p->radius + 122.0f;
                if (p == h->path)
                    r = r + 30.0f;
                x87 d = Vec3_DistanceSqXZ(&hp, &p->pos);
                if (!(d > (x87)r * r)) {
                    x87 dd = sqrt((f64)d) - (x87)r;
                    f32 ddf = (f32)dd;
                    if ((x87)best > dd) {
                        best = ddf;
                        bestPath = p;
                    }
                }
            }
            p = (SX2AIPath*)((u8*)p + 0x3C);
        } while (--n);
        if (bestPath != NULL) {
            f32 r = bestPath->radius + 122.0f;
            f32 d = (f32)Vec3_DistanceSqXZ(&hp, &bestPath->pos);
            if (h->path != bestPath) {
                if (h->path != NULL)
                    AI_LeavePath_00085D77(h->path->info, h->actor);
                if (r * r > d)
                    h->EngageOnPath(bestPath, NULL);
                AI_EnterCorridor(bestPath, h->actor);
            }
            if (r * r > d)
                h->EngageOnPath(bestPath, NULL);
            goto engaged;
        }
    }
    if (h->path != NULL)
        AI_LeavePath_00085D77(h->path->info, h->actor);
engaged:
    if (quiet)
        return;
    h->FindNearestAttacker();
    h->UpdateEngaged();
    SX3AIBrain* b = h->brain;
    if (!((b->id ^ *(s32*)((u8*)g_gamePointers + 4)) & 0x1F) && b->noiseRange > 0)
        AI_AlertEnemies(h, (f32)b->noiseRange, b->noiseLevel, true);
    h->m_B4 = 0;
}

// ---- the player's lock-on --------------------------------------------------------------------

void AI_UpdateVisibility_00086840();        // AIHeader.cpp
PON_REF(0x00086840, &AI_UpdateVisibility_00086840);
void AI_UpdatePlayerHidden_0008695F();      // AIHeader.cpp
PON_REF(0x0008695F, &AI_UpdatePlayerHidden_0008695F);
void AI_CheckPlayerLock_000869BA();         // AIHeader.cpp
PON_REF(0x000869BA, &AI_CheckPlayerLock_000869BA);
void AI_UpdateHitChance_00085EAE(SX2AIAimData* aim, SX2AIActor* weapon, SX2AIActor* shooter, bool moving);
PON_REF(0x00085EAE, &AI_UpdateHitChance_00085EAE);
void AI_ScatterAim_0008613D(SX2AIActor* weapon, SX2AIAimData* aim, Vec3* target);     // AIHeader.cpp
PON_REF(0x0008613D, &AI_ScatterAim_0008613D);
Vec3* __thiscall Mat4_TransformPoint_00038AF6(const Mat4* m, Vec3* result, const Vec3* v);
PON_REF(0x00038AF6, &Mat4_TransformPoint_00038AF6);
extern f32 g_aiFrameTime_002EECA4;          // the nominal time step (viewport +0x2B0 is divided by it)
PON_REF(0x002EECA4, &g_aiFrameTime_002EECA4);

// .bss: set when the player's stick switched targets, cleared once it is back
// within 0.1 of the centre (so one push switches once).
PON_DATA(0x002FBE44) u8 g_aiSwitchHeld;

// The player's aim without a lock: along the view of camera 0 (eye to target),
// as far as the weapon reaches (500 without one), the look point 200 above
// that; unless camera 9 runs, the aim point and the look heading follow it;
// both weapons aim at the aim point. `dir` is the caller's vector (a NULL
// camera leaves what it held).
static inline void SX2AI_AimAlongView(SX2AIActor* actor, SX2AICamera* cam9, Vec3* dir, bool moving) {
    SX2AICamera* cam = g_aiViewport_002EEC5C->blender->FindCamera(0, false, 1.0f);
    if (cam != NULL) {
        Vec3 target;
        Vec3 eye;
        f32 unused;
        cam->GetView(&target, &eye, &unused, &unused);
        dir->x = target.x - eye.x;
        dir->y = target.y - eye.y;
        dir->z = target.z - eye.z;
    }
    dir->Normalize_00023E46();
    SX2AIActor* w = actor->weapon;
    f32 y;
    if (w != NULL) {
        SX2AIWeaponStats* stats = w->weaponState->stats;
        f32 r = stats->range;
        SX2AIAimData* aim = w->aim;
        dir->x = r * dir->x;
        y = r * dir->y;
        dir->z = r * dir->z;
        if (aim != NULL)
            aim->m_5C = stats->range;
    } else {
        dir->x = dir->x * 500.0f;
        dir->z = dir->z * 500.0f;
        y = dir->y * 500.0f;
    }
    SX2AIHeader* h = actor->header;
    h->lookPoint.x = actor->pos.x + dir->x;
    h->lookPoint.y = actor->pos.y + y;
    h->lookPoint.z = actor->pos.z + dir->z;
    actor->header->lookPoint.y = actor->header->lookPoint.y + 200.0f;
    if (cam9 == NULL)
        actor->header->m_334 = actor->header->lookPoint;
    dir->y = 0.0f;
    dir->Normalize_00023E46();
    Vec2 flat;
    flat.x = dir->x;
    flat.y = dir->z;
    f32 heading = (f32)flat.HeadingDegrees();
    if (cam9 == NULL)
        actor->header->lookHeading = heading;
    if (actor->weapon != NULL && actor->weapon->aim != NULL) {
        actor->weapon->aim->targetPos = actor->header->m_334;
        AI_UpdateHitChance_00085EAE(actor->weapon->aim, actor->weapon, actor, moving);
        AI_ScatterAim_0008613D(actor->weapon, actor->weapon->aim, &actor->weapon->aim->targetPos);
    }
    if (actor->weapon2 != NULL && actor->weapon2->aim != NULL) {
        actor->weapon2->aim->targetPos = actor->header->m_334;
        AI_UpdateHitChance_00085EAE(actor->weapon2->aim, actor->weapon2, actor, moving);
        AI_ScatterAim_0008613D(actor->weapon2, actor->weapon2->aim, &actor->weapon2->aim->targetPos);
    }
    actor->m_88 |= 0x400;
    g_aiPlayer_002CF220->m_1A3 = 0;
}

// The player's lock-on, once per update (from the 5th update of a level):
// visibility, hiding and the lock check first, then by the player object's
// mode (+0x1A8):
// - 0 (free aim): the lock target (an actor's chest or an object) within the
//   weapon's widest yaw, else 140 up and the weapon's reach ahead of the actor
//   becomes the aim point; the weapons aim at the aim point's direction on the
//   XZ plane, as far as the player's weapon reaches, at the aim point's height.
// - otherwise (locked): a lock on an actor no longer seen (+0x4C8 bit 0) is
//   dropped; without a lock the actor aims along the view; the stick (blend
//   state +0x18 / +0x1C, hypothesis) past 0.2 switches targets right or left
//   once until it is centred again. A new target is searched when the lock was
//   dropped or switched, else the lock's distance is updated; the weapons lock
//   on it and their hit chance and scatter are updated (moving: actor +0xA0
//   bit 0x80000). Unless the mode is 2 or 3 the actor then aims along the view
//   and the lock is cleared.
// Camera 9 (found first) has its flags 0xF1 / 0xF2 cleared at the end.
// PON_FIXTURE plock: poke=0x002EEC54:0x40900000 poke=0x40900004:{5|100|4|5} poke=0x40900144:{0x40A00000|0x40A00000|0}
// PON_FIXTURE plock: poke=0x40A00420:{0x40400000|0} poke=0x40A0041C:{0x40500000|0}
// PON_FIXTURE plock: poke=0x4000016C:0x40100000 poke=0x40000178:{0x40200000|0x40200000|0}
// PON_FIXTURE plock: poke=0x400003E0:{0|0x40300000|0x40300000} poke=0x400003E4:{0|0x40310000}
// PON_FIXTURE plock: poke=0x40000420:{0x40400000|0x40400000|0} poke=0x4000041C:{0x40500000|0}
// PON_FIXTURE plock: poke=0x400004C8:{0|0|1|4} poke=0x400000A0:{0|0x80000}
// PON_FIXTURE plock: poke=0x400000CC:{0x41200000|0} poke=0x400000D0:0x42C80000 poke=0x400000D4:{0xC1A00000|0x3F800000}
// PON_FIXTURE plock: poke=0x402005D4:{0|4|0x800|0x804} poke=0x40200660:{0|0x40600000} poke=0x4060041C:0x40700000
// PON_FIXTURE plock: poke=0x40300004:{0|0x40800000} poke=0x40300008:{0|0x40700000|0x40700000}
// PON_FIXTURE plock: poke=0x40300060:{0|0x3F800000|0xBF800000|0x7FC00000} poke=0x4030005C:0x42480000
// PON_FIXTURE plock: poke=0x40310060:0x40400000 poke=0x4031005C:0x40A00000
// PON_FIXTURE plock: poke=0x407004C8:{0|1|1} poke=0x407000CC:{0x42C80000|0} poke=0x407000D0:0x41200000 poke=0x407000D4:0xC2480000
// PON_FIXTURE plock: poke=0x40800040:{0x43480000|0} poke=0x40800044:0x41F00000 poke=0x40800048:{0x3F000000|0xC3480000}
// PON_FIXTURE plock: poke=0x404003E8:{0x40410000|0x40410000|0} poke=0x4040043C:{0x40420000|0x40420000|0}
// PON_FIXTURE plock: poke=0x40420128:0x40430000 poke=0x4042012C:{0|0|1}
// PON_FIXTURE plock: poke=0x40430018:{0x447A0000|0x437A8000} poke=0x404300D0:{30|90|180}
// PON_FIXTURE plock: poke=0x40410010:{0x41200000|0xC0400000} poke=0x4041000C:0x42C80000 poke=0x40410014:0x43480000
// PON_FIXTURE plock: poke=0x405003E8:{0x40510000|0} poke=0x4050043C:0x40520000 poke=0x40520128:0x40430000
// PON_FIXTURE plock: poke=0x40510010:{0x41A00000|0x3F800000} poke=0x4051000C:0xC2C80000 poke=0x40510014:0x41200000
// PON_FIXTURE plock: poke=0x002CF220:0x40B00000 poke=0x40B001A0:{0|0x01000000|0x01010101|0x00010000|0x01000001}
// PON_FIXTURE plock: poke=0x40B001A8:{0|0|1|2|3|1}
// PON_FIXTURE plock: poke=0x002EEC5C:0x40C00000 poke=0x40C002AC:0x40D00000 poke=0x40C002B0:{0x3F800000|0x3F000000}
// PON_FIXTURE plock: poke=0x40D000DC:{0|0|0|1} poke=0x40D000A4:0x40E00000
// PON_FIXTURE plock: poke=0x40E00018:{0|0x3E99999A|0xBE99999A|0x3D4CCCCD|0x7FC00000|0xBD4CCCCD|0x3E4CCCCD|0x3E570A3D|0xBE4CCCCD}
// PON_FIXTURE plock: poke=0x40E0001C:{0|0x3E99999A|0xBD4CCCCD|0x3E4CCCCD|0x3E800000}
// PON_FIXTURE plock: stub=0x00054C97:{0x40F00000|0x40F00000|0} poke=0x40F00000:0x40F10000 poke=0x40F1001C:0x0004CD05
// PON_FIXTURE plock: poke=0x40F000F0:{0|0x01010101}
// PON_FIXTURE plock: out=0x0004CD05:0@0:{0x42C80000|0} out=0x0004CD05:0@4:0x41200000 out=0x0004CD05:0@8:{0xC2480000|0x3F800000}
// PON_FIXTURE plock: out=0x0004CD05:1@0:{0|0x41200000} out=0x0004CD05:1@4:0x40A00000 out=0x0004CD05:1@8:0x42C80000
// PON_FIXTURE plock: poke=0x002FBE44:{0|0|1} poke=0x002EED68:{0|0|0x80000000} poke=0x002EECA4:{0x3F800000|0x41F00000}
// PON_FIXTURE plock: out=0x0008AAE7:2@0:{0|0x40700000|0|0x40700000|0|0x40700000|0|0x40700000}
// PON_FIXTURE plock: out=0x0008AAE7:3@0:{0|0|0x40800000|0x40800000|0|0|0x40800000|0x40800000}
// PON_FIXTURE plock: out=0x0008AAE7:4@0:{0|1|2|2|4|1|5|0}
// PON_FIXTURE plock: stub=0x000866BC:0x41000000 poke=0x41000000:0x3F800000 poke=0x41000004:0x40000000 poke=0x41000008:0x40400000
// PON_FIXTURE plock: stub=0x0002E030:f{10|-100|45|200|-29.5|90|-30|180} stub=0x00019E36:f{100|0.5|1e3}
// PON_FIXTURE plock: stub=0x00112C99:f{90|-45.5|1e2} stub=0x000B5077:{0|0x40400000|0x40400000}
// PON_FIXTURE plock: out=0x00038AF6:0@0:0x41200000 out=0x00038AF6:0@4:0x430C0000 out=0x00038AF6:0@8:0xC3FA0000
// PON_FIXTURE plock: out=0x0008A845:0@0x3E0:{0x40300000|0x40300000|0}
// PON_TEST: args=0x40000000 ret=void seeds=2048 use=plock
PON_FUNC(0x0009042C) void AI_UpdatePlayerLock(SX2AIActor* actor) {
    s32 type = 0;
    u32 aimFlags = 0;
    u8 relock = 0;
    u8 left = 0;
    u8 right = 0;
    SX2AIActor* target = NULL;
    void* object = NULL;
    if (g_gamePointers->m_004 < 5)
        return;
    Actor_Weapon_000B5077(actor);
    Actor_Weapon2_000B5059(actor);
    SX2AICamera* cam9 = g_aiViewport_002EEC5C->blender->FindCamera(9, false, 1.0f);
    AI_UpdateVisibility_00086840();
    AI_UpdatePlayerHidden_0008695F();
    AI_CheckPlayerLock_000869BA();
    actor->header->m_344 = 0;
    SX2AIAimData* lock = actor->m_3E0;
    if (lock != NULL) {
        SX2AIActorAI* ai = actor->ai;
        if (ai != NULL && (ai->m_5D4 & 4) && ai->m_660 != NULL)
            lock->target = ai->m_660->actor;
    }
    Vec3 dir;
    Vec3 d;
    Vec3 tmp;
    SX2AIAimData* l;
    SX2AILockObject* o;
    if (g_aiPlayer_002CF220->m_1A8 == 0) {
        g_aiPlayer_002CF220->m_1A3 = 0;
        if (g_aiViewport_002EEC5C->blender->m_DC != 0)
            goto done;
        AI_FindLockTarget(actor, 0, &target, &object, &type);
        actor->m_88 &= ~0x400u;
        if (type != 4) {
            SX2AILockObject* obj = (SX2AILockObject*)object;
            u8 have = 0;
            if (target != NULL) {
                Vec3* p = AI_AimPoint_000866BC(&tmp, target, 0.75f);
                dir.x = p->x;
                dir.y = p->y;
                dir.z = p->z;
                have = 1;
            } else if (obj != NULL) {
                dir.x = obj->aim.x;
                dir.y = obj->aim.y;
                dir.z = obj->aim.z;
                have = 1;
            }
            SX2AIActor* w = actor->weapon;
            if (w != NULL && have == 1) {
                x87 yaw = actor->header->YawTo_0002E030(&dir);
                w = actor->weapon;
                if (fabs((f64)yaw) > (f64)w->weaponState->stats->maxAngle) {
                    obj = NULL;
                    target = NULL;
                }
            }
            if (target != NULL) {
                Vec3* p = AI_AimPoint_000866BC(&tmp, target, 0.75f);
                actor->header->m_334 = *p;
                actor->header->m_344 = 1;
            } else if (obj != NULL) {
                actor->header->m_334 = obj->aim;
                actor->header->m_344 = 1;
            } else if (g_aiViewport_002EEC5C->blender->m_DC == 0) {
                Vec3 off;
                off.y = 140.0f;
                off.x = 0.0f;
                off.z = -500.0f;
                if (w != NULL && w->weaponState != NULL)
                    off.z = 0.0f - w->weaponState->stats->range;
                Mat4 m(*(const Mat4*)actor->matrix);
                Vec3 out;
                Mat4_TransformPoint_00038AF6(&m, &out, &off);
                if (!(actor->ai->m_5D4 & 0x800)) {
                    SX2AIHeader* h = actor->header;
                    h->m_334.x = out.x;
                    h->m_334.y = out.y;
                    h->m_334.z = out.z;
                    actor->header->m_344 = 0;
                }
            }
        }
        actor->m_3E0 = NULL;
        actor->m_3E4 = NULL;
        if (actor->weapon != NULL && actor->weapon->aim != NULL) {
            SX2AIAimData* aim = actor->weapon->aim;
            aim->targetPos = actor->header->m_334;
            actor->weapon->aim->m_68 = 0;
            actor->weapon->aim->m_60 = 0.0f;
            SX2AIAimData** pa = &actor->weapon->aim;
            d.x = (*pa)->targetPos.x - actor->pos.x;
            d.z = (*pa)->targetPos.z - actor->pos.z;
            aim = *pa;
            f32 y = aim->targetPos.y;
            d.y = 0.0f;
            aim->targetPos.x = 0.0f;
            aim->targetPos.y = 0.0f;
            aim->targetPos.z = 0.0f;
            d.Normalize_00023E46();
            SX2AIActor* pw;
            if (g_aiPlayer_002CF220 != NULL && (pw = SX2AI_PlayerActor()->weapon) != NULL) {
                f32 r = pw->weaponState->stats->range;
                d.x = r * d.x;
                d.y = r * d.y;
                d.z = d.z * r;
            } else {
                d.x = d.x * 500.0f;
                d.y = d.y * 500.0f;
                d.z = d.z * 500.0f;
            }
            actor->weapon->aim->m_5C = (f32)AI_Vec3Length_00019E36(&d);
            aim = actor->weapon->aim;
            aim->targetPos.y = actor->pos.y + d.y;
            aim->targetPos.x = d.x + actor->pos.x;
            aim->targetPos.z = actor->pos.z + d.z;
            actor->weapon->aim->targetPos.y = y;
            AI_UpdateHitChance_00085EAE(actor->weapon->aim, actor->weapon, actor, false);
            AI_ScatterAim_0008613D(actor->weapon, actor->weapon->aim, &actor->weapon->aim->targetPos);
        }
        if (actor->weapon2 != NULL && actor->weapon2->aim != NULL) {
            SX2AIAimData* aim = actor->weapon2->aim;
            aim->targetPos = actor->header->m_334;
            actor->weapon2->aim->m_68 = 0;
            actor->weapon2->aim->m_60 = 0.0f;
            SX2AIAimData** pa = &actor->weapon2->aim;
            d.x = (*pa)->targetPos.x - actor->pos.x;
            d.z = (*pa)->targetPos.z - actor->pos.z;
            aim = *pa;
            f32 y = aim->targetPos.y;
            d.y = 0.0f;
            aim->targetPos.x = 0.0f;
            aim->targetPos.y = 0.0f;
            aim->targetPos.z = 0.0f;
            d.Normalize_00023E46();
            SX2AIActor* pw;
            if (SX2AI_PlayerActor() != NULL && (pw = SX2AI_PlayerActor()->weapon2) != NULL) {
                f32 r = pw->weaponState->stats->range;
                d.x = r * d.x;
                d.y = r * d.y;
                d.z = d.z * r;
            } else {
                d.x = d.x * 500.0f;
                d.y = d.y * 500.0f;
                d.z = d.z * 500.0f;
            }
            actor->weapon2->aim->m_5C = (f32)AI_Vec3Length_00019E36(&d);
            aim = actor->weapon2->aim;
            aim->targetPos.y = actor->pos.y + d.y;
            aim->targetPos.x = d.x + actor->pos.x;
            aim->targetPos.z = actor->pos.z + d.z;
            actor->weapon2->aim->targetPos.y = y;
            AI_UpdateHitChance_00085EAE(actor->weapon2->aim, actor->weapon2, actor, false);
            AI_ScatterAim_0008613D(actor->weapon2, actor->weapon2->aim, &actor->weapon2->aim->targetPos);
        }
        goto done;
    }
    lock = actor->m_3E0;
    if (lock != NULL) {
        SX2AIActor* t = lock->target;
        if (t == NULL) {
            if (lock->object != NULL && g_aiPlayer_002CF220->m_1A3 != 0)
                relock = 1;
        } else {
            if (!(t->m_4C8 & 1)) {
                actor->header->m_1B4 = NULL;
                if (actor->m_3E0 != NULL) {
                    actor->m_3E0->m_60 = 0.0f;
                    actor->m_3E0->m_68 = 0;
                    actor->m_3E0->m_5C = 0.0f;
                    actor->m_3E0->m_74 = 0.0f;
                    actor->m_3E0->object = NULL;
                    actor->m_3E0->target = NULL;
                    actor->m_3E0->m_64 = 0.0f;
                }
                if (actor->m_3E4 != NULL) {
                    actor->m_3E4->m_68 = 0;
                    actor->m_3E4->m_60 = 0.0f;
                    actor->m_3E4->m_5C = 0.0f;
                    actor->m_3E4->m_74 = 0.0f;
                    actor->m_3E4->object = NULL;
                    actor->m_3E4->target = NULL;
                    actor->m_3E4->m_64 = 0.0f;
                }
                actor->m_3E0 = NULL;
                actor->m_3E4 = NULL;
                g_aiPlayer_002CF220->m_1A3 = 0;
                g_aiPlayer_002CF220->m_1A2 = 0;
                g_aiPlayer_002CF220->m_1A0 = 1;
                relock = 1;
                aimFlags = 2;
            }
            if (g_aiPlayer_002CF220->m_1A3 != 0)
                relock = 1;
        }
        SX2AIBlendState* stick = g_aiViewport_002EEC5C->blender->m_A4;
        f32 sy = stick->m_1C;
        f32 sx = stick->m_18;
        if (!g_aiSwitchHeld && !g_aiPlayer_002CF220->m_1A3) {
            if (sx > 0.2f) {
                g_aiPlayer_002CF220->m_1A3 = 1;
                g_aiPlayer_002CF220->m_1A4 = 0;
                g_aiPlayer_002CF220->m_1A0 = 1;
                g_aiPlayer_002CF220->m_1A2 = 0;
                right = 1;
                g_aiSwitchHeld = 1;
            }
            if (-0.2f > sx || (f64)sy > 0.25) {
                g_aiPlayer_002CF220->m_1A3 = 1;
                g_aiPlayer_002CF220->m_1A4 = 1;
                g_aiPlayer_002CF220->m_1A0 = 1;
                left = 1;
                g_aiSwitchHeld = 1;
                g_aiPlayer_002CF220->m_1A2 = 0;
            }
        } else {
            f32 ax = sx;
            if (sx < 0.0f)
                ax = 0.0f - sx;
            if (0.1f > ax) {
                f32 ay = sy;
                if (sy < 0.0f)
                    ay = 0.0f - sy;
                if (0.1f > ay)
                    g_aiSwitchHeld = 0;
            }
        }
    } else {
        relock = 1;
        aimFlags = 2;
        SX2AI_AimAlongView(actor, cam9, &dir, false);
    }
    if (right || left) {
        if (right)
            aimFlags |= 4;
        else
            aimFlags |= 8;
        if (actor->m_3E0 != NULL)
            actor->m_3E0->m_64 = 0.0f;
        if (actor->m_3E4 != NULL)
            actor->m_3E4->m_64 = 0.0f;
        relock = 1;
    }
    if (actor->m_A0 & 0x80000)
        aimFlags |= 0x10;
    if ((u32)g_aiPlatform_002EED68 & 0x80000000u)
        relock = 0;
    if (relock) {
        AI_FindLockTarget(actor, 0, &target, &object, &type);
        if (target == NULL && object == NULL && g_aiPlayer_002CF220->m_1A3 != 0) {
            l = actor->m_3E0;
            if (l != NULL) {
                if (l->target != NULL) {
                    target = l->target;
                    type = 5;
                }
                if (l->object != NULL) {
                    object = l->object;
                    type = 2;
                }
            }
        }
    } else {
        l = actor->m_3E0;
        if (l != NULL && l->target != NULL) {
            target = l->target;
            d.x = actor->pos.x - target->pos.x;
            d.y = actor->pos.y - target->pos.y;
            d.z = actor->pos.z - target->pos.z;
            actor->m_3E0->m_5C = (f32)AI_Vec3Length_00019E36(&d);
            type = 1;
        }
        l = actor->m_3E0;
        if (l != NULL && l->object != NULL) {
            o = (SX2AILockObject*)l->object;
            d.x = actor->pos.x - o->aim.x;
            d.y = actor->pos.y - o->aim.y;
            d.z = actor->pos.z - o->aim.z;
            object = o;
            actor->m_3E0->m_5C = (f32)AI_Vec3Length_00019E36(&d);
            type = 2;
        }
    }
    {
        u8 forced = 0;
        SX2AIActor* w = actor->weapon;
        if (w != NULL && w->weaponState != NULL && w->weaponState->m_12C != 0)
            forced = 1;
        if (Actor_Weapon_000B5077(actor) == NULL && !forced && !(actor->m_4C8 & 4))
            goto tail;
    }
    if (type >= 0) {
        if (type <= 1) {
            if (target == NULL) {
                if (!g_aiPlayer_002CF220->m_1A3) {
                    actor->m_3E0 = NULL;
                    actor->m_3E4 = NULL;
                }
            } else {
                AI_LockWeapons(actor, target, (u8*)object, true);
                if (actor->m_4C8 & 4) {
                    actor->header->m_334 = actor->m_3E0->targetPos;
                    actor->header->m_344 = 1;
                } else {
                    l = actor->m_3E0;
                    if (l != NULL) {
                        actor->header->m_334 = l->targetPos;
                        actor->header->m_344 = 1;
                    } else {
                        relock = 0;
                    }
                    l = actor->m_3E0;
                    SX2AI_OPAQUE(l);        // NULL when relock was cleared: the original reads 0x60
                    if (!relock)
                        goto keep;
                    l->m_60 = 0.0f;
                    actor->m_3E0->m_68 = 0;
                    d.x = actor->pos.x - target->pos.x;
                    d.y = actor->pos.y - target->pos.y;
                    d.z = actor->pos.z - target->pos.z;
                    goto length;
                }
            }
        } else if (type == 2) {
            o = (SX2AILockObject*)object;
            if (o == NULL) {
                actor->m_3E0 = NULL;
                actor->m_3E4 = NULL;
            } else if (!(actor->m_4C8 & 4)) {
                AI_LockWeapons(actor, target, (u8*)o, false);
                actor->header->m_334 = o->aim;
                actor->header->m_344 = 1;
                l = actor->m_3E0;
                if (relock) {
                    l->m_60 = 0.0f;
                    actor->m_3E0->m_68 = 0;
                    d.x = actor->pos.x - o->aim.x;
                    d.y = actor->pos.y - o->aim.y;
                    d.z = actor->pos.z - o->aim.z;
                length:
                    actor->m_3E0->m_5C = (f32)AI_Vec3Length_00019E36(&d);
                } else {
                keep:
                    if (l->m_60 >= 0.0f)
                        l->m_60 = g_aiViewport_002EEC5C->m_2B0 / g_aiFrameTime_002EECA4 + l->m_60;
                }
            }
        }
    }
    l = actor->m_3E0;
    if (l == NULL && actor->m_3E4 != NULL)
        actor->m_3E4 = NULL;
    if (actor->m_3E4 != NULL) {
        actor->m_3E4->m_60 = l->m_60;
        actor->m_3E4->m_5C = actor->m_3E0->m_5C;
        actor->m_3E4->object = actor->m_3E0->object;
        actor->m_3E4->target = actor->m_3E0->target;
    }
    if (!(actor->m_4C8 & 4)) {
        bool moving = (aimFlags >> 4) & 1;
        SX2AIActor* w = actor->weapon;
        if (actor->m_3E0 != NULL) {
            if (w != NULL) {
                AI_UpdateHitChance_00085EAE(actor->m_3E0, w, actor, moving);
                AI_ScatterAim_0008613D(actor->weapon, actor->m_3E0, &actor->m_3E0->targetPos);
            }
            if (actor->weapon2 != NULL && actor->m_3E4 != NULL) {
                AI_UpdateHitChance_00085EAE(actor->m_3E4, actor->weapon2, actor, moving);
                AI_ScatterAim_0008613D(actor->weapon2, actor->m_3E4, &actor->m_3E4->targetPos);
            }
        } else if (w->aim != NULL) {
            AI_UpdateHitChance_00085EAE(w->aim, w, actor, moving);
            if (actor->weapon != NULL) {
                AI_UpdateHitChance_00085EAE(actor->weapon->aim, actor->weapon, actor, moving);
                AI_ScatterAim_0008613D(actor->weapon, actor->weapon->aim, &actor->weapon->aim->targetPos);
            }
            if (actor->weapon2 != NULL) {
                AI_UpdateHitChance_00085EAE(actor->weapon2->aim, actor->weapon2, actor, moving);
                AI_ScatterAim_0008613D(actor->weapon2, actor->weapon2->aim, &actor->weapon2->aim->targetPos);
            }
        }
    }
tail:
    if (g_aiPlayer_002CF220->m_1A8 != 3 && g_aiPlayer_002CF220->m_1A8 != 2) {
        SX2AI_AimAlongView(actor, cam9, &dir, (aimFlags >> 4) & 1);
        actor->m_3E0 = NULL;
        actor->m_3E4 = NULL;
    }
done:
    if (cam9 != NULL) {
        cam9->m_F1 = 0;
        cam9->m_F2 = 0;
    }
}

// ---- death and hurt ----------------------------------------------------------------------------

PON_REF(0x000882A3, &SX2AIHeader::OnHit_000882A3);
PON_REF(0x000AF4C3, &SX2AIActor::Action_000AF4C3);
PON_REF(0x0009A013, &SX3AIBrain::StartAction_0009A013);
PON_REF(0x0009DFBD, &SX3AISquad::IsMember_0009DFBD);
PON_REF(0x0009E28C, &SX3AISquad::Broadcast_0009E28C);
PON_REF(0x0009D42B, &SX3AIOverlord::RemoveBrain_0009D42B);

// The actor died (only actors with a brain): barks by how it died (`how`: 1
// melee, 2 shot, 4 / 0x10, 8; without one, the header's last hurt kind, else a
// warning and a melee bark). Unless `how` has 0x20, the living allies of the
// dead within 1400 units that are not allies of the killer (or blocked by bit
// 4) hate the killer more: a fleeing one (+8 bit 0x10) remembers where it was
// (the first barks), the others react (seen: this header notices the attack;
// else they are hit-alerted at the dead's position), bark and look. A single
// such ally may bark once more. Then the header leaves its corridor, drops its
// target, its brain leaves the overlord, and the time of death is kept.
// PON_FIXTURE death: poke=0x4F000160:0x40000000 poke=0x40000498:{1|1|1|0} poke=0x4F000308:{0|1|2|0x20|0x1F}
// PON_FIXTURE death: poke=0x40000144:0x40100000 poke=0x4000014C:7 poke=0x4F00015C:{0x40200000|0x40200000|0}
// PON_FIXTURE death: poke=0x4030016C:{0x40400000|0x40400000|0} poke=0x40400060:0x40300000 poke=0x40300178:0x40500000
// PON_FIXTURE death: poke=0x405005D4:{0|0|0x200} poke=0x4040005C:0x40600000 poke=0x400000CC:0x41200000
// PON_FIXTURE death: poke=0x403000CC:{0x42C80000|0x45000000} poke=0x403000D0:0 poke=0x403000D4:0x41200000
// PON_FIXTURE death: stub=0x0009D177:{0x40200000|0x40700000|0x40800000|0x40900000|0|0x40700000|0x40800000}
// PON_FIXTURE death: poke=0x40700280:0x40A00000 poke=0x40800280:0x40B00000 poke=0x40900280:{0x40A00000|0x4F000100}
// PON_FIXTURE death: poke=0x40A00060:0x40C00000 poke=0x40B00060:{0x40C00000|0x40300000} poke=0x4F000160:0x40000000
// PON_FIXTURE death: poke=0x40C00178:0x40D00000 poke=0x40D005D4:{0|0|0|0x200} poke=0x40000178:0x40D00000
// PON_FIXTURE death: poke=0x40700084:{0|0|0|0x10} poke=0x4070008C:{0|0|0x10} poke=0x40800084:0 poke=0x4080008C:0
// PON_FIXTURE death: poke=0x40700008:{0|0x10|0} poke=0x40800008:{0x10|0} poke=0x40900008:{0|0x10}
// PON_FIXTURE death: stub=0x0009C298:{1|1|0|1|0|0} stub=0x00017DC0:f{100|1960000|1960000.5|3e6|nan}
// PON_FIXTURE death: stub=0x0008DB0C:{0|0|1} poke=0x40C0016C:0x40E00000 poke=0x40E000B8:{0|0x20|0x1000000|0x100}
// PON_FIXTURE death: poke=0x4F0003C8:{0|0x40F00000} poke=0x40F00038:0x41000000
// PON_FIXTURE death: out=0x0008444F:0@0:0x41200000 out=0x0008444F:0@4:0 out=0x0008444F:0@8:0x42C80000
// PON_FIXTURE death: poke=0x002EEC54:0x41100000 poke=0x411006B0:{1234|99}
// PON_TEST: conv=thiscall this=0x4F000100 args={0x40300000|0x40300000|0x40300000|0|0x40000000},{0|0|1|2|4|8|0x10|0x20|0x13}
// PON_TEST: ret=void seeds=1024 use=death
PON_FUNC(0x000917D4) void SX2AIHeader::OnDeath(SX2AIActor* killer, u32 how) {
    SX2AIActor* a = actor;
    if (!a->m_498)
        return;
    if (how == 0 && killer != NULL && killer != a)
        how = m_208;
    if (how & 1)
        AI_Bark_0008309E(a, 0x26, killer, 0, 0);
    if (how & 2)
        AI_Bark_0008309E(actor, 0x25, killer, 0, 0);
    if (how & 4)
        AI_Bark_0008309E(actor, 0x36, killer, 0, 0);
    if (how & 8)
        AI_Bark_0008309E(actor, 0x27, killer, 0, 0);
    if (how & 0x10)
        AI_Bark_0008309E(actor, 0x36, killer, 0, 0);
    if (how == 0) {
        RimTrace("Warning, character %s (%i) killed without being passed a death method... assuming death via melee\n",
                 actor->typeInfo->name, actor->m_14C);
        AI_Bark_0008309E(actor, 0x26, killer != NULL ? killer : NULL, 0, 0);
    }
    s32 count = 0;
    SX3AIBrain* last = NULL;
    if (!(how & 0x20)) {
        u8 barked = 0;
        if (killer != NULL && killer->header != NULL && !(killer->header->actor->ai->m_5D4 & 0x200) &&
            brain != NULL && killer != actor) {
            SX3AIBrain* b = g_aiOverlord_002FBEA8.Next_0009D177(NULL);
            if (b == NULL)
                goto cleanup;
            do {
                if (b == brain || (b->owner->actor->ai->m_5D4 & 0x200) || AI_Blocked(b, 4) ||
                    !b->Notify_0009C298(brain) || killer == b->owner->actor ||
                    b->Notify_0009C298(killer->header->brain))
                    continue;
                {
                    Vec3 tmp;
                    if (Vec3_DistanceSq_00017DC0(&killer->pos, b->owner->GetPosition(&tmp)) > (x87)1960000.0f)
                        continue;
                }
                count++;
                b->opinions.Add_0009C524(killer->header, 200);
                last = b;
                if (b->flags & 0x10) {
                    b->opinions.Add_0009C457(killer->header, killer->pos, 7, 0);
                    if (!barked) {
                        barked = 1;
                        AI_Bark_0008309E(b->owner->actor, 0xA, killer, 0, 0);
                    }
                    continue;
                }
                SX2AIActor* look;
                if (b->owner->CanEngage(killer) || b->owner->CanEngage(actor)) {
                    OnSeenAttack(killer->header);
                    b->opinions.AddF_0009C547(killer->header, 200);
                    look = killer;
                } else {
                    b->opinions.Add_0009C457(killer->header, killer->pos, 6, 0);
                    b->owner->OnHit_000882A3(killer->header, &actor->pos);
                    look = actor;
                }
                AI_Bark_0008309E(b->owner->actor, 0x35, killer, 0, 0);
                if (look != NULL)
                    b->owner->UpdateLook(look);
                b->owner->actor->Action_000AF4C3(0xB, 30.0f);
                b->Event_00097D02(0x3C);
            } while ((b = g_aiOverlord_002FBEA8.Next_0009D177(b)) != NULL);
            if (last != NULL && count == 1) {
                SX2AIActor* la = last->owner->actor;
                if (la->header->m_B8 & 0x21E18064)
                    AI_Bark_0008309E(la, 0x39, killer, 100, 1);
            }
        }
    }
cleanup:
    if (path != NULL)
        AI_LeavePath_00085D77(path->info, actor);
    SetTarget(NULL, true);
    if (brain != NULL)
        g_aiOverlord_002FBEA8.RemoveBrain_0009D42B(brain);
    m_194 = SX2AI_LevelTime();
}

// The debug setting at +0x278: the player's melee kills at once (hypothesis).
inline s32 SX2AI_DebugMeleeKills() {
    return *(s32*)((u8*)g_debugSettings + 0x278);
}

// The actor was hurt by `attacker` (`how`: 1 melee, 2 shot, 4 / 0x10, 8, as in
// OnDeath; damage 0 or less: no barks, below 0: no reaction). A dying actor
// (AI +0x5D6 bit 0x40) only records how it was hurt (melee wins; 4 / 8 do not
// overwrite melee). Otherwise: the hurt mark, the attacker, noise 22 for both
// actors on a melee hit, barks (a known attacker's melee hit gets 0x38 unless
// that bark is pending), a melee answer, the "shot" time and flags, squad
// events 0x100 / 0x200 / 0x800, and then, unless the attacker is an ally: the
// actor notices the attack, may turn on the attacker (unless blocked by bit
// 10, or the current target is nearer than a third of the attacker's distance
// on a shot), flinches, and its allies near the attacker (within 1800 units
// unless in its squad) hate the attacker by a quarter of the scaled damage and
// react. With the debug setting +0x278 the player's melee kills at once.
// PON_FIXTURE hurt: poke=0x4F000160:0x40000000 poke=0x40000178:{0x40100000|0x40100000|0x40100000|0x40200000}
// PON_FIXTURE hurt: poke=0x401005D4:{0|0|0|0x400000|0x200} poke=0x402005D4:0x400000 poke=0x4F000308:{0|1|8|0x10}
// PON_FIXTURE hurt: poke=0x401006C4:{0x41A00000|0x41B00000|0x42000000|0x7FC00000} poke=0x40300178:{0|0x40400000}
// PON_FIXTURE hurt: poke=0x404006C4:{0x41A00000|0x42000000} poke=0x4F00015C:{0x40500000|0x40500000|0x40500000|0}
// PON_FIXTURE hurt: poke=0x4030016C:0x40600000 poke=0x4060005C:0x40700000 poke=0x40600060:0x40300000
// PON_FIXTURE hurt: poke=0x404005D4:{0|0|0x200} poke=0x40300088:{0|0|0x10} poke=0x400004B4:{0|0x22}
// PON_FIXTURE hurt: execute=0x00083751 poke=0x4F0002FC:{0|1000|900} poke=0x002EEC54:0x40800000 poke=0x408006B0:{1000|50}
// PON_FIXTURE hurt: stub=0x0009C34F:{0|1|1} stub=0x0009C298:{0|0|1|0|1|0|0}
// PON_FIXTURE hurt: poke=0x40500088:{0|8|0x20|0x40|0x68} poke=0x4050027C:{0|0x40900000} poke=0x4050033C:{0|1}
// PON_FIXTURE hurt: stub=0x000836DE:{0|1|1} poke=0x40500084:{0|0x400|0|8} poke=0x4050008C:{0|0|0x400}
// PON_FIXTURE hurt: poke=0x4F0002B4:{0|0x40300000|0x40A00000|0x40A00000} poke=0x40A000CC:{0x41200000|0x43480000}
// PON_FIXTURE hurt: stub=0x00113376:f{100|10000|1e6|8100|900.5} stub=0x001F91A8:f{10|30|100|1e3}
// PON_FIXTURE hurt: poke=0x40500008:{0|0x10} poke=0x40600060:0x40300000 poke=0x406001B4:{0|0x40000000}
// PON_FIXTURE hurt: stub=0x0009D177:{0x40500000|0x40B00000|0x40C00000|0x40D00000|0|0x40B00000}
// PON_FIXTURE hurt: poke=0x40B00280:{0x4F000100|0x40E00000} poke=0x40C00280:0x40E00000 poke=0x40D00280:0x40E00000
// PON_FIXTURE hurt: poke=0x40E00060:0x40F00000 poke=0x40B00084:{0|8} poke=0x40C0008C:{0|8|0}
// PON_FIXTURE hurt: stub=0x0009DFBD:{0|1|1} stub=0x00017DC0:f{100|3240000|3240000.5|4e6}
// PON_FIXTURE hurt: stub=0x0008DB0C:{0|0|1} stub=0x0004BDF5:{10|17} poke=0x4030014C:{3|9}
// PON_FIXTURE hurt: poke=0x002EF594:0x41000000 poke=0x41000278:{0|1} stub=0x000AF083:{1|0}
// PON_FIXTURE hurt: out=0x0008444F:0@0:0x41200000 out=0x0008444F:0@4:0 out=0x0008444F:0@8:0x42C80000
// PON_TEST: conv=thiscall this=0x4F000100 ret=void seeds=2048 use=hurt
// PON_TEST: args={0x40300000|0x40300000|0x40300000|0},{0|1|-1|5|100|-7},{0|1|2|3|4|8|0x10|0x11|0x12|0x1F}
PON_FUNC(0x00091BCD) void SX2AIHeader::OnHurt(SX2AIActor* attacker, s32 damage, u32 how) {
    SX2AIActor* a = actor;
    if (a->ai->m_5D4 & 0x400000) {
        if (how == 0)
            return;
        u16 cur = m_208;
        if (cur != 0 && !(how & 1)) {
            if (!(how & 0xC))
                return;
            if (cur & 1)
                return;
        }
        m_208 = (u16)how;
        return;
    }
    if (how != 0)
        m_208 = (u16)how;
    a->m_90 |= 2;
    if (attacker != NULL)
        m_1DC = attacker;
    if (damage > -1 && (how & 1) && !(how & 0x10)) {
        f32 noise = 22.0f;
        if (attacker != NULL && attacker->ai != NULL && noise > attacker->ai->m_6C4)
            attacker->ai->m_6C4 = noise;
        SX2AIActorAI* ai = actor->ai;
        if (ai != NULL && noise > ai->m_6C4)
            ai->m_6C4 = noise;
    }
    if (brain == NULL)
        return;
    if (damage > 0) {
        if (how & 1) {
            if (attacker != NULL && !IsRecent(0x2D) && brain->Knows_0009C34F(attacker->header, -1, 900) &&
                actor->barkEvent != 0x22)
                AI_Bark_0008309E(actor, 0x38, attacker, 0, 0);
            else
                AI_Bark_0008309E(actor, 0x22, attacker, 0, 0);
            if (!IsRecent(0x2D) && attacker != NULL)
                TryMelee(attacker);
        }
        if (how & 2)
            AI_Bark_0008309E(actor, 0x21, attacker, 0, 0);
        if (how & 4)
            AI_Bark_0008309E(actor, 0x36, attacker, 0, 0);
        if (how & 8)
            AI_Bark_0008309E(actor, 0x23, attacker, 0, 0);
        if (how & 0x10)
            AI_Bark_0008309E(actor, 0x36, attacker, 0, 0);
    }
    u32 shot = how & 2;
    if (shot) {
        if (brain->m_88 & 8)
            brain->ClearFlags_0009BF82(8);
        if (attacker == NULL || !brain->Notify_0009C298(attacker->header->brain)) {
            m_1F8 = SX2AI_LevelTime();
            actor->ai->m_5D4 |= 0x10000;
            if (brain->m_88 & 0x20)
                brain->ClearFlags_0009BF82(0x20);
        }
        if (damage > 0)
            AI_Bark_0008309E(actor, 0x19, attacker, 0, 0);
    }
    if (brain->squad != NULL)
        brain->squad->Broadcast_0009E28C(0x100);
    if (attacker == NULL)
        return;
    if (damage > -1) {
        if (brain->m_88 & 0x40)
            brain->ClearFlags_0009BF82(0x40);
        if (brain->squad != NULL) {
            brain->squad->Broadcast_0009E28C(0x200);
            if (!(how & 1))
                goto scale;
            brain->squad->Broadcast_0009E28C(0x800);
        }
        if ((how & 1) && CanActAlone() && brain->m_33C != 0)
            brain->SetMove_00097945(0, 0, 0);
    }
scale:
    {
        if (damage < 1)
            damage = 1;
        u32 melee = how & 1;
        f32 f = (f32)damage;
        if (melee)
            f = f * 4.0f;
        else if (shot)
            f = f * 1.5f;
        else
            f = f * 2.0f;
        s32 amount = (s32)f;
        if (brain->Notify_0009C298(attacker->header->brain))
            return;
        SX2AIHeader* ah = attacker->header;
        if (!(ah->actor->ai->m_5D4 & 0x200) && !(attacker->m_88 & 0x10) && !brain->Notify_0009C298(ah->brain)) {
            OnSeenAttack(attacker->header);
            if (!AI_Blocked(brain, 10)) {
                SX2AIActor* t = m_1B4;
                if (t != NULL) {
                    if (t == attacker)
                        goto flinch;
                    if (!melee) {
                        Vec3 tmp;
                        x87 r = (x87)sqrt((f64)Vec3_DistanceSqXZ(GetPosition(&tmp), &t->pos)) * (x87)3.0f;
                        f32 lim = (f32)(r * r);
                        if (!((x87)lim > Vec3_DistanceSqXZ(GetPosition(&tmp), &attacker->pos)))
                            goto flinch;
                    }
                }
                SetTarget(attacker, false);
            }
        flinch:
            if (!(brain->flags & 0x10))
                Flinch(attacker->header, 8);
            if (m_1B4 == attacker) {
                brain->SetFlags_000629AD(6);
                brain->Event_0009AA64(0, 0, NULL, attacker);
            }
        }
        ah = attacker->header;
        if (!(ah->actor->ai->m_5D4 & 0x200) && ah->m_1B4 == actor)
            m_1F0 = attacker;
        if (!(attacker->header->actor->ai->m_5D4 & 0x200) && !(attacker->m_88 & 0x10)) {
            SX3AIBrain* o = g_aiOverlord_002FBEA8.Next_0009D177(NULL);
            while (o != NULL) {
                if (o->owner != this && o->Notify_0009C298(brain) && !o->Notify_0009C298(attacker->header->brain)) {
                    if (brain->squad == NULL || !brain->squad->IsMember_0009DFBD(o) || AI_Blocked(o, 3) ||
                        AI_Blocked(brain, 3)) {
                        Vec3 tmp;
                        if (Vec3_DistanceSq_00017DC0(&attacker->pos, o->owner->GetPosition(&tmp)) > (x87)3240000.0f)
                            goto next;
                    }
                    o->opinions.Add_0009C524(attacker->header, (s32)((f32)amount * 0.25f));
                    s32 kind;
                    if (o->owner->CanEngage(attacker) || o->owner->CanEngage(actor)) {
                        kind = 10;
                    } else {
                        if (!(how & 0x10))
                            goto next;
                        kind = 7;
                    }
                    o->opinions.Add_0009C457(attacker->header, attacker->pos, kind, 0);
                    if (brain->flags & 0x10) {
                        AI_Bark_0008309E(o->owner->actor, 9, attacker, 0, 0);
                    } else {
                        AI_Bark_0008309E(o->owner->actor, 0x34, attacker, 0, 0);
                        o->StartAction_0009A013(0xC, attacker->m_14C, 0, 0);
                        o->StartAction_0009A013(0x1B, AI_RandomRange_0004BDF5(10, 0x19), 0, 0);
                    }
                    OnSeenAttack(attacker->header);
                }
            next:
                o = g_aiOverlord_002FBEA8.Next_0009D177(o);
            }
        }
        if (SX2AI_DebugMeleeKills() != 0 && melee && attacker->IsPlayer_000AF083()) {
            actor->m_3C0 = 0.0f;
            if (actor->ai != NULL)
                actor->ai->m_5D4 |= 0x400000;
            m_208 = 1;
            OnDeath(actor, 1);
        }
    }
}

// ---- steering on the nav meshes ----------------------------------------------------------------

PON_REF(0x000A3C10, &SX2AINavMesh::Steer_000A3C10);
PON_REF(0x00083459, &SX2AINavMesh::GetLink_00083459);
PON_REF(0x000A39D1, &SX2AINavMeshManager::SetPosition_000A39D1);
PON_REF(0x0009FE91, &SX2AINavRoute::Init_0009FE91);
// A debug object of the next file (.data 0x002D094C) whose marker method is
// empty in this build.
struct SX2AIDebugMarks {
    void Mark_0009C255(s32 a1, SX2AIHeader* h, s32 a3, s32 a4, s32 a5);
    void Line_0009C252(s32 a1, Vec3 p, s32 a3, s32 a4, s32 a5);            // empty too
    void Mark_0009C258(s32 a1, s32 a2, SX2AIHeader* h, s32 a4, s32 a5, s32 a6);  // empty too
};
extern SX2AIDebugMarks g_aiDebugMarks_002D094C;
PON_REF(0x002D094C, &g_aiDebugMarks_002D094C);
PON_REF(0x0009C255, &SX2AIDebugMarks::Mark_0009C255);
PON_REF(0x0009C252, &SX2AIDebugMarks::Line_0009C252);
PON_REF(0x0009C258, &SX2AIDebugMarks::Mark_0009C258);

// The point to walk to on the way to `target`: the brain's route on its nav
// mesh (found again by the zone and position when lost) steers; states 7 / 8
// moved the route onto another mesh, 5 / 6 stop the brain's move, 9 enters
// the polygon's link node (unless a next node is set), 2 / 4 look for the
// mesh again. Without a mesh the target itself is returned.
// PON_FIXTURE steer: poke=0x4F000314:{0|0x0500|0x0300} poke=0x4F00015C:0x40000000 poke=0x4F000160:0x40100000
// PON_FIXTURE steer: poke=0x401001A0:0x40200000 poke=0x40200004:{1|2} poke=0x400000CC:0x41200000 poke=0x400000D0:0
// PON_FIXTURE steer: poke=0x401000CC:0x41200000 poke=0x401000D0:0x42C80000 poke=0x401000D4:0xC1A00000
// PON_FIXTURE steer: poke=0x40000244:{0|0x40300000|0x40300000} poke=0x4030007C:0x40310000 poke=0x4040007C:0x40410000
// PON_FIXTURE steer: stub=0x000A39D1:{0|0x40300000|0x40400000} stub=0x000A3C10:{0|2|4|5|6|7|8|9|1|3}
// PON_FIXTURE steer: poke=0x40000258:{0|0x100|0x200} poke=0x00300830:{0x40300000|0} poke=0x00300834:0x40400000
// PON_FIXTURE steer: poke=0x00300838:{0x40300000|0x40500000} poke=0x4050007C:0x40510000
// PON_FIXTURE steer: stub=0x000A29C1:{0|0x40300000|0x40400000} poke=0x4F000368:{0|0|0x40600000}
// PON_FIXTURE steer: poke=0x4000025C:{5|0xFFFF|0x8001} stub=0x00083459:0x40700000 out=0x0008DC29:ecx@0x268:0x40600000
// PON_FIXTURE steer: poke=0x40600038:0x3F800000 poke=0x4060003C:0x40000000 poke=0x40600040:0x40400000
// PON_FIXTURE steer: poke=0x40800000:0x42C80000 poke=0x40800004:0x41200000 poke=0x40800008:0xC2C80000
// PON_FIXTURE steer: poke=0x40000248:0x44160000 poke=0x4000024C:0x3F000000 poke=0x40000250:0x41A00000
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40900000,0x40800000 ret=ptr seeds=512 use=steer
PON_FUNC(0x00092262) Vec3* SX2AIHeader::Steer(Vec3* out, const Vec3* target) {
    brain->Fn_00097B2A(m_315 == 5, 1);
    SX2AIActor* a = actor;
    Vec3 dir;
    dir.x = target->x;
    dir.y = target->y;
    dir.z = target->z;
    s32 state = 0;
    Vec3* pos = &a->pos;
    SX2AINavMesh* m = g_navMeshes_00300830.SetPosition_000A39D1(a->team->id, pos, &brain->navRoute);
    if (m != NULL && m != brain->navMesh)
        brain->navMesh = m;
    if (brain->navMesh != NULL) {
        state = brain->navMesh->Steer_000A3C10(*pos, *target, &brain->navRoute);
        dir.x = brain->navRoute.target.x;
        dir.y = brain->navRoute.target.y;
        dir.z = brain->navRoute.target.z;
        if ((state == 8 || state == 7) &&
            brain->navMesh != g_navMeshes_00300830.meshes[brain->navRoute.mesh]) {
            brain->navMesh = g_navMeshes_00300830.meshes[brain->navRoute.mesh];
            brain->navRoute.Init_0009FE91(brain->navMesh->polys, 0);
        }
    } else {
        m = g_navMeshes_00300830.FindMesh_000A29C1(actor->team->id, *pos, 0, 0);
        if (m == NULL)
            goto done;
        brain->navMesh = m;
        brain->navRoute.Init_0009FE91(brain->navMesh->polys, 0);
    }
    if (state == 6 || state == 5)
        brain->SetMove_00097945(0, 0, 0);
    if (state == 9) {
        if (nextNode != NULL)
            goto done;
        SetPathNode(brain->navMesh->GetLink_00083459(brain->navPoly));
        dir.x = nextNode->pos.x;
        dir.y = nextNode->pos.y;
        dir.z = nextNode->pos.z;
    }
    if (state == 2 || state == 4) {
        m = g_navMeshes_00300830.FindMesh_000A29C1(actor->team->id, *pos, 0, 0);
        if (m != NULL && m != brain->navMesh) {
            brain->navMesh = m;
            brain->navRoute.Init_0009FE91(brain->navMesh->polys, 0);
        }
        g_aiDebugMarks_002D094C.Mark_0009C255(-20, this, 0xFF, 0xFF, 0);
    }
done:
    out->x = dir.x;
    out->y = dir.y;
    out->z = dir.z;
    return out;
}

// ---- event times -------------------------------------------------------------------------------

// An actor's "EventTime" record (0xC bytes, actor+0x168 list).
struct SX2AIEventTime {
    s32 id;
    s32 time;                   // in the actor's clock (+0x94)
    SX2AIEventTime* next;
};
s32 AI_EventTime_000AE29E(SX2AIEventTime* list, s32 id);       // -1 when not listed
PON_REF(0x000AE29E, &AI_EventTime_000AE29E);
void AI_SetEventTime_000AE2C0(SX2AIActor* actor, s32 id, s32 time);    // adds the record when missing
PON_REF(0x000AE2C0, &AI_SetEventTime_000AE2C0);
x87 AI_RandomFloat_0004BE19(f32 scale, BOOL positive);         // SXCamera.cpp's Random_Float, in ST0
PON_REF(0x0004BE19, &AI_RandomFloat_0004BE19);

// Updates the actor's perception when its event `id` is due (or `force`),
// and sets the event again 0 or 1 updates (random) plus `frames` later.
// PON_TEST: args=0x40000000,0x40100000,{1|5},{1|10|0},{0|0|1|0x100} ret=void seeds=256
// PON_TEST: stub=0x000AE29E:{-1|0|100|5|49|50} poke=0x40100094:{0|50|-1|100} stub=0x0004BE19:f{0.5|1.98|0|1.0|0.999}
PON_FUNC(0x00092523) void AI_PerceiveWhenDue(GamePointers* gp, SX2AIActor* actor, s32 id, s32 frames, bool force) {
    if (AI_EventTime_000AE29E(actor->eventTimes, id) < actor->m_94 || force) {
        AI_SetEventTime_000AE2C0(actor, id, (s32)AI_RandomFloat_0004BE19(1.99f, 0) + actor->m_94 + frames);
        AI_UpdatePerception(gp, actor, frames);
    }
}

// Kills the actor: its clock stops (-1), health 0, then OnDeath(actor, how).
// PON_TEST: conv=thiscall this=0x4F000100 args={0|1|2|0x20|0x12345} ret=void poke=0x4F000160:0x40000000 seeds=64
PON_FUNC(0x00092583) void SX2AIHeader::Kill(u32 how) {
    actor->m_94 = -1;
    actor->m_3C0 = 0.0f;
    m_208 = (u16)how;
    OnDeath(actor, how);
}

// ---- the per-update work of an AI ----------------------------------------------------------------

PON_REF(0x000897FC, &SX2AIHeader::ReleasePath_000897FC);
PON_REF(0x000881F0, &SX2AIHeader::AlertOthers_000881F0);
PON_REF(0x00088140, &SX2AIHeader::IsClose_00088140);
PON_REF(0x000884C3, &SX2AIHeader::OnTargetLost_000884C3);
PON_REF(0x00087547, &SX2AIHeader::FindWeapon_00087547);
PON_REF(0x0008729A, &SX2AIHeader::FindBackOffPoint_0008729A);
PON_REF(0x000878DA, &SX2AIHeader::IsEngagedNow_000878DA);
PON_REF(0x00084630, &SX2AIHeader::EngageRange_00084630);
PON_REF(0x00087F09, &SX2AIHeader::KeepDistance_00087F09);
PON_REF(0x00087C31, &SX2AIHeader::ShouldFlee_00087C31);
PON_REF(0x00087AD6, &SX2AIHeader::FindHideNode_00087AD6);
PON_REF(0x0008982F, &SX2AIHeader::HideEntrance_0008982F);
PON_REF(0x00085570, &SX2AIHeader::OnPathEvent_00085570);
PON_REF(0x00083AF4, &SX2AIHeader::CanThrow_00083AF4);
PON_REF(0x00087A58, &SX2AIHeader::WantsMelee_00087A58);
PON_REF(0x00083BF2, &SX2AIHeader::StartAim_00083BF2);
PON_REF(0x00083C57, &SX2AIHeader::StopAim_00083C57);
PON_REF(0x00083F5D, &SX2AIHeader::ChooseSpeed_00083F5D);
PON_REF(0x00083CCB, &SX2AIHeader::SetTurn_00083CCB);
PON_REF(0x00084020, &SX2AIHeader::DampSpeed_00084020);
PON_REF(0x00083E9F, &SX2AIHeader::SetSpeed_00083E9F);
PON_REF(0x000840EB, &SX2AIHeader::ApplyPad_000840EB);
PON_REF(0x000847AB, &SX2AIHeader::BeginUpdate_000847AB);
PON_REF(0x0006E40F, &SX2AIActorAI::ProbeWall_0006E40F);
PON_REF(0x000979FC, &SX3AIBrain::Fn_000979FC);
PON_REF(0x0009A16D, &SX3AIBrain::Fn_0009A16D);
PON_REF(0x000978C6, &SX3AIBrain::Fn_000978C6);
PON_REF(0x00099096, &SX3AIBrain::Fn_00099096);
PON_REF(0x00098F1A, &SX3AIBrain::Fn_00098F1A);
PON_REF(0x000995FD, &SX3AIBrain::Fn_000995FD);
PON_REF(0x00098029, &SX3AIBrain::Fn_00098029);
PON_REF(0x0009870A, &SX3AIBrain::Fn_0009870A);
PON_REF(0x0009B9CF, &SX3AIBrain::Fn_0009B9CF);
PON_REF(0x00098431, &SX3AIBrain::Fn_00098431);
PON_REF(0x00097F0C, &SX3AIBrain::Fn_00097F0C);
PON_REF(0x0009E0A4, &SX3AISquad::Fn_0009E0A4);
PON_REF(0x000A071B, &SX2AINavMesh::IsPolyOpenFor_000A071B);
PON_REF(0x000A1DDB, &SX2AINavMesh::Walk_000A1DDB);
void Actor_EquipFromInventory_00049CFC(SX2AIActor* actor, s32 a2);    // WeaponStats.cpp
PON_REF(0x00049CFC, &Actor_EquipFromInventory_00049CFC);
bool Actor_HasCategory13Weapon_00049E0D(SX2AIActor* actor);          // WeaponStats.cpp
PON_REF(0x00049E0D, &Actor_HasCategory13Weapon_00049E0D);
bool Actor_WeaponCheck_00049E2C(SX2AIActor* actor);                  // WeaponStats.cpp
PON_REF(0x00049E2C, &Actor_WeaponCheck_00049E2C);
bool AI_CanReachActor_0008364C(SX2AIActor* from, SX2AIActor* actor); // AIHeader.cpp
PON_REF(0x0008364C, &AI_CanReachActor_0008364C);
Vec2* HeadingToDir2_0008337E(Vec2* out, f32 degrees);                // AIHeader.cpp
PON_REF(0x0008337E, &HeadingToDir2_0008337E);
x87 AI_Distance_000C2BC0(const Vec3* p, s32 a2);                     // returned in ST0 (another file)
PON_REF(0x000C2BC0, &AI_Distance_000C2BC0);
bool Vec3_WithinDistance_00114096(Vec3 a, Vec3 b, f32 distance);     // VectorMath.cpp's range
PON_REF(0x00114096, &Vec3_WithinDistance_00114096);
x87 __thiscall Vec3_LengthSq_00056CF8(const Vec3* v);                 // header copy (FightAI.cpp's range)
PON_REF(0x00056CF8, &Vec3_LengthSq_00056CF8);
// The empty debug hook 0x00023ECD as the update calls it (a sphere at `p`).
void SX2AI_DebugSphere_00023ECD(s32 a1, s32 a2, Vec3* p, f32 radius, f32 a5, f32 a6, s32 a7, s32 a8, f32 a9);
PON_REF(0x00023ECD, &SX2AI_DebugSphere_00023ECD);

// A wall the actor stands at (header +0x27C).
struct SX2AIWall {
    u8 m_00[0x48];
    Vec3 normal;                // 0x48
};
// The faction groups (0x1D0 bytes each) indexed by a brain's faction (+0x98).
struct SX2AIFactionGroup {
    u8 m_000[0x1D0];
};
extern SX2AIFactionGroup g_aiFactionGroups_002FBF9C[];
PON_REF(0x002FBF9C, &g_aiFactionGroups_002FBF9C);
inline SX3AIGroup* SX2AI_FactionGroup(s32 faction) {
    return (SX3AIGroup*)&g_aiFactionGroups_002FBF9C[faction];
}
// brain+0x2C1: an unaligned Vec3 (the point steered for last update).
inline Vec3* SX2AI_BrainLastStep(SX3AIBrain* b) {
    return (Vec3*)b->m_2C1;
}
inline s32 SX2AI_DebugDraw() {              // debugsettings +0x18C: draws the AI's goals
    return *(s32*)((u8*)g_debugSettings + 0x18C);
}
inline s32 SX2AI_DebugKillAll() {           // debugsettings +0x2AC: every AI but the player dies
    return *(s32*)((u8*)g_debugSettings + 0x2AC);
}
inline s32 SX2AI_DebugNoBlend() {           // debugsettings +0x2C0: steering turns straight for the goal
    return *(s32*)((u8*)g_debugSettings + 0x2C0);
}

// The AI being updated (AIHeader.cpp's g_aiUpdateBrain: brain +0x94).
extern s32 g_aiCurrentId_002FBE34;
PON_REF(0x002FBE34, &g_aiCurrentId_002FBE34);
// .data: the fatigue lost per update while not moving, and the entity kind
// that g_aiFrozenKind_002FBE47 freezes.
PON_DATA(0x002D08A8) f32 g_aiFatigueStep = 10.0f;
PON_DATA(0x002D08AC) s32 g_aiFrozenKind_002D08AC = 999;
// .bss
PON_DATA(0x002FBE38) u8 g_aiNoSteer;               // set: no steering or speed for any AI
PON_DATA(0x002FBE45) u8 g_aiAvoidAll_002FBE45;     // set: every AI avoids others while steering
PON_DATA(0x002FBE46) u8 g_aiFrozenOthers_002FBE46; // set: AIs of other kinds are not updated
PON_DATA(0x002FBE47) u8 g_aiFrozenKind_002FBE47;   // set: AIs of kind g_aiFrozenKind_002D08AC are not updated
PON_DATA(0x002FBE48) u8 g_aiFrozenAll_002FBE48;    // set: no AI is updated

// SX2AIHeader::Update: one AI's update (the brain's header). See the findings
// (docs/findings/SX2AI.md) for an outline: kill debug option, pending barks,
// freezes, death (aims 1000 behind), head tracking, target bookkeeping
// (dead / disabled targets dropped, faction targets, the leader's target),
// melee, routes (weapon pickup, cover, back-off, approach, flee, hide nodes),
// steering along the nav mesh with corridor blending, shooting / grenades /
// melee decisions, aiming, crouching, speed and turning, and the stuck test.
// PON_FIXTURE upd: execute=0x00083751,0x00087261,0x00113018
// PON_FIXTURE upd: poke=0x002EEC54:0x41000000 poke=0x41000004:{0|5|15|32|47|7|20} poke=0x410006B0:{1000|100|5000}
// PON_FIXTURE upd: poke=0x41000120:{4|1} poke=0x41000144:{0x40100000|0x40200000|0x40100000} poke=0x002EF594:0x41100000
// PON_FIXTURE upd: poke=0x4110018C:{0|1} poke=0x411002AC:{0|0|0|0|1} poke=0x411002C0:{0|0|0|1}
// PON_FIXTURE upd: poke=0x002FBE44:{0|0|0|0|0x01000000|0x00010000|0x00000100} poke=0x002FBE48:{0|0|0|0|0|1}
// PON_FIXTURE upd: poke=0x002FBE38:{0|0|0|1} poke=0x002D08AC:{999|1}
// PON_FIXTURE upd: poke=0x4F00015C:0x40000000 poke=0x4F000160:0x40100000
// PON_FIXTURE upd: poke=0x4F0002B4:{0|0x40200000|0x40200000|0x40200000|0x40300000} poke=0x4F0002BC:{0|0|0x40300000}
// PON_FIXTURE upd: poke=0x4F0002FC:{0|0|1000|990|-10000|-10000|5000} poke=0x4F0002F8:{0|990} poke=0x4F0002F4:{0|995|-100}
// PON_FIXTURE upd: poke=0x4F00030C:{0|2000} poke=0x4F000314:{0x41200000|0x44160000} poke=0x4F000318:{0|0x43C80000}
// PON_FIXTURE upd: poke=0x4F00031C:{0x42C80000|0xC2C80000} poke=0x4F000344:{0|0x41F00000|0xC1200000|0x3FC00000|0x42480000}
// PON_FIXTURE upd: poke=0x4F000368:{0|0|0x40D10000} poke=0x4F000370:{0|5} poke=0x4F000378:{0|0x42480000}
// PON_FIXTURE upd: poke=0x4F00037C:{0|0x40400000} poke=0x4F000380:{0|0x42C80000} poke=0x4F000388:{0|0x41200000}
// PON_FIXTURE upd: poke=0x4F00038C:{0|0x41200000} poke=0x4F000394:{0x42C80000|0} poke=0x4F000340:{0|0x42B40000}
// PON_FIXTURE upd: poke=0x4F0003C8:{0|0x40500000} poke=0x4F00040C:{0|0x40600000|0x40600000}
// PON_FIXTURE upd: poke=0x4F000414:{0x0101|0x0102|0x0002|0x0200|0x0402|0x0A0A|0x0303|0x0904|0x0505|0x0101|0x0001|0x0A0A|0x020A|0x0202|0x0302}
// PON_FIXTURE upd: poke=0x4F000418:{0|0x42C80000|0x42480000} poke=0x4F00041C:{0|0x42A00000|0x43480000} poke=0x4F000424:{0|2}
// PON_FIXTURE upd: poke=0x4F00042C:{0|0|0|0|0|2|1} poke=0x4F000430:{0|1} poke=0x4F0001B4:{0|0|1} poke=0x4F0001B8:{0|0x80}
// PON_FIXTURE upd: poke=0x4F0002E4:{0|1} poke=0x4F0002D4:{0|1} poke=0x4F000338:{0x42C80000|0x43960000}
// PON_FIXTURE upd: poke=0x40000004:{1|999} poke=0x40000008:{0x10|0x10|0x10|0x10|0x10|0x10|0x16|0x12|0|0x20|0x2000|0x80000000|0x30|0x200000|0x100|0x100010|0x1}
// PON_FIXTURE upd: poke=0x40000084:{0|0|0|0|0|0|0|0|0x2000|0x400|1|0x8000000|0x4000000|0x10000000|0x20000000|0x22|0x900|0x1000000|0x4000000}
// PON_FIXTURE upd: poke=0x4000008C:{0|0|0|0|0|0|0|0|0x100|0x800|0x4000|8|0x200}
// PON_FIXTURE upd: poke=0x40000088:{0|2|8|0x20|0x40|0x100000|0x6A} poke=0x40000094:{0|5|17|8|0|8}
// PON_FIXTURE upd: poke=0x40000098:{0|1} poke=0x4000009C:0x40700000 poke=0x40000230:{0|1} poke=0x40000238:{0|2|5}
// PON_FIXTURE upd: poke=0x40000244:{0|0x40800000|0x40800000} poke=0x40000258:{0|0x100} poke=0x4000025C:{0|5}
// PON_FIXTURE upd: poke=0x40000270:{0|0x01000000|0x04000000} poke=0x40000278:{0|0|1} poke=0x4000027C:{0|0x40900000}
// PON_FIXTURE upd: poke=0x40000280:0x4F000100 poke=0x40000288:{0|500} poke=0x40000290:{1000|5}
// PON_FIXTURE upd: poke=0x400002A8:{0|0|0|1|3|4|2|1} poke=0x400002AC:{0|1} poke=0x400002B0:{0|2}
// PON_FIXTURE upd: poke=0x400002B8:{0|1} poke=0x400002BC:{0|0|5} poke=0x400002C0:{0|0x3F800001|0x00000001}
// PON_FIXTURE upd: poke=0x400002D4:{0|300} poke=0x400002D8:5 poke=0x400002E4:{0|0x3F800000} poke=0x400002EC:0x3F800000
// PON_FIXTURE upd: poke=0x40000320:{0|0x60|0x1010|0x200|0x800000|0x40|0x20|0x1070}
// PON_FIXTURE upd: poke=0x40000328:{0|0x33|0x0B|0x80}
// PON_FIXTURE upd: poke=0x40000330:{0|0x20|0x200000|0xA00000|0x400000|0x8000|0x18|0x20000000|0x10080|0xA00020|0x200080}
// PON_FIXTURE upd: poke=0x40000338:{0|0x80} poke=0x4000033C:{0|0|0|0x0001|0x0001|0x0100|0x01000001|0x0101}
// PON_FIXTURE upd: poke=0x40000490:{0|0|0|0|0|1} poke=0x40000494:0 poke=0x400006CC:3 poke=0x400006D0:0x40200000
// PON_FIXTURE upd: poke=0x400006D8:{0|0x10064|0x20000|0x10000}
// PON_FIXTURE upd: poke=0x40100060:{0|0x3F800000} poke=0x40100068:{0x3F800000|0} poke=0x40100040:0x3F800000
// PON_FIXTURE upd: poke=0x40100088:{0|0|0|0|0|0|0|4|0x10} poke=0x401000A0:{0|0x80000|0x40000|0x20|0x40|0x80|0x10|0x41|0x100000|1|0x50|0x140011|0x140000|0}
// PON_FIXTURE upd: poke=0x401000CC:{0|0x41200000} poke=0x401000D4:{0x42C80000|0} poke=0x4010014C:7
// PON_FIXTURE upd: poke=0x4010016C:0x4F000100 poke=0x40100178:0x40A00000 poke=0x401003C0:{0x42C80000|0x41200000}
// PON_FIXTURE upd: poke=0x4010041C:{0|0x40B10000} poke=0x40100420:{0|0x40B00000} poke=0x401004B0:{0|1|0|2} poke=0x401004B4:{0x22|5}
// PON_FIXTURE upd: poke=0x40B00088:{0|0x2000000} poke=0x40B10088:{0|0x2000000}
// PON_FIXTURE upd: poke=0x40A005D4:{0|0|0|0|0|0|0x200|0x10000|0x400|0x800|4|0x80|0x400000|0x1000000|0x80004|0xE00|0x10004}
// PON_FIXTURE upd: poke=0x40A005D8:{0|0x8000} poke=0x40A00660:{0|0x40A10000} poke=0x40A00680:{0|1} poke=0x40A00684:{0|0|1}
// PON_FIXTURE upd: poke=0x40A00864:0x40C00000 poke=0x40C00028:{100|1000} poke=0x40A105D4:{0|0x800} poke=0x40A10260:{0|0x3F800000}
// PON_FIXTURE upd: poke=0x4020016C:0x40D00000 poke=0x40200498:{1|0} poke=0x40200088:{0|0|4|0x10}
// PON_FIXTURE upd: poke=0x402000CC:{0x43480000|0} poke=0x402000D4:0x41200000 poke=0x40200178:{0x40E00000|0x40E00000|0}
// PON_FIXTURE upd: poke=0x402003C0:{0x41A00000|0x42C80000}
// PON_FIXTURE upd: poke=0x4030016C:0x40D00000 poke=0x40300498:1 poke=0x40300178:0x40E00000 poke=0x403003C0:0x41200000
// PON_FIXTURE upd: poke=0x40D0005C:0x40F00000 poke=0x40D00060:{0x40200000|0x40200000|0x40300000}
// PON_FIXTURE upd: poke=0x40D001B4:{0|0x40100000} poke=0x40D001BC:{0|0|0x40100000} poke=0x40D001FC:{0|1000}
// PON_FIXTURE upd: poke=0x40E005D4:{0|0x800|0x800|0x200|0} poke=0x40E00864:0x40C00000
// PON_FIXTURE upd: poke=0x40F00244:{0|0x40800000|0x40800000} poke=0x40F00330:{0|0x80} poke=0x40F0025C:3
// PON_FIXTURE upd: poke=0x40500000:{0|0x100} poke=0x40500010:0x42C80000 poke=0x40400048:0x3F800000
// PON_FIXTURE upd: poke=0x406003F4:{0|0|1} poke=0x406000D0:{0|0x447A0000} poke=0x4060043C:0x40610000
// PON_FIXTURE upd: poke=0x4080007C:0x40810000 poke=0x40800080:{0|1}
// PON_FIXTURE upd: stub=0x0009C7CC:{0|0x41200000} stub=0x0009C71A:{0|0x41200000} poke=0x41200280:0x41300000
// PON_FIXTURE upd: poke=0x41300060:{0x40200000|0x40300000|0}
// PON_FIXTURE upd: stub=0x000AF083:{0|0|0|1} stub=0x00099754:{1|1|1|0} stub=0x0008DB0C:{0|1|1}
// PON_FIXTURE upd: stub=0x00088140:{0|1} stub=0x0009E0A4:{0|1} stub=0x00098C1E:{0|1} stub=0x0009C34F:{0|1|1}
// PON_FIXTURE upd: stub=0x00087C31:{0|1} stub=0x00087AD6:{0|0x40500000} stub=0x00099096:{-1|2}
// PON_FIXTURE upd: stub=0x00098C7F:{0|1|1} stub=0x00087547:{0|0x40600000} stub=0x00099AEB:{0|1}
// PON_FIXTURE upd: stub=0x0008729A:{0|1} stub=0x000878DA:{0|0|0|1} stub=0x00083540:{0|1}
// PON_FIXTURE upd: stub=0x00085E40:f{0.1|0.5|0.2} stub=0x00084630:f{0|10|-1} stub=0x00087F09:f{100|20|1000}
// PON_FIXTURE upd: stub=0x00113376:f{100|1e4|1e6|400|1e6|3650|19700} stub=0x00017DC0:f{100|1e4|44100|90000|1e6|3240000|1960000|50|200|1000}
// PON_FIXTURE upd: stub=0x00019E36:f{0|10|200|1|0} stub=0x001F91A8:f{10|100}
// PON_FIXTURE upd: stub=0x000C2BC0:f{30|100|500} stub=0x00114096:{0|1} stub=0x000A0921:{0|1|-1} stub=0x000A071B:{0|1}
// PON_FIXTURE upd: stub=0x00056CF8:f{0|0.5|0.1} stub=0x000995FD:f{10|-170|0.5} stub=0x00112CEF:f{5|100}
// PON_FIXTURE upd: stub=0x00017DEF:f{1|30|-2|50|2.1} stub=0x00112D8F:f{10|-50|60|-20|0.5|45}
// PON_FIXTURE upd: stub=0x0004BE19:f{0.1|0.5|0.39|0.41|0.4} stub=0x0004BDF5:{0|17|399}
// PON_FIXTURE upd: stub=0x00087A58:{0|1} stub=0x00083602:{0|1|1} stub=0x0008364C:{0|1} stub=0x000996C9:{0|1|0}
// PON_FIXTURE upd: stub=0x0008982F:{-1|-1|3} stub=0x0008E153:{0|1} stub=0x00083AF4:{0|1} stub=0x0006E40F:0x41400000
// PON_FIXTURE upd: poke=0x41400000:{0|0x3F800000} poke=0x41400008:{0xBF800000|0}
// PON_FIXTURE upd: stub=0x00049DAC:{1|1|1|0} stub=0x00049E0D:{0|1} stub=0x00049E2C:{0|1|1} stub=0x00087857:{0|1}
// PON_FIXTURE upd: stub=0x00086E1F:{0|1|1} stub=0x0008309E:{0|1} stub=0x00098431:{0|1} stub=0x00097F0C:{0|1|2}
// PON_FIXTURE upd: stub=0x000A1DDB:{0|1} stub=0x0008359F:{0|1} stub=0x00083F5D:{3|0} stub=0x00084020:{2|5}
// PON_FIXTURE upd: stub=0x00059611:{0|1} stub=0x0008337E:0x41500000 poke=0x41500000:0x3F800000 poke=0x41500004:0x3F000000
// PON_FIXTURE upd: stub=0x00098F1A:0x41600000 stub=0x00098029:0x41600010 stub=0x0009870A:0x41600020
// PON_FIXTURE upd: stub=0x0009B9CF:0x41600030 poke=0x41600000:0x41200000 poke=0x41600010:0x3F800000 poke=0x41600024:0x3F800000
// PON_FIXTURE upd: poke=0x41600038:0xBF800000
// PON_FIXTURE upd: stub=0x0008444F:0x41700000 poke=0x41700000:0x41200000 poke=0x41700008:0x42C80000
// PON_FIXTURE upd: out=0x0008444F:0@0:{0x41200000|0x43480000} out=0x0008444F:0@4:0 out=0x0008444F:0@8:0x42C80000
// PON_FIXTURE upd: stub=0x00092262:0x41800000 poke=0x41800000:0x43480000 poke=0x41800008:0x41200000
// PON_FIXTURE upd: poke=0x400002C1:{0x41200000|0x43480000|0} poke=0x400002C5:0 poke=0x400002C9:{0x42C80000|0}
// PON_FIXTURE upd: out=0x0008DE6F:0@0:{0|0x41200000|0|0x3F800000|0|0} out=0x0008DE6F:0@4:{0|0|0x41200000|0|0|0}
// PON_FIXTURE upd: out=0x0008DE6F:0@8:{0|0x42C80000|0|0|0|0} out=0x00087D92:ecx@0x1B4:{0x40300000|0x40200000|0}
// PON_FIXTURE upd: out=0x00049E0D:*0x4F00041C:{0|0x42A00000} out=0x00049E0D:*0x4F000418:{0|0x42C80000}
// PON_TEST: conv=thiscall this=0x4F000100 ret=void seeds=8192 use=upd
PON_FUNC(0x000925B2) void SX2AIHeader::Update() {
    g_aiCurrentId_002FBE34 = brain->id;
    Vec3 pos;                                   // [ebp-0x68]
    GetPosition(&pos);
    SX2AIActor* a = actor;
    Vec3 back;                                  // [ebp-0x84]
    back.x = 0.0f - a->matrix[2][0];
    back.y = 0.0f - a->matrix[2][1];
    back.z = 0.0f - a->matrix[2][2];
    s32 now = SX2AI_LevelTime();                // [ebp-0x54]
    a->m_A4 = a->m_A0;
    actor->m_A0 &= 0x8000000;
    m_298 = 0.0f;
    m_B6 = 0;
    if (!actor->IsPlayer_000AF083())
        Actor_EquipFromInventory_00049CFC(actor, 0);
    if (SX2AI_DebugKillAll() != 0 && actor != SX2AI_PlayerActor() && !(actor->header->m_B8 & 0x4000080)) {
        actor->m_3C0 = 0.0f;
        if (actor->ai != NULL)
            actor->ai->m_5D4 |= 0x400000;
        m_208 = 2;
        OnDeath(actor, 2);
    }
    if (actor->barkWaiting == 1) {
        actor->barkTime++;
        AI_Bark_0008309E(actor, actor->barkEvent, actor->barkTarget, 0, 0);
    }
    if (m_1F8 + 60 < now && (actor->ai->m_5D4 & 0x10000))
        actor->ai->m_5D4 &= ~0x10000u;
    if (g_aiFrozenAll_002FBE48)
        goto stopped;
    if (brain->m_004 == g_aiFrozenKind_002D08AC ? g_aiFrozenKind_002FBE47 : g_aiFrozenOthers_002FBE46)
        goto stopped;
    if ((actor->ai->m_5D4 & 0x200) || (s32)brain->flags < 0)
        goto dead;
    if (actor->m_88 & 4)
        goto stopped;
    if (brain->flags & 0x20) {
        if (!(actor->ai->m_5D4 & 0x80)) {
            g_aiDebugMarks_002D094C.Mark_0009C255(0x14, this, 0xFF, 0x3C, 0x3C);
            ReleasePath_000897FC();
        } else {
            g_aiDebugMarks_002D094C.Mark_0009C255(0x14, this, 0, 0, 0x10);
        }
    }
    f32 yaw = 0.0f;                             // [ebp-8]
    ((SX2AIHeadTrack*)((u8*)this + 0x64))->Update_00088A2F(this, pos, back);
    actor->turn = 0.0f;
    u8 moving = brain->Fn_00099754();           // [ebp-9]
    if (m_315 == 9 && m_30C != NULL) {
        brain->Fn_000979FC(m_30C);
        brain->GoTo_00099E77(&m_30C->pos, (s8)m_315);
    }
    if (!AI_Blocked(brain, 1) || !AI_Blocked(brain, 5))
        AlertOthers_000881F0();
    u8 engage = 0;                              // [ebp-0x5c]
    u8 close = 0;                               // [ebp-0x10]
    SX2AIActor* t = m_1B4;
    if (t != NULL && t->m_498 && (t->header->actor->ai->m_5D4 & 0x200)) {
        brain->flags &= ~0x2000u;
        SetTarget(NULL, false);
    }
    t = m_1B4;
    if (t != NULL && (t->m_88 & 4)) {
        brain->opinions.Remove_0009C11E(t->header);
        SetTarget(NULL, true);
    }
    if (m_1B4 == NULL) {
        brain->flags &= ~6u;
        if ((brain->flags & 0x10) && brain->opinions.m_190 == 0)
            brain->flags &= ~0x10u;
    }
    u8 seen = 0;                                // [ebp-1]
    t = m_1B4;
    if (t != NULL && ((t->header->actor->m_88 >> 4) & 1))
        SetTarget(NULL, true);
    t = m_1B4;
    if (t != NULL) {
        if (CanEngage(t)) {
            seen = 1;
            brain->SetFlags_000629AD(6);
        }
        SX3AIBrain* b = brain;
        if (b->flags & 6)
            engage = 1;
        SX2AIActor* tt = m_1B4;
        close = IsClose_00088140(tt) != 0;
        if (b->state == 1 && b->m_288 + 0xD2 < now)
            AI_Bark_0008309E(actor, 3, tt, 0, 0);
    }
    {
        SX3AIBrain* b = brain;
        if ((b->flags & 0x10) && m_1B4 != NULL) {
            if (!seen && !b->m_33C) {
                b->flags &= ~4u;
                if (!close)
                    brain->flags &= ~2u;
                SX3AISquad* sq = brain->squad;
                u8 known = 0;
                if (sq != NULL && !AI_Blocked(brain, 3))
                    known = sq->Fn_0009E0A4(brain, m_1B4->header);
                Vec3 v;                         // [ebp-0x1c]
                brain->TargetVector_00098C1E(m_1B4->header, &v);
                if (!known) {
                    if (!engage && !close && brain->state != 1 &&
                        !brain->Knows_0009C34F(m_1B4->header, 6, 0x3C))
                        OnHit_000882A3(m_1B4->header, &v);
                } else if (!AI_Blocked(brain, 13)) {
                    brain->EnqueueAt_00099AEB(v, 2, NULL);
                }
            }
        } else if (!(((u8)b->m_8C | (u8)b->m_84) & 1) && m_1B4 != NULL && seen) {
            engage = 1;
            b->SetFlags_000629AD(6);
        } else {
            b->flags &= ~4u;
            if (!close)
                brain->flags &= ~2u;
        }
    }
    {
        SX3AIBrain* b = brain;
        if (!(((u8)b->m_8C | (u8)b->m_84) & 1) && m_1B4 == NULL) {
            SX3AIBrain* other = SX2AI_FactionGroup(b->faction)->PickTarget_0009C7CC(b, 0, 0.0f, NULL);
            SX2AIActor* oa;
            if (other != NULL && (oa = other->owner->actor) != NULL && CanEngage(oa)) {
                if (!AI_Blocked(brain, 10)) {
                    SetTarget(oa, false);
                    engage = 1;
                }
                if (!(brain->flags & 0x10)) {
                    AI_Bark_0008309E(actor, 0x2E, oa, 0, 0);
                } else if (!AI_Blocked(brain, 10)) {
                    SetTarget(oa, false);
                    brain->SetFlags_000629AD(2);
                }
            }
        }
    }
    if (m_1B4 != NULL && engage) {
        Vec3 tmp;
        Vec3* p = m_1B4->header->GetPosition(&tmp);
        lookPoint = *p;
        brain->opinions.Add_0009C457(m_1B4->header, lookPoint, 10, 0);
        if (brain->m_88 & 2)
            brain->ClearFlags_0009BF82(2);
        brain->SetFlags_000629AD(0x10);
        brain->flags &= ~8u;
    }
    if (m_1B4 != NULL) {
        SX3AIBrain* lb = brain->group->Fn_0009C71A(brain, 0);
        SX2AIActor* la = lb != NULL ? lb->owner->actor : NULL;
        if (la != NULL && la != m_1B4 && CanEngage(la)) {
            brain->opinions.Add_0009C457(la->header, la->pos, 10, 0);
            if (!AI_Blocked(brain, 10) && !brain->Knows_0009C34F(m_1B4->header, -1, 0x28)) {
                SetTarget(la, false);
                if (m_1B4 == la) {
                    Vec3 tmp;
                    Vec3* p = m_1B4->header->GetPosition(&tmp);
                    lookPoint = *p;
                    brain->opinions.Add_0009C457(m_1B4->header, lookPoint, 10, 0);
                    if (brain->m_88 & 2)
                        brain->ClearFlags_0009BF82(2);
                    brain->SetFlags_000629AD(0x10);
                    brain->flags &= ~8u;
                    engage = 1;
                    brain->SetFlags_000629AD(4);
                    brain->SetFlags_000629AD(2);
                }
            }
        }
    }
    s32 engaged = engage;                       // [ebp-0x58]
    FindNearestAttacker();
    UpdateEngaged();
    if (IsRecent(1) && (!(brain->flags & 0xF00) || brain->m_33C == 0))
        brain->Fn_00097B2A(1, 1);
    else
        brain->Fn_00097B2A(0, 1);
    if (m_1B4 == NULL) {
        close = 0;
        engage = 0;
    }
    if (!moving)
        goto finish;
    {
        SX2AIActorAI* ai = actor->ai;
        u32 f = ai->m_5D4;
        if (f & 0x400E00) {
            if (!(f & 0x400200) && IsRecent(0) && !(m_B4 & 1) && ((f & 4) || ai->m_684 != NULL || ai->m_680 != NULL))
                UpdateMelee();
            m_32C = 3;
        }
    }
    if (m_32C > 1) {
        if (m_330 != 0)
            actor->m_A0 |= actor->m_A4;
        goto finish;
    }
    if (m_330 != 0)
        m_330 = 0;
    {
        SX3AIBrain* b = brain;
        if (!(b->flags & 0x100) && b->m_490 != b->m_494) {
            m_280.x = 0.0f;
            m_280.y = 0.0f;
            m_280.z = 0.0f;
            goto idle;
        }
        if (b->noiseRange > 0 && !((b->id ^ g_gamePointers->m_004) & 0x1F)) {
            SX3AIBrain* nb = brain;
            AI_AlertEnemies(this, (f32)nb->noiseRange, nb->noiseLevel, actor->IsPlayer_000AF083());
        }
    }
    s32 route = -1;                             // [ebp-0x38]
    u32 clearPad = 0;                           // [ebp-0x78]
    Vec3 dest = m_214;                          // [ebp-0x50]
    u8 busy = 0;                                // [ebp-1]
    if (brain->flags & 0x200000) {
        brain->Fn_0009A16D();
        route = -2;
    } else if (m_315 == 4 && brain->m_33C) {
        ShiftCorridorSlot();
    }
    {
        SX3AIBrain* b = brain;
        u32 f = b->flags;
        if ((f & 0x2000) || (b->m_330 & 0x10000) || (f & 0x21) || AI_Blocked(b, 14) || (f & 0x100) || b->m_33D ||
            IsRecent(0x2D) || !Actor_WeaponCheck_00049DAC(actor))
            busy = 1;
        b = brain;
        if (b->m_33D || AI_Blocked(b, 13) || b->state == 4)
            route = -2;
        if (route == -1 && !b->m_33C && (b->flags & 0x10) && b->state != 3 && ShouldFlee_00087C31(0)) {
            SX2AIActor* from = m_1BC != NULL ? m_1BC : m_1B4;
            AI_Bark_0008309E(actor, 0x1D, from, 0, 0);
            brain->Fn_000978C6(3, -1);
            actor->Action_000AF4C3(9, 75.0f);
            SX2AIPath* hide = FindHideNode_00087AD6(0);
            if (hide != NULL) {
                m_2AC = hide;
                brain->EnqueueAt_00099AEB(hide->pos, 0xC, NULL);
            }
        }
    }
    {
        Vec3 tv;                                // [ebp-0x74]
        SX3AIBrain* b = brain;
        if (b->state == 3) {
            route = -2;
            SX2AIActor* t3;
            if (!b->m_33C && (t3 = m_1B4) != NULL && !AI_Blocked(b, 13)) {
                if (brain->TargetVector_00098C1E(t3->header, &tv) &&
                    (x87)90000.0f > Vec3_DistanceSq_00017DC0(&tv, &pos)) {
                    SX2AIPath* hide = FindHideNode_00087AD6(0);
                    if (hide != NULL) {
                        m_2AC = hide;
                        brain->EnqueueAt_00099AEB(hide->pos, 0xC, NULL);
                    }
                }
            } else if (m_1B4 == NULL && b->opinions.m_190 == 0) {
                brain->Fn_000978C6(0, -1);
            }
        } else if (route == -1 && !(((g_gamePointers->m_004 - 15) ^ b->id) & 0x1F) && b->m_6DA != 0 &&
                   !AI_Blocked(b, 13) && (!b->m_33C || m_315 == 5) && !brain->Accepts_00098C7F(&pos, 0, 0.0f)) {
            f32 limit = 60.0f;                  // [ebp-0x20]
            if (IsRecent(0))
                limit = 410.0f;
            SX3AIBrain* nb = brain;
            u8 kind = nb->m_6DA;
            if (kind == 2) {
                if (!(AI_Distance_000C2BC0(&pos, nb->m_6CC) > (x87)limit))
                    goto routed;
            } else if (kind == 1) {
                s32 r = nb->m_6D8;
                if (Vec3_WithinDistance_00114096(pos, nb->m_6D0->pos, (f32)((x87)r + (x87)limit)))
                    goto routed;
            } else {
                goto routed;
            }
            Vec3 v;                             // [ebp-0x1c]
            if (brain->Fn_00099096(&pos, 0xB, &v) != -1) {
                if (IsRecent(3))
                    MeleeOff(0);
                brain->EnqueueAt_00099AEB(v, 0xB, NULL);
                route = 0xB;
            }
        }
    }
routed:
    if (brain->state == 1)
        OnTargetLost_000884C3(engage, close);
    Vec3 goal;                                  // [ebp-0x28]
    {
        SX3AIBrain* b = brain;
        u32 f = b->flags;
        if (!((f & 0x10) && m_1B4 != NULL && !AI_Blocked(b, 8) && !AI_Blocked(b, 9) && !(f & 0x20) && route == -1 &&
              !AI_Blocked(b, 13) && !(f & 0x100) && m_314 != 3 && m_32C < 1 && m_314 != 4 && !(f & 1)))
            goto moved;
        if (!((b->id ^ g_gamePointers->m_004) & 0x1F) && actor->weapon == NULL) {
            SX2AIActor* w = FindWeapon_00087547(0);
            if (w != NULL) {
                goal = w->pos;
                route = 10;
                if (brain->EnqueueAt_00099AEB(goal, 10, w))
                    goto finish;
                goto chosen;
            }
        }
        if (m_1B4 == NULL || !brain->Knows_0009C34F(m_1B4->header, -1, 0x5A))
            goto chosen;
        if (!busy && (x87)0.2f > AI_ClipFill_00085E40(actor)) {
            Vec3 cp;                            // [ebp-0x1c]
            FindCoverPoint(&cp, 4, NULL, 900.0f, NULL);
            if (cp.x * cp.x + cp.z * cp.z + cp.y * cp.y == 0.0f)
                goto backOff;
            goal.x = cp.x;
            goal.y = cp.y;
            goal.z = cp.z;
            route = 4;
        }
        if (EngageRange_00084630() > (x87)0.0f && !((g_gamePointers->m_004 ^ brain->id) & 0x15)) {
        backOff:
            if (FindBackOffPoint_0008729A(&goal)) {
                if (IsRecent(0))
                    MeleeOff(0);
                route = 0;
                if (WeaponIsReady())
                    goto chosen;
                actor->m_A0 |= 0x1000000;
            }
        }
        if (route == -1) {
            if (IsEngagedNow_000878DA()) {
                route = -2;
                goto chosen;
            }
            SX2AIActor* t = m_1B4;
            goal = t->pos;
            u8 ok = 1;
            if (t != NULL && t->ai != NULL && (t->ai->m_5D4 & 0x800)) {
                if ((g_gamePointers->m_004 ^ brain->id) & 7)
                    ok = 0;
                SX3AIBrain* tb = t->header->brain;
                SX2AINavMesh* mesh = tb->navMesh;
                if (!ok)
                    goto chosen;
                if (mesh != NULL) {
                    s32 poly = mesh->FindPoly_000A0921(goal, tb->navPoly, 0);
                    if (!mesh->IsPolyOpenFor_000A071B(poly, brain->navRoute.mask))
                        ok = 0;
                }
                if (!ok)
                    goto chosen;
            }
            if ((s8)brain->courageFlag < 2)
                ok = 0;
            if (ok && brain->Accepts_00098C7F(&goal, 2, 0.0f))
                route = 2;
        }
    chosen:
        if (!busy && route != 4) {
            Vec3 cp;
            FindCoverPoint(&cp, -1, NULL, 0.0f, NULL);
            if (cp.x * cp.x + cp.z * cp.z + cp.y * cp.y != 0.0f) {
                route = 4;
                goal.x = cp.x;
                goal.y = cp.y;
                goal.z = cp.z;
            }
        }
        if (route == -1 || route == 1 || route == -2)
            goto moved;
        f32 keep = KeepDistance_00087F09(route);    // [ebp-0x10]
        if (!brain->Accepts_00098C7F(&goal, route, 0.0f)) {
            Vec3 tmp;
            Vec3* p = brain->Fn_00098F1A(&tmp, &goal);
            goal.x = p->x;
            goal.y = p->y;
            goal.z = p->z;
            keep = keep + 40.0f;
        }
        keep = keep * keep;
        Vec3 tmp;
        f32 d = (f32)Vec3_DistanceSqXZ(&goal, GetPosition(&tmp));
        if (d > keep) {
            if (brain->m_33C && route == 2) {
                brain->Fn_000979FC(m_1B4);
                if (m_314 == 2)
                    brain->GoTo_00099E77(&goal, route);
                else
                    brain->EnqueueAt_00099AEB(goal, 2, m_1B4);
            } else {
                brain->EnqueueAt_00099AEB(goal, route, NULL);
                if (route != 2)
                    goto refresh;
            }
            if (m_314 != 2)
                brain->m_284 = (f32)AI_RandomRange_0004BDF5(0, 400);
        } else if (route == 4) {
            brain->EnqueueAt_00099AEB(goal, 4, NULL);
        }
    refresh:
        dest = m_214;
    }
moved:
    if (IsRecent(0) && !(m_B4 & 1) &&
        ((actor->ai->m_5D4 & 4) || actor->ai->m_684 != NULL || actor->ai->m_680 != NULL))
        UpdateMelee();
    else
        actor->ai->fightAI->m_440 = 0;
    {
        SX3AIBrain* b = brain;
        if (!b->m_33C) {
            Vec3* drift = &b->m_2E4;
            if (Vec3_LengthSq_00056CF8(drift) > (x87)0.1f && !(b->flags & 0x20) && !b->m_33D) {
                f32 dz = drift->z * 50.0f;
                f32 dy = drift->y * 50.0f;
                f32 dx = drift->x * 50.0f;
                Vec3 tmp;
                Vec3* p = GetPosition(&tmp);
                dest.x = p->x + dx;
                dest.y = p->y + dy;
                dest.z = p->z + dz;
                if ((b->navMesh == NULL ||
                     (b->navMesh->m_80 != 0 && brain->navMesh->FindPoly_000A0921(dest, b->navPoly, 1) > 0)) &&
                    brain->Accepts_00098C7F(&dest, 0, 0.0f) && !(brain->flags & 1))
                    brain->EnqueueAt_00099AEB(dest, 0, NULL);
            }
        }
    }
    if (m_315 == 4 && path != NULL) {
        SX2AIPath* p = path;
        Vec3 v;
        v.x = p->pos.x + p->radius;
        v.y = p->pos.y + 10.0f;
        v.z = p->pos.z;
        g_aiDebugMarks_002D094C.Line_0009C252(0, v, 0x30, 0, 0x5C);
        v.x = p->pos.x + (0.0f - path->radius);
        v.y = p->pos.y + 10.0f;
        v.z = p->pos.z;
        g_aiDebugMarks_002D094C.Line_0009C252(0, v, 0x30, 0, 0x5C);
        v.x = p->pos.x;
        v.y = p->pos.y + 10.0f;
        v.z = p->pos.z + path->radius;
        g_aiDebugMarks_002D094C.Line_0009C252(0, v, 0x30, 0, 0x5C);
        v.x = p->pos.x;
        v.y = p->pos.y + 10.0f;
        v.z = p->pos.z + (0.0f - path->radius);
        g_aiDebugMarks_002D094C.Line_0009C252(0, v, 0x30, 0, 0x5C);
        if (path->flags & 0x100) {
            RimTrace("My hidenode just became disabled! Cancelling moving\n");
            brain->SetMove_00097945(0, 0, 0);
        }
    }
    {
        Vec3 v = dest;
        g_aiDebugMarks_002D094C.Line_0009C252(0, v, 0x80, 0, 0xFF);
        v.x = dest.x;
        v.y = dest.y + 15.0f;
        v.z = dest.z;
        g_aiDebugMarks_002D094C.Line_0009C252(0, v, 0x80, 0, 0xFF);
        v.x = dest.x;
        v.y = dest.y + 30.0f;
        v.z = dest.z;
        g_aiDebugMarks_002D094C.Line_0009C252(0, v, 0x80, 0, 0xFF);
    }
    if (SX2AI_DebugDraw() != 0) {
        SX2AI_DebugSphere_00023ECD(4, 0, &dest, 16.0f, 0.0f, 0.0f, 0, 0, 5.0f);
        SX2AI_DebugSphere_00023ECD(4, 0, &m_28C, 7.0f, 0.0f, 0.0f, 0, 0, 5.0f);
    }
    if (brain->flags & 0x20)
        brain->UpdateCover();
    {
        SX3AIBrain* b = brain;
        moving = 0;                             // now: the actor turns this update
        if (!(b->flags & 0x20)) {
            if (b->m_33D) {
                moving = 1;
                f32 target = (f32)b->Fn_000995FD();
                Vec2 xz = back.XZ();
                x87 h = xz.HeadingDegreesUnit();
                x87 w = AI_WrapDegrees_00017DEF((f32)((x87)target - h));
                yaw = (f32)w;
                if ((x87)2.1f > fabs((f64)w)) {
                    brain->m_33D = 0;
                    brain->flags &= ~0xF00u;
                }
            } else if (!AI_Blocked(b, 9) && !b->m_33C) {
                if (m_1B4 != NULL && !AI_Blocked(b, 10)) {
                    yaw = m_244;
                } else {
                    yaw = 0.0f;
                    m_244 = 0.0f;
                }
                if (fabs((f64)yaw) > 22.0 || ((actor->m_A4 & 0x10) && fabs((f64)yaw) > 2.0))
                    moving = 1;
            }
        }
    }
    if (m_1B4 != NULL && !(brain->flags & 0xA20)) {
        u8 shortWeapon = 1;                     // [ebp-0x20]
        if (HasLongWeapon())
            shortWeapon = 0;
        SX3AIBrain* b = brain;
        if (!AI_Blocked(b, 11) && !AI_Blocked(b, 0) && Actor_CanReach_00083602(actor, m_1B4, 0xC, shortWeapon)) {
            b = brain;
            if (!b->m_33C) {
                b->pad |= 0x40;
                brain->pad |= 0x20;
            } else if (!WantsMelee_00087A58()) {
                b->pad |= 0x20;
                brain->pad |= 0x40;
                SX2AIActor* ac = actor;
                Vec3 f1;
                f1.y = 0.0f - ac->matrix[2][1];
                f1.z = 0.0f - ac->matrix[2][2];
                f1.x = 0.0f - ac->matrix[2][0];
                Vec3 f2;
                f2.z = 0.0f - ac->matrix[2][2];
                f2.y = 0.0f - ac->matrix[2][1];
                f2.x = 0.0f - ac->matrix[2][0];
                if (!((x87)30.0f > fabs((f64)((x87)m_244 - Vec3_SignedAngleDegrees(&f2, &f1)))))
                    brain->pad |= 0x20;
                else
                    brain->pad |= 0x40;
            }
        }
        if (((brain->m_330 >> 5) & 1) && engaged != 0)
            brain->pad |= 0x20;
    }
    if (!(brain->flags & 0x20) && (actor->ai->m_5D4 & 0x80) && !actor->IsPlayer_000AF083()) {
        g_aiDebugMarks_002D094C.Mark_0009C255(0x14, this, 0, 0, 0x10);
        RimTrace("ERROR!! (Entity %d) Hide flag set in anim when character was not in hide node (possibly character "
                 "was forced out via animation. Please show to Soren and/or Frenkel\n",
                 actor->m_14C);
        brain->pad |= 0x200;
        actor->m_A0 |= 0x1000;
    }
    if (!AI_Blocked(brain, 24) || brain->CanChangeAim_000996C9())
        UpdateLook(m_1B4);
    if (engaged != 0 || brain->CanChangeAim_000996C9())
        brain->pad |= 0x20;
    {
        Vec3 aim = m_214;                       // [ebp-0x34]
        SX3AIBrain* b = brain;
        if (!b->m_33C || (b->flags & 0x20))
            goto traversed;
        if (nextNode != NULL) {
            RimTrace("Warning! No Animation priority flag set on AI %i, but AI did not complete Special traversal. "
                     "Aborting Traversal\n",
                     b->id);
            nextNode = NULL;
            node = NULL;
        }
        g_aiDebugMarks_002D094C.Mark_0009C258(0, -0xA5, this, 0, 0xC0, 0);
        busy = 1;                               // now: keeps the side of the corridor
        Vec3 p;                                 // [ebp-0x1c]
        if (brain->m_278 == 0) {
            if (brain->m_2BC > 0)
                brain->m_2BC--;
            if (AI_Blocked(brain, 13) || actor->IsPlayer_000AF083()) {
                m_280.x = 0.0f;
                m_280.y = 0.0f;
                m_280.z = 0.0f;
            }
            if (AI_Vec3Length_00019E36(&m_280) > (x87)0.0f)
                aim = m_280;
            Vec3 tmp;
            Vec3* s = Steer(&tmp, &aim);
            dest.x = s->x;
            dest.y = s->y;
            dest.z = s->z;
            Vec3* last = SX2AI_BrainLastStep(brain);
            if (AI_Vec3Length_00019E36(last) == (x87)0.0f) {
                Vec3* l = SX2AI_BrainLastStep(brain);
                l->x = dest.x;
                l->y = dest.y;
                l->z = dest.z;
            }
            GetPosition(&p);
            SX2AIActor* ac = actor;
            Vec3 left;
            left.z = 0.0f - ac->matrix[0][2];
            left.y = 0.0f - ac->matrix[0][1];
            left.x = 0.0f - ac->matrix[0][0];
            aim.x = dest.x - p.x;
            aim.y = dest.y - p.y;
            aim.z = dest.z - p.z;
            aim.Normalize_00023E46();
            f32 s1 = aim.z * left.z + aim.y * left.y + aim.x * left.x;
            Vec3* l = SX2AI_BrainLastStep(brain);
            aim.x = l->x - p.x;
            aim.y = l->y - p.y;
            aim.z = l->z - p.z;
            aim.Normalize_00023E46();
            f32 s2 = aim.z * left.z + aim.y * left.y + aim.x * left.x;
            if (s1 > 0.0f && 0.0f > s2)
                busy = 0;
            if (0.0f > s1 && s2 > 0.0f)
                busy = 0;
            l = SX2AI_BrainLastStep(brain);
            l->x = dest.x;
            l->y = dest.y;
            l->z = dest.z;
        } else {
            m_280.x = 0.0f;
            m_280.y = 0.0f;
            m_280.z = 0.0f;
        }
        m_28C.y = dest.y;
        m_28C.x = dest.x;
        m_28C.z = dest.z;
        Vec3 dir;                               // [ebp-0x44]
        {
            Vec3 tmp;
            Vec3* q = GetPosition(&tmp);
            dir.x = dest.x - q->x;
            dir.z = dest.z - q->z;
            dir.y = 0.0f;
        }
        dir.Normalize_00023E46();
        SX2AIActor* ac = actor;
        Vec3 fwd;                               // [ebp-0x34]
        fwd.x = 0.0f - ac->matrix[2][0];
        fwd.y = 0.0f - ac->matrix[2][1];
        fwd.z = 0.0f - ac->matrix[2][2];
        if (((brain->m_330 >> 3) & 1) || g_aiAvoidAll_002FBE45) {
            Vec3 tmp;
            Vec3* q = brain->Fn_00098029(&tmp, dir);
            dir.x = q->x;
            dir.y = q->y;
            dir.z = q->z;
        }
        if ((brain->m_330 >> 4) & 1) {
            Vec3 tmp;
            Vec3* q = brain->Fn_0009870A(&tmp, dir);
            dir.x = q->x;
            dir.y = q->y;
            dir.z = q->z;
        }
        {
            Vec3 tmp;
            Vec3* q = brain->Fn_0009B9CF(&tmp, dir);
            dir.x = q->x;
            dir.y = q->y;
            dir.z = q->z;
        }
        Vec3* head = &dir;
        Vec3 blend;                             // [ebp-0x28]
        if (SX2AI_DebugNoBlend() == 0) {
            u32 f = actor->m_A4;
            if (f & 0x40)
                yaw = 0.3f;
            else if ((s8)f < 0)
                yaw = 0.2f;
            else
                yaw = 0.1f;
            if ((!busy || IsRecent(0x2D) || brain->Fn_00098431()) && brain->m_2BC == 0)
                goto steered;
            if (AI_Blocked(brain, 13) || !(actor->m_A4 & 1) ||
                (m_1B4 != NULL && !AI_CanReachActor_0008364C(actor, m_1B4)) ||
                ((actor->ai->m_5D8 & 0x8000) &&
                 (!actor->IsPlayer_000AF083() || (SX2AI_PlayerActor()->header->m_B1 & 0x80))) ||
                (brain->m_328 & 0xB))
                yaw = 0.0f;
            if (m_314 == 4 || m_314 == 0)
                yaw = 0.0f;
            SX2AIActor* t = m_1B4;
            if (t != NULL) {
                f32 ty = t->pos.y;
                f32 tz = t->pos.z;
                f32 tx = t->pos.x;
                GetPosition(&p);
                p.z = tz - p.z;
                p.y = ty - p.y;
                p.x = tx - p.x;
                if ((x87)100.0f > AI_Vec3Length_00019E36(&p))
                    yaw = 0.0f;
            }
            if (g_gamePointers->level == 4 && AI_Blocked(brain, 13))
                yaw = 0.075f;
            f32 k = yaw;
            if (k == 0.0f)
                brain->m_2BC = 60;
            blend.x = fwd.x * k + dir.x;
            blend.y = fwd.y * k + dir.y;
            blend.z = dir.z + fwd.z * k;
            if (fabs((f64)Vec3_SignedAngleDegrees(&fwd, &blend)) > 45.0) {
                brain->m_2BC = 60;
                blend.x = dir.x;
                blend.y = dir.y;
                blend.z = dir.z;
            }
            head = &blend;
        }
    steered:
        yaw = (f32)Vec3_SignedAngleDegrees(&fwd, head);
        if (AI_Blocked(brain, 13) || actor->IsPlayer_000AF083()) {
            m_280.x = 0.0f;
            m_280.y = 0.0f;
            m_280.z = 0.0f;
        }
        m_298 = yaw;
        s32 entrance = HideEntrance_0008982F();   // [ebp-0x20]
        f32 dsq;                                // [ebp-0x10]
        {
            SX3AIBrain* nb = brain;
            Vec3 tmp;
            if (nb->m_273 == 1 || nb->m_273 == 4 || nb->navPoly == 0 || nb->m_278 != 0) {
                if (AI_Vec3Length_00019E36(&m_280) > (x87)0.0f)
                    dsq = (f32)Vec3_DistanceSqXZ(&m_280, GetPosition(&tmp));
                else
                    dsq = (f32)Vec3_DistanceSqXZ(&m_214, GetPosition(&tmp));
            } else {
                dsq = (f32)Vec3_DistanceSq_00017DC0(&m_214, GetPosition(&tmp));
            }
        }
        m_224 = (f32)sqrt((f64)dsq);
        f32 keep = KeepDistance_00087F09((s8)m_314);   // [ebp-0x3c]
        keep = keep * keep;
        u8 arrived = 1;
        if (keep > dsq && AI_Vec3Length_00019E36(&m_280) > (x87)0.0f) {
            m_280.x = 0.0f;
            m_280.y = 0.0f;
            m_280.z = 0.0f;
            Vec3 tmp;
            dsq = (f32)Vec3_DistanceSqXZ(&m_214, GetPosition(&tmp));
        }
        if (m_314 == 10) {
            if (actor->weapon == NULL) {
                SX2AIActor* w = m_30C;
                if (w == NULL || w->owner != NULL) {
                    brain->Event_00097D02(8);
                } else {
                    if (!(m_214.y - 200.0f > w->pos.y))
                        goto stopChecked;
                    w->weaponState->m_9E = 0;
                    m_30C->weaponState->m_9C = 0;
                }
            }
            brain->SetMove_00097945(0, 0, 0);
            arrived = 0;
        }
    stopChecked:
        if (brain->m_33D)
            arrived = 0;
        if (arrived && (keep > dsq || entrance != -1)) {
            brain->m_2C0 = 1;
            if (m_314 == 3) {
                brain->flags &= ~0xF00u;
                goto idle;
            }
            if (m_314 == 4 && !TakeCover(entrance)) {
                brain->SetMove_00097945(0, 0, 0);
            } else {
                SX3AIBrain* ab = brain;
                ab->pad &= ~0x8000u;
                ab->m_33C = 0;
                brain->m_240 |= 1;
                brain->m_33E = 1;
                brain->flags &= ~0xF00u;
                brain->flags &= ~1u;
                if (brain->m_88 & 0x100000)
                    brain->ClearFlags_0009BF82(0x100000);
                if (m_314 == 2 && m_1B4 != NULL && engaged == 0)
                    brain->SetFlags_000629AD(Actor_CanReach_00083602(actor, m_1B4, 3, 0) ? 2 : 8);
                m_315 = 1;
                m_314 = 1;
                m_30C = NULL;
                if (brain->state == 1 && brain->search == 1) {
                    actor->Action_000AF4C3(10, 6.0f);
                    yaw = 0.0f;
                    brain->SetSlot_00097888(2, -1);
                }
                if (brain->state == 4 && brain->m_2B0 != 2)
                    OnPathEvent_00085570();
            }
        }
        b = brain;
        if (b->m_33C) {
            SX2AIActorAI* ai = actor->ai;
            if ((ai->m_5D8 & 0x8000) && CanThrow_00083AF4()) {
                busy = 1;
                if (b->m_328 & 0x33) {
                    SX2AIWall* wall = m_27C;
                    if (wall == NULL) {
                        busy = 0;
                    } else {
                        Vec3 n = wall->normal;
                        Vec3 d;
                        d.y = m_28C.y - pos.y;
                        d.z = m_28C.z - pos.z;
                        d.x = m_28C.x - pos.x;
                        d.Normalize_00023E46();
                        if (0.173f > d.z * n.z + d.y * n.y + d.x * n.x)
                            busy = 0;
                    }
                    if (busy) {
                        brain->pad &= ~0x20u;
                        actor->m_A0 |= 0x1000;
                        clearPad = 0x20;
                    }
                } else if (ai != NULL) {
                    Vec3 d;
                    d.z = m_28C.z - pos.z;
                    d.x = m_28C.x - pos.x;
                    d.y = 0.0f;
                    d.Normalize_00023E46();
                    Vec3* wn = actor->ai->ProbeWall_0006E40F();
                    if (-0.5f > wn->y * d.y + wn->z * d.z + d.x * wn->x)
                        actor->m_A0 |= 0x400;
                }
            }
        }
    }
traversed:
    {
        SX3AIBrain* b = brain;
        busy = 0;                               // now: shoot
        if ((b->pad & 0x40) && (b->pad & 0x20) && !AI_Blocked(b, 27))
            busy = 1;
        if (brain->CanChangeAim_000996C9() && (brain->pad & 0x40)) {
            actor->m_A0 |= 0x1040000;
            busy = 1;
        }
        b = brain;
        if (!(b->m_330 & 0x200000) && (m_318 != 0.0f || m_31C != 0.0f)) {
            if (!IsRecent(0)) {
                SX2AIActor* m = m_1B4;
                if (m == NULL || !AI_Blocked(b, 10)) {
                    SX3AIBrain* lb = b->group->Fn_0009C71A(b, 0);
                    m = lb != NULL ? lb->owner->actor : NULL;
                }
                b = brain;
                if (!AI_Blocked(b, 27) && (!(b->m_330 & 0x8000) || m_315 != 4) && m != NULL) {
                    f32 r = m_318;
                    if ((x87)r * (x87)r > Vec3_DistanceSq_00017DC0(&actor->pos, &m->pos) &&
                        b->Knows_0009C34F(m->header, -1, 10) && !(brain->flags & 0xF00) &&
                        Actor_CanReach_00083602(actor, m, 5, 0)) {
                        u8 melee;
                        if (!(brain->m_330 & 0x400000) && !Actor_HasCategory13Weapon_00049E0D(actor) &&
                            Actor_WeaponCheck_00049DAC(actor) && !AI_Blocked(brain, 11))
                            melee = 0;
                        else
                            melee = 1;
                        if (m_31C == 0.0f && m_318 == 0.0f)
                            melee = 0;
                        if (melee) {
                            TryMelee(m);
                        } else {
                            if (m_1B4 != m)
                                SetTarget(m, false);
                            if (Actor_WeaponCheck_00049DAC(actor) && !Actor_HasCategory13Weapon_00049E0D(actor))
                                busy = 1;
                        }
                    }
                }
            }
        } else {
            SX2AIActor* m = m_1B4 != NULL ? m_1B4 : m_1BC;
            if (m != NULL) {
                SX2AIActor* a = actor;
                if ((x87)44100.0f > Vec3_DistanceSq_00017DC0(&a->pos, &m->pos)) {
                    if (!AI_Blocked(b, 27) && m_20C <= now) {
                        SX2AIActorAI* ai = a->ai;
                        SX2AIActorAI* adopted;
                        if (ai == NULL || (adopted = ai->m_660) == NULL || !(adopted->m_5D4 & 0x800) ||
                            adopted->m_260 != 0.0f)
                            a->m_A0 |= 0x10000;
                    }
                } else if (Actor_WeaponCheck_00049DAC(a) && !AI_Blocked(brain, 11) &&
                           Actor_CanReach_00083602(actor, m, 5, 0)) {
                    busy = 1;
                }
            }
        }
    }
    if (IsRecent(1)) {
        busy = 0;
        SX2AIActor* t = m_1B4;
        if (t != NULL) {
            f32 r = m_31C;
            if (!(r > m_318))
                r = m_318;
            r = (f32)((x87)r + (x87)30.0f);
            if (!(Vec3_DistanceSq_00017DC0(&pos, &t->pos) > (x87)r * (x87)r))
                goto meleeKept;
        }
        if (actor->ai->m_684 == NULL)
            MeleeOff(0);
    meleeKept:
        t = m_1B4;
        if (t != NULL && t == SX2AI_PlayerActor() &&
            (x87)t->ai->fightAI->m_28 * (x87)0.2 >= (x87)t->m_3C0 && AI_Bark_0008309E(actor, 0x15, t, 0, 0))
            brain->Event_00097D02(0x2D);
    } else if (!WeaponIsReady() && Actor_WeaponCheck_00049DAC(actor) && !AI_Blocked(brain, 11) && !WantsMelee_00087A58()) {
        actor->m_A0 |= 0x1000000;
    }
    {
        SX3AIBrain* b = brain;
        u32 o = b->m_330;
        if ((o & 0x200000) && (o & 0x800000) && (b->pad & 0x40) && (b->flags & 2) && 190.0f > lookDistance &&
            !AI_Blocked(b, 27) && (x87)0.4f > AI_RandomFloat_0004BE19(1.0f, 1)) {
            actor->m_A0 |= 0x800;
            busy = 0;
        }
    }
    if (!busy || !Actor_WeaponCheck_00049E2C(actor))
        goto shot;
    if (!WeaponIsReady()) {
        actor->m_A0 |= 0x1000000;
        busy = 0;
    }
    if (!busy || m_1B4 == NULL)
        goto shot;
    {
        SX2AIActor* t = m_1B4;
        if (t->header->IsRecent(0x2D)) {
            if (m_32C == 0 && IsRecent(0x2D) && 0.21f > t->m_3C0 / (f32)t->ai->fightAI->m_28 &&
                AI_Bark_0008309E(actor, 0x16, t, 0, 0)) {
                brain->Event_00097D02(0x1E);
                goto finish;
            }
            u32 o = brain->m_330;
            if ((o & 0x200000) && IsRecent(0x2D)) {
                if ((o & 0x800000) && (x87)0.4f > AI_RandomFloat_0004BE19(1.0f, 1))
                    actor->m_A0 |= 0x800;
                else
                    actor->m_A0 |= 0x40000;
            }
            SX2AIHeader* th = m_1B4->header;
            SX2AIActor* tt = th->m_1BC != NULL ? th->m_1BC : th->m_1B4;
            if (tt != actor && !(brain->m_330 & 0x80)) {
                busy = 0;
                if (Actor_WeaponCheck_00049E2C(actor) && actor->weapon != NULL)
                    AI_Bark_0008309E(actor, 6, m_1B4, 0, 0);
                SX3AIBrain* b = brain;
                if (!AI_Blocked(b, 27)) {
                    f32 v = m_31C;
                    if ((x87)v * (x87)v > Vec3_DistanceSq_00017DC0(&actor->pos, &m_1B4->pos)) {
                        TryMelee(NULL);
                        goto shot;
                    }
                }
                if (!WeaponIsReady() && !AI_Blocked(b, 11))
                    actor->m_A0 |= 0x1000000;
            }
        }
    }
    if (busy) {
        if (!(((g_gamePointers->m_004 + 7) ^ brain->id) & 0x10) && grenades > 0 && TryThrowGrenade())
            busy = 0;
        if (busy) {
            SX2AIActor* t = m_1B4;
            SX2AIActor* a = actor;
            if (!AI_ThrowTimingOk_00087261(a, t) || !AI_GrenadeAllowed_00086E1F(a, t, -1))
                busy = 0;
        }
        SX2AIActor* a = actor;
        if ((a->weapon != NULL && (a->weapon->m_88 & 0x2000000)) ||
            (a->weapon2 != NULL && (a->weapon2->m_88 & 0x2000000)))
            busy = 0;
        if (busy) {
            if (HasLongWeapon() && !brain->CanChangeAim_000996C9() && !Actor_CanReach_00083602(actor, m_1B4, 0, 0))
                busy = 0;
            if (busy)
                actor->m_A0 |= 0x40000;
        }
    }
shot:
    brain->pad &= ~clearPad;
    {
        SX3AIBrain* b = brain;
        if (!b->m_33D && ((b->pad & 0x20) || m_1E4 != 0) && (IsRecent(0x2D) || actor->weapon != NULL)) {
            if (m_1D4 == NULL)
                StartAim_00083BF2(NULL);
        } else {
            if (m_1D4 == NULL)
                goto aimed;
            StopAim_00083C57();
        }
        if (m_1D4 != NULL) {
            SX2AIActorAI* ai = actor->ai;
            if (ai != NULL && !(ai->m_5D4 & 0x80000))
                ai->m_5D4 |= 0x80000;
        }
    }
aimed:
    {
        SX3AIBrain* b = brain;
        SX2AIActor* a;
        if (AI_Blocked(b, 26) && !(b->flags & 0x20)) {
            a = actor;
            goto crouch;
        }
        if (!b->m_33C && !IsRecent(10)) {
            a = actor;
            u32 c = a->m_A0 & 0x40000;
            if (c == 0 || (a->m_A4 & 0x40000)) {
                if (c != 0)
                    goto crouch;
            } else {
                if (b->m_338 & 0x80)
                    m_1F4 = SX2AI_LevelTime();
                if (m_1F4 + 12 > SX2AI_LevelTime()) {
                    SX2AIActor* t = m_1BC != NULL ? m_1BC : m_1B4;
                    if (t != NULL) {
                        t = m_1BC != NULL ? m_1BC : m_1B4;
                        f32 r = m_318;
                        if ((x87)r * (x87)r > Vec3_DistanceSq_00017DC0(&t->pos, &pos)) {
                            t = m_1BC != NULL ? m_1BC : m_1B4;
                            if (b->Knows_0009C34F(t->header, -1, 0x3C))
                                goto covered;
                        }
                    }
                    actor->m_A0 |= 0x100000;
                }
            }
        }
        goto covered;
    crouch:
        if (a->m_A4 & 0x100000)
            a->m_A0 |= 0x100000;
    }
covered:
    {
        SX3AIBrain* b = brain;
        if (b->pad & 0x800000) {
            SX2AIPath* p = path;
            if (p == NULL || !(b->flags & 0x20)) {
                Vec3 cp;
                FindCoverPoint(&cp, 0, p, 0.0f, NULL);
                if (!Vec3_IsZero_00059611(&cp))
                    brain->EnqueueAt_00099AEB(cp, 4, NULL);
            }
        }
    }
    if ((brain->pad & 0x200) && !(brain->m_330 & 0x20000000))
        actor->m_A0 |= 0x20;
    if (((brain->flags & 0x100000) || (actor->ai->m_5D4 & 0x10000)) && !(brain->m_330 & 0x20000000))
        actor->m_A0 |= 0x20;
    if (brain->state == 3) {
        if (!(brain->m_330 & 0x20000000))
            actor->m_A0 |= 0x20;
        if (!brain->m_33C)
            actor->m_A0 |= 0x100000;
    }
    {
        SX3AIBrain* b = brain;
        if (!b->m_33C && m_278 > 0.0f)
            m_278 = m_278 - g_aiFatigueStep;
        if (b->flags & 0x20) {
            ApplyPad_000840EB(0);
        } else if ((b->m_33C || moving) && !g_aiNoSteer) {
            if (!b->m_33C) {
                m_274 = 0;
            } else {
                s32 s = m_270;
                if (s == 0)
                    s = ChooseSpeed_00083F5D();
                m_274 = s;
            }
            if (AI_Blocked(brain, 28))
                m_274 = 0;
            if (nextNode == NULL)
                SetTurn_00083CCB(AI_Blocked(brain, 29) ? 0.0f : yaw, m_274);
            m_274 = DampSpeed_00084020(m_274);
            SetSpeed_00083E9F(m_274);
            if (AI_Blocked(brain, 28) || !brain->m_33C)
                actor->m_A0 &= 0xFFFFFF30u;
        }
    }
    if (m_1D4 != NULL && actor->weapon2 != NULL)
        actor->m_A0 |= 0x400000;
    {
        SX3AIBrain* b = brain;
        if ((b->pad & 0x1010) == 0x1010) {
            if (b->m_278 == 0 && b->navMesh != NULL && b->m_33C) {
                SX2AIActorAI* ai = actor->ai;
                if (ai != NULL && (ai->m_5D4 & 0x1000000))
                    goto blocked;
                Vec2 dir;
                HeadingToDir2_0008337E(&dir, m_240);
                SX2AIActor* a = actor;
                Vec3 probe;
                probe.x = dir.x * 230.0f + a->pos.x;
                probe.y = a->pos.y;
                probe.z = a->pos.z + dir.y * 230.0f;
                u8 v = brain->Fn_00097F0C(&probe);
                if (v != 0 && brain->navMesh->Walk_000A1DDB(&actor->pos, &probe, brain->navPoly, v) == 0)
                    goto stuck;
            blocked:
                m_B6 |= 1;
            } else {
            stuck:
                actor->m_A0 |= 0x84000;
            }
        }
    }
    if (brain->pad & 0x200)
        actor->m_A0 |= 0x1000;
    {
        SX3AIBrain* b = brain;
        if (b->m_2B8 && b->m_290 != SX2AI_LevelTime())
            b->m_2B8 = 0;
    }
    goto finish;
idle:
    brain->Fn_0009BCEF();
finish:
    BeginUpdate_000847AB();
    return;
dead:
    m_7C.x = back.x;
    m_7C.y = back.y;
    m_7C.z = back.z;
    m_7C.x = m_7C.x * 1000.0f;
    m_7C.y = m_7C.y * 1000.0f;
    m_7C.z = m_7C.z * 1000.0f;
    m_7C.x = m_7C.x + pos.x;
    m_7C.y = pos.y + m_7C.y;
    m_7C.z = pos.z + m_7C.z;
stopped:
    g_aiCurrentId_002FBE34 = 0;
}

// ---- the route network --------------------------------------------------------------------------

// A node of a zone's route network (0x3C bytes, the zone's +0x84 array: the
// records SX2AIPath describes, seen as graph nodes).
struct SX2AIRouteNode {
    u32 flags;                  // 0x00: bit 31 marks nodes a search visited; 0x100 disabled, 0x200
    Vec3 pos;                   // 0x04
    f32 radius;                 // 0x10
    s32 id;                     // 0x14
    u8 m_18;
    u8 m_19;                    // 0x19: how many actors it holds (0: any number, AI_PlanRoute)
    u16 linkCount;              // 0x1A
    u16 m_1C;                   // 0x1C: an id (AI_NearestFreeNode)
    u8 m_1E[0x38 - 0x1E];
    s16* links;                 // 0x38: neighbours, as record offsets from this node
};
PON_SIZE(SX2AIRouteNode, 0x3C);

// A place on the network (0x20 bytes): on node a, or on the link from a to b
// (t: how far along).
struct SX2AIRoutePos {
    struct SX2AIZone* zone;     // 0x00
    SX2AIRouteNode* a;          // 0x04
    SX2AIRouteNode* b;          // 0x08
    Vec3 point;                 // 0x0C
    f32 t;                      // 0x18
    f32 dist;                   // 0x1C: distance squared less the node's radius squared (AI_KeepNearest)
};
PON_SIZE(SX2AIRoutePos, 0x20);

// The planes bounding a link between two nodes (AI_RouteLinkSetup).
struct SX2AIRouteLink {
    f32 length;                 // 0x00
    Vec4 start;                 // 0x04: through a, facing b
    Vec4 end;                   // 0x14: through b, facing a
    Vec4 vertical;              // 0x24: through a, (dir x up) x dir
    Vec4 lateral;               // 0x34: through a, dir x up
};

// A link record of a zone (0x7C bytes, the zone's +0x88 array).
struct SX2AIRouteEdge {
    u16 flags;                  // 0x00: 2 may be walked from a to b, 4 from b to a
    u8 m_02[6];
    SX2AIRouteNode* a;          // 0x08
    SX2AIRouteNode* b;          // 0x0C
    u8 m_10[0x7C - 0x10];
};
PON_SIZE(SX2AIRouteEdge, 0x7C);

// A group of a zone's nodes (0x18 bytes, the zone's +0x80 array).
struct SX2AIZoneGroup {
    u32 flags;                  // 0x00: bit 0 searchable, 0x20 / 0x23 excluded, 0x10, 0x80 has an id
    u32 mask;                   // 0x04: kinds (searches pass a mask)
    u8 m_08[0xE - 8];
    u16 count;                  // 0x0E
    u8 m_10[2];
    u16 first;                  // 0x12: index of its first node
    u8 m_14[2];
    u16 id;                     // 0x16
};
PON_SIZE(SX2AIZoneGroup, 0x18);

// A volume of a zone (0x88 bytes, the zone's +0x6C array).
struct SX2AIVolume {
    u8 m_00[0x30];
    u32 flags;                  // 0x30: 0x200 / 0x8000 skipped, 0x10000000 wanted
    u8 m_34[0x68 - 0x34];
    s32 m_68;                   // 0x68
    s32 m_6C;                   // 0x6C
    u8 m_70[0x88 - 0x70];
};
PON_SIZE(SX2AIVolume, 0x88);

// A zone of the level (0xF0 bytes).
// A portal of a zone to another zone (0x9C bytes, the zone's +0x74 array).
struct SX2AIPortal {
    s32 zone;                   // 0x00: index of the zone it leads to (-1 none)
    u8 m_04[0x9C - 4];
};
struct SX2AIZone {
    u8 m_00[4];
    u16 id;                     // 0x04: the zone's index
    u8 m_06[0x34 - 6];
    s32 volumeCount;            // 0x34
    u8 m_38[0x48 - 0x38];
    s32 portalCount;            // 0x48
    u8 m_4C[0x50 - 0x4C];
    s32 groupCount;             // 0x50
    s32 nodeCount;              // 0x54
    s32 edgeCount;              // 0x58
    u8 m_5C[0x6C - 0x5C];
    SX2AIVolume* volumes;       // 0x6C
    u8 m_70[0x74 - 0x70];
    SX2AIPortal* portals;       // 0x74
    u8 m_78[0x80 - 0x78];
    SX2AIZoneGroup* groups;     // 0x80
    SX2AIRouteNode* nodes;      // 0x84
    SX2AIRouteEdge* edges;      // 0x88
    u8 m_8C[0xF0 - 0x8C];
};
PON_SIZE(SX2AIZone, 0xF0);

// The level's zones (gamepointers +0x13C).
struct SX2AIWorld {
    u8 m_00[0x4C];
    s32 zoneCount;              // 0x4C
    u8 m_50[0x9C - 0x50];
    SX2AIZone* zones;           // 0x9C
};
inline SX2AIWorld* SX2AI_World() {
    return (SX2AIWorld*)g_gamePointers->m_13C;
}

// A route an actor follows ("APathHdr", header +0x2A4), its nodes at +8 ("APNodes").
struct SX2AIRoute {
    u16 count;                  // 0x00
    u16 m_02;
    s32 kind;                   // 0x04
    void* nodes;                // 0x08
    s32 m_0C;
    s32 m_10;
    f32 m_14;
    u8 m_18[0x24 - 0x18];
};
PON_SIZE(SX2AIRoute, 0x24);

bool AI_InVolume_000C2918(const Vec3* p, void* volume, f32 margin);    // another file
PON_REF(0x000C2918, &AI_InVolume_000C2918);

// Removes the entry at `pos` from an array of pointers ending at `end` and
// returns the new end.
// PON_TEST: args=0x40000000,{0x40000004|0x40000010|0x40000040} ret=ptr seeds=64
PON_FUNC(0x00095A30) void** AI_EraseEntry(void** pos, void** end) {
    void** next;
    while ((next = pos + 1) != end) {
        *pos = *next;
        pos = next;
    }
    return end - 1;
}

// A breadth-first search from `start` to goal->a or goal->b, at most 29
// steps: out[0] = start, then the nodes on the way; returns the end of the
// list, or NULL when the goal was not found (the nodes searched then stay
// marked with bit 31).
// PON_FIXTURE bfs: poke=0x40100000:{0|0|0x80000000} poke=0x4010003C:{0|0|0x80000000} poke=0x40100078:0 poke=0x401000B4:0
// PON_FIXTURE bfs: poke=0x401000F0:0 poke=0x4010012C:0
// PON_FIXTURE bfs: poke=0x40100018:{0x20000|0x20000|0} poke=0x40100054:0x20000 poke=0x40100090:{0x20000|0x10000}
// PON_FIXTURE bfs: poke=0x401000CC:0x20000 poke=0x40100108:0x10000 poke=0x40100144:0x10000
// PON_FIXTURE bfs: poke=0x40100038:0x40200000 poke=0x40100074:0x40200010 poke=0x401000B0:0x40200020
// PON_FIXTURE bfs: poke=0x401000EC:0x40200030 poke=0x40100128:0x40200040 poke=0x40100164:0x40200050
// PON_FIXTURE bfs: poke=0x40200000:0x00020001 poke=0x40200010:0x0002FFFF poke=0x40200020:0x0002FFFE
// PON_FIXTURE bfs: poke=0x40200030:0x0002FFFE poke=0x40200040:0x00000001 poke=0x40200050:0x0000FFFF
// PON_FIXTURE bfs: poke=0x40300008:{0|0x401000F0|0x4010003C|0}
// PON_FIXTURE chain: poke=0x41000018:0x10000 poke=0x41000038:0x41F00000 poke=0x41000000:0 poke=0x41000054:0x10000
// PON_FIXTURE chain: poke=0x41000074:0x41F00000 poke=0x4100003C:0 poke=0x41000090:0x10000 poke=0x410000B0:0x41F00000
// PON_FIXTURE chain: poke=0x41000078:0 poke=0x410000CC:0x10000 poke=0x410000EC:0x41F00000 poke=0x410000B4:0
// PON_FIXTURE chain: poke=0x41000108:0x10000 poke=0x41000128:0x41F00000 poke=0x410000F0:0 poke=0x41000144:0x10000
// PON_FIXTURE chain: poke=0x41000164:0x41F00000 poke=0x4100012C:0 poke=0x41000180:0x10000 poke=0x410001A0:0x41F00000
// PON_FIXTURE chain: poke=0x41000168:0 poke=0x410001BC:0x10000 poke=0x410001DC:0x41F00000 poke=0x410001A4:0
// PON_FIXTURE chain: poke=0x410001F8:0x10000 poke=0x41000218:0x41F00000 poke=0x410001E0:0 poke=0x41000234:0x10000
// PON_FIXTURE chain: poke=0x41000254:0x41F00000 poke=0x4100021C:0 poke=0x41000270:0x10000 poke=0x41000290:0x41F00000
// PON_FIXTURE chain: poke=0x41000258:0 poke=0x410002AC:0x10000 poke=0x410002CC:0x41F00000 poke=0x41000294:0
// PON_FIXTURE chain: poke=0x410002E8:0x10000 poke=0x41000308:0x41F00000 poke=0x410002D0:0 poke=0x41000324:0x10000
// PON_FIXTURE chain: poke=0x41000344:0x41F00000 poke=0x4100030C:0 poke=0x41000360:0x10000 poke=0x41000380:0x41F00000
// PON_FIXTURE chain: poke=0x41000348:0 poke=0x4100039C:0x10000 poke=0x410003BC:0x41F00000 poke=0x41000384:0
// PON_FIXTURE chain: poke=0x410003D8:0x10000 poke=0x410003F8:0x41F00000 poke=0x410003C0:0 poke=0x41000414:0x10000
// PON_FIXTURE chain: poke=0x41000434:0x41F00000 poke=0x410003FC:0 poke=0x41000450:0x10000 poke=0x41000470:0x41F00000
// PON_FIXTURE chain: poke=0x41000438:0 poke=0x4100048C:0x10000 poke=0x410004AC:0x41F00000 poke=0x41000474:0
// PON_FIXTURE chain: poke=0x410004C8:0x10000 poke=0x410004E8:0x41F00000 poke=0x410004B0:0 poke=0x41000504:0x10000
// PON_FIXTURE chain: poke=0x41000524:0x41F00000 poke=0x410004EC:0 poke=0x41000540:0x10000 poke=0x41000560:0x41F00000
// PON_FIXTURE chain: poke=0x41000528:0 poke=0x4100057C:0x10000 poke=0x4100059C:0x41F00000 poke=0x41000564:0
// PON_FIXTURE chain: poke=0x410005B8:0x10000 poke=0x410005D8:0x41F00000 poke=0x410005A0:0 poke=0x410005F4:0x10000
// PON_FIXTURE chain: poke=0x41000614:0x41F00000 poke=0x410005DC:0 poke=0x41000630:0x10000 poke=0x41000650:0x41F00000
// PON_FIXTURE chain: poke=0x41000618:0 poke=0x4100066C:0x10000 poke=0x4100068C:0x41F00000 poke=0x41000654:0
// PON_FIXTURE chain: poke=0x410006A8:0x10000 poke=0x410006C8:0x41F00000 poke=0x41000690:0 poke=0x410006E4:0x10000
// PON_FIXTURE chain: poke=0x41000704:0x41F00000 poke=0x410006CC:0 poke=0x41000720:0x10000 poke=0x41000740:0x41F00000
// PON_FIXTURE chain: poke=0x41000708:0 poke=0x4100075C:0x10000 poke=0x4100077C:0x41F00000 poke=0x41000744:0
// PON_FIXTURE chain: poke=0x41F00000:1
// PON_TEST: args={0x40100000|0x40100000|0x41000000},0x40300000,0x40400000 ret=ptr seeds=192 use=bfs,chain
// PON_TEST: poke=0x40300004:{0x4010012C|0x401000B4|0x40100000|0x40999990|0x4010003C|0x410006CC|0x41000708|0x41000690}
PON_FUNC(0x00095A57) SX2AIRouteNode** AI_RouteSearch(SX2AIRouteNode* start, SX2AIRoutePos* goal, SX2AIRouteNode** out) {
    struct Entry {
        SX2AIRouteNode* node;
        s32 parent;
    };
    Entry queue[256];
    *out = start;
    if (start == goal->a || start == goal->b)
        return out + 1;
    s32 index = 0;
    start->flags |= 0x80000000;
    queue[0].parent = -1;
    s32 w = 1;
    s32 depth = 1;
    s32 r = 0;
    s32 levelEnd = w;
    queue[0].node = start;
    for (;;) {
        for (; r < levelEnd; r++, index++) {
            SX2AIRouteNode* node = queue[r].node;
            s16* links = node->links;
            for (s32 i = 0; i < node->linkCount; i++) {
                SX2AIRouteNode* n = node + *links++;
                if (n->flags & 0x80000000)
                    continue;
                n->flags |= 0x80000000;
                queue[w].parent = index;
                queue[w].node = n;
                if (goal->a == n || goal->b == n) {
                    SX2AIRouteNode** p = out + depth;
                    SX2AIRouteNode** result = p + 1;
                    for (s32 e = w; e >= 0; e--)
                        queue[e].node->flags &= 0x7FFFFFFF;
                    while (queue[w].parent != -1) {
                        *p-- = queue[w].node;
                        w = queue[w].parent;
                    }
                    return result;
                }
                w++;
            }
        }
        depth++;
        levelEnd = w;
        if (depth >= 30)
            return NULL;
    }
}

// Whether `p` lies within `node`'s radius; then `pos` (if any) is put on it.
// PON_TEST: args={0|0x40000000},0x40100000,0x40200000 ret=bool seeds=128
// PON_TEST: poke=0x40100004:{0|0x41200000} poke=0x40100008:{0|0x40A00000} poke=0x4010000C:{0x41A00000|0}
// PON_TEST: poke=0x40100010:{0x41200000|0x41A00000|0x40A00000|0x7FC00000}
// PON_TEST: poke=0x40200000:{0|0x40400000} poke=0x40200004:{0|0x40800000} poke=0x40200008:{0x41200000|0}
PON_FUNC(0x00095B68) bool AI_RouteOnNode(SX2AIRoutePos* pos, SX2AIRouteNode* node, const Vec3* p) {
    f32 dy = node->pos.y - p->y;
    f32 dz = node->pos.z - p->z;
    f32 dx = node->pos.x - p->x;
    if (dz * dz + dy * dy + dx * dx > node->radius * node->radius)
        return false;
    if (pos != NULL) {
        pos->b = NULL;
        pos->a = node;
    }
    return true;
}

// Whether `p` lies on the link from a to b: past both end planes and within
// the mean radius of a and b from its axis (vertically and sideways); then
// `pos` (if any) gets the link and how far along it p is.
// PON_FIXTURE onlink: poke=0x40100004:{0x3F800000|0x3F3504F3} poke=0x40100008:0 poke=0x4010000C:{0|0x3F3504F3}
// PON_FIXTURE onlink: poke=0x40100010:{0|0xC0A00000} poke=0x40100014:0xBF800000 poke=0x40100018:0 poke=0x4010001C:0
// PON_FIXTURE onlink: poke=0x40100020:{0x40A00000|0x41200000} poke=0x40100024:0 poke=0x40100028:0x3F800000
// PON_FIXTURE onlink: poke=0x4010002C:0 poke=0x40100030:{0|0x3DCCCCCD} poke=0x40100034:0 poke=0x40100038:0
// PON_FIXTURE onlink: poke=0x4010003C:0x3F800000 poke=0x40100040:{0|0xBDCCCCCD}
// PON_FIXTURE onlink: poke=0x40200010:{0x3F800000|0x40000000} poke=0x40300010:{0x3F800000|0x3FC00000}
// PON_FIXTURE onlink: poke=0x40300004:{0x40A00000|0x41200000} poke=0x40300008:{0|0x3F800000} poke=0x4030000C:{0|0x40000000}
// PON_FIXTURE onlink: poke=0x40400000:{0x40000000|0xBF800000|0x41000000|0x40800000|0x3F800000}
// PON_FIXTURE onlink: poke=0x40400004:{0x3E4CCCCD|0x40A00000|0xC0000000|0x3F7FFFFF|0}
// PON_FIXTURE onlink: poke=0x40400008:{0x3F000000|0x40400000|0xBF000000|0x3FC00000|0}
// PON_TEST: args={0|0x40000000},0x40100000,0x40200000,0x40300000,0x40400000 ret=bool seeds=256 use=onlink
PON_FUNC(0x00095BC7) bool AI_RouteOnLink(SX2AIRoutePos* pos, SX2AIRouteLink* link, SX2AIRouteNode* a, SX2AIRouteNode* b,
                                         const Vec3* p) {
    f32 d0 = link->start.y * p->y + link->start.z * p->z + link->start.x * p->x + link->start.w;
    if (!(d0 > 0.0f))
        return false;
    f32 d1 = link->end.y * p->y + link->end.z * p->z + link->end.x * p->x + link->end.w;
    if (!(d1 > 0.0f))
        return false;
    f32 r = (f32)(((x87)a->radius + (x87)b->radius) * (x87)0.5f);
    x87 s = (x87)link->lateral.y * (x87)p->y + (x87)link->lateral.z * (x87)p->z + (x87)link->lateral.x * (x87)p->x +
            (x87)link->lateral.w;
    if (!((x87)r > fabs((f64)s)))
        return false;
    s = (x87)link->vertical.y * (x87)p->y + (x87)link->vertical.z * (x87)p->z + (x87)link->vertical.x * (x87)p->x +
        (x87)link->vertical.w;
    if (!((x87)r > fabs((f64)s)))
        return false;
    f32 db = link->start.z * b->pos.z + link->start.y * b->pos.y + b->pos.x * link->start.x + link->start.w;
    f32 k = 1.0f / db;
    if (pos != NULL) {
        pos->a = a;
        pos->b = b;
        pos->t = k * d0;
    }
    return true;
}

// Sets up the planes of the link from a to b (and its length).
// PON_TEST: args=0x40000000,0x40100000,0x40200000 ret=void seeds=128 execute=0x001137F5,0x00113317
// PON_TEST: poke=0x40000004:{0|0x41200000|0xC1200000} poke=0x40000008:{0|0x40A00000} poke=0x4000000C:{0x42C80000|0}
// PON_TEST: poke=0x40100004:{0x42480000|0x41200000} poke=0x40100008:{0|0x41A00000} poke=0x4010000C:{0|0xC2480000|0x42C80000}
PON_FUNC(0x00095D10) void AI_RouteLinkSetup(SX2AIRouteNode* a, SX2AIRouteNode* b, SX2AIRouteLink* link) {
    Vec4 d;
    d.x = b->pos.x - a->pos.x;
    d.y = b->pos.y - a->pos.y;
    d.z = b->pos.z - a->pos.z;
    d.w = 0.0f;
    Vec4 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    up.w = 0.0f;
    link->length = Vec3_Normalize((Vec3*)&d);
    f32 w = 0.0f - a->pos.x * d.x - a->pos.y * d.y - a->pos.z * d.z;
    link->start.x = d.x;
    link->start.y = d.y;
    link->start.z = d.z;
    link->start.w = w;
    d.w = w;
    link->end.x = 0.0f - d.x;
    link->end.z = 0.0f - d.z;
    link->end.y = 0.0f - d.y;
    link->end.w = b->pos.y * d.y + b->pos.z * d.z + d.x * b->pos.x;
    Vec4 c;
    Vec3_Cross((Vec3*)&d, (Vec3*)&up, (Vec3*)&c);
    w = 0.0f - a->pos.x * c.x - a->pos.y * c.y - a->pos.z * c.z;
    c.w = w;
    link->lateral.x = c.x;
    link->lateral.y = c.y;
    link->lateral.z = c.z;
    link->lateral.w = w;
    Vec3_Cross((Vec3*)&c, (Vec3*)&d, (Vec3*)&up);
    w = 0.0f - a->pos.x * up.x - a->pos.y * up.y - a->pos.z * up.z;
    link->vertical.x = up.x;
    link->vertical.y = up.y;
    link->vertical.z = up.z;
    link->vertical.w = w;
}

// Frees the actor's route ("APathHdr" and its "APNodes") and clears the
// route state; returns 0.
// PON_TEST: args={0|0x4F000100|0x4F000100} ret=int seeds=64 poke=0x4F0003A4:{0|0x40000000} poke=0x40000008:0x40100000
PON_FUNC(0x00095EE1) s32 AI_FreeRoute(SX2AIHeader* h) {
    if (h != NULL) {
        if (h->m_2A4 != NULL) {
            g_pfnFree(h->m_2A4->nodes);
            g_pfnFree(h->m_2A4);
            h->m_2A4 = NULL;
        }
        h->m_2AC = NULL;
        h->m_2C0 = 0;
    }
    return 0;
}

// The zone's link between a and b (either way round): outA / outB get its
// ends in the link's order (outA is cleared first).
// PON_TEST: args=0x40000000,{0x40500000|0x40600000|0},{0x40600000|0x40500000|0x40700000},0x40300000,0x40400000
// PON_TEST: ret=ptr seeds=128 poke=0x40000058:{0|1|3} poke=0x40000088:0x40100000
// PON_TEST: poke=0x40100008:{0x40700000|0x40600000} poke=0x4010000C:{0x40500000|0x40600000}
// PON_TEST: poke=0x40100084:{0x40500000|0x40600000} poke=0x40100088:{0x40600000|0x40500000}
// PON_TEST: poke=0x40100100:{0x40600000|0} poke=0x40100104:{0x40500000|0x40700000}
PON_FUNC(0x00095F20) SX2AIRouteEdge* AI_FindEdge(SX2AIZone* z, SX2AIRouteNode* a, SX2AIRouteNode* b, SX2AIRouteNode** outA,
                                                 SX2AIRouteNode** outB) {
    *outA = NULL;
    SX2AIRouteEdge* e = z->edges;
    s32 n = z->edgeCount;
    for (s32 i = 0; i < n; i++, e++) {
        if (e->a == a && e->b == b) {
            *outA = a;
            *outB = b;
            return e;
        }
        if (e->b == a && e->a == b) {
            *outA = b;
            *outB = a;
            return e;
        }
    }
    return NULL;
}

// The first linked node (one with links) of the first node group with this
// id, in all zones.
// PON_FIXTURE grp: poke=0x002EEC54:0x41000000 poke=0x4100013C:0x41100000 poke=0x4110004C:{0|1|2}
// PON_FIXTURE grp: poke=0x4110009C:0x40000000 poke=0x40000050:{0|1|2} poke=0x40000080:{0x40100000|0}
// PON_FIXTURE grp: poke=0x40000084:{0x40200000|0} poke=0x40000140:{1|2} poke=0x40000170:0x40100030
// PON_FIXTURE grp: poke=0x40000174:0x40200000 poke=0x4010000C:{0x10000|0x20000|0} poke=0x40100010:{0|0x10000}
// PON_FIXTURE grp: poke=0x40100014:{0x50000|0x70000} poke=0x40100024:{0x20000|0x10000} poke=0x40100028:0
// PON_FIXTURE grp: poke=0x4010002C:{0x70000|0x50000} poke=0x4010003C:0x10000 poke=0x40100040:0x10000 poke=0x40100044:0x70000
// PON_FIXTURE grp: poke=0x40200038:{0|0x1234} poke=0x40200074:{0x1234|0} poke=0x402000B0:0x1234
// PON_TEST: args={5|7|9} ret=ptr seeds=192 use=grp
PON_FUNC(0x00095F7F) SX2AIRouteNode* AI_FindGroupNode(u32 id) {
    SX2AIWorld* w = SX2AI_World();
    SX2AIZone* z = w->zones;
    s32 n = w->zoneCount;
    for (; n > 0; n--, z++) {
        SX2AIZoneGroup* g = z->groups;
        if (g == NULL)
            continue;
        s32 groups = z->groupCount;
        if (groups <= 0)
            continue;
        SX2AIRouteNode* nodes = z->nodes;
        for (; groups > 0; groups--, g++) {
            SX2AIRouteNode* node = (SX2AIRouteNode*)((u8*)nodes + g->first * 0x3C);
            SX2AI_OPAQUE(node);
            if (node == NULL)
                continue;
            for (s32 k = g->count; k > 0; k--, node++)
                if (node->links != NULL && g->id == id)
                    return node;
        }
    }
    return NULL;
}

// Depth-first: the first node reachable from `n` (n itself first) with a
// flag of `mask`, into *out (which the caller clears).
// PON_TEST: args=0x40100000,{0x10|0x200|0x1000},0x40400000 ret=void seeds=128 use=bfs
// PON_TEST: poke=0x40400000:0 out=0x00096004:2@0:{0|0x40100078|0} poke=0x40100000:{0|0x10|0x200|0x80000000}
PON_FUNC(0x00096004) void AI_RouteFindFlagged(SX2AIRouteNode* n, u32 mask, SX2AIRouteNode** out) {
    u32 f = n->flags;
    if (mask & f) {
        *out = n;
        return;
    }
    s16* links = n->links;
    n->flags = f | 0x80000000;
    for (s32 i = 0; i < n->linkCount; i++) {
        SX2AIRouteNode* m = n + *links++;
        if (!(m->flags & 0x80000000)) {
            AI_RouteFindFlagged(m, mask, out);
            if (*out != NULL)
                break;
        }
    }
    n->flags &= 0x7FFFFFFF;
}

// The node of the zone with this id that is nearest to `p` (in searchable
// groups; without `p` the last one found).
// PON_TEST: args=0x40000000,{5|7|0x10005},int,{0x40300000|0} ret=ptr seeds=192
// PON_TEST: poke=0x40000050:{0|1|2} poke=0x40000080:0x40100000 poke=0x40000084:0x40200000
// PON_TEST: poke=0x40100000:{1|0|1} poke=0x4010000C:{0x30000|0x10000} poke=0x40100010:{0|0x10000}
// PON_TEST: poke=0x40100018:{1|1|0} poke=0x40100024:{0x20000|0} poke=0x40100028:0x20000
// PON_TEST: poke=0x40200014:{5|7} poke=0x40200050:{5|5|7} poke=0x4020008C:{7|5} poke=0x402000C8:5 poke=0x40200104:{5|9}
// PON_TEST: poke=0x40200004:{0x41200000|0} poke=0x40200040:{0|0x40A00000} poke=0x4020007C:0x41A00000
// PON_TEST: poke=0x402000B8:{0x40A00000|0x41200000} poke=0x402000F4:{0x40000000|0x4CBEBC20}
// PON_TEST: poke=0x40300000:{0|0x40000000} poke=0x40300004:0 poke=0x40300008:0
PON_FUNC(0x0009606C) SX2AIRouteNode* AI_NearestNodeWithId(SX2AIZone* z, u16 id, s32 unused, const Vec3* p) {
    f32 best = 1e8f;
    SX2AIRouteNode* result = NULL;
    s32 n = z->groupCount;
    SX2AIZoneGroup* g = z->groups;
    if (n > 0) {
        do {
            if (g->flags & 1) {
                SX2AIRouteNode* node = z->nodes + g->first;
                s32 k = g->count;
                if (k > 0) {
                    do {
                        if (node->id == (s32)id) {
                            if (p == NULL) {
                                result = node;
                            } else {
                                f32 dz = node->pos.z - p->z;
                                f32 dy = node->pos.y - p->y;
                                f32 dx = node->pos.x - p->x;
                                f32 d = dz * dz + dy * dy + dx * dx;
                                if (best > d) {
                                    best = d;
                                    result = node;
                                }
                            }
                        }
                        node++;
                    } while (--k);
                }
            }
            g++;
        } while (--n);
    }
    return result;
}

// How many actors of `team` stand at `p`: their corridor's point, or (with a
// route) the point they steer for.
// PON_TEST: args=0x40000000,0x40100000,0x40200000 ret=int seeds=192
// PON_TEST: poke=0x4000014C:{0|0x40300000} poke=0x40300080:{0x40400000|0} poke=0x40400080:{0x40500000|0} poke=0x40500080:0
// PON_TEST: poke=0x403001A0:{0x40100000|0} poke=0x404001A0:0x40100000 poke=0x405001A0:{0x40100000|0x40100004}
// PON_TEST: poke=0x4030016C:{0x40600000|0} poke=0x4040016C:0x40700000 poke=0x4050016C:0x40800000
// PON_TEST: poke=0x406002C8:{0x40900000|0} poke=0x407002C8:{0|0x40900000} poke=0x408002C8:0
// PON_TEST: poke=0x406002A4:{0|1} poke=0x407002A4:{1|0} poke=0x408002A4:{1|1|0}
// PON_TEST: poke=0x40900004:{0x3F800000|0} poke=0x40900008:{0x40000000|0x7FC00000} poke=0x4090000C:{0x40400000|0x40400001}
// PON_TEST: poke=0x4060028C:{0x3F800000|0} poke=0x40600290:0x40000000 poke=0x40600294:{0x40400000|0}
// PON_TEST: poke=0x4070028C:0x3F800000 poke=0x40700290:{0x40000000|0} poke=0x40700294:0x40400000
// PON_TEST: poke=0x4080028C:{0x3F800000|0x7FC00000} poke=0x40800290:0x40000000 poke=0x40800294:0x40400000
// PON_TEST: poke=0x40200000:0x3F800000 poke=0x40200004:{0x40000000|0x40000000|0} poke=0x40200008:0x40400000
PON_FUNC(0x00096118) s32 AI_CountActorsAt(GamePointers* gp, SX2AITeam* team, const Vec3* p) {
    s32 count = 0;
    for (SX2AIActor* a = (SX2AIActor*)gp->m_14C; a != NULL; a = a->next) {
        if (a->team != team)
            continue;
        SX2AIHeader* h = a->header;
        if (h == NULL)
            continue;
        SX2AIPath* path = h->path;
        if (path != NULL) {
            if (path->pos.x == p->x && path->pos.y == p->y && path->pos.z == p->z)
                count++;
        } else if (h->m_2A4 != NULL) {
            if (h->m_28C.x == p->x && h->m_28C.y == p->y && h->m_28C.z == p->z)
                count++;
        }
    }
    return count;
}

// How many actors are in the corridor of `path`.
// PON_TEST: args=0x40000000 ret=int seeds=64 poke=0x40000038:{0|0x40100000}
// PON_TEST: poke=0x401000C8:{0|0x40200000} poke=0x4020000C:{0|0x40300000} poke=0x4030000C:0
PON_FUNC(0x000961CE) s32 AI_PathActorCount(SX2AIPath* path) {
    s32 n = 0;
    SX2AIPathInfo* info = path->info;
    if (info != NULL)
        for (SX2AIPathLink* l = info->links; l != NULL; l = l->next)
            n++;
    return n;
}

// The header of the actor after `after` in the corridor of `path` (the
// first one without `after`; NULL at the end).
// PON_TEST: args=int,{0x40000000|0x40000000|0},{0|0x40500000|0x40600000|0x40700000} ret=ptr seeds=128
// PON_TEST: poke=0x40000038:{0x40100000|0x40100000|0} poke=0x401000C8:{0x40200000|0x40200000|0}
// PON_TEST: poke=0x40200000:0x40210000 poke=0x4021016C:0x40500000 poke=0x4020000C:{0x40300000|0}
// PON_TEST: poke=0x40300000:0x40310000 poke=0x4031016C:{0x40600000|0x40500000} poke=0x4030000C:0
PON_FUNC(0x000961EC) SX2AIHeader* AI_PathNextHeader(GamePointers* gp, SX2AIPath* path, SX2AIHeader* after) {
    u8 found = 0;
    if (path == NULL || path->info == NULL)
        return NULL;
    SX2AIPathLink* l = path->info->links;
    if (after == NULL) {
        if (l == NULL)
            return NULL;
        return l->actor->header;
    }
    for (; l != NULL; l = l->next) {
        if (found)
            return l->actor->header;
        if (l->actor->header == after)
            found = 1;
    }
    return NULL;
}

// Whether the actor of `h` may take the corridor of `path`: not a disabled
// one; when an enemy holds it, only with courage of 90 or more; otherwise
// while fewer actors are in it than it holds (+0x19, at least 1).
// PON_TEST: args=0x40000000,0x4F000100 ret=bool seeds=192 stub=0x000961EC:{0|0x40100000} stub=0x000961CE:{0|1|2|3}
// PON_TEST: poke=0x40000000:{0|0x100|0} poke=0x40000018:{0|0x2000000|0x3000000} poke=0x4010005C:0x40200000
// PON_TEST: poke=0x4F00015C:0x40300000 poke=0x40300238:{0|0x5A|0x59|0x7F|0x80} stub=0x0009C2D5:{0|1}
PON_FUNC(0x00096238) bool AI_PathUsable(SX2AIPath* path, SX2AIHeader* h) {
    if (path->flags & 0x100)
        return false;
    SX2AIHeader* other = AI_PathNextHeader(g_gamePointers, path, NULL);
    if (other != NULL && h->brain->Hates_0009C2D5(other->brain))
        return (s8)h->brain->courageFlag >= 0x5A;
    s32 n = AI_PathActorCount(path);
    s32 room = path->m_19;
    if (room == 0)
        room++;
    return room > n;
}

// How many route nodes of all zones have flag 0x200.
// PON_TEST: ret=int seeds=128 poke=0x002EEC54:0x41000000 poke=0x4100013C:{0x41100000|0x41100000|0}
// PON_TEST: poke=0x4110004C:{0|1|2} poke=0x4110009C:0x40000000 poke=0x40000054:{0|1|3} poke=0x40000084:0x40100000
// PON_TEST: poke=0x40000144:{2|0} poke=0x40000174:0x40100000 poke=0x40100000:{0x200|0|0x300}
// PON_TEST: poke=0x4010003C:{0|0x200} poke=0x40100078:{0x200|0x201}
PON_FUNC(0x00096297) s32 AI_CountFlag200Nodes() {
    SX2AIWorld* w = SX2AI_World();
    if (w == NULL)
        return 0;
    s32 count = 0;
    SX2AIZone* z = w->zones;
    s32 n = w->zoneCount;
    if (n > 0) {
        do {
            s32 k = z->nodeCount;
            SX2AIRouteNode* node = z->nodes;
            if (k > 0) {
                do {
                    if ((node->flags >> 9) & 1)
                        count++;
                    node++;
                } while (--k);
            }
            z++;
        } while (--n);
    }
    return count;
}

// The next enabled node after `after` (the first one without it) with the
// flags of `mask` (all of them with `all`, else any), in one zone or (-1)
// all, inside `volume` if given; wraps round to the first match. NULL when
// nothing matches (or, without `after`, nothing does).
// PON_FIXTURE nxt: poke=0x002EEC54:0x41000000 poke=0x4100013C:0x41100000 poke=0x4110004C:{1|2}
// PON_FIXTURE nxt: poke=0x4110009C:0x40000000 poke=0x40000054:{3|2|0} poke=0x40000084:0x40100000
// PON_FIXTURE nxt: poke=0x40000144:{2|1} poke=0x40000174:0x40100078
// PON_FIXTURE nxt: poke=0x40100000:{0x10|0x110|0x30|0} poke=0x4010003C:{0x30|0x10|0x20} poke=0x40100078:{0x30|0x130|0x10}
// PON_FIXTURE nxt: poke=0x401000B4:{0x10|0x20} stub=0x000C2918:{1|0|1}
// PON_TEST: args={0|0x40100000|0x4010003C|0x40100078|0x401000B4},{0x10|0x30|0x20},{-1|-1|0|1},{0|0x40500000},{0|1|0x100}
// PON_TEST: ret=ptr seeds=256 use=nxt
PON_FUNC(0x000962E8) SX2AIRouteNode* AI_NextNode(SX2AIRouteNode* after, u32 mask, s32 zone, void* volume, bool all) {
    SX2AIRouteNode* first = NULL;
    SX2AIWorld* w = SX2AI_World();
    SX2AIZone* z = w->zones;
    s32 n = w->zoneCount;
    u8 take = after == NULL;
    if (zone != -1)
        z += zone;
    if (n > 0) {
        do {
            SX2AIRouteNode* node = z->nodes;
            for (s32 k = z->nodeCount; k > 0; k--, node++) {
                u32 f = node->flags;
                if (f & 0x100)
                    continue;
                if (all) {
                    if ((f & mask) != mask)
                        continue;
                } else if (!(mask & f)) {
                    continue;
                }
                if (volume != NULL && !AI_InVolume_000C2918(&node->pos, volume, 0.0f))
                    continue;
                if (take)
                    return node;
                if (node == after)
                    take = 1;
                if (first == NULL)
                    first = node;
            }
            if (zone != -1)
                break;
            z++;
        } while (--n > 0);
    }
    return after != NULL ? first : NULL;
}

// The first volume of all zones (flag 0x10000000, neither 0x200 nor 0x8000,
// not with both +0x68 and +0x6C set) that holds `p`.
// PON_TEST: args=float,float,float ret=ptr seeds=192 stub=0x000C2918:{0|1|0}
// PON_TEST: poke=0x002EEC54:0x41000000 poke=0x4100013C:0x41100000 poke=0x4110004C:{0|1|2} poke=0x4110009C:0x40000000
// PON_TEST: poke=0x40000034:{0|2|3} poke=0x4000006C:0x40100000 poke=0x40000124:{1|0} poke=0x4000015C:0x40100110
// PON_TEST: poke=0x40100030:{0x10000000|0x10000200|0|0x10008000} poke=0x40100068:{0|1} poke=0x4010006C:{0|1|0}
// PON_TEST: poke=0x401000B8:{0x10000000|0} poke=0x401000F0:{1|0} poke=0x401000F4:1
// PON_TEST: poke=0x40100140:{0x10000000|0x10000000|0}
PON_FUNC(0x000963B8) SX2AIVolume* AI_VolumeAt(Vec3 p) {
    SX2AIWorld* w = SX2AI_World();
    SX2AIZone* z = w->zones;
    for (s32 i = 0; i < w->zoneCount; i++, z++) {
        SX2AIVolume* v = z->volumes;
        for (s32 k = 0; k < z->volumeCount; k++, v++) {
            u32 f = v->flags;
            if (f & 0x8200)
                continue;
            if (v->m_68 != 0 && v->m_6C != 0)
                continue;
            if (!(f & 0x10000000))
                continue;
            if (AI_InVolume_000C2918(&p, v, 0.0f))
                return v;
        }
        w = SX2AI_World();
    }
    return NULL;
}

// Locates `p` on a node or a link of the zone's node group `g` (each node's
// links to nodes not tested yet; tested nodes keep mark bit 31).
// PON_TEST: args={0|0x40500000},0x40000000,0x40400000,0x40600000 ret=bool seeds=192
// PON_TEST: poke=0x4040000C:{0x10000|0x20000|0x30000} poke=0x40400010:0
// PON_TEST: poke=0x40000084:0x40100000 poke=0x40100018:{0x20000|0|0x10000} poke=0x40100038:0x40200000 poke=0x40200000:0x00020001
// PON_TEST: poke=0x40100054:{0x10000|0x20000} poke=0x40100074:0x40200010 poke=0x40200010:0x0001FFFF
// PON_TEST: poke=0x40100090:{0x10000|0} poke=0x401000B0:0x40200020 poke=0x40200020:0xFFFE
// PON_TEST: poke=0x40100000:{0|0x80000000} poke=0x4010003C:{0x80000000|0} poke=0x40100078:{0|0x80000000}
// PON_TEST: stub=0x00095B68:{0|0|0|1} stub=0x00095BC7:{0|0|1}
PON_FUNC(0x00096440) bool AI_RouteLocateInGroup(SX2AIRoutePos* pos, SX2AIZone* z, SX2AIZoneGroup* g, const Vec3* p) {
    SX2AIRouteNode* node = z->nodes + g->first;
    s32 n = g->count;
    if (n > 0) {
        do {
            if (AI_RouteOnNode(pos, node, p))
                return true;
            s32 links = node->linkCount;
            node->flags |= 0x80000000;
            s16* link = node->links;
            if (links > 0) {
                do {
                    SX2AIRouteNode* m = node + *link++;
                    if (!(m->flags & 0x80000000)) {
                        SX2AIRouteLink planes;
                        AI_RouteLinkSetup(node, m, &planes);
                        if (AI_RouteOnLink(pos, &planes, node, m, p))
                            return true;
                    }
                } while (--links > 0);
            }
            node++;
        } while (--n > 0);
    }
    return false;
}

void __thiscall AI_RoutePosAssign_000BBDE8(SX2AIRoutePos* to, const SX2AIRoutePos* from);   // another file: a 0x20-byte copy
PON_REF(0x000BBDE8, &AI_RoutePosAssign_000BBDE8);

// Keeps the three nodes nearest to `p` (by distance squared less the node's
// radius squared) in `best`, nearest first.
// PON_TEST: args=0x40000000,0x40100000,0x40200000 ret=void seeds=192
// PON_TEST: poke=0x4000001C:{0x42C80000|0x3F800000|0x7F7FFFFF} poke=0x4000003C:{0x447A0000|0x41200000|0x7F7FFFFF}
// PON_TEST: poke=0x4000005C:{0x461C4000|0x42C80000|0x7F7FFFFF} poke=0x40100004:{0|0x41200000} poke=0x40100008:0
// PON_TEST: poke=0x4010000C:{0x40A00000|0x41F00000} poke=0x40100010:{0x40000000|0x40A00000|0x7FC00000}
// PON_TEST: poke=0x40200000:{0|0x40400000} poke=0x40200004:{0|0x3F800000} poke=0x40200008:0
PON_FUNC(0x000964DF) void AI_KeepNearest(SX2AIRoutePos* best, SX2AIRouteNode* node, const Vec3* p) {
    f32 dz = p->z - node->pos.z;
    f32 dx = p->x - node->pos.x;
    f32 dy = p->y - node->pos.y;
    f32 d = dz * dz + dy * dy + dx * dx - node->radius * node->radius;
    if (best[0].dist > d) {
        AI_RoutePosAssign_000BBDE8(&best[2], &best[1]);
        AI_RoutePosAssign_000BBDE8(&best[1], &best[0]);
        best[0].b = NULL;
        best[0].a = node;
        best[0].dist = d;
        best[0].point = node->pos;
    } else if (best[1].dist > d) {
        AI_RoutePosAssign_000BBDE8(&best[2], &best[1]);
        best[1].b = NULL;
        best[1].a = node;
        best[1].dist = d;
        best[1].point = node->pos;
    } else if (best[2].dist > d) {
        best[2].b = NULL;
        best[2].a = node;
        best[2].dist = d;
        best[2].point = node->pos;
    }
}

void __thiscall AI_RouteRecordAssign_00086BC6(SX2AIRouteNode* to, const SX2AIRouteNode* from);   // AIHeader.cpp's AIRouteRecord::operator=
PON_REF(0x00086BC6, &AI_RouteRecordAssign_00086BC6);

// Gives the actor the route `list` (NULL-terminated nodes): a new
// "APathHdr" (0x24 bytes) holding copies of the nodes ("APNodes"); copies of
// nodes without flag 0x80 get flag 8 and point back at their node (+0x38).
// The actor steers for the first node and moves to the last.
// PON_FIXTURE setroute: poke=0x002EFB00:0x00046B8A stub=0x00046B8A:{0x40600000|0x40700000}
// PON_FIXTURE setroute: poke=0x40000000:{0x40100000|0x40100000|0} poke=0x40000004:{0x40200000|0} poke=0x40000008:0
// PON_FIXTURE setroute: poke=0x40100000:{0|0x80} poke=0x40100004:0x41200000 poke=0x40100008:0x41A00000 poke=0x4010000C:0x41F00000
// PON_FIXTURE setroute: poke=0x40200000:{0x80|0} poke=0x40200004:0x42200000 poke=0x40200008:0x42480000 poke=0x4020000C:0x42700000
// PON_FIXTURE setroute: poke=0x4F0003A4:{0|0x40800000} stub=0x00095EE1:0
// PON_TEST: args=0x4F000100,{1|7},0x40000000 ret=void seeds=128 use=setroute
PON_FUNC(0x000965E2) void AI_SetRoute(SX2AIHeader* h, s32 kind, SX2AIRouteNode** list) {
    if (list[0] == NULL)
        return;
    s32 n = 0;
    do
        n++;
    while (list[n] != NULL);
    if (n == 0)
        return;
    if (h->m_2A4 != NULL)
        h->m_2A4 = (SX2AIRoute*)AI_FreeRoute(h);
    SX2AIRoute* r = (SX2AIRoute*)g_pfnAlloc(0x24, "APathHdr");
    SX2AIRouteNode* nodes = (SX2AIRouteNode*)g_pfnAlloc(n * 0x3C, "APNodes");
    h->m_2A4 = r;
    h->m_214 = list[n - 1]->pos;
    h->m_28C = list[0]->pos;
    h->m_2AC = (SX2AIPath*)list[0];
    r->kind = kind;
    r->nodes = nodes;
    r->count = (u16)n;
    r->m_02 = 0;
    r->m_0C = 0;
    r->m_14 = 0.0f;
    r->m_10 = 0;
    for (s32 i = n; i > 0; i--, nodes++, list++) {
        AI_RouteRecordAssign_00086BC6(nodes, *list);
        if (!((*list)->flags & 0x80)) {
            nodes->flags |= 8;
            nodes->links = (s16*)*list;
        }
    }
}

// The next node from `node` (a route copy, flag 8: its original): with no
// link the node itself; with one link that link, unless the zone's edge
// forbids that direction (edge flags 2 forward / 4 back, `back` swaps them);
// otherwise a random link that is allowed and not full (node +0x19 actors
// already there). out[0] gets the node (NULL: none), out[1] is cleared;
// false when a single link is forbidden.
// PON_FIXTURE plan: poke=0x40100000:{0|8|0} poke=0x40100038:{0x40200000|0x40200000|0x40100000}
// PON_FIXTURE plan: poke=0x40100018:{0|0x10000|0x20000|0x30000} poke=0x40200000:{0x00030001|0xFFFF0001}
// PON_FIXTURE plan: poke=0x40200004:0x00000002 poke=0x40100054:{0|0x02000000|0x01000000} poke=0x40100090:{0|0x01000000}
// PON_FIXTURE plan: poke=0x401000CC:{0x01000000|0} poke=0x40100040:0x41200000 poke=0x4010007C:0x41A00000
// PON_FIXTURE plan: stub=0x00095F20:{0x40500000|0|0x40500000} out=0x00095F20:3@0:{0x40100000|0x4010003C|0x40100078|0}
// PON_FIXTURE plan: poke=0x40500000:{0|2|4|6} stub=0x0004BE19:f{0|0.5|0.99|0.3} stub=0x00096118:{0|1|2}
// PON_TEST: args=0x40000000,0x40100000,int,0x40400000,float,{0|1|0x100} ret=bool seeds=256 use=plan
PON_FUNC(0x000966E3) bool AI_PlanRoute(SX2AIZone* zone, SX2AIRouteNode* node, s32 unused3, SX2AIRouteNode** out, f32 unused5,
                                       bool back) {
    GamePointers* gp = g_gamePointers;
    SX2AIRouteNode* m = NULL;
    if (node->flags & 8)
        node = (SX2AIRouteNode*)node->links;
    u32 fwd = (u32)(back != 0) * 2 + 2;
    u32 rev = (u32)(back == 0) * 2 + 2;
    u16 count = node->linkCount;
    if (count == 0) {
        out[0] = node;
        out[1] = NULL;
        return true;
    }
    SX2AIRouteNode* ea;
    SX2AIRouteNode* eb;
    if (count == 1) {
        m = node + node->links[0];
        SX2AIRouteEdge* e = AI_FindEdge(zone, node, m, &ea, &eb);
        if (e != NULL) {
            if ((ea == node && !(fwd & e->flags)) || (ea == m && !(rev & e->flags))) {
                out[0] = NULL;
                return false;
            }
        }
        SX2AI_OPAQUE(m);
        out[0] = m;
        if (m == NULL)
            return false;
        out[1] = NULL;
        return true;
    }
    s32 tries = 0;
    s32 links = node->linkCount;
    s32 i = (s32)((x87)links * AI_RandomFloat_0004BE19(1.0f, 1));
    while (tries < links) {
        m = node + node->links[i];
        SX2AIRouteEdge* e = AI_FindEdge(zone, node, m, &ea, &eb);
        if (ea != NULL) {
            if (ea == node) {
                if (!(fwd & e->flags)) {
                    m = NULL;
                    goto next;
                }
            }
            if (ea == m && !(rev & e->flags))
                m = NULL;
        }
        if (m != NULL) {
            u8 room = m->m_19;
            if (room != 0 && AI_CountActorsAt(gp, (SX2AITeam*)zone, &m->pos) >= (s32)room)
                m = NULL;
        }
    next:
        links = node->linkCount;
        if (++i == links)
            i = 0;
        tries++;
        if (m != NULL)
            break;
    }
    out[0] = m;
    out[1] = NULL;
    return true;
}

PON_REF(0x0008544C, &SX2AIPath::AnySlotFacing_0008544C);
// .data 0x002D08B0-0x002D08B8: AI_FindPath's weights for mode 2 (reach of the
// aim point, nearness, facing); mode 1/3 uses 0.4 / 0.53 / 0.1.
PON_DATA(0x002D08B0) f32 g_aiPathWeightAim = 0.55f;
PON_DATA(0x002D08B4) f32 g_aiPathWeightNear = 0.5f;
PON_DATA(0x002D08B8) f32 g_aiPathWeightFacing = -0.1f;

// The best path object (corridor) of the zone for the actor of `h` at
// `from`, aiming at `aim` (mode 4: at its target): usable, accepted by the
// brain (when it has a move target), out of engagement range of the aim and
// (while it may throw) out of the grenade's reach, with room (mode 3: or held
// by an enemy; else only its own), a radius, not the previous one, facing the
// aim (modes other than 2, and 4 with a target). Mode 0 / 4 take the nearest
// (height above 60 counts more; mode 4 within `radius`), modes 1 / 3 and 2
// score aim reach, nearness, facing, height and the path's penalty (1 / 3:
// highest, 2: lowest). The scores of the previous path decide when nothing
// else is found (only if a callee changes +0x2C4 meanwhile: the previous path
// is skipped before it is scored).
// PON_FIXTURE fpath: poke=0x40000054:{0|1|1|1|3|3} poke=0x40000084:0x40100000
// PON_FIXTURE fpath: poke=0x40100000:{0|0|0x100} poke=0x40100004:0x41200000 poke=0x40100008:{0|0x42C80000}
// PON_FIXTURE fpath: poke=0x4010000C:0x42480000 poke=0x40100010:{0x41200000|0x41200000|0} poke=0x40100018:{0|0x2000000}
// PON_FIXTURE fpath: poke=0x40100038:{0x40200000|0x40200000|0} poke=0x4010003C:{0|0} poke=0x40100040:0x43480000
// PON_FIXTURE fpath: poke=0x40100044:{0x40A00000|0x43960000} poke=0x40100048:0xC2C80000 poke=0x4010004C:{0x40A00000|0}
// PON_FIXTURE fpath: poke=0x40100054:{0|0x1000000} poke=0x40100074:{0x40210100|0} poke=0x40100078:{0|0x100}
// PON_FIXTURE fpath: poke=0x4010007C:{0xC1200000|0} poke=0x40100080:{0x41F00000|0xC2F00000|0x42200000} poke=0x40100084:{0x41200000|0x42B40000}
// PON_FIXTURE fpath: poke=0x40100088:0x41A00000 poke=0x40100090:{0|0x3000000} poke=0x401000B0:0x40210200
// PON_FIXTURE fpath: poke=0x402101CC:{5|-3} poke=0x402101C8:0 poke=0x402102CC:{-4|8} poke=0x402102C8:0
// PON_FIXTURE fpath: poke=0x402000CC:{0|3|-2}
// PON_FIXTURE fpath: poke=0x4F0002B4:{0|0x40700000} poke=0x407000CC:0x42C80000 poke=0x407000D0:0 poke=0x407000D4:0x41200000
// PON_FIXTURE fpath: poke=0x4F00015C:0x40400000 poke=0x404006D8:{0|0x10000} poke=0x40400008:{0|0x200000}
// PON_FIXTURE fpath: poke=0x4F000410:{0|0x40500000} poke=0x40500144:0x40600000 poke=0x4060002C:3
// PON_FIXTURE fpath: poke=0x4F0003C8:{0|0x40100000|0x4010003C} poke=0x4F0003C4:{0|0x40100000|0x40100078}
// PON_FIXTURE fpath: out=0x00112E0F:*0x4F0003C4:{0|0x40100000|0x4010003C|0x40100078|0x40100000}
// PON_FIXTURE fpath: stub=0x00098C7F:{0|1|1} stub=0x00017DC0:f{100|1e4|1e6|90000} stub=0x00084630:f{10|200|50}
// PON_FIXTURE fpath: stub=0x00049A37:f{100|300} execute=0x000961CE stub=0x000961EC:0x40300000
// PON_FIXTURE fpath: poke=0x402000C8:{0|0x40210000|0x40210000} poke=0x4021000C:{0|0x40210020} poke=0x4021002C:0
// PON_FIXTURE fpath: poke=0x4030005C:0x40800000 stub=0x0009C2D5:{0|1} stub=0x0008544C:{0|1|1}
// PON_FIXTURE fpath: execute=0x001F91A8 stub=0x00112E0F:f{0|10|30|60|14.5|nan}
// /GL: the original keeps the room (EDX) across AI_PathActorCount, which therefore runs.
// PON_TEST: args=0x4F000100,{0x40000000|0x40000000|0},{0|0x41200000},{0x42200000|0|0xC2C80000},{0|0x42480000},{0x43480000|0xC3480000},{0|0x42C80000},{0x43480000|0},{0|1|2|3|4|5|1|2|1|3|2},{0x42C80000|0x461C4000},2
// PON_TEST: ret=ptr seeds=2048 use=fpath
PON_FUNC(0x0009686F) SX2AIPath* AI_FindPath(SX2AIHeader* h, SX2AIZone* team, Vec3 from, Vec3 aim, s32 mode, f32 radius,
                                           s32 unused) {
    SX2AIPath* result = NULL;
    f32 best = 2.73e37f;
    s32 kind = mode;
    if (mode == 3)
        kind = 1;
    if (mode == 4)
        kind = 0;
    if (kind == 1)
        best = 0.001f;
    if (team == NULL)
        return NULL;
    Vec3 d;
    d.x = aim.x - from.x;
    d.y = aim.y - from.y;
    d.z = aim.z - from.z;
    if (mode == 4 && h->m_1B4 != NULL) {
        SX2AIActor* t = h->m_1B4;
        d.y = t->pos.y - from.y;
        d.z = t->pos.z - from.z;
        d.x = t->pos.x - from.x;
    }
    f32 len = (f32)sqrt((f64)((x87)d.z * (x87)d.z + (x87)d.y * (x87)d.y + (x87)d.x * (x87)d.x));
    s32 n = team->nodeCount;
    SX2AIPath* node = (SX2AIPath*)team->nodes;
    f32 k = 1.0f / len;
    Vec3 dir;
    dir.x = k * d.x;
    dir.y = k * d.y;
    dir.z = k * d.z;
    f32 lastScore = 2.73e37f;
    if (n <= 0)
        return result;
    do {
        if (node->flags & 0x100)
            goto next;
        if (node->info == NULL)
            goto next;
        if (h->brain->m_6DA != 0 && !h->brain->Accepts_00098C7F(&node->pos, 4, 0.0f))
            goto next;
        if (mode == 4 && Vec3_DistanceSq_00017DC0(&from, &node->pos) > (x87)radius * (x87)radius)
            goto next;
        {
            f32 er = (f32)h->EngageRange_00084630();
            if ((x87)er * (x87)er > Vec3_DistanceSq_00017DC0(&aim, &node->pos))
                goto next;
        }
        if ((h->brain->flags & 0x200000) && h->m_310 != NULL) {
            f32 g = (f32)(Grenade_GetStat14_00049A37(h->m_310->typeInfo->m_2C) + (x87)100.0f);
            if ((x87)g * (x87)g > Vec3_DistanceSq_00017DC0(&h->m_310->pos, &node->pos))
                goto next;
        }
        {
            s32 room = node->m_19;
            if (room == 0)
                room++;
            if (AI_PathActorCount(node) >= room) {
                if (mode == 3) {
                    if (!h->brain->Hates_0009C2D5(AI_PathNextHeader(g_gamePointers, node, NULL)->brain))
                        goto next;
                } else if (h->path != node) {
                    goto next;
                }
            }
        }
        if (node->radius == 0.0f)
            goto next;
        if (node == h->m_2C4)
            goto next;
        if (mode != 2 && !(mode == 4 && h->m_1B4 == NULL) && !node->AnySlotFacing_0008544C(&dir))
            goto next;
        {
            f32 dy = node->pos.y - from.y;
            f32 dz = node->pos.z - from.z;
            f32 dx = node->pos.x - from.x;
            f32 dsq = dz * dz + dy * dy + dx * dx;
            if (kind == 0) {
                f32 ady = (f32)fabs((f64)dy);
                if (ady > 60.0f) {
                    x87 s = (x87)sqrt((f64)dsq) + (x87)ady * (x87)0.4f;
                    dsq = (f32)(s * s);
                }
                if (!(best > dsq))
                    goto next;
                best = dsq;
            } else if (kind == 1 || kind == 2) {
                f32 dist = (f32)sqrt((f64)dsq);
                f32 kk = 1.0f / dist;
                Vec3 dn;
                dn.x = kk * dx;
                dn.y = kk * dy;
                dn.z = kk * dz;
                x87 ex = (x87)aim.x - (x87)node->pos.x;
                x87 ey = (x87)aim.y - (x87)node->pos.y;
                f32 eyf = (f32)ey;
                x87 ez = (x87)aim.z - (x87)node->pos.z;
                f32 reach = (f32)sqrt((f64)(ez * ez + ey * ey + ex * ex));
                f32 ang = (f32)Vec3_AngleDegrees(&dn, &dir);
                f32 height = (f32)(fabs((f64)eyf) * (x87)0.12f);
                f32 facing;
                if (15.0f > ang)
                    facing = 100.0f;
                else
                    facing = 100.0f - ang * 2.0f;
                f32 nearness = 100.0f - k * dist * 100.0f;
                f32 aimed = 100.0f - k * reach * 100.0f;
                f32 w0, w1, w2;
                if (kind == 1) {
                    w2 = 0.1f;
                    w1 = 0.53f;
                    w0 = 0.4f;
                } else {
                    w2 = g_aiPathWeightFacing;
                    w1 = g_aiPathWeightNear;
                    w0 = g_aiPathWeightAim;
                }
                f32 score = w0 * aimed + w1 * nearness + w2 * facing;
                f32 penalty = (f32)node->info->m_CC * 10.0f;
                if (kind == 1) {
                    score = score - height + penalty;
                    if (node == h->m_2C4) {
                        lastScore = score;
                        goto next;
                    }
                    if (!(score > best))
                        goto next;
                } else {
                    score = score + height - penalty;
                    if (node == h->m_2C4)
                        lastScore = score;
                    if (!(best > score))
                        goto next;
                }
                best = score;
            } else {
                goto next;
            }
            result = node;
        }
    next:
        node = (SX2AIPath*)((u8*)node + 0x3C);
    } while (--n);
    if (result == NULL && lastScore != 2.73e37f && h->m_2C4 != NULL &&
        h->brain->Accepts_00098C7F(&h->m_2C4->pos, 4, 0.0f)) {
        if (kind == 1 ? lastScore > 0.1f : 150.0f > lastScore)
            result = h->m_2C4;
    }
    return result;
}

// The nearest node of group `g` (nodes from `nodes`) to `p` that has room
// for another actor (node +0x19, counted at its point) and a radius, nearer
// than `best`; with an `id` the last node of that id (+0x1C) instead (best 0).
// *out gets the node; returns the new best distance squared.
// PON_TEST: args=0x40000000,0x40100000,0x40200000,0x40300000,0x40400000,{0|0|5|7},{0x4CBEBC20|0x447A0000|0x42C80000}
// PON_TEST: ret=float seeds=192 stub=0x00096118:{0|1|2|3} poke=0x4010000C:{0x10000|0x20000|0x30000}
// PON_TEST: poke=0x40200004:{0|0x41200000} poke=0x40200008:{0|0x40A00000} poke=0x4020000C:0x41200000
// PON_TEST: poke=0x40200010:{0x40000000|0} poke=0x40200018:{0|0x200|0x100} poke=0x4020001C:{5|7}
// PON_TEST: poke=0x40200040:{0x41F00000|0} poke=0x40200044:0 poke=0x40200048:{0x40A00000|0x42C80000}
// PON_TEST: poke=0x4020004C:{0x40000000|0x41200000} poke=0x40200054:{0|0x100} poke=0x40200058:{7|5}
// PON_TEST: poke=0x4020007C:{0xC1200000|0x40000000} poke=0x40200080:0 poke=0x40200084:0x40400000
// PON_TEST: poke=0x40200088:{0|0x40000000} poke=0x40200090:{0x200|0} poke=0x40200094:{5|5|0}
// PON_TEST: poke=0x40400000:{0|0x40400000} poke=0x40400004:{0|0x3F800000} poke=0x40400008:{0x40A00000|0x41200000}
PON_FUNC(0x00096E11) f32 AI_NearestFreeNode(SX2AIZone* team, SX2AIZoneGroup* g, SX2AIRouteNode* node, SX2AIRouteNode** out,
                                            const Vec3* p, u32 id, f32 best) {
    s32 n = g->count;
    if (n > 0) {
        do {
            f32 dy = p->y - node->pos.y;
            f32 dz = p->z - node->pos.z;
            u8 room = node->m_19;
            f32 dx = p->x - node->pos.x;
            f32 d = dz * dz + dy * dy + dx * dx;
            if (room != 0 && AI_CountActorsAt(g_gamePointers, (SX2AITeam*)team, &node->pos) >= (s32)room)
                goto next;
            if (id != 0) {
                if (node->m_1C != id)
                    goto next;
                best = 0.0f;
            } else {
                if (!(best > d))
                    goto next;
                if (node->radius == 0.0f)
                    goto next;
                best = d;
            }
            *out = node;
        next:
            node++;
        } while (--n);
    }
    return best;
}

// Depth-first search of the portals from `zone` towards zone `goal` (at most
// `maxDepth` zones, shorter than *bestLen): path[] collects the zone ids;
// when a portal of this zone leads to the goal, out[] gets the path and the
// goal, *bestLen its length, and true is returned (deeper finds update out[]
// but are not reported). `prev` is the zone come from.
// PON_TEST: args=0x41100000,0x40000000,{3|5|9},0x40400000,0x40500000,{0|1|3},{2|4},0x40600000,{-1|7|2}
// PON_TEST: ret=bool seeds=256 poke=0x40600000:{100000000|2|1} poke=0x40000004:{7|0x10007}
// PON_TEST: poke=0x40000048:{0|1|3} poke=0x40000074:0x40100000 poke=0x40100000:{3|2|-1|7}
// PON_TEST: poke=0x4010009C:{2|5|3|-1} poke=0x40100138:{9|3|0x10003} poke=0x4110009C:0x40700000
// PON_TEST: stub=0x0009606C:{0|0x40200000|0x40200000} poke=0x40400000:{0x00010002|0}
// The recursion runs: zones 2, 3, 5, 7 and 9 of the world (0x40700000) have at most one portal.
// PON_TEST: poke=0x407001E4:{2|0x10002} poke=0x40700228:{0|1} poke=0x40700254:0x40110000 poke=0x40110000:{3|9}
// PON_TEST: poke=0x407002D4:3 poke=0x40700318:{1|0} poke=0x40700344:0x40120000 poke=0x40120000:{2|9|-1}
// PON_TEST: poke=0x407004B4:5 poke=0x407004F8:{0|1} poke=0x40700524:0x40130000 poke=0x40130000:{3|9}
// PON_TEST: poke=0x40700694:7 poke=0x407006D8:{1|0} poke=0x40700704:0x40140000 poke=0x40140000:{9|5}
// PON_TEST: poke=0x40700874:9 poke=0x407008B8:0
PON_FUNC(0x00096ED4) bool AI_ZonePath(SX2AIWorld* world, SX2AIZone* zone, s16 goal, s16* path, s16* out, s32 depth,
                                      s32 maxDepth, s32* bestLen, s16 prev) {
    if (depth >= *bestLen)
        return false;
    SX2AIPortal* portal = zone->portals;
    path[depth] = zone->id;
    depth++;
    for (s32 n = zone->portalCount; n > 0; n--, portal++) {
        s32 other = portal->zone;
        if ((s32)prev == other || other == -1)
            continue;
        if (AI_NearestNodeWithId(zone, (u16)other, 0, NULL) == NULL)
            continue;
        if (other == (s32)goal) {
            for (s32 i = 0; i < depth; i++)
                out[i] = path[i];
            out[depth] = (s16)portal->zone;
            *bestLen = depth;
            return true;
        }
        if (depth == maxDepth)
            continue;
        AI_ZonePath(world, &world->zones[other], goal, path, out, depth, maxDepth, bestLen, zone->id);
    }
    return false;
}

// Places `pos` on its node or link if `p` is still there, else on a node or
// link of the zone's groups matching `mask` (not 0x20); false (and no node)
// when `p` is on none.
// PON_TEST: args=0x40000000,0x40100000,0x40200000,{1|3|0x10} ret=bool seeds=192
// PON_TEST: poke=0x40000004:{0|0x40300000|0x40300000} poke=0x40000008:{0|0x40300100}
// PON_TEST: stub=0x00095B68:{0|1} stub=0x00095BC7:{0|1} stub=0x00096440:{0|0|1}
// PON_TEST: poke=0x40100050:{0|1|2|-1} poke=0x40100080:0x40400000 poke=0x40100084:0x40500000
// PON_TEST: poke=0x40400000:{1|0x21|2|0} poke=0x4040000C:{0x20000|0} poke=0x40400010:{0x10000|0}
// PON_TEST: poke=0x40400018:{3|1} poke=0x40400024:{0x10000|0x30000} poke=0x40400028:0
PON_FUNC(0x00096FB7) bool AI_RouteLocate(SX2AIRoutePos* pos, SX2AIZone* zone, const Vec3* p, u32 mask) {
    if (pos->a != NULL) {
        bool ok;
        if (pos->b == NULL) {
            ok = AI_RouteOnNode(pos, pos->a, p);
        } else {
            SX2AIRouteLink planes;
            AI_RouteLinkSetup(pos->a, pos->b, &planes);
            ok = AI_RouteOnLink(pos, &planes, pos->a, pos->b, p);
        }
        if (ok)
            return true;
    }
    s32 n = zone->groupCount;
    if (n != 0) {
        SX2AIZoneGroup* g = zone->groups;
        if (n > 0) {
            do {
                u32 f = g->flags;
                if ((mask & f) && !(f & 0x20)) {
                    SX2AIRouteNode* node = zone->nodes + g->first;
                    bool found = AI_RouteLocateInGroup(pos, zone, g, p);
                    for (s32 i = 0; i < g->count; i++, node++)
                        node->flags &= 0x7FFFFFFF;
                    if (found)
                        return true;
                }
                g++;
            } while (--n > 0);
        }
    }
    pos->a = NULL;
    return false;
}

// Visits `n` and every node reachable from it (marking them, bit 31),
// keeping the three nearest to `p` in best[].
// PON_TEST: args=0x40000000,0x40100000,0x40200000,int ret=void seeds=128 use=bfs
// PON_TEST: poke=0x40100000:{0|0x80000000} poke=0x4010003C:{0|0x80000000}
PON_FUNC(0x0009707F) void AI_RouteGatherNearest(SX2AIRoutePos* best, SX2AIRouteNode* n, const Vec3* p, s32 unused) {
    n->flags |= 0x80000000;
    AI_KeepNearest(best, n, p);
    s32 count = n->linkCount;
    s16* links = n->links;
    if (count > 0) {
        do {
            SX2AIRouteNode* m = n + *links++;
            if (!(m->flags & 0x80000000))
                AI_RouteGatherNearest(best, m, p, unused);
        } while (--count);
    }
}

// The nearest free node to `p` in the zone's groups of kind `mask` (not
// 0x23; with a group id only that group, else groups with an id only when
// flagged 0x80, and 0x10 groups only with a node id); *outGroup (if given)
// the group of the nearest. Without outGroup each group restarts from 1e8,
// so the last group with a node decides (as in the original).
// PON_TEST: args={0x40000000|0x40000000|0},0x40300000,{1|3},{0|0|5},{0|7},{0x40500000|0} ret=ptr seeds=256
// PON_TEST: poke=0x40000050:{0|1|3} poke=0x40000080:0x40100000 poke=0x40000084:0x40200000
// PON_TEST: poke=0x40100000:{0|0x10|0x80|0x2|0x90} poke=0x40100004:{1|2|3} poke=0x40100014:{0|0x50000}
// PON_TEST: poke=0x40100018:{0x80|0|0x10} poke=0x4010001C:{1|2} poke=0x4010002C:{0x50000|0}
// PON_TEST: poke=0x40100030:{0|0x21} poke=0x40100034:3 poke=0x40100044:0x70000
// PON_TEST: stub=0x00096E11:f{100|1e8|1e9|0|50.5} out=0x00096E11:3@0:{0x40200000|0x4020003C|0}
PON_FUNC(0x000970D9) SX2AIRouteNode* AI_NearestNodeInZone(SX2AIZone* zone, const Vec3* p, u32 mask, u32 groupId, u32 nodeId,
                                                         SX2AIZoneGroup** outGroup) {
    SX2AIRouteNode* result = NULL;
    f32 best = 1e8f;
    if (zone == NULL)
        return NULL;
    s32 n = zone->groupCount;
    SX2AIZoneGroup* g = zone->groups;
    if (n > 0) {
        do {
            if (!(g->mask & mask))
                goto next;
            {
                u32 f = g->flags;
                if (f & 0x23)
                    goto next;
                if (groupId != 0 || (f & 0x80)) {
                    if (groupId != g->id)
                        goto next;
                    if (groupId != 0)
                        goto score;
                }
                if (nodeId == 0 && (f & 0x10))
                    goto next;
            }
        score:
            {
                f32 d = AI_NearestFreeNode(zone, g, zone->nodes + g->first, &result, p, nodeId, best);
                if (outGroup != NULL && best > d) {
                    best = d;
                    *outGroup = g;
                }
            }
        next:
            g++;
        } while (--n);
    }
    return result;
}

// The zones from `from`'s zone to `to`'s (AI_ZonePath, up to `maxDepth`):
// out[] gets the zone ids, ended by -1 (only -1 and false when there is no way).
// PON_TEST: args=0x40000000,0x40100000,0x40200000,0x40300000,{4|2} ret=bool seeds=128
// PON_TEST: poke=0x002EEC54:0x41000000 poke=0x4100013C:0x41100000 poke=0x40000000:0x40400000
// PON_TEST: poke=0x40100000:0x40500000 poke=0x40500004:{3|0x10005} stub=0x00096ED4:{0|1}
// PON_TEST: out=0x00096ED4:7@0:{100000000|1|3|100000000}
PON_FUNC(0x00097198) bool AI_ZoneRoute(SX2AIZone** from, SX2AIZone** to, s16* path, s16* out, s32 maxDepth) {
    s32 bestLen = 100000000;
    AI_ZonePath(SX2AI_World(), *from, (s16)(*to)->id, path, out, 0, maxDepth, &bestLen, -1);
    if (bestLen != 100000000) {
        out[bestLen + 1] = -1;
        return true;
    }
    out[0] = -1;
    return false;
}

// The node list from `from` to `to` (places on the network, each in a zone):
// across zones (AI_ZoneRoute, up to 4) it joins, zone by zone, the nodes at
// the portals (the node of the next zone's id nearest to the last place, then
// the one nearest to `toPt`) with routes inside each zone; inside one zone
// the breadth-first route from from->a to `to`, dropping a first node `from`
// already lies on or past (on its link to the next one), and a last node when
// `toPt` lies on the link from the node before it. Returns the end of the
// list (NULL when there is no way); out[] stays empty when `fromPt` already
// lies on `to`'s link.
// PON_FIXTURE build: poke=0x002EEC54:0x41000000 poke=0x4100013C:0x41100000 poke=0x4110009C:0x41200000
// PON_FIXTURE build: poke=0x40000000:{0x41200000|0x41200000|0x412000F0} poke=0x40000004:{0x40500000|0x40500000}
// PON_FIXTURE build: poke=0x40000008:{0|0x4050003C|0} poke=0x40000018:{0x3F800000|0x3E800000}
// PON_FIXTURE build: poke=0x4000001C:{0x4CBEBC20|0x41200000}
// PON_FIXTURE build: poke=0x40100000:0x41200000 poke=0x40100004:{0x40500078|0x4050003C} poke=0x40100008:{0|0x40500000}
// PON_FIXTURE build: poke=0x41200050:{1|0|2} poke=0x41200140:1
// PON_FIXTURE build: stub=0x00097198:{0|1} out=0x00097198:3@0:{0xFFFF0001|0xFFFF|0x00020001|0xFFFF0000}
// PON_FIXTURE build: out=0x00097198:3@4:{0xFFFF|0x0003FFFF|0xFFFF}
// PON_FIXTURE build: stub=0x0009606C:{0x40500000|0x4050003C|0} stub=0x000971F6:{0x40600008|0|0x40600004}
// PON_FIXTURE build: stub=0x00095BC7:{0|0|1} stub=0x00095A57:{0x40600008|0x40600004|0x4060000C|0}
// PON_FIXTURE build: poke=0x40600000:{0x40500078|0x40500000} poke=0x40600004:{0x4050003C|0x40500078}
// PON_FIXTURE build: stub=0x00095B68:{0|1} stub=0x00095A30:{0x40600004|0x40600000}
// PON_FIXTURE build: poke=0x40500010:{0x41200000|0} poke=0x4050004C:0x40A00000 poke=0x40500088:0x40000000
// PON_FIXTURE build: deref=0x000971F6:2:12 deref=0x000971F6:3:12 deref=0x00095D10:1@4:16
// The place before a zone's portal only has a link (b) when a callee writes one into it: the search's goal.
// PON_FIXTURE build: out=0x00095A57:1@8:{0|0x4050003C|0x4050003C} out=0x00095A57:1@0x18:{0x3F800000|0x3E800000|0}
// PON_TEST: args=0x40200000,{0x40300000|0},0x40000000,0x40100000,0x40600000 ret=ptr seeds=256 use=build
PON_FUNC(0x000971F6) SX2AIRouteNode** AI_BuildRoute(const Vec3* fromPt, const Vec3* toPt, SX2AIRoutePos* from,
                                                    SX2AIRoutePos* to, SX2AIRouteNode** out) {
    SX2AIRouteLink planes;
    if (from->zone != to->zone) {
        SX2AIWorld* world = SX2AI_World();
        s16 path[10];
        s16 zones[10];
        AI_ZoneRoute(&from->zone, &to->zone, path, zones, 4);
        SX2AIRoutePos posA;
        SX2AIRoutePos posB;
        s32 i = 0;
        posB.b = NULL;
        posA.b = NULL;
        if (zones[0] == -1)
            return out;
        SX2AIRoutePos* last = NULL;
        do {
            SX2AIZone* zone = &world->zones[zones[i]];
            SX2AIRoutePos* cur;
            if (i == 0) {
                cur = from;
            } else {
                SX2AIRouteNode* at = last->b;
                if (at == NULL || !(last->t > 0.5f))
                    at = last->a;
                SX2AIRouteNode* n = AI_NearestNodeWithId(zone, (u16)zones[i - 1], 0, &at->pos);
                if (n == NULL)
                    return NULL;
                posA.zone = zone;
                posA.a = n;
                cur = &posA;
            }
            SX2AIRoutePos* next;
            if (zones[i + 1] == -1) {
                next = to;
            } else {
                SX2AIRouteNode* n = AI_NearestNodeWithId(zone, (u16)zones[i + 1], 0, toPt);
                if (n == NULL)
                    return NULL;
                posB.zone = zone;
                posB.a = n;
                next = &posB;
            }
            last = next;
            out = AI_BuildRoute(fromPt, toPt, cur, next, out);
            if (out == NULL)
                return NULL;
            i++;
        } while (zones[i] != -1);
        return out;
    }
    if (from->zone->groupCount == 0)
        return out;
    SX2AIRouteNode* start = from->a;
    SX2AIRouteNode** list = out;
    if (to->b != NULL) {
        AI_RouteLinkSetup(to->a, to->b, &planes);
        if (AI_RouteOnLink(NULL, &planes, to->a, to->b, fromPt))
            return out;
    }
    SX2AIRouteNode** end = AI_RouteSearch(start, to, out);
    if (end == NULL)
        return NULL;
    *end = NULL;
    SX2AIRouteNode** second = list + 1;
    if (end == second && from->b == NULL)
        return list;
    SX2AIRouteNode* b = from->b;
    if (b != NULL) {
        if (end != second && b == list[1])
            goto drop;
    }
    if (b == NULL && from->a == list[0] && from->dist == 1e8f) {
    drop:
        end = (SX2AIRouteNode**)AI_EraseEntry((void**)list, (void**)end);
    }
    if (end != list && AI_RouteOnNode(NULL, list[0], fromPt))
        goto dropFirst;
    if (end >= list + 2) {
        AI_RouteLinkSetup(list[0], list[1], &planes);
        if (AI_RouteOnLink(NULL, &planes, list[0], list[1], fromPt)) {
        dropFirst:
            end = (SX2AIRouteNode**)AI_EraseEntry((void**)list, (void**)end);
        }
    }
    if (end != second || toPt == NULL)
        return end;
    {
        SX2AIRouteNode goal;
        goal.pos = *toPt;
        goal.radius = list[0]->radius;
        AI_RouteLinkSetup(list[0], &goal, &planes);
        if (AI_RouteOnLink(NULL, &planes, list[0], &goal, fromPt))
            end = (SX2AIRouteNode**)AI_EraseEntry((void**)list, (void**)end);
    }
    return end;
}

// Puts best[] (three places, nearest first) on the nodes of the zone's
// groups matching `mask` (not 0x20) nearest to `p`; false when none was found.
// PON_TEST: args=0x40000000,0x40100000,0x40200000,{3|0},{1|3} ret=bool seeds=128 stub=0x0009707F:0
// PON_TEST: poke=0x40100050:{0|1|2|-1} poke=0x40100080:0x40400000 poke=0x40100084:0x40500000
// PON_TEST: poke=0x40400000:{1|0x21|2} poke=0x4040000C:{0x20000|0} poke=0x40400010:{0x10000|0}
// PON_TEST: poke=0x40400018:{3|1} poke=0x40400024:{0x10000|0x30000} poke=0x40400028:0
// PON_TEST: out=0x0009707F:0@0x1C:{0x4CBEBC20|0x41200000} poke=0x4000001C:{0x4CBEBC20|0x42C80000|0x7FC00000}
PON_FUNC(0x000974A9) bool AI_RouteFindNearest(SX2AIRoutePos* best, SX2AIZone* zone, const Vec3* p, s32 a4, u32 mask) {
    best->zone = zone;
    s32 n = zone->groupCount;
    if (n != 0) {
        SX2AIZoneGroup* g = zone->groups;
        if (n > 0) {
            do {
                u32 f = g->flags;
                if ((mask & f) && !(f & 0x20)) {
                    SX2AIRouteNode* node = zone->nodes + g->first;
                    AI_RouteGatherNearest(best, node, p, a4);
                    for (s32 i = 0; i < g->count; i++, node++)
                        node->flags &= 0x7FFFFFFF;
                }
                g++;
            } while (--n);
        }
    }
    return !(best->dist == 1e8f);
}

// A route inside `zone` from fromNode to toNode (starting at `fromPt`) into
// out[], ended by NULL; false when there is none or it is empty.
// PON_TEST: args=0x40000000,0x40100000,0x40200000,{0x40300000|0},0x40400000 ret=bool seeds=96
// PON_TEST: stub=0x000971F6:{0|0x40400000|0x40400008} deref=0x000971F6:2:12 deref=0x000971F6:3:12
PON_FUNC(0x00097533) bool AI_RouteBetween(SX2AIZone* zone, const Vec3* fromPt, SX2AIRouteNode* fromNode,
                                          SX2AIRouteNode* toNode, SX2AIRouteNode** out) {
    if (toNode == NULL)
        return false;
    SX2AIRoutePos a;
    memset(&a, 0, 0x20);
    SX2AIRoutePos b;
    memset(&b, 0, 0x20);
    a.zone = zone;
    b.zone = zone;
    b.a = toNode;
    a.a = fromNode;
    SX2AIRouteNode** end = AI_BuildRoute(fromPt, NULL, &a, &b, out);
    if (end == NULL || out == end)
        return false;
    *end = NULL;
    return true;
}

// .bss: the goal point as a route node (bit 7 set: a point, not a real node).
PON_DATA(0x002FBE4C) SX2AIRouteNode g_aiRouteGoal;
PON_DATA(0x002FBE88) u32 g_aiRouteGoalInit;        // set by the first AI_FindRoute

// A route from `fromPt` (in fromZone) to `toPt` (in toZone) for nodes of kind
// `mask`: each end located on the network (else the nearest nodes), the
// route built, and the goal point appended (g_aiRouteGoal, with the radius
// of the node it lies at); out[] ends with NULL.
// PON_TEST: args=0x40000000,0x40100000,0x40200000,0x40300000,0x40400000,{1|3} ret=bool seeds=256
// PON_TEST: poke=0x40000050:{1|0|2} poke=0x40200050:{1|1|0} stub=0x00096FB7:{0|1|1} stub=0x000974A9:{0|1}
// PON_TEST: out=0x00096FB7:0@4:{0x40500000|0x4050003C} out=0x000974A9:0@4:{0x40500000|0x40500078}
// PON_TEST: poke=0x40500010:{0x41200000|0} poke=0x4050004C:0x40A00000 poke=0x40500088:0x42C80000
// PON_TEST: stub=0x000971F6:{0|0x40400004|0x40400000|0x40400008} poke=0x002FBE88:{0|1|3}
// PON_TEST: poke=0x40300000:0x41200000 poke=0x40300004:{0|0x3F800000} poke=0x40300008:0x42C80000
// PON_TEST: deref=0x000971F6:2:0x60 deref=0x000971F6:3:0x60
PON_FUNC(0x0009759A) bool AI_FindRoute(SX2AIZone* fromZone, const Vec3* fromPt, SX2AIZone* toZone, const Vec3* toPt,
                                       SX2AIRouteNode** out, u32 mask) {
    if (fromZone->groupCount == 0 || toZone->groupCount == 0)
        return false;
    SX2AIRoutePos from[3];
    memset(from, 0, 0x60);
    SX2AIRoutePos to[3];
    memset(to, 0, 0x60);
    from[0].zone = fromZone;
    to[0].zone = toZone;
    to[2].dist = 1e8f;
    to[1].dist = 1e8f;
    to[0].dist = 1e8f;
    from[2].dist = 1e8f;
    from[1].dist = 1e8f;
    from[0].dist = 1e8f;
    if (!AI_RouteLocate(from, fromZone, fromPt, mask) && !AI_RouteFindNearest(from, fromZone, fromPt, 3, mask))
        return false;
    if (!AI_RouteLocate(to, toZone, toPt, mask) && !AI_RouteFindNearest(to, toZone, toPt, 3, mask))
        return false;
    SX2AIRouteNode** end = AI_BuildRoute(fromPt, toPt, from, to, out);
    if (end == NULL)
        return false;
    if (!(g_aiRouteGoalInit & 1))
        g_aiRouteGoalInit |= 1;
    memset(&g_aiRouteGoal, 0, 0x3C);
    g_aiRouteGoal.flags |= 0x80;
    g_aiRouteGoal.pos.x = toPt->x;
    g_aiRouteGoal.pos.y = toPt->y;
    g_aiRouteGoal.pos.z = toPt->z;
    g_aiRouteGoal.radius = to[0].a->radius;
    *end = &g_aiRouteGoal;
    end++;
    SX2AI_OPAQUE(end);
    if (end == NULL || out == end)
        return false;
    *end = NULL;
    return true;
}

// A route to `node`: a node with flag 2 leads on to the first node with
// flag 4 behind it (the route inside the zone, its first copy flagged 2);
// else a route to the node when `fromPt` lies outside its radius plus
// `extra` (AI_FindRoute in fromZone, or zone), then the node itself; out[]
// ends with NULL.
// PON_TEST: args=0x40000000,0x40100000,{0x41200000|0},{0x40500000|0x40500000|0},0x40400000,{0|0x40200000}
// PON_TEST: ret=bool seeds=192 poke=0x40500000:{0|2|0|6} poke=0x40500004:{0|0x42C80000} poke=0x40500010:{0x41200000|0x42C80000}
// PON_TEST: poke=0x40100000:{0|0x41200000} poke=0x40100004:0 poke=0x40100008:{0|0x41A00000}
// PON_TEST: stub=0x00096004:0 out=0x00096004:2@0:{0|0x4050003C|0x4050003C} stub=0x00097533:{0|1}
// PON_TEST: poke=0x40400000:{0x40500078|0} poke=0x40400004:{0x40500078|0} poke=0x40400008:0
// PON_TEST: stub=0x0009759A:{0|1|1} poke=0x40500078:{0|1}
PON_FUNC(0x00097705) bool AI_RouteToNode(SX2AIZone* zone, const Vec3* fromPt, f32 extra, SX2AIRouteNode* node,
                                         SX2AIRouteNode** out, SX2AIZone* fromZone) {
    SX2AIRouteNode* goal = NULL;
    if (node == NULL)
        return false;
    if (node->flags & 2) {
        AI_RouteFindFlagged(node, 4, &goal);
        if (goal == NULL)
            return false;
        AI_RouteBetween(zone, fromPt, node, goal, out);
        (*out)->flags |= 2;
        return true;
    }
    f32 dy = node->pos.y - fromPt->y;
    f32 dz = node->pos.z - fromPt->z;
    f32 dx = node->pos.x - fromPt->x;
    f32 r = node->radius + extra;
    SX2AIZone* to = fromZone != NULL ? fromZone : zone;
    if (dz * dz + dy * dy + dx * dx - r * r > 0.0f) {
        if (!AI_FindRoute(zone, fromPt, to, &node->pos, out, 1))
            return false;
        while (*out != NULL)
            out++;
    }
    out[0] = node;
    out[1] = NULL;
    return true;
}

// A route to the free node nearest to `p` (AI_NearestNodeInZone in fromZone,
// or zone).
// PON_TEST: args=0x40000000,0x40100000,{0|0x41200000},{1|3},{0|5},{0|7},0x40400000,0x40500000,{0|0x40200000}
// PON_TEST: ret=bool seeds=96 stub=0x000970D9:{0|0x40600000} stub=0x00097705:{0|1}
PON_FUNC(0x000977F3) bool AI_RouteToNearest(SX2AIZone* zone, const Vec3* p, f32 extra, u32 mask, u32 groupId, u32 nodeId,
                                            SX2AIRouteNode** out, SX2AIZoneGroup** outGroup, SX2AIZone* fromZone) {
    *outGroup = NULL;
    SX2AIZone* z = fromZone != NULL ? fromZone : zone;
    SX2AIRouteNode* n = AI_NearestNodeInZone(z, p, mask, groupId, nodeId, outGroup);
    return AI_RouteToNode(zone, p, extra, n, out, z);
}

// On the ceiling the point's height becomes the actor's.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000000 ret=void seeds=64 stub=0x00083571:{0|1}
// PON_TEST: stub=0x0008444F:0x40100000 poke=0x40100004:{0x41200000|0x7FC00000} poke=0x40000004:0
PON_FUNC(0x00097839) void SX2AIHeader::CeilingHeight(Vec3* p) {
    if (IsOnCeiling()) {
        Vec3 tmp;
        p->y = GetPosition(&tmp)->y;
    }
}
