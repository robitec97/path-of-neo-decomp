// gameRimExeRim.cpp - CGameRimExeRim, the RIM script commands that act on
// scripts (0x001286C5-0x00129445).
//
// Bounds (observed): the CGameRimExePathNode file ends with its
// RegisterFunctions at 0x001286C4; this file's code runs from the constructor
// to CGameRimExeRim::RegisterFunctions (0x00129361-0x00129445, RTTI vftable
// slot 5). The sound command handlers that follow (0x00129446) are registered
// by CGameRimExeSound (gameRimExeSound.cpp). Its .rdata ("RIM", the touching
// constant 0.85 and the messages, 0x002A5C90-0x002A5E83) follows the
// CGameRimExeRim vftable (0x002A5C78). No __FILE__ string; the file name is a
// hypothesis.
//
// Every handler is `bool (RimContext*, void* obj, RimCommand*, RimParam*
// result)`; the second argument is the script the command names (RimScript),
// NULL when there is none. Scripts are found by handle in the current
// script's group or in the level's zones; a script is "touched" by an actor
// that is in its trigger or, without one, faces along its direction (dot >=
// 0.85, unless the script's flag 0x20 is set) within reach.
#include "gameRimExeRim.h"

// ---- externals -------------------------------------------------------------------------
// Externals declared in gameRimExeAI.h / gameRimExeGroup.h (also referenced there).
PON_REF(0x0012B5F2, &RimLog_0012B5F2);
PON_REF(0x0030F7C0, &g_cameraActor_0030F7C0);
PON_REF(0x0012A113, &Actor_Fn_0012A113);
PON_REF(0x0012BF73, &RimExecute_Start_0012BF73);

PON_REF(0x0012CC6A, &RimRunTimeScripts::AddActorRim_0012CC6A);
PON_REF(0x0012CD6B, &RimRunTimeScripts::RemoveActorRim_0012CD6B);
extern RimRunTimeScripts g_rimRunTimeScripts_0030F7B4;
PON_REF(0x0030F7B4, &g_rimRunTimeScripts_0030F7B4);

inline bool Rim_LogEnabled() {
    return (g_currentRim->flags & 0x1000) != 0;
}

inline RimRunner* Rim_Runner() {
    return (RimRunner*)g_gamePointers->rimExecute;
}

// The loaded script with this handle in the level's zones (NULL: none).
inline RimScript* Rim_FindLoadedScript(s32 handle) {
    RimLevel* level = Rim_Level();
    RimScriptZone* zone = (RimScriptZone*)level->zones;
    for (s32 z = level->numZones; z > 0; z--, zone++) {
        RimScript* script = zone->scripts;
        for (s32 n = zone->numScripts; n > 0; n--, script++) {
            if (script != NULL && script->id == handle && script->rim != NULL)
                return script;
        }
    }
    return NULL;
}

// Whether the actor faces along the script's direction (unless the script
// takes any direction) and is within reach of it (the trigger-less test).
inline bool Rim_ActorReachesScript(RimActor* actor, RimScript* script) {
    if (!(Rim_RunState(script->rim)->flags04 & 0x20)) {
        const f32* m = actor->m_matrix.m;
        f32 facing = script->dir.y * m[6] + script->dir.x * m[2] - script->dir.z * m[10];
        if (!(facing >= 0.85f))
            return false;
    }
    f32 dx = actor->pos.x - script->pos.x;
    f32 dz = actor->pos.z - script->pos.z;
    f32 dy = actor->pos.y - script->pos.y;
    f32 reach = ((RimTouchActor*)actor)->reach + script->radius;
    return reach * reach > dz * dz + dy * dy + dx * dx;
}

