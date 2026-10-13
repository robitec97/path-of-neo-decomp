// ScripterCams.cpp - the script cameras (0x00038AF6-0x0003A3E0).
//
// File: Z:\M3\Code\Matrix\Scripts\ScripterCams.cpp, the __FILE__ of the actor
// copy allocated by CTrackTriggerCamera::SetActor (0x0003A379). It holds
// CTrackTriggerCamera (camera 2, RTTI; vftable 0x002828BC) and the CRimCamera
// methods AnimEd/Camera.cpp does not have (slots 0 and 6 of vftable 0x00284D84
// and the methods the RIM camera commands call), plus out-of-line copies of
// inline and compiler-generated functions emitted with it (MSVC 7.1 /Ob1 calls
// compiler-generated members out of line): Mat4 * Vec3 (0x00038AF6), the
// 16-byte Vec4 copy (0x00038C0C) and the actor's constructor and copy
// assignment with their element helpers. See ScripterCams.h and
// docs/findings/ScripterCams.md.
//
// Bounds (observed): before 0x00038AF6 are the 64-byte "ActorLocalVar" script
// thunks of the previous script file; 0x0003A3E1 starts a 128-bit flag-set
// class (another file, src/unknown/Flags128.cpp). 0x00038AF6 itself is a
// COMDAT that no function of this file calls; it is kept here because it lies
// at the start of the file (hypothesis: emitted with it).
//
// Float code: scalar SSE, except values returned in ST0 (plane distance, CRT
// fabs, vector lengths) which are written with the x87 type.
#include "ScripterCams.h"

#include <pon/crt.h>

#define SCRIPTERCAMS_FILE "Z:\\M3\\Code\\Matrix\\Scripts\\ScripterCams.cpp"

// ---- externals -------------------------------------------------------------------------
// Tracked operator new (SXAlloc.cpp, 0x00046D5B). Declared non-throwing so that
// the result is tested for NULL before the constructor runs, as MSVC does.
void* operator new(unsigned int size, const char* file, int line) throw();

// MSVC's `vector constructor iterator` (runtime helper, stdcall).
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
// The element constructor as the iterator gets it (defined below).
void ScriptActorElem_CtorAddress_00038BF2();
PON_REF(0x00038BF2, &ScriptActorElem_CtorAddress_00038BF2);

// Signed distance of a point to a plane, n . p + d (another file), in ST0.
x87 Plane_Distance_00023EAD(const Vec3* point, const Plane* plane);
PON_REF(0x00023EAD, &Plane_Distance_00023EAD);
// Vector length sqrt(x*x + y*y + z*z) (thiscall, another file), in ST0.
x87 __thiscall Vec3_Length_00019E36(const Vec3* v);
PON_REF(0x00019E36, &Vec3_Length_00019E36);
// Brings a background object's animation up to date (another file; name is a
// hypothesis from its callers).
void BgAnim_Update_000C6C6A(void* anim, void* state, bool force);
PON_REF(0x000C6C6A, &BgAnim_Update_000C6C6A);

// The default field of view (AnimEd/Camera.cpp).
extern f32 g_cameraDefaultFov;
PON_REF(0x002CF6E0, &g_cameraDefaultFov);
// The running cutscene (SX2Game.cpp's g_cutscene_002EB6AC).
extern ScriptCutscene* g_scriptCutscene_002EB6AC;
PON_REF(0x002EB6AC, &g_scriptCutscene_002EB6AC);
// The game's time step per update (platform interface +0x40).
extern f32 g_frameStep_002EECC8;
PON_REF(0x002EECC8, &g_frameStep_002EECC8);

// ---- data --------------------------------------------------------------------------------
// Tunables of the level-12 cutscene framing in CTrackTriggerCamera::Update
// (.data, in this order; nothing writes them).
PON_DATA(0x002CDBD0) static f32 s_frameMaxDistance = 1400.0f;
PON_DATA(0x002CDBD4) static f32 s_frameMinDistance = 500.0f;
PON_DATA(0x002CDBD8) static f32 s_frameDistanceScale = 400.0f;
PON_DATA(0x002CDBDC) static f32 s_frameDistanceDivisor = 300.0f;
PON_DATA(0x002CDBE0) static f32 s_frameTargetHeight = 600.0f;
PON_DATA(0x002CDBE4) static f32 s_framePlayerWeight = 2.0f;
PON_DATA(0x002CDBE8) static f32 s_frameOtherWeight = 1.0f;
// A field of view for that framing when above 1 (.bss; nothing writes it: a
// tunable whose setter was compiled out, hypothesis).
PON_DATA(0x002EB734) static f32 s_frameFov;

// A float constant the compiler cannot see through: MSVC multiplies by -1.0
// (mulss) where clang would flip the sign bit, which differs for NaN.
static inline f32 Opaque(f32 v) {
    __asm__("" : "+x"(v));
    return v;
}

// ---- out-of-line helpers -----------------------------------------------------------------
// Mat4 * Vec3 returned by value (thiscall: the matrix in ECX, the result
// pointer first, returned in EAX). AnimEd/Camera.cpp declares it the same way.
Vec3* __thiscall Mat4_TransformPoint_00038AF6(const Mat4* m, Vec3* result, const Vec3* v);

// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr execute=0x00110BEC
PON_FUNC(0x00038AF6) Vec3* __thiscall Mat4_TransformPoint_00038AF6(const Mat4* m, Vec3* result, const Vec3* v) {
    Vec3 tmp;
    m->TransformPoint(v, &tmp);
    result->x = tmp.x;
    result->y = tmp.y;
    result->z = tmp.z;
    return result;
}

// ==== CTrackTriggerCamera (1/2) ==============================================================
// PON_TEST: conv=thiscall args=ptr,int,float,float ret=ptr
PON_FUNC(0x00038B2C) CTrackTriggerCamera::CTrackTriggerCamera(CCamBlender* blender, s32 id, f32 blend, f32 priority)
    : CBaseCamera(blender, id, blend, priority) {
    m_eyeGoal = blender->m_eye;
    m_targetGoal = blender->m_target;
    m_released = 0;
    m_actor = NULL;
    m_fovGoal = g_cameraDefaultFov;
    m_springOverride = 1.0f;
    m_springFrames = 0;
    m_spring = 0.1f;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000194:{0|0x40100000}
PON_FUNC(0x00038BD0) CTrackTriggerCamera::~CTrackTriggerCamera() {
    if (m_actor != NULL)
        delete m_actor;
}

// ==== the actor and its helpers ===============================================================
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00038BF2) ScriptActorElem* __thiscall ScriptActorElem_Construct(ScriptActorElem* e) {
    e->m_28.x = 0.0f;
    e->m_28.y = 0.0f;
    e->m_28.z = 0.0f;
    e->m_28.w = 0.0f;
    return e;
}

// The 16-byte copy (VectorMath.h declares it; returns this).
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00038C0C) Vec4* Vec4::Copy_00038C0C(const Vec4* src) {
    x = src->x;
    y = src->y;
    z = src->z;
    w = src->w;
    return this;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr execute=0x00038C0C
PON_FUNC(0x00038C2B) ScriptActorElem& ScriptActorElem::operator=(const ScriptActorElem& o) {
    m_00 = o.m_00;
    m_04 = o.m_04;
    m_08 = o.m_08;
    m_0C = o.m_0C;
    m_10 = o.m_10;
    m_14 = o.m_14;
    m_18 = o.m_18;
    m_1C = o.m_1C;
    m_20 = o.m_20;
    m_24 = o.m_24;
    m_28.Copy_00038C0C(&o.m_28);
    m_38 = o.m_38;
    m_3C = o.m_3C;
    return *this;
}

// ==== CTrackTriggerCamera (2/2) ==============================================================
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00038C8C) ScriptActor* CTrackTriggerCamera::GetActor() {
    return m_actor;
}

// The spring constant: m_springOverride for m_springFrames updates, then m_spring.
// PON_TEST: conv=thiscall ret=double poke=0x4F000198:{0|1|5|-1}
PON_FUNC(0x00038C93) x87 CTrackTriggerCamera::GetSpring() {
    if (m_springFrames != 0) {
        m_springFrames--;
        return m_springOverride;
    }
    return m_spring;
}

// PON_TEST: conv=thiscall ret=double
PON_FUNC(0x00038CB0) x87 CTrackTriggerCamera::GetDamping() {
    return 0.5f;
}

