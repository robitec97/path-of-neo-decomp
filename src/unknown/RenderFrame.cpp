// RenderFrame.cpp - the translation unit 0x000A7E6C-0x000A884C (name and
// directory unknown; descriptive). See docs/findings/RenderPlatform.md.
//
// The frame's world render: animated material cameras that render into the
// eight extra viewports, the world draw and the frame function SX2Game calls.
//
// Bounds: RenderPlatform.cpp ends with the platform init (0x000A7D58);
// SX3FastInstanceDraw.cpp (0x000A884D) follows. This file's .bss is
// 0x00303E00-0x0030695F (the saved main viewport, seven target viewport
// slots, the nine viewports and three flags); its .data is the static
// std::string 0x002D0D9C, whose atexit thunk runs before the viewports'
// constructors in the dynamic initializers (0x0021901C-0x0021905A).
#include <pon/pon.h>
#include <pon/crt.h>

#include "unknown/RenderPlatform.h"
#include "unknown/VectorMath.h"

// ---- externals -------------------------------------------------------------------------------
PON_REF(0x00303E28, &g_renderViewports);

extern RenderViewport* g_frameViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_frameViewport_002EEC5C);
extern u32 g_framePlatformFlags_002EED30;       // bit 0 paused, bit 5 no world draw
PON_REF(0x002EED30, &g_framePlatformFlags_002EED30);
extern s32 g_framePlatformArg_002EF238;         // the platform init's argument (2: draw)
PON_REF(0x002EF238, &g_framePlatformArg_002EF238);
extern f32 g_frameRimStep_002EECC4;
PON_REF(0x002EECC4, &g_frameRimStep_002EECC4);
extern void (*g_pfFrame_002EF348)();
PON_REF(0x002EF348, &g_pfFrame_002EF348);
extern void (*g_pfFrameEffects_002EF398)(s32 running, s32 a2, f32 step);
PON_REF(0x002EF398, &g_pfFrameEffects_002EF398);
extern s32 g_frame_0034B1E8;                    // set around a target viewport's draw
PON_REF(0x0034B1E8, &g_frame_0034B1E8);

struct FrameDebugSettings {
    u8 m_000[0x1A8];
    s32 m_1A8;              // 0x1A8: cleared during an off-screen draw
    u8 m_1AC[0x1F8 - 0x1AC];
    s32 m_1F8;              // 0x1F8
    u8 m_1FC[0x2B8 - 0x1FC];
    s32 renderTargets;      // 0x2B8: draw the target viewports
    u8 m_2BC[0x2DC - 0x2BC];
    s32 m_2DC;              // 0x2DC: actor effects run
    u8 m_2E0[0x2E8 - 0x2E0];
    s32 m_2E8;              // 0x2E8: the Louie UI is drawn
};
extern FrameDebugSettings* g_frameDebug_002EF594;
PON_REF(0x002EF594, &g_frameDebug_002EF594);

// An animated material record (0xE0 bytes) of the game's material list
// (game pointers +0x13C): flag 8 marks a camera that renders into a viewport.
struct CamCurve;
struct FrameMatAnim {
    u8 m_00[0x20];
    u8 flags;               // 0x20: 8 animated
    u8 m_21[0x30 - 0x21];
    u8 curves[8][0x10];     // 0x30: position x/y/z, target x/y/z, roll, fov (CamCurve)
    s32 target;             // 0xB0: index of the target viewport slot
    u8 m_B4[4];
    f32 time;               // 0xB8: advanced by 0.4 a frame, wraps after 60
    u8 m_BC[0xE0 - 0xBC];
};
PON_SIZE(FrameMatAnim, 0xE0);
struct FrameMatList {
    u8 m_00[0x50];
    u32 count;              // 0x50
    u8 m_54[0xA0 - 0x54];
    u8* entries;            // 0xA0: count records of 0xE0 bytes
};
struct FrameGamePointers {
    u8 flags0;
    u8 flags1;              // 0x001: 8 while a target viewport is drawn
    u8 m_002[0x13C - 0x002];
    FrameMatList* materials;    // 0x13C
    void** m_140;           // 0x140: object with virtual methods (slot 42 per frame)
};
extern FrameGamePointers* g_frameGamePointers_002EEC54;
PON_REF(0x002EEC54, &g_frameGamePointers_002EEC54);

