// gameRimExeBgObj.cpp - CGameRimExeBgObj, the RIM script commands for
// background objects (0x00121CA7-0x00123212).
//
// Bounds (observed): the CGameRimExeAI file ends with its RegisterFunctions at
// 0x00121CA6; this file's .rdata starts with the same three per-file float
// constants and the CGameRimExeBgObj vftable (0x002A4C88) and holds its
// strings up to the CGameRimExeCamera unit's; its code runs from the
// constructor to CGameRimExeBgObj::RegisterFunctions (0x00122FD0-0x00123212),
// followed by the CGameRimExeCamera constructor. No __FILE__ string; the file
// name is a hypothesis (see gameRimExeBgObj.h).
//
// Every handler is `bool (RimContext*, void* obj, RimCommand*, RimParam*
// result)`; here the second argument is the background object the command
// applies to (RimBgObject). Most handlers log through the RIM log when the
// running script has flag 0x1000.
#include "gameRimExeBgObj.h"

#include "Matrix/Shared/General/SXCamera.h"
#include "unknown/RimTrace.h"

// ---- externals -------------------------------------------------------------------------
// Externals declared in gameRimExeAI.h (also referenced there).
PON_REF(0x0012B5F2, &RimLog_0012B5F2);
PON_REF(0x0012B661, &RimLogQuiet_0012B661);
PON_REF(0x0008CBAB, &Physics_ActorImpulse_0008CBAB);
PON_REF(0x000C3740, &Physics_BGImpulse_000C3740);
extern "C" {
int rand();
double sqrt(double x);
}

PON_REF(0x000C089E, &BgObj_GetInfo_000C089E);
PON_REF(0x00100DFD, &RimBgWorld20::Fn_00100DFD);
PON_REF(0x00109657, &RimBgWorld::ActivatePhysics_00109657);

// Starts the object's animation (mode 1 after "loop", 2 after "no loop").
void BgObj_StartAnim_000C66DE(RimBgObject* obj, s32 mode);
PON_REF(0x000C66DE, &BgObj_StartAnim_000C66DE);
// Called after an object is hidden (first argument 0).
void BgObj_Fn_000C3167(s32 a, RimBgObject* obj);
PON_REF(0x000C3167, &BgObj_Fn_000C3167);
// Applies destruction event `event` of a navigation mesh (reverse: undo it).
bool NavMesh_Destruction_000A3750(RimBgModel* navMesh, s32 event, s32 reverse);
PON_REF(0x000A3750, &NavMesh_Destruction_000A3750);
void BgObj_Fn_000C6744(RimBgObject* obj);
PON_REF(0x000C6744, &BgObj_Fn_000C6744);
// Plays door sound `sound` at a position (first argument 0).
void BgObj_PlayDoorSound_000C5C10(s32 a, s32 sound, Vec3 pos);
PON_REF(0x000C5C10, &BgObj_PlayDoorSound_000C5C10);
// Movie textures: start (two zero arguments) / stop.
void Texture_StartMovie_0003E04D(RimBgTexture* texture, s32 a, s32 b);
PON_REF(0x0003E04D, &Texture_StartMovie_0003E04D);
void Texture_StopMovie_0003E167(RimBgTexture* texture);
PON_REF(0x0003E167, &Texture_StopMovie_0003E167);

// An actor's part (thiscall on the actor, by number) and what it does with a
// background object (thiscall on the part); names are hypotheses.
struct RimBgPart {
    void Attach_000BB380(RimBgObject* obj, RimActor* actor, s32 a3, bool a4);
    void Detach_000BB230(RimBgObject* obj, RimActor* actor);
};
PON_REF(0x000BB380, &RimBgPart::Attach_000BB380);
PON_REF(0x000BB230, &RimBgPart::Detach_000BB230);
RimBgPart* __thiscall Actor_GetPart_000AF112(RimActor* actor, s32 part);
PON_REF(0x000AF112, &Actor_GetPart_000AF112);

extern SXViewport* g_viewport;
PON_REF(0x002EEC5C, &g_viewport);

// MSVC converts an x87 value to an integer by calling __ftol2 (0x001F9A34):
// ST0 truncated to 64 bits in EDX:EAX (as in Perlin.cpp).
static __forceinline s64 Ftol2(x87 v) {
    s64 r;
    __asm__("call __ftol2" : "=A"(r) : "t"(v) : "st", "ecx", "cc");
    return r;
}

inline bool Rim_LogEnabled() {
    return (g_currentRim->flags & 0x1000) != 0;
}

inline RimBgWorld* BgObj_World() {
    return (RimBgWorld*)g_gamePointers->collisionWorld;
}

// ---- test fixtures ---------------------------------------------------------------------
// Handler arguments: script instance 0x40000100, object 0x40100100 (or NULL),
// command 0x40200100 with its parameters at 0x40400000, result 0x40300100.
// "obj": the object's model 0x40500000 (name "Door"), the running script
// 0x40A00000 (flags 0x1000 on/off) with header 0x40A10000 whose instance
// 0x40A20000 is at frame 7.
// PON_FIXTURE cmd: poke=0x40200108:0x40400000
// PON_FIXTURE obj: use=cmd poke=0x4010016C:0x40500000 poke=0x40500004:0x726F6F44 poke=0x40500008:0
// PON_FIXTURE obj: poke=0x0030F77C:0x40A00000 poke=0x40A00004:{0|0x1000|0xEFFF|0x1000}
// PON_FIXTURE obj: poke=0x40A00024:0x40A10000 poke=0x40A10000:0x00616263 poke=0x40A10044:0x40A20000
// PON_FIXTURE obj: poke=0x40A2000C:7
// "info": the object's render info (0x000C089E) or none.
// PON_FIXTURE info: stub=0x000C089E:{0|0x40600000} poke=0x40600000:int

// ---- CGameRimExeBgObj ------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00121CA7) CGameRimExeBgObj::CGameRimExeBgObj() : CRimExecuteClass("BGOBJ") {
    m_numFunctions = 0x31;
}

// ---- command handlers ------------------------------------------------------------------
// 0x01: start the object's animation (mode 2).
// PON_TEST: args=ptr,{0|0x40100100},ptr,ptr ret=bool
PON_FUNC(0x00121CC5) bool RimBg_StartAnim(RimContext*, void* data, RimCommand*, RimParam*) {
    if (data == NULL)
        return false;
    BgObj_StartAnim_000C66DE((RimBgObject*)data, 2);
    return true;
}