// Fixtures. "track": the trigger 0x40100000 (times, snap) with its two planes
// at 0x40110000 (start plane +0x30, end plane +0x50, unit normals so the
// distances are finite) and its path index 0x40120000; the level's camera
// paths 0x40300000 (gamepointers 0x40200000, +0x13C level 0x40210000); the
// player 0x40400000 or the tracked copy 0x40500000.
// PON_FIXTURE track: poke=0x4F000190:0x40100000 poke=0x40100020:{0|10|-5} poke=0x40100024:{100|0|40}
// PON_FIXTURE track: poke=0x40100028:{0|0|1} poke=0x4010005C:0x40110000 poke=0x4010007C:0x40120000
// PON_FIXTURE track: poke=0x40120000:{0|1|2}
// PON_FIXTURE track: poke=0x40110030:0x3F800000 poke=0x40110034:0 poke=0x40110038:0 poke=0x4011003C:{0|0xC2C80000|0x42C80000}
// PON_FIXTURE track: poke=0x40110050:{0xBF800000|0x3F800000} poke=0x40110054:0 poke=0x40110058:0 poke=0x4011005C:{0x43480000|0|0xC3480000|0x7F800000}
// PON_FIXTURE track: poke=0x002EEC54:0x40200000 poke=0x4020013C:0x40210000 poke=0x402100A0:{0x40300000|0x40300000|0x40300000|0}
// PON_FIXTURE track: poke=0x40200144:0x40400000 poke=0x4F000194:{0|0|0x40500000}
// PON_FIXTURE track: poke=0x404000CC:{0x42C80000|0x3F800000|0xC1200000|0x449A5000|0xC2C80000} poke=0x404000D0:float poke=0x404000D4:float
// PON_FIXTURE track: poke=0x405000CC:float poke=0x405000D0:float poke=0x405000D4:float
// PON_FIXTURE track: poke=0x40300020:{0|0x40} poke=0x403000B4:float poke=0x40300100:{0x40|0} poke=0x40300194:float
// PON_FIXTURE track: poke=0x002EB6AC:{0|0x40600000} poke=0x4060001C:int poke=0x40600020:int poke=0x40600024:int
// "frame": level 12 load point 2 and an actor list in which the second actor
// (0x40720000) is the one with type +0x2C == 5.
// PON_FIXTURE frame: poke=0x40200120:{12|12|12|3} poke=0x40200124:{2|2|1|2}
// PON_FIXTURE frame: poke=0x4020014C:{0x40710000|0x40720000|0} poke=0x40710080:0x40720000 poke=0x40720080:0
// PON_FIXTURE frame: poke=0x40710144:0x40730000 poke=0x40720144:0x40740000 poke=0x4073002C:3 poke=0x4074002C:{5|5|4}
// PON_FIXTURE frame: poke=0x407200FC:float poke=0x40720100:float poke=0x40720104:float
// PON_FIXTURE frame: poke=0x407200CC:float poke=0x407200D0:float poke=0x407200D4:float
// PON_FIXTURE frame: poke=0x404000FC:float poke=0x40400100:float poke=0x40400104:float
// PON_FIXTURE frame: poke=0x002EB734:{0|0x3F800000|0x42700000}
// The plane distances and fabs run for real; the curves (stubs) write values
// through their third argument; the stubbed lengths (0x00019E36) return
// per-seed values on both sides of 1.
// PON_TEST: conv=thiscall args=ptr,int ret=void seeds=1024 use=track,frame
// PON_TEST: execute=0x001F9F1B,0x00023EAD out=0x0005312C:2:{0x42C80000|0xC3480000|0x3F800000|0x7FC00000|0}
PON_FUNC(0x00038CB7) void CTrackTriggerCamera::Update(SX2ActorAI* ai, int reset) {
    TrackCamTrigger* trigger = m_trigger;
    TrackCamShape* shape = trigger->shape;
    const Vec3* pos = m_actor != NULL ? &m_actor->m_pos : &((ScriptActor*)g_gamePointers->playerActor)->m_pos;

    // Where the actor is between the two planes (1 at the end plane).
    f32 toStart = (f32)fabs((double)Plane_Distance_00023EAD(pos, &shape->start));
    f32 toEnd = (f32)fabs((double)Plane_Distance_00023EAD(pos, &shape->end));
    f32 sum = toEnd + toStart;
    f32 t;
    if (sum == 0.0f)
        t = 1.0f;
    else
        t = toEnd / sum;

    // A direction from the eye goal to the actor; computed and normalized, then unused.
    Vec3 dir;
    dir.x = pos->x - m_eyeGoal.x;
    dir.y = pos->y + 50.0f - m_eyeGoal.y;
    dir.z = pos->z - m_eyeGoal.z;
    dir.Normalize_00023E46();
    if (toStart <= 0.0f || t > 1.0f)
        t = 1.0f;

    ScriptCamPath* paths = (ScriptCamPath*)g_gamePointers->m_13C->m_camPaths;
    ScriptCamPath* path = &paths[*trigger->pathIndex];
    if (paths == NULL)
        return;

    f32 time = ((f32)trigger->endTime - (f32)trigger->startTime) * t + (f32)trigger->startTime;
    Vec3 eye;
    CamCurve_Evaluate(&path->curves[0], time, &eye.x);
    CamCurve_Evaluate(&path->curves[1], time, &eye.y);
    CamCurve_Evaluate(&path->curves[2], time, &eye.z);
    if (path->flags & 0x40)
        m_spring = path->blend;
    else
        m_spring = 0.1f;

    ScriptCutscene* cutscene = g_scriptCutscene_002EB6AC;
    if (cutscene != NULL) {
        eye.x = (f32)cutscene->offset[0] + eye.x;
        eye.y = (f32)cutscene->offset[1] + eye.y;
        eye.z = (f32)cutscene->offset[2] + eye.z;
    }
    eye.z = 0.0f - eye.z;

    // The eye goal follows the path (a fifth of the way per update unless snapping).
    Vec3 d;
    d.x = eye.x - m_eyeGoal.x;
    d.y = eye.y - m_eyeGoal.y;
    d.z = eye.z - m_eyeGoal.z;
    if (trigger->snap == 0) {
        d.x = d.x * 0.2f;
        d.y = d.y * 0.2f;
        d.z = d.z * 0.2f;
    }
    m_eyeGoal.x = m_eyeGoal.x + d.x;
    m_eyeGoal.y = m_eyeGoal.y + d.y;
    m_eyeGoal.z = m_eyeGoal.z + d.z;

    // The target goal: 140 above the player (moving only when more than 1 away),
    // or 100 above the tracked copy.
    ScriptActor* tracked = m_actor;
    if (tracked == NULL) {
        ScriptActor* player = (ScriptActor*)g_gamePointers->playerActor;
        Vec3 dt;
        dt.x = player->m_pos.x - m_targetGoal.x;
        dt.y = player->m_pos.y - m_targetGoal.y + 140.0f;
        dt.z = player->m_pos.z - m_targetGoal.z;
        if (trigger->snap == 0) {
            dt.x = dt.x * 0.2f;
            dt.y = dt.y * 0.2f;
            dt.z = dt.z * 0.2f;
        }
        if (Vec3_Length_00019E36(&dt) > (x87)1.0f) {
            m_targetGoal.x = m_targetGoal.x + dt.x;
            m_targetGoal.y = m_targetGoal.y + dt.y;
            m_targetGoal.z = m_targetGoal.z + dt.z;
        }
    } else {
        m_targetGoal = tracked->m_pos;
        m_targetGoal.y = m_targetGoal.y + 100.0f;
    }
    m_fovGoal = g_cameraDefaultFov;

    // Level 12, load point 2: frame the player and the actor of type 5.
    GamePointers* gp = g_gamePointers;
    if (gp->level == 12 && gp->loadpoint == 2) {
        ScriptActor* player = (ScriptActor*)gp->playerActor;
        for (ScriptActor* other = (ScriptActor*)gp->m_14C; other != NULL; other = other->m_next) {
            if (other->m_type->m_2C == 5) {
                f32 wOther = s_frameOtherWeight;
                f32 ox = other->m_focus.x * wOther;
                f32 oy = other->m_focus.y * wOther;
                f32 oz = other->m_focus.z * wOther;
                f32 wPlayer = s_framePlayerWeight;
                f32 px = player->m_focus.x * wPlayer;
                f32 py = player->m_focus.y * wPlayer;
                f32 pz = player->m_focus.z * wPlayer;
                f32 inv = 1.0f / (wPlayer + wOther);
                Vec3 between;
                between.x = other->m_pos.x - player->m_pos.x;
                between.y = other->m_pos.y - player->m_pos.y;
                between.z = other->m_pos.z - player->m_pos.z;
                Vec3 mid;
                mid.x = (px + ox) * inv;
                mid.y = (py + oy) * inv;
                mid.z = (pz + oz) * inv;
                f32 distance = (f32)Vec3_Length_00019E36(&between);
                m_targetGoal = mid;
                m_targetGoal.y = s_frameTargetHeight;
                Vec3 back;
                back.x = m_eyeGoal.x - m_targetGoal.x;
                back.y = m_eyeGoal.y - m_targetGoal.y;
                back.z = m_eyeGoal.z - m_targetGoal.z;
                back.Normalize_00023E46();
                f32 s = distance / s_frameDistanceDivisor * s_frameDistanceScale;
                if (s < s_frameMinDistance)
                    s = s_frameMinDistance;
                else if (s > s_frameMaxDistance)
                    s = s_frameMaxDistance;
                m_eyeGoal = m_targetGoal;
                m_eyeGoal.x = m_eyeGoal.x + back.x * s;
                m_eyeGoal.y = back.y * s + m_eyeGoal.y;
                m_eyeGoal.z = back.z * s + m_eyeGoal.z;
                break;
            }
        }
        if (s_frameFov > 1.0f)
            m_fovGoal = s_frameFov;
    }
    CBaseCamera::Update(ai, reset);
}