void CamCurve_Evaluate(CamCurve* curve, f32 time, f32* out);    // AnimEd\Camera.cpp
PON_REF(0x0005312C, &CamCurve_Evaluate);
void Actors_PrepareFrame_000B2CD0(s32 a);
PON_REF(0x000B2CD0, &Actors_PrepareFrame_000B2CD0);
void Frame_Fn_000BB020();
PON_REF(0x000BB020, &Frame_Fn_000BB020);
void Frame_Fn_000C3AE9(FrameMatList* list);
PON_REF(0x000C3AE9, &Frame_Fn_000C3AE9);
void Frame_Fn_000C3A1A(FrameMatList* list);
PON_REF(0x000C3A1A, &Frame_Fn_000C3A1A);
void SX2Game_UpdateActorEffects_00041375();
PON_REF(0x00041375, &SX2Game_UpdateActorEffects_00041375);
void SX2Game_UpdateViewport_00041F84();
PON_REF(0x00041F84, &SX2Game_UpdateViewport_00041F84);
void SX2Game_Fn41F7F_00041F7F();
PON_REF(0x00041F7F, &SX2Game_Fn41F7F_00041F7F);

// The SG display (0x0015F1CC returns it): two matrices it renders with.
class FrameDisplay {
public:
    void Fn_0015F444();
    s16 Fn_0015F30D(const Mat4* m);
    u8 m_00000[0x2AED4];
    Mat4 view;              // 0x2AED4
    Mat4 world;             // 0x2AF14
};
PON_REF(0x0015F444, &FrameDisplay::Fn_0015F444);
PON_REF(0x0015F30D, &FrameDisplay::Fn_0015F30D);
FrameDisplay* Frame_GetDisplay_0015F1CC();
PON_REF(0x0015F1CC, &Frame_GetDisplay_0015F1CC);
void Frame_Fn_0015F134(Mat4* m);
PON_REF(0x0015F134, &Frame_Fn_0015F134);

class LouieManagerFrame {
public:
    void Render();          // 0x001458C0
};
PON_REF(0x001458C0, &LouieManagerFrame::Render);
extern LouieManagerFrame* g_frameLouie_002EFB4C;
PON_REF(0x002EFB4C, &g_frameLouie_002EFB4C);
class SX3PostFXFrame {
public:
    void Update();          // 0x000AB5CC (SX3PostFX.cpp)
};
PON_REF(0x000AB5CC, &SX3PostFXFrame::Update);

// ---- data (.bss) ---------------------------------------------------------------------------
PON_DATA(0x00303E00) RenderViewport* g_renderMainViewport;            // the viewport current at frame start
PON_DATA(0x00303E04) RenderViewport* g_renderTargetViewports[7];      // filled by the material cameras
PON_DATA(0x00306954) s32 g_renderNoMainDraw;                          // the main view is not drawn
PON_DATA(0x00306958) s32 g_renderTargetPortalSector;                  // target views start in a portal sector
PON_DATA(0x0030695C) s32 g_renderTargetOneSector;                     // target views draw one sector only

// ---- functions -------------------------------------------------------------------------------
// PON_TEST: ret=ptr poke=0x00303E00:{0|0x43000000}
PON_FUNC(0x000A7E6C) RenderViewport* Render_GetMainViewport() {
    return g_renderMainViewport;
}

// Advances the time of every animated material by 0.4 (back to 0 past 60).
// PON_TEST: ret=void poke=0x002EEC54:0x40500100 poke=0x4050023C:0x40600100 poke=0x40600150:{0|1|2|3}
// PON_TEST: poke=0x406001A0:0x41000000 poke=0x41000020:{0|8|9} poke=0x410000B8:{0|0x42700000|0x426E6666|0x426FFFFF}
// PON_TEST: poke=0x41000100:{8|0} poke=0x41000198:{0x42690000|0x7FC00000} poke=0x410001E0:8 poke=0x41000278:0x41200000
PON_FUNC(0x000A7E72) void Materials_UpdateTime() {
    FrameMatList* list = g_frameGamePointers_002EEC54->materials;
    u32 offset = 0;
    for (u32 i = 0; i < list->count; i++) {
        FrameMatAnim* m = (FrameMatAnim*)(list->entries + offset);
        if (m->flags & 8) {
            f32 t = m->time + 0.4f;
            m->time = t;
            if (t > 60.0f)
                m->time = 0.0f;
        }
        list = g_frameGamePointers_002EEC54->materials;
        offset += 0xE0;
    }
}