// ---- test fixtures ---------------------------------------------------------------------
// Handler arguments: script instance 0x40000100 (name "ctx"), script object
// 0x40100100 (or NULL; name "obj", running CRim 0x40C00000 or none), command
// 0x40200100 with its parameters at 0x40400000, result 0x40300100.
// PON_FIXTURE cmd: poke=0x40200108:0x40400000 poke=0x40000100:0x00787463 poke=0x40100100:0x006A626F
// PON_FIXTURE obj: poke=0x40100144:{0x40C00000|0x40C00000|0} poke=0x40C00004:int poke=0x40C00010:int
// "log": the running script 0x40A00000 (log flag 0x1000, flag 0x200 for
// RIMSTOP) whose header 0x40A10000 has the group 0x40B00000 or none; the group
// lists records A, NULL, D.
// PON_FIXTURE log: poke=0x0030F77C:0x40A00000 poke=0x40A00004:{0|0x1000|0xEFFF|0x1000}
// PON_FIXTURE log: poke=0x40A00024:0x40A10000 poke=0x40A1006C:{0|0x40B00000}
// PON_FIXTURE log: poke=0x40B0003C:{3|2|0|-1} poke=0x40B00060:0x40B10000
// PON_FIXTURE log: poke=0x40B10000:0x409A0000 poke=0x40B10004:0 poke=0x40B10008:0x409B007C
// "level": three zones (0x40990000): A (id 5), B (id 6); C (id 7), D (id 5),
// E (id 8, not loaded); and a zone whose record array is NULL. Each record's
// CRim (0x40C1xxxx) has random flags.
// PON_FIXTURE level: poke=0x002EEC54:0x40900000 poke=0x4090013C:0x40980000
// PON_FIXTURE level: poke=0x4098004C:{3|2|1|0|-1} poke=0x4098009C:0x40990000
// PON_FIXTURE level: poke=0x4099005C:{2|1|0} poke=0x40990098:0x409A0000
// PON_FIXTURE level: poke=0x4099014C:{3|2} poke=0x40990188:0x409B0000
// PON_FIXTURE level: poke=0x4099023C:1 poke=0x40990278:0
// PON_FIXTURE level: poke=0x409A0068:5 poke=0x409A0044:{0x40C10000|0x40C10000|0}
// PON_FIXTURE level: poke=0x409A00E4:6 poke=0x409A00C0:0x40C20000
// PON_FIXTURE level: poke=0x409B0068:7 poke=0x409B0044:0x40C30000
// PON_FIXTURE level: poke=0x409B00E4:5 poke=0x409B00C0:0x40C40000
// PON_FIXTURE level: poke=0x409B0160:8 poke=0x409B013C:0
// PON_FIXTURE level: poke=0x40C10004:int poke=0x40C10010:int poke=0x40C20004:int poke=0x40C30004:int
// PON_FIXTURE level: poke=0x40C40004:int poke=0x40C40010:int
// "runner": the RIM runner (CGameRimExecute vftable) or none; its start and
// IsActive (slot 8) results.
// PON_FIXTURE runner: poke=0x40900410:{0x40910000|0x40910000|0} poke=0x40910000:0x00283B3C
// PON_FIXTURE runner: stub=0x0012BF73:{0|1|0x100} stub=0x0012BFF3:{0|1|0x100}
// "geom": positions, reach and directions of records A, C, D and their
// triggers. The values include rounding edges: dir (1, 0.2, 0.35) against an
// identity facing gives 0.85000002 (>= 0.85 only with the original
// association), and an actor at (0.1, 0.1, 0.2) with reach 0x3E7AD3E8 lies
// exactly on the reach sphere only with the original summation order.
// PON_FIXTURE geom: poke=0x409A004C:{0|0|0x3F800000} poke=0x409A0050:0 poke=0x409A0054:{0|0|0x7FC00000}
// PON_FIXTURE geom: poke=0x409A0058:{0|0|0x3F800000} poke=0x409A005C:{0x3F800000|0x3F800000|0}
// PON_FIXTURE geom: poke=0x409A0060:{0x3E4CCCCD|0x3E4CCCCD|0x3F800000}
// PON_FIXTURE geom: poke=0x409A0064:{0x3EB33333|0x3EB33333|0x3F800000|0x7FC00000} poke=0x409A0070:{0|0|0x40D00000}
// PON_FIXTURE geom: poke=0x409B00C8:0 poke=0x409B00CC:0 poke=0x409B00D0:{0|0x3F800000} poke=0x409B00D4:{0|0x3F000000}
// PON_FIXTURE geom: poke=0x409B00D8:{0x3F800000|0} poke=0x409B00DC:{0x3E4CCCCD|0x3F800000}
// PON_FIXTURE geom: poke=0x409B00E0:{0x3EB33333|0} poke=0x409B00EC:{0|0|0x40D10000}
// PON_FIXTURE geom: poke=0x409B004C:0 poke=0x409B0050:0 poke=0x409B0054:0 poke=0x409B0058:{0|0x41200000}
// PON_FIXTURE geom: poke=0x409B005C:0x3F800000 poke=0x409B0060:0x3F800000 poke=0x409B0064:0
// PON_FIXTURE geom: poke=0x409B0070:{0|0x40D20000}
// PON_FIXTURE geom: poke=0x40C10004:{0|0|0x20|0xFFFFFFDF|0x10} poke=0x40C40004:{0|0x20} poke=0x40C30004:int
// PON_FIXTURE geom: stub=0x0012A113:{0|1|0x100|2}
// "actors": two actors (0x41000000, 0x41010000) in zones A/B and C/D/E with
// classes, facing (matrix +0x48/+0x58/+0x68), positions and reach.
// PON_FIXTURE actors: poke=0x41000144:{0x41100000|0x41100000|0} poke=0x41000080:{0x41010000|0x41010000|0}
// PON_FIXTURE actors: poke=0x410001A0:0x40990000 poke=0x41000048:{0x3F800000|0x3F800000|0x3F59999A|0}
// PON_FIXTURE actors: poke=0x41000058:{0x3F800000|0x3F800000|0x7FC00000}
// PON_FIXTURE actors: poke=0x41000068:{0x3F800000|0x3F800000|0xBF800000}
// PON_FIXTURE actors: poke=0x410000CC:{0x3DCCCCCD|0x3DCCCCCD|0x40000000} poke=0x410000D0:{0x3DCCCCCD|0x3DCCCCCD|0}
// PON_FIXTURE actors: poke=0x410000D4:{0x3E4CCCCD|0x3E4CCCCD|0x3F800000}
// PON_FIXTURE actors: poke=0x410001AC:{0x3E7AD3E8|0x3E7AD3E8|0x3F800000|0x3E7AD3E9|0x3E7AD3E7}
// PON_FIXTURE actors: poke=0x41010144:0x41110000 poke=0x41010080:0 poke=0x410101A0:0x409900F0
// PON_FIXTURE actors: poke=0x41010048:{0x3F800000|0} poke=0x41010058:{0x3F800000|0x3F59999A}
// PON_FIXTURE actors: poke=0x41010068:{0x3F800000|0xBF800000} poke=0x410100CC:{0x3DCCCCCD|0x3F800000}
// PON_FIXTURE actors: poke=0x410100D0:{0x3DCCCCCD|0} poke=0x410100D4:{0x3E4CCCCD|0x40000000}
// PON_FIXTURE actors: poke=0x410101AC:{0x3E7AD3E8|0x3F800000|0x3E7AD3E9}
// PON_FIXTURE actors: poke=0x41100004:0x00636261 poke=0x41100044:{1|5|0x00010005|0x105|0x00010000}
// PON_FIXTURE actors: poke=0x41110004:0x00666564 poke=0x41110044:{5|0x00020005|7|0x00010000}