// 0x03: hide the object (flag 0x80; render info bit 3 when it changes).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=obj use=info
// PON_TEST: poke=0x40100150:{0|0x80|0xFFFFFF7F|0x1000}
PON_FUNC(0x00121CDF) bool RimBg_Hide(RimContext*, void* data, RimCommand*, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL)
        return false;
    if (Rim_LogEnabled()) {
        RimHeader* header = g_currentRim->header;
        RimTrace("HIDE [%s]: %s, %d\n", obj->model->name, header, header->rim->frame);
    }
    if (!(obj->flags & 0x80)) {
        obj->flags |= 0x80;
        RimTriggerLinkInfo* info = BgObj_GetInfo_000C089E(obj);
        if (info != NULL)
            info->m_flags02 |= 8;
    }
    BgObj_Fn_000C3167(0, obj);
    return true;
}

// 0x16: impulse params[0] on the object's rigid body (body +0xB4 cleared
// around the call); true when the body accepted it and the collision world was
// told (hypothesis).
// PON_FIXTURE phys: use=cmd poke=0x40100180:{0|0x40700000|0x40700000|0x40700000}
// PON_FIXTURE phys: poke=0x40700000:{0|0x40710000|-1|-2|0x40710000|0x40710000}
// PON_FIXTURE phys: poke=0x40710004:{0|0x40720000|0x40720000} poke=0x40720000:0x40730000 poke=0x407200B4:int
// PON_FIXTURE phys: poke=0x40400004:float poke=0x002EEC54:0x40900000 poke=0x409001BC:0x40800000
// PON_FIXTURE phys: poke=0x40800020:0x40810000
// The body's vftable (0x40730000) points slot 8 at a thiscall function with
// two arguments (CRimExecuteClass::SetFunction, `ret 8`), stubbed with the
// results below.
// PON_FIXTURE phys: poke=0x40730020:0x0012B8B2 stub=0x0012B8B2:{0|1|0x100}
// PON_TEST: args=ptr,{0|0x40100100|0x40100100|0x40100100},ptr,ptr ret=bool seeds=256 use=phys
PON_FUNC(0x00121D4B) bool RimBg_PhysicsImpulse(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    bool done = false;
    if (obj == NULL)
        return false;
    RimBgPhysics* physics = obj->physics;
    if (physics == NULL)
        return done;
    RimBgPhysicsEntry* entry = physics->entry;
    if (entry == NULL || entry == (RimBgPhysicsEntry*)-1 || entry == (RimBgPhysicsEntry*)-2)
        return done;
    RimBgBody* body = entry->body;
    if (body == NULL)
        return done;
    s32 saved = body->m_B4;
    body->m_B4 = 0;
    if (body->vf08(0, cmd->params[0].f)) {
        BgObj_World()->m_20->Fn_00100DFD(body);
        done = true;
    }
    body->m_B4 = saved;
    return done;
}

// 0x04: show the object again.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=obj use=info
// PON_TEST: poke=0x40100150:{0|0x80|0xFFFFFF7F|0x1080}
PON_FUNC(0x00121DC5) bool RimBg_Unhide(RimContext*, void* data, RimCommand*, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL)
        return false;
    if (Rim_LogEnabled()) {
        RimHeader* header = g_currentRim->header;
        RimTrace("UNHIDE [%s]: %s, %d\n", obj->model->name, header, header->rim->frame);
    }
    if (obj->flags & 0x80) {
        obj->flags &= ~0x80;
        RimTriggerLinkInfo* info = BgObj_GetInfo_000C089E(obj);
        if (info != NULL)
            info->m_flags02 |= 8;
    }
    return true;
}

// 0x05: the object's health (float; 100 and false without an object). Asking
// turns the object's collision back on (with a note).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=obj use=info
// PON_TEST: poke=0x40100150:{0|0x1000|0xFFFFEFFF} poke=0x40100170:{0|99|100|101|-5|0x8000}
PON_FUNC(0x00121E27) bool RimBg_GetHealth(RimContext*, void* data, RimCommand*, RimParam* result) {
    RimBgObject* obj = (RimBgObject*)data;
    result->type = 2;
    if (obj == NULL) {
        result->f = 100.0f;
        return false;
    }
    if (obj->flags & 0x1000) {
        RimLog_0012B5F2("NOTE: Rimcommand RimHealthGeomObj() turned ON COLLISION on object: %s\n", obj->model->name);
        obj->flags &= ~0x1000;
        RimTriggerLinkInfo* info = BgObj_GetInfo_000C089E(obj);
        if (info != NULL)
            info->m_flags02 |= 0x10;
    }
    f32 health = (f32)obj->health;
    result->f = health;
    if (Rim_LogEnabled() && 100.0f > health)
        RimLog_0012B5F2("HEALTH: %s %.2f\n", obj->model->name, (double)health);
    return true;
}

// 0x14: whether the object is visible (int).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool poke=0x40100150:{0|0x80|0xFFFFFF7F|-1}
PON_FUNC(0x00121ECA) bool RimBg_IsVisible(RimContext*, void* data, RimCommand*, RimParam* result) {
    RimBgObject* obj = (RimBgObject*)data;
    result->type = 0;
    if (obj != NULL) {
        result->i = !(obj->flags & 0x80);
        return true;
    }
    result->i = 0;
    return false;
}

// 0x02: whether the object is hidden (int).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool poke=0x40100150:{0|0x80|0xFFFFFF7F|-1}
PON_FUNC(0x00121EF1) bool RimBg_IsHidden(RimContext*, void* data, RimCommand*, RimParam* result) {
    RimBgObject* obj = (RimBgObject*)data;
    result->type = 0;
    if (obj != NULL) {
        result->i = (obj->flags >> 7) & 1;
        return true;
    }
    result->i = 0;
    return false;
}

// 0x0A: set the object's health (low 16 bits of params[0]).
// PON_TEST: args=ptr,{0|0x40100100},ptr,ptr ret=bool use=cmd poke=0x40400004:int
PON_FUNC(0x00121F16) bool RimBg_SetHealth(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL)
        return false;
    obj->health = (s16)cmd->params[0].i;
    return true;
}

