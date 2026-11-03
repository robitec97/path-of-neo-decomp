// Camera.cpp - the AnimEd camera system (0x0004CAB7-0x00056CDA, between
// SXCamera.cpp and the fight code that starts with header helpers at
// 0x00056CDB). See Camera.h and docs/findings/Camera.md.
//
// Float code: scalar SSE, except values returned in ST0 (virtual getters, the
// vector length 0x00019E36, CRT results) which MSVC keeps on the x87 stack
// unrounded; those are written with the x87 type. Operand order of the SSE
// operations follows the original (it decides which NaN survives).
#include "Camera.h"

#include <pon/crt.h>

#include "Matrix/Shared/General/SX3Player.h"

#define CAMERA_FILE "Z:\\M3\\Code\\AnimEd\\Camera.cpp"

// ---- externals -------------------------------------------------------------------------
// Tracked operator new (SXAlloc.cpp, 0x00046D5B). Declared non-throwing so that
// the result is tested for NULL before the constructor runs, as MSVC does.
void* operator new(unsigned int size, const char* file, int line) throw();

// The empty function every debug-draw call reaches in this build (identical-code
// folding; SX3Collide.cpp calls it DebugDrawSweep). The calls differ in their
// arguments, so each form has its own name.
void DebugDraw5_00023ECD(int kind, const Vec3* a, const Vec3* b, int c, f32 size);
PON_REF(0x00023ECD, &DebugDraw5_00023ECD);
void DebugDraw9_00023ECD(int kind, int a, const Vec3* p, f32 radius, f32 b, f32 c, int d, int e, f32 size);
PON_REF(0x00023ECD, &DebugDraw9_00023ECD);

// SX3Collide_Sweep as the callers here call it: 13 arguments (the function reads
// the first 9; SX3Collide.h declares those).
SX3Collide* SX3Collide_Sweep13_00047263(Vec3* start, Vec3* end, f32 radius, int a4, int a5, s32 maxIterations,
                                        SX3Collide* c, int mask, int mask2, int a10, int a11, int a12, int a13);
PON_REF(0x00047263, &SX3Collide_Sweep13_00047263);
PON_REF(0x00046D90, &SX3Collide_Create);
PON_REF(0x00046DF1, &SX3Collide_Destroy);

// CRT functions (config/symbols.d/VectorMath.tsv); their results stay in ST0.
extern "C" {
double sqrt(double x);  // 0x001F91A8
double sin(double x);   // 0x001FA0A4
double cos(double x);   // 0x001F9FF4
}
// The CRT atan through its one-jump thunk (0x001FA81C -> 0x001FA836); result in ST0.
x87 Crt_atan_001FA81C(double x);
PON_REF(0x001FA81C, &Crt_atan_001FA81C);
// The CRT asin (0x001FA764: fpatan of x over sqrt(1 - x^2), error name "asin") and tan
// (results in ST0).
x87 Crt_asin_001FA764(double x);
PON_REF(0x001FA764, &Crt_asin_001FA764);
x87 Crt_tan_001FA8D8(double x);
PON_REF(0x001FA8D8, &Crt_tan_001FA8D8);
// acos(x) with x clamped to [-1, 1] (another file); the CRT's ST0 result.
x87 Acos_00023F1D(f32 x);
PON_REF(0x00023F1D, &Acos_00023F1D);
PON_REF(0x0004CA2D, &PowF);     // math.h float pow (SXCamera.cpp)

// Vector length sqrt(x*x + y*y + z*z) (thiscall, another file), in ST0.
x87 __thiscall Vec3_Length_00019E36(const Vec3* v);
PON_REF(0x00019E36, &Vec3_Length_00019E36);

PON_REF(0x00068257, &CFightingCam::InitState_00068257);

// Set when a camera deleted itself during CBaseCamera::Update (CCamBlender::Update
// clears it before each camera).
PON_DATA(0x002F3948) static u8 s_cameraDeleted;

// ==== CFightingCam (1/2) =====================================================================
// Frees the collider when this object owns it.
// PON_TEST: conv=thiscall ret=void poke=0x4F000414:{0|1|0x101}
PON_FUNC(0x0004CAB7) void CFightingCam::ReleaseCollider() {
    if (m_ownsCollider) {
        m_ownsCollider = 0;
        SX3Collide_Destroy(m_collider);
        m_collider = NULL;
    }
}

// ==== CCameraTweaker ==========================================================================
// Fixtures. "tweakers": the camera at 0x40000100 (first pointer argument) holds
// three tweakers at 0x4E000000/20/40 with priorities 1.0, 0.5, -1.0 (head or
// empty list chosen per seed; the tail is the last one).
// PON_FIXTURE tweakers: poke=0x40000118:{0|0x4E000000|0x4E000000|0x4E000000} poke=0x4000011C:{0x4E000040|0x4E000040|0}
// PON_FIXTURE tweakers: poke=0x4E000004:0x3F800000 poke=0x4E000010:0x4E000020 poke=0x4E000014:0
// PON_FIXTURE tweakers: poke=0x4E000024:0x3F000000 poke=0x4E000030:0x4E000040 poke=0x4E000034:0x4E000000
// PON_FIXTURE tweakers: poke=0x4E000044:0xBF800000 poke=0x4E000050:0 poke=0x4E000054:0x4E000020
// PON_FIXTURE prio: args=ptr,int,{0x40000000|0x3F800000|0x3F000000|0xBF800000|0xC0000000|0x7FC00000}

// Inserts the tweaker before the first one of lower or equal priority.
// PON_TEST: conv=thiscall ret=ptr use=prio use=tweakers
PON_FUNC(0x0004CAD9) CCameraTweaker::CCameraTweaker(CBaseCamera* camera, s32 id, f32 priority) {
    m_id = id;
    m_camera = camera;
    m_priority = priority;
    CCameraTweaker* t = camera->m_tweakers;
    for (; t != NULL; t = t->m_next) {
        if (priority >= t->m_priority)
            break;
    }
    if (t != NULL) {
        CCameraTweaker* prev = t->m_prev;
        if (prev != NULL) {
            m_prev = prev;
            prev->m_next = this;
        } else {
            m_prev = NULL;
            camera->m_tweakers = this;
        }
        t->m_prev = this;
    } else {
        m_prev = camera->m_tweakersTail;
        if (camera->m_tweakersTail != NULL)
            camera->m_tweakersTail->m_next = this;
        else
            camera->m_tweakers = this;
        camera->m_tweakersTail = this;
    }
    m_next = t;
}

// Unlinks the tweaker from its camera.
// PON_TEST: conv=thiscall ret=void poke=0x4F000110:{0|0x4E000020} poke=0x4F000114:{0|0x4E000000}
// PON_TEST: poke=0x4F00010C:0x40000100
PON_FUNC(0x0004CB4D) CCameraTweaker::~CCameraTweaker() {
    if (m_next != NULL)
        m_next->m_prev = m_prev;
    else
        m_camera->m_tweakersTail = m_prev;
    if (m_prev != NULL)
        m_prev->m_next = m_next;
    else
        m_camera->m_tweakers = m_next;
}

// ==== CBaseCamera ============================================================================
// "cameras": the blender at 0x40000100 (first pointer argument) holds three
// cameras at 0x4E000000/0x100/0x200 with priorities 1.0, 0.5, -1.0.
// PON_FIXTURE cameras: poke=0x40000100:{0|0x4E000000|0x4E000000|0x4E000000} poke=0x40000104:{0x4E000200|0x4E000200|0}
// PON_FIXTURE cameras: poke=0x4E000004:0x3F800000 poke=0x4E000010:0x4E000100 poke=0x4E000014:0
// PON_FIXTURE cameras: poke=0x4E000104:0x3F000000 poke=0x4E000110:0x4E000200 poke=0x4E000114:0x4E000000
// PON_FIXTURE cameras: poke=0x4E000204:0xBF800000 poke=0x4E000210:0 poke=0x4E000214:0x4E000100
// PON_FIXTURE prio4: args=ptr,int,{0x40000000|0|0x80000000|0x7FC00000|0x3F000000},{0x40000000|0x3F800000|0x3F000000|0xBF800000|0|0x7FC00000}

// Inserts the camera into the blender's list like a tweaker; the weight rate
// is 1 / blend (1 for 0).
// PON_TEST: conv=thiscall ret=ptr use=prio4 use=cameras
PON_FUNC(0x0004CB80) CBaseCamera::CBaseCamera(CCamBlender* blender, s32 id, f32 blend, f32 priority) {
    m_id = id;
    m_blender = blender;
    m_priority = priority;
    CBaseCamera* c = blender->m_head;
    for (; c != NULL; c = c->m_next) {
        if (priority >= c->m_priority)
            break;
    }
    if (c != NULL) {
        CBaseCamera* prev = c->m_prev;
        if (prev != NULL) {
            m_prev = prev;
            prev->m_next = this;
        } else {
            m_prev = NULL;
            blender->m_head = this;
        }
        c->m_prev = this;
    } else {
        m_prev = blender->m_tail;
        if (blender->m_tail != NULL)
            blender->m_tail->m_next = this;
        else
            blender->m_head = this;
        blender->m_tail = this;
    }
    m_tweakers = NULL;
    m_tweakersTail = NULL;
    m_next = c;
    m_weight = 0.0f;
    if (blend != 0.0f)
        m_weightRate = 1.0f / blend;
    else
        m_weightRate = 1.0f;
    m_28 = 0;
    m_eye.x = 0.0f;
    m_eye.y = 0.0f;
    m_eye.z = 0.0f;
    m_target.x = 0.0f;
    m_target.y = 0.0f;
    m_target.z = 0.0f;
    m_eyeVel.x = 0.0f;
    m_eyeVel.y = 0.0f;
    m_eyeVel.z = 0.0f;
    m_targetVel.x = 0.0f;
    m_targetVel.y = 0.0f;
    m_targetVel.z = 0.0f;
    m_eyeGoal.x = 0.0f;
    m_eyeGoal.y = 0.0f;
    m_eyeGoal.z = 0.0f;
    m_targetGoal.x = 0.0f;
    m_targetGoal.y = 0.0f;
    m_targetGoal.z = 0.0f;
    m_fovGoal = 0.0f;
    m_fov = 0.0f;
    m_fovVel = 0.0f;
    m_rollGoal = 0.0f;
    m_roll = 0.0f;
    m_rollVel = 0.0f;
}

// Deletes the camera's tweakers and unlinks it from the blender.
// "tweakerVft": the tweakers have CLiftNearEdgeTweaker's vftable.
// "owned": `this` owns the three tweakers at 0x4E000000/20/40 (their deleting
// destructors run for real and unlink them).
// PON_FIXTURE tweakerVft: poke=0x4E000000:0x0027F1D0 poke=0x4E000020:0x0027F1D0 poke=0x4E000040:0x0027F1D0
// PON_FIXTURE owned: use=tweakerVft execute=0x00023F5A,0x00023F12,0x0004CB4D
// PON_FIXTURE owned: poke=0x4F000118:{0|0x4E000000|0x4E000000} poke=0x4F00011C:0x4E000040
// PON_FIXTURE owned: poke=0x4E00000C:0x4F000100 poke=0x4E000010:0x4E000020 poke=0x4E000014:0
// PON_FIXTURE owned: poke=0x4E00002C:0x4F000100 poke=0x4E000030:0x4E000040 poke=0x4E000034:0x4E000000
// PON_FIXTURE owned: poke=0x4E00004C:0x4F000100 poke=0x4E000050:0 poke=0x4E000054:0x4E000020
// PON_TEST: conv=thiscall ret=void use=owned
// PON_TEST: poke=0x4F000110:{0|0x4E100020} poke=0x4F000114:{0|0x4E100000} poke=0x4F00010C:0x40000100
PON_FUNC(0x0004CCB4) CBaseCamera::~CBaseCamera() {
    while (m_tweakers != NULL)
        delete m_tweakers;
    if (m_next != NULL)
        m_next->m_prev = m_prev;
    else
        m_blender->m_tail = m_prev;
    if (m_prev != NULL)
        m_prev->m_next = m_next;
    else
        m_blender->m_head = m_next;
}

// PON_TEST: conv=thiscall ret=double
PON_FUNC(0x0004CD01) x87 CBaseCamera::GetWeight() {
    return m_weight;
}

// The current view; when eye and target coincide the target is moved 1 down.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void poke=0x4F000129:{0|0x3F800000} poke=0x4F000135:{0|0x3F800000}
// PON_TEST: poke=0x4F00012D:{0|0x40000000} poke=0x4F000139:{0|0x40000000|0x7FC00000}
// PON_TEST: poke=0x4F000131:{0|0x3F000000} poke=0x4F00013D:{0|0x3F000000}
PON_FUNC(0x0004CD05) void CBaseCamera::GetView(Vec3* target, Vec3* eye, f32* fov, f32* roll) {
    *target = m_target;
    *eye = m_eye;
    if (m_eye.x == m_target.x && m_eye.y == m_target.y && m_eye.z == m_target.z)
        target->y = target->y - 1.0f;
    *fov = m_fov;
    *roll = m_roll;
}

// Runs the tweakers' Apply from the first exclusive one (or the last one) back
// to the head of the list. dead: 0x0004CDA7 is a `jmp` after `test esi, esi;
// jne` with esi just loaded from a pointer tested non-zero.
// "tweakerVft2": the tweakers have CLiftNearEdgeTweaker's vftable, whose
// IsExclusive is stubbed.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,ptr,ptr ret=void use=tweakerVft stub=0x00018760:{0|0|0|1} dead=0x0004CDA7
// PON_TEST: poke=0x4F000118:{0|0x4E000000|0x4E000000|0x4E000000}
// PON_TEST: poke=0x4E000010:0x4E000020 poke=0x4E000014:0 poke=0x4E000030:0x4E000040 poke=0x4E000034:0x4E000000
// PON_TEST: poke=0x4E000050:0 poke=0x4E000054:0x4E000020
PON_FUNC(0x0004CD85) void CBaseCamera::ApplyTweakers(Vec3* target, Vec3* eye, f32* fov, f32* roll, f32* spring,
                                                     f32* damping) {
    CCameraTweaker* t = m_tweakers;
    if (t == NULL)
        return;
    while (!t->IsExclusive() && t->m_next != NULL)
        t = t->m_next;
    for (; t != NULL; t = t->m_prev)
        t->Apply(target, eye, fov, roll, spring, damping);
}

// Creates tweaker `type` (only 0: CLiftNearEdgeTweaker) for this camera.
// PON_TEST: conv=thiscall args={0|0|0|1|2},int ret=ptr stub=0x00046D5B:{0|0x4D000000|0x4D000000}
PON_FUNC(0x0004CDCE) CCameraTweaker* CBaseCamera::CreateTweaker(s32 type, s32 unused) {
    if (type == 0)
        return new (CAMERA_FILE, 587) CLiftNearEdgeTweaker(this, 0, 50.0f);
    return NULL;
}

// Fades the camera out over `frames` updates (in one update for 0).
// PON_TEST: conv=thiscall args={0|1|3|-2|100} ret=void
PON_FUNC(0x0004CE27) void CBaseCamera::FadeOut(s32 frames) {
    if (frames != 0)
        m_weightRate = -1.0f / (f32)frames;
    else
        m_weightRate = -1.0f;
}

// Moves the current and the goal view by `delta`.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0004CE57) void CBaseCamera::Offset(const Vec3* delta) {
    m_eyeGoal.x = m_eyeGoal.x + delta->x;
    m_eyeGoal.y = delta->y + m_eyeGoal.y;
    m_eyeGoal.z = delta->z + m_eyeGoal.z;
    m_targetGoal.x = m_targetGoal.x + delta->x;
    m_targetGoal.y = delta->y + m_targetGoal.y;
    m_targetGoal.z = delta->z + m_targetGoal.z;
    m_eye.x = m_eye.x + delta->x;
    m_eye.y = delta->y + m_eye.y;
    m_eye.z = delta->z + m_eye.z;
    m_target.x = m_target.x + delta->x;
    m_target.y = delta->y + m_target.y;
    m_target.z = delta->z + m_target.z;
}

// ==== CCamBlender (1/2) =======================================================================
// Makes every camera reset its view on the next update.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0004CF0F) void CCamBlender::RequestReset() {
    m_reset = 1;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0004CF1A) void CCamBlender::ResetView() {
    m_view.SetIdentity();
    m_ai = NULL;
}

// "camVft": the cameras at 0x4E000000/0x100/0x200 have CAnimScriptEventCamera's
// vftable (slots as CBaseCamera's, except 1, 2, 5 and 6).
// "camList": they are this blender's list (priorities 1, 0.5, -1, no
// tweakers), and their deleting destructors run for real (they unlink).
// PON_FIXTURE camVft: poke=0x4E000000:0x00284CD0 poke=0x4E000100:0x00284CD0 poke=0x4E000200:0x00284CD0
// PON_FIXTURE camList: use=camVft execute=0x000516AC,0x0004EAB2,0x0004CCB4
// PON_FIXTURE camList: poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000104:0x4E000200
// PON_FIXTURE camList: poke=0x4E000004:0x3F800000 poke=0x4E00000C:0x4F000100 poke=0x4E000010:0x4E000100
// PON_FIXTURE camList: poke=0x4E000014:0 poke=0x4E000018:0
// PON_FIXTURE camList: poke=0x4E000104:0x3F000000 poke=0x4E00010C:0x4F000100 poke=0x4E000110:0x4E000200
// PON_FIXTURE camList: poke=0x4E000114:0x4E000000 poke=0x4E000118:0
// PON_FIXTURE camList: poke=0x4E000204:0xBF800000 poke=0x4E00020C:0x4F000100 poke=0x4E000210:0
// PON_FIXTURE camList: poke=0x4E000214:0x4E000100 poke=0x4E000218:0
// PON_TEST: conv=thiscall ret=void use=camList
PON_FUNC(0x0004CF2E) void CCamBlender::DeleteCameras() {
    m_ai = NULL;
    while (m_head != NULL)
        delete m_head;
}

// Deletes the cameras at the end of the list whose priority is below `priority`.
// PON_TEST: conv=thiscall args={0x3F800000|0x3F000000|0|0xBF800000|0x40000000|0x7FC00000} ret=void use=camList
PON_FUNC(0x0004CF4E) void CCamBlender::DeleteCamerasBelow(f32 priority) {
    while (m_tail != NULL && priority > m_tail->m_priority)
        delete m_tail;
}

// The tweaker `tweakerId` of the camera `cameraId`.
// PON_TEST: conv=thiscall args={0|1|2},{0|1|2} ret=ptr poke=0x4F000100:{0|0x4E000000}
// PON_TEST: poke=0x4E000008:{0|1} poke=0x4E000010:{0|0x4E000100} poke=0x4E000108:2 poke=0x4E000110:0
// PON_TEST: poke=0x4E000018:{0|0x4D000000} poke=0x4E000118:{0|0x4D000000} poke=0x4D000008:{1|2} poke=0x4D000010:{0|0x4D000020}
// PON_TEST: poke=0x4D000028:{0|2} poke=0x4D000030:0
PON_FUNC(0x0004CF75) CCameraTweaker* CCamBlender::FindTweaker(s32 tweakerId, s32 cameraId) {
    for (CBaseCamera* c = m_head; c != NULL; c = c->m_next) {
        if (c->m_id == cameraId) {
            for (CCameraTweaker* t = c->m_tweakers; t != NULL; t = t->m_next) {
                if (t->m_id == tweakerId)
                    return t;
            }
            return NULL;
        }
    }
    return NULL;
}

// Makes the camera matrix of the blended view: the cameras are blended in list
// order, each weighted with what is left of 1, until one is exclusive or the
// weights reach 1.
// "blend": three cameras (CFollowCamera2's vftable, the second with id 12),
// whose GetView/GetWeight/IsExclusive are stubbed.
// PON_FIXTURE blend: poke=0x4F000100:{0|0x4E000000|0x4E000000|0x4E000000} use=camVft
// PON_FIXTURE blend: poke=0x4E000010:{0x4E000100|0x4E000100|0} poke=0x4E000110:{0x4E000200|0} poke=0x4E000210:0
// PON_FIXTURE blend: poke=0x4E000108:{12|0} poke=0x4E000199:0x3F800000
// PON_TEST: conv=thiscall args=ptr ret=ptr use=blend stub=0x00018760:{0|0|0|1}
// PON_TEST: out=0x0004CD05:0@0:{0|0x3F800000} out=0x0004CD05:0@4:{0|0x3F800000} out=0x0004CD05:0@8:{0|0x40000000}
// PON_TEST: out=0x0004CD05:1@0:{0|0x3F800000} out=0x0004CD05:1@4:{0|0x40000000} out=0x0004CD05:1@8:{0|0x40000000}
// PON_TEST: out=0x0004CD05:2:{0x42340000|0x41F00000} out=0x0004CD05:3:{0|0x41200000}
PON_FUNC(0x0004CFA5) const Mat4* CCamBlender::Blend(f32* fovOut) {
    Vec3 up;
    f32 fov = 0.0f;
    f32 roll = 0.0f;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    Vec3 target, eye;
    CBaseCamera* cam = m_head;
    if (cam == NULL) {
        target.x = 0.0f;
        target.y = 0.0f;
        target.z = 0.0f;
        eye.x = 0.0f;
        eye.y = 0.0f;
        eye.z = 0.0f;
        fov = 45.0f;
        roll = 0.0f;
    } else {
        f32 weight = 0.0f;
        do {
            if (cam->m_id == 12)
                up = ((CTurretCam*)cam)->m_up;
            if (weight == 0.0f) {
                cam->GetView(&target, &eye, &fov, &roll);
                weight = (f32)cam->GetWeight();
            } else {
                Vec3 target2, eye2;
                f32 fov2, roll2;
                cam->GetView(&target2, &eye2, &fov2, &roll2);
                x87 w = cam->GetWeight();
                f32 a = (f32)w;
                if (w + weight > 1)
                    a = 1.0f - weight;
                f32 total = a + weight;
                a = a / total;
                f32 b = 1.0f - a;
                fov = a * fov2 + b * fov;
                roll = a * roll2 + b * roll;
                eye.x = eye.x * b + eye2.x * a;
                eye.y = eye.y * b + eye2.y * a;
                eye.z = eye.z * b + eye2.z * a;
                target.x = target.x * b + target2.x * a;
                target.y = target.y * b + target2.y * a;
                target.z = target.z * b + target2.z * a;
                weight = total;
            }
        } while (!cam->IsExclusive() && !(weight >= 1.0f) && (cam = cam->m_next) != NULL);
    }
    m_fov = fov;
    // observed: compares eye.x with target.x and target.z (not .y, .z).
    if (eye.x == target.x && eye.x == target.z)
        eye.z = eye.z - 0.01f;
    m_view.LookAt(&eye, &target, &up);
    Mat4 rot;
    rot.SetEulerDegrees(0.0f, 0.0f, roll);
    rot.Concatenate(&m_view);
    m_view = rot;
    m_eye = eye;
    m_target = target;
    m_camera = m_view;
    m_camera.Invert();
    m_camera.m[3] = 0.0f;
    m_camera.m[7] = 0.0f;
    m_camera.m[11] = 0.0f;
    m_camera.m[15] = 1.0f;
    *fovOut = m_fov;
    return &m_camera;
}

// debugsettings words this file reads (not named in GamePointers.h).
static inline s32 DebugDrawCameraRays() {      // +0x1B4: Sweep3 draws its rays
    return *(const s32*)((const u8*)g_debugSettings + 0x1B4);
}
static inline s32 DebugDrawCameraGoal() {      // +0x288: CBaseCamera::Update draws the eye goal
    return *(const s32*)((const u8*)g_debugSettings + 0x288);
}
static inline s32 CameraWallsEnabled() {     // +0x1C0: the link-up and follow cameras keep their eye out of walls
    return *(const s32*)((const u8*)g_debugSettings + 0x1C0);
}

// The current viewport (0x000A7306 stores it here and at 0x002EF590).
extern SXViewport* g_viewport;
PON_REF(0x002EEC5C, &g_viewport);
// viewport+0x2D4 (SX2Game.h: fixedDt, a bool), not named in SXCamera.h.
static inline u8* Viewport_FixedDt(SXViewport* vp) {
    return (u8*)vp + 0x2D4;
}
// Hides a pointer from clang's "dereferenced, so not NULL" inference: the
// original tests pointers it has already used (and goes on with NULL ones).
template <class T>
static inline T* KeepNullTest(T* p) {
    __asm__("" : "+r"(p));
    return p;
}

// -1 that clang cannot see: the original multiplies (mulss), which keeps a
// NaN's sign, where clang would flip the sign bit.
static inline f32 MinusOne() {
    f32 m = -1.0f;
    __asm__("" : "+x"(m));
    return m;
}

// An actor's matrix: actor+0x40 (SX3Player.h declares the first rows as bytes).
static inline Mat4* ActorMatrix(SX2Actor* actor) {
    return (Mat4*)actor->m_040;
}
// The viewport is also stored here (0x000A7306).
extern SXViewport* g_viewport_002EF590;
PON_REF(0x002EF590, &g_viewport_002EF590);

// Sweeps three rays from `start` to `end`: one shifted up by `spread`, two
// shifted sideways (across the camera's view direction) and down; with
// `vertical` the starts are shifted the same way. Returns (by value, through
// `out`) `end` without a hit, else the point at the nearest hit distance
// along start -> end pushed out along the hit normals (5 units); then *hit is
// set and *normal gets the first hit normal (when *hit was clear).
// "sweep3": the camera matrix's m[2]/m[10] (viewport 0x4E800000), the three
// colliders at 0x4D000000/0x4D000200/0x4D000400 with hit flags, positions and
// normals.
// PON_FIXTURE sweep3: poke=0x002EF590:0x4E800000 poke=0x4E800240:{0x3F000000|0xBF000000|0} poke=0x4E800260:{0x3F000000|0xBF000000|0}
// PON_FIXTURE sweep3: poke=0x4F0001C0:0x4D000000 poke=0x4F0001C4:0x4D000200 poke=0x4F0001C8:0x4D000400
// PON_FIXTURE sweep3: poke=0x4D0000BC:{0|1|3} poke=0x4D0002BC:{0|1|2} poke=0x4D0004BC:{0|1|5}
// PON_FIXTURE sweep3: poke=0x4D000064:0x3F800000 poke=0x4D000070:0x3F800000 poke=0x4D000264:0x40000000 poke=0x4D000274:0x3F800000
// PON_FIXTURE sweep3: poke=0x4D000464:0x40400000 poke=0x4D000478:0x3F800000
// PON_FIXTURE sweep3: poke=0x002EF594:0x4C000000 poke=0x4C0001B4:{0|1}
// PON_TEST: conv=thiscall args=ptr,{0|5|-3},float,float,float,float,float,float,ptr,bool,{0|0x40700000} ret=ptr
// PON_TEST: use=sweep3 poke=0x40800100:{0|1} execute=0x00023E46
PON_FUNC(0x0004D2EE) Vec3* CCamBlender::Sweep3(Vec3* out, s32 spread, Vec3 start, Vec3 end, u8* hit,
                                               bool vertical, Vec3* normal) {
    f32 m2 = g_viewport_002EF590->camera.matrix.m[2];
    f32 m10 = g_viewport_002EF590->camera.matrix.m[10];
    s32 signZ = 1;
    s32 signX = 1;
    if (m2 > 0.0f && 0.0f > m10)
        signZ = -1;
    if (0.0f > m2) {
        if (m10 > 0.0f)
            signX = -1;
        if (0.0f > m10)
            signZ = -signZ;
    }
    if (m2 > 0.0f && m10 > 0.0f)
        signX = -signX;

    f32 s = (f32)spread;
    Vec3 startA = start, startB = start, startC = start;
    Vec3 endA, endB, endC;
    endA.x = end.x;
    endA.y = s + end.y;
    endA.z = end.z;
    endB.y = end.y - s;
    endC.y = end.y - s;
    if (vertical) {
        startA.y = s + start.y;
        startB.y = start.y - s;
        startC.y = start.y - s;
    }
    f32 dx = (f32)signX * s * m10;
    endB.x = end.x - dx;
    endC.x = dx + end.x;
    if (vertical) {
        startB.x = start.x - dx;
        startC.x = dx + start.x;
    }
    f32 dz = (f32)signZ * s * m2;
    endB.z = end.z - dz;
    endC.z = dz + end.z;
    if (vertical) {
        startB.z = start.z - dz;
        startC.z = dz + start.z;
    }
    if (DebugDrawCameraRays()) {
        DebugDraw5_00023ECD(1, &startA, &endA, 0, 5.0f);
        DebugDraw5_00023ECD(1, &startB, &endB, 0, 5.0f);
        DebugDraw5_00023ECD(1, &startC, &endC, 0, 5.0f);
    }
    SX3Collide_Sweep13_00047263(&startA, &endA, 0.0f, 0, 0, 0, m_colliders[0], 0xF000, 0x401000, 0, 0, 0, 0);
    SX3Collide_Sweep13_00047263(&startB, &endB, 0.0f, 0, 0, 0, m_colliders[1], 0xF000, 0x401000, 0, 0, 0, 0);
    SX3Collide_Sweep13_00047263(&startC, &endC, 0.0f, 0, 0, 0, m_colliders[2], 0xF000, 0x401000, 0, 0, 0, 0);
    u8 hitB = m_colliders[1]->flags & 1;
    u8 hitA = m_colliders[0]->flags & 1;
    u8 hitC = m_colliders[2]->flags & 1;
    if (!hitA && !hitB && !hitC) {
        *hit = 0;
        out->x = end.x;
        out->y = end.y;
        out->z = end.z;
        return out;
    }
    Vec3 push;
    push.x = 0.0f;
    push.y = 0.0f;
    push.z = 0.0f;
    Vec3 posA, posB, posC;
    if (hitA) {
        if (normal != NULL && !*hit)
            *normal = m_colliders[0]->firstHitNormal;
        SX3Collide* c = m_colliders[0];
        posA.x = c->firstHitPos.x;
        posA.y = c->firstHitPos.y;
        posA.z = c->firstHitPos.z;
        push.x = c->firstHitNormal.x * 5.0f;
        push.y = c->firstHitNormal.y * 5.0f;
        push.z = c->firstHitNormal.z * 5.0f;
        *hit = 1;
    }
    if (hitB) {
        if (normal != NULL && !*hit)
            *normal = m_colliders[1]->firstHitNormal;
        SX3Collide* c = m_colliders[1];
        posB.x = c->firstHitPos.x;
        posB.y = c->firstHitPos.y;
        posB.z = c->firstHitPos.z;
        push.x = c->firstHitNormal.x * 5.0f;
        push.y = c->firstHitNormal.y * 5.0f;
        push.z = c->firstHitNormal.z * 5.0f;
        *hit = 1;
    }
    if (hitC) {
        if (normal != NULL && !*hit)
            *normal = m_colliders[2]->firstHitNormal;
        SX3Collide* c = m_colliders[2];
        posC.x = c->firstHitPos.x;
        posC.y = c->firstHitPos.y;
        posC.z = c->firstHitPos.z;
        push.x = c->firstHitNormal.x * 5.0f;
        push.y = c->firstHitNormal.y * 5.0f;
        push.z = c->firstHitNormal.z * 5.0f;
        *hit = 1;
    }
    f32 distA = 50000.0f, distB = 50000.0f, distC = 50000.0f;
    Vec3 d;
    if (hitA) {
        d.x = posA.x - start.x;
        d.y = posA.y - start.y;
        d.z = posA.z - start.z;
        distA = (f32)Vec3_Length_00019E36(&d);
    }
    if (hitB) {
        d.x = posB.x - start.x;
        d.y = posB.y - start.y;
        d.z = posB.z - start.z;
        distB = (f32)Vec3_Length_00019E36(&d);
    }
    if (hitC) {
        d.x = posC.x - start.x;
        d.y = posC.y - start.y;
        d.z = posC.z - start.z;
        distC = (f32)Vec3_Length_00019E36(&d);
    }
    f32 t = -1.0f;
    if (distB >= distA && distC >= distA)
        t = distA;
    if (distA >= distB && distC >= distB)
        t = distB;
    if (distA >= distC && distB >= distC)
        t = distC;
    end.x = end.x - start.x;
    end.y = end.y - start.y;
    end.z = end.z - start.z;
    end.Normalize_00023E46();
    out->x = end.x * t + start.x + push.x;
    out->y = end.y * t + start.y + push.y;
    out->z = end.z * t + start.z + push.z;
    return out;
}