// ---- CGameRimExeRim --------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001286C5) CGameRimExeRim::CGameRimExeRim() : CRimExecuteClass("RIM") {
    m_numFunctions = 0x12;
}

// ---- command handlers ------------------------------------------------------------------
// 0x01: "RIMFRAME": the script's current frame (type 1; -1 and false without a
// running script). Original bug: the log passes the result's integer bits as a
// float (promoted to double) for %d.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=cmd use=obj use=log
// PON_TEST: poke=0x40C0000C:{0|7|-1|0x7FFF|0x8000|0x7F80}
PON_FUNC(0x001286E3) bool RimRim_Frame(RimContext*, void* data, RimCommand*, RimParam* result) {
    RimScript* script = (RimScript*)data;
    result->i = -1;
    result->type = 1;
    if (script == NULL || script->rim == NULL)
        return false;
    result->i = script->rim->frame;
    if (Rim_LogEnabled())
        RimLog_0012B5F2("RIMFRAME: %s %d\n", script, result->f);
    return true;
}

// 0x02: "RIMSTART": (re)start the script (params[0] == 0: the command's own
// object; else the script with that handle, searched in the current script's
// group, else in the zones). Clears "stopped" and 0x04 and hands it to the RIM
// runner. A script found in the group is started without testing the runner.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=512 use=cmd use=obj use=log
// PON_TEST: use=level use=runner poke=0x40400004:{0|5|6|7|8|9|0}
PON_FUNC(0x00128735) bool RimRim_Start(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    s32 handle = cmd->params[0].i;
    RimScript* script = (RimScript*)data;
    if (handle == 0) {
        if (script == NULL || script->rim == NULL)
            return false;
        if (g_gamePointers->rimExecute == NULL)
            return true;
    } else {
        RimGroup* group = (RimGroup*)g_currentRim->header->locals;
        if (group != NULL) {
            RimScript** scripts = (RimScript**)group->rims;
            s32 n;
            for (n = group->numRims; n > 0; n--) {
                script = *scripts++;
                if (script != NULL && script->id == handle && script->rim != NULL)
                    break;
            }
            if (n <= 0)
                return false;
        } else {
            script = Rim_FindLoadedScript(handle);
            if (script == NULL)
                return false;
            if (g_gamePointers->rimExecute == NULL)
                return true;
        }
    }
    Rim_RunState(script->rim)->flags04 &= ~0x10;
    Rim_RunState(script->rim)->flags04 &= ~0x04;
    bool started = RimExecute_Start_0012BF73(g_gamePointers->rimExecute, script->rim);
    if (Rim_LogEnabled())
        RimLog_0012B5F2("RIMSTART: %s, %d\n", script, started);
    if (!started)
        RimLog_0012B5F2("WARNING, didn't add %s, already active?\n", script);
    return true;
}