// 0x0B: turn the object's physics on (params[0]: on), awake.
// PON_FIXTURE physon: use=obj poke=0x40100180:{0|0x40700000|0x40700000} poke=0x40100158:int
// PON_FIXTURE physon: poke=0x40400004:{0|1|0x100} poke=0x002EEC54:0x40900000 poke=0x409001BC:0x40800000
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=physon
PON_FUNC(0x00121F33) bool RimBg_ActivatePhysics(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL)
        return false;
    if (obj->physics != NULL) {
        if (Rim_LogEnabled())
            RimLog_0012B5F2("ACTIVATEPHYSICS: %s\n", obj->model->name);
        BgObj_World()->ActivatePhysics_00109657(obj, cmd->params[0].i != 0, 1);
    } else {
        RimTrace("RIM ERROR: trying to activate physics on a non-physics object %s, handle %x\n", obj->model->name,
                 obj->handle);
    }
    return true;
}

// 0x2F: as 0x0B, not awake.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=physon
PON_FUNC(0x00121FAB) bool RimBg_ActivatePhysicsInactive(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL)
        return false;
    if (obj->physics != NULL) {
        if (Rim_LogEnabled())
            RimLog_0012B5F2("ACTIVATEPHYSICSINACTIVE: %s\n", obj->model->name);
        BgObj_World()->ActivatePhysics_00109657(obj, cmd->params[0].i != 0, 0);
    } else {
        RimTrace("RIM ERROR: trying to activate physics on a non-physics object %s, handle %x\n", obj->model->name,
                 obj->handle);
    }
    return true;
}

// 0x0C: turn the object's collision off (flag 0x1000).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=obj use=info
// PON_TEST: poke=0x40100150:{0|0x1000|0xFFFFEFFF}
PON_FUNC(0x00122023) bool RimBg_CollisionOff(RimContext*, void* data, RimCommand*, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL)
        return false;
    if (Rim_LogEnabled())
        RimLog_0012B5F2("COLLISIONOFF: %s\n", obj->model->name);
    if (!(obj->flags & 0x1000)) {
        obj->flags |= 0x1000;
        RimTriggerLinkInfo* info = BgObj_GetInfo_000C089E(obj);
        if (info != NULL)
            info->m_flags02 |= 0x10;
    }
    return true;
}

// 0x10: turn the object's collision on.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=obj use=info
// PON_TEST: poke=0x40100150:{0|0x1000|0xFFFFEFFF}
PON_FUNC(0x00122077) bool RimBg_CollisionOn(RimContext*, void* data, RimCommand*, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL)
        return false;
    if (Rim_LogEnabled())
        RimLog_0012B5F2("COLLISIONON: %s\n", obj->model->name);
    if (obj->flags & 0x1000) {
        obj->flags &= ~0x1000;
        RimTriggerLinkInfo* info = BgObj_GetInfo_000C089E(obj);
        if (info != NULL)
            info->m_flags02 |= 0x10;
    }
    return true;
}

// The animation segment params[1]..params[2] (-1: keep); the restart frame
// follows the playback direction.
inline void BgObj_SetSegment(RimBgObject* obj, RimBgAnimState* state, RimParam* params) {
    s32 start = params[1].i;
    s32 end = params[2].i;
    if (start != -1) {
        state->frame = (f32)start;
        state->start = (s16)start;
        if (state->speed > 0.0f)
            obj->anim->restart = (s16)start;
    }
    if (end != -1) {
        state->end = (s16)end;
        if (0.0f > state->speed)
            obj->anim->restart = (s16)end;
    }
}

// "anim": the object's animation 0x40800000 (or none) with its state
// 0x40810000 and play flags 0x40820000.
// PON_FIXTURE anim: use=obj poke=0x40100164:{0|0x40800000|0x40800000|0x40800000|0x40800000}
// PON_FIXTURE anim: poke=0x4080004C:{0|0x40810000|0x40810000} poke=0x40800044:{0|0x40820000|0x40820000}
// PON_FIXTURE anim: poke=0x40810008:{0|0x3F800000|0xBF800000|0x7FC00000|0x80000000} poke=0x40820000:int
// PON_FIXTURE anim: poke=0x4040000C:{-1|0|12|0x12345} poke=0x40400014:{-1|3|40|-2}
// PON_FIXTURE anim: poke=0x4040001C:{-1|5|0x10007}
// 0x0D: set the animation segment.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=256 use=anim
PON_FUNC(0x001220CA) bool RimBg_SetAnimSegment(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL)
        return false;
    if (Rim_LogEnabled())
        RimLog_0012B5F2("SetAnimSegment: %s\n", obj->model->name);
    RimBgAnim* anim = obj->anim;
    if (anim == NULL)
        return false;
    RimBgAnimState* state = anim->state;
    if (state == NULL || anim->playFlags == NULL)
        return false;
    BgObj_SetSegment(obj, state, cmd->params);
    return true;
}

// 0x12: set the segment and play it once (play flags 2) from the start.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=256 use=anim
PON_FUNC(0x00122160) bool RimBg_SetAnimNoLoop(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL)
        return false;
    if (Rim_LogEnabled())
        RimLog_0012B5F2("SetAnimNoLoop: %s\n", obj->model->name);
    RimBgAnim* anim = obj->anim;
    if (anim == NULL)
        return false;
    RimBgAnimState* state = anim->state;
    if (state == NULL || anim->playFlags == NULL)
        return false;
    BgObj_SetSegment(obj, state, cmd->params);
    *obj->anim->playFlags |= 2;
    *obj->anim->playFlags &= ~1;
    BgObj_StartAnim_000C66DE(obj, 2);
    return true;
}