// Fades the weight in or out (deleting the camera at 0), runs the tweakers,
// resets the view to the goal when asked (or when the weight was 0), then
// springs the view towards the goal the tweakers made.
// "update": the camera's tweakers (CLiftNearEdgeTweaker's vftable) and its own
// vftable (CFollowCamera2's; GetDamping/GetSpring are stubbed with floats).
// PON_FIXTURE update: poke=0x4F000100:0x00284C80 poke=0x4F000118:{0|0x4E000000|0x4E000000} use=tweakerVft
// PON_FIXTURE update: poke=0x4E000010:{0|0x4E000020} poke=0x4E000030:0
// PON_FIXTURE update: poke=0x4F000120:{0|0x3F800000|0x3F000000|0x3F7FFFFF} poke=0x4F000124:{0|0x3E800000|0xBE800000|0x3F800000|0xBF800000}
// PON_TEST: conv=thiscall args=ptr,{0|1} ret=void use=update poke=0x002EF594:0x4C000000 poke=0x4C000288:{0|1}
PON_FUNC(0x0004FA4D) void CBaseCamera::Update(SX2ActorAI* ai, int reset) {
    if (m_weight == 0.0f)
        reset = 1;
    f32 w = m_weightRate + m_weight;
    m_weight = w;
    if (w > 1.0f) {
        m_weight = 1.0f;
    } else if (0.0f >= w) {
        s_cameraDeleted = 1;
        delete this;
        return;
    }
    CCameraTweaker* t = m_tweakers;
    CCameraTweaker* next = t != NULL ? t->m_next : NULL;
    while (t != NULL) {
        t->Update(ai, reset);
        t = next;
        next = next != NULL ? next->m_next : NULL;
    }
    if (reset) {
        m_eye = m_eyeGoal;
        m_fov = m_fovGoal;
        m_roll = m_rollGoal;
        m_target = m_targetGoal;
        m_eyeVel.x = 0.0f;
        m_eyeVel.y = 0.0f;
        m_eyeVel.z = 0.0f;
        m_fovVel = 0.0f;
        m_rollVel = 0.0f;
        m_targetVel.x = 0.0f;
        m_targetVel.y = 0.0f;
        m_targetVel.z = 0.0f;
    }
    f32 damping = (f32)GetDamping();
    f32 spring = (f32)GetSpring();
    Vec3 eyeGoal = m_eyeGoal;
    Vec3 targetGoal = m_targetGoal;
    f32 fovGoal = m_fovGoal;
    f32 rollGoal = m_rollGoal;
    ApplyTweakers(&targetGoal, &eyeGoal, &fovGoal, &rollGoal, &spring, &damping);
    f32 k = spring;
    m_targetVel.x = m_targetVel.x + (targetGoal.x - m_target.x) * k;
    m_targetVel.y = m_targetVel.y + (targetGoal.y - m_target.y) * k;
    m_targetVel.z = m_targetVel.z + (targetGoal.z - m_target.z) * k;
    m_eyeVel.x = (eyeGoal.x - m_eye.x) * k + m_eyeVel.x;
    m_eyeVel.y = (eyeGoal.y - m_eye.y) * k + m_eyeVel.y;
    m_eyeVel.z = (eyeGoal.z - m_eye.z) * k + m_eyeVel.z;
    m_fovVel = (fovGoal - m_fov) * k + m_fovVel;
    m_rollVel = (rollGoal - m_roll) * k + m_rollVel;
    m_target.x = m_targetVel.x + m_target.x;
    m_target.y = m_targetVel.y + m_target.y;
    m_target.z = m_targetVel.z + m_target.z;
    m_eye.x = m_eyeVel.x + m_eye.x;
    m_eye.y = m_eyeVel.y + m_eye.y;
    m_eye.z = m_eyeVel.z + m_eye.z;
    m_fov = m_fov + m_fovVel;
    m_roll = m_roll + m_rollVel;
    f32 keep = 1.0f - damping;
    m_targetVel.x = m_targetVel.x * keep;
    m_targetVel.y = m_targetVel.y * keep;
    m_targetVel.z = m_targetVel.z * keep;
    m_eyeVel.x = keep * m_eyeVel.x;
    m_eyeVel.y = keep * m_eyeVel.y;
    m_eyeVel.z = keep * m_eyeVel.z;
    m_fovVel = keep * m_fovVel;
    m_rollVel = keep * m_rollVel;
    if (DebugDrawCameraGoal())
        DebugDraw9_00023ECD(1, 0, &m_eyeGoal, 20.0f, 0.0f, 0.0f, 0, 0, 5.0f);
}

// PON_TEST: conv=thiscall ret=ptr stub=0x00046D90:{0|0x4D000000|0x4D000400}
PON_FUNC(0x0004FDD2) CCamBlender::CCamBlender() {
    m_pad = NULL;
    m_reset = 1;
    m_head = NULL;
    m_tail = NULL;
    DeleteCameras();
    ResetView();
    m_CC = 1;
    m_colliders[0] = SX3Collide_Create(1.5f);
    m_colliders[1] = SX3Collide_Create(1.5f);
    m_colliders[2] = SX3Collide_Create(1.5f);
    m_CD = 0;
    m_CE = 0;
    m_CF = 0;
    m_D0 = 0;
    m_D1 = 0;
    m_DD = 0;
    m_DC = 0;
    m_turretOffset.x = 0.0f;
    m_turretOffset.y = 0.0f;
    m_turretOffset.z = 0.0f;
}

// ==== CFightingCam (2/2) =====================================================================
// PON_TEST: conv=thiscall ret=void poke=0x4F000414:{0|1} stub=0x00046D90:{0|0x4D000000}
PON_FUNC(0x0004F859) void CFightingCam::Init() {
    if (m_ownsCollider)
        ReleaseCollider();
    m_ownsCollider = 1;
    m_2D4 = 2;
    m_2D0 = 2;
    m_collider = SX3Collide_Create(1.8f);
    m_270 = 0.0f;
    m_274 = 0.0f;
    m_2C4.x = 0.0f;
    m_2C4.y = 0.0f;
    m_2C4.z = 0.0f;
    m_230.x = 0.0f;
    m_230.y = 0.0f;
    m_230.z = 0.0f;
    m_248.x = 0.0f;
    m_248.y = 0.0f;
    m_248.z = 0.0f;
    m_23C.x = 0.0f;
    m_23C.y = 0.0f;
    m_23C.z = 0.0f;
    InitState_00068257();
    m_1EC = 180.0f;
    m_1F0 = 180.0f;
    m_21C = 666.0f;
    m_220 = 666.0f;
    m_214 = 666.0f;
    m_218 = 666.0f;
    m_304 = 2;
    m_30C = 2;
    m_308 = 0;
    m_268 = 0;
    m_32C = 0;
    m_320 = 0;
    m_324 = 0;
    m_1F4 = 0.0f;
    m_1F8 = 0.0f;
    m_26C = 1;
    m_2E8 = 0.0f;
    m_2E4 = 0.0f;
    m_2D8 = m_2D4;
    m_2E0 = 0.0f;
    m_2DC = 0.0f;
    m_22C = 0.0f;
    m_278 = 0.0f;
    m_328 = 0.0f;
    m_2EC = 1.0f;
    m_2F0 = 0.0f;
    m_318 = 1.0f;
    m_2FC = 1.0f;
    m_300 = 1.0f;
    m_31C = 0.0f;
    m_2F4 = 1.0f;
    m_2F8 = 1.0f;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00054865) CFightingCam::CFightingCam() {
    m_collider = NULL;
    m_ownsCollider = 0;
    Init();
}

// ==== CCamBlender (2/2): cameras ===============================================================
// Creates camera `type` (0 follow, 1 target lock, 2 track trigger, 5 anim
// script event, 9 special move link-up, 10 flight, 11 RIM, 12 turret).
// Creating the follow camera deletes the cameras of lower priority first;
// a target-lock camera is not created while m_CD or m_DC is set; a link-up
// camera close to the player blends in at once (`blend` 0).
// m_A0 is cleared except for a target-lock camera.
// PON_TEST: conv=thiscall args={0|1|2|3|5|9|10|11|12|13|-1|1},float ret=ptr seeds=128
// PON_TEST: stub=0x00046D5B:{0|0x4D000000|0x4D000000} poke=0x4F0001CD:{0|0|1} poke=0x4F0001DC:{0|0|0x100}
// PON_TEST: poke=0x002EEC54:0x4C000000 poke=0x4C000144:0x4C800000
// PON_TEST: poke=0x4C8000CC:{0x43480000|0} poke=0x4F0001A8:{0|0x42C80000} poke=0x4C8000D4:{0|0x3F800000}
PON_FUNC(0x0005498E) CBaseCamera* CCamBlender::CreateCamera(s32 type, f32 blend) {
    s32 saved = m_A0;
    m_A0 = 0;
    switch (type) {
    case 0:
        DeleteCamerasBelow(0.0f);
        return new (CAMERA_FILE, 846) CFollowCamera2(this, 0, blend, 0.0f);
    case 11:
        return new (CAMERA_FILE, 849) CRimCamera(this, 11, 0.0f, 5.0f);
    case 2:
        return new (CAMERA_FILE, 852) CTrackTriggerCamera(this, 2, blend, 1.0f);
    case 1:
        if (m_CD || m_DC)
            break;
        m_A0 = saved;
        return new (CAMERA_FILE, 858) CTargetLockCamera(this, 1, blend, 2.0f);
    case 9: {
        SX2Actor* player = g_gamePointers->playerActor;
        Vec3 d;
        d.x = player->m_pos.x - m_eye.x;
        d.y = player->m_pos.y - m_eye.y;
        d.z = player->m_pos.z - m_eye.z;
        if (Vec3_Length_00019E36(&d) < 200.0f)
            blend = 0.0f;
        return new (CAMERA_FILE, 881) CSpecialMoveCamLinkUp(this, 9, blend, 2.0f);
    }
    case 10:
        return new (CAMERA_FILE, 885) CFlightCam(this, 10, blend, 1.0f);
    case 12:
        return new (CAMERA_FILE, 889) CTurretCam(this, 12, blend, 2.0f);
    case 5:
        return new (CAMERA_FILE, 909) CAnimScriptEventCamera(this, 5, blend, 4.0f);
    }
    return NULL;
}

// The camera with this id; with `create`, a camera fading out fades in again
// at 1/blend (or is created).
// PON_TEST: conv=thiscall args={0|1|2},bool,{0|0x40000000|0x3F000000|0x7FC00000} ret=ptr
// PON_TEST: poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4E000008:{0|1} poke=0x4E000010:{0|0x4E000100}
// PON_TEST: poke=0x4E000108:{1|2} poke=0x4E000110:0 poke=0x4E000024:{0|0x3F000000|0xBF000000} poke=0x4E000124:{0|0xBF000000}
PON_FUNC(0x00054C97) CBaseCamera* CCamBlender::FindCamera(s32 id, bool create, f32 blend) {
    for (CBaseCamera* c = m_head; c != NULL; c = c->m_next) {
        if (c->m_id == id) {
            if (create && c->m_weightRate <= 0.0f) {
                if (blend != 0.0f)
                    c->m_weightRate = 1.0f / blend;
                else
                    c->m_weightRate = 1.0f;
            }
            return c;
        }
    }
    if (!create)
        return NULL;
    return CreateCamera(id, blend);
}

// Updates every camera (in priority order, until one is fully blended in) and
// hands the target-lock camera's goal to the follow camera.
// "upd": three cameras (CFollowCamera2's vftable), ids and weights per seed;
// the follow camera (FindCamera) is stubbed.
// PON_FIXTURE upd: poke=0x4F000100:{0|0x4E000000|0x4E000000|0x4E000000} use=camVft
// PON_FIXTURE upd: poke=0x4E000010:{0x4E000100|0} poke=0x4E000110:{0x4E000200|0} poke=0x4E000210:0
// PON_FIXTURE upd: poke=0x4E000008:{0|1|4} poke=0x4E000108:{1|4|2} poke=0x4E000208:{0|1}
// PON_FIXTURE upd: poke=0x4E000020:{0x3F800000|0x3F000000} poke=0x4E000120:{0x3F000000|0x3F800000} poke=0x4E000220:{0x3F800000|0}
// PON_FIXTURE upd: poke=0x4E000024:{0x3F000000|0xBF000000|0} poke=0x4E000124:{0xBF000000|0x3F000000} poke=0x4E000224:{0|0x3F000000}
// PON_TEST: conv=thiscall args=ptr,ptr ret=void use=upd stub=0x00054C97:{0|0x4D000000|0x4D000000}
// PON_TEST: poke=0x002EEC54:0x4C000000 poke=0x4C000144:0x4C800000 poke=0x4F00018C:{0|1}
PON_FUNC(0x00054CF9) void CCamBlender::Update(SX2ActorAI* ai, CameraPad* pad) {
    m_pad = pad;
    m_ai = ai;
    CBaseCamera* next;
    for (CBaseCamera* cam = m_head; cam != NULL; cam = next) {
        next = cam->m_next;
        s_cameraDeleted = 0;
        cam->Update(ai, m_reset);
        if (s_cameraDeleted == 1)
            continue;
        if (cam->m_id == 0) {
            CFollowCamera2* follow = (CFollowCamera2*)FindCamera(0, false, 1.0f);
            if (follow != NULL)
                follow->m_D4 = 0;
            continue;
        }
        CFollowCamera2* follow = (CFollowCamera2*)FindCamera(0, false, 1.0f);
        if (follow != NULL) {
            if (cam->m_id == 1 && cam->m_weightRate > 0.0f) {
                follow->m_D4 = 1;
                follow->m_A0 = g_gamePointers->playerActor->m_pos;
                follow->m_eyeGoal = cam->m_eyeGoal;
                follow->m_targetGoal = cam->m_targetGoal;
                follow->m_91 = 0;
            }
            if (cam->m_weight == 1.0f) {
                follow->m_D4 = 1;
                follow->m_A0 = g_gamePointers->playerActor->m_pos;
                follow->m_eyeGoal = m_eye;
                follow->m_91 = 0;
            }
        }
        if ((cam->m_id == 1 || cam->m_id == 4) && 0.0f > cam->m_weightRate)
            m_D1 = 1;
        if (follow != NULL && cam->m_id == 1) {
            follow->m_D4 = 0;
            m_CF = 1;
        }
        if (cam->m_weight == 1.0f)
            break;
    }
    m_CE = 0;
    m_D0 = 0;
    if (m_reset != 0)
        m_reset = 0;
}

// Flags on the current viewport's follow camera (callers in other files).
// PON_TEST: ret=void poke=0x002EEC5C:0x4C000000 poke=0x4C0002AC:0x4C800000 stub=0x00054C97:{0|0x4D000000}
PON_FUNC(0x00055425) void FollowCamera_SetFlag8F() {
    CFollowCamera2* follow = (CFollowCamera2*)g_viewport->camera.blender->FindCamera(0, false, 0.0f);
    if (follow != NULL)
        follow->m_8F = 1;
}

// PON_TEST: ret=void poke=0x002EEC5C:0x4C000000 poke=0x4C0002AC:0x4C800000 stub=0x00054C97:{0|0x4D000000}
PON_FUNC(0x0005544B) void FollowCamera_SetFlagEF() {
    CFollowCamera2* follow = (CFollowCamera2*)g_viewport->camera.blender->FindCamera(0, false, 0.0f);
    if (follow != NULL)
        follow->m_EF = 1;
}

// ==== CFollowCamera2 (1/2) ===================================================================
// Spring and damping of the follow camera while it holds a fight focus.
PON_DATA(0x002CF824) f32 g_followCamLockedDamping = 0.7f;
PON_DATA(0x002CF828) f32 g_followCamLockedSpring = 0.07f;
// The default field of view (degrees); also read by CTrackTriggerCamera.
PON_DATA(0x002CF6E0) f32 g_cameraDefaultFov = 45.0f;

// MSVC's `vector constructor iterator` (runtime helper, stdcall) and the empty
// constructor it is given (shared code: returns this).
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
void EmptyCtor_000FA33B();
PON_REF(0x000FA33B, &EmptyCtor_000FA33B);

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000547C4) FollowCameraSettings::FollowCameraSettings() {
    VectorConstructorIterator_00011087(m_keys, sizeof(Key), 6, (void*)&EmptyCtor_000FA33B);
    m_holdFrames = 0;
    m_radius = 400.0f;
    m_1C = 300.0f;
    m_20 = 300.0f;
    m_24 = 150.0f;
    m_30 = 90;
    m_stickTimer = 90;
    m_DC = 1;
    m_stickUsed = 1;
    m_focusActive = 0;
    m_28 = 0.0f;
    m_10.x = 0.0f;
    m_10.y = 0.0f;
    m_10.z = 0.0f;
}

// PON_TEST: conv=thiscall args=ptr,int,float,float ret=ptr
PON_FUNC(0x0005487F) CFollowCamera2::CFollowCamera2(CCamBlender* blender, s32 id, f32 blend, f32 priority)
    : CBaseCamera(blender, id, blend, priority) {
    m_BC = 1000.0f;
    m_9C = 350.0f;
    m_8D = 0;
    m_91 = 0;
    m_8F = 0;
    m_92 = 0;
    m_90 = 0;
    m_94 = 0;
    m_96 = 0;
    m_C0 = 0;
    m_fovFrames = 0;
    m_E0 = 0;
    m_rollFrames = 0;
    m_EC = 0;
    m_104 = 0;
    m_97 = 0;
    m_ED = 0;
    m_8C = 1;
    m_8E = 1;
    m_F4 = 1;
    m_AC.x = 0.0f;
    m_AC.y = 0.0f;
    m_AC.z = 0.0f;
    m_108 = 0;
    m_EF = 0;
    m_98 = 0;
}

// The empty statement keeps the vftable store MSVC makes.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0004D8EC) CFollowCamera2::~CFollowCamera2() {
    ;
}

// PON_TEST: conv=thiscall ret=double poke=0x4F0002EC:{0|0|1} poke=0x4F0001EE:{0|1|0x100}
PON_FUNC(0x0004D8F7) x87 CFollowCamera2::GetSpring() {
    if (m_settings.m_holdFrames != 0)
        return g_followCamLockedSpring;
    if (m_EE) {
        m_EE = 0;
        return 1.0f;
    }
    return 0.15f;
}

// PON_TEST: conv=thiscall ret=double poke=0x4F0002EC:{0|0|1} poke=0x4F0001EE:{0|1|0x100}
PON_FUNC(0x0004D922) x87 CFollowCamera2::GetDamping() {
    if (m_settings.m_holdFrames != 0)
        return g_followCamLockedDamping;
    if (m_EE)
        return 1.0f;
    return 0.8f;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0004D949) void CFollowCamera2::ResetFov() {
    m_fovFrames = 0;
    m_E0 = 0;
    m_fovGoal = g_cameraDefaultFov;
}

// PON_TEST: conv=thiscall args=float,int ret=void
PON_FUNC(0x0004D968) void CFollowCamera2::SetFov(f32 fov, s32 frames) {
    m_fovTarget = fov;
    m_fovFrames = frames;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0004D983) void CFollowCamera2::ResetRoll() {
    m_rollFrames = 0;
    m_EC = 0;
    m_rollGoal = 0.0f;
}

// PON_TEST: conv=thiscall args=float,int ret=void
PON_FUNC(0x0004D99D) void CFollowCamera2::SetRoll(f32 roll, s32 frames) {
    m_rollTarget = roll;
    m_rollFrames = frames;
}

// ==== CTargetLockCamera (1/2) ================================================================
// The follow camera's eye goal on a reset is (0, 250, -this) in the player's
// frame (CFollowCamera2::Update); it keeps |this| from its pivot.
PON_DATA(0x002CF6B8) f32 g_followCamDistance = -500.0f;

// PON_TEST: conv=thiscall args=ptr,int,float,float ret=ptr stub=0x0004E76A:this
PON_FUNC(0x0004E8E1) CTargetLockCamera::CTargetLockCamera(CCamBlender* blender, s32 id, f32 blend, f32 priority)
    : CBaseCamera(blender, id, blend, priority) {
    Reset(0, 0);
}

// Clears the lock state of the player's actor.
// PON_TEST: conv=thiscall ret=void poke=0x002EEC54:{0|0x4C000000|0x4C000000} poke=0x4C000144:{0|0x4C800000|0x4C800000}
// PON_TEST: poke=0x4C8003E0:{0|0x4D000000|0x4D000000}
PON_FUNC(0x0004E917) CTargetLockCamera::~CTargetLockCamera() {
    if (g_gamePointers != NULL && g_gamePointers->playerActor != NULL && g_gamePointers->playerActor->m_lock != NULL) {
        g_gamePointers->playerActor->m_lock->m_6C = 0;
        g_gamePointers->playerActor->m_lock->m_70 = 0;
    }
}

// PON_TEST: conv=thiscall ret=double
PON_FUNC(0x0004E958) x87 CTargetLockCamera::GetDamping() {
    return 0.2f;
}

// Starts from the blender's current view; the distance is the current one,
// limited to -100..100 around g_followCamDistance (both arguments unused).
// PON_TEST: conv=thiscall args=int,int ret=void poke=0x4F00010C:0x40800100
// PON_TEST: poke=0x002CF6B8:{0xC3FA0000|0|0x42C80000|0x43480000|0xC2C80000}
PON_FUNC(0x0004E76A) void CTargetLockCamera::Reset(s32 a1, s32 a2) {
    m_C4 = 0;
    m_B8.x = 0.0f;
    m_B8.y = 0.0f;
    m_B8.z = 0.0f;
    m_targetGoal = m_blender->m_target;
    m_eyeGoal = m_blender->m_eye;
    m_fovGoal = g_cameraDefaultFov;
    m_8D.x = 0.0f;
    m_8D.y = 0.0f;
    m_8D.z = 0.0f;
    m_99 = 0;
    m_D4 = 0;
    m_B4 = 0;
    Vec3 d;
    d.x = m_targetGoal.x - m_blender->m_eye.x;
    d.y = m_targetGoal.y - m_blender->m_eye.y;
    d.z = m_targetGoal.z - m_blender->m_eye.z;
    f32 dist = (f32)Vec3_Length_00019E36(&d);
    f32 lo = -100.0f - g_followCamDistance;
    f32 hi = 100.0f - g_followCamDistance;
    f32 v = dist > lo ? dist : lo;
    m_distance = v > hi ? hi : (dist > lo ? dist : lo);
    m_9A.z = 0.0f;
    m_9A.y = 0.0f;
    m_9A.x = 0.0f;
    m_9A.w = 1.0f;
    m_D9 = 0;
    m_D8 = 1;
    m_AC = 100;
    m_C8 = 0.0f;
    m_CC = 0.0f;
    m_D0 = 1;
}

// Ends the lock: fades out over `frames` updates and clears the player's lock
// state, or (frames 0) stops the fade at once.
// PON_TEST: conv=thiscall args={0|1|5|-3} ret=void poke=0x4F00010C:0x40800100 poke=0x002EEC54:0x4C000000
// PON_TEST: poke=0x4C000144:0x4C800000
PON_FUNC(0x0004E95F) void CTargetLockCamera::Release(s32 frames) {
    m_blender->m_D1 = 1;
    m_B4 = 0;
    *Viewport_FixedDt(g_viewport) = 0;
    if (frames != 0) {
        g_gamePointers->playerActor->m_flags88 &= ~0x400;
        g_gamePointers->playerActor->m_lock = NULL;
        g_gamePointers->playerActor->m_3E4 = 0;
        m_weightRate = -1.0f / (f32)frames;
    } else {
        m_weightRate = -999999.0f;
    }
}

// ==== CAnimScriptEventCamera (1/2) ==========================================================
// PON_TEST: conv=thiscall args=ptr,int,float,float ret=ptr
PON_FUNC(0x0004EA89) CAnimScriptEventCamera::CAnimScriptEventCamera(CCamBlender* blender, s32 id, f32 blend,
                                                                    f32 priority)
    : CBaseCamera(blender, id, blend, priority) {
}

// The empty statement keeps the vftable store MSVC makes.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0004EAB2) CAnimScriptEventCamera::~CAnimScriptEventCamera() {
    ;
}

// PON_TEST: conv=thiscall ret=double
PON_FUNC(0x0004EABD) x87 CAnimScriptEventCamera::GetSpring() {
    return m_spring;
}

// PON_TEST: conv=thiscall ret=double
PON_FUNC(0x0004EAC4) x87 CAnimScriptEventCamera::GetDamping() {
    return m_damping;
}

// ==== CSpecialMoveCamLinkUp (1/2) =============================================================
// Tunables (the link-up camera's offsets and the nudge distance).
PON_DATA(0x002CF6BC) f32 g_linkUpNudge = 15.0f;
PON_DATA(0x002CF6CC) f32 g_linkUpHeight = 200.0f;
PON_DATA(0x002CF6D0) f32 g_linkUpDistance = 250.0f;
PON_DATA(0x002CF854) f32 g_linkUpE5Y = 150.0f;
PON_DATA(0x002CF858) f32 g_linkUpE5Z = -100.0f;

// Mat4 * point, returning the Vec3 by value (another file; thiscall with the
// result pointer first, returned in EAX).
Vec3* __thiscall Mat4_TransformPoint_00038AF6(const Mat4* m, Vec3* result, const Vec3* v);
PON_REF(0x00038AF6, &Mat4_TransformPoint_00038AF6);

// "player": gamepointers 0x4C000000, the player's actor 0x4C800000 with its AI
// at 0x4CC00000 (+0x340/+0x348) and brain at 0x4CD00000.
// PON_FIXTURE player: poke=0x002EEC54:0x4C000000 poke=0x4C000144:0x4C800000 poke=0x4C800178:0x4CC00000
// PON_FIXTURE player: poke=0x4C80016C:0x4CD00000 poke=0x4CC00340:{0x3F800000|0|0xBF000000} poke=0x4CC00348:{0|0x3F800000|0x3F000000}
// PON_TEST: conv=thiscall args=ptr,int,float,float ret=ptr use=player execute=0x00023E46
PON_FUNC(0x0004EACB) CSpecialMoveCamLinkUp::CSpecialMoveCamLinkUp(CCamBlender* blender, s32 id, f32 blend,
                                                                  f32 priority)
    : CBaseCamera(blender, id, blend, priority) {
    m_ended = 0;
    m_fovGoal = g_cameraDefaultFov;
    SX2ActorAI* ai = g_gamePointers->playerActor->m_ai;
    f32 ax = ai->m_340;
    f32 az = ai->m_348;
    m_D9.x = 0.0f;
    m_D9.y = 0.0f;
    m_D9.z = 0.0f;
    f32 x = g_linkUpDistance * ax;
    f32 y = g_linkUpHeight;
    f32 z = g_linkUpDistance * az;
    m_eyeOffset.x = x;
    m_eyeOffset.y = y;
    m_eyeOffset.z = z;
    m_C5 = 0;
    m_F1 = 0;
    m_F2 = 0;
    m_swing = 0.0f;
    m_B0 = blender->m_eye;
    m_anchor = g_gamePointers->playerActor->m_pos;
    Vec3 d;
    d.x = x;
    d.z = z;
    d.y = y;
    m_CC = 1;
    d.Normalize_00023E46();
    m_164.x = d.x * -6000.0f;
    m_164.y = d.y * -6000.0f;
    m_164.z = d.z * -6000.0f;
    m_F4 = 0.0f;
    m_F8 = 1;
    m_FC = 0;
    m_104 = 0;
    m_100 = 0;
    m_108 = 0.0f;
    m_10C = 0.0f;
    m_110 = 0;
    m_111 = g_gamePointers->playerActor->m_pos;
    m_11D = *ActorMatrix(g_gamePointers->playerActor);
    m_160 = 6000.0f;
    m_170.x = 0.0f;
    m_170.y = 0.0f;
    m_170.z = 0.0f;
    m_17C = 0;
    m_aim.x = 0.0f;
    m_aim.y = g_linkUpE5Y;
    m_aim.z = g_linkUpE5Z;
}