// 0x04: "RIMSTOP": stop the script (params[0] == 0: the command's own object;
// else the loaded script with that handle in the zones). A running script with
// flag 0x200 stops itself instead.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=256 use=cmd use=obj use=log
// PON_TEST: use=level poke=0x40400004:{0|5|6|7|8|9|0} poke=0x40A00004:{0|0x1000|0x200|0x1200|0xFDFF}
PON_FUNC(0x00128848) bool RimRim_Stop(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    s32 handle = cmd->params[0].i;
    if (g_currentRim->flags & 0x200) {
        Rim_RunState(g_currentRim)->flags04 |= 0x10;
        return true;
    }
    RimScript* script = (RimScript*)data;
    if (handle == 0) {
        if (script == NULL || script->rim == NULL)
            return false;
    } else {
        script = Rim_FindLoadedScript(handle);
        if (script == NULL)
            return false;
    }
    Rim_RunState(script->rim)->flags04 |= 0x10;
    if (Rim_LogEnabled())
        RimLog_0012B5F2("RIMSTOP: %s\n", script);
    return true;
}

// 0x0C: whether the script's position is inside the sphere of trigger
// params[0] (int result; 0 without a running script or trigger; the handler
// returns true either way). The test includes points exactly on the sphere
// and the (0.1, 0.1, 0.2) summation-order edge.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100|0x40100100},ptr,ptr ret=bool seeds=1024 use=cmd use=obj
// PON_TEST: poke=0x40400004:int stub=0x00118C5F:{0|0x40700000|0x40700000}
// PON_TEST: poke=0x4010014C:{0|0|0xBF800000} poke=0x40100150:{0|0|0x7FC00000}
// PON_TEST: poke=0x40100154:0 poke=0x40700038:{0x3F800000|0x3DCCCCCD}
// PON_TEST: poke=0x4070003C:{0|0x3DCCCCCD} poke=0x40700040:{0|0x3E4CCCCD}
// PON_TEST: poke=0x40700054:{0x3F800000|0x3E7AD3E8|0x40000000|0x7FC00000|0x3FB504F3}
PON_FUNC(0x00128905) bool RimRim_InTrigger(RimContext*, void* data, RimCommand* cmd, RimParam* result) {
    RimScript* script = (RimScript*)data;
    result->type = 0;
    result->i = 0;
    if (script != NULL && script->rim != NULL) {
        RimTrigger* trigger = Rim_FindTrigger(cmd->params[0].i, NULL);
        if (trigger != NULL) {
            f32 radius = trigger->radius;
            f32 dz = trigger->pos.z - script->pos.z;
            f32 dy = trigger->pos.y - script->pos.y;
            f32 dx = trigger->pos.x - script->pos.x;
            if (radius * radius > dz * dz + dy * dy + dx * dx)
                result->i = 1;
        }
    }
    return true;
}