// 0x13: looping version (play flags 1): params[1] is the frame, params[2] /
// params[3] the segment. Original quirk: it logs "SetAnimNoLoop" too.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=256 use=anim
PON_FUNC(0x00122212) bool RimBg_SetAnimLoop(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL)
        return false;
    if (Rim_LogEnabled())
        RimLog_0012B5F2("SetAnimNoLoop: %s\n", obj->model->name);
    RimBgAnim* anim = obj->anim;
    if (anim == NULL)
        return false;
    RimBgAnimState* state = anim->state;
    if (state == NULL || anim->playFlags == NULL)
        return false;
    RimParam* params = cmd->params;
    s32 frame = params[1].i;
    s32 start = params[2].i;
    s32 end = params[3].i;
    if (frame != -1) {
        state->frame = (f32)frame;
        if (state->speed > 0.0f)
            obj->anim->restart = (s16)frame;
    }
    if (start != -1)
        state->start = (s16)start;
    if (end != -1) {
        state->end = (s16)end;
        if (0.0f > state->speed)
            obj->anim->restart = (s16)end;
    }
    *obj->anim->playFlags &= ~2;
    *obj->anim->playFlags |= 1;
    BgObj_StartAnim_000C66DE(obj, 1);
    return true;
}

// 0x0E: subtract params[1] (low 16 bits) from the object's health.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=obj poke=0x4040000C:int poke=0x40100170:int
PON_FUNC(0x001222D2) bool RimBg_SubtractHealth(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL)
        return false;
    if (Rim_LogEnabled())
        RimLog_0012B5F2("SUBTRACTHEALTH: %s %d\n", obj->model->name, cmd->params[1].i);
    obj->health -= (s16)cmd->params[1].i;
    return true;
}

// 0x0F: the object's LOD index (int; -1 and false without an object).
// Original quirk: the log prints the integer with %.2f.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=obj poke=0x40100170:{0|0x00010000|0xFFFF0000|0x7FFF0000}
PON_FUNC(0x0012231E) bool RimBg_GetLODIndex(RimContext*, void* data, RimCommand*, RimParam* result) {
    RimBgObject* obj = (RimBgObject*)data;
    result->type = 1;
    if (obj == NULL) {
        result->i = -1;
        return false;
    }
    s32 lod = obj->lod;
    result->i = lod;
    if (Rim_LogEnabled() && lod >= 0)
        RimLog_0012B5F2("LODINDEX: %s %.2f\n", obj->model->name, lod);
    return true;
}

// 0x11: make the object targetable or not (params[1]).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=obj poke=0x4040000C:{0|1|0x100} poke=0x40100150:int
PON_FUNC(0x0012236C) bool RimBg_SetTargetable(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL)
        return false;
    if (cmd->params[1].i != 0)
        obj->flags |= 0x10000;
    else
        obj->flags &= ~0x10000;
    if (Rim_LogEnabled())
        RimLog_0012B5F2("TARGETABLE: %s, %d\n", obj->model->name, cmd->params[1].i);
    return true;
}

// "actor": Rim_FindActor finds nothing or the actor at 0x41000000.
// PON_FIXTURE actor: use=cmd stub=0x00118B0A:{0|0x41000000|0x41000000} poke=0x40400004:int
// PON_FIXTURE actor: poke=0x4040000C:{0|1|0x100}
// 0x15: attach the actor params[0] (inactive ones too) to the object, or
// detach it (params[1] == 0).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=actor
PON_FUNC(0x001223BD) bool RimBg_AttachActor(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    bool attach = cmd->params[1].i != 0;
    if (data == NULL) {
        RimLog_0012B5F2("RIM command AttachActor: unable to find object");
        return false;
    }
    RimBgActorLinks* actor = (RimBgActorLinks*)Rim_FindActor(cmd->params[0].i, 1, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("RIM command AttachActor: unable to find actor");
        return false;
    }
    actor->attachedTo = attach ? (RimBgObject*)data : NULL;
    return true;
}

// 0x17: the frame of the object's animation (int; -1 and false without one).
// The animation pointer itself is not tested.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=cmd poke=0x40100164:0x40800000
// PON_TEST: poke=0x4080004C:{0|0x40810000|0x40810000} poke=0x40810000:{0x40490FDB|0xC0490FDB|0x4F000000|0}
PON_FUNC(0x0012240E) bool RimBg_GetAnimFrame(RimContext*, void* data, RimCommand*, RimParam* result) {
    RimBgObject* obj = (RimBgObject*)data;
    result->i = -1;
    result->type = 1;
    if (obj == NULL) {
        RimLog_0012B5F2("RIM command GetAnimFrame: unable to find object");
        return false;
    }
    RimBgAnimState* state = obj->anim->state;
    if (state == NULL) {
        RimLog_0012B5F2("RIM command GetAnimFrame: unable to find AnimHeaderPtr");
        return false;
    }
    result->i = (s32)state->frame;
    return true;
}

// 0x18: enable (params[1] != 0) or disable the hide node params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd stub=0x00118D03:{0|0x40800000|0x40800000}
// PON_TEST: poke=0x40800038:{0|0x40810000|0x40810000} poke=0x40800000:int poke=0x40400004:int
// PON_TEST: poke=0x4040000C:{0|1|0x100}
PON_FUNC(0x0012244D) bool RimBg_ActivateHideNode(RimContext*, void*, RimCommand* cmd, RimParam*) {
    bool enable = cmd->params[1].i != 0;
    RimBgHideNode* node = (RimBgHideNode*)Rim_FindPathNode(cmd->params[0].i, NULL);
    if (node == NULL) {
        RimLog_0012B5F2("RIM command ActivateHideNode: unable to find node %d\n", cmd->params[0].i);
        return false;
    }
    if (node->hidePlanes == NULL) {
        RimLog_0012B5F2("RIM command ActivateHideNode: unable to find HidePlanes for node %d\n", cmd->params[0].i);
        return false;
    }
    if (enable)
        node->m_flags01 &= ~1;
    else
        node->m_flags01 |= 1;
    return true;
}

// 0x19: link the actor params[0] to the object, or unlink it (params[1] == 0).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=actor
PON_FUNC(0x001224A9) bool RimBg_LinkActor(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    if (data == NULL) {
        RimLog_0012B5F2("RIM command LinkActor: unable to find object");
        return false;
    }
    RimBgActorLinks* actor = (RimBgActorLinks*)Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("RIM command LinkActor: unable to find actor");
        return false;
    }
    actor->linkedTo = cmd->params[1].i != 0 ? (RimBgObject*)data : NULL;
    return true;
}

