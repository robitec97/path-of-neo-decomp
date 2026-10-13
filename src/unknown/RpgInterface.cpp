// RpgInterface.cpp - the upgrade ("RPG") menu (0x0003E4DF-0x0003F9F5, after
// MoviePlayer.cpp and 0x0003E49D, before SX2Game.cpp) and the SU_LinkList
// instances the file emitted. See RpgInterface.h for what is known and what is
// hypothesis.
#include "RpgInterface.h"

#include <pon/crt.h>

#include "Matrix/Shared/General/SX3Player.h"
#include "unknown/RimTrace.h"

// ---- externals -----------------------------------------------------------------------------
PON_REF(0x0014A9F7, &SU_LinkList<RpgItem>::Clear);

// The sector holding an object (NULL if none); its +2 byte gets bit 3 when a
// display object is shown or hidden (hypothesis: redraw).
RpgSector* Rpg_FindObjectSector_000C089E(RpgSectorObject* object);
PON_REF(0x000C089E, &Rpg_FindObjectSector_000C089E);
// Starts an object's animation (mode 1 after "loop"; gameRimExeBgObj.cpp).
void Rpg_StartObjectAnim_000C66DE(RpgSectorObject* object, s32 mode);
PON_REF(0x000C66DE, &Rpg_StartObjectAnim_000C66DE);
// Position of an animation at a frame (frame, 1.0, 0, the animation data, out).
void Rpg_AnimPosition_000C5FDE(f32 frame, f32 a2, s32 a3, u32 anim, Vec3* out);
PON_REF(0x000C5FDE, &Rpg_AnimPosition_000C5FDE);

// The RIM runner (GamePointers::rimExecute): starts a script, false if it is
// already active; and the RIM log (formats with the current script).
bool __thiscall Rpg_RimStart_0012BF73(CGameRimExecute* runner, RpgRim* rim);
PON_REF(0x0012BF73, &Rpg_RimStart_0012BF73);
void RimLog_0012B5F2(const char* format, ...);
PON_REF(0x0012B5F2, &RimLog_0012B5F2);

// Cameras (AnimEd): the viewport's blender gives camera 11 (the RIM camera).
class RpgCamera {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void Fn_06(s32 a, s32 b);       // slot 6 (+0x18)
    u8 m_04[0xAC - 4];
    s32 m_AC;                               // 0xAC: blending while > 0 (hypothesis)
};
PON_OFFSET(RpgCamera, m_AC, 0xAC);
struct RpgCamBlender;
struct RpgViewport {
    u8 m_000[0x2AC];
    RpgCamBlender* blender;                 // 0x2AC: CCamBlender
};
extern RpgViewport* g_rpgViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_rpgViewport_002EEC5C);
RpgCamera* __thiscall Rpg_FindCamera_00054C97(RpgCamBlender* blender, s32 id, bool create, f32 blend);
PON_REF(0x00054C97, &Rpg_FindCamera_00054C97);
// CRimCamera: shows a camera object (path) following an actor; blends paths.
void __thiscall Rpg_CameraShow_00039E07(RpgCamera* cam, void* object, void* actor, s32 flag);
void __thiscall Rpg_CameraBlend_00039E8F(RpgCamera* cam, RpgCamPath* to, RpgCamPath* from, s32 frames);
PON_REF(0x00039E07, &Rpg_CameraShow_00039E07);
PON_REF(0x00039E8F, &Rpg_CameraBlend_00039E8F);

// The NP3 sound engine (0x002EA6D8, created by 0x00022E10): plays sound `id`.
class RpgSoundEngine {
public:
    s32 Play_000CB7B3(s32 id, s32 a2, void* callback, void* user, s32 a5, s32* handle);   // 0x000CB7B3
};
PON_REF(0x000CB7B3, &RpgSoundEngine::Play_000CB7B3);
extern RpgSoundEngine* g_rpgNP3_002EA6D8;
PON_REF(0x002EA6D8, &g_rpgNP3_002EA6D8);
bool NP3_Ensure_00022E10();
PON_REF(0x00022E10, &NP3_Ensure_00022E10);

// The menu's sounds: 0xBDE back, 0xBDF accept, 0xBCA choice, 0x3D42/0x3D43
// page, 0x3D03 item, 0x3E95 first page, 0x3080 open (hypothesis from use).
static inline void Rpg_PlaySound(s32 id, s32* handle) {
    NP3_Ensure_00022E10();
    g_rpgNP3_002EA6D8->Play_000CB7B3(id, 1, NULL, NULL, 0, handle);
}

// The Louie HUD (0x002EFB4C): items by type; SetActive (0x001384DA) and +0x25C bit 2.
class RpgHudItem {
public:
    void SetActive_001384DA(s32 active);    // 0x001384DA
    u8 m_000[0x25C];
    u32 flags25C;                           // 0x25C
};
PON_REF(0x001384DA, &RpgHudItem::SetActive_001384DA);
class RpgLouie {
public:
    RpgHudItem* FindItem_00144DA7(s32 type, s32 sub);   // 0x00144DA7
};
PON_REF(0x00144DA7, &RpgLouie::FindItem_00144DA7);
extern RpgLouie* g_rpgLouie_002EFB4C;
PON_REF(0x002EFB4C, &g_rpgLouie_002EFB4C);
void Rpg_HudSetValue_00144F22(s32 type, s32 sub, s32 value);
PON_REF(0x00144F22, &Rpg_HudSetValue_00144F22);

// Pad 0 (0x00310188): IsPressed(button) and an axis from two button ids,
// returned unrounded in ST0; the button ids of accept/back are at
// (*0x002FBE10)+0x28/+0x2C (hypothesis).
struct RpgPad;
extern RpgPad* g_rpgPads_00310188[2];
PON_REF(0x00310188, &g_rpgPads_00310188);
bool __thiscall Rpg_PadIsPressed_0003A84C(RpgPad* pad, s32 button);
x87 __thiscall Rpg_PadAxis_0003AF61(RpgPad* pad, s32 a, s32 b);
PON_REF(0x0003A84C, &Rpg_PadIsPressed_0003A84C);
PON_REF(0x0003AF61, &Rpg_PadAxis_0003AF61);
struct RpgButtons {
    u8 m_00[0x28];
    s32 accept;                             // 0x28
    s32 back;                               // 0x2C
};
extern RpgButtons* g_rpgButtons_002FBE10;
PON_REF(0x002FBE10, &g_rpgButtons_002FBE10);
extern u8 g_rpg_0031017E;                   // button 1 does nothing while set
extern u8 g_rpg_002D8A45;                   // 0: button 1 leaves at once (else the exit prompt with points left)
PON_REF(0x0031017E, &g_rpg_0031017E);
PON_REF(0x002D8A45, &g_rpg_002D8A45);

// Leaving the menu loads the pending level ("ScheduleLoadLevel: [%d,%d]").
void ScheduleLoadLevel_001383B3(s32 level, s32 loadpoint, s32 a3, s32 a4);
PON_REF(0x001383B3, &ScheduleLoadLevel_001383B3);
extern s32 g_loadLevel_002EFB54;
extern s32 g_loadLoadpoint_002EFB58;
PON_REF(0x002EFB54, &g_loadLevel_002EFB54);
PON_REF(0x002EFB58, &g_loadLoadpoint_002EFB58);