// 0x03: "RIMTOUCHING": whether an actor of kind params[0] (1: any; else the
// class's character type, its low byte unless params[0] has bits in both its
// low byte and bits 16-23) touches the script params[1] (searched in the
// current script's group, then in the actor's zone). Original quirk: an actor
// in the script's trigger ends the search only while the RIM log is on, so
// later actors overwrite the result otherwise. The test pins record A and
// actor 0 near the reach edge so that the summation order matters.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100|0x40100100},ptr,ptr ret=bool seeds=1024 use=cmd use=obj
// PON_TEST: use=log use=level use=geom use=actors poke=0x4090014C:{0x41000000|0x41000000|0}
// PON_TEST: poke=0x40400004:{1|1|1|5|0x00010005|0x100|0x00010000|0x00020005}
// PON_TEST: poke=0x4040000C:{5|5|7|9} poke=0x40A00004:{0|0xEFFF|0x1000} poke=0x40A1006C:{0|0|0x40B00000}
// PON_TEST: poke=0x409A004C:0 poke=0x409A0054:0 poke=0x409A0058:0 poke=0x409A0070:{0|0x40D00000}
// PON_TEST: poke=0x40C10004:{0x20|0|0} poke=0x410000CC:0x3DCCCCCD poke=0x410000D0:0x3DCCCCCD
// PON_TEST: poke=0x410000D4:0x3E4CCCCD poke=0x410001AC:{0x3E7AD3E8|0x3F800000}
// PON_TEST: poke=0x409A005C:0x3F800000 poke=0x409A0060:0x3E4CCCCD poke=0x409A0064:{0x3EB33333|0x3EB33333|0x7FC00000}
// PON_TEST: poke=0x41000048:0x3F800000 poke=0x41000058:{0x3F800000|0x3F800000|0x7FC00000} poke=0x41000068:0x3F800000
PON_FUNC(0x00128990) bool RimRim_Touching(RimContext*, void* data, RimCommand* cmd, RimParam* result) {
    RimScript* self = (RimScript*)data;
    result->type = 0;
    result->i = 0;
    if (self == NULL || self->rim == NULL)
        return false;
    u32 kind = cmd->params[0].i;
    s32 handle = cmd->params[1].i;
    bool fullKind = false;
    if ((u8)kind != 0 && (kind & 0xFF0000) != 0)
        fullKind = true;
    for (RimActor* actor = (RimActor*)g_gamePointers->m_14C; actor != NULL; actor = actor->next) {
        RimActorClass* actorClass = actor->m_class;
        if (actorClass == NULL)
            continue;
        if (kind != 1) {
            u32 type = fullKind ? (u32)actorClass->charType : (actorClass->charType & 0xFF);
            if (type != kind)
                continue;
        }
        RimScript* script = NULL;
        RimGroup* group = (RimGroup*)g_currentRim->header->locals;
        if (group != NULL) {
            RimScript** scripts = (RimScript**)group->rims;
            for (s32 n = group->numRims; n > 0; n--) {
                RimScript* s = *scripts++;
                if (s->id == handle) {
                    script = s;
                    break;
                }
            }
        }
        if (script == NULL) {
            RimScriptZone* zone = (RimScriptZone*)actor->zone;
            RimScript* s = zone->scripts;
            for (s32 n = zone->numScripts; n > 0; n--, s++) {
                if (s->id == handle) {
                    script = s;
                    break;
                }
            }
            if (script == NULL)
                continue;
        }
        if (script->trigger != NULL) {
            result->i = (u8)Actor_Fn_0012A113(actor, script->trigger);
            if (Rim_LogEnabled() && result->i != 0) {
                RimLog_0012B5F2("RIMTOUCHING: %s\n", self);
                return true;
            }
        } else if (Rim_ActorReachesScript(actor, script)) {
            if (Rim_LogEnabled())
                RimLog_0012B5F2("RIMTOUCHING: %s\n", self);
            result->i = 1;
            return true;
        }
    }
    return true;
}

// 0x05: the level script's answer to (params[0], params[1], params[2]) (int
// result, 0 without a running script or callback; hypothesis: a query of the
// level's script code).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=cmd use=obj
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x409006A4:{0|0x00018760|0x00018760}
// PON_TEST: poke=0x40400004:int poke=0x4040000C:int poke=0x40400014:int stub=0x00018760:{0|1|0x100|2}
PON_FUNC(0x00128B97) bool RimRim_LevelQuery(RimContext*, void* data, RimCommand* cmd, RimParam* result) {
    RimScript* script = (RimScript*)data;
    result->type = 0;
    result->i = 0;
    if (script != NULL && script->rim != NULL) {
        RimParam* params = cmd->params;
        RimLevelQuery query = ((RimQueryPointers*)g_gamePointers)->levelQuery;
        if (query != NULL)
            result->i = query(params[0].i, params[1].i, params[2].i);
    }
    return true;
}