// The camera's compiler-generated copy (the matrix with Mat4::operator=).
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x000A7ED1) RenderCamera& RenderCamera::operator=(const RenderCamera& other) {
    override = other.override;
    matrix = other.matrix;
    memcpy(&target, &other.target, 0x7C - 0x44);
    return *this;
}

// The world is drawn unless the game pointers' flag 8 is set, the platform is
// not in mode 2, the viewport hides it (+0x4C0) or platform flag 0x20 is set.
// PON_TEST: ret=bool poke=0x002EEC54:0x40500100 poke=0x40500100:{0|8|0} poke=0x002EF238:{2|2|1}
// PON_TEST: poke=0x002EEC5C:{0|0x43000000|0x43000000} poke=0x430004C0:{0|1|0} poke=0x002EED30:{0|0x20|1|0x21}
PON_FUNC(0x000A7F44) u8 Render_WorldVisible() {
    if (g_frameGamePointers_002EEC54->flags0 & 8)
        return 0;
    if (g_framePlatformArg_002EF238 != 2)
        return 0;
    if (g_frameViewport_002EEC5C != NULL && g_frameViewport_002EEC5C->m_4C0 != 0)
        return 0;
    return ~(u8)((u8)g_framePlatformFlags_002EED30 >> 5) & 1;
}

// The viewport's compiler-generated copy: the matrices and the camera by their
// operator=, the rest member by member (the two bytes after +0x2D5 are padding
// and are not copied).
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x000A7F79) RenderViewport& RenderViewport::operator=(const RenderViewport& other) {
    viewProj = other.viewProj;
    memcpy(&x, &other.x, 0x94 - 0x40);
    proj = other.proj;
    m_0D4 = other.m_0D4;
    memcpy(worldPlanes, other.worldPlanes, 0x234 - 0x114);
    camera = other.camera;
    memcpy(&dt, &other.dt, 0x2D4 - 0x2B0);
    fixedDt = other.fixedDt;
    noPortals = other.noPortals;
    memcpy(&sortPool, &other.sortPool, 0x4CC - 0x2D8);
    return *this;
}

// Draws the world of the current viewport (actors, background, materials);
// the main draw also runs the frame hook and the game object's slot 42, and
// unless `noEffects` the actor effects. Debug setting 0x1A8 is cleared during
// an off-screen draw.
// PON_TEST: args={0|1},{0|1|0x100} ret=void poke=0x002EF594:0x40800000 poke=0x408001A8:{0|5}
// PON_TEST: poke=0x408002DC:{0|1|1} poke=0x408001F8:int stub=0x000A7F44:{0|1|1|1} poke=0x002EEC54:0x40500100
// PON_TEST: poke=0x4050023C:0x40600100 poke=0x40500240:{0|0x40700100|0x40700100} poke=0x40700100:0x002ACDBC
// PON_TEST: poke=0x002EF348:{0|0x00023ECD} poke=0x002EF398:0x000187A3 poke=0x002EED30:{0|1|3} poke=0x002EECC4:float
PON_FUNC(0x000A82FC) void Render_DrawWorld(s32 offscreen, u8 noEffects) {
    s32* flag = &g_frameDebug_002EF594->m_1A8;
    s32 saved = *flag;
    if (offscreen != 0)
        *flag = 0;
    if (Render_WorldVisible()) {
        Actors_PrepareFrame_000B2CD0(0);
        Frame_Fn_000BB020();
        Frame_Fn_000C3AE9(g_frameGamePointers_002EEC54->materials);
        Frame_Fn_000C3A1A(g_frameGamePointers_002EEC54->materials);
        if (offscreen == 0) {
            if (g_pfFrame_002EF348 != NULL)
                g_pfFrame_002EF348();
            void** object = g_frameGamePointers_002EEC54->m_140;
            if (object != NULL)
                ((void(__thiscall*)(void*))((void**)*object)[42])(object);
        }
        if (g_frameDebug_002EF594->m_2DC != 0 && !noEffects) {
            SX2Game_UpdateActorEffects_00041375();
            g_pfFrameEffects_002EF398(~g_framePlatformFlags_002EED30 & 1, g_frameDebug_002EF594->m_1F8,
                                      g_frameRimStep_002EECC4);
        }
    }
    g_frameDebug_002EF594->m_1A8 = saved;
}