// Fades the camera out: over 20 updates for -1, at once when snapping or for
// 0, else over `frames` updates. The first call also resets the blender and
// sets the cutscene's +0x18 (no NULL test).
// PON_TEST: conv=thiscall args={-1|0|1|20|-4} ret=void poke=0x4F00018C:{0|1|0x100}
// PON_TEST: poke=0x4F000190:0x40100000 poke=0x40100028:{0|0|1} poke=0x002EB6AC:0x40600000
PON_FUNC(0x00039233) void CTrackTriggerCamera::Release(s32 frames) {
    if (!m_released) {
        m_blender->RequestReset();
        m_released = 1;
        g_scriptCutscene_002EB6AC->m_18 = 5000.0f;
    }
    if (frames == -1)
        m_weightRate = -0.05f;
    else if (m_trigger->snap == 0 && frames != 0)
        m_weightRate = -1.0f / (f32)frames;
    else
        m_weightRate = -100000.0f;
}

// ==== CRimCamera ==============================================================================
// PON_TEST: conv=thiscall ret=bool poke=0x4F00018C:0x40100000 poke=0x40100020:{0|0x40|0xFFFFFFBF|-1}
PON_FUNC(0x00039320) bool CRimCamera::IsExclusive() {
    return (m_8C->flags & 0x40) == 0;
}