// The empty statement keeps the vftable store MSVC makes.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0004ED13) CSpecialMoveCamLinkUp::~CSpecialMoveCamLinkUp() {
    ;
}

// PON_TEST: conv=thiscall ret=double poke=0x4F000200:{0|1|0x100}
PON_FUNC(0x0004ED1E) x87 CSpecialMoveCamLinkUp::GetSpring() {
    if (m_100) {
        m_100 = 0;
        return 1.0f;
    }
    return 0.15f;
}

// PON_TEST: conv=thiscall ret=double poke=0x4F000200:{0|1|0x100}
PON_FUNC(0x0004ED3A) x87 CSpecialMoveCamLinkUp::GetDamping() {
    if (m_100)
        return 1.0f;
    return 0.9f;
}

// Moves the eye goal by g_linkUpNudge along the camera's view direction (x/z)
// and fades out over `frames` updates; the first time also the eye offset and
// a reset.
// PON_TEST: conv=thiscall args={1|4|-2} ret=void poke=0x002EF590:0x4E800000 poke=0x4E800240:{0x3F000000|0xBF000000}
// PON_TEST: poke=0x4E800260:{0x3F000000|0xBF000000} poke=0x4F0001C4:{0|1|0x100} poke=0x4F00010C:0x40800100
PON_FUNC(0x0004E9DF) void CSpecialMoveCamLinkUp::Nudge(s32 frames) {
    f32 m10 = g_viewport_002EF590->camera.matrix.m[10];
    f32 m2 = g_viewport_002EF590->camera.matrix.m[2];
    m_eyeGoal.x = g_linkUpNudge * m10 + m_eyeGoal.x;
    m_eyeGoal.z = g_linkUpNudge * m2 + m_eyeGoal.z;
    if (!m_ended) {
        m_blender->m_reset = 1;
        m_ended = 1;
        m_eyeOffset.x = g_linkUpNudge * m10 + m_eyeOffset.x;
        m_eyeOffset.z = g_linkUpNudge * m2 + m_eyeOffset.z;
    }
    m_weightRate = -1.0f / (f32)frames;
}

// Fades out over `frames` updates; the first time also places the player's
// brain target 140 up and 500 back in the player's frame and resets the view.
// PON_TEST: conv=thiscall args={1|4|-2} ret=void poke=0x4F0001C4:{0|1|0x100} poke=0x4F00010C:0x40800100 use=player
PON_FUNC(0x0004ED51) void CSpecialMoveCamLinkUp::End(s32 frames) {
    if (!m_ended) {
        m_blender->m_reset = 1;
        m_ended = 1;
        SX2Actor* player = g_gamePointers->playerActor;
        Vec3 offset;
        offset.x = 0.0f;
        offset.y = 140.0f;
        offset.z = -500.0f;
        Vec3 result;
        Mat4 m(*ActorMatrix(player));
        Vec3* p = Mat4_TransformPoint_00038AF6(&m, &result, &offset);
        player->m_brain->m_334 = *p;
        g_pPlayer->m_11C = true;
        m_blender->m_DC = 0;
        m_blender->m_CD = 0;
    }
    m_weightRate = -1.0f / (f32)frames;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0004EE1A) void CSpecialMoveCamLinkUp::ClearC5() {
    m_C5 = 0;
}

// ==== CFlightCam (1/2) =======================================================================
// Tunables (CFlightCam::SetupTunables, CFlightCam::SetTunable 0-11).
PON_DATA(0x002CF868) f32 g_flight868 = 40.0f;
PON_DATA(0x002CF86C) f32 g_flight86C = 600.0f;     // tunable 0
PON_DATA(0x002CF870) f32 g_flightSpring = 0.25f;   // tunable 2
PON_DATA(0x002CF874) f32 g_flightDamping = 0.8f;   // tunable 3
PON_DATA(0x002CF878) f32 g_flight878 = 2.0f;       // tunable 4
PON_DATA(0x002CF87C) f32 g_flight87C = 1.0f;       // tunable 5
PON_DATA(0x002CF880) f32 g_flight880 = 250.0f;     // tunable 6
PON_DATA(0x002CF884) f32 g_flight884 = 500.0f;     // tunable 7
PON_DATA(0x002CF888) f32 g_flight888 = 25.0f;      // tunable 8
PON_DATA(0x002CF88C) f32 g_flight88C = 100.0f;     // tunable 9
PON_DATA(0x002CF890) f32 g_flight890 = 500.0f;     // tunable 10
PON_DATA(0x002CF894) f32 g_flight894 = 150.0f;     // tunable 11
PON_DATA(0x002F39AC) f32 g_flight39AC;             // tunable 1 (.bss)

// gamepointers+0x44C: flight flags (0x10000, 0x20000, 0x200000 used here; not
// named in GamePointers.h).
static inline u32* FlightFlags() {
    return (u32*)((u8*)g_gamePointers + 0x44C);
}

// PON_TEST: conv=thiscall args=ptr,int,float,float ret=ptr
PON_FUNC(0x0004EE22) CFlightCam::CFlightCam(CCamBlender* blender, s32 id, f32 blend, f32 priority)
    : CBaseCamera(blender, id, blend, priority) {
    m_C8 = 0;
    m_time = -1.0f;
    m_speed = 0.0f;
    m_ended = 0;
    m_C3 = 1;
    m_C0 = 1;
    m_C1 = 1;
    m_speedTarget = 1.0f;
    m_speedStep = 0.01f;
    m_D8 = 1.0f;
    m_F4 = 1.0f;
    m_fovGoal = g_cameraDefaultFov;
}

// The empty statement keeps the vftable store MSVC makes.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0004EEC9) CFlightCam::~CFlightCam() {
    ;
}

// Sets the fov (-1: the default 45, clearing m_F0) at once or over `frames`.
// PON_TEST: conv=thiscall args={0xBF800000|0x42200000|0x7FC00000|0},{0|0|10} ret=void
PON_FUNC(0x0004EED4) void CFlightCam::SetFov(f32 fov, s32 frames) {
    if (fov == -1.0f) {
        fov = 45.0f;
        m_F0 = 0;
    }
    if (frames == 0) {
        m_fovGoal = fov;
    } else {
        m_fovTarget = fov;
        m_fovFrames = frames;
    }
}

// PON_TEST: ret=void poke=0x002EEC54:0x4C000000 poke=0x4C00044C:{0|0x10000|0x30000|0x20000}
PON_FUNC(0x0004EF19) void CFlightCam::SetupTunables() {
    u32 flags = *FlightFlags();
    if (flags & 0x10000) {
        g_flight86C = 220.0f;
        if (flags & 0x20000)
            g_flight86C = 15.0f;
        g_flight868 = 10.0f;
    } else {
        g_flight86C = 300.0f;
        g_flight868 = 15.0f;
    }
    g_flightSpring = 0.5f;
    g_flightDamping = 0.8f;
}

// The length of a curve: its last key's time (or its entry count).
static inline f32 CamCurve_Duration(const CamCurve* c) {
    if (c->flags & 1)
        return (f32)c->count;
    return c->keys[c->count - 1].time;
}

// Starts path `path` of the level at `time`; false without paths.
// "paths": the level's paths at 0x4D000000 (path 1 at 0x4D0000E0) with curves
// of 1-3 keys (keys at 0x4D800000, times 1..6) or plain counts.
// PON_FIXTURE paths: poke=0x002EEC54:0x4C000000 poke=0x4C00013C:0x4C400000 poke=0x4C4000A0:{0|0x4D000000|0x4D000000}
// PON_FIXTURE paths: poke=0x4D000110:{0|1} poke=0x4D000118:{1|2|3} poke=0x4D00011C:0x4D800000
// PON_FIXTURE paths: poke=0x4D000140:{0|1} poke=0x4D000148:{2|3} poke=0x4D00014C:0x4D800000
// PON_FIXTURE paths: poke=0x4D000120:{0|1} poke=0x4D000128:{1|2} poke=0x4D00012C:0x4D80001C
// PON_FIXTURE paths: poke=0x4D000150:{0|1} poke=0x4D000158:{1|3} poke=0x4D00015C:0x4D800000
// PON_FIXTURE paths: poke=0x4D000130:{0|1} poke=0x4D000138:{3|1} poke=0x4D00013C:0x4D800000
// PON_FIXTURE paths: poke=0x4D000160:{0|1} poke=0x4D000168:{2|1} poke=0x4D00016C:0x4D80001C
// PON_FIXTURE paths: poke=0x4D000180:{0|1} poke=0x4D000188:{3|7} poke=0x4D00018C:0x4D800000
// PON_FIXTURE paths: poke=0x4D800000:0x3F800000 poke=0x4D80001C:{0x40000000|0x40C00000} poke=0x4D800038:{0x40400000|0x40800000}
// PON_FIXTURE paths: poke=0x4D800054:0x40A00000
// PON_TEST: conv=thiscall args={1|1|0},float ret=bool use=paths poke=0x4C00044C:{0|0xFFFFFFFF}
PON_FUNC(0x0004EF9D) bool CFlightCam::Start(s32 path, f32 time) {
    SetupTunables();
    m_path = &g_gamePointers->m_13C->m_camPaths[path];
    *FlightFlags() &= 0xFFDFCFFF;
    m_rollMode = 0;
    m_E4 = 0;
    m_rollGoal = 0.0f;
    m_DC = 0.0f;
    m_F0 = 0;
    m_fovTarget = 45.0f;
    m_fovFrames = 0;
    m_9C.x = 0.0f;
    m_9C.y = 0.0f;
    m_9C.z = 0.0f;
    m_up.x = 0.0f;
    m_up.y = 0.0f;
    m_up.z = 0.0f;
    m_B4.x = 0.0f;
    m_B4.y = 0.0f;
    m_B4.z = 0.0f;
    m_pitch.SetIdentity();
    CamPath* p = m_path;
    if (p == NULL)
        return false;
    m_startTime = time;
    m_time = time;
    m_C0 = 1;
    m_duration = 0.0f;
    for (s32 i = 0; i < 3; i++) {
        f32 d = CamCurve_Duration(&p->curves[i]);
        if (d > m_duration)
            m_duration = d;
        d = CamCurve_Duration(&p->curves[i + 3]);
        if (d > m_duration)
            m_duration = d;
    }
    f32 d = CamCurve_Duration(&p->curves[7]);
    if (d > m_duration)
        m_duration = d;
    return true;
}

// PON_TEST: conv=thiscall ret=double poke=0x002EEC54:0x4C000000 poke=0x4C00044C:{0|0x200000|0xFFDFFFFF}
PON_FUNC(0x0004F138) x87 CFlightCam::GetSpring() {
    if (*FlightFlags() & 0x200000)
        return 1.0f;
    return g_flightSpring;
}

// PON_TEST: conv=thiscall ret=double
PON_FUNC(0x0004F154) x87 CFlightCam::GetDamping() {
    return g_flightDamping;
}

// Sets the speed to percent / 100 (0..3) at once, or ramps to it over `frames`.
// PON_TEST: conv=thiscall args={0|50|100|250|400|-20},{0|0|3|-4} ret=void
PON_FUNC(0x0004F3F9) void CFlightCam::SetSpeed(s32 percent, s32 frames) {
    f32 v = (f32)percent * 0.01f;
    if (v > 3.0f)
        v = 3.0f;
    if (0.0f > v)
        v = 0.0f;
    if (frames == 0) {
        m_speed = v;
        m_speedStep = 0.0f;
    } else {
        m_speedStep = (f32)fabs((double)(((x87)v - m_speedTarget) / (x87)frames));
    }
    m_speedTarget = v;
}

// Jumps to `time` when it lies in the path's start..duration.
// PON_TEST: conv=thiscall args={0|1|5|10|-1} ret=void poke=0x4F000190:{0|0x40000000} poke=0x4F000198:{0x40A00000|0x41200000}
PON_FUNC(0x0004F47E) void CFlightCam::SetTime(s32 time) {
    f32 t = (f32)time;
    if (m_startTime > t || t > m_duration)
        return;
    m_time = t;
}

// PON_TEST: args=ptr,ptr ret=ptr poke=0x40100100:{0|1|3}
PON_FUNC(0x0004F4A5) u8* CamCurve_Fixup(u8* data, CamCurve* curve) {
    curve->keys = (CamKey*)data;
    if (curve->flags & 1)
        return data + curve->count * 4;
    return data + curve->count * sizeof(CamKey);
}

// PON_TEST: args=ptr,ptr ret=ptr poke=0x40100120:{0|1|3} execute=0x0004F4A5
PON_FUNC(0x0004F4C2) u8* CamPath_Fixup(u8* data, CamPath* path) {
    for (s32 i = 0; i < 8; i++)
        data = CamCurve_Fixup(data, &path->curves[i]);
    if (path->m_20 & 1) {
        data = CamCurve_Fixup(data, &path->curves[9]);
        data = CamCurve_Fixup(data, &path->curves[10]);
    }
    return data;
}

// Time from key `from` to key `to`; a `to` not after `from` counts from the
// start again after the last key.
// PON_TEST: args={0|1|2},{0|1|2},ptr ret=float poke=0x4020010C:0x4D800000 poke=0x40200108:3
// PON_TEST: poke=0x4D800000:{0x3F800000|0} poke=0x4D80001C:{0x40000000|0x40400000} poke=0x4D800038:0x40C00000
PON_FUNC(0x0004F549) x87 CamCurve_TimeBetween(s32 from, s32 to, CamCurve* curve) {
    CamKey* keys = curve->keys;
    f32 a = keys[from].time;
    f32 b = keys[to].time;
    if (!(to > from))
        b = b - keys[0].time + keys[curve->count - 1].time;
    f32 r = b - a;
    return r;
}

// Sets the roll mode; mode 0 also levels the roll goal.
// PON_TEST: conv=thiscall args={0|1|2} ret=void
PON_FUNC(0x0004F58F) void CFlightCam::SetRollMode(s32 mode) {
    m_DC = 0.0f;
    m_E4 = 0;
    m_rollMode = mode;
    if (mode == 0)
        m_rollGoal = 0.0f;
}

// Sets tunable `index` (0-11) for all flight cameras.
// PON_TEST: conv=thiscall args={0|1|2|3|4|5|6|7|8|9|10|11|12|-1},float ret=void seeds=128
PON_FUNC(0x0004F5BA) void CFlightCam::SetTunable(s32 index, f32 value) {
    switch (index) {
    case 0: g_flight86C = value; break;
    case 1: g_flight39AC = value; break;
    case 2: g_flightSpring = value; break;
    case 3: g_flightDamping = value; break;
    case 4: g_flight878 = value; break;
    case 5: g_flight87C = value; break;
    case 6: g_flight880 = value; break;
    case 7: g_flight884 = value; break;
    case 8: g_flight888 = value; break;
    case 9: g_flight88C = value; break;
    case 10: g_flight890 = value; break;
    case 11: g_flight894 = value; break;
    }
}

// Fades out over `frames` updates (the first time also resets the view).
// PON_TEST: conv=thiscall args={1|4|-2} ret=void poke=0x4F0001C2:{0|1|0x100} poke=0x4F00010C:0x40800100
PON_FUNC(0x0004F6BF) void CFlightCam::End(s32 frames) {
    if (!m_ended) {
        m_blender->m_reset = 1;
        m_ended = 1;
    }
    m_weightRate = -1.0f / (f32)frames;
}

// ==== CTurretCam (1/2) =======================================================================
PON_DATA(0x002CF8DC) f32 g_turretSpring = 0.1f;

// PON_TEST: conv=thiscall args=ptr,int,float,float ret=ptr
PON_FUNC(0x0004F6F4) CTurretCam::CTurretCam(CCamBlender* blender, s32 id, f32 blend, f32 priority)
    : CBaseCamera(blender, id, blend, priority) {
    m_8C = 0;
    m_8D.x = 0.0f;
    m_8D.y = 0.0f;
    m_8D.z = 0.0f;
    m_118 = -1;
    m_pitch = 0.0f;
    m_yaw = 0.0f;
    m_F0 = 0.0f;
    m_F4 = 0.0f;
    m_F8 = 0.0f;
    m_zoom = 0.0f;
    m_108 = 90.0f;
    m_10C = 600.0f;
    m_110 = 90.0f;
    m_104 = 0.0f;
    m_114 = 0.0f;
    m_11C = 0;
    m_collider = NULL;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000220:{0|0x4D000000}
PON_FUNC(0x0004F7B7) CTurretCam::~CTurretCam() {
    if (m_collider != NULL)
        SX3Collide_Destroy(m_collider);
    m_collider = NULL;
}

// PON_TEST: conv=thiscall ret=double
PON_FUNC(0x0004F802) x87 CTurretCam::GetSpring() {
    return g_turretSpring;
}

// Identical code was folded into this function: CTargetLockCamera::GetSpring,
// CRimCamera's slots 1 and 2, slots of two other vftables (0x002AD68C,
// 0x002AD8F4) and a platform callback (0x000A7D58).
// PON_TEST: conv=thiscall ret=double
PON_FUNC(0x0004F809) x87 CTurretCam::GetDamping() {
    return 1.0f;
}

x87 CTargetLockCamera::GetSpring() {   // folded into 0x0004F809
    return 1.0f;
}

// ==== CRimCamera =============================================================================
// PON_TEST: conv=thiscall args=ptr,int,float,float ret=ptr
PON_FUNC(0x0004F810) CRimCamera::CRimCamera(CCamBlender* blender, s32 id, f32 blend, f32 priority)
    : CBaseCamera(blender, id, blend, priority) {
    m_8C = 0;
    m_98 = 0;
    m_9C = 0;
    m_A2 = 0;
    m_A3 = 0;
}

// No vftable store (and an empty body here makes clang skip it too): the
// original jumps straight to ~CBaseCamera, as for an implicit destructor.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00054860) CRimCamera::~CRimCamera() {
}

x87 CRimCamera::GetDamping() {   // folded into 0x0004F809
    return 1.0f;
}

x87 CRimCamera::GetSpring() {    // folded into 0x0004F809
    return 1.0f;
}

// ==== CBaseCamera helpers ====================================================================
PON_DATA(0x002CF71C) f32 g_probeVelocityScale = 0.5f;

// out = from + unit(to - from) * |to - from| * t.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,{0|0x3F000000|0x3F800000|0x40000000} ret=void execute=0x00023E46
PON_FUNC(0x0004DBEB) void CBaseCamera::MoveTowards(const Vec3* from, const Vec3* to, Vec3* out, f32 t) {
    Vec3 d;
    d.x = to->x - from->x;
    d.y = to->y - from->y;
    d.z = to->z - from->z;
    f32 length = (f32)Vec3_Length_00019E36(&d);
    d.Normalize_00023E46();
    f32 s = length * t;
    out->x = from->x + d.x * s;
    out->y = d.y * s + from->y;
    out->z = from->z + d.z * s;
}

// Sweeps a ray from *start along *step (a short step, up to 1.1, is first
// scaled by scale + lift; a zero scale gives up). On a hit, *out (and *out2)
// become the hit point minus the step, lifted towards floor->y by 70% when
// below it, and *velocity gets g_probeVelocityScale of the change of *out.
// With out2 and fromOut2 the ray starts 1 below out2->y.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,{0|0x40A00000},{0|0|0x3F000000|0x3F800000},int,int,float,{0|0x40C00000},{0|0x40E00000},bool
// PON_TEST: ret=bool stub=0x00047263:{0|0x4D000000|0x4D000000|0x4D000000} poke=0x4D0000BC:{1|1|0}
// PON_TEST: poke=0x40100100:{0|0x3F800000|0x40000000} poke=0x40100104:{0|0x3F000000} poke=0x40C00104:{0|0x44000000|0xC4000000}
PON_FUNC(0x0004DC89) u8 CBaseCamera::ProbeStep(const Vec3* start, const Vec3* step, Vec3* out, Vec3* velocity,
                                                 f32 scale, s32 a6, s32 a7, f32 lift, const Vec3* floor, Vec3* out2,
                                                 bool fromOut2) {
    Vec3 from = *start;
    Vec3 d = *step;
    if (!(Vec3_Length_00019E36(step) > 1.1f)) {
        if (scale == 0.0f)
            return false;
        f32 k = scale + lift;
        d.x = d.x * k;
        d.y = k * d.y;
        d.z = d.z * k;
    }
    Vec3 to;
    to.x = start->x + d.x;
    to.y = start->y + d.y;
    to.z = start->z + d.z;
    if (out2 != NULL && fromOut2)
        from.y = out2->y - 1.0f;
    SX3Collide* c = SX3Collide_Sweep13_00047263(&from, &to, 0.0f, 0, 0, 0, NULL, 0xF000, 0x401000, 0, 0, 0, 0);
    // observed: the hit position's address (c + 0x64) is tested as well.
    if (c == NULL || !(c->flags & 1) || (u32)c + 0x64 == 0)
        return false;
    Vec3* hit = &c->firstHitPos;
    f32 oldX = out->x, oldY = out->y, oldZ = out->z;
    f32 x = hit->x - d.x;
    f32 y = hit->y - (d.y - lift);
    f32 z = hit->z - d.z;
    if (floor != NULL && floor->y > y)
        y = (f32)(((x87)floor->y - y) * 0.7 + y);
    out->x = x;
    out->y = y;
    out->z = z;
    if (out2 != NULL) {
        out2->x = x;
        out2->y = y;
        out2->z = z;
    }
    if (velocity != NULL) {
        f32 k = g_probeVelocityScale;
        velocity->x = (out->x - oldX) * k + velocity->x;
        velocity->y = velocity->y + (out->y - oldY) * k;
        velocity->z = velocity->z + (out->z - oldZ) * k;
    }
    return true;
}

// ==== CFollowCamera2 (2/2) ===================================================================
// Distances (KeepDistance): within g_followCamMinDistance of the actor for
// more than 15 (actor AI flag 4) or 60 updates, the eye goal is moved back to
// g_followCamBackOff * g_followCamMinDistance.
PON_DATA(0x002CF834) f32 g_followCamMinDistance = 200.0f;
PON_DATA(0x002CF838) f32 g_followCamBackOff = 2.5f;
PON_DATA(0x002CF83C) s32 g_followCamWaitShort = 15;
PON_DATA(0x002CF840) s32 g_followCamWaitLong = 60;
PON_DATA(0x002F39A8) f32 g_followCamHeightOffset;   // subtracted from the eye height (.bss)

// PON_TEST: conv=thiscall args={0x40000100},ptr,bool ret=void use=player poke=0x4000051C:0x4C800000
// PON_TEST: poke=0x4C8000CC:{0|0x42C80000|0x44000000} poke=0x4C8000D4:{0|0x42480000} poke=0x4F00016C:{0|0x42200000}
// PON_TEST: poke=0x4F000174:{0|0x41200000} poke=0x4F000204:{0|14|59|100} poke=0x4CC005D4:{0|4}
// PON_TEST: poke=0x4F0001F0:{0|1} poke=0x4F0001F8:{0|0x3F800000} poke=0x4F000200:{0x3F800000|0}
// PON_TEST: stub=0x00047263:{0x4D000000} poke=0x4D0000BC:{0|1} execute=0x00022716,0x00023E46
PON_FUNC(0x0004D9B8) void CFollowCamera2::KeepDistance(SX2ActorAI* ai, const Vec3* pos, bool now) {
    SX2Actor* actor = ai->m_41C;
    Vec2 d;
    d.x = actor->m_pos.x - m_eyeGoal.x;
    d.y = actor->m_pos.z - m_eyeGoal.z;
    x87 length = d.Normalize_00022716();
    f32 len = (f32)length;
    if (!(g_followCamMinDistance > length)) {
        m_104 = 0;
        return;
    }
    s32 wait = (g_gamePointers->playerActor->m_ai->m_5D4 & 4) ? g_followCamWaitShort : g_followCamWaitLong;
    if (now)
        m_104 = wait;
    if (++m_104 <= wait)
        return;
    m_104 = 0;
    Vec3 goal;
    goal.x = m_eyeGoal.x;
    goal.y = m_eyeGoal.y;
    goal.z = m_eyeGoal.z;
    if (m_F0) {
        Vec3 v;
        v.x = m_F8.x;
        v.z = m_F8.z;
        v.y = 0.0f;
        v.Normalize_00023E46();
        f32 s = g_followCamBackOff * g_followCamMinDistance;
        goal.x = s * v.x + goal.x;
        goal.z = v.z * s + goal.z;
    } else {
        f32 s = len - g_followCamBackOff * g_followCamMinDistance;
        goal.x = d.x * s + goal.x;
        goal.z = d.y * s + goal.z;
    }
    goal.y = pos->y + 200.0f - g_followCamHeightOffset;
    Vec3 start;
    start.x = m_eyeGoal.x;
    start.y = m_eyeGoal.y;
    start.z = m_eyeGoal.z;
    SX3Collide* c = SX3Collide_Sweep13_00047263(&start, &goal, 0.0f, 0, 0, 0, NULL, 0xF000, 0x401000, 0, 0, 0, 0);
    if (c->flags & 1)
        return;
    m_eyeGoal.x = goal.x;
    m_eyeGoal.y = goal.y;
    m_eyeGoal.z = goal.z;
    m_eye.x = goal.x;
    m_eye.y = goal.y;
    m_eye.z = goal.z;
    m_EF = 0;
    m_91 = 0;
    m_BC = 1000.0f;
    m_94 = 0;
    m_EE = 1;
    m_95 = 0;
}

// ==== CAnimScriptEventCamera (2/2) ==========================================================
// Moves `value` 1/frames of the way towards `target` and counts down.
static inline void ScriptCam_Approach(f32* value, f32 target, s32* frames) {
    if (*frames > 0) {
        f32 n = (f32)*frames;
        f32 t = 1.0f - (n - 1.0f) / n;
        *value = t * (target - *value) + *value;
        (*frames)--;
    }
}

static inline void ScriptCam_ApproachVec(Vec3* value, const Vec3* target, s32* frames) {
    if (*frames > 0) {
        f32 n = (f32)*frames;
        f32 t = 1.0f - (n - 1.0f) / n;
        f32 dx = (target->x - value->x) * t;
        f32 dy = (target->y - value->y) * t;
        f32 dz = (target->z - value->z) * t;
        value->x = value->x + dx;
        value->y = value->y + dy;
        value->z = value->z + dz;
        (*frames)--;
    }
}

// Advances the script values, moves eye and target by their velocities and
// uses them (in the actor's frame when asked) as the goal.
// PON_TEST: conv=thiscall args=ptr,{0|1} ret=void poke=0x4F00021C:{0|1|3|-1} poke=0x4F00022C:{0|2|5}
// PON_TEST: poke=0x4F000234:{0|1|4} poke=0x4F00023C:{0|2} poke=0x4F000244:{0|3} poke=0x4F00024C:{0|1|2}
// PON_TEST: poke=0x4F0001CD:{0|1|0x100|0x101}
PON_FUNC(0x000516C8) void CAnimScriptEventCamera::Update(SX2ActorAI* ai, int reset) {
    ScriptCam_ApproachVec(&m_eyeVel, &m_eyeVelTarget, &m_eyeVelFrames);
    ScriptCam_ApproachVec(&m_targetVel, &m_targetVelTarget, &m_targetVelFrames);
    ScriptCam_Approach(&m_fovValue, m_fovTarget, &m_fovFrames);
    ScriptCam_Approach(&m_rollValue, m_rollTarget, &m_rollFrames);
    ScriptCam_Approach(&m_spring, m_springTarget, &m_springFrames);
    ScriptCam_Approach(&m_damping, m_dampingTarget, &m_dampingFrames);
    m_eyeBase.x = m_eyeBase.x + m_eyeVel.x;
    m_eyeBase.y = m_eyeVel.y + m_eyeBase.y;
    m_eyeBase.z = m_eyeVel.z + m_eyeBase.z;
    m_targetBase.x = m_targetVel.x + m_targetBase.x;
    m_targetBase.y = m_targetVel.y + m_targetBase.y;
    m_targetBase.z = m_targetVel.z + m_targetBase.z;
    m_eyeGoal = m_eyeBase;
    if (m_eyeRelative) {
        Vec3 tmp;
        m_eyeGoal = *Mat4_TransformPoint_00038AF6(&ai->m_040, &tmp, &m_eyeGoal);
    }
    m_targetGoal = m_targetBase;
    if (m_targetRelative) {
        Vec3 tmp;
        m_targetGoal = *Mat4_TransformPoint_00038AF6(&ai->m_040, &tmp, &m_targetGoal);
    }
    m_fovGoal = m_fovValue;
    m_rollGoal = m_rollValue;
    CBaseCamera::Update(ai, reset);
}

// ==== CFlightCam (2/2) =======================================================================

// gamepointers+0x4D0/+0x4DC (not named in GamePointers.h): the flight camera's
// position and pitch matrix for other code.
static inline Vec3* FlightPublishedPos() {
    return (Vec3*)((u8*)g_gamePointers + 0x4D0);
}
static inline Mat4* FlightPublishedMatrix() {
    return (Mat4*)((u8*)g_gamePointers + 0x4DC);
}
static inline s32 DebugDrawFlightCircle() {     // debugsettings+0x2C4
    return *(const s32*)((const u8*)g_debugSettings + 0x2C4);
}