// 0x1A: perform destruction event params[0] on the object's navigation mesh.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=obj poke=0x40400004:int
// PON_TEST: stub=0x000A3750:{0|1|0x100}
PON_FUNC(0x00122500) bool RimBg_NavDestruction(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL)
        return false;
    s32 event = cmd->params[0].i;
    RimLog_0012B5F2("RIM: NavDestruction: Performing Destruction event %i on NavMesh (%s)\n", event, obj->model->name);
    return NavMesh_Destruction_000A3750(obj->model, event, 0);
}

// 0x1B: undo destruction event params[0].
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=obj poke=0x40400004:int
// PON_TEST: stub=0x000A3750:{0|1|0x100}
PON_FUNC(0x0012253B) bool RimBg_NavDestructionReverse(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL)
        return false;
    s32 event = cmd->params[0].i;
    RimLog_0012B5F2("RIM: NavDestruction: Performing **REVERSE** Destruction event %i on NavMesh (%s)\n", event,
                    obj->model->name);
    return NavMesh_Destruction_000A3750(obj->model, event, 1);
}

// 0x1F: physics impulse (params[0], params[1]; flags params[2]-[4]) at the
// object, strengths 100, no actor. Original quirk: the position passed is
// (x, x, x) of the object's position.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=cmd poke=0x40400004:float
// PON_TEST: poke=0x4040000C:float poke=0x40400014:{0|1|0x100} poke=0x4040001C:{0|1} poke=0x40400024:{0|1|2}
// PON_TEST: poke=0x40100130:float poke=0x40100134:float poke=0x40100138:float poke=0x002EEC54:0x40900000
PON_FUNC(0x00122576) bool RimBg_ActorImpulse(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL) {
        RimLog_0012B5F2("Rim command ActorImpulse: failed to find object\n");
        return true;
    }
    RimParam* params = cmd->params;
    f32 a = params[0].f;
    bool flag2 = params[2].i != 0;
    f32 b = params[1].f;
    bool flag3 = cmd->params[3].i != 0;
    bool flag4 = cmd->params[4].i != 0;
    Vec3 pos;
    pos.x = obj->matrix.m[12];
    pos.y = obj->matrix.m[12];
    pos.z = obj->matrix.m[12];
    Physics_ActorImpulse_0008CBAB(g_gamePointers, NULL, a, b, pos, (s32)b, flag2, b, 100.0f, 100.0f, flag3, flag4);
    return true;
}

// 0x20: background impulse (params[0..2]) at the object's position, no actor.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=cmd poke=0x40400004:float
// PON_TEST: poke=0x4040000C:float poke=0x40400014:float poke=0x002EEC54:0x40900000
PON_FUNC(0x00122636) bool RimBg_BGImpulse(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL) {
        RimLog_0012B5F2("Rim command BGImpulse: failed to find object\n");
        return true;
    }
    RimParam* params = cmd->params;
    Physics_BGImpulse_000C3740(g_gamePointers, NULL, params[0].f, params[1].f, (const Vec3*)&obj->matrix.m[12],
                               params[2].f, 0, 0, 0);
    return true;
}

// 0x21: fade the object to params[1] percent of 128 (from 127 up: 128) over
// params[2] frames (0: at once); clears its camera transparency.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=256 use=cmd
// PON_TEST: poke=0x4040000C:{0|0x42C80000|0x42C60000|0x42C60001|0x42C5FFFF|0x7FC00000|0xC2C80000|0x501502F9|0x3F800000}
// PON_TEST: poke=0x40400014:{0|5|-3|0x1FF} poke=0x40100174:int poke=0x40100150:int
PON_FUNC(0x00122683) bool RimBg_BGTransparency(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL) {
        RimLog_0012B5F2("Rim command BGTransparency: failed to find object\n");
        return true;
    }
    RimParam* params = cmd->params;
    s32 frames = params[2].i;
    obj->alphaTarget = (u8)Ftol2((x87)params[1].f * (x87)1.28f);
    if (obj->alphaTarget >= 0x7F)
        obj->alphaTarget = 0x80;
    if (frames == 0)
        obj->alpha = obj->alphaTarget;
    else
        obj->alphaFrames = (u8)frames;
    obj->flags &= ~0x400000;
    return true;
}

// 0x25: remember the object in the actor params[0] (inactive ones too).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=actor
PON_FUNC(0x001226D5) bool RimBg_SetActorObject(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj != NULL) {
        RimBgActorLinks* actor = (RimBgActorLinks*)Rim_FindActor(cmd->params[0].i, 1, 0);
        if (actor != NULL) {
            actor->m_4D8 = obj;
            return true;
        }
        RimLog_0012B5F2("did not find actor");
    } else {
        RimLog_0012B5F2("did not find object");
    }
    return false;
}

// "part": the actor's part params[1] (0x000AF112) or none.
// PON_FIXTURE part: use=actor stub=0x000AF112:{0|0x41500000|0x41500000} poke=0x40400014:{0|1|0x100}
// PON_FIXTURE part: poke=0x40400024:{0|1|0x100}
// 0x26: attach the object to part params[1] of the actor params[0] (inactive
// ones too; flag params[4]) when params[2] is set, else detach it.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=part
PON_FUNC(0x00122718) bool RimBg_AttachToActorPart(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    if (data == NULL)
        return false;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 1, 0);
    s32 partId = cmd->params[1].i;
    bool attach = cmd->params[2].i != 0;
    if (actor == NULL)
        return false;
    RimBgPart* part = Actor_GetPart_000AF112(actor, partId);
    if (part == NULL)
        return false;
    if (attach)
        part->Attach_000BB380((RimBgObject*)data, actor, 1, cmd->params[4].i != 0);
    else
        part->Detach_000BB230((RimBgObject*)data, actor);
    return true;
}

// 0x1C: as 0x26 for actors held by other actors too, with the flag clear.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=part
PON_FUNC(0x0012278B) bool RimBg_AttachToHeldPart(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    if (data == NULL)
        return false;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 1, 1);
    s32 partId = cmd->params[1].i;
    bool attach = cmd->params[2].i != 0;
    if (actor == NULL)
        return false;
    RimBgPart* part = Actor_GetPart_000AF112(actor, partId);
    if (part == NULL)
        return false;
    if (attach)
        part->Attach_000BB380((RimBgObject*)data, actor, 1, false);
    else
        part->Detach_000BB230((RimBgObject*)data, actor);
    return true;
}