// The resource manager (0x0030FDE8): per-frame update and pending callbacks.
class RpgResourceManager {
public:
    void Update_0014D25A();                 // 0x0014D25A
    u8 m_00[0x28];
    s32 callbacks;                          // 0x28: "waiting for %d callbacks"
};
PON_REF(0x0014D25A, &RpgResourceManager::Update_0014D25A);
extern RpgResourceManager* g_rpgResources_0030FDE8;
PON_REF(0x0030FDE8, &g_rpgResources_0030FDE8);

// The current level's save record (SX2Game.h's SaveGameLevelSpecific).
struct RpgLevelSave {
    u8 m_00[0x88];
    s32 m_88;                               // 0x88: no point is given while set
};
extern RpgLevelSave* g_rpgLevelSave_002EED60;
PON_REF(0x002EED60, &g_rpgLevelSave_002EED60);

PON_REF(0x00047D62, &CSX3Player::SetFlag98);
PON_REF(0x00047D78, &CSX3Player::IsFlag98Set);
PON_REF(0x00047DD0, &CSX3Player::ClearFlagC0);
PON_REF(0x00047DDB, &CSX3Player::IsFlagC0Set);

static inline RpgLevel* Rpg_Level() {
    return (RpgLevel*)g_gamePointers->m_13C;
}

// ---- globals -------------------------------------------------------------------------------
PON_DATA(0x002EEC10) s32 g_rpgItemState;
PON_DATA(0x002EEC14) RpgInterface g_rpgInterface;

// ---- test fixtures -------------------------------------------------------------------------
// "page": a page at 0x4F000100 whose display objects are 0x40100000 / 0x40100090
// (their sector at 0x40200000 from the stubbed lookup).
// PON_FIXTURE page: poke=0x4F000110:{0x40100000|0x40100000|0} poke=0x4F000114:{0x40100090|0|0x40100090}
// PON_FIXTURE page: stub=0x000C089E:{0x40200000|0|0x40200000}

// ---- RpgPage ---------------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=void use=page
PON_FUNC(0x0003E4DF) void RpgPage::Hide() {
    RpgSector* sector = NULL;
    if (m_display1 != NULL) {
        m_display1->flags50 |= 0x80;
        sector = Rpg_FindObjectSector_000C089E(m_display1);
    }
    if (m_display2 != NULL) {
        m_display2->flags50 |= 0x80;
        sector = Rpg_FindObjectSector_000C089E(m_display2);
    }
    if (sector != NULL)
        sector->flags02 |= 8;
}

// Upgrades 0x24-0x29 are bought through the yes/no prompt only (hypothesis).
// /GL: callers keep ECX across this call (it does not touch it).
// PON_TEST: args={0x23|0x24|0x29|0x2A|0|-1|0x26} ret=bool
PON_FUNC(0x0003E51E) bool Rpg_IsSpecialFlag(s32 flag) {
    return flag >= 0x24 && flag <= 0x29;
}

// Shows frame `frame` of a display object (its animation stopped there).
// "obj": object 0x40000100 -> state 0x40100000 (flags word 0x40200000) -> animation 0x40300000.
// PON_TEST: args={0x40000100|0x40000100|0x40000100|0},{0|5|-1|0x12345|3} ret=void seeds=96
// PON_TEST: poke=0x40000164:{0x40100000|0x40100000|0x40100000|0} poke=0x40100044:{0x40200000|0x40200000|0}
// PON_TEST: poke=0x4010004C:{0x40300000|0x40300000|0} poke=0x40200000:{0|3|0xFFFFFFFF|2}
PON_FUNC(0x0003E533) void Rpg_SetObjectFrame(RpgSectorObject* object, s32 frame) {
    if (object == NULL)
        return;
    RpgObjState* state = object->state;
    if (state == NULL || state->m_44 == NULL)
        return;
    RpgObjAnim* anim = state->anim;
    if (anim == NULL)
        return;
    anim->time = (f32)frame;
    state->frame = (u16)frame;
    anim->start = (u16)frame;
    anim->last = (u16)frame;
    *state->m_44 &= ~2u;
    *state->m_44 |= 1;
    Rpg_StartObjectAnim_000C66DE(object, 1);
}

// ---- RpgInterface: cameras and scripts ---------------------------------------------------------
// PON_TEST: conv=thiscall args={0x40000100|0|0x40000200} ret=void poke=0x002EEC5C:0x40100000
// PON_TEST: poke=0x401002AC:0x40200000 stub=0x00054C97:{0x40300000|0x40310000}
PON_FUNC(0x0003E580) void RpgInterface::SetCamera(RpgCamPath* path) {
    m_prevCamera = m_camera;
    m_camera = path;
    if (path != NULL) {
        RpgCamera* cam = Rpg_FindCamera_00054C97(g_rpgViewport_002EEC5C->blender, 0xB, true, 1.0f);
        Rpg_CameraBlend_00039E8F(cam, m_camera, m_prevCamera, m_blendFrames);
    }
}

// Starts the RIM script `id` of the first sector (and logs when it already runs).
// "rims": three script records at 0x40300000 (ids 7, 9, 9) in sector 0x40200000.
// PON_FIXTURE rims: poke=0x002EEC54:0x40900000 poke=0x4090013C:0x40100000 poke=0x4010009C:0x40200000
// PON_FIXTURE rims: poke=0x40200098:{0x40300000|0x40300000|0} poke=0x4020005C:{3|2|0|-1|3}
// PON_FIXTURE rims: poke=0x40300068:7 poke=0x403000E4:9 poke=0x40300160:9
// PON_FIXTURE rims: poke=0x40300044:{0x40400000|0} poke=0x403000C0:{0|0x40410000} poke=0x4030013C:0x40420000
// PON_FIXTURE rims: poke=0x40900410:{0x40500000|0x40500000|0}
// PON_TEST: conv=thiscall args={7|9|9|5|-1} ret=void seeds=128 use=rims stub=0x0012BF73:{0|1}
PON_FUNC(0x0003E5C2) void RpgInterface::StartScript(u32 id) {
    if (id == (u32)-1)
        return;
    GamePointers* gp = g_gamePointers;
    RpgSector* sector = ((RpgLevel*)gp->m_13C)->sectors;
    // The record pointer itself is tested (as an address: NULL only when the array is).
    u32 record = (u32)sector->rims;
    for (s32 n = sector->rimCount; n > 0; n--, record += sizeof(RpgRimRecord)) {
        RpgRimRecord* rec = (RpgRimRecord*)record;
        if (record != 0 && rec->id == id && rec->rim != NULL && gp->rimExecute != NULL) {
            rec->rim->flags04 &= ~0x10;
            rec->rim->flags04 &= ~4;
            if (!Rpg_RimStart_0012BF73(g_gamePointers->rimExecute, rec->rim))
                RimLog_0012B5F2("WARNING, didn't add %s, already active?\n", rec);
            return;
        }
    }
}

// ---- SU_LinkList<RpgItem>::IndexOf (SU_LinkList.h) -------------------------------------------
// "items3": three nodes at 0x40100000 (+0x30, +0x60).
// PON_FIXTURE items3: poke=0x4F000100:{0x40100000|0x40100000|0} poke=0x40100000:0x40100030
// PON_FIXTURE items3: poke=0x40100030:0x40100060 poke=0x40100060:0
// PON_TEST: conv=thiscall args={0x40100000|0x40100030|0x40100060|0x40100090|0} ret=int use=items3
template <> PON_FUNC(0x0003E641) s32 SU_LinkList<RpgItem>::IndexOf(RpgItemNode* node) {
    return IndexOfBody(node);
}