// 0x06: "ACTORTOUCHINGRIM": whether the actor params[0] touches the script
// params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=512 use=cmd use=log use=level use=geom use=actors
// PON_TEST: stub=0x00118B0A:{0|0x41000000|0x41010000} stub=0x00118D72:{0|0x409A0000|0x409B0000|0x409B007C}
// PON_TEST: poke=0x40400004:int poke=0x4040000C:int
PON_FUNC(0x00128BE5) bool RimRim_ActorTouching(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL)
        return false;
    RimScript* script = (RimScript*)Rim_FindRim(cmd->params[1].i, NULL);
    if (script == NULL)
        return false;
    if (script->trigger != NULL) {
        result->i = (u8)Actor_Fn_0012A113(actor, script->trigger);
        if (Rim_LogEnabled() && result->i != 0)
            RimLog_0012B5F2("ACTORTOUCHINGRIM: %s %s\n", actor->m_class->name, script);
    } else if (Rim_ActorReachesScript(actor, script)) {
        if (Rim_LogEnabled())
            RimLog_0012B5F2("ACTORTOUCHINGRIM: %s %s\n", actor->m_class->name, script);
        result->i = 1;
    }
    return true;
}

// 0x07: "PLAYERTOUCHINGRIM": whether the player touches the script whose handle
// is the script instance's (+0x1C).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=512 use=cmd use=log use=level use=geom use=actors
// PON_TEST: poke=0x40900144:{0|0x41000000|0x41010000|0x41000000} poke=0x4000011C:int
// PON_TEST: stub=0x00118D72:{0|0x409A0000|0x409B0000|0x409B007C}
PON_FUNC(0x00128D41) bool RimRim_PlayerTouching(RimContext* ctx, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* player = (RimActor*)g_gamePointers->playerActor;
    if (player == NULL)
        return false;
    RimScript* script = (RimScript*)Rim_FindRim(ctx->actorHandle, NULL);
    if (script == NULL)
        return false;
    if (script->trigger != NULL) {
        result->i = (u8)Actor_Fn_0012A113(player, script->trigger);
        if (Rim_LogEnabled() && result->i != 0)
            RimLog_0012B5F2("PLAYERTOUCHINGRIM: %s %s\n", player->m_class->name, script);
    } else if (Rim_ActorReachesScript(player, script)) {
        if (Rim_LogEnabled())
            RimLog_0012B5F2("PLAYERTOUCHINGRIM: %s %s\n", player->m_class->name, script);
        result->i = 1;
    }
    return true;
}

// 0x08: "RIMSKIPNEXTWAIT": the script skips its next wait (flag 0x08 set, 0x02
// cleared). The running script is not tested.
// PON_TEST: args=ptr,{0|0x40100100},ptr,ptr ret=bool use=cmd use=log poke=0x40100144:0x40C00000
// PON_TEST: poke=0x40C00004:int
PON_FUNC(0x00128E99) bool RimRim_SkipNextWait(RimContext*, void* data, RimCommand*, RimParam*) {
    RimScript* script = (RimScript*)data;
    if (script == NULL)
        return false;
    Rim_RunState(script->rim)->flags04 |= 8;
    Rim_RunState(script->rim)->flags04 &= ~2;
    if (Rim_LogEnabled())
        RimLog_0012B5F2("RIMSKIPNEXTWAIT in: %s\n", script);
    return true;
}

// 0x09: "RIMGETOWNERVALUE": the owner value of the script params[0]: its
// group's user value, or its zone's value (type 1).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd poke=0x40400004:int
// PON_TEST: stub=0x00118D72:{0|0x40500000|0x40500000} out=0x00118D72:1:0x40600000
// PON_TEST: poke=0x4050006C:{0|0x40510000} poke=0x40510050:int poke=0x406000DC:int
PON_FUNC(0x00128ED2) bool RimRim_GetOwnerValue(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 1;
    s32 handle = cmd->params[0].i;
    RimZone* zone = NULL;
    RimScript* script = (RimScript*)Rim_FindRim(handle, &zone);
    if (script == NULL) {
        result->i = 0;
        RimLog_0012B5F2("RIMGETOWNERVALUE: unable to find rim for handle %x\n", handle);
        return false;
    }
    if (script->group != NULL)
        result->i = script->group->userValue;
    else
        result->i = ((RimScriptZone*)zone)->ownerValue;
    return true;
}

// 0x0A: "RIMSETOWNERVALUE": set the owner value of the script params[0] to
// params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd poke=0x40400004:int poke=0x4040000C:int
// PON_TEST: stub=0x00118D72:{0|0x40500000|0x40500000} out=0x00118D72:1:0x40600000
// PON_TEST: poke=0x4050006C:{0|0x40510000}
PON_FUNC(0x00128F2F) bool RimRim_SetOwnerValue(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimZone* zone = NULL;
    s32 handle = cmd->params[0].i;
    RimScript* script = (RimScript*)Rim_FindRim(handle, &zone);
    if (script == NULL) {
        RimLog_0012B5F2("RIMSETOWNERVALUE: unable to find rim for handle %x\n", handle);
        return false;
    }
    s32 value = cmd->params[1].i;
    if (script->group != NULL)
        script->group->userValue = value;
    else
        ((RimScriptZone*)zone)->ownerValue = value;
    return true;
}