// 0x22: make the object transparent to the camera or not (params[1]).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=cmd poke=0x4040000C:{0|1|0x100} poke=0x40100150:int
PON_FUNC(0x001227F4) bool RimBg_EnableCameraTransparent(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL) {
        RimLog_0012B5F2("Rim command EnableCameraTransparent: failed to find object\n");
        return true;
    }
    if (cmd->params[1].i != 0)
        obj->flags |= 0x400000;
    else
        obj->flags &= ~0x400000;
    return true;
}

// 0x23: make the object's animation follow its parent's auto trigger or not
// (params[1]).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=cmd poke=0x4040000C:{0|1|0x100}
// PON_TEST: poke=0x40100164:{0|0x40800000|0x40800000} poke=0x4080004C:{0|0x40810000|0x40810000} poke=0x4081000C:int
PON_FUNC(0x00122823) bool RimBg_FollowParentAutoTrigger(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL) {
        RimLog_0012B5F2("Rim command FollowParentAutoTrigger: failed to find object\n");
        return true;
    }
    RimBgAnim* anim = obj->anim;
    if (anim != NULL) {
        RimBgAnimState* state = anim->state;
        if (state != NULL) {
            if (cmd->params[1].i != 0)
                state->m_flags0E &= ~0x10;
            else
                state->m_flags0E |= 0x10;
        }
    }
    return true;
}

// 0x27: turn the object's collision off and give it the camera's orientation
// (the transposed rotation of the camera matrix); with params[0] == 0 only its
// rotation about the vertical axis (a billboard).
// PON_FIXTURE face: use=cmd poke=0x40400004:{0|0|1} poke=0x002EEC5C:0x40880000 use=info
// PON_FIXTURE face: poke=0x40880238:float poke=0x4088023C:float poke=0x40880240:{0x3F800000|0xBF800000|0x3F000000|0x80000000|0|0x40000000|0x3F7FFFFF}
// PON_FIXTURE face: poke=0x40880248:float poke=0x4088024C:float poke=0x40880250:float
// PON_FIXTURE face: poke=0x40880258:{0|0x80000000|0xBF000000|0x3F000000|0x40000000|0xBFC00000} poke=0x4088025C:float
// PON_FIXTURE face: poke=0x40880260:{0|0xBF000000|0x3F000000|0x80000000} poke=0x40100150:{0|0x1000}
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=256 use=face
PON_FUNC(0x00122860) bool RimBg_FaceCamera(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL)
        return true;
    if (!(obj->flags & 0x1000)) {
        obj->flags |= 0x1000;
        RimTriggerLinkInfo* info = BgObj_GetInfo_000C089E(obj);
        if (info != NULL)
            info->m_flags02 |= 0x10;
    }
    const u32* cam = (const u32*)g_viewport->camera.matrix.m;
    u32* m = (u32*)obj->matrix.m;
    m[0] = cam[0];
    m[1] = cam[4];
    m[2] = cam[8];
    m[4] = cam[1];
    m[5] = cam[5];
    m[6] = cam[9];
    m[8] = cam[2];
    m[9] = cam[6];
    m[10] = cam[10];
    if (cmd->params[0].i == 0) {
        f32* r = obj->matrix.m;
        f32 y = r[2];
        f32 rest = 1.0f - y * y;
        if (0.0f > rest)
            rest = 0.0f;
        rest = (f32)sqrt(rest);
        f32 x;
        if (0.0f > r[0] && 0.0f > r[10])
            x = 0.0f - rest;
        else
            x = rest;
        r[8] = 0.0f - y;
        r[0] = x;
        r[4] = 0.0f;
        r[1] = 0.0f;
        r[5] = 1.0f;
        r[9] = 0.0f;
        r[2] = y;
        r[6] = 0.0f;
        r[10] = x;
    }
    return true;
}

// Starts (stops) every movie texture of the object's model.
// PON_FIXTURE movies: poke=0x4010016C:{0|0x40500000|0x40500000|0x40500000} poke=0x405000B4:{0|1|3}
// PON_FIXTURE movies: poke=0x405000B8:{0|0x40510000|0x40510000} poke=0x40510004:{0|0x40520000}
// PON_FIXTURE movies: poke=0x40510028:0x40520000 poke=0x4051004C:{0x40530000|0}
// PON_FIXTURE movies: poke=0x40520024:{0|0x100|0xFFFFFFFF|0x200} poke=0x40530024:{0x100|0}
// PON_TEST: args=0x40100100 ret=void seeds=128 use=movies
PON_FUNC(0x00122981) void BgObj_StartMovies(RimBgObject* obj) {
    RimBgModel* model = obj->model;
    if (model == NULL || model->materials == NULL)
        return;
    for (u32 i = 0; i < model->numMaterials; i++) {
        RimBgTexture* texture = model->materials[i].texture;
        if (texture != NULL && (texture->m_flags25 & 1))
            Texture_StartMovie_0003E04D(texture, 0, 0);
        model = obj->model;
    }
}

// PON_TEST: args=0x40100100 ret=void seeds=128 use=movies
PON_FUNC(0x001229D8) void BgObj_StopMovies(RimBgObject* obj) {
    RimBgModel* model = obj->model;
    if (model == NULL || model->materials == NULL)
        return;
    for (u32 i = 0; i < model->numMaterials; i++) {
        RimBgTexture* texture = model->materials[i].texture;
        if (texture != NULL && (texture->m_flags25 & 1))
            Texture_StopMovie_0003E167(texture);
        model = obj->model;
    }
}

// 0x29: start (params[1] != 0) or stop the object's movies.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=cmd poke=0x4040000C:{0|1|0x100}
PON_FUNC(0x00122A29) bool RimBg_StartMovie(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    if (data == NULL) {
        RimLog_0012B5F2("RIM: StartMovie -- failed to find object\n");
        return false;
    }
    if (cmd->params[1].i != 0)
        BgObj_StartMovies((RimBgObject*)data);
    else
        BgObj_StopMovies((RimBgObject*)data);
    return true;
}

