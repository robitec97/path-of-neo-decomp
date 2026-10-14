// ShadowRenderList.cpp - mgBuildShadowRenderList (0x0015D307-0x0015D662): fills the
// display's shadow render list (list 0x12) with the shadow-casting lights and the
// actors and objects each light casts.
//
// File name and place are hypotheses: no __FILE__ string; the function's own
// messages name it "mgBuildShadowRenderList()", so it belongs with the SG "mg"
// display code (MG_Display.cpp, MG_DripText.cpp before it). Bounds (observed):
// MG_DripText.cpp ends with the unoptimised 0x0015D29C; the next function
// 0x0015D663 uses the .data/.bss of another unit. Its data: .rdata strings
// 0x002AD280-0x002AD307 (after MG_DripText's 65/255, 90/255), .data 0x002E1288
// (the light limit, 10) and the per-file header std::string 0x002E128C
// (destroyed by 0x0021B6D7, registered by 0x00219F01); no .bss.
#include <pon/pon.h>

#include "unknown/GamePointers.h"
#include "unknown/RimTrace.h"
#include "unknown/VectorMath.h"

// ---- externals -------------------------------------------------------------------------
// Debug marker of the graphics code (jmp to the empty 0x00023ECD in this build).
void sgGpu_Marker_001604AE(int id, const char* name);
PON_REF(0x001604AE, &sgGpu_Marker_001604AE);

extern u8 g_sgReflectionGrey;           // grey face colours (SG_Shader_Reflection.cpp)
PON_REF(0x00367D08, &g_sgReflectionGrey);

// The render list of one pass (SG render lists, 0x00168xxx); method names describe the
// virtual slot 7 (+0x1C) commands they send: (0, 0, n).
class mgShadowRenderList {
public:
    void Clear_00168C19();                          // count +0x8120 = 0, 16 words at +0x20 cleared
    void Begin_00168BB7();                          // slot 7 (0, 0, 0)
    void End_00168BC2();                            // slot 7 (0, 0, 1)
    void Command3_00168C01();                       // slot 7 (0, 0, 3)
    void Command4_00168C0D();                       // slot 7 (0, 0, 4)
    void PushMatrix_00168BCE(const Mat4* m);        // copies to +0xA0[count++], then slot 7
    void SetLightValue_001689D4(int light, int value);   // +0x20[light] = value
    void SetLightFloat_001689E3(int light, f32 value);   // +0x60[light] = value
};
PON_REF(0x00168C19, &mgShadowRenderList::Clear_00168C19);
PON_REF(0x00168BB7, &mgShadowRenderList::Begin_00168BB7);
PON_REF(0x00168BC2, &mgShadowRenderList::End_00168BC2);
PON_REF(0x00168C01, &mgShadowRenderList::Command3_00168C01);
PON_REF(0x00168C0D, &mgShadowRenderList::Command4_00168C0D);
PON_REF(0x00168BCE, &mgShadowRenderList::PushMatrix_00168BCE);
PON_REF(0x001689D4, &mgShadowRenderList::SetLightValue_001689D4);
PON_REF(0x001689E3, &mgShadowRenderList::SetLightFloat_001689E3);

// The current display (MG_Display.cpp's mgDisplayGame, pointer 0x003126A8).
class mgShadowDisplay {
public:
    mgShadowRenderList* GetRenderList_0015F39B(int list);
    s32 AddMatrix_0015F30D(const Mat4* m);         // index of the copy (0 when full)

    u8 m_00000[0x2AED4];
    Mat4 m_2AED4;           // the matrix objects are drawn with (hypothesis: world)
    Mat4 m_2AF14;           // saved and restored around the build
};
PON_REF(0x0015F39B, &mgShadowDisplay::GetRenderList_0015F39B);
PON_REF(0x0015F30D, &mgShadowDisplay::AddMatrix_0015F30D);
extern mgShadowDisplay* g_mgShadowDisplay_003126A8;
PON_REF(0x003126A8, &g_mgShadowDisplay_003126A8);