// 0x0B: "ACTORGROUPTOUCHINGRIM": whether an actor of the script instance's
// children (a group of actors) touches the script params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=512 use=cmd use=log use=level use=geom use=actors
// PON_TEST: stub=0x00118D72:{0|0x409A0000|0x409B0000|0x409B007C} poke=0x40400004:int
// PON_TEST: poke=0x40000114:{0|1|3|2} poke=0x40000124:0x40050000 poke=0x40050000:0x40060000
// PON_TEST: poke=0x40050004:0 poke=0x40050008:0x40060200 poke=0x4006001C:int poke=0x4006021C:int
// PON_TEST: stub=0x00118B0A:{0|0x41000000|0x41010000}
PON_FUNC(0x00128F84) bool RimRim_ActorGroupTouching(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    s32 handle = cmd->params[0].i;
    RimScript* script = (RimScript*)Rim_FindRim(handle, NULL);
    if (script == NULL) {
        RimLog_0012B5F2("ACTORGROUPTOUCHINGRIM: unable to find rim with handle %x\n", handle);
        return false;
    }
    s32 count = ctx->numChildren;
    if (count == 0) {
        RimLog_0012B5F2("ACTORGROUPTOUCHINGRIM: %s has no children, command used incorrectly \n", ctx);
        return false;
    }
    for (s32 i = 0; i < count; i++) {
        RimContext* child = (RimContext*)ctx->children[i];
        if (child == NULL)
            continue;
        RimActor* actor = Rim_FindActor(child->actorHandle, 0, 0);
        if (actor == NULL)
            continue;
        if (script->trigger != NULL) {
            result->i = (u8)Actor_Fn_0012A113(actor, script->trigger);
            if (result->i != 0) {
                if (Rim_LogEnabled())
                    RimLog_0012B5F2("ACTORGROUPTOUCHINGRIM: %s %s\n", actor->m_class->name, script);
                return true;
            }
        } else if (Rim_ActorReachesScript(actor, script)) {
            if (Rim_LogEnabled())
                RimLog_0012B5F2("ACTORGROUPTOUCHINGRIM: %s %s\n", actor->m_class->name, script);
            result->i = 1;
            return true;
        }
    }
    return true;
}

// Starts every global script (the run-time object's list) with this handle,
// as RIMSTART does.
// PON_FIXTURE glob: poke=0x0030F7B8:{0|1|2|3|-1} poke=0x0030F7BC:0x40E00000 use=runner
// PON_FIXTURE glob: poke=0x002EEC54:0x40900000 poke=0x40E00068:5 poke=0x40E00044:{0x40C10000|0}
// PON_FIXTURE glob: poke=0x40E000E4:6 poke=0x40E000C0:0x40C20000 poke=0x40E00160:5 poke=0x40E0013C:0x40C30000
// PON_FIXTURE glob: poke=0x40C10004:int poke=0x40C20004:int poke=0x40C30004:int
// PON_TEST: args={5|6|7} ret=void seeds=256 use=glob
PON_FUNC(0x00129137) void Rim_StartGlobalScripts(s32 handle) {
    RimScript* script = g_rimRunTimeScripts_0030F7B4.scripts;
    for (s32 i = 0; i < g_rimRunTimeScripts_0030F7B4.numScripts; i++, script++) {
        if (script->id == handle && script->rim != NULL) {
            Rim_RunState(script->rim)->flags04 &= ~0x10;
            Rim_RunState(script->rim)->flags04 &= ~0x04;
            if (!RimExecute_Start_0012BF73(g_gamePointers->rimExecute, script->rim))
                RimLog_0012B5F2("WARNING, didn't add %s, already active?\n", script);
        }
    }
}

// Stops the first active global script with this handle (always true).
// PON_TEST: args={5|6|7} ret=bool seeds=256 use=glob poke=0x40900410:0x40910000
PON_FUNC(0x00129198) bool Rim_StopGlobalScript(s32 handle) {
    RimScript* script = g_rimRunTimeScripts_0030F7B4.scripts;
    for (s32 i = 0; i < g_rimRunTimeScripts_0030F7B4.numScripts; i++, script++) {
        if (script->id == handle && script->rim != NULL && Rim_Runner()->IsActive(script->rim)) {
            Rim_RunState(script->rim)->flags04 |= 0x10;
            return true;
        }
    }
    return true;
}