// Clears the item list twice: here and through the member's destructor.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0003E658) RpgPage::~RpgPage() {
    m_items.Clear();
}

// Finds the page's camera path, display and centre objects by id; with an
// animated first display object, aims every item from the centre at the
// display's animation position of that item's frame (the list must have
// last + 1 items); then finds each item's object. Returns true.
// "resolve": level 0x40100000 (paths at 0x40200000), sector 0x40300000
// (objects 0x40400000, item objects 0x40500000), page at 0x4F000100.
// PON_FIXTURE resolve: poke=0x40100050:{2|0|1|2} poke=0x401000A0:0x40200000
// PON_FIXTURE resolve: poke=0x4020001C:{5|7} poke=0x402000FC:{7|5}
// PON_FIXTURE resolve: poke=0x4F000100:{7|0|5} poke=0x4F000104:{0x11|0} poke=0x4F000108:{0x12|0x11}
// PON_FIXTURE resolve: poke=0x4F00010C:{0x13|0} poke=0x40300030:{3|2|0}
// PON_FIXTURE resolve: poke=0x40300068:0x40400000 poke=0x40400058:{0x11|0x13} poke=0x404000E8:{0x12|0x11}
// PON_FIXTURE resolve: poke=0x40400178:{0x13|0x12}
// The page's object pointers start cleared (as the constructor leaves them), or
// the centre left over from an earlier Resolve.
// PON_FIXTURE resolve: poke=0x4F000110:0 poke=0x4F000114:0 poke=0x4F000118:{0|0x40400000|0} poke=0x4F00011C:0
// PON_FIXTURE resolve: poke=0x40400064:{0x40600000|0x40600000|0} poke=0x404000F4:{0x40600000|0}
// PON_FIXTURE resolve: poke=0x40600044:{0x40610000|0x40610000|0}
// PON_FIXTURE resolve: poke=0x4060004C:{0x40620000|0x40620000|0} poke=0x40620006:{1|0|2}
// PON_FIXTURE resolve: poke=0x40600038:0x3F800000 poke=0x4060003C:0x40000000 poke=0x40600040:0xC0400000
// PON_FIXTURE resolve: poke=0x40400040:0x41200000 poke=0x40400044:0xC1A00000
// PON_FIXTURE resolve: poke=0x40400160:0x3F800000 poke=0x40400164:0x40000000
// PON_FIXTURE resolve: poke=0x4F000124:{0x40700000|0x40700000|0} poke=0x40700000:0x40700030
// PON_FIXTURE resolve: poke=0x40700030:0x40700060 poke=0x40700060:0
// PON_FIXTURE resolve: poke=0x40700008:{3|4} poke=0x40700038:{4|9} poke=0x40700068:{3|1}
// PON_FIXTURE resolve: poke=0x40300060:{2|1|0} poke=0x4030009C:0x40500000 poke=0x40500024:{4|3} poke=0x4050009C:{3|4}
// The object's animated position is written by the stub (x, y, z) and transformed for real.
// PON_TEST: conv=thiscall args=0x40100000,0x40300000 ret=bool seeds=128 use=resolve
// PON_TEST: execute=0x001123B0,0x00110BEC,0x00022716,0x000226E1,0x001F91A8
// PON_TEST: out=0x000C5FDE:4:float out=0x000C5FDE:4@4:float out=0x000C5FDE:4@8:float
PON_FUNC(0x0003E66B) bool RpgPage::Resolve(RpgLevel* level, RpgSector* sector) {
    RpgCamPath* path = level->camPaths;
    for (s32 n = level->camPathCount; n > 0; n--, path++) {
        if (m_cameraId != 0 && path->handle == m_cameraId)
            m_camera = path;
    }
    RpgSectorObject* object = sector->objects;
    for (s32 n = sector->objectCount; n > 0; n--, object++) {
        if (m_objectIds[0] != 0 && object->id == m_objectIds[0])
            m_display1 = object;
        if (m_objectIds[1] != 0 && object->id == m_objectIds[1])
            m_display2 = object;
        if (m_objectIds[2] != 0 && object->id == m_objectIds[2])
            m_centre = object;
    }
    if (m_display1 != NULL && m_centre != NULL) {
        f32 cx = m_centre->x;
        f32 cy = m_centre->y;
        RpgObjState* state = m_display1->state;
        if (state != NULL && state->m_44 != NULL && state->anim != NULL) {
            RpgObjAnim* anim = state->anim;
            u32 animData = state->m_44[4];
            Mat4 placement;
            placement.SetPacked(&state->placement);
            RpgItemNode* node = m_items.m_head;
            s32 frame = 0;
            do {
                Vec3 pos;
                Rpg_AnimPosition_000C5FDE((f32)frame, 1.0f, 0, animData, &pos);
                pos.z = 0.0f - pos.z;
                placement.TransformPoint(&pos, &pos);
                Vec2* dir = &node->m_data.dir;
                node = node->m_next;
                dir->x = pos.x - cx;
                dir->y = pos.y - cy;
                dir->Normalize_00022716();
                frame++;
            } while (frame <= (s32)anim->last);
        }
    }
    for (RpgItemNode* node = m_items.m_head; node != NULL;) {
        RpgItemNode* item = node;
        node = node->m_next;
        RpgItemObject* object = sector->itemObjects;
        for (s32 n = sector->itemObjectCount; n > 0; n--, object++) {
            if (object->id == item->m_data.id) {
                item->m_data.object = object;
                break;
            }
        }
    }
    return true;
}

// Sets each item's object state: the override g_rpgItemState, else 3 when
// unlocked (flag 98), 2 when buyable (flag C0), 1 otherwise.
// "items": three items (nodes 0x40100000, +0x30, +0x60) with objects at 0x40200000 (+0x100).
// PON_FIXTURE items: poke=0x4F000124:{0x40100000|0x40100000|0} poke=0x40100000:{0x40100030|0}
// PON_FIXTURE items: poke=0x40100030:0x40100060 poke=0x40100060:0
// PON_FIXTURE items: poke=0x4010000C:{0x40200000|0} poke=0x4010003C:0x40200100 poke=0x4010006C:{0x40200200|0}
// PON_FIXTURE items: poke=0x4010001C:5 poke=0x4010004C:0x26 poke=0x4010007C:7
// PON_TEST: conv=thiscall ret=void seeds=96 use=items poke=0x002EEC10:{0|0|0|2|-1}
// PON_TEST: poke=0x002CF220:0x40300000 stub=0x00047D78:{0|1|0|0} stub=0x00047DDB:{1|0|0}
PON_FUNC(0x0003E7F9) void RpgPage::UpdateItemStates() {
    for (RpgItemNode* node = m_items.m_head; node != NULL;) {
        RpgItemNode* item = node;
        node = node->m_next;
        if (item->m_data.object == NULL)
            continue;
        if (g_rpgItemState != 0)
            item->m_data.object->state = g_rpgItemState;
        else if (g_pPlayer->IsFlag98Set(item->m_data.flag))
            item->m_data.object->state = 3;
        else if (g_pPlayer->IsFlagC0Set(item->m_data.flag))
            item->m_data.object->state = 2;
        else
            item->m_data.object->state = 1;
    }
}