// Builds the pitch matrix looking from the origin at (2000, dy, 0), dy the
// height of m_B4 above m_9C, with an up vector from the cross products MSVC
// expanded with the zero components unfolded; publishes it with m_B4 and can
// draw a circle of radius 1900 around m_B4 (18 segments of 20 degrees).
// dead: 0x0004F1C6 runs only when dy * dy + 4000000 == 0, which no float
// (NaN included) satisfies.
// argmask: Vec3::Normalize takes no stack argument; the harness's push count
// gives its call the three register saves the original pushes after its first
// instruction (`movss` ends the prologue), so those words are not compared.
// PON_TEST: conv=thiscall ret=void execute=0x00023E46 poke=0x002EEC54:0x4C000000 poke=0x002EF594:0x4C400000
// PON_TEST: argmask=0x00023E46:0:0 argmask=0x00023E46:1:0 argmask=0x00023E46:2:0
// PON_TEST: poke=0x4C400288:{0|1} poke=0x4C4002C4:{0|1} poke=0x4F0001B8:{0|0x42C80000|0xC3480000|0x7FC00000}
// PON_TEST: dead=0x0004F1C6-0x0004F1C6
PON_FUNC(0x0004F15B) void CFlightCam::UpdatePitch() {
    Vec3 target;
    target.x = 2000.0f;
    f32 dy = m_B4.y - m_9C.y;
    target.y = dy;
    target.z = 0.0f;
    Vec3 eye;
    eye.x = 0.0f;
    eye.y = 0.0f;
    eye.z = 0.0f;
    // f = eye - target
    f32 fx = -2000.0f;
    f32 fy = 0.0f - dy;
    f32 fz = 0.0f;
    if (fy * fy + 4000000.0f == 0.0f)
        fx = 1.0f;
    f32 s0 = fy * fz;
    f32 s1 = fz - fx * fz;
    f32 s2 = fx - s0;
    Vec3 up;
    up.x = s1 * fz - s2 * fy;
    up.y = s2 * fx - s0 * fz;
    up.z = fy * s0 - s1 * fx;
    up.Normalize_00023E46();
    m_pitch.LookAt(&eye, &target, &up);
    m_pitch.m[12] = 0.0f;
    m_pitch.m[13] = 0.0f;
    m_pitch.m[14] = 0.0f;
    *FlightPublishedPos() = m_B4;
    *FlightPublishedMatrix() = m_pitch;
    if (DebugDrawCameraGoal())
        DebugDraw9_00023ECD(1, 0, &m_B4, 40.0f, 40.0f, 40.0f, 0, 0, 5.0f);
    if (DebugDrawFlightCircle()) {
        f32 cx = 0.0f;
        f32 cz = 1.0f;
        Vec3 prev, pt;
        for (s32 i = 0; i <= 18; i++) {
            f32 s = (f32)sin((double)0.34906587f);
            f32 c = (f32)cos((double)0.34906587f);
            f32 nx = cz * s + cx * c;
            f32 nz = cz * c - cx * s;
            cx = nx;
            cz = nz;
            pt.x = m_B4.x + nx * 1900.0f;
            pt.y = m_B4.y;
            pt.z = m_B4.z + nz * 1900.0f;
            if (i != 0)
                DebugDraw5_00023ECD(1, &pt, &prev, 0, 5.0f);
            prev = pt;
        }
    }
    m_up = up;
}

// ==== camera path curves =====================================================================
// Cube root through the float pow (0 for 0 and NaN).
static inline f32 CubeRoot(f32 x) {
    if (x > 0.0f)
        return (f32)PowF(x, 0.33333334f);
    if (0.0f > x)
        return (f32)-PowF(0.0f - x, 0.33333334f);
    return 0.0f;
}

// The real roots of a cubic (Cardano, the classic Graphics Gems solver, in
// float with parts on the x87 stack); returns their number.
// Coefficients at 0x40000100 are chosen for one, two (double) and three roots.
// dead: 0x00052B6D (cube root of 0 in the double-root case) needs -q == 0
// with |q| >= 1e-9, impossible (a NaN q makes D NaN, which takes the last case).
// argmask: PowF takes two words; the push count also gives it the `push esi`
// register save made after the prologue.
// The CRT sqrt runs for real: a stubbed 0 makes q / sqrt(-p^3) a 0/0 NaN,
// whose sign clang does not keep (it folds -(q / r) into (-q) / r, MSVC
// negates the quotient with fchs); the real sqrt of -p^3 > 0 is never 0
// except for denormal p.
// PON_TEST: args=ptr,ptr ret=int execute=0x0004CA2D,0x001FAABC,0x001FAADB,0x00023F1D,0x001F91A8 seeds=128
// PON_TEST: dead=0x00052B6D-0x00052B6D argmask=0x0004CA2D:2:0
// PON_TEST: poke=0x40000100:{0xBF800000|0|0x3F800000|0x40C00000|0x3E800000|0xC0C00000}
// PON_TEST: poke=0x40000104:{0x41300000|0x3F800000|0|0x40400000|0xBF800000}
// PON_TEST: poke=0x40000108:{0xC0C00000|0|0xC0400000|0x40400000}
// PON_TEST: poke=0x4000010C:{0x3F800000|0x40000000|0xBF800000}
PON_FUNC(0x00052A33) s32 SolveCubic(const f32* c, f32* roots) {
    const x87 third = (x87)(1.0 / 3.0);
    f32 inv = 1.0f / c[3];
    f32 A = c[2] * inv;
    f32 B = c[1] * inv;
    f32 sqA = A * A;
    f32 p = (f32)(((x87)B - sqA * third) * third);
    f32 cubeP = p * p * p;
    f32 q = (f32)((((x87)sqA * A * (x87)(2.0 / 27.0) - (x87)B * A * third) + (x87)inv * c[0]) * (x87)0.5);
    f32 D = q * q + cubeP;
    s32 n;
    if (D > -1e-9f && 1e-9f > D) {
        if (q > -1e-9f && 1e-9f > q) {
            roots[0] = 0.0f;
            n = 1;
        } else {
            f32 u = CubeRoot(0.0f - q);
            roots[0] = u * 2.0f;
            roots[1] = 0.0f - u;
            n = 2;
        }
    } else if (0.0f > D) {
        f32 phi = (f32)(Acos_00023F1D((f32)-(q / sqrt(-(double)cubeP))) * 0.33333334f);
        x87 r = sqrt(-(double)p);
        f32 t = (f32)(r + r);
        roots[0] = (f32)(cos((double)phi) * t);
        roots[1] = (f32)-(cos((double)((x87)phi + 1.0471976f)) * t);
        roots[2] = (f32)-(cos((double)((x87)phi - 1.0471976f)) * t);
        n = 3;
    } else {
        f32 sqrtD = (f32)sqrt((double)D);
        f32 u = CubeRoot(sqrtD - q);
        f32 v = CubeRoot(sqrtD + q);
        roots[0] = (0.0f - v) + u;
        n = 1;
    }
    f32 sub = A * 0.33333334f;
    for (s32 i = 0; i < n; i++)
        roots[i] = roots[i] - sub;
    return n;
}

// Value at `t` (0..1) between keys `from` and `to`: a Hermite segment, or with
// weighted tangents a Bezier segment whose parameter is found by solving the
// time cubic (a negative weight is replaced by a third of the segment).
// "seg": keys 0 and 1 at 0x4D800000 (times 1, 3; values 2, 5), flags and
// tangents per seed; TimeBetween is stubbed.
// PON_TEST: args={0|0},{1|1},{0x40200100},{0|0x3F000000|0x3F800000|0x3E800000|0x7FC00000},ptr ret=void seeds=128
// PON_TEST: poke=0x4020010C:0x4D800000 poke=0x40200108:2 poke=0x4D800000:0x3F800000 poke=0x4D80001C:{0x40400000|0x3F800000}
// PON_TEST: poke=0x4D800004:{0|4|4} poke=0x4D800020:{0|4|4} poke=0x4D800008:0x40000000 poke=0x4D800024:0x40A00000
// PON_TEST: poke=0x4D800010:{0x3F800000|0|0xBF000000} poke=0x4D800028:{0x3F800000|0x40000000}
// PON_TEST: poke=0x4D800018:{0x3F000000|0xBF800000} poke=0x4D800030:{0xBF800000|0x3E800000}
// PON_TEST: stub=0x00052A33:{0|1|2|3} out=0x00052A33:1@0:{0x3F000000|0xBF800000} out=0x00052A33:1@4:{0x3E800000|0x40000000}
// PON_TEST: out=0x00052A33:1@8:{0x3F400000|0}
PON_FUNC(0x00052D3D) void CamCurve_Segment(s32 from, s32 to, CamCurve* curve, f32 t, f32* out) {
    f32 u = 1.0f - t;
    CamKey* k1 = &curve->keys[from];
    CamKey* k2 = &curve->keys[to];
    f32 tt = t * t;
    if (!(k1->flags & 4) && !(k2->flags & 4)) {
        x87 d = CamCurve_TimeBetween(from, to, curve) * 0.33333334f;
        x87 r = ((d * k1->outTangent + k1->value) * ((x87)t * 3.0f) + (x87)u * k1->value) * u;
        r = (r + (d * k2->inTangent + k2->value) * ((x87)tt * 3.0f)) * u;
        *out = (f32)(r + (x87)tt * t * k2->value);
        return;
    }
    f32 v1 = k1->value;
    f32 t1 = k1->time;
    f32 v2 = k2->value;
    f32 t2 = k2->time;
    f32 angle = (f32)Crt_atan_001FA81C((double)k1->outTangent);
    f32 w = k1->outWeight;
    f32 p;
    if (k1->flags & 4) {
        if (0.0f > w) {
            f32 third = (f32)(CamCurve_TimeBetween(from, to, curve) * 0.33333334f);
            x87 c = cos((double)angle);
            k1->outWeight = 0.3333f;
            w = (f32)(third / c);
        }
        p = (f32)(cos((double)angle) * w);
    } else {
        p = (f32)(CamCurve_TimeBetween(from, to, curve) * 0.33333334f);
        w = (f32)(p / cos((double)angle));
    }
    f32 x0 = p + t1;
    f32 y0 = (f32)(sin((double)angle) * w + v1);
    angle = (f32)Crt_atan_001FA81C((double)k2->inTangent);
    w = k2->inWeight;
    if (k2->flags & 4) {
        if (0.0f > w) {
            f32 third = (f32)(CamCurve_TimeBetween(from, to, curve) * 0.33333334f);
            x87 c = cos((double)angle);
            k2->inWeight = 0.3333f;
            w = (f32)(third / c);
        }
        p = (f32)(cos((double)angle) * w);
    } else {
        p = (f32)(CamCurve_TimeBetween(from, to, curve) * 0.33333334f);
        w = (f32)(p / cos((double)angle));
    }
    f32 x1 = t2 - p;
    x87 y1 = sin((double)angle) * w + v2;
    f32 dx = t2 - t1;
    f32 c[4];
    f32 cx3 = (dx - x1 * 3.0f) + x0 * 3.0f;
    f32 q = (t1 - x0 * 2.0f) + x1;
    f32 X = dx * t + t1;
    c[0] = t1 - X;
    c[1] = (x0 - t1) * 3.0f;
    c[2] = q * 3.0f;
    c[3] = cx3;
    f32 cy3 = (f32)((((x87)v2 - v1) - y1 * 3.0f) + (x87)y0 * 3.0f);
    f32 cy2 = (f32)(((x87)v1 - ((x87)y0 + y0)) + y1);
    f32 by = y0 - v1;
    f32 s;
    if (cx3 == 0.0f && q == 0.0f) {
        s = t;
    } else if (X == t1) {
        s = 0.0f;
    } else if (X == t2) {
        s = 1.0f;
    } else {
        f32 roots[3];
        s32 n = SolveCubic(c, roots);
        if (n == 1) {
            s = roots[0];
        } else {
            s = -1.0f;
            for (s32 i = 0; i < n; i++) {
                if (roots[i] >= 0.0f && 1.0f >= roots[i] && (0.0f > s || roots[i] > s))
                    s = roots[i];
            }
        }
    }
    f32 ss = s * s;
    *out = ((ss * cy2 + s * by) * 3.0f + ss * s * cy3) + v1;
}

// The curve's value at `time` (clamped to 0..10000000): linear between
// frames for plain curves, else held before the first and after the last
// key and interpolated between keys.
// PON_TEST: args={0x40200100},{0|0x3F800000|0x40000000|0x40400000|0x40C00000|0xBF800000|0x3FC00000|0x7FC00000|0x4C000000},ptr
// PON_TEST: ret=void seeds=128 poke=0x40200100:{0|1|0|0} poke=0x40200108:{3|1|0} poke=0x4020010C:0x4D800000
// PON_TEST: poke=0x40200104:{0|1|0|2} poke=0x4D800000:0x3F800000 poke=0x4D80001C:{0x40000000|0x3F800000}
// PON_TEST: poke=0x4D800038:0x40A00000 poke=0x4D800054:0x40C00000 poke=0x4D800008:0x40400000
PON_FUNC(0x0005312C) void CamCurve_Evaluate(CamCurve* curve, f32 time, f32* out) {
    if (0.0f > time)
        time = 0.0f;
    if (time > 10000000.0f)
        time = 10000000.0f;
    if (curve->flags & 1) {
        f32* v = (f32*)curve->keys;
        s32 n = curve->count;
        if (n <= 1) {
            *out = v[0];
            return;
        }
        s32 i = (s32)time;
        if (i >= n - 1) {
            *out = v[n - 1];
            return;
        }
        f32 a = v[i];
        *out = (time - (f32)i) * (v[i + 1] - a) + a;
        return;
    }
    s32 n = curve->count;
    CamKey* k = curve->keys;
    if (n < 2 || k[0].time > time) {
        *out = k[0].value;
        return;
    }
    if (time >= k[n - 1].time) {
        *out = k[n - 1].value;
        return;
    }
    s32 i = curve->startKey;
    CamKey* p = &k[i];
    for (; i < n - 1; i++, p++) {
        if (!(time < p->time) && p[1].time > time)
            break;
    }
    if (p->time == time) {
        *out = p->value;
        return;
    }
    CamCurve_Segment(i, i + 1, curve, (time - p->time) / (p[1].time - p->time), out);
}

// ==== CTurretCam (2/2) =======================================================================
// Pad state in the platform interface (struct at 0x002EEC88): the turret is
// turned by m_pitch/m_yaw (stick values +0xF8/+0xFC, axis inversion flags).
extern u32 g_platformFlags_002EED30;    // bit 0: cameras are not blended (SXCamera::Update)
PON_REF(0x002EED30, &g_platformFlags_002EED30);
extern f32 g_padStickX_002EED80;
PON_REF(0x002EED80, &g_padStickX_002EED80);
extern f32 g_padStickY_002EED84;
PON_REF(0x002EED84, &g_padStickY_002EED84);
extern s32 g_invertY_002EF5AC;          // set: +1, else -1
PON_REF(0x002EF5AC, &g_invertY_002EF5AC);
extern s32 g_invertX_002EF5B0;
PON_REF(0x002EF5B0, &g_invertX_002EF5B0);

// The AI's time scale (another file; walks the +0x684 chain), in ST0.
x87 __thiscall ActorAI_TimeScale_0002E04A(SX2ActorAI* ai);
PON_REF(0x0002E04A, &ActorAI_TimeScale_0002E04A);

PON_DATA(0x002CF9E0) f32 g_turretPitchScale = 2.5f;
PON_DATA(0x002CF9E4) f32 g_turretYawScale = 1.0f;

// The time step of the current frame: viewport+0x2B0 (SX2Game.h: dt).
static inline f32 Viewport_Dt(SXViewport* vp) {
    return *(const f32*)((const u8*)vp + 0x2B0);
}

// The last position of the actor's +0x170 object (function-local static of
// CTurretCam::Update, written out with MSVC's guard word).
PON_DATA(0x002F39C0) static Vec3 s_turretLastPos;
PON_DATA(0x002F39CC) static u32 s_turretLastPosGuard;

// Turns the turret with the pad, follows the actor's mount, aims the eye and
// target in the actor's frame and the brain's aim point along the m_A5 ray.
// "turret": ai 0x40000100 whose +0x41C actor 0x4C800000 has flags, brain
// 0x4CD00000 and a mount 0x4CE00000; the blender 0x4CA00000.
// PON_FIXTURE turret: poke=0x4000051C:0x4C800000 poke=0x4C8000A0:{0|0x1040000|0x80000|0x10C0000|0x40000}
// PON_FIXTURE turret: poke=0x4C80016C:0x4CD00000 poke=0x4C800170:{0|0x4CE00000|0x4CE00000} poke=0x4F00010C:0x4CA00000
// PON_FIXTURE turret: poke=0x002EED30:{0|1|0} poke=0x002EF5AC:{0|1} poke=0x002EF5B0:{0|1}
// PON_FIXTURE turret: poke=0x002EED80:{0|0x3F800000|0xBF800000} poke=0x002EED84:{0x3F000000|0|0xC1200000}
// PON_FIXTURE turret: poke=0x002EEC5C:0x4CB00000 poke=0x4CB002B0:{0x3F800000|0x3D088889}
// PON_FIXTURE turret: poke=0x4F0001E8:{0|0x41A00000|0xC1B00000|0x41F00000} poke=0x4F0001EC:{0|0x41E00000|0xC1E80000}
// PON_FIXTURE turret: poke=0x4F000204:{0|0x3F800000} poke=0x4F000200:{0|0x44100000|0x44200000} poke=0x4F0001F4:{0|0x43000000|0x3F800000}
// PON_FIXTURE turret: poke=0x4F0001FC:{0|0x41100000|0x3F800000} poke=0x4F000220:{0|0x4D000000} poke=0x4D0000BC:{0|1}
// PON_FIXTURE turret: poke=0x002F39CC:{0|1|0x101}
// argmask: the harness's push count gives the first call (no stack argument)
// the three register saves pushed after the `lea ebp, [esp - 0x70]` prologue.
// PON_TEST: conv=thiscall args={0|0x40000100|0x40000100|0x40000100},{0|1} ret=void use=turret seeds=128
// PON_TEST: stub=0x00046D90:{0x4D000000} argmask=0x0002E04A:0:0 argmask=0x0002E04A:1:0 argmask=0x0002E04A:2:0
PON_FUNC(0x000541C4) void CTurretCam::Update(SX2ActorAI* ai, int reset) {
    if (ai != NULL) {
        f32 dt = (f32)(ActorAI_TimeScale_0002E04A(ai) * Viewport_Dt(g_viewport));
        s32 signY = g_invertY_002EF5AC != 0 ? 1 : -1;
        s32 signX = g_invertX_002EF5B0 != 0 ? 1 : -1;
        m_pitch = (f32)signY * g_padStickY_002EED84 * 0.70125f + m_pitch;
        f32 dyaw = (f32)signX * g_padStickX_002EED80 * 0.8925f;
        f32 yaw = m_yaw - dyaw;
        f32 pitch = m_pitch;
        m_yaw = yaw;
        if (pitch > 20.0f)
            m_pitch = 20.0f;
        else if (-22.0f > pitch)
            m_pitch = -22.0f;
        if (yaw > 28.0f)
            m_yaw = 28.0f;
        else if (-28.0f > yaw)
            m_yaw = -28.0f;
        if (m_104 > 0.0f)
            ai->m_41C->m_flagsA0 &= ~0x1040000u;
        if (!(g_platformFlags_002EED30 & 1)) {
            if (ai->m_41C->m_flagsA0 & 0x1040000) {
                m_100 = m_100 + dt;
                if (m_100 >= m_10C)
                    m_100 = m_110 + m_10C;
            } else {
                m_100 = m_100 - dt;
                if (0.0f > m_100)
                    m_100 = 0.0f;
            }
            if (ai->m_41C->m_flagsA0 & 0x1040000) {
                m_F4 = dt * 4.0f + m_F4;
                if (m_F4 > 128.0f)
                    m_F4 = 128.0f;
            } else {
                m_F4 = m_F4 - dt * 2.0f;
                if (0.0f > m_F4)
                    m_F4 = 0.0f;
            }
            m_F0 = m_F0 + m_F4;
        }
        if (ai->m_41C->m_flagsA0 & 0x80000) {
            m_zoom = dt * 0.4f + m_zoom;
            if (m_zoom > 10.0f)
                m_zoom = 10.0f;
        } else {
            m_zoom = m_zoom - dt * 0.2f;
            if (0.0f > m_zoom)
                m_zoom = 0.0f;
        }
        m_fovGoal = g_cameraDefaultFov - m_zoom;
        Mat4 rot;
        rot.SetEulerDegrees(m_pitch / g_turretPitchScale, m_yaw / g_turretYawScale, 0.0f);
        SX2Actor* actor = KeepNullTest(ai->m_41C);
        if (actor != NULL && actor->m_170 != NULL) {
            if (!(s_turretLastPosGuard & 1)) {
                s_turretLastPosGuard |= 1;
                s_turretLastPos.x = 0.0f;
                s_turretLastPos.y = 0.0f;
                s_turretLastPos.z = 0.0f;
            }
            SX2Actor170* mount = ai->m_41C->m_170;
            f32 dx = mount->m_30.x - s_turretLastPos.x;
            f32 dy = mount->m_30.y - s_turretLastPos.y;
            f32 dz = mount->m_30.z - s_turretLastPos.z;
            m_eye.x = dx + m_eye.x;
            m_eye.y = m_eye.y + dy;
            m_eye.z = m_eye.z + dz;
            m_target.x = m_target.x + dx;
            m_target.y = m_target.y + dy;
            m_target.z = m_target.z + dz;
            s_turretLastPos.x = mount->m_30.x;
            s_turretLastPos.y = mount->m_30.y;
            s_turretLastPos.z = mount->m_30.z;
        }
        Vec3 v = m_blender->m_turretOffset;
        Vec3 tmp;
        if (ai->m_41C->m_flagsA0 & 0x80000)
            rot.RotateVector(&v, &v);
        m_eyeGoal = *Mat4_TransformPoint_00038AF6(&ai->m_040, &tmp, &v);
        v.x = m_blender->m_turretOffset.x;
        v.y = m_blender->m_turretOffset.y;
        v.z = m_blender->m_turretOffset.z - 5000.0f;
        if (ai->m_41C->m_flagsA0 & 0x80000)
            rot.RotateVector(&v, &v);
        m_targetGoal = *Mat4_TransformPoint_00038AF6(&ai->m_040, &tmp, &v);
        if (m_collider == NULL)
            m_collider = SX3Collide_Create(1.5f);
        Vec3 local;
        local.x = 0.0f;
        local.y = -25.0f;
        local.z = 80.0f;
        Vec3 from = *Mat4_TransformPoint_00038AF6(&m_A5, &tmp, &local);
        local.z = local.z + 5000.0f;
        Vec3 to = *Mat4_TransformPoint_00038AF6(&m_A5, &tmp, &local);
        SX3Collide_Sweep13_00047263(&from, &to, 0.0f, 0, 0, 0, m_collider, 0xF000, 0x401000, 0, 0, 0, 0);
        if (m_collider->flags & 1)
            ai->m_41C->m_brain->m_334 = m_collider->firstHitPos;
        else
            ai->m_41C->m_brain->m_334 = to;
        Mat4 frame(ai->m_040);
        m_up.x = frame.m[4];
        m_up.y = frame.m[5];
        m_up.z = frame.m[6];
        m_blender->m_DC = 1;
    }
    CBaseCamera::Update(ai, reset);
}

// Vec2 length (thiscall, another file), in ST0.
x87 __thiscall Vec2_Length_000226E1(const Vec2* v);
PON_REF(0x000226E1, &Vec2_Length_000226E1);

// Looks from `from` towards `to` at `distance` (blended by `blend` from the
// current distance, then pulled in by `margin`) through five rays: the centre
// and the corners of a halfWidth x halfHeight rectangle in camera space
// (rotated with the blender's view matrix, 0x0002DFFA). Without a hit, *out is that point (kept
// within 10 of `from` horizontally, using a stale offset as the original does)
// and *misses counts up; with hits, *out (unless blend is 0) becomes the hit
// point (pulled back by the corner's offset) nearest to `from`, *misses is
// cleared and the result is true.
// observed: candidates are compared by |from - (P + v)| but stored as P - v.
// The corner rotation runs for real (its result buffer is the stale offset).
// PON_TEST: conv=thiscall ret=bool seeds=128 poke=0x4F00010C:0x40C00100 execute=0x0002DFFA,0x00111D73
// PON_TEST: args=ptr,ptr,ptr,float,{0x41200000|0},{0x40A00000|0x41F00000},{0|0x40A00000},{0x43960000|0x42C80000},{0|0x3F000000|0x3F800000},int,{0|0x40A00100}
// PON_TEST: stub=0x00047263:{0|0x4D100000|0x4D100000|0x4D200000}
// PON_TEST: poke=0x4D1000BC:{0|1|1} poke=0x4D2000BC:{1|0} poke=0x4D100064:{0x41200000|0} poke=0x4D200068:{0x40A00000|0x41A00000}
// PON_TEST: poke=0x40000100:{0|0x41200000} poke=0x40100100:{0x42C80000|0} poke=0x40100108:{0x43480000|0x41200000}
PON_FUNC(0x0004DEA9) bool CBaseCamera::ProbeView(const Vec3* from, const Vec3* to, Vec3* out, f32 unused4,
                                                 f32 halfWidth, f32 halfHeight, f32 margin, f32 distance,
                                                 f32 blend, s32 unused10, s32* misses) {
    Vec3 best;
    best.x = 900000000.0f;
    best.y = 900000000.0f;
    best.z = 900000000.0f;
    Vec3 corner[5];
    corner[0].x = halfWidth;
    corner[0].y = halfHeight;
    corner[0].z = 0.0f;
    corner[1].x = 0.0f - halfWidth;
    corner[1].y = halfHeight;
    corner[1].z = 0.0f;
    corner[2].x = 0.0f - halfWidth;
    corner[2].y = 0.0f - halfHeight;
    corner[2].z = 0.0f;
    corner[3].x = halfWidth;
    corner[3].y = 0.0f - halfHeight;
    corner[3].z = 0.0f;
    bool anyHit = false;
    Vec3 tmp;
    for (s32 i = 0; i < 4; i++)
        corner[i] = *m_blender->m_view.InvTransform_0002DFFA(&tmp, &corner[i]);
    corner[4].x = 0.0f;
    corner[4].y = 0.0f;
    corner[4].z = 0.0f;
    Vec3 dir;
    dir.x = to->x - from->x;
    dir.y = to->y - from->y;
    dir.z = to->z - from->z;
    dir.Normalize_00023E46();
    Vec3 d;
    d.x = to->x - from->x;
    d.y = to->y - from->y;
    d.z = to->z - from->z;
    f32 len = (f32)Vec3_Length_00019E36(&d);
    f32 k = (distance - len) * blend + len;
    Vec3 target;
    target.x = from->x + dir.x * k;
    target.y = dir.y * k + from->y;
    target.z = dir.z * k + from->z;
    if (margin != 0.0f) {
        Vec3 e;
        e.x = target.x - from->x;
        e.y = target.y - from->y;
        e.z = target.z - from->z;
        f32 m = (f32)(Vec3_Length_00019E36(&e) + margin);
        f32 s = (f32)(m / Vec3_Length_00019E36(&e));
        target.x = from->x + e.x * s;
        target.y = e.y * s + from->y;
        target.z = e.z * s + from->z;
    }
    Vec3 ends[5], starts[5];
    for (s32 i = 0; i < 4; i++) {
        ends[i].x = corner[i].x + target.x;
        ends[i].y = target.y + corner[i].y;
        ends[i].z = corner[i].z + target.z;
        starts[i].x = from->x + corner[i].x;
        starts[i].y = corner[i].y + from->y;
        starts[i].z = corner[i].z + from->z;
    }
    ends[4] = target;
    starts[4].x = from->x;
    starts[4].y = from->y;
    starts[4].z = from->z;
    // observed: read after the loop even when no ray hit; MSVC kept it in the
    // slot of InvTransform's result, so the game then sees the last corner.
    Vec3 back = corner[3];
    bool found = false;
    for (s32 i = 0; i < 5; i++) {
        Vec3 end = ends[i];
        Vec3 start = starts[i];
        SX3Collide* c = SX3Collide_Sweep13_00047263(&start, &end, 0.0f, 0, 0, 0, NULL, 0xF000, 0x401000, 0, 0, 0, 0);
        if (c == NULL || !(c->flags & 1) || (u32)c + 0x64 == 0)
            continue;
        Vec3* hit = &c->firstHitPos;
        Vec3 h;
        h.x = hit->x - starts[i].x;
        h.y = hit->y - starts[i].y;
        h.z = hit->z - starts[i].z;
        anyHit = true;
        if (Vec3_Length_00019E36(&h) > margin) {
            f32 m = (f32)(Vec3_Length_00019E36(&h) - margin);
            x87 s = m / Vec3_Length_00019E36(&h);
            h.x = (f32)(h.x * s);
            h.y = (f32)(h.y * s);
            h.z = (f32)(h.z * s);
        }
        f32 hx;
        if (10.0f > Vec3_Length_00019E36(&h)) {
            Vec3 w;
            w.x = ends[i].x - starts[i].x;
            w.y = ends[i].y - starts[i].y;
            w.z = ends[i].z - starts[i].z;
            h = w;
            f32 s = (f32)(10.0f / Vec3_Length_00019E36(&h));
            h.y = w.y * s;
            hx = w.x * s;
            h.z = w.z * s;
        } else {
            hx = h.x;
        }
        Vec3 p;
        p.x = hx + starts[i].x;
        p.y = starts[i].y + h.y;
        p.z = starts[i].z + h.z;
        Vec3 a;
        a.x = from->x - best.x;
        a.y = from->y - best.y;
        a.z = from->z - best.z;
        f32 minusOne = MinusOne();
        back.x = corner[i].x * minusOne;
        back.y = corner[i].y * minusOne;
        back.z = corner[i].z * minusOne;
        Vec3 b;
        b.x = (from->x - p.x) + back.x;
        b.y = (from->y - p.y) + back.y;
        b.z = (from->z - p.z) + back.z;
        if (found) {
            f32 la = (f32)Vec3_Length_00019E36(&a);
            if (!(la > Vec3_Length_00019E36(&b)))
                continue;
        }
        best.x = back.x + p.x;
        best.y = back.y + p.y;
        best.z = back.z + p.z;
        found = true;
    }
    if (anyHit) {
        if (misses != NULL)
            *misses = 0;
        Vec3 c;
        c.x = best.x;
        c.z = best.z;
        Vec2 d2;
        d2.x = best.x - from->x;
        d2.y = best.z - from->z;
        f32 x, z;
        if (10.0f > Vec2_Length_000226E1(&d2)) {
            f32 s = (f32)(10.0f / Vec2_Length_000226E1(&d2));
            x = from->x + s * d2.x;
            z = s * d2.y + from->z;
        } else {
            z = c.z;
            x = c.x;
        }
        if (blend == 0.0f) {
            out->x = x;
            out->y = best.y;
            out->z = z;
        }
        return true;
    }
    if (misses != NULL)
        (*misses)++;
    if (margin != 0.0f) {
        Vec3 e;
        e.x = target.x - from->x;
        e.y = target.y - from->y;
        e.z = target.z - from->z;
        f32 m = (f32)(Vec3_Length_00019E36(&e) - margin);
        f32 s = (f32)(m / Vec3_Length_00019E36(&e));
        target.x = from->x + e.x * s;
        target.y = e.y * s + from->y;
        target.z = e.z * s + from->z;
    }
    Vec2 d2;
    d2.x = back.x + best.x - from->x;
    d2.y = back.z + best.z - from->z;
    f32 x, z;
    if (10.0f > Vec2_Length_000226E1(&d2)) {
        f32 s = (f32)(10.0f / Vec2_Length_000226E1(&d2));
        x = from->x + s * d2.x;
        z = s * d2.y + from->z;
    } else {
        x = target.x;
        z = target.z;
    }
    out->x = x;
    out->y = target.y;
    out->z = z;
    return false;
}