// SX3Material, as far as used here.
struct mgShadowLayer {
    u8 m_00[0x5C];
    s32 m_5C;
};
class mgShadowMaterial {
public:
    mgShadowLayer* GetTexture_000A896F(int layer);
    u8 m_00[0x4C];
    f32 m_4C;
    u8 m_50[0x60 - 0x50];
    u32 m_60;               // texture id
    u8 m_64[0xC0 - 0x64];
    u32 m_C0;               // texture handle, looked up on first use
};
PON_REF(0x000A896F, &mgShadowMaterial::GetTexture_000A896F);
struct mgShadowResource {
    u8 m_00[8];
    void* m_08;             // the material / the texture handle
};
class mgShadowResourceManager {
public:
    mgShadowResource* FindMaterial_0014B4CD(u32 id, int a2, int a3);
    mgShadowResource* FindTexture_0014B59D(u32 id, int a2, int a3);
};
PON_REF(0x0014B4CD, &mgShadowResourceManager::FindMaterial_0014B4CD);
PON_REF(0x0014B59D, &mgShadowResourceManager::FindTexture_0014B59D);
extern mgShadowResourceManager* g_resourceManager_0030FDE8;
PON_REF(0x0030FDE8, &g_resourceManager_0030FDE8);

// The patch model's render object (RTTI sgRenderObject, vftable 0x002AE4FC): slot 3
// (0x0016E8F4) adds an actor to a render list.
class mgShadowRenderer {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void Draw(void* actor, struct mgShadowModel* model, int list, int matrix);   // 0x0C
};
struct mgShadowModel {
    u8 m_00[0x4C];
    mgShadowRenderer* m_renderer;   // 0x4C
};
struct mgShadowActor {
    u8 m_000[0x144];
    struct {
        u8 m_00[0x48];
        struct {
            u8 m_00[0x40];
            mgShadowModel* model;   // 0x40: the patch model
        }* m_48;
    }* m_144;
};
// An object casting a shadow: its matrix first; flags in bytes +0x52/+0x53.
struct mgShadowObject {
    Mat4 m_matrix;
    u8 m_40[0x52 - 0x40];
    u8 m_52;                // 0x80: drawn into the light's own pass
    u8 m_53;                // 0x01: drawn with the light's projection
};
void mgShadow_DrawObject_0016C7B2(mgShadowObject* object, int list);
PON_REF(0x0016C7B2, &mgShadow_DrawObject_0016C7B2);

// A caster of one light: kind 1 actor, 2 object.
struct mgShadowCaster {
    u8 m_00[4];
    s32 m_kind;             // 0x04
    void* m_object;         // 0x08
    mgShadowCaster* m_next; // 0x0C
};

// One shadow-casting light (0x214 bytes) of the object at gamepointers+0x1B8.
struct mgShadowLight {
    f32 m_000;              // passed on when the light has no material
    u8 m_004[0xE8 - 0x004];
    Mat4 m_0E8;             // the light's matrix
    u8 m_128[0x134 - 0x128];
    u32 m_material;         // 0x134: material id, 0 = none
    u8 m_138[0x210 - 0x138];
    mgShadowCaster* m_casters;   // 0x210
};
struct mgShadowLights {
    u8 m_000[8];
    s32 m_count;            // 0x008
    u8 m_00C[0x1E8 - 0x00C];
    // 0x1E8: the lights (mgShadowLight[m_count])
    mgShadowLight* Lights() { return (mgShadowLight*)((u8*)this + 0x1E8); }
};
PON_OFFSET(mgShadowLight, m_material, 0x134);
PON_OFFSET(mgShadowLight, m_casters, 0x210);
PON_SIZE(mgShadowLight, 0x214);
PON_OFFSET(mgShadowDisplay, m_2AF14, 0x2AF14);

// ---- data ------------------------------------------------------------------------------
PON_DATA(0x002E1288) s32 g_shadowMaxLights = 10;