// Shows the display objects again; with `setCamera` also blends to the page's camera.
// PON_TEST: conv=thiscall args={1|0|0x100|2} ret=void use=page poke=0x4F00011C:{0x40300000|0}
PON_FUNC(0x0003E866) void RpgPage::Show(u8 setCamera) {
    RpgSector* sector = NULL;
    if (m_display1 != NULL) {
        m_display1->flags50 &= ~0x80u;
        sector = Rpg_FindObjectSector_000C089E(m_display1);
    }
    if (m_display2 != NULL) {
        m_display2->flags50 &= ~0x80u;
        sector = Rpg_FindObjectSector_000C089E(m_display2);
    }
    if (sector != NULL)
        sector->flags02 |= 8;
    if (setCamera && m_camera != NULL)
        g_rpgInterface.SetCamera(m_camera);
}

// ---- RpgInterface ----------------------------------------------------------------------------
// Resolves every page against the level's first sector. Returns true only
// when there is no page: Resolve() always returns true (as in the original).
// "pages": two page nodes at 0x40100000 / 0x40100040.
// PON_FIXTURE pages: poke=0x4F000124:{0x40100000|0x40100000|0} poke=0x40100000:{0x40100040|0} poke=0x40100040:0
// PON_TEST: conv=thiscall ret=bool seeds=96 use=pages poke=0x002EEC54:0x40900000
// PON_TEST: poke=0x4090013C:{0x40200000|0x40200000|0} poke=0x4020009C:{0x40300000|0x40300000|0}
// PON_TEST: stub=0x0003E66B:{1|0|1}
PON_FUNC(0x0003E8C0) bool RpgInterface::ResolvePages() {
    RpgLevel* level = Rpg_Level();
    if (level == NULL)
        return false;
    RpgSector* sectors = level->sectors;
    if (sectors == NULL)
        return false;
    bool ok = true;
    for (RpgPageNode* node = m_pages.m_head; node != NULL;) {
        RpgPageNode* page = node;
        node = node->m_next;
        if (page->m_data.Resolve(level, sectors))
            ok = false;
    }
    return ok;
}

// HUD item 0x83 shows the selected item's text (prompt texts in the menu
// modes), item 0x5D the points (3 for none); both are hidden while
// gamepointers flag 0x10 is set or (0x5D) a mode is open.
// "hud": the current page node 0x40100000 with current item node 0x40200000.
// PON_FIXTURE hud: poke=0x4F000134:{0x40100000|0x40100000|0x40100000|0} poke=0x40100028:{0x40200000|0}
// PON_FIXTURE hud: poke=0x4010002C:0x40200000 poke=0x40200010:{1|2|0x10} poke=0x4020001C:{0x26|5|0x24}
// PON_FIXTURE hud: poke=0x40200014:{0x30|0x40} poke=0x4F000100:{0|1|2|3} poke=0x4F000110:{0|1}
// PON_FIXTURE hud: poke=0x4F00010C:{0|1} poke=0x4F000114:{0x70|0x6E}
// PON_FIXTURE hud: poke=0x4F000106:{0|1|0|0|0} poke=0x4F000107:{0|0|1|0|0} poke=0x4F000108:{0|0|0|0|1|0}
// PON_FIXTURE hud: poke=0x4F000109:{0|0|0|1|0|0|0}
// PON_FIXTURE hud: poke=0x002EEC54:0x40900000 poke=0x40900000:{0|0x10|0}
// PON_FIXTURE hud: stub=0x00144DA7:{0x40300000|0x40310000|0} poke=0x002CF220:0x40400000
// PON_TEST: conv=thiscall ret=void seeds=640 use=hud execute=0x0003E51E
// PON_TEST: stub=0x00047D78:{0|1|0} stub=0x00047DDB:{1|0}
PON_FUNC(0x0003E90B) void RpgInterface::UpdateHud() {
    RpgPageNode* pageNode = m_current;
    if (pageNode != NULL) {
        RpgPage* page = &pageNode->m_data;
        if (page->m_current == NULL)
            page->m_current = page->m_items.m_head;
        RpgItem* item = &page->m_current->m_data;
        RpgHudItem* hud = g_rpgLouie_002EFB4C->FindItem_00144DA7(0x83, 0);
        if (hud != NULL) {
            s32 text;
            if (m_exitPrompt) {
                text = 0x72;
            } else if (m_lockedPrompt) {
                text = 0x73;
            } else {
                if (!(g_gamePointers->m_000 & 0x10)) {
                    hud->SetActive_001384DA(1);
                    hud->flags25C &= ~4u;
                } else {
                    hud->SetActive_001384DA(0);
                    hud->flags25C |= 4;
                }
                text = item->text;
                if (m_confirm) {
                    text = m_confirmText + m_confirmChoice;
                } else if (m_itemMenu) {
                    if (Rpg_IsSpecialFlag(item->flag)) {
                        if (g_pPlayer->IsFlag98Set(item->flag))
                            text = item->menuText + 0x63;
                        else if (m_points == 0 && g_pPlayer->IsFlagC0Set(item->flag))
                            text = item->menuText + 0x64;
                        else
                            text = item->menuText + m_itemChoice;
                    } else {
                        text = item->menuText;
                        if (g_pPlayer->IsFlag98Set(item->flag))
                            text += 0x64;
                        else
                            text += m_itemChoice;
                    }
                } else if (Rpg_IsSpecialFlag(item->flag) && !g_pPlayer->IsFlag98Set(item->flag)) {
                    text += 0x64;
                }
            }
            Rpg_HudSetValue_00144F22(0x83, 0, text);
        }
    }
    RpgHudItem* points = g_rpgLouie_002EFB4C->FindItem_00144DA7(0x5D, 0);
    if (points == NULL)
        return;
    if (!(g_gamePointers->m_000 & 0x10) && !m_itemMenu && !m_confirm && !m_exitPrompt && !m_lockedPrompt) {
        points->SetActive_001384DA(1);
        points->flags25C &= ~4u;
    } else {
        points->SetActive_001384DA(0);
        points->flags25C |= 4;
    }
    s32 value = m_points;
    if (value == 1 || value == 2)
        Rpg_HudSetValue_00144F22(0x5D, 0, value);
    else if (value == 0)
        Rpg_HudSetValue_00144F22(0x5D, 0, 3);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000134:{0x40100000|0x40100000|0} poke=0x40100028:{0x40200000|0}
PON_FUNC(0x0003EAA4) RpgItem* RpgInterface::GetCurrentItem() {
    if (m_current != NULL && m_current->m_data.m_current != NULL)
        return &m_current->m_data.m_current->m_data;
    return NULL;
}

// The page node's destructor (compiler-generated, not inlined by MSVC): the page's.
// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x0003EAB9) SULinkNode<RpgPage>::~SULinkNode() {
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0003EAC1) RpgPage::RpgPage() {
    m_objectIds[0] = 0;
    m_objectIds[1] = 0;
    m_objectIds[2] = 0;
    m_cameraId = 0;
    m_camera = NULL;
    m_display1 = NULL;
    m_display2 = NULL;
    m_centre = NULL;
    m_current = NULL;
}

// ---- SU_LinkList<RpgItem> (SU_LinkList.h) ------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr stub=0x00046D5B:{0x40100000|0x40200000}
template <> PON_FUNC(0x0003EAEC) RpgItemNode* SU_LinkList<RpgItem>::NewNode(RpgItemNode* prev, RpgItemNode* next,
                                                                            const char* name) {
    return NewNodeBody(prev, next, name);
}