// For every animated material: copies the current viewport into the next
// extra viewport, files it in its target slot and points its camera along the
// material's curves (position and target with z negated, roll + 180, fov);
// the target views are 256 x 192. Returns the number set up.
// PON_FIXTURE mat: poke=0x002EEC54:0x40500100 poke=0x4050023C:0x40600100 poke=0x40600150:{0|1|2|3}
// PON_FIXTURE mat: poke=0x406001A0:0x41000000 poke=0x41000020:{0|8|9} poke=0x410000B0:{0|3|6} poke=0x410000B8:float
// PON_FIXTURE mat: poke=0x41000100:{8|0} poke=0x41000190:{1|2} poke=0x41000198:float poke=0x410001E0:8
// PON_FIXTURE mat: poke=0x41000270:{4|5} poke=0x41000278:0x41200000 poke=0x002EEC5C:0x43000000
// PON_FIXTURE mat: out=0x0005312C:2:float
// PON_TEST: ret=int use=mat
PON_FUNC(0x000A83C9) s32 Render_SetupMaterialCameras() {
    s32 count = 0;
    FrameMatList* list = g_frameGamePointers_002EEC54->materials;
    if (list->count != 0) {
        u32 offset = 0;
        RenderViewport* vp = g_renderViewports;
        for (u32 i = 0; i < list->count; i++, offset += 0xE0) {
            FrameMatAnim* m = (FrameMatAnim*)(list->entries + offset);
            if (m->flags & 8) {
                *vp = *g_frameViewport_002EEC5C;
                g_renderTargetViewports[m->target] = vp;
                f32 t = m->time;
                Vec3 eye;
                Vec3 at;
                Vec3 up;
                f32 roll;
                f32 fov;
                CamCurve_Evaluate((CamCurve*)m->curves[0], t, &eye.x);
                CamCurve_Evaluate((CamCurve*)m->curves[1], t, &eye.y);
                CamCurve_Evaluate((CamCurve*)m->curves[2], t, &eye.z);
                eye.z = eye.z * -1.0f;
                CamCurve_Evaluate((CamCurve*)m->curves[3], t, &at.x);
                CamCurve_Evaluate((CamCurve*)m->curves[4], t, &at.y);
                CamCurve_Evaluate((CamCurve*)m->curves[5], t, &at.z);
                at.z = at.z * -1.0f;
                CamCurve_Evaluate((CamCurve*)m->curves[6], t, &roll);
                CamCurve_Evaluate((CamCurve*)m->curves[7], t, &fov);
                x87 r = (x87)roll + (x87)180.0f;
                vp->camera.position.x = eye.x;
                vp->camera.position.y = eye.y;
                vp->camera.position.z = eye.z;
                roll = (f32)-r;
                up.x = 0.0f;
                up.y = 1.0f;
                up.z = 0.0f;
                Mat4 look;
                look.SetIdentity();
                look.LookAt(&eye, &at, &up);
                Mat4 spin;
                spin.SetEulerDegrees(0.0f, 0.0f, roll);
                spin.Concatenate(&look);
                look = spin;
                Mat4 view;
                view = look;
                view.Invert();
                view.m[3] = 0.0f;
                view.m[7] = 0.0f;
                view.m[11] = 0.0f;
                view.m[15] = 1.0f;
                vp->camera.matrix = view;
                count++;
                vp->width = 0x100;
                vp->height = 0xC0;
                vp->halfFov = fov;
                vp->camera.fov = fov;
                vp++;
            }
            list = g_frameGamePointers_002EEC54->materials;
        }
    }
    return count;
}