// 0x0D: start the script params[0] for the camera actor (an actor script), or
// the global scripts with that handle when there is no camera actor slot.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int
// PON_TEST: poke=0x0030F7C0:{0|0x40600000} poke=0x40600000:{0|0x41000000}
PON_FUNC(0x001291EA) bool RimRim_StartActorRim(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 handle = cmd->params[0].i;
    if (g_cameraActor_0030F7C0 != NULL)
        g_rimRunTimeScripts_0030F7B4.AddActorRim_0012CC6A(handle, *g_cameraActor_0030F7C0, -1);
    else
        Rim_StartGlobalScripts(handle);
    return true;
}

// 0x0E: "IsRIMActive": whether the script params[0] is in the runner's active
// list (int result).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd poke=0x40400004:int
// PON_TEST: stub=0x00118D72:{0|0x40500000|0x40500000} poke=0x40500044:int
// PON_TEST: use=runner poke=0x002EEC54:0x40900000 poke=0x40900410:0x40910000
PON_FUNC(0x00129218) bool RimRim_IsActive(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    s32 handle = cmd->params[0].i;
    RimScript* script = (RimScript*)Rim_FindRim(handle, NULL);
    if (script == NULL) {
        RimLog_0012B5F2("IsRIMActive: unable to find rim with handle %x\n", handle);
        return false;
    }
    if (Rim_Runner()->IsActive(script->rim))
        result->i = 1;
    return true;
}

// 0x0F: stop the camera actor's script params[0], else the global script with
// that handle.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd poke=0x40400004:int
// PON_TEST: poke=0x0030F7C0:{0|0x40600000|0x40600000} poke=0x40600000:{0|0x41000000}
// PON_TEST: stub=0x0012CD6B:{0|1|0x100} stub=0x00129198:{0|1|0x100}
PON_FUNC(0x00129272) bool RimRim_StopActorRim(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 handle = cmd->params[0].i;
    if (g_cameraActor_0030F7C0 != NULL && *g_cameraActor_0030F7C0 != NULL &&
        g_rimRunTimeScripts_0030F7B4.RemoveActorRim_0012CD6B(handle, *g_cameraActor_0030F7C0))
        return true;
    return Rim_StopGlobalScript(handle);
}

// 0x11: "RIMPAUSE": stop and pause the script (params[0] == 0: the command's
// own object; else the loaded script with that handle in the zones).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=256 use=cmd use=obj use=log
// PON_TEST: use=level poke=0x40400004:{0|5|6|7|8|9|0}
PON_FUNC(0x001292A9) bool RimRim_Pause(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    s32 handle = cmd->params[0].i;
    RimScript* script = (RimScript*)data;
    if (handle == 0) {
        if (script == NULL || script->rim == NULL)
            return false;
    } else {
        script = Rim_FindLoadedScript(handle);
        if (script == NULL)
            return false;
    }
    Rim_RunState(script->rim)->flags04 |= 0x10;
    Rim_RunState(script->rim)->flags12 |= 2;
    if (Rim_LogEnabled())
        RimLog_0012B5F2("RIMPAUSE: %s\n", script);
    return true;
}

// ---- registration ------------------------------------------------------------------------
// vftable slot 5: registers the handler of every RIM command (ids 1-0x0F and
// 0x11) through the virtual SetFunction.
// PON_TEST: conv=thiscall ret=bool poke=0x4F000100:0x002A5C78
PON_FUNC(0x00129361) bool CGameRimExeRim::RegisterFunctions() {
    SetFunction(0x01, RimRim_Frame);
    SetFunction(0x02, RimRim_Start);
    SetFunction(0x03, RimRim_Touching);
    SetFunction(0x04, RimRim_Stop);
    SetFunction(0x05, RimRim_LevelQuery);
    SetFunction(0x06, RimRim_ActorTouching);
    SetFunction(0x07, RimRim_PlayerTouching);
    SetFunction(0x08, RimRim_SkipNextWait);
    SetFunction(0x09, RimRim_GetOwnerValue);
    SetFunction(0x0A, RimRim_SetOwnerValue);
    SetFunction(0x0B, RimRim_ActorGroupTouching);
    SetFunction(0x0C, RimRim_InTrigger);
    SetFunction(0x0D, RimRim_StartActorRim);
    SetFunction(0x0E, RimRim_IsActive);
    SetFunction(0x0F, RimRim_StopActorRim);
    SetFunction(0x11, RimRim_Pause);
    return true;
}