// ---- RpgInterface: pages ---------------------------------------------------------------------
// On the first call hides every page but the current one, shows it and blends
// the RIM camera from the last page's camera to it (60 frames); afterwards
// swaps the shown page when the current one changed. Then refreshes every
// page's item states.
// "pagesUp": three page nodes at 0x40100000 (+0x40, +0x80); current/previous per seed.
// PON_FIXTURE pagesUp: poke=0x4F000124:{0x40100000|0x40100000|0} poke=0x40100000:{0x40100040|0}
// PON_FIXTURE pagesUp: poke=0x40100040:0x40100080 poke=0x40100080:0 poke=0x4F000128:0x40100080
// PON_FIXTURE pagesUp: poke=0x4F000134:{0x40100040|0x40100000|0} poke=0x4F000138:{0|0|0x40100040|0x40100080}
// PON_FIXTURE pagesUp: poke=0x40100024:0x40300000 poke=0x40100064:0x40300100 poke=0x401000A4:0x40300200
// The RIM camera from the blender stub gets a vftable whose slot 6 is a `ret 8`.
// PON_FIXTURE pagesUp: poke=0x002EEC5C:0x40200000 poke=0x402002AC:0x40210000 stub=0x00054C97:0x40220000
// PON_FIXTURE pagesUp: poke=0x40220000:0x40230000 poke=0x40230018:0x00018FA6
// PON_TEST: conv=thiscall ret=void seeds=128 use=pagesUp poke=0x002EF594:0x40800000 poke=0x408002E0:{0|1}
PON_FUNC(0x0003EB17) void RpgInterface::UpdatePage() {
    if (m_previous == NULL) {
        for (RpgPageNode* node = m_pages.m_head; node != NULL;) {
            RpgPageNode* page = node;
            node = node->m_next;
            if (page != m_current)
                page->m_data.Hide();
        }
        if (m_current != NULL) {
            RpgPage* page = &m_current->m_data;
            page->Show(0);
            RpgPage* last = &m_pages.m_tail->m_data;
            RpgCamera* cam = Rpg_FindCamera_00054C97(g_rpgViewport_002EEC5C->blender, 0xB, true, 1.0f);
            Rpg_CameraShow_00039E07(cam, last->m_camera, NULL, 0);
            cam->Fn_06(0, 0);
            Rpg_CameraBlend_00039E8F(cam, page->m_camera, last->m_camera, 0x3C);
            m_camera = page->m_camera;
            if (g_debugSettings->m_2E0 != 0) {
                s32 handle = -1;
                Rpg_PlaySound(0x3E95, &handle);
            }
        }
    } else if (m_previous != m_current) {
        m_previous->m_data.Hide();
        m_current->m_data.Show(1);
    }
    for (RpgPageNode* node = m_pages.m_head; node != NULL;) {
        RpgPageNode* page = node;
        node = node->m_next;
        page->m_data.UpdateItemStates();
    }
    m_previous = m_current;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:{0|0x40300000} stub=0x0003EAEC:{0x40100000|0x40200000}
template <> PON_FUNC(0x0003EC1E) RpgItem* SU_LinkList<RpgItem>::AddTail(const char* name) {
    return AddTailBody(name);
}

// ---- SU_LinkList<RpgPage> (SU_LinkList.h) ------------------------------------------------------
// "list": the page list itself at 0x4F000100 (two nodes, or one, or empty).
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0x40100000|0x40100000|0} poke=0x40100000:{0x40100040|0}
// PON_TEST: poke=0x40100040:0
template <> PON_FUNC(0x0003EC46) void SU_LinkList<RpgPage>::Clear() {
    ClearBody();
}

// The node's constructor constructs the page (no NULL test on the links).
// RpgPage's constructor keeps EDX (/GL), so it runs for real.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr stub=0x00046D5B:{0x40100000|0x40200000|0}
// PON_TEST: execute=0x0003EAC1
template <> PON_FUNC(0x0003EC76) RpgPageNode* SU_LinkList<RpgPage>::NewNode(RpgPageNode* prev, RpgPageNode* next,
                                                                            const char* name) {
    return NewNodeBody(prev, next, name);
}

// PON_TEST: conv=thiscall args=int,int,int,int,int,int ret=void stub=0x0003EC1E:{0x40100000|0x40200000}
PON_FUNC(0x0003ECB5) void RpgPage::AddItem(u32 id, s32 text, s32 menuText, s32 flag, s32 prereq, u32 script) {
    RpgItem* item = m_items.AddTail("rpginterface");
    item->object = NULL;
    item->m_10 = 0;
    item->id = id;
    item->text = text;
    item->menuText = menuText;
    item->flag = flag;
    item->prereq = prereq;
    item->script = script;
}

// Closes the menu once it is closing: frees the pages and clears gamepointers
// flag 0x1000 (set by Open()).
// PON_TEST: conv=thiscall ret=bool poke=0x4F000104:{1|0|1|0x100} poke=0x4F000105:{1|1|0}
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x40900000:{0xFFFFFFFF|0x1000|0}
PON_FUNC(0x0003ECF4) bool RpgInterface::Close() {
    if (m_open && m_closing) {
        m_closing = 0;
        m_open = 0;
        m_pages.Clear();
        g_gamePointers->m_000 &= ~0x1000u;
    }
    return true;
}