// The frame's world render (called by SX2Game): material times and cameras,
// then each filled target viewport (debug setting 0x2B8) drawn with the
// display's matrices set from its camera and restored after, then the main
// viewport (unless 0x00306954), the Louie UI, the post effects and the frame
// end when the world is visible.
// PON_FIXTURE frame: poke=0x002EF594:0x40800000 poke=0x408002B8:{0|1|1} poke=0x408002E8:{0|1}
// PON_FIXTURE frame: poke=0x002EEC5C:0x43000000 poke=0x430004C0:{0|0|1} poke=0x430004BC:{0|0x44000000}
// PON_FIXTURE frame: poke=0x00303E04:{0|0x43100000} poke=0x00303E0C:{0|0x43200000} poke=0x00303E1C:{0|0x43100000}
// PON_FIXTURE frame: poke=0x431002E4:{0|1|2|3} poke=0x431002E8:0x45000000 poke=0x431002EC:0x45100000
// PON_FIXTURE frame: poke=0x431002F0:0x45200000 poke=0x431002F4:0x45000000 poke=0x45000001:{0|0x80}
// PON_FIXTURE frame: poke=0x45100001:{0|0x80} poke=0x45200001:{0x80|0} poke=0x432002E4:{1|0} poke=0x432002E8:0x45100000
// PON_FIXTURE frame: poke=0x432002EC:0x45000000 poke=0x00306954:{0|1|0} poke=0x00306958:{0|1} poke=0x0030695C:{0|1}
// PON_FIXTURE frame: poke=0x002EEC54:0x40500100 stub=0x0015F1CC:{0x46000000} stub=0x0015F30D:{0|1|0xFFFF|0x8000}
// PON_FIXTURE frame: stub=0x000A7F44:{0|1} poke=0x002EFB4C:0x47000000
// PON_TEST: ret=void seeds=128 use=frame
PON_FUNC(0x000A8647) void Render_Frame() {
    Materials_UpdateTime();
    Render_SetupMaterialCameras();
    g_renderMainViewport = g_frameViewport_002EEC5C;
    FrameDisplay* display = Frame_GetDisplay_0015F1CC();
    SX2Game_UpdateViewport_00041F84();
    display->Fn_0015F444();
    if (g_frameDebug_002EF594->renderTargets != 0) {
        for (u32 i = 0; i < 7; i++) {
            if (g_renderTargetViewports[i] == NULL)
                continue;
            g_frameGamePointers_002EEC54->flags1 |= 8;
            g_frameViewport_002EEC5C = g_renderTargetViewports[i];
            SX2Game_UpdateViewport_00041F84();
            FrameDisplay* d = Frame_GetDisplay_0015F1CC();
            Mat4* viewMatrix = &d->view;
            Mat4 savedView(*viewMatrix);
            Mat4* worldMatrix = &d->world;
            Mat4 savedWorld(*worldMatrix);
            Mat4 camera(g_frameViewport_002EEC5C->camera.matrix);
            Mat4 world(g_mat4Identity);
            Frame_Fn_0015F134(&world);
            camera.Concatenate(&world);
            *viewMatrix = camera;
            *worldMatrix = world;
            camera.Transpose();
            g_frame_0034B1E8 = d->Fn_0015F30D(&camera);
            RenderViewport* vp = g_frameViewport_002EEC5C;
            if (g_renderTargetOneSector != 0 && (s32)vp->visibleCount > 1) {
                vp->visibleCount = 1;
                vp = g_frameViewport_002EEC5C;
            }
            if (g_renderTargetPortalSector != 0) {
                u8* sector = (u8*)(&vp->startSector)[vp->visibleCount];
                if (sector[1] & 0x80) {
                    vp->visible[0] = sector;
                    g_frameViewport_002EEC5C->visibleCount = 1;
                }
            }
            Render_DrawWorld(1, 1);
            g_renderTargetViewports[i] = NULL;
            g_frameGamePointers_002EEC54->flags1 &= ~8;
            *viewMatrix = savedView;
            *worldMatrix = savedWorld;
            g_frame_0034B1E8 = 0;
        }
    }
    g_frameViewport_002EEC5C = g_renderMainViewport;
    if (g_renderNoMainDraw == 0) {
        SX2Game_UpdateViewport_00041F84();
        Render_DrawWorld(0, 0);
    }
    if (g_frameDebug_002EF594->m_2E8 != 0 && g_frameViewport_002EEC5C->m_4C0 == 0)
        g_frameLouie_002EFB4C->Render();
    if (g_frameViewport_002EEC5C->extras != NULL)
        ((SX3PostFXFrame*)g_frameViewport_002EEC5C->extras)->Update();
    if (Render_WorldVisible())
        SX2Game_Fn41F7F_00041F7F();
}