// ==== FollowCameraSettings ===================================================================
PON_DATA(0x002CF6A8) s32 g_followCamFightFocus = 1;     // 0 disables UpdateFightFocus
PON_DATA(0x002CF830) s32 g_followCamFocusHold = 60;     // updates the focus is kept
PON_DATA(0x002CF9E8) f32 g_followCamFocusWeight = 2.0f;
PON_DATA(0x002CF9EC) f32 g_followCamFocusAngle = 30.0f;
PON_DATA(0x002CF9F0) u8 g_followCamFocusPlayer = 1;    // mix the player's point into the focus

// Averages the focus points of the enemies near the player (within m_radius
// horizontally and 200, or 500 for an AI with flag 0x800, vertically; only
// the locked AI's actor when it has one) and hands the result to the follow
// camera as its target goal. False when disabled or nothing is in focus.
// "focus": the player 0x4C800000 (AI 0x4CC00000) and an actor list
// 0x4D000000 -> 0x4D100000 of type-10 actors with AIs at 0x4DC00000/0x4DD00000.
// PON_FIXTURE focus: use=player poke=0x4C00014C:0x4D000000 poke=0x4D000080:{0x4D100000|0} poke=0x4D100080:0
// PON_FIXTURE focus: poke=0x4D000144:0x4E000000 poke=0x4D100144:0x4E000000 poke=0x4E000028:{10|10|3}
// PON_FIXTURE focus: poke=0x4D000178:{0x4DC00000|0} poke=0x4D100178:0x4DD00000 poke=0x4DC005D4:{0|0x200}
// PON_FIXTURE focus: poke=0x4CC005D4:{0|4|0x800|0x804} poke=0x4CC00664:{0|0x4DD00000}
// PON_FIXTURE focus: poke=0x4C8000CC:{0|0x42C80000} poke=0x4C8000D0:{0|0x43480000} poke=0x4C8000D4:{0|0x42C80000}
// PON_FIXTURE focus: poke=0x4D0000D0:{0|0x43C80000} poke=0x4D1000CC:{0x41200000|0x44000000}
// PON_FIXTURE focus: poke=0x4F000100:{0x43C80000|0x43480000|0x43FA0000}
// PON_FIXTURE focus: poke=0x002EEC5C:0x4CB00000 poke=0x4CB002AC:0x4CA00000 poke=0x40000100:{0|0x4CA00000}
// PON_FIXTURE focus: poke=0x4CA000A4:0x4C900000 poke=0x4C900018:{0|0x3F800000} poke=0x4C90001C:{0|0xBF800000}
// PON_FIXTURE focus: poke=0x002CF6A8:{1|1|1|0} poke=0x002CF9F0:{1|0} poke=0x4F0001E0:{0|1|5} poke=0x4F00012C:{0|1|3}
// PON_FIXTURE focus: poke=0x4C8000A0:{0|0x800000} poke=0x002EF594:0x4C400000 poke=0x4C400288:{0|1}
// PON_TEST: conv=thiscall args={0x40000100} ret=bool seeds=128 use=focus stub=0x00054C97:{0|0x4D400000}
// PON_TEST: execute=0x00023E46
PON_FUNC(0x00054EC0) bool FollowCameraSettings::UpdateFightFocus(CCamBlender* blender) {
    CameraPad* pad = blender->m_pad;
    if (pad->stickY != 0.0f || pad->stickX != 0.0f) {
        m_stickTimer = m_30;
        m_stickUsed = 1;
    }
    if (m_stickTimer > 0)
        m_stickTimer--;
    else
        m_stickUsed = 0;
    if (g_followCamFightFocus == 0)
        return false;
    SX2Actor* player = g_gamePointers->playerActor;
    m_focus.x = 0.0f;
    m_focus.y = 0.0f;
    m_focus.z = 0.0f;
    f32 radiusSq = m_radius * m_radius;
    f32 maxDy = 200.0f;
    s32 count = 0;
    SX2ActorAI* lock = NULL;
    SX2ActorAI* playerAI = player->m_ai;
    if (playerAI->m_5D4 & 0x800) {
        maxDy = 500.0f;
        if (500.0f > m_radius)
            radiusSq = 250000.0f;
        if (playerAI->m_664 != NULL)
            lock = playerAI->m_664;
    }
    for (SX2Actor* a = g_gamePointers->m_14C; a != NULL; a = a->m_next) {
        if (a->m_144->m_28 != 10)
            continue;
        SX2ActorAI* ai = a->m_ai;
        if (ai != NULL && (ai->m_5D4 & 0x400200))
            continue;
        if (lock != NULL && a != player && ai != lock)
            continue;
        f32 dy = player->m_pos.y - a->m_pos.y;
        f32 ady = dy >= 0.0f ? dy : 0.0f - dy;
        if (ady > maxDy)
            continue;
        f32 dz = player->m_pos.z - a->m_pos.z;
        f32 dx = player->m_pos.x - a->m_pos.x;
        if (!(radiusSq > dz * dz + dx * dx))
            continue;
        if (ai != NULL) {
            Vec3 p = ai->m_2D0;
            ai->m_040.TransformPoint(&p, &p);
            m_focus.x = m_focus.x + p.x;
            m_focus.y = m_focus.y + p.y;
            m_focus.z = m_focus.z + p.z;
        }
        count++;
    }
    CCamBlender* vb = g_viewport->camera.blender;
    f32 tx = vb->m_target.x;
    f32 ty = vb->m_target.y;
    f32 tz = vb->m_target.z;
    u8 engaged;
    if (player->m_ai != NULL && (player->m_ai->m_5D4 & 4))
        engaged = 1;
    else
        engaged = 0;
    if (lock != NULL)
        engaged = 1;
    Vec3 old = m_focus;
    if (count != 0) {
        if (count == 1) {
            m_holdFrames = 0;
            engaged = 0;
            m_focus.x = tx;
            m_focus.y = ty;
            m_focus.z = tz;
        } else {
            f32 inv = 1.0f / (f32)count;
            m_focus.x = m_focus.x * inv;
            m_focus.y = m_focus.y * inv;
            m_focus.z = m_focus.z * inv;
        }
    } else {
        m_focus.x = tx;
        m_focus.y = ty;
        m_focus.z = tz;
    }
    if (!engaged && m_holdFrames > 0)
        m_holdFrames--;
    if (m_holdFrames == 0 && !engaged) {
        m_focusActive = 0;
        return false;
    }
    if (DebugDrawCameraGoal())
        DebugDraw9_00023ECD(5, 0, &m_focus, 20.0f, 0.0f, 0.0f, 0, 0, 5.0f);
    Vec3 a;
    a.x = m_focus.x - vb->m_eye.x;
    a.y = m_focus.y - vb->m_eye.y;
    a.z = m_focus.z - vb->m_eye.z;
    a.Normalize_00023E46();
    SX2Actor* p = g_gamePointers->playerActor;
    Vec3 b;
    b.x = p->m_0FC.x - vb->m_eye.x;
    b.y = p->m_0FC.y - vb->m_eye.y;
    b.z = p->m_0FC.z - vb->m_eye.z;
    b.Normalize_00023E46();
    f32 dot = b.z * a.z + b.y * a.y + b.x * a.x;
    x87 angle = fabs((double)(Acos_00023F1D(dot) * 57.295776f)) / g_followCamFocusAngle;
    f32 w = (f32)(g_followCamFocusWeight * angle);
    if (g_followCamFocusPlayer) {
        m_focus = g_gamePointers->playerActor->m_0FC;
        m_focus.x = m_focus.x * w;
        m_focus.y = m_focus.y * w;
        m_focus.z = m_focus.z * w;
        m_focus.x = m_focus.x + old.x;
        m_focus.y = old.y + m_focus.y;
        m_focus.z = old.z + m_focus.z;
        f32 inv = 1.0f / ((f32)count + w);
        m_focus.x = m_focus.x * inv;
        m_focus.y = m_focus.y * inv;
        m_focus.z = m_focus.z * inv;
    }
    if (!(g_gamePointers->playerActor->m_flagsA0 & 0x800000)) {
        CBaseCamera* follow = blender->FindCamera(0, false, 1.0f);
        if (follow != NULL) {
            follow->m_targetGoal = m_focus;
            m_10 = m_focus;
            m_focusActive = 1;
        }
    }
    if (engaged)
        m_holdFrames = g_followCamFocusHold;
    return true;
}

// ==== CFlightCam::Update =====================================================================
// The flight state in gamepointers+0x444 (not named in GamePointers.h; the
// tie-up fields are GamePointers::tieUpActor/tieUpFlags).
struct FlightState {
    f32 m_444;                  // 0x00: steering input (scaled by g_flight868 into the roll)
    u8 m_448[4];
    u32 flags;                  // 0x08 (0x44C)
    u8 m_450[0x484 - 0x450];
    Vec3 offset;                // 0x40 (0x484): world offset of the flight
    u8 m_490[0x4D0 - 0x490];
    Vec3 pubPos;                // 0x8C (0x4D0): CFlightCam::UpdatePitch
    Mat4 pubMatrix;             // 0x98 (0x4DC)
    SX2Actor* tieUpActor;       // 0xD8 (0x51C)
    u32 tieUpFlags;             // 0xDC (0x520)
    u8 m_524[0x530 - 0x524];
    f32 m_530;                  // 0xEC: roll input
    u8 m_534[4];
    f32 m_538;                  // 0xF4: speed of the tie-up (fov and height)
    u8 m_53C[0x570 - 0x53C];
    SX2Actor* m_570;            // 0x12C: a second actor (the other side of the tie-up, hypothesis)
};
static inline FlightState* FlightStateOf() {
    return (FlightState*)((u8*)g_gamePointers + 0x444);
}

// Platform frame timing (struct at 0x002EEC88; SX2Game.cpp's names).
extern f32 g_frameTime_002EECA4;
PON_REF(0x002EECA4, &g_frameTime_002EECA4);
extern f32 g_frameTimeAcc_002EECB0;
PON_REF(0x002EECB0, &g_frameTimeAcc_002EECB0);

PON_DATA(0x002CF898) f32 g_flight898 = 500.0f;
PON_DATA(0x002CF89C) f32 g_flight89C = 275.0f;
PON_DATA(0x002CF8A4) f32 g_flight8A4 = 9500.0f;
PON_DATA(0x002CF8A8) f32 g_flight8A8 = -328.0f;
PON_DATA(0x002CF8AC) f32 g_flight8AC = -200.0f;
PON_DATA(0x002CF8B0) f32 g_flight8B0 = -110.0f;
PON_DATA(0x002CF8B4) f32 g_flight8B4 = -3000.0f;
PON_DATA(0x002CF8BC) u8 g_flightRollFromInput = 1;
PON_DATA(0x002CF8C0) f32 g_flight8C0 = -400.0f;
PON_DATA(0x002CF8C4) f32 g_flightRollMax = 8.0f;
PON_DATA(0x002CF8C8) f32 g_flightRollStep = 0.1f;
PON_DATA(0x002CF8CC) f32 g_flightFovMin = 15.0f;
PON_DATA(0x002CF8D0) f32 g_flightFovMax = 100.0f;
PON_DATA(0x002CF8D4) f32 g_flightFovPerSpeed = 0.15f;
PON_DATA(0x002CF8D8) f32 g_flightFov = 45.0f;
PON_DATA(0x002CF9D4) f32 g_flight9D4 = 100.0f;
PON_DATA(0x002CF9D8) f32 g_flight9D8 = 250.0f;
PON_DATA(0x002CF9DC) s32 g_flightTurnFrames = 105;
PON_DATA(0x002F39B0) u8 g_flightFovFromSpeed;      // .bss
PON_DATA(0x002F39B4) f32 g_flightRoll;              // .bss

// Follows the level's flight path (eye curves 0-2, target curves 3-5, z
// negated, optionally attached to nodes), with fov and roll from the tie-up
// state, then frames the tie-up actors around the flight target `ai`.
// "flight": a path at 0x4D000000 (curves fixed by poke: plain one-entry
// curves), gamepointers 0x4C000000 with the flight state, the tie-up actor
// 0x4C800000 (AI 0x4CC00000) and the second actor 0x4C900000 (AI 0x4CD00000).
// PON_FIXTURE flight: poke=0x002EEC54:0x4C000000 poke=0x4C00051C:{0|0x4C800000|0x4C800000} poke=0x4C000570:{0|0x4C900000}
// PON_FIXTURE flight: poke=0x4C800178:0x4CC00000 poke=0x4C900178:0x4CD00000 poke=0x4C000520:{0|1|0x1000}
// PON_FIXTURE flight: poke=0x4C00044C:{0|0x10000|0x30000|0x1000|0x201000|0x2000|0x200000|0x10001000}
// PON_FIXTURE flight: poke=0x002F39B0:{0|1} poke=0x4C000538:{0|0x42C80000|0x43FA0000} poke=0x4C000530:{0|0x3F800000|0xBF800000}
// PON_FIXTURE flight: poke=0x002F39B4:{0|0x41000000|0xC1000000|0x40000000}
// PON_FIXTURE flight: poke=0x4F0001EC:{0|3} poke=0x4F0001E0:{0|2} poke=0x4F0001F0:{0|1} poke=0x002CF8BC:{1|0}
// PON_FIXTURE flight: poke=0x4F000194:{0xBF800000|0x40000000|0x41200000}
// PON_FIXTURE flight: poke=0x4F0001C0:{0x00000001|0x01000101|0x00000100|0x01000001|0x00000101}
// PON_FIXTURE flight: poke=0x4F000190:0x3F800000 poke=0x4F000198:{0x40A00000|0x3F800000} poke=0x4F00018C:0x4D000000
// PON_FIXTURE flight: poke=0x4F0001CC:{0x3F800000|0x40000000|0|0x3F8CCCCD|0x3F666666} poke=0x4F0001D0:{0x3F800000|0}
// PON_FIXTURE flight: poke=0x4F0001D4:0x3E800000
// PON_FIXTURE flight: poke=0x4D000028:{0|0x4D800000} poke=0x4D00002C:{0|0x4D800000} poke=0x4D800064:0x4DA00000
// PON_FIXTURE flight: poke=0x002EEC5C:0x4CB00000 poke=0x4CB002B0:0x3D088889 poke=0x002EECA4:0x3D088889 poke=0x002EECB0:{0x3F800000|0}
// PON_FIXTURE flight: poke=0x4CC005D4:{0|0x400} poke=0x4CC00680:{0|0x4E000000} poke=0x4CC00684:{0|0x4E000000}
// PON_FIXTURE flight: poke=0x4F0001F4:{0|0xBF800000} poke=0x4F0001C8:{0|4} poke=0x4F0001C4:{0|1}
// PON_TEST: conv=thiscall args={0|0x40000100|0x40000100|0x40000100},{0|1} ret=void use=flight seeds=256
// The matrix helpers run for real (their results are read back from the stack).
// PON_TEST: execute=0x0004F15B,0x00023E46,0x0005312C,0x00111D73,0x00110BEC,0x00111F9D,0x0011068E,0x001120C6
// PON_TEST: execute=0x001123B0,0x0011163A,0x001115A2,0x00110192,0x0011012B,0x001101ED,0x00052D3D,0x0004F549
PON_FUNC(0x00053238) void CFlightCam::Update(SX2ActorAI* ai, int reset) {
    FlightState* fs = FlightStateOf();
    // fov from the tie-up speed
    if (g_flightFovFromSpeed && fs->tieUpActor != NULL) {
        f32 fov = 45.0f - fs->m_538 * g_flightFovPerSpeed;
        g_flightFov = fov;
        if (g_flightFovMin > fov) {
            fov = g_flightFovMin;
            g_flightFov = fov;
        } else if (fov > g_flightFovMax) {
            fov = g_flightFovMax;
            g_flightFov = fov;
        }
        if (!m_F0)
            m_fovTarget = fov;
    }
    u32 flags = FlightStateOf()->flags;
    if (flags & 0x10000) {
        f32 v;
        if (flags & 0x20000) {
            g_flightRoll = 0.0f;
            g_flightRollFromInput = 0;
            m_rollGoal = 0.0f;
            v = 10.0f;
        } else {
            v = 60.0f;
            g_flightRollFromInput = 1;
        }
        g_flight86C = v;
        g_flight868 = 1.0f;
        m_fovGoal = 55.0f;
    } else if (m_fovFrames > 0) {
        m_F0 = 1;
        if (m_fovTarget != m_fovGoal) {
            s32 n = m_fovFrames;
            m_fovGoal = (m_fovTarget - m_fovGoal) / (f32)n + m_fovGoal;
            m_fovFrames = n - 1;
        }
    } else {
        m_F0 = 0;
        if (g_flightFovFromSpeed)
            m_fovGoal = g_flightFov;
    }
    // roll from the steering input
    if (g_flightRollFromInput && FlightStateOf()->tieUpActor != NULL) {
        f32 r;
        f32 in = FlightStateOf()->m_530;
        if (in != 0.0f) {
            if (0.0f > in)
                r = g_flightRoll - g_flightRollStep;
            else
                r = g_flightRollStep + g_flightRoll;
            g_flightRoll = r;
        } else {
            r = g_flightRoll;
        }
        f32 lo = 0.0f - g_flightRollMax;
        if (lo > r) {
            r = lo;
            g_flightRoll = r;
        } else if (r > g_flightRollMax) {
            r = g_flightRollMax;
            g_flightRoll = r;
        }
        m_DC = r;
    }
    if (m_rollMode > 0) {
        m_E4 = 1;
        if (m_DC != m_rollGoal) {
            s32 n = m_rollMode;
            m_rollGoal = (m_DC - m_rollGoal) / (f32)n + m_rollGoal;
            m_rollMode = n - 1;
        }
    } else {
        m_E4 = 0;
        if (g_flightRollFromInput)
            m_rollGoal = g_flightRoll;
    }
    // the path
    u8 started = 1;
    if (m_time == -1.0f)
        started = 0;
    if (m_C0 && started) {
        if (m_speed > m_speedTarget) {
            f32 v = m_speed - m_speedStep;
            m_speed = v;
            if (m_speedTarget >= v)
                m_speed = m_speedTarget;
        } else if (m_speedTarget > m_speed) {
            f32 v = m_speedStep + m_speed;
            m_speed = v;
            if (v >= m_speedTarget)
                m_speed = m_speedTarget;
        }
        m_pitch.SetIdentity();
        CamCurve_Evaluate(&m_path->curves[0], m_time, &m_9C.x);
        CamCurve_Evaluate(&m_path->curves[1], m_time, &m_9C.y);
        CamCurve_Evaluate(&m_path->curves[2], m_time, &m_9C.z);
        m_9C.z = m_9C.z * MinusOne();
        CamCurve_Evaluate(&m_path->curves[3], m_time, &m_B4.x);
        CamCurve_Evaluate(&m_path->curves[4], m_time, &m_B4.y);
        CamCurve_Evaluate(&m_path->curves[5], m_time, &m_B4.z);
        m_B4.z = m_B4.z * MinusOne();
        Mat4 rest;
        Vec3 local;
        if (m_path->eyeNode != NULL) {
            CamPathNode* node = m_path->eyeNode;
            rest.SetPacked((const Mat4Packed*)(node->m_64 + 0x24));
            Mat4_InvTransformPoint(&m_9C, &local, &rest);
            Mat4_TransformPoint(&local, &m_9C, &node->world);
        }
        if (m_path->targetNode != NULL) {
            CamPathNode* node = m_path->targetNode;
            rest.SetPacked((const Mat4Packed*)(node->m_64 + 0x24));
            Mat4_InvTransformPoint(&m_B4, &local, &rest);
            Mat4_TransformPoint(&local, &m_B4, &node->world);
        }
        f32 step = Viewport_Dt(g_viewport) * g_frameTimeAcc_002EECB0 / (g_frameTime_002EECA4 * g_frameTime_002EECA4);
        f32 t = step * m_speed + m_time;
        m_time = t;
        if (t > m_duration) {
            if (!m_C3)
                m_time = m_duration;
            else
                m_time = m_startTime;
        } else if (!(fs->tieUpFlags & 0x1000)) {
            m_time = m_startTime;
        }
    }
    UpdatePitch();
    m_eyeGoal = m_9C;
    m_targetGoal.x = m_B4.x;
    m_targetGoal.y = m_B4.y;
    m_targetGoal.z = m_B4.z;
    if (ai != NULL) {
        SX2ActorAI* tieAI = fs->tieUpActor->m_ai;
        Vec3 base = tieAI->m_214;
        Vec3 pos;
        pos.x = tieAI->m_040.m[12];
        pos.y = tieAI->m_040.m[13];
        pos.z = tieAI->m_040.m[14];
        f32 baseY;
        u32 f = fs->flags;
        if (f & 0x10000) {
            base = fs->tieUpActor->m_ai->m_754;
            baseY = base.y;
            if (f & 0x20000) {
                base.x = pos.x;
                baseY = pos.y;
                base.z = pos.z;
            }
        } else {
            Vec3 d;
            d.x = pos.x - base.x;
            d.z = pos.z - base.z;
            d.y = 0.0f;
            if (Vec3_Length_00019E36(&d) > g_flight88C) {
                base.x = pos.x;
                baseY = pos.y;
                base.z = pos.z;
            } else {
                baseY = base.y;
            }
        }
        base.y = baseY - g_flight888;
        // The actor's matrix; its row 1 is the up vector of the look-at below,
        // and its translation becomes the tie-up AI's point (MSVC wrote these
        // straight into the copy).
        Mat4 actor(ai->m_040);
        u32 boost = fs->flags & 0x10000;
        if (!boost || !(fs->tieUpActor->m_ai->m_5D4 & 0x400)) {
            SX2ActorAI* t = fs->tieUpActor->m_ai;
            actor.m[12] = t->m_214.x;
            actor.m[13] = t->m_214.y;
            actor.m[14] = t->m_214.z;
        }
        if (started) {
            if (boost == 0 && KeepNullTest(fs->tieUpActor) != NULL && fs->m_570 != NULL) {
                SX2Actor* other = fs->m_570;
                f32 oy = other->m_pos.y - g_flight888;
                f32 oz = other->m_pos.z;
                f32 ox = other->m_pos.x;
                if (fs->flags & 0x200000) {
                    m_targetGoal.x = ox;
                    m_targetGoal.y = oy;
                    m_targetGoal.z = oz;
                    g_flight39AC = 5.0f;
                } else {
                    m_targetGoal.x = base.x;
                    m_targetGoal.y = base.y;
                    m_targetGoal.z = base.z;
                    f32 w = g_flight878;
                    m_targetGoal.x = m_targetGoal.x * w;
                    m_targetGoal.y = m_targetGoal.y * w;
                    m_targetGoal.z = m_targetGoal.z * w;
                    f32 k = (f32)(m_C8 > 0) + g_flight87C;
                    m_targetGoal.x = k * ox + m_targetGoal.x;
                    m_targetGoal.z = oz * k + m_targetGoal.z;
                    f32 inv = 1.0f / (k + w);
                    m_targetGoal.y = m_targetGoal.y + k * oy;
                    m_targetGoal.x = inv * m_targetGoal.x;
                    m_targetGoal.y = inv * m_targetGoal.y;
                    m_targetGoal.z = inv * m_targetGoal.z;
                }
            } else if (fs->m_570 != NULL) {
                m_targetGoal = fs->m_570->m_ai->m_214;
            } else {
                m_targetGoal.x = m_B4.x;
                m_targetGoal.y = m_B4.y;
                m_targetGoal.z = m_B4.z;
            }
            if (FlightStateOf()->flags & 0x10000)
                m_targetGoal.y = m_targetGoal.y + g_flight8A4;
        } else {
            Vec3 v;
            v.x = 0.0f;
            v.y = 0.0f;
            v.z = g_flight8C0;
            Vec3 r;
            actor.RotateVector(&v, &r);
            m_targetGoal.x = r.x + base.x;
            m_targetGoal.y = r.y + base.y;
            m_targetGoal.z = r.z + base.z;
        }
        // the eye: an offset (g_flight39AC sideways, up, back) from `base`,
        // turned with the actor or the look from the tie-up to the other actor
        g_flight39AC = g_flight39AC - FlightStateOf()->m_444 * g_flight868;
        Mat4 look;
        if (KeepNullTest(fs->tieUpActor) != NULL && fs->m_570 != NULL) {
            Mat4 tie;
            tie = fs->tieUpActor->m_ai->m_040;
            look.SetRigidInverse(&tie);
            Vec3 p;
            look.TransformPoint((const Vec3*)&fs->m_570->m_ai->m_040.m[12], &p);
            if (p.z > 0.0f && 0.0f > m_F4 && !(fs->tieUpFlags & 1) && !(fs->flags & 0x200000) && m_C8 == 0) {
                m_C8 = g_flightTurnFrames;
                m_C4 = 0;
                Vec3 c = tie.NormalizedColumn2();
                m_110 = c;
            }
            m_F4 = p.z;
        }
        f32 side = g_flight39AC;
        f32 lim = g_flight86C;
        f32 r = side > lim ? lim : side;
        f32 lo = 0.0f - lim;
        if (lo > r)
            r = lo;
        f32 back;
        u32 gf = FlightStateOf()->flags;
        if (gf & 0x10000)
            back = (gf & 0x20000) ? g_flight89C : g_flight898;
        else
            back = g_flight884;
        g_flight39AC = r;
        Vec3 off;
        off.y = g_flight880;
        off.z = fs->m_538 * 3.0f + back;
        off.x = r;
        Mat4* turn;
        if (!(fs->flags & 0x210000) &&
            ((fs->tieUpFlags & 1) || fs->tieUpActor->m_ai->m_680 != NULL || fs->tieUpActor->m_ai->m_684 != NULL)) {
            turn = &actor;
        } else {
            if (KeepNullTest(fs->tieUpActor) != NULL && fs->m_570 != NULL) {
                Vec3 from = fs->tieUpActor->m_pos;
                Vec3 to;
                to.x = fs->m_570->m_pos.x;
                to.z = fs->m_570->m_pos.z;
                to.y = from.y;
                look.LookAt(&from, &to, (const Vec3*)&actor.m[4]);
                if (DebugDrawCameraRays())
                    DebugDraw5_00023ECD(1, &from, &to, 0, 2.0f);
            } else {
                look.LookAt(&base, &m_targetGoal, (const Vec3*)&actor.m[4]);
            }
            turn = &look;
        }
        Vec3 turned;
        turn->RotateVector(&off, &turned);
        off = turned;
        f32 ex, ey, ez;
        if (m_C8 != 0) {
            if (m_C4) {
                f32 dx = turned.x - m_F8.x;
                f32 dy = turned.y - m_F8.y;
                f32 dz = turned.z - m_F8.z;
                f32 inv = 1.0f / (f32)m_C8;
                m_F8.y = dy * inv + m_F8.y;
                m_F8.x = inv * dx + m_F8.x;
                m_F8.z = dz * inv + m_F8.z;
            }
            ex = m_F8.x;
            ey = m_F8.y;
            ez = m_F8.z;
            m_C8--;
            off.x = ex;
            off.y = ey;
            off.z = ez;
            if (fs->tieUpFlags & 1) {
                m_C8 = 0;
            } else if (!m_C4 && 0.0f > m_F4) {
                f32 v = 0.0f > g_flight39AC ? 0.0f - g_flight86C : g_flight86C;
                m_C4 = 1;
                g_flight39AC = 0.0f - v;
            }
        } else {
            ex = turned.x;
            ey = turned.y;
            ez = turned.z;
            m_F8.x = ex;
            m_F8.y = ey;
            m_F8.z = ez;
        }
        m_eyeGoal.x = ex + base.x;
        m_eyeGoal.y = ey + base.y;
        m_eyeGoal.z = ez + base.z;
        u32 ff = fs->flags;
        Vec3* offset = &FlightStateOf()->offset;
        bool keep = false;
        if ((ff & 0x1000) && (ff & 0x200000)) {
            SX2ActorAI* t = fs->tieUpActor->m_ai;
            Vec3 p;
            p.x = t->m_214.x;
            p.y = g_flight894 + t->m_214.y;
            p.z = t->m_214.z;
            g_flight39AC = 0.0f;
            SX2ActorAI* o = fs->m_570->m_ai;
            Vec3 d;
            d.x = p.x - o->m_214.x;
            d.y = p.y - o->m_214.y;
            d.z = p.z - o->m_214.z;
            d.Normalize_00023E46();
            m_eyeGoal.x = d.x * g_flight890 + p.x;
            m_eyeGoal.y = d.y * g_flight890 + p.y;
            m_eyeGoal.z = d.z * g_flight890 + p.z;
        } else if (!(ff & 0x200000) && (ff & 0x3000)) {
            m_eyeGoal = m_104;
            m_eyeGoal.x = offset->x + m_eyeGoal.x;
            m_eyeGoal.y = m_eyeGoal.y + offset->y;
            m_eyeGoal.z = m_eyeGoal.z + offset->z;
            keep = true;
        } else if (!(ff & 0x10000)) {
            m_eyeGoal.y = offset->y + g_flight9D8;
            m_targetGoal.y = offset->y + g_flight9D4;
        }
        if (!keep) {
            m_104 = m_eyeGoal;
            m_104.x = m_104.x - offset->x;
            m_104.y = m_104.y - offset->y;
            m_104.z = m_104.z - offset->z;
        }
        if (fs->flags & 0x10000) {
            f32 dy;
            if (FlightStateOf()->flags & 0x20000) {
                m_targetGoal.y = m_targetGoal.y + g_flight8B4;
                dy = g_flight8B0;
            } else {
                m_targetGoal.y = m_targetGoal.y + g_flight8AC;
                dy = g_flight8A8;
            }
            m_eyeGoal.y = dy + m_eyeGoal.y;
        }
        if (!(fs->flags & 0x200000)) {
            // observed: no NULL test of the actor.
            u32 gf2 = FlightStateOf()->flags;
            if (gf2 & 0x1000)
                m_targetGoal = FlightStateOf()->tieUpActor->m_pos;
            else if (gf2 & 0x2000)
                m_targetGoal = FlightStateOf()->m_570->m_pos;
        }
        FlightState* f2 = FlightStateOf();
        f32 dy = f2->pubPos.y - offset->y;
        f32 dz = f2->pubPos.z - offset->z;
        f32 dx = f2->pubPos.x - offset->x;
        m_eye.x = dx + m_eye.x;
        m_eye.y = dy + m_eye.y;
        m_eye.z = dz + m_eye.z;
        m_target.x = m_target.x + dx;
        m_target.y = dy + m_target.y;
        m_target.z = dz + m_target.z;
        if (m_C1 && m_time > m_startTime) {
            m_eye = m_eyeGoal;
            m_target = m_targetGoal;
            m_C1 = 0;
        }
    }
    CBaseCamera::Update(ai, reset);
}