// The menu's frame (SX2GameMain, while the menu is open and not closing):
// the open prompt or item menu takes the pad; otherwise button 1 leaves (or
// asks first when points are left), accept opens the selected item. Without a
// prompt, the blender's RIM camera at rest lets buttons 0xD/2/0x14 and
// 0xA/4/0x16 switch pages, and the stick (beyond 0.25) or buttons 3/5 select
// an item. Nothing but the HUD runs while gamepointers flag 0x10 is set.
// "upd": two pages (nodes 0x40100000 / 0x40100040) with three items each
// (0x40200000 + 0x30*i / 0x40210000 + 0x30*i, unit-ish directions); the
// selected item (GetCurrentItem, stubbed) is 0x40300000; one mode byte at a time.
// PON_FIXTURE upd: poke=0x002EEC54:0x40900000 poke=0x40900000:{0|0|0|0x10}
// PON_FIXTURE upd: poke=0x00310188:0x40A00000 poke=0x002FBE10:0x40B00000 poke=0x40B00028:0x20 poke=0x40B0002C:0x21
// PON_FIXTURE upd: poke=0x4F000106:{0|0|1|0x100|0x10000|0x1000000|0} poke=0x4F000100:{0|1|2|0}
// PON_FIXTURE upd: poke=0x4F00010C:{0|1|2} poke=0x4F000110:{0|1|2}
// PON_FIXTURE upd: poke=0x4F000124:0x40100000 poke=0x4F000128:0x40100040 poke=0x4F000134:{0x40100000|0x40100040}
// PON_FIXTURE upd: poke=0x40100000:0x40100040 poke=0x40100004:0 poke=0x40100040:0 poke=0x40100044:0x40100000
// PON_FIXTURE upd: poke=0x40100018:0x40400000 poke=0x4010001C:{0x40400090|0}
// PON_FIXTURE upd: poke=0x40100058:0x40410000 poke=0x4010005C:0x40410090
// PON_FIXTURE upd: poke=0x40100028:{0x40200000|0x40200030|0x40200060} poke=0x4010002C:0x40200000
// PON_FIXTURE upd: poke=0x40100030:0x40200060 poke=0x40100034:{3|0|2}
// PON_FIXTURE upd: poke=0x40100068:{0x40210000|0x40210060} poke=0x4010006C:0x40210000 poke=0x40100070:0x40210060
// PON_FIXTURE upd: poke=0x40100074:3
// PON_FIXTURE upd: poke=0x40200000:0x40200030 poke=0x40200004:0 poke=0x40200030:0x40200060 poke=0x40200034:0x40200000
// PON_FIXTURE upd: poke=0x40200060:0 poke=0x40200064:0x40200030
// PON_FIXTURE upd: poke=0x40200028:0x3F800000 poke=0x4020002C:0 poke=0x40200058:0 poke=0x4020005C:0x3F800000
// PON_FIXTURE upd: poke=0x40200088:0xBF3504F3 poke=0x4020008C:0xBF3504F3
// PON_FIXTURE upd: poke=0x40210000:0x40210030 poke=0x40210004:0 poke=0x40210030:0x40210060 poke=0x40210034:0x40210000
// PON_FIXTURE upd: poke=0x40210060:0 poke=0x40210064:0x40210030
// PON_FIXTURE upd: poke=0x40210028:0xBF800000 poke=0x4021002C:0 poke=0x40210058:0 poke=0x4021005C:0xBF800000
// PON_FIXTURE upd: poke=0x40210088:0x3F3504F3 poke=0x4021008C:0x3F3504F3
// PON_FIXTURE upd: stub=0x0003EAA4:{0x40300000|0x40300000|0} poke=0x40300014:{0x24|5|0x29|0x30}
// PON_FIXTURE upd: poke=0x40300018:{-1|6|-1} poke=0x4030001C:0x1234 poke=0x002CF220:0x40500000
// PON_FIXTURE upd: stub=0x00047D78:{0|1|0} stub=0x00047DDB:{1|0|1}
// PON_FIXTURE upd: poke=0x002EEC5C:0x40600000 poke=0x406002AC:0x40610000 stub=0x00054C97:{0x40C00000|0x40C00000|0}
// PON_FIXTURE upd: poke=0x40C000AC:{0|-1|1}
// PON_FIXTURE upd: poke=0x002EA6D8:0x40D00000 poke=0x002EF594:0x40800000 poke=0x408002E0:{0|1}
// PON_FIXTURE upd: poke=0x0030FDE8:0x40E00000 poke=0x40E00028:{0|3} poke=0x0031017E:{0|0|1} poke=0x002D8A45:{1|0|1}
// Pad buttons (0x20 accept, 0x21 back, 1, 2, 3, 4, 5, 0xA, 0xD, 0x10, 0x12, 0x14, 0x16) come
// from the stub; fabs, the normalization and the IsSpecialFlag test (/GL: ECX
// kept) run for real. So do the stick axes (0x0003AF61 / 0x0003A92E): pad
// values 0x10-0x13 (pad+0x58..+0x64) over the range 0..100 or 0..300 of the
// calibration tables (0x002EB778.., 0x002EB848..) give axes of exactly 0.25
// (the threshold), values that round when stored as floats, and zero.
// PON_TEST: conv=thiscall ret=void seeds=512 use=upd stub=0x0003A84C:{0|0|0|1}
// PON_TEST: execute=0x001F9F1B,0x00022716,0x000226E1,0x001F91A8,0x0003E51E,0x0003AF61,0x0003A92E
// PON_TEST: poke=0x40A0000C:0 poke=0x40A00058:{0|25|30|100} poke=0x40A0005C:{0|25|26|1|100}
// PON_TEST: poke=0x40A00060:{0|25|10|100} poke=0x40A00064:{0|25|60|3}
// PON_TEST: poke=0x002EB848:{100|300} poke=0x002EB84C:{100|300} poke=0x002EB850:{100|300} poke=0x002EB854:{100|300}
PON_FUNC(0x0003ED1A) void RpgInterface::Update() {
    s32 handle = -1;
    RpgPad* pad = g_rpgPads_00310188[0];
    if (!(g_gamePointers->m_000 & 0x10)) {
        if (m_exitPrompt) {
            if (Rpg_PadIsPressed_0003A84C(pad, g_rpgButtons_002FBE10->back)) {
                Rpg_PlaySound(0xBDE, &handle);
                m_exitPrompt = 0;
            }
        } else if (m_lockedPrompt) {
            if (Rpg_PadIsPressed_0003A84C(pad, g_rpgButtons_002FBE10->back)) {
                Rpg_PlaySound(0xBDE, &handle);
                m_lockedPrompt = 0;
            }
        } else if (m_confirm) {
            if (Rpg_PadIsPressed_0003A84C(pad, g_rpgButtons_002FBE10->accept)) {
                m_confirm = 0;
                if (m_confirmChoice == 1) {
                    Rpg_PlaySound(0xBDF, &handle);
                    m_points--;
                    m_itemChoice = 0;
                    m_itemMenu = 0;
                    RpgItem* item = GetCurrentItem();
                    g_pPlayer->SetFlag98(item->flag);
                    g_pPlayer->ClearFlagC0(item->flag);
                    StartScript(0x3A380D20);
                } else {
                    Rpg_PlaySound(0xBDE, &handle);
                }
            } else if (Rpg_PadIsPressed_0003A84C(pad, g_rpgButtons_002FBE10->back)) {
                m_confirm = 0;
                Rpg_PlaySound(0xBDE, &handle);
            } else if (Rpg_PadIsPressed_0003A84C(pad, 2) || Rpg_PadIsPressed_0003A84C(pad, 0x10)) {
                if (m_confirmChoice == 0) {
                    m_confirmChoice = 1;
                    Rpg_PlaySound(0xBCA, &handle);
                }
            } else if (Rpg_PadIsPressed_0003A84C(pad, 4) || Rpg_PadIsPressed_0003A84C(pad, 0x12)) {
                if (m_confirmChoice == 1) {
                    m_confirmChoice = 0;
                    Rpg_PlaySound(0xBCA, &handle);
                }
            }
        } else if (m_itemMenu) {
            RpgItem* item = GetCurrentItem();
            if (Rpg_PadIsPressed_0003A84C(pad, g_rpgButtons_002FBE10->accept)) {
                Rpg_PlaySound(0xBDF, &handle);
                if (m_itemChoice == 0) {
                    if (Rpg_IsSpecialFlag(item->flag) && !g_pPlayer->IsFlag98Set(item->flag)) {
                        if (m_points != 0) {
                            m_confirmText = 0x70;
                            m_confirmChoice = 0;
                            m_confirm = 1;
                        }
                    } else {
                        StartScript(item->script);
                    }
                } else if (m_itemChoice == 1) {
                    if (!g_pPlayer->IsFlag98Set(item->flag)) {
                        m_confirmText = 0x6E;
                        m_confirmChoice = 0;
                        m_confirm = 1;
                    }
                }
            } else if (Rpg_PadIsPressed_0003A84C(pad, g_rpgButtons_002FBE10->back)) {
                Rpg_PlaySound(0xBDE, &handle);
                m_itemMenu = 0;
                m_itemChoice = 0;
            } else if (Rpg_PadIsPressed_0003A84C(pad, 2) || Rpg_PadIsPressed_0003A84C(pad, 0x10)) {
                if (!Rpg_IsSpecialFlag(item->flag) && m_itemChoice == 1) {
                    m_itemChoice = 0;
                    Rpg_PlaySound(0xBCA, &handle);
                }
            } else if (Rpg_PadIsPressed_0003A84C(pad, 4) || Rpg_PadIsPressed_0003A84C(pad, 0x12)) {
                s32 flag = item->flag;
                if (!Rpg_IsSpecialFlag(flag) && m_itemChoice == 0 && !g_pPlayer->IsFlag98Set(flag) &&
                    m_points != 0) {
                    m_itemChoice = 1;
                    Rpg_PlaySound(0xBCA, &handle);
                }
            }
        } else {
            if (Rpg_PadIsPressed_0003A84C(pad, 1)) {
                if (g_rpg_0031017E)
                    return;
                if (!g_rpg_002D8A45 || m_points == 0) {
                    ScheduleLoadLevel_001383B3(g_loadLevel_002EFB54, g_loadLoadpoint_002EFB58, 0, 0);
                    g_loadLevel_002EFB54 = -1;
                    g_loadLoadpoint_002EFB58 = -1;
                    m_closing = 1;
                    Close();
                    return;
                }
                m_exitPrompt = 1;
            }
            if (Rpg_PadIsPressed_0003A84C(pad, g_rpgButtons_002FBE10->accept)) {
                RpgItem* item = GetCurrentItem();
                if (item != NULL) {
                    bool open = false;
                    if (g_pPlayer->IsFlag98Set(item->flag)) {
                        open = true;
                    } else if (g_pPlayer->IsFlagC0Set(item->flag)) {
                        s32 prereq = item->prereq;
                        if (prereq == -1 || g_pPlayer->IsFlag98Set(prereq)) {
                            open = true;
                        } else {
                            Rpg_PlaySound(0xBDF, &handle);
                            m_lockedPrompt = 1;
                        }
                    }
                    if (open) {
                        Rpg_PlaySound(0xBDF, &handle);
                        m_itemMenu = 1;
                    }
                }
            }
        }

        if (!m_itemMenu && !m_confirm && !m_exitPrompt && !m_lockedPrompt) {
            RpgCamera* cam = Rpg_FindCamera_00054C97(g_rpgViewport_002EEC5C->blender, 0xB, false, 1.0f);
            if (cam != NULL && cam->m_AC <= 0) {
                if (Rpg_PadIsPressed_0003A84C(pad, 0xD) || Rpg_PadIsPressed_0003A84C(pad, 2) ||
                    Rpg_PadIsPressed_0003A84C(pad, 0x14)) {
                    if (m_current != m_pages.m_head) {
                        m_current = m_current->m_prev;
                        Rpg_PlaySound(0x3D43, &handle);
                    }
                } else if (Rpg_PadIsPressed_0003A84C(pad, 0xA) || Rpg_PadIsPressed_0003A84C(pad, 4) ||
                           Rpg_PadIsPressed_0003A84C(pad, 0x16)) {
                    if (m_current != m_pages.m_tail) {
                        m_current = m_current->m_next;
                        Rpg_PlaySound(0x3D42, &handle);
                    }
                }
            }
            f32 x = (f32)Rpg_PadAxis_0003AF61(pad, 0x11, 0x13);
            f32 y = (f32)-Rpg_PadAxis_0003AF61(pad, 0x12, 0x10);
            if (fabs(x) > 0.25 || fabs(y) > 0.25) {
                Vec2 dir;
                dir.x = x;
                dir.y = y;
                dir.Normalize_00022716();
                RpgPageNode* pageNode = m_current;
                s32 count = pageNode->m_data.m_items.m_count;
                s32 best = -1;
                f32 bestDot = -1000000.0f;
                RpgItemNode* node = pageNode->m_data.m_items.m_head;
                RpgPage* page = &pageNode->m_data;
                RpgItemNode* bestNode = NULL;
                for (s32 i = 0; i < count; i++) {
                    f32 dot = node->m_data.dir.y * dir.y + node->m_data.dir.x * dir.x;
                    RpgItemNode* item = node;
                    node = node->m_next;
                    if (dot > bestDot) {
                        bestNode = item;
                        bestDot = dot;
                        best = i;
                    }
                }
                if (bestNode != page->m_current) {
                    if (g_debugSettings->m_2E0 != 0)
                        Rpg_PlaySound(0x3D03, &handle);
                    page->m_current = bestNode;
                    Rpg_SetObjectFrame(page->m_display1, best);
                    Rpg_SetObjectFrame(page->m_display2, best);
                }
            } else {
                RpgPage* page = &m_current->m_data;
                bool moved = true;
                if (Rpg_PadIsPressed_0003A84C(pad, 3)) {
                    page->m_current = page->m_current->m_next;
                    if (page->m_current == NULL)
                        page->m_current = page->m_items.m_head;
                } else if (Rpg_PadIsPressed_0003A84C(pad, 5)) {
                    page->m_current = page->m_current->m_prev;
                    if (page->m_current == NULL)
                        page->m_current = page->m_items.m_tail;
                } else {
                    moved = false;
                }
                if (moved) {
                    if (g_debugSettings->m_2E0 != 0)
                        Rpg_PlaySound(0x3D03, &handle);
                    s32 index = page->m_items.IndexOf(page->m_current);
                    Rpg_SetObjectFrame(page->m_display1, index);
                    Rpg_SetObjectFrame(page->m_display2, index);
                }
            }
        }
        UpdatePage();
    }
    UpdateHud();
    g_rpgResources_0030FDE8->Update_0014D25A();
    if (g_rpgResources_0030FDE8->callbacks != 0)
        RimTrace("waiting for %d callbacks\n", g_rpgResources_0030FDE8->callbacks);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:{0|0x40300000} stub=0x0003EC76:{0x40100000|0x40200000}
template <> PON_FUNC(0x0003F495) RpgPage* SU_LinkList<RpgPage>::AddTail(const char* name) {
    return AddTailBody(name);
}

// The static object's destructor (atexit, 0x0021AFCE): the page list's
// inline destructor tail-calls Clear().
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0003F4BD) RpgInterface::~RpgInterface() {
}