// Sets the path time; going back restarts the curve key searches.
// PON_TEST: conv=thiscall args={0|5|100|-3} ret=void poke=0x4F00018C:{0|0x40100000|0x40100000}
// PON_TEST: poke=0x4F000190:{0|0x40A00000|0x42C80000|0xC0400000|0x7FC00000}
PON_FUNC(0x000392AB) void CRimCamera::SetTime(s32 time) {
    f32 t = (f32)time;
    if (m_time > t && m_8C != NULL) {
        m_8C->curves[0].startKey = 0;
        m_8C->curves[1].startKey = 0;
        m_8C->curves[2].startKey = 0;
        m_8C->curves[3].startKey = 0;
        m_8C->curves[4].startKey = 0;
        m_8C->curves[5].startKey = 0;
        m_8C->curves[6].startKey = 0;
        m_8C->curves[7].startKey = 0;
    }
    m_time = t;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00039331) void CRimCamera::ResetFov() {
    m_fovFrames = 0;
    m_A2 = 0;
    m_A3 = 0;
    m_fovTarget = 45.0f;
}

// PON_TEST: conv=thiscall args=float,int ret=void
PON_FUNC(0x00039356) void CRimCamera::SetFov(f32 fov, s32 frames) {
    m_fovTarget = fov;
    m_A2 = 1;
    m_fovFrames = frames;
}

// The curves are stubs; out= makes them write values (including NaN) so the
// sign changes are compared.
// PON_TEST: conv=thiscall args={0|0x40100000|0x40100000},float,ptr,ptr,ptr,ptr ret=void
// PON_TEST: out=0x0005312C:2:{0x3F800000|0xC1200000|0x7FC00000|0xFFC00001|0}
PON_FUNC(0x00039378) void CRimCamera::EvaluatePath(ScriptCamPath* path, f32 time, Vec3* eye, Vec3* target, f32* roll,
                                                   f32* fov) {
    if (path == NULL)
        return;
    CamCurve_Evaluate(&path->curves[0], time, &eye->x);
    CamCurve_Evaluate(&path->curves[1], time, &eye->y);
    CamCurve_Evaluate(&path->curves[2], time, &eye->z);
    eye->z = eye->z * Opaque(-1.0f);
    CamCurve_Evaluate(&path->curves[3], time, &target->x);
    CamCurve_Evaluate(&path->curves[4], time, &target->y);
    CamCurve_Evaluate(&path->curves[5], time, &target->z);
    target->z = target->z * Opaque(-1.0f);
    CamCurve_Evaluate(&path->curves[6], time, roll);
    CamCurve_Evaluate(&path->curves[7], time, fov);
    *roll = 0.0f - *roll;
}

// Moves the view with `actor`: the path's eye and target at time 0 become
// offsets from the actor's position.
// PON_TEST: conv=thiscall args={0|0x40200000|0x40200000},bool ret=void
// PON_TEST: poke=0x4F00018C:{0|0x40100000|0x40100000|0x40100000} out=0x0005312C:2:{0x3F800000|0xC1200000|0x7FC00000|0}
PON_FUNC(0x00039479) void CRimCamera::SetActor(ScriptActor* actor, bool moveTargetOnly) {
    ScriptCamPath* path = m_8C;
    if (path == NULL)
        return;
    m_98 = actor;
    m_moveTargetOnly = moveTargetOnly;
    if (actor == NULL)
        return;
    CamCurve_Evaluate(&path->curves[0], 0.0f, &m_eyeOffset.x);
    CamCurve_Evaluate(&m_8C->curves[1], 0.0f, &m_eyeOffset.y);
    CamCurve_Evaluate(&m_8C->curves[2], 0.0f, &m_eyeOffset.z);
    m_eyeOffset.z = m_eyeOffset.z * Opaque(-1.0f);
    CamCurve_Evaluate(&m_8C->curves[3], 0.0f, &m_targetOffset.x);
    CamCurve_Evaluate(&m_8C->curves[4], 0.0f, &m_targetOffset.y);
    CamCurve_Evaluate(&m_8C->curves[5], 0.0f, &m_targetOffset.z);
    m_targetOffset.z = m_targetOffset.z * Opaque(-1.0f);
    m_eyeStart = m_eyeOffset;
    m_targetStart = m_targetOffset;
    m_eyeOffset.x = m_eyeOffset.x - actor->m_pos.x;
    m_eyeOffset.y = m_eyeOffset.y - actor->m_pos.y;
    m_eyeOffset.z = m_eyeOffset.z - actor->m_pos.z;
    m_targetOffset.x = m_targetOffset.x - actor->m_pos.x;
    m_targetOffset.y = m_targetOffset.y - actor->m_pos.y;
    m_targetOffset.z = m_targetOffset.z - actor->m_pos.z;
}

// Back to the game camera: fades out over the path's blend frames (blended
// paths) or at once, and resets the blender.
// PON_TEST: conv=thiscall ret=void poke=0x4F00018C:{0|0x40100000|0x40100000} poke=0x40100020:{0x40|0|0x41}
// PON_TEST: poke=0x401000B4:{0x41A00000|0x3F000000|0xC1200000|0x7FC00000}
PON_FUNC(0x00039622) void CRimCamera::Release() {
    ScriptCamPath* path = m_8C;
    m_9C = NULL;
    m_98 = NULL;
    if (path != NULL && (path->flags & 0x40))
        FadeOut((s32)path->blend);
    else
        FadeOut(0);
    m_blender->RequestReset();
}

// ==== CTrackTriggerCamera's deleting destructor is 0x0003965F (compiler-generated,
// config/generated_functions.d/ScripterCams.tsv) ===============================================