// ==== CSpecialMoveCamLinkUp (2/2) ============================================================
PON_DATA(0x002CF844) f32 g_linkUpAimStickX = -8.0f;
PON_DATA(0x002CF848) f32 g_linkUpAimStickY = -6.0f;
PON_DATA(0x002CF84C) f32 g_linkUpAimMaxX = 300.0f;
PON_DATA(0x002CF850) f32 g_linkUpAimRangeY = 225.0f;
PON_DATA(0x002CF85C) f32 g_linkUpAimSwingX = 20.0f;
PON_DATA(0x002CF860) f32 g_linkUpAimReturn = 0.95f;
PON_DATA(0x002CF864) s32 g_linkUpAimHold = 60;
PON_DATA(0x002CF9C0) f32 g_linkUpSwing = 75.0f;
PON_DATA(0x002CF9C4) f32 g_linkUpTargetRaise = 75.0f;
PON_DATA(0x002CF9C8) f32 g_linkUpTargetBelow = 175.0f;
PON_DATA(0x002CF9CC) f32 g_linkUpTargetHeight = 150.0f;
PON_DATA(0x002CF9D0) f32 g_linkUpTargetWeight = 2.0f;

// Another file's switch (0x002D07A4, 1): the link-up camera aims the brain at
// its own target and moves the target with the swing.
extern s32 g_flag_002D07A4;
PON_REF(0x002D07A4, &g_flag_002D07A4);

// actor AI +0x6D4 -> +0x34 -> the playing animation (layout from this file only).
struct SX2AnimRef {
    u16 m_00;
    u16 id;                     // 0x02
};
struct SX2ActorAI6D4 {
    u8 m_00[0x34];
    SX2AnimRef* m_34;
};

// The time the aim waits before it returns to its rest position (a
// function-local static of Update with an MSVC guard word).
PON_DATA(0x002F39B8) static s32 s_linkUpAimWait;
PON_DATA(0x002F39BC) static u32 s_linkUpAimWaitGuard;

// Frames the player and the lock target (or a pad-steered aim point), can
// swing the eye sideways, keeps the eye out of walls (Sweep3) and points the
// player's brain at the target.
// "linkup": ai 0x40000100 whose actor 0x4C800000 (+0x41C) has a lock
// 0x4D000000 with target actor 0x4D100000 or object 0x4D200000, AI
// 0x4CC00000 with an animation; the player 0x4C900000 and the blender 0x4CA00000.
// PON_FIXTURE linkup: poke=0x4000051C:0x4C800000 poke=0x4C8003E0:{0|0x4D000000|0x4D000000} poke=0x4D000008:{0|0x4D100000}
// PON_FIXTURE linkup: poke=0x4D000004:{0|0x4D200000} poke=0x4C800178:0x4CC00000 poke=0x4CC006D4:0x4CE00000 poke=0x4CE00034:0x4CE00100
// PON_FIXTURE linkup: poke=0x4CE00100:{0|0x17CB0000|0x08530000|0x12340000} poke=0x4C80016C:0x4CD00000
// PON_FIXTURE linkup: poke=0x002EEC54:0x4C000000 poke=0x4C000144:0x4C900000 poke=0x4C90041C:{0|0x4CF00000} poke=0x4C900420:{0|0x4CF00000}
// PON_FIXTURE linkup: poke=0x4CF003E8:{0|0x4CF00100} poke=0x4F00010C:0x4CA00000 poke=0x4CA000A4:0x4CB00000
// PON_FIXTURE linkup: poke=0x4CB00018:{0|0x3F800000|0} poke=0x4CB0001C:{0|0xBF800000} poke=0x4CB00000:{0|0x800000}
// PON_FIXTURE linkup: poke=0x002EF5AC:{0|1} poke=0x002EF5B0:{0|1} poke=0x002F39BC:{0|1} poke=0x002F39B8:{0|5}
// PON_FIXTURE linkup: poke=0x002CF220:0x4CC80000 poke=0x4CC801A8:{3|3|0} poke=0x4F00027C:{0|30}
// PON_FIXTURE linkup: poke=0x400006D4:{0|2|0x80002}
// PON_FIXTURE linkup: poke=0x4F0001BC:{0|0x3F000000|0xBF800000|0x3D4CCCCD|0x3F7AE148|0x3CF5C28F|0xBCF5C28F|0}
// PON_FIXTURE linkup: poke=0x4F0001F1:{0|1|0|0x100} poke=0x4F0001C4:{0|0|1} poke=0x4F0001C5:{0|1}
// PON_FIXTURE linkup: poke=0x002EF594:0x4C400000 poke=0x4C4001C0:{0|1} poke=0x002D07A4:{1|0}
// PON_FIXTURE linkup: poke=0x4F0001E5:{0|0x43E00000|0xC3E00000} poke=0x4F0001E9:{0x43160000|0|0x43C80000|0xC3C80000}
// PON_FIXTURE linkup: poke=0x4C800060:{0x3F800000|0} poke=0x4C800068:{0x3DCCCCCD|0xBDCCCCCD|0x3F800000}
// PON_FIXTURE linkup: poke=0x4C8000CC:0 poke=0x4C8000D4:0 poke=0x4D1000CC:0xBF800000 poke=0x4D1000D4:{0x3DCCCCCD|0xBDCCCCCD}
// PON_FIXTURE linkup: poke=0x4CA000C0:0x4D400000 poke=0x4CA000C4:0x4D400000 poke=0x4CA000C8:0x4D400000
// PON_FIXTURE linkup: poke=0x4D4000BC:{0|1} poke=0x002EF590:0x4E800000
// argmask: Vec3_Length takes no stack argument; the harness's push count gives
// its first call the three register saves of the `lea ebp, [esp - 0x70]` prologue.
// Sweep3 is stubbed and sets the hit flag; its 4-byte write also reaches the
// low bytes of the `reset` argument slot after the original's flag byte, so
// `reset` is 0 here (it is only passed on to CBaseCamera::Update).
// PON_TEST: conv=thiscall args={0|0x40000100|0x40000100|0x40000100},0 ret=void use=linkup seeds=384
// PON_TEST: execute=0x00023E46,0x00112C99,0x00022716,0x000226E1,0x001F91A8,0x00023F1D,0x001F9E64
// PON_TEST: stub=0x0004D2EE:{0x4D300000} out=0x0004D2EE:8:{0|1}
// PON_TEST: argmask=0x00019E36:0:0 argmask=0x00019E36:1:0 argmask=0x00019E36:2:0
PON_FUNC(0x00051A6F) void CSpecialMoveCamLinkUp::Update(SX2ActorAI* ai, int reset) {
    m_fovGoal = g_cameraDefaultFov;
    if (ai != NULL) {
        Vec3_Length_00019E36(&m_eyeGoal);
        ai->m_5D4 |= 0x80000;
        CCamBlender* b = m_blender;
        Vec3 d;
        SX2Actor* player = g_gamePointers->playerActor;
        d.x = b->m_eye.x - player->m_pos.x;
        d.y = b->m_eye.y - player->m_pos.y;
        d.z = b->m_eye.z - player->m_pos.z;
        u8 aimed = 1;
        if (150.0f > Vec3_Length_00019E36(&d))
            m_100 = 1;
        Vec3 anchor;
        u16 anim;
        if (m_swing != 0.0f && (anim = ai->m_41C->m_ai->m_6D4->m_34->id, anim != 0x17CB) && anim != 0x17CC &&
            anim != 0x853 && anim != 0x84B) {
            anchor = m_anchor;
        } else {
            anchor.x = ai->m_040.m[12];
            anchor.y = ai->m_040.m[13];
            anchor.z = ai->m_040.m[14];
        }
        Vec3 eye = m_blender->m_eye;
        SX2Actor* player420 = g_gamePointers->playerActor->m_420;
        SX2Actor* player41C = g_gamePointers->playerActor->m_41C;
        s32 signY = g_invertY_002EF5AC != 0 ? 1 : -1;
        s32 signX = g_invertX_002EF5B0 != 0 ? 1 : -1;
        CameraPad* pad = m_blender->m_pad;
        f32 stickY = (f32)signY * pad->stickY;
        s32 hold = g_linkUpAimHold;
        f32 stickX = (f32)signX * pad->stickX;
        if (!(s_linkUpAimWaitGuard & 1)) {
            s_linkUpAimWaitGuard |= 1;
            s_linkUpAimWait = hold;
        }
        m_blender->m_DC = 1;
        if (g_pPlayer->m_1A8 == 3 && ai->m_41C->m_lock != NULL) {
            m_blender->m_CD = 1;
            SX2ActorLock* lock = ai->m_41C->m_lock;
            m_D9.x = lock->m_0C.x - m_111.x;
            m_D9.y = lock->m_0C.y - m_111.y;
            m_D9.z = lock->m_0C.z - m_111.z;
            m_D9.Normalize_00023E46();
            m_D9.x = m_D9.x * 6000.0f;
            m_D9.y = m_D9.y * 6000.0f;
            m_D9.z = m_D9.z * 6000.0f;
            Vec3 v;
            v.x = 0.0f;
            v.y = 0.0f;
            v.z = -6000.0f;
            // The AI's matrix with the stored position as its translation
            // (MSVC wrote it straight into the copy).
            Mat4 m(ai->m_040);
            m.m[12] = m_111.x;
            m.m[13] = m_111.y;
            m.m[14] = m_111.z;
            Vec3 r;
            m.TransformPoint(&v, &r);
            m_D9.x = m_D9.x - r.x;
            m_D9.y = m_D9.y - r.y;
            m_D9.z = m_D9.z - r.z;
            m_D9.y = ai->m_41C->m_lock->m_0C.y - r.y;
            if (m_17C > 20 && (ai->m_5D4 & 2)) {
                SX2Actor* self = ai->m_41C;
                SX2ActorLock* lk = self->m_lock;
                if (lk != NULL && lk->m_08 != NULL) {
                    SX2Actor* t = self->m_lock->m_08;
                    Vec2 toTarget;
                    toTarget.y = t->m_pos.z - self->m_pos.z;
                    toTarget.x = t->m_pos.x - self->m_pos.x;
                    Vec2 back;
                    back.x = 0.0f - self->m_dir.x;
                    back.y = 0.0f - self->m_dir.z;
                    f32 a = (f32)toTarget.HeadingDegrees();
                    f32 diff = (f32)(a - back.HeadingDegrees());
                    f32 dd = diff;
                    if ((x87)diff > (x87)180.0f)
                        dd = diff - 360.0f;
                    if (-180.0f > dd)
                        dd = dd + 360.0f;
                    if (dd > 80.0f) {
                        ai->m_41C->m_lock = NULL;
                        ai->m_41C->m_3E4 = 0;
                    }
                    if (-80.0f > dd) {
                        ai->m_41C->m_lock = NULL;
                        ai->m_41C->m_3E4 = 0;
                    }
                }
            }
        } else {
            f32 restY = g_linkUpE5Y;
            aimed = 0;
            if (stickX == 0.0f && stickY == 0.0f) {
                if (s_linkUpAimWait == 0) {
                    f32 k = g_linkUpAimReturn;
                    m_aim.x = m_aim.x * k;
                    m_aim.y = (m_aim.y - restY) * k + restY;
                } else if (s_linkUpAimWait > 0) {
                    s_linkUpAimWait--;
                }
            } else {
                m_aim.x = g_linkUpAimStickX * stickX + m_aim.x;
                m_aim.y = stickY * g_linkUpAimStickY + m_aim.y;
                s_linkUpAimWait = hold;
            }
            f32 maxX = g_linkUpAimMaxX;
            f32 minX = 0.0f - maxX;
            if (minX > m_aim.x)
                m_aim.x = minX;
            else if (m_aim.x > maxX)
                m_aim.x = maxX;
            f32 swingX = g_linkUpAimSwingX;
            if (m_F1) {
                if (m_aim.x > swingX)
                    m_aim.x = swingX;
            } else if (m_F2) {
                f32 lo = 0.0f - swingX;
                if (lo > m_aim.x)
                    m_aim.x = lo;
            }
            f32 range = g_linkUpAimRangeY;
            f32 loY = restY - range;
            if (loY > m_aim.y) {
                m_aim.y = loY;
            } else {
                f32 hiY = range + restY;
                if (m_aim.y > hiY)
                    m_aim.y = hiY;
            }
            ActorMatrix(g_gamePointers->playerActor)->TransformPoint(&m_aim, &m_targetGoal);
            if (!m_F1 && !m_F2 && ai->m_41C->m_lock == NULL) {
                m_D9.x = 0.0f;
                m_D9.y = 0.0f;
                m_D9.z = 0.0f;
                m_blender->m_DC = 0;
                f32 dist = g_linkUpDistance;
                Vec3 w;
                w.x = ai->m_340 * dist;
                w.z = ai->m_348 * dist;
                w.y = g_linkUpHeight;
                if (Vec3_Length_00019E36(&w) > 100.0f)
                    m_eyeOffset = w;
                m_111 = ai->m_41C->m_pos;
                Mat4 copy(*ActorMatrix(ai->m_41C));
                m_11D = copy;
            }
            if (ai->m_41C->m_lock == NULL) {
                Vec3 v;
                v.x = 0.0f;
                v.y = 200.0f;
                v.z = -1000.0f;
                Mat4 m(ai->m_040);
                Vec3 r;
                m.TransformPoint(&v, &r);
                m_170 = r;
                Vec3* brainAim = &ai->m_41C->m_brain->m_334;
                if (g_flag_002D07A4 != 0)
                    *brainAim = m_170;
                else
                    *brainAim = m_targetGoal;
            }
        }
        // the target from the lock
        if (ai->m_41C->m_lock != NULL && aimed) {
            m_targetGoal.x = anchor.x;
            m_targetGoal.z = anchor.z;
            m_targetGoal.y = anchor.y;
            f32 w = g_linkUpTargetWeight;
            m_targetGoal.x = m_targetGoal.x * w;
            m_targetGoal.y = m_targetGoal.y * w;
            m_targetGoal.z = m_targetGoal.z * w;
            SX2ActorLock* lock = ai->m_41C->m_lock;
            f32 targetY = 0.0f;
            if (lock->m_08 != NULL) {
                SX2Actor* t = lock->m_08;
                targetY = t->m_pos.y;
                m_targetGoal.x = t->m_pos.x + m_targetGoal.x;
                m_targetGoal.y = t->m_pos.y + m_targetGoal.y;
                m_targetGoal.z = t->m_pos.z + m_targetGoal.z;
                w = w + 1.0f;
            } else if (lock->m_04 != NULL) {
                SX2ActorLockObj* o = lock->m_04;
                m_targetGoal.x = o->m_40.x + m_targetGoal.x;
                m_targetGoal.y = o->m_40.y + m_targetGoal.y;
                m_targetGoal.z = o->m_40.z + m_targetGoal.z;
                w = w + 1.0f;
            } else {
                ai->m_41C->m_lock = NULL;
            }
            f32 inv = 1.0f / w;
            m_targetGoal.x = m_targetGoal.x * inv;
            m_targetGoal.y = inv * m_targetGoal.y;
            m_targetGoal.z = inv * m_targetGoal.z;
            f32 h = g_linkUpTargetHeight;
            if (ai->m_5D4 & 2)
                h = h * 0.5f;
            f32 y = anchor.y + h;
            m_targetGoal.y = y;
            if (targetY - y > g_linkUpTargetBelow)
                m_targetGoal.y = y + g_linkUpTargetRaise;
            Mat4 inverse;
            inverse.SetRigidInverse(ActorMatrix(g_gamePointers->playerActor));
            inverse.TransformPoint(&m_targetGoal, &m_aim);
            m_aim.z = g_linkUpE5Z;
            s_linkUpAimWait = g_linkUpAimHold;
        }
        // the sideways swing of the eye
        Vec3 swing;
        swing.x = 0.0f;
        swing.y = 0.0f;
        swing.z = 0.0f;
        if ((m_F1 || m_F2 || m_swing != 0.0f) && !m_ended) {
            if (m_F1 || m_F2) {
                f32 v;
                if (m_F1) {
                    m_swing = m_swing - 0.05f;
                    if (-1.0f > m_swing)
                        m_swing = -1.0f;
                    v = 1.0f;
                } else {
                    m_swing = m_swing + 0.05f;
                    if (m_swing > 1.0f)
                        m_swing = 1.0f;
                    v = 0.0f;
                }
                f32 k = m_swing;
                swing.x = k * g_linkUpSwing;
                swing.y = k * 0.0f;
                swing.z = k * 0.0f;
                Vec3 tmp;
                swing = *m_11D.InvTransform_0002DFFA(&tmp, &swing);
                if (m_F1) {
                    m_eyeGoal.x = swing.x + m_eyeGoal.x;
                    m_eyeGoal.y = swing.y + m_eyeGoal.y;
                    m_eyeGoal.z = swing.z + m_eyeGoal.z;
                    if (!m_C5 && g_flag_002D07A4 != 0 && ai->m_41C->m_lock == NULL) {
                        m_targetGoal.x = m_targetGoal.x + swing.x;
                        m_targetGoal.y = swing.y + m_targetGoal.y;
                        m_targetGoal.z = swing.z + m_targetGoal.z;
                    }
                } else {
                    m_eyeGoal.x = m_eyeGoal.x + swing.x;
                    m_eyeGoal.y = swing.y + m_eyeGoal.y;
                    m_eyeGoal.z = swing.z + m_eyeGoal.z;
                    if (!m_C5 && g_flag_002D07A4 != 0 && ai->m_41C->m_lock == NULL) {
                        m_targetGoal.x = swing.x + m_targetGoal.x;
                        m_targetGoal.y = swing.y + m_targetGoal.y;
                        m_targetGoal.z = swing.z + m_targetGoal.z;
                    }
                }
                m_C0 = v;
                m_F8 = 0;
            } else {
                swing.x = g_linkUpSwing;
                f32 k = m_swing;
                if (k > 0.0f) {
                    k = k - 0.05f;
                    m_swing = k;
                    if (0.0f > k)
                        m_swing = 0.0f;
                } else {
                    k = k + 0.05f;
                    m_swing = k;
                    if (k > 0.0f)
                        m_swing = 0.0f;
                }
                Vec3 tmp;
                Vec3 r = *Mat4_TransformPoint_00038AF6(&ai->m_040, &tmp, &swing);
                k = m_swing;
                f32 dx = r.x - anchor.x;
                f32 dy = (r.y - anchor.y) * k;
                f32 dz = (r.z - anchor.z) * k;
                f32 sx = k * dx;
                m_eyeGoal.x = sx + m_eyeGoal.x;
                m_eyeGoal.y = m_eyeGoal.y + dy;
                m_eyeGoal.z = m_eyeGoal.z + dz;
                swing.x = sx;
                swing.y = dy;
                swing.z = dz;
                if (!m_C5 && g_flag_002D07A4 != 0 && ai->m_41C->m_lock == NULL) {
                    m_targetGoal.x = sx + m_targetGoal.x;
                    m_targetGoal.y = dy + m_targetGoal.y;
                    m_targetGoal.z = dz + m_targetGoal.z;
                }
                m_F8 = !(ai->m_5D4 & 2);
            }
        }
        // the eye, kept out of walls when asked
        u8 hit = 0;
        bool placed = false;
        if (CameraWallsEnabled()) {
            Vec3 start, end;
            end.x = (swing.x + anchor.x) + m_eyeOffset.x;
            end.y = m_eyeOffset.y + (swing.y + anchor.y);
            end.z = m_eyeOffset.z + (swing.z + anchor.z);
            start.x = anchor.x;
            start.y = anchor.y + 150.0f;
            start.z = anchor.z;
            Vec3 result;
            Vec3* p = m_blender->Sweep3(&result, 15, start, end, &hit, false, NULL);
            f32 px = p->x, py = p->y, pz = p->z;
            if (hit) {
                m_eyeGoal.x = px;
                m_eyeGoal.y = py;
                m_eyeGoal.z = pz;
                m_110 = 1;
                placed = true;
            }
        }
        if (!placed) {
            m_eyeGoal.x = (m_eyeOffset.x + anchor.x) + swing.x;
            m_eyeGoal.y = (m_eyeOffset.y + anchor.y) + swing.y;
            m_eyeGoal.z = (m_eyeOffset.z + anchor.z) + swing.z;
            m_B0 = eye;
            m_110 = 0;
        }
        if (m_C5 == 1) {
            if (!(m_blender->m_pad->m_02 & 0x80))
                End(10);
            else
                End(0);
        } else {
            m_C8 = 0;
        }
        m_C5 = 1;
        if (player420 != NULL && player420->m_3E8 != NULL)
            player420->m_3E8->m_0C = ai->m_41C->m_brain->m_334;
        if (player41C != NULL && player41C->m_3E8 != NULL)
            player41C->m_3E8->m_0C = ai->m_41C->m_brain->m_334;
        Vec3 off;
        off.x = m_anchor.x - anchor.x;
        off.z = m_anchor.z - anchor.z;
        off.y = 0.0f;
        if (Vec3_Length_00019E36(&off) > 10.0f && (ai->m_5D4 & 2))
            m_FC = 1;
        if (m_swing == 0.0f)
            m_anchor = anchor;
        m_lastEye = m_eyeGoal;
        if (ai->m_41C->m_lock != NULL)
            ai->m_41C->m_brain->m_334 = ai->m_41C->m_lock->m_0C;
    }
    CBaseCamera::Update(ai, reset);
}

// ==== CTargetLockCamera::Update ==============================================================
PON_DATA(0x002CF6E8) f32 g_targetLockFollow = 0.15f;     // how far the target follows the player
PON_DATA(0x002CF6EC) f32 g_targetLockAngle = 5.0f;       // degrees the view may be off the target
PON_DATA(0x002CF6F0) f32 g_targetLockGoalStep = 0.3f;
PON_DATA(0x002CF6F4) f32 g_targetLockProbeScale = 35.0f;
PON_DATA(0x002CF6F8) f32 g_targetLockProbeWidth = 30.0f;
PON_DATA(0x002CF6FC) f32 g_targetLockProbeHeight = 30.0f;
PON_DATA(0x002CF700) s32 g_targetLockSettleFrames = 20;
PON_DATA(0x002CF704) f32 g_targetLockTurn = 5.0f;
PON_DATA(0x002CF708) f32 g_targetLockRise = 30.0f;
PON_DATA(0x002CF70C) f32 g_targetLockEyeStep = 0.1f;
PON_DATA(0x002CF710) f32 g_targetLockSwapAngle = 120.0f;
PON_DATA(0x002CF714) f32 g_targetLockFarDistance = 350.0f;
PON_DATA(0x002CF718) f32 g_targetLockEyeStepFixed = 0.1f;
PON_DATA(0x002CF720) f32 g_targetLockBlendTarget = 0.5f;
PON_DATA(0x002CF724) f32 g_targetLockBlendRate = 0.003f;
PON_DATA(0x002CF728) f32 g_targetLockMinElevation = 10.0f;
PON_DATA(0x002CF72C) f32 g_targetLockMaxTurn = 10.0f;
PON_DATA(0x002CF730) f32 g_targetLockMaxTurnFixed = 5.0f;
PON_DATA(0x002CF734) f32 g_targetLockMaxTurnSettled = 6.5f;
PON_DATA(0x002CF738) f32 g_targetLockSideAngle = 60.0f;
PON_DATA(0x002F3970) s32 g_targetLockMissFrames;          // .bss: ProbeView misses before the distance blends
PON_DATA(0x002F3974) s32 g_targetLockFixedFrames;         // .bss: frames of the fixed time step

// Another file's word (SX2Game.cpp: difficulty, hypothesis).
extern s32 g_difficulty_002EF598;
PON_REF(0x002EF598, &g_difficulty_002EF598);

// gamepointers+0x6B0: a frame counter (not named in GamePointers.h).
static inline s32 GamePointersFrame6B0() {
    return *(const s32*)((const u8*)g_gamePointers + 0x6B0);
}

static const f32 kTLDegToRad = 0.017453292f;     // 0x00284BA8
static const f32 kTLRadToDeg = 57.295776f;       // 0x0027F1E8

// The goal height of the target: the macro-like MAX(m_7C, MIN(vy, hi)) with
// `hi` evaluated each time it is used (it calls Vec3_Length).
static inline x87 TargetLockRise(CTargetLockCamera* self, Vec3* h) {
    return ((x87)Vec3_Length_00019E36(h) - 40.0f) * g_targetLockRise * 0.0066666668f + self->m_targetGoal.y;
}