// Constructor of the static object (dynamic initializer 0x00218DE8). m_points
// is left alone (zero in .bss).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0003F4C5) RpgInterface::RpgInterface() {
    m_open = 0;
    m_closing = 0;
    m_itemMenu = 0;
    m_lockedPrompt = 0;
    m_confirm = 0;
    m_exitPrompt = 0;
    m_confirmText = 0;
    m_confirmChoice = 0;
    m_current = NULL;
    m_previous = NULL;
    m_blendFrames = 30;
    m_camera = NULL;
    m_prevCamera = NULL;
    m_itemChoice = 0;
}

// Opens the menu (RIM command 0x0012642F, which calls Close() instead when its
// parameter is 0): builds the four pages unless they exist (tested through the
// static object, not `this`), selects each page's first item, gives a point
// when an item is buyable but not unlocked (and the level record's +0x88 is
// clear), drops the "buyable" flag of unlocked items, resolves the pages
// against the level, starts the opening script and plays the opening sound.
// Returns ResolvePages() (false whenever pages exist), or true when already open.
// "open": the page list is built by the stubbed AddTail (three pages at
// 0x40100000 + 0x40 each, holding the pages' items at 0x40200000 + 0x30 each).
// PON_FIXTURE open: poke=0x002EEC40:{0|0|0|1} stub=0x0003F495:0x40100008 poke=0x4F000124:{0x40100000|0}
// PON_FIXTURE open: poke=0x40100000:{0x40100040|0} poke=0x40100040:0 poke=0x4010002C:{0x40200000|0}
// PON_FIXTURE open: poke=0x4010006C:{0x40200060|0x40200030} poke=0x40200000:{0x40200030|0} poke=0x40200030:0
// PON_FIXTURE open: poke=0x40200060:0 poke=0x4020001C:5 poke=0x40200020:{-1|6} poke=0x4020004C:7
// PON_FIXTURE open: poke=0x40200050:{-1|8} poke=0x4020007C:9 poke=0x40200080:-1
// PON_FIXTURE open: poke=0x002EED60:0x40300000 poke=0x40300088:{0|1|0} poke=0x002EEC54:0x40900000
// PON_FIXTURE open: poke=0x40900000:{0|0xFFFFFFFF}
// PON_TEST: conv=thiscall ret=bool seeds=128 use=open poke=0x002CF220:0x40400000
// PON_TEST: stub=0x00047DDB:{1|0|1|1} stub=0x00047D78:{0|1|0|1|0} stub=0x0003E8C0:{0|1}
PON_FUNC(0x0003F504) bool RpgInterface::Open() {
    if (g_rpgInterface.m_pages.m_count != 0)
        return true;

    RpgPage* page = m_pages.AddTail("rpginterface");
    page->m_objectIds[0] = 0x2B08182B;
    page->m_objectIds[1] = 0x110832AE;
    page->m_objectIds[2] = 0x2B08714A;
    page->m_cameraId = 0x142C01AD;
    page->AddItem(0x2B445738, 0x02, 0x25, 0x1B, -1, 0x34387956);
    page->AddItem(0x2B441228, 0x03, 0x27, 0x06, -1, 0x34385AC4);
    page->AddItem(0x2B4476BE, 0x04, 0x29, 0x22, -1, 0x34385657);
    page->AddItem(0x2B4435DE, 0x05, 0x2B, 0x15, -1, 0x34385D76);
    page->AddItem(0x2B446D2F, 0x06, 0x2D, 0x17, -1, 0x34383F66);
    page->AddItem(0x2B447730, 0x07, 0x2F, 0x0C, -1, 0x34383AE0);
    page->AddItem(0x2B44433D, 0x08, 0x31, 0x09, -1, 0x34384359);
    page->AddItem(0x2B44731B, 0x09, 0x33, 0x01, -1, 0x34380751);
    page->AddItem(0x2B4470E6, 0x0A, 0x35, 0x19, -1, 0x34381949);
    page->AddItem(0x2B443304, 0x0B, 0x37, 0x02, -1, 0x343818AE);
    page->AddItem(0x2B444F19, 0x0C, 0x39, 0x12, -1, 0x343811CF);

    page = m_pages.AddTail("rpginterface");
    page->m_objectIds[0] = 0x1408174F;
    page->m_objectIds[1] = 0x14085E8A;
    page->m_objectIds[2] = 0x2B08137F;
    page->m_cameraId = 0x142C47CA;
    page->AddItem(0x2B446792, 0x0D, 0x3B, 0x00, 0x1B, 0x34383E10);
    page->AddItem(0x2B44495B, 0x0E, 0x3D, 0x07, 0x06, 0x34383A4A);
    page->AddItem(0x2B445F8B, 0x0F, 0x3F, 0x10, -1, 0x3438625E);
    page->AddItem(0x2B4479A9, 0x10, 0x41, 0x16, 0x15, 0x34382945);
    page->AddItem(0x2B440288, 0x11, 0x43, 0x18, 0x17, 0x343815A9);
    page->AddItem(0x2B4427CF, 0x12, 0x45, 0x0D, 0x0C, 0x34384C22);
    page->AddItem(0x11443612, 0x13, 0x47, 0x0A, 0x09, 0x34381881);
    page->AddItem(0x2B44379B, 0x14, 0x49, 0x1C, 0x01, 0x34383C3E);
    page->AddItem(0x2B444FB0, 0x15, 0x4B, 0x1A, 0x19, 0x34386F21);
    page->AddItem(0x2B443E23, 0x16, 0x4D, 0x03, 0x02, 0x34383E1D);
    page->AddItem(0x2B440048, 0x17, 0x4F, 0x13, 0x12, 0x34381C2A);

    page = m_pages.AddTail("rpginterface");
    page->m_objectIds[0] = 0x14085B31;
    page->m_objectIds[1] = 0x14084395;
    page->m_objectIds[2] = 0x2B0846FB;
    page->m_cameraId = 0x142C066F;
    page->AddItem(0x2B442835, 0x18, 0x51, 0x08, 0x07, 0x34381602);
    page->AddItem(0x2B445A08, 0x19, 0x53, 0x0E, 0x0D, 0x343868CC);
    page->AddItem(0x2B4416EC, 0x1A, 0x55, 0x0B, 0x0A, 0x34385D2B);
    page->AddItem(0x2B4459A2, 0x1B, 0x57, 0x21, 0x1A, 0x34382AC7);
    page->AddItem(0x2B443104, 0x1C, 0x59, 0x14, 0x13, 0x34387A3B);

    page = m_pages.AddTail("rpginterface");
    page->m_objectIds[0] = 0x14083FAD;
    page->m_objectIds[1] = 0x1408470D;
    page->m_objectIds[2] = 0x2B0811E2;
    page->m_cameraId = 0x142C24A4;
    page->AddItem(0x2B4414AC, 0x1E, 0x5D, 0x23, -1, 0x343858B9);
    page->AddItem(0x2B441132, 0x1F, 0x60, 0x24, -1, 0x34385D6E);
    page->AddItem(0x2B447C1D, 0x20, 0x62, 0x28, -1, 0x343806E0);
    page->AddItem(0x2B44599A, 0x21, 0x63, 0x1F, 0x0B, 0x34384B59);
    page->AddItem(0x2B442437, 0x22, 0x66, 0x29, -1, 0x343851CC);
    page->AddItem(0x2B4473CB, 0x23, 0x68, 0x26, -1, 0x34382FDC);
    page->AddItem(0x2B440B47, 0x24, 0x6A, 0x25, -1, 0x343877C7);

    RpgPageNode* pageNode = m_pages.m_head;
    m_previous = NULL;
    m_current = pageNode;
    m_points = 0;
    while (pageNode != NULL) {
        RpgPageNode* next = pageNode->m_next;
        RpgItemNode* node = pageNode->m_data.m_items.m_head;
        pageNode->m_data.m_current = node;
        while (node != NULL) {
            RpgItemNode* item = node;
            node = node->m_next;
            if (!g_pPlayer->IsFlagC0Set(item->m_data.flag))
                continue;
            if (item->m_data.prereq != -1 && !g_pPlayer->IsFlag98Set(item->m_data.prereq))
                continue;
            if (g_pPlayer->IsFlag98Set(item->m_data.flag))
                g_pPlayer->ClearFlagC0(item->m_data.flag);
            else
                m_points = g_rpgLevelSave_002EED60->m_88 == 0;
        }
        pageNode = next;
    }
    m_open = 1;
    g_gamePointers->m_000 |= 0x1000;
    bool resolved = ResolvePages();
    StartScript(0x2B386E3B);
    s32 handle = -1;
    Rpg_PlaySound(0x3080, &handle);
    return resolved;
}