// ==== the actor ===============================================================================
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0003967B) ScriptActor::ScriptActor() {
    VectorConstructorIterator_00011087(m_1B8, sizeof(ScriptActorElem), 8, (void*)&ScriptActorElem_CtorAddress_00038BF2);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00039697) ScriptActor& ScriptActor::operator=(const ScriptActor& o) {
    m_000 = o.m_000;
    m_040 = o.m_040;
    m_next = o.m_next;
    m_084 = o.m_084; m_088 = o.m_088; m_08C = o.m_08C; m_090 = o.m_090;
    m_094 = o.m_094; m_098 = o.m_098; m_09C = o.m_09C; m_0A0 = o.m_0A0;
    m_0A4 = o.m_0A4; m_0A8 = o.m_0A8; m_0AC = o.m_0AC; m_0B0 = o.m_0B0;
    m_0B4 = o.m_0B4; m_0B8 = o.m_0B8; m_0BC = o.m_0BC; m_0C0 = o.m_0C0;
    m_0C4 = o.m_0C4; m_0C8 = o.m_0C8;
    m_pos = o.m_pos;
    m_0D8 = o.m_0D8; m_0E4 = o.m_0E4; m_0F0 = o.m_0F0;
    m_focus = o.m_focus;
    m_108 = o.m_108; m_114 = o.m_114;
    m_120.Copy_00038C0C(&o.m_120);
    m_130 = o.m_130; m_134 = o.m_134; m_138 = o.m_138; m_13C = o.m_13C; m_140 = o.m_140;
    m_type = o.m_type;
    m_148 = o.m_148; m_14C = o.m_14C; m_150 = o.m_150; m_154 = o.m_154;
    m_158 = o.m_158; m_15C = o.m_15C; m_160 = o.m_160; m_164 = o.m_164;
    m_168 = o.m_168; m_16C = o.m_16C; m_170 = o.m_170; m_174 = o.m_174;
    m_178 = o.m_178; m_17C = o.m_17C; m_180 = o.m_180; m_184 = o.m_184;
    m_188 = o.m_188; m_18C = o.m_18C; m_190 = o.m_190; m_194 = o.m_194;
    m_198 = o.m_198; m_19C = o.m_19C; m_1A0 = o.m_1A0;
    m_1A4 = o.m_1A4;
    m_1A8 = o.m_1A8; m_1AC = o.m_1AC; m_1B0 = o.m_1B0; m_1B4 = o.m_1B4;
    for (int i = 0; i < 8; i++)
        m_1B8[i] = o.m_1B8[i];
    m_3B8 = o.m_3B8;
    m_3BC = o.m_3BC; m_3BE = o.m_3BE;
    m_3C0 = o.m_3C0; m_3C4 = o.m_3C4;
    m_3C8 = o.m_3C8; m_3CA = o.m_3CA;
    m_3CC = o.m_3CC; m_3D0 = o.m_3D0; m_3D4 = o.m_3D4; m_3D8 = o.m_3D8; m_3DC = o.m_3DC;
    for (int i = 0; i < 2; i++)
        m_3E0[i] = o.m_3E0[i];
    m_3E8 = o.m_3E8; m_3EC = o.m_3EC; m_3F0 = o.m_3F0; m_3F4 = o.m_3F4;
    m_3F8 = o.m_3F8; m_3FC = o.m_3FC; m_400 = o.m_400; m_404 = o.m_404;
    m_408 = o.m_408;
    m_40C = o.m_40C;
    m_418 = o.m_418; m_41C = o.m_41C; m_420 = o.m_420; m_424 = o.m_424;
    m_428 = o.m_428; m_42C = o.m_42C; m_430 = o.m_430;
    m_434 = o.m_434;
    m_438 = o.m_438; m_43C = o.m_43C; m_440 = o.m_440; m_444 = o.m_444;
    m_448 = o.m_448; m_44A = o.m_44A;
    m_44C = o.m_44C; m_450 = o.m_450; m_454 = o.m_454; m_458 = o.m_458;
    m_45C = o.m_45C; m_460 = o.m_460; m_464 = o.m_464; m_468 = o.m_468;
    m_46C = o.m_46C; m_470 = o.m_470;
    m_474 = o.m_474; m_475 = o.m_475;
    m_478 = o.m_478;
    m_47C = o.m_47C;
    m_480 = o.m_480;
    m_484 = o.m_484;
    m_488 = o.m_488; m_48C = o.m_48C; m_490 = o.m_490; m_494 = o.m_494;
    m_498 = o.m_498;
    m_49C = o.m_49C; m_4A0 = o.m_4A0; m_4A4 = o.m_4A4; m_4A8 = o.m_4A8; m_4AC = o.m_4AC;
    m_4B0 = o.m_4B0;
    m_4B4 = o.m_4B4; m_4B8 = o.m_4B8; m_4BC = o.m_4BC; m_4C0 = o.m_4C0; m_4C4 = o.m_4C4; m_4C8 = o.m_4C8;
    m_4CC = o.m_4CC;
    m_4D0 = o.m_4D0; m_4D4 = o.m_4D4; m_4D8 = o.m_4D8; m_4DC = o.m_4DC;
    m_4E0 = o.m_4E0; m_4E4 = o.m_4E4; m_4E8 = o.m_4E8;
    return *this;
}