// Keeps the player (the target) and the lock target in view: the target
// follows the player, the eye turns around the target so that the lock
// target stays within g_targetLockAngle of the view, keeps above
// g_targetLockMinElevation and out of walls (ProbeStep, ProbeView).
// "lock": ai 0x40000100 whose actor 0x4C800000 (+0x41C) has a lock
// 0x4D000000 (actor 0x4D100000 / object 0x4D200000) and a second actor
// 0x4C900000 (+0x420) with its own lock 0x4D300000; the player 0x4CE00000.
// PON_FIXTURE lock: poke=0x4000051C:{0x4C800000|0x4C800000|0x4C800000|0} poke=0x4C8003E0:{0|0x4D000000|0x4D000000}
// PON_FIXTURE lock: poke=0x4C800420:{0|0x4C900000|0x4C900000} poke=0x4C80041C:{0|0x4C900000} poke=0x4C9003E8:{0|0x4D300000}
// PON_FIXTURE lock: poke=0x4D300008:{0|0x4D100000} poke=0x4D00006C:{0|0x4D100000|0} poke=0x4D000070:{0|0x4D200000|0}
// PON_FIXTURE lock: poke=0x4D000004:{0|0x4D200000} poke=0x4D000008:{0|0x4D100000} poke=0x4C8004C8:{0|0|4}
// PON_FIXTURE lock: poke=0x4D100178:{0|0x4CD00000} poke=0x4CD005D4:{0|0x200} poke=0x4D10016C:0x4CC00000
// PON_FIXTURE lock: poke=0x4CC00194:{0|0x100} poke=0x002EF598:{0|0|1}
// PON_FIXTURE lock: poke=0x4D100070:{0x43480000|0xC3480000|0|0|0} poke=0x4D100074:{0|0x42C80000|0xC3160000|0xC3160000} poke=0x4D100078:{0x43C80000|0|0}
// PON_FIXTURE lock: poke=0x4D200030:{0x43480000|0|0x42480000} poke=0x4D200038:{0x43C80000|0xC3480000|0x41200000|0}
// PON_FIXTURE lock: poke=0x4D200034:{0|0xC1200000|0xC1A00000}
// PON_FIXTURE lock: poke=0x4C8000CC:{0|0|0|0x42C80000} poke=0x4C8000D0:0 poke=0x4C8000D4:{0|0|0|0x42480000}
// PON_FIXTURE lock: poke=0x4F00016C:{0|0xC3960000|0x43960000} poke=0x4F000170:{0x43480000|0} poke=0x4F000174:{0xC3960000|0x43960000|0|0x42480000}
// PON_FIXTURE lock: poke=0x4F000178:{0|0|0|0x42480000} poke=0x4F00017C:{0x42C80000|0} poke=0x4F000180:{0|0|0|0x41200000}
// PON_FIXTURE lock: poke=0x4F000120:{0|0x3F800000|0x3F000000} poke=0x4F000124:{0|0x3F000000|0xBF000000}
// PON_FIXTURE lock: poke=0x4F00018C:{0|1|0x101} poke=0x4F0001C4:{0|0|1} poke=0x4F0001D0:{0|1} poke=0x4F0001D8:{0|0x101|1}
// PON_FIXTURE lock: poke=0x4F0001AC:{0|5|200} poke=0x4F0001B4:{0|30} poke=0x4F0001D4:{0|10} poke=0x4F000199:{0|1}
// PON_FIXTURE lock: poke=0x4F00010C:0x4CA00000 poke=0x4CA000A0:{0|0|0x4D100000}
// PON_FIXTURE lock: poke=0x002EEC54:0x4C000000 poke=0x4C000144:0x4CE00000 poke=0x4CE00178:0x4CF00000 poke=0x4C0006B0:{0|200}
// PON_FIXTURE lock: poke=0x4CE000A0:{0|0x800000} poke=0x002CF220:0x4CB00000 poke=0x4CB000D4:{0|0x4CB80000}
// PON_FIXTURE lock: poke=0x4CB80008:{0|0x4D100000} poke=0x002EEC5C:0x4C700000 poke=0x4C7002D4:{0|1}
// PON_FIXTURE lock: poke=0x002F3970:{0|5} poke=0x002F3974:{0|10}
// argmask: Vec3_Length takes no stack argument; the harness's push count gives
// its first call the three register saves of the `lea ebp, [esp - 0x70]` prologue.
// The vector, quaternion and matrix helpers run for real (some results are
// read back from the stack).
// PON_TEST: conv=thiscall args={0|0x40000100|0x40000100|0x40000100},{0|1} ret=void use=lock seeds=1536
// PON_TEST: execute=0x00023E46,0x0011283D,0x00112C3D,0x00112AB9,0x001FA0A4,0x001F9FF4,0x00019E36,0x001F91A8
// PON_TEST: argmask=0x00019E36:0:0 argmask=0x00019E36:1:0 argmask=0x00019E36:2:0
PON_FUNC(0x0004FEC0) void CTargetLockCamera::Update(SX2ActorAI* ai, int reset) {
    if (0.0f >= m_weight) {
        m_blender->m_reset = 1;
        m_8C = 1;
        m_blender->m_D1 = 1;
    }
    if (g_gamePointers->playerActor->m_flagsA0 & 0x800000)
        m_C4 = 0;
    if (m_C4) {
        SX2ActorAI* pai = g_gamePointers->playerActor->m_ai;
        Vec3 dest = pai->m_760;
        MoveTowards(&m_B8, &dest, &m_targetGoal, g_targetLockGoalStep);
        CBaseCamera::Update(ai, 1);
        return;
    }
    SX2Actor* lockActor = NULL;
    SX2ActorLockObj* lockObj = NULL;
    if (m_weightRate > 0.0f && m_8C) {
        m_8C = 0;
        m_C4 = 0;
        g_gamePointers->playerActor->m_flags88 |= 0x400;
        SX2Actor* self = ai->m_41C;
        if (self->m_lock == NULL && self->m_420 != NULL && self->m_420->m_3E8 != NULL &&
            self->m_420->m_3E8->m_08 != NULL) {
            ai->m_41C->m_lock = ai->m_41C->m_420->m_3E8;
            if (ai->m_41C->m_41C != NULL)
                ai->m_41C->m_3E4 = ai->m_41C->m_420->m_3E8;
        }
    }
    if (KeepNullTest(ai) == NULL) {
        CBaseCamera::Update(ai, 1);
        return;
    }
    // the lock target: the lock's actor or object, or the blender's request
    SX2Actor* self = KeepNullTest(ai->m_41C);
    bool chosen = true;
    if (self != NULL && self->m_420 != NULL && self->m_lock != NULL && self->m_lock->m_6C != NULL) {
        lockActor = self->m_lock->m_6C;
    } else if (self != NULL && self->m_420 != NULL && self->m_lock != NULL && self->m_lock->m_70 != NULL) {
        lockObj = self->m_lock->m_70;
    } else if (self != NULL && self->m_420 != NULL && self->m_lock != NULL && self->m_lock->m_04 != NULL) {
        SX2ActorLockObj* o = ai->m_41C->m_lock->m_04;
        ai->m_41C->m_lock->m_70 = o;
        lockObj = o;
        ai->m_41C->m_lock->m_6C = NULL;
    } else if (self != NULL && self->m_420 != NULL && self->m_lock != NULL && self->m_lock->m_08 != NULL) {
        SX2Actor* a = ai->m_41C->m_lock->m_08;
        ai->m_41C->m_lock->m_6C = a;
        lockActor = a;
        ai->m_41C->m_lock->m_70 = NULL;
    } else {
        chosen = false;
    }
    if (!chosen) {
        // observed: `self` is not tested for NULL here.
        SX2Actor* requested = (SX2Actor*)m_blender->m_A0;
        if (requested != NULL) {
            if (self->m_lock != NULL) {
                ai->m_41C->m_lock->m_6C = requested;
                lockActor = ai->m_41C->m_lock->m_6C;
                m_blender->m_A0 = 0;
            } else {
                m_blender->m_A0 = 0;
            }
        }
    }
    if (ai->m_41C->m_flags4C8 & 4)
        lockActor = (SX2Actor*)g_pPlayer->m_data->m_08;
    if (lockActor == NULL && lockObj == NULL) {
        if (!m_8C)
            Release(20);
        CBaseCamera::Update(ai, 1);
        return;
    }
    if (g_difficulty_002EF598 == 0 && lockActor != NULL && lockActor->m_ai != NULL && (lockActor->m_ai->m_5D4 & 0x200) &&
        GamePointersFrame6B0() - lockActor->m_brain->m_194 >= 90) {
        SX2Actor* s = KeepNullTest(ai->m_41C);
        if (s != NULL && s->m_lock != NULL)
            s->m_lock->m_6C = NULL;
        if (KeepNullTest(ai->m_41C) != NULL && ai->m_41C->m_lock != NULL)
            ai->m_41C->m_lock = NULL;
        if (KeepNullTest(ai->m_41C) != NULL && ai->m_41C->m_3E4 != NULL)
            ai->m_41C->m_3E4 = NULL;
        m_D8 = 1;
        m_D9 = 1;
        return;
    }
    Vec3 tpos;
    if (lockObj != NULL)
        tpos = lockObj->m_30;
    if (lockActor != NULL && (u32)lockActor + 0x40 != 0) {
        tpos.x = lockActor->m_070.x;
        tpos.z = lockActor->m_070.z;
        tpos.y = lockActor->m_070.y + 140.0f;
        Vec3 d;
        d.x = tpos.x - m_targetGoal.x;
        d.y = tpos.y - m_targetGoal.y;
        d.z = tpos.z - m_targetGoal.z;
        if (100.0f > Vec3_Length_00019E36(&d))
            tpos.y = (f32)(((x87)100.0f - Vec3_Length_00019E36(&d)) * 0.55f + tpos.y);
    }
    Vec3 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    if (ai->m_41C->m_420 == NULL && g_pPlayer->m_data == NULL) {
        CBaseCamera::Update(ai, 1);
        return;
    }
    if (lockActor == NULL && lockObj == NULL) {
        CBaseCamera::Update(ai, 1);
        return;
    }
    // the target follows the player; the eye moves with it
    Vec3 tg0 = m_targetGoal;
    Vec3 d;
    d.x = tg0.x - m_eyeGoal.x;
    d.y = tg0.y - m_eyeGoal.y;
    d.z = tg0.z - m_eyeGoal.z;
    f32 dist = (f32)Vec3_Length_00019E36(&d);
    SX2Actor* player = ai->m_41C;
    f32 k = g_targetLockFollow;
    f32 ny = ((player->m_pos.y + 140.0f) - tg0.y) * k + tg0.y;
    f32 nz = (player->m_pos.z - tg0.z) * k + tg0.z;
    f32 nx = (player->m_pos.x - tg0.x) * k + tg0.x;
    m_targetGoal.y = ny;
    m_targetGoal.z = nz;
    m_targetGoal.x = nx;
    f32 ddy = ny - tg0.y;
    f32 ddz = nz - tg0.z;
    m_eyeGoal.x = (nx - tg0.x) + m_eyeGoal.x;
    m_eyeGoal.y = m_eyeGoal.y + ddy;
    m_eyeGoal.z = m_eyeGoal.z + ddz;
    Vec3 saved = m_targetGoal;
    // turn the target offset a little around the vertical through the lock target
    Vec3 v;
    v.y = m_targetGoal.y - tpos.y;
    v.x = m_targetGoal.x - tpos.x;
    v.z = m_targetGoal.z - tpos.z;
    f32 vy0 = v.y * 0.0f;
    Vec3 axis;
    axis.x = vy0 - v.z;
    axis.y = v.z * 0.0f - v.x * 0.0f;
    axis.z = v.x - vy0;
    Quat q;
    q.SetAxisAngle(g_targetLockTurn * kTLDegToRad, &axis);
    v = q.Rotate(&v);
    Vec3 h;
    h.x = m_targetGoal.x - m_eyeGoal.x;
    h.z = m_targetGoal.z - m_eyeGoal.z;
    h.y = 0.0f;
    f32 vy = v.y;
    f32 rise;
    if (Vec3_Length_00019E36(&h) > 150.0f) {
        f32 hi = m_targetGoal.y + g_targetLockRise;
        f32 m = vy > hi ? hi : vy;
        if (m_targetGoal.y > m)
            rise = m_targetGoal.y;
        else
            rise = vy > hi ? hi : vy;
    } else {
        f32 m = (x87)vy > TargetLockRise(this, &h) ? (f32)TargetLockRise(this, &h) : vy;
        if (m_targetGoal.y > m)
            rise = m_targetGoal.y;
        else
            rise = (x87)vy > TargetLockRise(this, &h) ? (f32)TargetLockRise(this, &h) : vy;
    }
    m_targetGoal.y = rise;
    // the angle between the view and the lock target
    Vec3 dir;
    dir.x = m_targetGoal.x - m_eyeGoal.x;
    dir.y = m_targetGoal.y - m_eyeGoal.y;
    dir.z = m_targetGoal.z - m_eyeGoal.z;
    dir.Normalize_00023E46();
    Vec3 w;
    w.x = tpos.x - m_eyeGoal.x;
    w.y = tpos.y - m_eyeGoal.y;
    w.z = tpos.z - m_eyeGoal.z;
    w.Normalize_00023E46();
    x87 off = Acos_00023F1D(w.z * dir.z + w.y * dir.y + w.x * dir.x) * kTLRadToDeg;
    f32 angle = (f32)off;
    if ((x87)-180.0f > off) {
        do
            angle = angle + 360.0f;
        while (-180.0f > angle);
    }
    while (angle > 180.0f)
        angle = angle - 360.0f;
    SXViewport* vp = g_viewport;
    if (m_D8) {
        if (g_targetLockAngle + 5.0f > angle) {
            if (!*Viewport_FixedDt(vp)) {
                m_D8 = 0;
                m_D9 = 0;
            }
        } else if (!*Viewport_FixedDt(vp) && m_D0) {
            Vec3 a;
            a.x = tpos.x - m_eyeGoal.x;
            a.z = tpos.z - m_eyeGoal.z;
            Vec3 b;
            b.x = m_targetGoal.x - m_eyeGoal.x;
            b.z = m_targetGoal.z - m_eyeGoal.z;
            b.y = 0.0f;
            a.y = 0.0f;
            a.Normalize_00023E46();
            b.Normalize_00023E46();
            x87 swap = Acos_00023F1D(a.y * b.y + b.z * a.z + b.x * a.x) * kTLRadToDeg;
            if (swap > g_targetLockSwapAngle) {
                *Viewport_FixedDt(g_viewport) = 1;
                m_AC = 0;
                m_D0 = 0;
            }
        }
    }
    if (*Viewport_FixedDt(g_viewport)) {
        s32 n = m_AC;
        if (n < g_targetLockFixedFrames)
            angle = -1.0f;
        if (n < 100)
            m_AC = n + 1;
    }
    f32 limit = g_targetLockAngle;
    Vec3 cand;
    if (angle > limit) {
        // Turn the eye about the target so that the lock target comes within
        // `limit` degrees (law of sines in the eye-target-lock triangle), on
        // the side nearer the eye, then take one of two candidates turned by
        // g_targetLockSideAngle when the result is too far round.
        Vec3 p;
        p.x = tpos.x - m_targetGoal.x;
        p.y = tpos.y - m_targetGoal.y;
        p.z = tpos.z - m_targetGoal.z;
        Vec3 e;
        e.x = m_eyeGoal.x - m_targetGoal.x;
        e.y = m_eyeGoal.y - m_targetGoal.y;
        e.z = m_eyeGoal.z - m_targetGoal.z;
        f32 limf = limit;
        f32 lp = (f32)Vec3_Length_00019E36(&p);
        f32 pp = (f32)(Vec3_Length_00019E36(&p) * lp);
        f32 le = (f32)Vec3_Length_00019E36(&e);
        f32 ee = (f32)(Vec3_Length_00019E36(&e) * le);
        f32 sp = (f32)sqrt((double)pp);
        f32 se = (f32)sqrt((double)ee);
        x87 radA = (x87)limf * kTLDegToRad;
        f32 radAf = (f32)radA;
        f32 c1 = (f32)(cos((double)radA) * se);
        x87 sn = sin((double)radAf) * se / sp;
        x87 b = Crt_asin_001FA764((double)sn) * kTLRadToDeg;
        f32 bdeg = (f32)b;
        x87 bradx = b * kTLDegToRad;
        f32 brad = (f32)bradx;
        f32 c2 = (f32)(cos((double)bradx) * sp + c1);
        Vec3 n;
        n.x = e.z * p.y - e.y * p.z;
        n.y = e.x * p.z - p.x * e.z;
        n.z = p.x * e.y - e.x * p.y;
        n.Normalize_00023E46();
        Quat q1(&n, brad);
        Quat q2(&n, (f32)(-(x87)bdeg * kTLDegToRad));
        Vec3 r;
        r.x = m_targetGoal.x - tpos.x;
        r.y = m_targetGoal.y - tpos.y;
        r.z = m_targetGoal.z - tpos.z;
        f32 sc = (f32)(c2 / Vec3_Length_00019E36(&r));
        r.x = sc * r.x;
        r.y = sc * r.y;
        r.z = sc * r.z;
        Vec3 r1 = q1.Rotate(&r);
        Vec3 p1;
        p1.x = tpos.x + r1.x;
        p1.y = r1.y + tpos.y;
        p1.z = r1.z + tpos.z;
        Vec3 r2 = q2.Rotate(&r);
        Vec3 p2;
        p2.x = tpos.x + r2.x;
        p2.y = r2.y + tpos.y;
        p2.z = r2.z + tpos.z;
        Vec3 d1;
        d1.x = p1.x - m_eyeGoal.x;
        d1.y = p1.y - m_eyeGoal.y;
        d1.z = p1.z - m_eyeGoal.z;
        Vec3 d2;
        d2.x = p2.x - m_eyeGoal.x;
        d2.y = p2.y - m_eyeGoal.y;
        d2.z = p2.z - m_eyeGoal.z;
        f32 l1 = (f32)Vec3_Length_00019E36(&d1);
        Vec3 best = Vec3_Length_00019E36(&d2) > l1 ? p1 : p2;
        // the lock target moved to the far side of the target
        x87 radB = (x87)g_targetLockAngle * kTLDegToRad;
        Vec3 bt;
        bt.x = best.x - m_targetGoal.x;
        bt.y = best.y - m_targetGoal.y;
        bt.z = best.z - m_targetGoal.z;
        f32 cb = (f32)cos((double)radB);
        f32 rr = (f32)(Vec3_Length_00019E36(&bt) * cb);
        Vec3 u;
        u.x = m_targetGoal.x - tpos.x;
        u.y = m_targetGoal.y - tpos.y;
        u.z = m_targetGoal.z - tpos.z;
        u.Normalize_00023E46();
        x87 radC = (x87)g_targetLockAngle * kTLDegToRad;
        tpos.x = u.x * rr + m_targetGoal.x;
        tpos.y = m_targetGoal.y + rr * u.y;
        tpos.z = m_targetGoal.z + rr * u.z;
        Vec3 bt2;
        bt2.x = best.x - m_targetGoal.x;
        bt2.y = best.y - m_targetGoal.y;
        bt2.z = best.z - m_targetGoal.z;
        sin((double)radC);                  // observed: result unused
        Vec3_Length_00019E36(&bt2);         // observed: result unused
        Vec3 wv;
        wv.x = best.x - tpos.x;
        wv.y = best.y - tpos.y;
        wv.z = best.z - tpos.z;
        f32 lw = (f32)Vec3_Length_00019E36(&wv);
        Vec3 a;
        a.x = m_targetGoal.x - tpos.x;
        a.y = m_targetGoal.y - tpos.y;
        a.z = m_targetGoal.z - tpos.z;
        a.Normalize_00023E46();
        f32 ay0 = a.y * 0.0f;
        Vec3 sd;
        sd.x = a.z - ay0;
        sd.z = ay0 - a.x;
        sd.y = a.x * 0.0f - a.z * 0.0f;
        sd.Normalize_00023E46();
        Vec3 c;
        c.x = sd.z * a.y - sd.y * a.z;
        c.y = sd.x * a.z - a.x * sd.z;
        c.z = a.x * sd.y - sd.x * a.y;
        f32 kc = (f32)(lw / Vec3_Length_00019E36(&c));
        f32 ckx = c.x * kc;
        f32 cky = kc * c.y;
        f32 ckz = kc * c.z;
        Vec3 wn = wv;
        Vec3 pp1;
        pp1.x = (ckx + tpos.x) - tpos.x;
        pp1.y = (cky + tpos.y) - tpos.y;
        pp1.z = (ckz + tpos.z) - tpos.z;
        Vec3 mm1;
        mm1.x = (tpos.x - ckx) - tpos.x;
        mm1.y = (tpos.y - cky) - tpos.y;
        mm1.z = (tpos.z - ckz) - tpos.z;
        Vec3 side = pp1;
        Vec3 pn = pp1;
        pn.Normalize_00023E46();
        mm1.Normalize_00023E46();
        wn.Normalize_00023E46();
        f32 a1 = (f32)(Acos_00023F1D(pn.x * wn.x + pn.z * wn.z + pn.y * wn.y) * kTLRadToDeg);
        Acos_00023F1D(mm1.x * wn.x + mm1.z * wn.z + mm1.y * wn.y);      // observed: result unused
        if (g_targetLockSideAngle > a1) {
            Quat qa(&a, g_targetLockSideAngle * kTLDegToRad);
            Quat qb(&a, g_targetLockSideAngle * -0.017453292f);
            Vec3 ra = qa.Rotate(&side);
            Vec3 rb = qb.Rotate(&side);
            Vec3 ca;
            ca.x = ra.x + tpos.x;
            ca.y = ra.y + tpos.y;
            ca.z = ra.z + tpos.z;
            Vec3 cb2;
            cb2.x = rb.x + tpos.x;
            cb2.y = rb.y + tpos.y;
            cb2.z = rb.z + tpos.z;
            Vec3 da;
            da.x = ca.x - m_eyeGoal.x;
            da.y = ca.y - m_eyeGoal.y;
            da.z = ca.z - m_eyeGoal.z;
            Vec3 db;
            db.x = cb2.x - m_eyeGoal.x;
            db.y = cb2.y - m_eyeGoal.y;
            db.z = cb2.z - m_eyeGoal.z;
            f32 la = (f32)Vec3_Length_00019E36(&da);
            cand = Vec3_Length_00019E36(&db) > la ? ca : cb2;
        } else {
            cand = best;
        }
    } else {
        if (angle != -1.0f)
            *Viewport_FixedDt(g_viewport) = 0;
        cand = m_eyeGoal;
    }
    m_targetGoal = saved;
    // move the eye a tenth of the way (at most 10 with the fixed time step)
    Vec3 step;
    step.x = cand.x - m_eyeGoal.x;
    step.y = cand.y - m_eyeGoal.y;
    step.z = cand.z - m_eyeGoal.z;
    if (*Viewport_FixedDt(g_viewport)) {
        f32 f = g_targetLockEyeStepFixed;
        step.x = step.x * f;
        step.y = step.y * f;
        step.z = step.z * f;
        if (10.0f > Vec3_Length_00019E36(&step)) {
            x87 sk = 10.0f / Vec3_Length_00019E36(&step);
            step.x = (f32)(step.x * sk);
            step.y = (f32)(step.y * sk);
            step.z = (f32)(step.z * sk);
        }
    } else {
        f32 f = g_targetLockEyeStep;
        step.x = step.x * f;
        step.y = step.y * f;
        step.z = step.z * f;
    }
    Vec3 f;
    f.x = (step.x + m_eyeGoal.x) - m_targetGoal.x;
    f.y = (m_eyeGoal.y + step.y) - m_targetGoal.y;
    f.z = (m_eyeGoal.z + step.z) - m_targetGoal.z;
    f.Normalize_00023E46();
    Vec3 g0;
    g0.x = m_eyeGoal.x - m_targetGoal.x;
    g0.y = m_eyeGoal.y - m_targetGoal.y;
    g0.z = m_eyeGoal.z - m_targetGoal.z;
    Vec3 g = g0;
    g.Normalize_00023E46();
    f32 turn = (f32)(Acos_00023F1D(g.x * f.x + g.z * f.z + g.y * f.y) * kTLRadToDeg);
    f32 maxTurn;
    if (*Viewport_FixedDt(g_viewport))
        maxTurn = g_targetLockMaxTurnFixed;
    else if (m_D8 && m_D9)
        maxTurn = g_targetLockMaxTurnSettled;
    else
        maxTurn = g_targetLockMaxTurn;
    Vec3 r3;
    if (turn > maxTurn) {
        Vec3 n;
        n.x = g.y * f.z - g.z * f.y;
        n.y = f.x * g.z - g.x * f.z;
        n.z = g.x * f.y - f.x * g.y;
        n.Normalize_00023E46();
        Quat q3(&n, maxTurn * kTLDegToRad);
        r3 = q3.Rotate(&g0);
    } else {
        r3 = step;
    }
    // keep the distance to the target
    Vec3 e2;
    e2.x = (r3.x + m_eyeGoal.x) - m_targetGoal.x;
    e2.y = (m_eyeGoal.y + r3.y) - m_targetGoal.y;
    e2.z = (m_eyeGoal.z + r3.z) - m_targetGoal.z;
    f32 sd2 = (f32)(dist / Vec3_Length_00019E36(&e2));
    f32 ex = e2.x * sd2;
    f32 ey = e2.y * sd2;
    f32 ez = e2.z * sd2;
    f32 mx = (m_targetGoal.x + ex) - m_eyeGoal.x;
    f32 my = (m_targetGoal.y + ey) - m_eyeGoal.y;
    f32 mz = (m_targetGoal.z + ez) - m_eyeGoal.z;
    f32 newX = m_eyeGoal.x + mx;
    m_eyeGoal.y = m_eyeGoal.y + my;
    m_eyeGoal.z = m_eyeGoal.z + mz;
    m_eyeGoal.x = newX;
    // keep a minimum elevation above (and below) the target
    Vec3 el;
    el.x = newX - m_targetGoal.x;
    el.y = m_eyeGoal.y - m_targetGoal.y;
    el.z = m_eyeGoal.z - m_targetGoal.z;
    el.Normalize_00023E46();
    x87 elev = Acos_00023F1D((el.x + el.z) * 0.0f + el.y) * kTLRadToDeg;
    f32 elevf = (f32)elev;
    if ((x87)g_targetLockMinElevation > elev || elevf > 180.0f - g_targetLockMinElevation) {
        f32 rad = (f32)((x87)g_targetLockMinElevation * kTLDegToRad);
        f32 dy = (f32)fabs((double)((x87)m_targetGoal.y - m_eyeGoal.y));
        x87 t = Crt_tan_001FA8D8((double)rad);
        Vec3 hz;
        hz.x = m_eyeGoal.x - m_targetGoal.x;
        hz.y = 0.0f;
        hz.z = m_eyeGoal.z - m_targetGoal.z;
        f32 rad2 = (f32)(t * dy);
        f32 s2 = (f32)(rad2 / Vec3_Length_00019E36(&hz));
        m_eyeGoal.x = m_targetGoal.x + hz.x * s2;
        m_eyeGoal.z = hz.z * s2 + m_targetGoal.z;
    }
    // keep the eye out of walls
    Vec3 eyeCopy = m_eyeGoal;
    m_99 = ProbeStep(&eyeCopy, &up, &m_eyeGoal, &m_targetGoal, g_targetLockProbeScale, 0, 0, 0.0f, NULL, &m_8D,
                     m_99 != 0) != 0;
    if (m_B4 > g_targetLockSettleFrames)
        m_distance = g_targetLockFarDistance;
    f32 blend;
    if (m_D4 > g_targetLockMissFrames) {
        f32 tgt = g_targetLockBlendTarget;
        m_C8 = tgt;
        blend = (tgt - m_CC) * g_targetLockBlendRate + m_CC;
        m_CC = blend;
    } else {
        blend = 0.0f;
        m_CC = 0.0f;
        m_C8 = 0.0f;
    }
    ProbeView(&m_targetGoal, &m_eyeGoal, &m_eyeGoal, 1.0f, g_targetLockProbeWidth, g_targetLockProbeHeight, 10.0f,
              m_distance, blend, 0, &m_D4);
    if (m_B4 <= g_targetLockSettleFrames)
        m_B4++;
    *Viewport_FixedDt(g_viewport) = 0;
    CBaseCamera::Update(ai, 1);
}

// ==== CFollowCamera2::Update =================================================================
PON_DATA(0x002CF6A0) f32 g_followCamCeilingGap = 50.0f;     // the eye goal stays this far below a ceiling
PON_DATA(0x002CF6A4) f32 g_followCamCeilingProbe = 50.0f;   // the ceiling ray reaches this far above the eye
// Set by the RIM command "CONSTRAINTSYSTEM: %d" (0x00126453): enables KeepDistance.
PON_DATA(0x002CF6AC) s32 g_followCamConstraintSystem = 1;
PON_DATA(0x002CF6B4) f32 g_followCamEyeHeight = 250.0f;     // the eye goal's y in the player's frame on a reset
PON_DATA(0x002CF6C4) f32 g_followCamPivotHeight = 250.0f;   // the pivot the eye turns around, above the player
PON_DATA(0x002CF818) f32 g_followCamMinHeight = 130.0f;     // limits of the eye's height above m_A0
PON_DATA(0x002CF81C) f32 g_followCamMaxHeightCeiling = 350.0f;  // ... after a ceiling hit (m_98)
PON_DATA(0x002CF820) f32 g_followCamMaxHeight = 250.0f;
PON_DATA(0x002CF82C) f32 g_followCamFocusMinY = -50.0f;     // lowest eye offset while the fight focus holds
PON_DATA(0x002F394C) f32 g_followCamEyeX;                   // the eye goal's x on a reset (.bss, never written)

// |x| as the original writes it: x < 0 (and NaN, comiss/jb) gives 0 - x.
static inline f32 CamAbs(f32 x) {
    return !(x >= 0.0f) ? 0.0f - x : x;
}

// Puts the eye goal behind the player: (g_followCamEyeX, height,
// -g_followCamDistance) in the frame of the AI's placement matrix.
static inline void FollowCam_ResetEye(CFollowCamera2* cam, SX2ActorAI* ai, f32 height) {
    Vec3 tmp;
    cam->m_eyeGoal.x = g_followCamEyeX;
    cam->m_eyeGoal.y = height;
    cam->m_eyeGoal.z = 0.0f - g_followCamDistance;
    cam->m_eyeGoal = *Mat4_TransformPoint_00038AF6(&ai->m_040, &tmp, &cam->m_eyeGoal);
}