// 0x28: bullets collide with the object or not (params[1]): the collision
// flag 0x1000 as in 0x0C / 0x10, without logging.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=cmd use=info
// PON_TEST: poke=0x4040000C:{0|1|0x100} poke=0x40100150:{0|0x1000|0xFFFFEFFF|-1}
PON_FUNC(0x00122A5F) bool RimBg_BulletCollision(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL) {
        RimLog_0012B5F2("BulletCollision: failed to find object\n");
        return false;
    }
    u8 changed = 0;
    u32 flags = obj->flags;
    if (cmd->params[1].i != 0) {
        if (flags & 0x1000)
            changed++;
        flags &= ~0x1000;
    } else {
        if (!(flags & 0x1000))
            changed = 1;
        flags |= 0x1000;
    }
    obj->flags = flags;
    if (changed) {
        RimTriggerLinkInfo* info = BgObj_GetInfo_000C089E(obj);
        if (info != NULL)
            info->m_flags02 |= 0x10;
    }
    return true;
}

// 0x2A: obsolete.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x00122ABD) bool RimBg_AntiGravitySpace(RimContext*, void*, RimCommand*, RimParam*) {
    RimLogQuiet_0012B661("AntiGravitySpace: IS NOT TO BE USED, USE: AntiGravityTriggerSpace INSTEAD");
    return false;
}

// 0x2B: 0x000C6744 on the object.
// PON_TEST: args=ptr,{0|0x40100100},ptr,ptr ret=bool
PON_FUNC(0x00122ACB) bool RimBg_Fn2B(RimContext*, void* data, RimCommand*, RimParam*) {
    if (data == NULL)
        return false;
    BgObj_Fn_000C6744((RimBgObject*)data);
    return true;
}

// 0x2E: random animation speed in [params[0], params[1]) percent (params[1]
// == -1: exactly params[0]).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100|0x40100100},ptr,ptr ret=bool seeds=256 use=cmd
// PON_TEST: poke=0x40100164:{0|0x40800000|0x40800000} poke=0x4080004C:{0|0x40810000|0x40810000}
// PON_TEST: poke=0x40400004:{0|50|-20|0x12345678} poke=0x4040000C:{-1|150|7|-1|100}
PON_FUNC(0x00122AE2) bool RimBg_SetRandomAnimSpeed(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL || obj->anim == NULL)
        return false;
    RimParam* params = cmd->params;
    s32 lo = params[0].i;
    s32 hi = params[1].i;
    RimBgAnimState* state = obj->anim->state;
    if (state == NULL)
        return false;
    if (hi != -1)
        lo += rand() % (hi - lo);
    state->speed = (f32)lo * 0.01f;
    return true;
}

// Rebuilds the object's matrix as identity at its position.
inline void BgObj_ResetRotation(RimBgObject* obj) {
    Vec3 pos = obj->matrix.GetTranslation();
    obj->matrix.SetIdentity();
    Vec3 t = pos;
    obj->matrix.SetTranslation(&t);
    obj->matrix.m[15] = 1.0f;
}

// 0x2D: reset the object's rotation.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool execute=0x00110AB3,0x00110192,0x00110A64
// PON_TEST: poke=0x40100130:float poke=0x40100134:float poke=0x40100138:float
PON_FUNC(0x00122B37) bool RimBg_ResetRotation(RimContext*, void* data, RimCommand*, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL)
        return false;
    BgObj_ResetRotation(obj);
    return true;
}

// The heading jitter of 0x2C: a new pair of random headings (GamePointers
// rimFaceJitter1 / 2) by the size of the last heading.
inline void BgObj_NewJitter(s32 last) {
    s32 r;
    if (last > 2) {
        if (last > 5) {
            g_gamePointers->rimFaceJitter1 = (f32)(rand() % 3 - 2);
            r = rand() % 5 - 8;
        } else {
            g_gamePointers->rimFaceJitter1 = (f32)(8 - rand() % 3);
            r = rand() % 6 - 8;
        }
    } else if (last < -2) {
        if (last < -5) {
            g_gamePointers->rimFaceJitter1 = (f32)(2 - rand() % 3);
            r = 8 - rand() % 5;
        } else {
            g_gamePointers->rimFaceJitter1 = (f32)(rand() % 3 - 8);
            r = 8 - rand() % 6;
        }
    } else {
        g_gamePointers->rimFaceJitter1 = (f32)(rand() % 4 + 4);
        r = rand() % 4 - 8;
    }
    g_gamePointers->rimFaceJitter2 = (f32)r;
}