// ==== CRimCamera (2/2) ========================================================================
// Shows `path` from time 0. With `frameActor` the path moves with that
// actor's placement, else with its nodes' placements at this moment.
// PON_TEST: conv=thiscall args={0|0x40100000|0x40100000},{0|0x40200000},{0|1|0x101} ret=void
// PON_TEST: poke=0x40100028:{0|0x40300000} poke=0x4010002C:{0|0x40400000}
PON_FUNC(0x00039E07) void CRimCamera::Show(ScriptCamPath* path, ScriptActor* frameActor, u8 flag) {
    if (path == NULL)
        return;
    m_98 = NULL;
    m_blendFrames = 0;
    m_8C = path;
    m_time = 0.0f;
    m_showFlag = flag;
    ResetFov();
    m_9C = frameActor;
    if (frameActor != NULL) {
        m_eyeFrame = frameActor->m_040;
    } else {
        if (m_8C->eyeNode != NULL)
            m_eyeFrame = m_8C->eyeNode->world;
        if (m_8C->targetNode != NULL)
            m_targetFrame = m_8C->targetNode->world;
    }
}

// Blends from the current view into `to` over `frames` updates; without a
// `from` path it shows `to` at once.
// PON_TEST: conv=thiscall args=ptr,{0|0x40100000},int ret=void
PON_FUNC(0x00039E8F) void CRimCamera::BlendPaths(ScriptCamPath* to, ScriptCamPath* from, s32 frames) {
    if (from == NULL) {
        Show(to, NULL, 0);
    } else {
        m_blendFrames = frames;
        m_8C = to;
    }
}