// ---- the function ----------------------------------------------------------------------
// For each light (at most 10): Begin, the light's material value and float (or 0 and the
// light's own float), then its casters: actors through their patch model's renderer,
// objects with their own draw (0x0016C7B2), each once for the light's projection (skipped
// for the first caster of a light without material) and once with its own matrix; End.
// The display's matrices are restored at the end (not when a texture lookup fails: that
// returns at once). Level 5 load point 2 switches the reflection shader to grey faces.
// PON_FIXTURE dbg: poke=0x002EF594:0x4A000000 poke=0x4A000154:{0|1|1|1|1|1}
// PON_FIXTURE gp: poke=0x002EEC54:0x49000000 poke=0x49000120:{5|5|4} poke=0x49000124:{2|1|2}
// PON_FIXTURE gp: poke=0x490001B8:0x48000000 poke=0x48000008:{1|2|3|0|0xFFFFFFFF|2} poke=0x002E1288:{10|10|1|0|2}
// PON_FIXTURE lights: poke=0x480001E8:float poke=0x4800031C:{0|0|0x1234} poke=0x480003F8:{0x47000000|0x47000000|0}
// PON_FIXTURE lights: poke=0x480003FC:float poke=0x48000530:{0|7} poke=0x4800060C:{0x47000100|0}
// PON_FIXTURE lights: poke=0x48000610:float poke=0x48000744:{0|9} poke=0x48000820:{0x47000200|0}
// PON_FIXTURE nodes: poke=0x47000004:{2|1|2|3} poke=0x47000008:{0x46000000|0x46100000} poke=0x4700000C:{0x47000040|0}
// PON_FIXTURE nodes: poke=0x47000044:{2|1|2} poke=0x47000048:{0x46100000|0x46000000} poke=0x4700004C:{0|0x47000080}
// PON_FIXTURE nodes: poke=0x47000084:{1|2} poke=0x47000088:0x46000000 poke=0x4700008C:0
// PON_FIXTURE nodes: poke=0x47000104:{1|2} poke=0x47000108:{0x46000000|0x46100000} poke=0x4700010C:0
// PON_FIXTURE nodes: poke=0x47000204:{2|1} poke=0x47000208:0x46100000 poke=0x4700020C:0
// Both caster objects are valid actors and objects (a random render object vptr would call an
// address whose stack cleanup the harness cannot know).
// PON_FIXTURE actor: poke=0x46000144:0x45000000 poke=0x46100144:0x45000000 poke=0x45000048:0x45100000 poke=0x45100040:{0x45200000|0x45200000|0}
// PON_FIXTURE actor: poke=0x4520004C:0x45300000 poke=0x45300000:0x002AE4FC
// PON_FIXTURE actor: poke=0x46100050:{0x01800000|0x00800000|0x01000000|0} poke=0x46000050:{0x01800000|0|0x00800000}
// PON_FIXTURE res: poke=0x0030FDE8:0x42000000 stub=0x0014B4CD:{0x41000000|0x41000000|0x41000000|0}
// PON_FIXTURE res: poke=0x41000008:{0x40F00000|0x40F00000|0x40F00000|0} poke=0x40F000C0:{0|5|5} poke=0x40F0004C:float
// PON_FIXTURE res: stub=0x0014B59D:{0x41100000|0x41100000|0x41100000|0} poke=0x41100008:int
// PON_FIXTURE res: stub=0x000A896F:{0x41200000|0} poke=0x4120005C:int
// PON_FIXTURE disp: poke=0x003126A8:0x44000000 stub=0x0015F39B:0x43000000 stub=0x0015F30D:int
// PON_FIXTURE mat: execute=0x0011012B,0x001101ED,0x0011066E,0x00110252
// PON_FIXTURE mat: deref=0x00168BCE:0:64 deref=0x0015F30D:0:64 deref=0x001101ED:0:64
// The marker 0x001604AE is a jmp to an empty function: its argument count is unknown to the
// harness, so the stale third word is masked.
// PON_TEST: ret=void seeds=192 use=dbg,gp,lights,nodes,actor,res,disp,mat argmask=0x001604AE:2:0
PON_FUNC(0x0015D307) void mgBuildShadowRenderList() {
    sgGpu_Marker_001604AE(0x51, "mgBuildShadowRenderList()");
    if (g_debugSettings->m_154 == 0)
        return;
    g_sgReflectionGrey = 0;
    if (g_gamePointers->level == 5 && g_gamePointers->loadpoint == 2)
        g_sgReflectionGrey = 1;
    mgShadowDisplay* display = g_mgShadowDisplay_003126A8;
    mgShadowRenderList* list = display->GetRenderList_0015F39B(0x12);
    list->Clear_00168C19();
    Mat4* view = &display->m_2AED4;
    Mat4 savedView(*view);
    Mat4* other = &display->m_2AF14;
    Mat4 savedOther(*other);
    mgShadowLights* lights = (mgShadowLights*)g_gamePointers->m_1B8;
    s32 count = lights->m_count;
    s32 n = g_shadowMaxLights;
    if (n >= count)
        n = count;
    for (s32 i = 0; i < n; i++) {
        mgShadowLight* light = lights->Lights() + i;
        list->Begin_00168BB7();
        u8 first = 1;
        u32 material = light->m_material;
        mgShadowCaster* node = light->m_casters;
        if (material != 0) {
            mgShadowResource* resource = g_resourceManager_0030FDE8->FindMaterial_0014B4CD(material, 0, 0x20);
            if (resource != NULL) {
                mgShadowMaterial* mat = (mgShadowMaterial*)resource->m_08;
                if (mat == NULL) {
                    RimTrace("mgBuildShadowRenderList() - Material not loaded yet\n");
                    continue;
                }
                if (mat->m_C0 == 0) {
                    mgShadowResource* texture = g_resourceManager_0030FDE8->FindTexture_0014B59D(mat->m_60, 0, 0);
                    if (texture == NULL)
                        return;
                    mat->m_C0 = (u32)texture->m_08;
                }
                mgShadowLayer* layer = mat->GetTexture_000A896F(0);
                list->SetLightFloat_001689E3(i, mat->m_4C);
                if (layer != NULL)
                    list->SetLightValue_001689D4(i, layer->m_5C);
            }
        } else {
            list->SetLightValue_001689D4(i, 0);
            list->SetLightFloat_001689E3(i, light->m_000);
        }
        for (; node != NULL; node = node->m_next) {
            if (node->m_kind == 1) {
                mgShadowActor* actor = (mgShadowActor*)node->m_object;
                mgShadowModel* model = actor->m_144->m_48->model;
                if (model == NULL) {
                    RimTrace("mgBuildShadowRenderList() - Missing patch model\n");
                    continue;
                }
                mgShadowRenderer* renderer = model->m_renderer;
                Mat4 m(light->m_0E8);
                m.Transpose();
                if (!first || material != 0) {
                    list->Command3_00168C01();
                    *view = savedView;
                    list->PushMatrix_00168BCE(&m);
                    renderer->Draw(actor, model, 0x12, 0);
                }
                list->Command4_00168C0D();
                *view = m;
                s32 index = display->AddMatrix_0015F30D(&m);
                list->Command4_00168C0D();
                renderer->Draw(actor, model, 0x12, index);
                first = 0;
            }
            if (node->m_kind == 2) {
                mgShadowObject* object = (mgShadowObject*)node->m_object;
                Mat4 m(light->m_0E8);
                if ((object->m_53 & 1) && (!first || material != 0)) {
                    list->Command3_00168C01();
                    Mat4 p;
                    p.SetProduct(&object->m_matrix, &m);
                    p.Transpose();
                    list->PushMatrix_00168BCE(&p);
                    *view = savedView;
                    mgShadow_DrawObject_0016C7B2(object, 0x12);
                }
                if (object->m_52 & 0x80) {
                    list->Command4_00168C0D();
                    *view = m;
                    mgShadow_DrawObject_0016C7B2(object, 0x12);
                    list->Command3_00168C01();
                    first = 0;
                }
            }
        }
        list->End_00168BC2();
    }
    *view = savedView;
    *other = savedOther;
}