// 0x2C: turn the object about the vertical axis to face the player (headings
// within 8 degrees of 0 wrap by 16, within 1 degree are 0) and tilt it by
// params[1] degrees about x. With a random range params[0] that draws a
// non-zero value, the heading is replaced by a jitter value (GamePointers
// +0x47C, or +0x480 once +0x47C is set); otherwise the heading is stored
// (+0x478) and the jitter reset. Random draws for params[1] / params[2] are
// made and dropped.
// PON_FIXTURE facep: use=cmd poke=0x002EEC54:0x40900000 poke=0x40900144:0x41000000 poke=0x410000CC:float
// PON_FIXTURE facep: poke=0x410000D4:float poke=0x40100130:float poke=0x40100138:float
// PON_FIXTURE facep: poke=0x40400004:{0|3|1|10} poke=0x4040000C:{0|30|-45} poke=0x40400014:{0|5}
// PON_FIXTURE facep: poke=0x40900478:{0|0x40400000|0x40C00000|0xC0400000|0xC0C00000|0x40000000|0xC1000000|0x7FC00000}
// PON_FIXTURE facep: poke=0x4090047C:{0xBF800000|0xBF800000|0x40A00000} poke=0x40900480:float
// PON_FIXTURE facep: execute=0x00110AB3,0x00110192,0x00110A64,0x00023E46,0x00019E36,0x001F91A8,0x00112D8F
// PON_FIXTURE facep: execute=0x00023F1D,0x001F9E64,0x000832F9,0x0011187B,0x001117EC,0x0011132E,0x001FA0A4
// PON_FIXTURE facep: execute=0x001F9FF4
// PON_TEST: args=ptr,{0|0x40100100|0x40100100|0x40100100},ptr,ptr ret=bool seeds=512 use=facep
PON_FUNC(0x00122BB3) bool RimBg_FacePlayer(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL)
        return false;
    RimParam* params = cmd->params;
    s32 pitch = params[1].i;
    s32 roll = params[2].i;
    s32 range = params[0].i;
    s32 jitter = 0;
    if (range != 0)
        jitter = rand() % (range + range) - range;
    if (pitch != 0)
        rand();
    if (roll != 0)
        rand();
    RimActor* player = (RimActor*)g_gamePointers->playerActor;
    Vec3 target;
    target.x = player->pos.x;
    target.y = player->pos.y;
    target.z = player->pos.z;
    Vec3 pos = obj->matrix.GetTranslation();
    obj->matrix.SetIdentity();
    Vec3 t = pos;
    obj->matrix.SetTranslation(&t);
    obj->matrix.m[15] = 1.0f;
    Vec3 dir;
    dir.x = target.x - pos.x;
    dir.y = 0.0f;
    dir.z = target.z - pos.z;
    dir.Normalize_00023E46();
    Vec3 forward;
    forward.x = 0.0f;
    forward.y = 0.0f;
    forward.z = -1.0f;
    f32 heading = (f32)-Vec3_SignedAngleDegrees(&forward, &dir);
    if (heading >= 8.0f)
        heading = heading - 8.0f - 8.0f;
    if (-8.0f >= heading)
        heading = heading + 8.0f + 8.0f;
    if (1.0f > heading && heading > -1.0f)
        heading = 0.0f;
    if (jitter != 0) {
        GamePointers* gp = g_gamePointers;
        if (gp->rimFaceJitter1 != -1.0f) {
            heading = gp->rimFaceJitter2;
        } else {
            BgObj_NewJitter((s32)gp->rimFaceHeading);
            heading = g_gamePointers->rimFaceJitter1;
        }
    } else {
        g_gamePointers->rimFaceHeading = heading;
        g_gamePointers->rimFaceJitter1 = -1.0f;
        g_gamePointers->rimFaceJitter2 = -1.0f;
    }
    if (heading != 0.0f) {
        Mat4 rotY;
        rotY.SetIdentity();
        Mat4 rotX;
        rotX.SetIdentity();
        Mat4_RotationY(heading * 0.017453292f, &rotY);
        if (pitch != 0)
            Mat4_RotationX((f32)pitch * 0.017453292f, &rotX);
        Mat4_Multiply3x3(&rotX, &rotY, &obj->matrix);
        Vec3 t2 = pos;
        obj->matrix.SetTranslation(&t2);
        obj->matrix.m[15] = 1.0f;
    }
    return true;
}

// 0x30: play door sound params[0] at the object.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=cmd poke=0x40400004:int
// PON_TEST: poke=0x40100130:float poke=0x40100134:float poke=0x40100138:float
PON_FUNC(0x00122F8C) bool RimBg_PlayDoorSound(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimBgObject* obj = (RimBgObject*)data;
    if (obj == NULL) {
        RimLog_0012B5F2("RimPlayDoorSound: Can't find object. Failing!");
        return false;
    }
    Vec3 pos;
    pos.x = obj->matrix.m[12];
    pos.y = obj->matrix.m[13];
    pos.z = obj->matrix.m[14];
    BgObj_PlayDoorSound_000C5C10(0, cmd->params[0].i, pos);
    return true;
}

// ---- registration ------------------------------------------------------------------------
// vftable slot 5: registers the handler of every BGOBJ command (ids 1-0x30
// without 6-9, 0x1D, 0x1E, 0x24) through the virtual SetFunction.
// PON_TEST: conv=thiscall ret=bool poke=0x4F000100:0x002A4C88
PON_FUNC(0x00122FD0) bool CGameRimExeBgObj::RegisterFunctions() {
    SetFunction(0x01, RimBg_StartAnim);
    SetFunction(0x03, RimBg_Hide);
    SetFunction(0x04, RimBg_Unhide);
    SetFunction(0x05, RimBg_GetHealth);
    SetFunction(0x02, RimBg_IsHidden);
    SetFunction(0x0A, RimBg_SetHealth);
    SetFunction(0x0B, RimBg_ActivatePhysics);
    SetFunction(0x2F, RimBg_ActivatePhysicsInactive);
    SetFunction(0x0C, RimBg_CollisionOff);
    SetFunction(0x0D, RimBg_SetAnimSegment);
    SetFunction(0x0E, RimBg_SubtractHealth);
    SetFunction(0x0F, RimBg_GetLODIndex);
    SetFunction(0x10, RimBg_CollisionOn);
    SetFunction(0x11, RimBg_SetTargetable);
    SetFunction(0x12, RimBg_SetAnimNoLoop);
    SetFunction(0x13, RimBg_SetAnimLoop);
    SetFunction(0x14, RimBg_IsVisible);
    SetFunction(0x15, RimBg_AttachActor);
    SetFunction(0x16, RimBg_PhysicsImpulse);
    SetFunction(0x17, RimBg_GetAnimFrame);
    SetFunction(0x18, RimBg_ActivateHideNode);
    SetFunction(0x19, RimBg_LinkActor);
    SetFunction(0x1A, RimBg_NavDestruction);
    SetFunction(0x1B, RimBg_NavDestructionReverse);
    SetFunction(0x1F, RimBg_ActorImpulse);
    SetFunction(0x20, RimBg_BGImpulse);
    SetFunction(0x1C, RimBg_AttachToHeldPart);
    SetFunction(0x21, RimBg_BGTransparency);
    SetFunction(0x22, RimBg_EnableCameraTransparent);
    SetFunction(0x23, RimBg_FollowParentAutoTrigger);
    SetFunction(0x25, RimBg_SetActorObject);
    SetFunction(0x26, RimBg_AttachToActorPart);
    SetFunction(0x27, RimBg_FaceCamera);
    SetFunction(0x28, RimBg_BulletCollision);
    SetFunction(0x29, RimBg_StartMovie);
    SetFunction(0x2A, RimBg_AntiGravitySpace);
    SetFunction(0x2B, RimBg_Fn2B);
    SetFunction(0x2C, RimBg_FacePlayer);
    SetFunction(0x2D, RimBg_ResetRotation);
    SetFunction(0x2E, RimBg_SetRandomAnimSpeed);
    SetFunction(0x30, RimBg_PlayDoorSound);
    return true;
}