// Fixtures. "rim": the path 0x40100000 (nodes 0x40300000 / 0x40400000 with
// animation data 0x40500000), the actors 0x40600000 (m_98) and 0x40700000
// (m_9C); the curves (stubs) write values through their third argument.
// PON_FIXTURE rim: poke=0x4F00018C:{0|0x40100000|0x40100000|0x40100000} poke=0x4F0001AC:{0|0|0|1|2|-1}
// PON_FIXTURE rim: poke=0x4F000198:{0|0x40600000} poke=0x4F00019C:{0|0|0x40700000} poke=0x4F0001A0:{0|1}
// PON_FIXTURE rim: poke=0x4F0001A2:{0|1} poke=0x4F0001A3:{0|1} poke=0x4F0001A4:{0|1|3|-1}
// PON_FIXTURE rim: poke=0x4F0001A8:{0x42340000|0x41F00000|0x7FC00000} poke=0x4F000184:{0x42340000|0x42480000}
// PON_FIXTURE rim: poke=0x40100028:{0|0x40300000} poke=0x4010002C:{0|0x40400000}
// PON_FIXTURE rim: poke=0x40300064:{0|0x40500000} poke=0x40400064:{0|0x40500000} poke=0x4050004C:{0|0x40510000}
// PON_FIXTURE rim: poke=0x002EF594:0x40800000 poke=0x40800314:{4|0|0}
// PON_FIXTURE rim: out=0x0005312C:2:{0x3F800000|0xC1200000|0x42340000|0}
// PON_FIXTURE rim: poke=0x4F000190:{0|0x41200000|0x3F800000} poke=0x002EECC8:{0x3F800000|0x3D088889}
// PON_TEST: conv=thiscall args={0|0x40900000},int ret=void seeds=512 use=rim
PON_FUNC(0x00039EBB) void CRimCamera::Update(SX2ActorAI* ai, int reset) {
    ScriptCamPath* path = m_8C;
    if (path == NULL)
        return;
    if (m_blendFrames > 0) {
        // Blend the goals into the path's view at time 0.
        Vec3 eye, target;
        f32 roll, fov;
        EvaluatePath(path, 0.0f, &eye, &target, &roll, &fov);
        f32 inv = 1.0f / (f32)m_blendFrames;
        m_eyeGoal.y = (eye.y - m_eyeGoal.y) * inv + m_eyeGoal.y;
        m_eyeGoal.z = (eye.z - m_eyeGoal.z) * inv + m_eyeGoal.z;
        m_eyeGoal.x = m_eyeGoal.x + inv * (eye.x - m_eyeGoal.x);
        m_targetGoal.x = m_targetGoal.x + (target.x - m_targetGoal.x) * inv;
        m_targetGoal.y = m_targetGoal.y + (target.y - m_targetGoal.y) * inv;
        m_targetGoal.z = m_targetGoal.z + (target.z - m_targetGoal.z) * inv;
        m_blendFrames--;
        m_rollGoal = (roll - m_rollGoal) * inv + m_rollGoal;
        m_fovGoal = (fov - m_fovGoal) * inv + m_fovGoal;
        if (m_blendFrames == 0)
            Show(m_8C, NULL, 0);
    } else {
        f32 fov;
        EvaluatePath(path, m_time, &m_eyeGoal, &m_targetGoal, &m_rollGoal, &fov);
        if (!m_A2) {
            m_fovGoal = fov;
        } else {
            if (!m_A3) {
                m_A3 = 1;
                m_fovGoal = fov;
            }
            s32 frames = m_fovFrames;
            if (frames > 0 && m_fovTarget != m_fovGoal) {
                m_fovGoal = (m_fovTarget - m_fovGoal) / (f32)frames + m_fovGoal;
                m_fovFrames = frames - 1;
            }
        }

        if (m_9C != NULL) {
            // The path moves with the Show actor (its current placement; the one
            // at Show unless the level type is 4).
            if (g_debugSettings->m_314 == 4) {
                m_9C->m_040.TransformPoint(&m_eyeGoal, &m_eyeGoal);
                m_9C->m_040.TransformPoint(&m_targetGoal, &m_targetGoal);
            } else {
                m_eyeFrame.TransformPoint(&m_eyeGoal, &m_eyeGoal);
                m_eyeFrame.TransformPoint(&m_targetGoal, &m_targetGoal);
            }
        } else {
            // The eye and target move with their nodes (or with m_98) from where
            // they were at Show.
            Vec3 local;
            if (m_8C->eyeNode != NULL) {
                if (m_98 == NULL) {
                    CamPathNode* node = m_8C->eyeNode;
                    Mat4_InvTransformPoint(&m_eyeGoal, &local, &m_eyeFrame);
                    ScriptCamNodeAnim* anim = (ScriptCamNodeAnim*)node->m_64;
                    if (anim != NULL && anim->state != NULL)
                        BgAnim_Update_000C6C6A(anim->anim, anim->state, true);
                    Mat4_TransformPoint(&local, &m_eyeGoal, &node->world);
                } else {
                    Mat4_InvTransformPoint(&m_eyeGoal, &local, &m_eyeFrame);
                    Mat4_TransformPoint(&local, &m_eyeGoal, &m_98->m_040);
                }
            }
            if (m_8C->targetNode != NULL) {
                if (m_98 == NULL) {
                    CamPathNode* node = m_8C->targetNode;
                    Mat4_InvTransformPoint(&m_targetGoal, &local, &m_targetFrame);
                    ScriptCamNodeAnim* anim = (ScriptCamNodeAnim*)node->m_64;
                    if (anim != NULL && anim->state != NULL)
                        BgAnim_Update_000C6C6A(anim->anim, anim->state, true);
                    Mat4_TransformPoint(&local, &m_targetGoal, &node->world);
                } else {
                    // The eye node's frame, not the target's (as in the original).
                    Mat4_InvTransformPoint(&m_targetGoal, &local, &m_eyeFrame);
                    Mat4_TransformPoint(&local, &m_targetGoal, &m_98->m_040);
                }
            }
            if (m_98 != NULL) {
                // Keep the offsets from the actor taken by SetActor.
                m_targetGoal.x = m_targetGoal.x - m_targetStart.x;
                m_targetGoal.y = m_targetGoal.y - m_targetStart.y;
                m_targetGoal.z = m_targetGoal.z - m_targetStart.z;
                m_targetGoal.x = m_98->m_pos.x + m_targetGoal.x;
                m_targetGoal.y = m_98->m_pos.y + m_targetGoal.y;
                m_targetGoal.z = m_98->m_pos.z + m_targetGoal.z;
                m_targetGoal.x = m_targetGoal.x + m_targetOffset.x;
                m_targetGoal.y = m_targetOffset.y + m_targetGoal.y;
                m_targetGoal.z = m_targetOffset.z + m_targetGoal.z;
                if (!m_moveTargetOnly) {
                    m_eyeGoal.x = m_eyeGoal.x - m_eyeStart.x;
                    m_eyeGoal.y = m_eyeGoal.y - m_eyeStart.y;
                    m_eyeGoal.z = m_eyeGoal.z - m_eyeStart.z;
                    m_eyeGoal.x = m_98->m_pos.x + m_eyeGoal.x;
                    m_eyeGoal.y = m_98->m_pos.y + m_eyeGoal.y;
                    m_eyeGoal.z = m_98->m_pos.z + m_eyeGoal.z;
                    m_eyeGoal.x = m_eyeOffset.x + m_eyeGoal.x;
                    m_eyeGoal.y = m_eyeOffset.y + m_eyeGoal.y;
                    m_eyeGoal.z = m_eyeOffset.z + m_eyeGoal.z;
                }
            }
        }
        m_time = g_frameStep_002EECC8 + m_time;
    }
    if (ai != NULL)
        CBaseCamera::Update(ai, reset);
}

// Tracks a copy of `actor`, allocated on first use (no NULL test before the copy).
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000194:{0|0x40100000} stub=0x00046D5B:{0x40200000|0}
PON_FUNC(0x0003A379) void CTrackTriggerCamera::SetActor(const ScriptActor* actor) {
    if (m_actor == NULL)
        m_actor = new (SCRIPTERCAMS_FILE, 54) ScriptActor;
    *m_actor = *actor;
}