// The follow camera: the target goal is the player (+140); the eye goal turns
// around a pivot above the player with the right stick and keeps its offset
// in the player's frame, pulled in by walls (Sweep3, debugsettings+0x1C0) and
// held below ceilings. While the player and the sticks rest it only checks the
// view (Sweep3) and keeps its distance (KeepDistance). Ends with
// CBaseCamera::Update.
// Fixture "follow": the camera 0x4F000100 with the blender 0x4C000000 (pad
// 0x4C100000); the AI 0x40000100 (placement rotated by 0 or 90 degrees about
// y) with the actor 0x4C800000 (AI 0x4C900000, animation 0x4CA00100); the
// player's AI 0x4C400000 (gamepointers 0x4C200000); debugsettings 0x4C500000.
// SX3Collide_Sweep returns 0x4D000000 or 0x4D000200 (hit flags, a hit object
// chain 0x4D100000 -> 0x4D100100 -> 0x4D100200, hit positions and normals);
// Sweep3 returns the point at 0x4D400000 and sets its hit flag (argument 8).
// An infinite normal x shows that the slope test uses all three components.
// PON_FIXTURE follow: poke=0x4F00010C:0x4C000000 poke=0x4C0000A4:0x4C100000
// PON_FIXTURE follow: poke=0x4C0000CC:{0|0|0|0x01000000|0x00010000} poke=0x4C0000D0:{0|0|0|0x100|0x101|1}
// PON_FIXTURE follow: poke=0x4C0000DC:{0|0|0|1|0x100|0x101}
// PON_FIXTURE follow: poke=0x4C100004:{0|0x40A00000|0x41A00000|0xC1A00000} poke=0x4C100018:{0|0|0|0|0x3F800000|0xBF000000}
// PON_FIXTURE follow: poke=0x4C10001C:{0|0|0|0|0|0x3F800000|0xBF000000|0x3E000000}
// PON_FIXTURE follow: poke=0x4C100024:{0x41A00000|0x43B40000|0xC3480000|0x43340000|0x43340000|0x44160000}
// PON_FIXTURE follow: poke=0x40000140:{0x3F800000|0xBF800000} poke=0x40000144:0 poke=0x40000148:0 poke=0x4000014C:0
// PON_FIXTURE follow: poke=0x40000150:0 poke=0x40000154:0x3F800000 poke=0x40000158:0 poke=0x4000015C:0
// PON_FIXTURE follow: poke=0x40000160:0 poke=0x40000164:0 poke=0x40000168:{0x3F800000|0xBF800000} poke=0x4000016C:0
// PON_FIXTURE follow: poke=0x40000170:{0|0|0x42C80000} poke=0x40000174:{0|0|0x41200000} poke=0x40000178:{0|0|0xC2C80000}
// PON_FIXTURE follow: poke=0x4000017C:0x3F800000
// PON_FIXTURE follow: poke=0x4000051C:{0x4C800000|0x4C800000|0x4C800000|0} poke=0x400006D4:{0|0|0x800}
// PON_FIXTURE follow: poke=0x400006E0:{0|0|0x40000000}
// PON_FIXTURE follow: poke=0x40000854:{0|0x42C80000} poke=0x40000858:{0x43480000|0x437A0000} poke=0x4000085C:{0x43FA0000|0x41200000}
// PON_FIXTURE follow: poke=0x40000860:{0x43480000|0} poke=0x40000864:{0x43480000|0x43160000} poke=0x40000868:{0xC3FA0000|0}
// PON_FIXTURE follow: poke=0x400008F0:{0x43480000|0x41200000|0x42C80000} poke=0x400008F4:{0x43480000|0x437A0000}
// PON_FIXTURE follow: poke=0x400008F8:{0x43FA0000|0x41200000}
// PON_FIXTURE follow: poke=0x4C800178:{0x4C900000|0x4C900000|0} poke=0x4C9006D4:{0x4CA00000|0x4CA00000|0}
// PON_FIXTURE follow: poke=0x4CA00034:{0x4CA00100|0x4CA00100|0} poke=0x4CA00100:{0x17CB0000|0x08530000|0x00010000|0x084B0000|0x17CC0000}
// PON_FIXTURE follow: poke=0x4C800408:{0|1|1} poke=0x4C80040C:{0|0x3F800000} poke=0x4C800410:0
// PON_FIXTURE follow: poke=0x4C800414:{0x3F800000|0xBF800000}
// PON_FIXTURE follow: poke=0x4C8000CC:{0|0x42C80000} poke=0x4C8000D0:{0|0x42480000|0x43480000} poke=0x4C8000D4:0
// PON_FIXTURE follow: poke=0x002EEC54:0x4C200000 poke=0x4C200144:0x4C300000 poke=0x4C300178:0x4C400000 poke=0x4C4005D4:{0|4|4}
// PON_FIXTURE follow: poke=0x002EF594:0x4C500000 poke=0x4C5001C0:{0|1|1} poke=0x4C5001B4:{0|1}
// PON_FIXTURE follow: poke=0x002EF5AC:{0|1} poke=0x002EF5B0:{0|1} poke=0x002CF6AC:{1|1|0}
// PON_FIXTURE follow: poke=0x002CF6B8:{0xC3FA0000|0xC3FA0000|0x43FA0000}
// PON_FIXTURE follow: poke=0x4F00016C:{0|0x43480000|0xC3480000} poke=0x4F000170:{0x43960000|0x43480000|0x42C80000|0xC3480000}
// PON_FIXTURE follow: poke=0x4F000174:{0x43FA0000|0xC3FA0000|0x41200000} poke=0x4F000178:{0|0x41200000}
// PON_FIXTURE follow: poke=0x4F00017C:{0x430C0000|0x42C80000} poke=0x4F000180:{0|0xC1200000}
// PON_FIXTURE follow: poke=0x4F000184:{0x42340000|0x42200000} poke=0x4F000188:{0|0x41200000}
// PON_FIXTURE follow: poke=0x4F00018C:{0|0|0|0|1|0x100|0x10000|0x1000000|0x10100}
// PON_FIXTURE follow: poke=0x4F000190:{0|0x100|0x10000|0x10100}
// PON_FIXTURE follow: poke=0x4F000194:{0|0|1|0x10000|0x10100|0x100} poke=0x4F000198:{0|1} poke=0x4F00019C:0x43AF0000
// PON_FIXTURE follow: poke=0x4F0001A0:{0|0|0x41200000} poke=0x4F0001A4:{0|0|0x43480000} poke=0x4F0001A8:{0|0|0x40A00000}
// PON_FIXTURE follow: poke=0x4F0001B0:{0|0x41A00000} poke=0x4F0001BC:{0x447A0000|0x43C80000|0x43E60000|0x43160000|0xC3480000}
// PON_FIXTURE follow: poke=0x4F0001C0:{0|9|20} poke=0x4F0001D4:{0|0|0|1}
// PON_FIXTURE follow: poke=0x4F0001D8:{0x42340000|0x42200000} poke=0x4F0001DC:{0|0|3} poke=0x4F0001E0:{0|1}
// PON_FIXTURE follow: poke=0x4F0001E4:{0|0x41200000} poke=0x4F0001E8:{0|0|2}
// PON_FIXTURE follow: poke=0x4F0001EC:{0|0|0|1|0x100|0x1000000|0x10000|0x1010000}
// PON_FIXTURE follow: poke=0x4F0001F4:{0|1|5} poke=0x4F0002EC:{0|5}
// PON_FIXTURE follow: stub=0x00047263:{0x4D000000|0x4D000200}
// PON_FIXTURE follow: poke=0x4D0000BC:{1|1|0} poke=0x4D0000D0:0x4D100000 poke=0x4D000064:0x42C80000
// PON_FIXTURE follow: poke=0x4D000068:{0x43960000|0x43160000} poke=0x4D00006C:0x41200000 poke=0x4D000070:{0|0|0x7F800000}
// PON_FIXTURE follow: poke=0x4D000074:{0x3F333333|0x3F800000|0x3E99999A} poke=0x4D000078:{0x3F000000|0}
// PON_FIXTURE follow: poke=0x4D0002BC:{0|1} poke=0x4D0002D0:0 poke=0x4D000264:0 poke=0x4D000268:0x43480000
// PON_FIXTURE follow: poke=0x4D00026C:0 poke=0x4D000270:0 poke=0x4D000274:{0x3F333333|0x3F000000} poke=0x4D000278:0
// PON_FIXTURE follow: poke=0x4D100080:{0|0x4D100100|0x4D100100} poke=0x4D100100:{0|0x4D100200|0x4D100200}
// PON_FIXTURE follow: poke=0x4D100204:{0|1|1}
// PON_FIXTURE follow: stub=0x0004D2EE:{0x4D400000} out=0x0004D2EE:8:{0|1|1}
// PON_FIXTURE follow: poke=0x4D400000:{0x43480000|0} poke=0x4D400004:{0x43480000|0x42C80000} poke=0x4D400008:{0xC3480000|0x43C80000}
// The matrix, vector and CRT helpers run for real (their results are read back
// from the stack). The `swept` flag reaches KeepDistance as a whole stack word
// whose upper bytes are left over from the stick value (only the low byte is
// read). argmask: Vec3_Length takes no stack argument (push-count heuristic).
// dead: 0x567BE counts m_C0 up only with actor AI flag 0x800, which was just
// tested clear (a re-test of the same word); so m_C0 is 0 before 0x567EB counts
// it to 1, and 0x56806-0x56851 (m_C0 >= 10) cannot run. 0x55D28: the stationary
// path was entered with both sticks 0 (sy, sx are the sticks times +-1). The
// wall branch is entered with off.y < -25, so |off.y| - 25 > 0 and off.y < 0:
// the other arms of its nested |x| expressions cannot run.
// PON_TEST: conv=thiscall args=ptr,{0|1} ret=void use=follow seeds=2048
// PON_TEST: execute=0x00038AF6,0x00110BEC,0x0004CA81,0x00111E88,0x0002DFFA,0x00111D73,0x001126B2,0x00112698
// PON_TEST: execute=0x0011253F,0x00110AD3,0x00110252,0x00111F9D,0x00112F5E,0x00023E46,0x0011209F,0x0011012B
// PON_TEST: execute=0x00110F9A,0x00019E36,0x001F91A8,0x001FA0A4,0x001F9FF4
// PON_TEST: argmask=0x00019E36:0:0 argmask=0x00019E36:1:0 argmask=0x00019E36:2:0
// PON_TEST: dead=0x000567BE-0x000567C3 dead=0x00056806-0x00056855 dead=0x00055D28-0x00055D35
// PON_TEST: dead=0x0005647C-0x0005647F dead=0x0005649E-0x000564A1 dead=0x000564B3-0x000564CE dead=0x000564EE-0x000564F1
// PON_TEST: dead=0x00056508-0x0005650B dead=0x00056517-0x0005652F dead=0x00056552-0x00056555 dead=0x0005656C-0x0005656F
// PON_TEST: dead=0x00056581-0x0005659C
PON_FUNC(0x00055471) void CFollowCamera2::Update(SX2ActorAI* ai, int reset) {
    if (ai == NULL)
        return;
    if (m_blender->m_DC)
        m_blender->m_DC = 0;
    while (0.0f > m_blender->m_pad->m_24)
        m_blender->m_pad->m_24 = m_blender->m_pad->m_24 + 360.0f;
    while (m_blender->m_pad->m_24 > 360.0f)
        m_blender->m_pad->m_24 = m_blender->m_pad->m_24 - 360.0f;
    // reset requests (FollowCamera_SetFlagEF; m_94 below)
    if (m_EF) {
        FollowCam_ResetEye(this, ai, g_followCamEyeHeight);
        m_BC = 1000.0f;
        m_91 = 0;
        m_94 = 0;
        m_EE = 1;
        m_95 = 0;
        m_EF = 0;
        m_D4 = 1;
    }
    if (m_94) {
        f32 height;
        if ((ai->m_5D4 & 0x800) && !m_blender->m_D0)
            height = 250.0f;
        else
            height = 200.0f;
        FollowCam_ResetEye(this, ai, height);
        m_BC = 1000.0f;
        m_91 = 0;
        m_94 = 0;
        m_EE = 1;
        m_95 = 0;
    }
    CCamBlender* blender = m_blender;
    if ((blender->m_CF && (ai->m_5D4 & 0x800)) || blender->m_DD) {
        m_8D = 1;
        SX2Actor* actor = ai->m_41C;
        if (actor != NULL && actor->m_ai != NULL && actor->m_ai->m_6D4 != NULL && actor->m_ai->m_6D4->m_34 != NULL) {
            u16 anim = actor->m_ai->m_6D4->m_34->id;
            if (anim != 0x17CB && anim != 0x17CC && anim != 0x853 && anim != 0x84B)
                blender->m_DD = 0;
        }
    } else {
        blender->m_CF = 0;
    }
    // fov and roll fades (SetFov, SetRoll)
    if (m_fovFrames > 0) {
        m_E0 = 1;
        if (m_fovTarget != m_fovGoal) {
            m_fovGoal = m_fovGoal + (m_fovTarget - m_fovGoal) / (f32)m_fovFrames;
            m_fovFrames = m_fovFrames - 1;
        }
    } else if (!m_E0) {
        m_fovGoal = g_cameraDefaultFov;
    }
    if (m_rollFrames > 0) {
        m_EC = 1;
        if (m_rollTarget != m_rollGoal) {
            m_rollGoal = m_rollGoal + (m_rollTarget - m_rollGoal) / (f32)m_rollFrames;
            m_rollFrames = m_rollFrames - 1;
        }
    } else if (!m_EC) {
        m_rollGoal = 0.0f;
    }
    // the player's position (the placement's translation) and the pivot above it
    f32 h = m_eyeGoal.y - m_A0.y;
    Vec3 pos;
    pos.x = ai->m_040.m[12];
    pos.y = ai->m_040.m[13];
    pos.z = ai->m_040.m[14];
    if (m_8C) {
        FollowCam_ResetEye(this, ai, g_followCamEyeHeight);
        m_8C = 0;
        h = g_followCamEyeHeight + pos.y;
        m_D4 = 1;
        m_EF = 1;
    }
    f32 base = g_followCamPivotHeight + pos.y + m_AC.y;
    Vec3 off;                   // the eye goal relative to the pivot
    off.y = m_eyeGoal.y - base;
    off.z = m_eyeGoal.z - pos.z;
    f32 savedEyeY = m_eyeGoal.y;
    off.x = m_eyeGoal.x - pos.x;
    Vec3 pivot;
    pivot.x = pos.x;
    pivot.y = base;
    pivot.z = pos.z;
    s32 signY = 1;
    s32 signX = -1;
    if (g_invertY_002EF5AC != 0)
        signY = -1;
    if (g_invertX_002EF5B0 != 0)
        signX = 1;
    f32 sy = (f32)signY * m_blender->m_pad->stickY;
    f32 sx = (f32)signX * m_blender->m_pad->stickX;
    if (m_91) {
        if (0.25f > CamAbs(sy))
            h = h - 100.0f / m_BC * (h - (m_targetGoal.y - pos.y));
        f32 hi = m_98 ? g_followCamMaxHeightCeiling : g_followCamMaxHeight;
        if (h > hi)
            h = hi;
        if (g_followCamMinHeight > h)
            h = g_followCamMinHeight;
    }
    h = pos.y + h;
    Vec3 moved;
    moved.x = m_A0.x - pos.x;
    moved.y = m_A0.y - pos.y;
    moved.z = m_A0.z - pos.z;
    Vec3 tmp;
    // observed: when the first test below turns the eye and the m_8E branch then
    // clears the sticks, the second test reads `w` without it being set (the
    // original's stack slot; zero in the emulator, so zero here).
    Vec3 w;
    w.x = 0.0f;
    w.y = 0.0f;
    w.z = 0.0f;
    if (10.0f > Vec3_Length_00019E36(&moved) && sy == 0.0f && sx == 0.0f && !m_8F && !m_D4 &&
        !m_blender->m_DD && !m_blender->m_CE && !m_blender->m_D0) {
        // the player rests: unless something with an object blocks the view,
        // only check the view and keep the distance
        Vec3 eye = m_eyeGoal;
        Vec3 target = m_targetGoal;
        SX3Collide* c = SX3Collide_Sweep13_00047263(&target, &eye, 0.0f, 0, 0, 0, NULL, 0xF000, 0x401000, 0, 0,
                                                    0, 0);
        u8* obj;
        u8** ref;
        if (!((c->flags & 1) && (obj = (u8*)c->hit[0]) != NULL && (ref = *(u8***)(obj + 0x80)) != NULL &&
              *ref != NULL && *(s32*)(*ref + 4) != 0)) {
            if (ai->m_5E0 & 0x40000000)
                m_8F = 1;
            if (m_blender->m_D1) {
                m_targetGoal.x = pos.x;
                m_targetGoal.y = pos.y;
                m_targetGoal.z = pos.z;
                m_targetGoal.y = m_targetGoal.y + 140.0f;
                m_blender->m_D1 = 0;
            }
            m_settings.UpdateFightFocus(m_blender);
            s32 wait = (g_gamePointers->playerActor->m_ai->m_5D4 & 4) ? g_followCamWaitShort : g_followCamWaitLong;
            if (g_gamePointers->playerActor->m_ai->m_5D4 & 4) {
                CameraPad* pad = m_blender->m_pad;
                if (pad->stickY != 0.0f || pad->stickX != 0.0f) {
                    m_F4 = wait;
                } else {
                    if (m_F4 > 0)
                        m_F4--;
                    bool swept = false;
                    if (m_F4 == 0) {
                        Vec3 dir;
                        dir.x = m_eyeGoal.x - m_targetGoal.x;
                        dir.y = m_eyeGoal.y - m_targetGoal.y;
                        dir.z = m_eyeGoal.z - m_targetGoal.z;
                        dir.Normalize_00023E46();
                        Vec3 end;
                        end.x = m_eyeGoal.x + dir.x * 20.0f;
                        end.y = m_eyeGoal.y + dir.y * 20.0f;
                        end.z = m_eyeGoal.z + dir.z * 20.0f;
                        m_blender->Sweep3(&dir, 30, m_targetGoal, end, &m_F0, true, &m_F8);
                        m_F4 = wait;
                        swept = true;
                    }
                    if (g_followCamConstraintSystem != 0 && !(ai->m_5D4 & 0x800))
                        KeepDistance(ai, &pivot, swept);
                }
            }
            CBaseCamera::Update(ai, reset);
            return;
        }
        m_EF = 1;
    }
    // turn the eye offset with the sticks (in the player's frame)
    if (!m_8D || sy != 0.0f || sx != 0.0f) {
        off = *ai->m_040.Transform_0004CA81(&tmp, &off);
        if (ai->m_5E0 & 0x40000000)
            m_8F = 1;
        if (m_8F) {
            FollowCam_ResetEye(this, ai, g_followCamEyeHeight);
            off.x = m_eyeGoal.x - pos.x;
            off.y = m_eyeGoal.y - base;
            off.z = m_eyeGoal.z - pos.z;
            off = *ai->m_040.Transform_0004CA81(&tmp, &off);
            m_91 = 0;
            m_8F = 0;
        } else if (!m_8E) {
            sy = 0.0f;
            sx = 0.0f;
            m_8E = 1;
        }
        Mat4 rot;
        rot.SetEulerDegrees(sy * -3.0f, sx * -3.5f, 0.0f);
        Vec3 zero;
        zero.x = 0.0f;
        zero.y = 0.0f;
        zero.z = 0.0f;
        Vec3 up;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        Mat4 look;
        look.LookAt(&off, &zero, &up);
        rot.Concatenate(&look);
        x87 len = Vec3_Length_00019E36(&off);
        f32 lenf = (f32)len;
        off.x = (f32)(rot.m[8] * len);
        off.y = (f32)(rot.m[9] * len);
        off.z = (f32)(rot.m[10] * len);
        if (m_91)
            h = h - sy * 8.5f;
        f32 s = CamAbs(g_followCamDistance / lenf);
        off.x = off.x * s;
        off.y = off.y * s;
        off.z = off.z * s;
        off = *ai->m_040.InvTransform_0002DFFA(&tmp, &off);
        if (off.y > 200.0f)
            off.y = 200.0f;
        f32 lo = m_settings.m_holdFrames != 0 ? g_followCamFocusMinY : -250.0f;
        if (lo > off.y)
            off.y = lo;
    } else {
        w.x = off.x + pos.x - m_A0.x;
        w.z = off.z + pos.z - m_A0.z;
        w.y = off.y + base - m_A0.y - (g_followCamPivotHeight + m_AC.y);
    }
    if (!m_8D || sy != 0.0f || sx != 0.0f) {
        m_eyeGoal.x = off.x + pos.x;
        m_eyeGoal.y = off.y + base;
        m_eyeGoal.z = off.z + pos.z;
    } else {
        // keep the offset the eye had from the old position (at the full distance with m_92)
        if (m_92) {
            w = *ai->m_040.Transform_0004CA81(&tmp, &w);
            w.Normalize_00023E46();
            f32 s = CamAbs(g_followCamDistance);
            w.x = w.x * s;
            w.y = s * w.y;
            w.z = w.z * s;
            w = *ai->m_040.InvTransform_0002DFFA(&tmp, &w);
        }
        off = w;
        m_eyeGoal.x = w.x + pos.x;
        m_eyeGoal.y = w.y + base;
        m_eyeGoal.z = w.z + pos.z;
    }
    if (m_91) {
        // pulled in: m_BC (+15) from the pivot, at height h
        off.x = m_eyeGoal.x - pos.x;
        off.y = m_eyeGoal.y - base;
        off.z = m_eyeGoal.z - pos.z;
        off.Normalize_00023E46();
        f32 s = CamAbs(m_BC + 15.0f);
        off.x = off.x * s;
        m_eyeGoal.x = off.x + pos.x;
        off.y = s * off.y;
        off.z = off.z * s;
        m_eyeGoal.y = off.y + base;
        m_eyeGoal.z = off.z + pos.z;
        m_eyeGoal.y = h;
        m_ED = 0;
    }
    if (m_blender->m_D1) {
        m_eyeGoal.y = h;
        m_blender->m_D1 = 0;
    }
    m_targetGoal.x = pos.x;
    m_targetGoal.y = pos.y;
    m_targetGoal.z = pos.z;
    m_targetGoal.y = m_targetGoal.y + 140.0f;
    // over a slope ahead of the actor (normal y between 0.5 and 0.9): the eye
    // goes m_9C above the actor, at most 200 above the pivot
    f32 lift = 0.0f;
    if (m_96 && ai->m_41C->m_408 != 0) {
        Vec3 f;
        f.x = m_targetGoal.x - m_eyeGoal.x;
        f.z = m_targetGoal.z - m_eyeGoal.z;
        f.y = 0.0f;
        f.Normalize_00023E46();
        SX2Actor* actor = ai->m_41C;
        if (actor->m_40C.z * f.z + actor->m_40C.y * f.y + f.x * actor->m_40C.x > 0.0f) {
            Vec3 from;
            Vec3 to;
            from.x = actor->m_pos.x;
            from.y = actor->m_pos.y;
            from.z = actor->m_pos.z;
            to.x = from.x;
            to.z = from.z;
            to.y = from.y - 25.0f;
            from.y = from.y + 5.0f;
            SX3Collide* c = SX3Collide_Sweep13_00047263(&from, &to, 0.0f, 0, 0, 0, NULL, 0xF000, 0x401000, 0, 0, 0, 0);
            if (c->flags & 1) {
                f32 ny = (c->firstHitNormal.z + c->firstHitNormal.x) * 0.0f + c->firstHitNormal.y;
                if (ny > 0.5f && 0.9f > ny) {
                    m_eyeGoal.y = ai->m_41C->m_pos.y + m_9C;
                    off.y = m_eyeGoal.y - base;
                    if (off.y > 200.0f) {
                        lift = off.y - 200.0f;
                        off.y = 200.0f;
                        m_eyeGoal.y = m_eyeGoal.y - lift;
                    }
                    h = m_eyeGoal.y;
                }
            }
        }
    }
    // walls (Sweep3 from the target) and ceilings (a ray up through the eye)
    m_F0 = 0;
    m_98 = 0;
    if (CameraWallsEnabled() && !m_94) {
        Vec3 v;
        v.x = m_eyeGoal.x - pos.x;
        v.y = m_eyeGoal.y - base;
        v.z = m_eyeGoal.z - pos.z;
        v.Normalize_00023E46();
        f32 s;
        if (-25.0f > off.y && !m_blender->m_CE && !m_blender->m_D0 && !(ai->m_5D4 & 0x800)) {
            m_95 = 1;
            s = CamAbs(CamAbs(g_followCamDistance) - CamAbs(CamAbs(off.y) - 25.0f));
        } else {
            if (off.y >= -25.0f)
                m_95 = 0;
            s = CamAbs(g_followCamDistance);
        }
        Vec3 p;
        p.x = v.x * s + pos.x;
        p.y = v.y * s + base;
        p.z = v.z * s + pos.z;
        if (m_91)
            p.y = h;
        m_eyeGoal = *m_blender->Sweep3(&v, 30, m_targetGoal, p, &m_F0, true, &m_F8);
        Vec3 below;
        Vec3 above;
        below.x = m_eyeGoal.x;
        below.y = m_eyeGoal.y - 25.0f;
        below.z = m_eyeGoal.z;
        above.x = m_eyeGoal.x;
        above.y = m_eyeGoal.y + g_followCamCeilingProbe;
        above.z = m_eyeGoal.z;
        if (DebugDrawCameraRays())
            DebugDraw5_00023ECD(1, &below, &above, 0, 5.0f);
        SX3Collide* c = SX3Collide_Sweep13_00047263(&below, &above, 0.0f, 0, 0, 0, NULL, 0xF000, 0x401000, 0, 0, 0, 0);
        if (c->flags & 1) {
            m_98 = 1;
            m_eyeGoal = c->firstHitPos;
            m_eyeGoal.y = m_eyeGoal.y - g_followCamCeilingGap;
            h = m_eyeGoal.y;
        } else {
            m_98 = 0;
        }
    }
    // the pulled-in distance m_BC: shortened to the wall hit, grown back (to
    // 1000, "free", above 475) after 10 updates without one
    if (!(ai->m_5D4 & 0x800)) {
        if (m_F0 && !m_ED) {
            m_92 = 1;
            m_91 = 1;
            Vec3 e;
            e.x = m_eyeGoal.x;
            e.y = m_eyeGoal.y;
            e.z = m_eyeGoal.z;
            if (m_98)
                e.y = e.y + lift + g_followCamCeilingGap;
            e.x = e.x - pos.x;
            e.y = e.y - base;
            e.z = e.z - pos.z;
            if (ai->m_5D4 & 0x800)
                m_C0++;
            else
                m_C0 = 0;
            if (m_BC > Vec3_Length_00019E36(&e)) {
                m_BC = (f32)Vec3_Length_00019E36(&e);
            } else {
                m_C0++;
                if ((f32)m_C0 >= 10.0f) {
                    m_BC = m_BC + ((ai->m_5D4 & 0x800) ? 50.0f : 25.0f);
                    if (m_BC > 475.0f) {
                        m_BC = 1000.0f;
                        m_91 = 0;
                    }
                }
            }
        } else {
            if ((m_91 && 10.0f > m_blender->m_pad->m_04 && m_blender->m_pad->m_04 > -10.0f) || m_98)
                m_C0 = 10;
            s32 count = m_C0;
            if ((f32)count >= 10.0f) {
                f32 dist = m_BC * 1.0357895f;
                h = h + 2.0f;
                m_BC = dist;
                if (dist > 475.0f) {
                    m_91 = 0;
                    m_BC = 1000.0f;
                }
            }
            m_C0 = count + 1;
            m_92 = 0;
        }
    } else {
        if (m_F0 && !m_ED)
            m_91 = 1;
        Vec3 e;
        e.x = m_eyeGoal.x - pos.x;
        e.y = m_eyeGoal.y - base;
        e.z = m_eyeGoal.z - pos.z;
        x87 dist = Vec3_Length_00019E36(&e);
        m_BC = (f32)dist;
        if (dist > 475.0f) {
            m_BC = 1000.0f;
            m_91 = 0;
        }
    }
    if (m_blender->m_DD)
        m_C0 = 0;
    if (m_91) {
        Vec3 e;
        e.x = m_A0.x - pos.x;
        e.y = m_A0.y - pos.y;
        e.z = m_A0.z - pos.z;
        // observed: compared with 0 and computed again, neither result used
        (void)(Vec3_Length_00019E36(&e) > 0.0f);
        Vec3_Length_00019E36(&e);
        if (!(ai->m_5D4 & 0x800)) {
            e.x = m_eyeGoal.x - pos.x;
            e.y = m_eyeGoal.y - base;
            e.z = m_eyeGoal.z - pos.z;
            e.Normalize_00023E46();
            f32 dist = m_BC;
            m_eyeGoal.x = e.x * dist + pos.x;
            m_eyeGoal.y = e.y * dist + base;
            m_eyeGoal.z = e.z * dist + pos.z;
        }
        m_eyeGoal.y = h;
    }
    if (m_blender->m_D0)
        m_eyeGoal.y = savedEyeY;
    // with AI flag 0x800: reset (m_94) when the eye comes close to the AI's
    // points, or by the pad angle (m_24) in the blender's m_D0/m_CE modes
    Vec3 a;
    a.x = ai->m_760.x - m_eyeGoal.x;
    a.y = ai->m_760.y - m_eyeGoal.y;
    a.z = ai->m_760.z - m_eyeGoal.z;
    Vec3 b;
    b.x = ai->m_754.x - m_eyeGoal.x;
    b.y = ai->m_754.y - m_eyeGoal.y;
    b.z = ai->m_754.z - m_eyeGoal.z;
    Vec3 c;
    c.x = ai->m_7F0.x - m_eyeGoal.x;
    c.y = ai->m_7F0.y - m_eyeGoal.y;
    c.z = ai->m_7F0.z - m_eyeGoal.z;
    f32 la = (f32)Vec3_Length_00019E36(&a);
    f32 lb = (f32)Vec3_Length_00019E36(&b);
    f32 lc = (f32)Vec3_Length_00019E36(&c);
    if (ai->m_5D4 & 0x800) {
        CCamBlender* bl = m_blender;
        if (bl->m_D0) {
            if ((30.0f > bl->m_pad->m_24 || bl->m_pad->m_24 > 330.0f) && m_91)
                m_94 = 1;
        } else if (bl->m_CE) {
            if ((30.0f > bl->m_pad->m_24 || bl->m_pad->m_24 > 330.0f) && m_91)
                m_ED = 1;
        } else if (25.0 > la || 40.0 > lb || 40.0 > lc) {
            m_94 = 1;
        }
        if (m_94 && 190.0f > bl->m_pad->m_24 && bl->m_pad->m_24 > 170.0f)
            m_94 = 0;
    }
    m_8D = 0;
    m_A0.x = pos.x;
    m_A0.y = pos.y;
    m_A0.z = pos.z;
    m_settings.UpdateFightFocus(m_blender);
    if ((g_gamePointers->playerActor->m_ai->m_5D4 & 4) && m_blender->m_pad->stickY == 0.0f &&
        m_blender->m_pad->stickX == 0.0f && g_followCamConstraintSystem != 0 && !(ai->m_5D4 & 0x800))
        KeepDistance(ai, &pivot, false);
    CBaseCamera::Update(ai, reset);
}
