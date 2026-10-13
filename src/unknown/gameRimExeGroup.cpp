// gameRimExeGroup.cpp - CGameRimExeGroup, the RIM script commands for object
// groups (0x00127CC8-0x001280C4).
//
// Bounds (observed): the CGameRimExeGlobal file ends with its RegisterFunctions
// at 0x00127CC7; this file's code runs from the constructor to
// CGameRimExeGroup::RegisterFunctions (0x00128034-0x001280C4, RTTI vftable slot
// 5), followed by the CGameRimExeLight constructor (0x001280C5). Its .rdata
// (the "GROUP" name and the messages, 0x002A59BC-0x002A5A9B) follows the
// CGameRimExeGroup vftable (0x002A59A4). No __FILE__ string; the file name is a
// hypothesis.
//
// Every handler is `bool (RimContext*, void* obj, RimCommand*, RimParam*
// result)`; here the second argument is the group the command applies to
// (RimGroup), NULL when the script names none.
#include "gameRimExeGroup.h"

#include "unknown/RimTrace.h"

// ---- externals -------------------------------------------------------------------------
// Externals declared in gameRimExeAI.h / gameRimExeBgObj.h (also referenced there).
PON_REF(0x0012B5F2, &RimLog_0012B5F2);
PON_REF(0x00118B0A, &Rim_FindActor);
PON_REF(0x000C089E, &BgObj_GetInfo_000C089E);
PON_REF(0x0012BF73, &RimExecute_Start_0012BF73);

inline bool Rim_LogEnabled() {
    return (g_currentRim->flags & 0x1000) != 0;
}

// ---- test fixtures ---------------------------------------------------------------------
// Handler arguments: script instance 0x40000100 (name "ctx"), group 0x40100100
// (or NULL, name "grp"), command 0x40200100 with its parameters at 0x40400000,
// result 0x40300100. The running script 0x40A00000 (log flag 0x1000 on/off) has
// the header 0x40A10000 ("abc") whose CRim 0x40A20000 is at frame 7.
// PON_FIXTURE cmd: poke=0x40200108:0x40400000
// PON_FIXTURE log: poke=0x40000100:0x00787463 poke=0x40100100:0x00707267
// PON_FIXTURE log: poke=0x0030F77C:0x40A00000 poke=0x40A00004:{0|0x1000|0xEFFF|0x1000}
// PON_FIXTURE log: poke=0x40A00024:0x40A10000 poke=0x40A10000:0x00636261 poke=0x40A10044:0x40A20000
// PON_FIXTURE log: poke=0x40A2000C:7
// "objs": up to three background objects (array 0x40500000) with collision
// flags; the render info (0x000C089E) or none.
// PON_FIXTURE objs: poke=0x40100138:{0|1|2|3|-1} poke=0x40100158:0x40500000
// PON_FIXTURE objs: poke=0x40500000:0x40510000 poke=0x40500004:0x40520000 poke=0x40500008:0x40530000
// PON_FIXTURE objs: poke=0x40510050:{0|0x1000|0xFFFFEFFF} poke=0x40520050:{0x1000|0} poke=0x40530050:int
// PON_FIXTURE objs: stub=0x000C089E:{0|0x40600000|0x40600000} poke=0x40600000:int

// ---- CGameRimExeGroup ------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00127CC8) CGameRimExeGroup::CGameRimExeGroup() : CRimExecuteClass("GROUP") {
    m_numFunctions = 0xB;
}

// ---- command handlers ------------------------------------------------------------------
// 0x01: hide the group (flag 2). When it was visible, the render info of its
// first object is marked (bit 3); the objects' own flags are not touched.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=log use=objs
// PON_TEST: poke=0x4010014C:{0|2|0xFFFFFFFD|0x10}
PON_FUNC(0x00127CE6) bool RimGroup_Hide(RimContext*, void* data, RimCommand*, RimParam*) {
    RimGroup* group = (RimGroup*)data;
    if (group == NULL)
        return false;
    if (!(group->flags & 2) && group->numBgObjects != 0) {
        RimTriggerLinkInfo* info = BgObj_GetInfo_000C089E(group->bgObjects[0]);
        if (info != NULL)
            info->m_flags02 |= 8;
    }
    group->flags |= 2;
    if (Rim_LogEnabled()) {
        RimHeader* header = g_currentRim->header;
        RimTrace("HIDEGROUP [%s]: %s, %d\n", group, header, header->rim->frame);
    }
    return true;
}

// 0x02: show the group again (clears flag 2; marks its first object's render
// info when it was hidden).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=log use=objs
// PON_TEST: poke=0x4010014C:{0|2|0xFFFFFFFD|0x12}
PON_FUNC(0x00127D48) bool RimGroup_Unhide(RimContext*, void* data, RimCommand*, RimParam*) {
    RimGroup* group = (RimGroup*)data;
    if (group == NULL)
        return false;
    if ((group->flags & 2) && group->numBgObjects != 0) {
        RimTriggerLinkInfo* info = BgObj_GetInfo_000C089E(group->bgObjects[0]);
        if (info != NULL)
            info->m_flags02 |= 8;
    }
    group->flags &= ~2;
    if (Rim_LogEnabled()) {
        RimHeader* header = g_currentRim->header;
        RimTrace("UNHIDEGROUP [%s]: %s, %d\n", group, header, header->rim->frame);
    }
    return true;
}

// 0x04: whether the group is visible (int result; false and 0 without a group).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool poke=0x4010014C:{0|2|0xFFFFFFFD|0x12}
PON_FUNC(0x00127DAA) bool RimGroup_IsVisible(RimContext*, void* data, RimCommand*, RimParam* result) {
    RimGroup* group = (RimGroup*)data;
    result->type = 0;
    if (group == NULL) {
        result->i = 0;
        return false;
    }
    result->i = (~(group->flags >> 1)) & 1;
    return true;
}

// 0x03: whether the group is hidden.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool poke=0x4010014C:{0|2|0xFFFFFFFD|0x12}
PON_FUNC(0x00127DD0) bool RimGroup_IsHidden(RimContext*, void* data, RimCommand*, RimParam* result) {
    RimGroup* group = (RimGroup*)data;
    result->type = 0;
    if (group == NULL) {
        result->i = 0;
        return false;
    }
    result->i = (group->flags >> 1) & 1;
    return true;
}

// 0x05: the group's user value (type 1). Without a group the result is 0 and
// the script instance is named in the log.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=log poke=0x40100150:int
PON_FUNC(0x00127DF4) bool RimGroup_GetUserValue(RimContext* ctx, void* data, RimCommand*, RimParam* result) {
    RimGroup* group = (RimGroup*)data;
    result->type = 1;
    if (group == NULL) {
        result->i = 0;
        if (Rim_LogEnabled())
            RimTrace("GROUPGETUSERVALUE: unable to find group: %s\n", ctx);
        return false;
    }
    result->i = group->userValue;
    return true;
}

// 0x06: set the group's user value to params[1].
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=log use=cmd poke=0x4040000C:int
PON_FUNC(0x00127E33) bool RimGroup_SetUserValue(RimContext* ctx, void* data, RimCommand* cmd, RimParam*) {
    RimGroup* group = (RimGroup*)data;
    if (group == NULL) {
        if (Rim_LogEnabled())
            RimTrace("GROUPSETUSERVALUE: unable to find group: %s\n", ctx);
        return false;
    }
    s32 value = cmd->params[1].i;
    if (Rim_LogEnabled())
        RimTrace("GROUPSETUSERVALUE: %s %d\n", group, value);
    group->userValue = value;
    return true;
}

// 0x07: collision of every object of the group on (params[1] != 0: flag 0x1000
// cleared) or off; objects that change get render info bit 4.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100|0x40100100},ptr,ptr ret=bool seeds=256 use=log use=objs
// PON_TEST: use=cmd poke=0x4040000C:{0|1|0x100}
PON_FUNC(0x00127E92) bool RimGroup_Collision(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimGroup* group = (RimGroup*)data;
    if (group == NULL)
        return false;
    bool on = cmd->params[1].i != 0;
    if (Rim_LogEnabled())
        RimTrace("GROUPCOL [%s]: %d\n", group, on);
    RimBgObject** objs = group->bgObjects;
    for (s32 i = 0; i < group->numBgObjects; i++) {
        RimBgObject* obj = *objs++;
        u32 flags = obj->flags;
        bool changed = false;
        if (on) {
            if (flags & 0x1000)
                changed = true;
            flags &= ~0x1000;
        } else {
            if (!(flags & 0x1000))
                changed = true;
            flags |= 0x1000;
        }
        obj->flags = flags;
        if (changed) {
            RimTriggerLinkInfo* info = BgObj_GetInfo_000C089E(obj);
            if (info != NULL)
                info->m_flags02 |= 0x10;
        }
    }
    return true;
}

// 0x08: make the group the actor params[0]'s group (actor +0x4D4).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=cmd poke=0x40400004:int
// PON_TEST: stub=0x00118B0A:{0|0x40700000}
PON_FUNC(0x00127F39) bool RimGroup_SetActorGroup(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimGroup* group = (RimGroup*)data;
    const char* message;
    if (group == NULL) {
        message = "did not find group";
    } else {
        RimGroupActor* actor = (RimGroupActor*)Rim_FindActor(cmd->params[0].i, 1, 0);
        if (actor != NULL) {
            actor->group = group;
            return true;
        }
        message = "did not find actor";
    }
    RimLog_0012B5F2(message);
    return false;
}

// 0x09: resume (params[1] != 0) or pause the group's scripts. Pausing sets
// "stopped" (0x10) and "paused" (+0x12 bit 1) of each running script, as
// RIMPAUSE does; resuming clears them (and 0x04) and hands the script to the
// RIM runner again.
// PON_FIXTURE rims: poke=0x4010013C:{0|1|2|3|-1} poke=0x40100160:0x40500000
// PON_FIXTURE rims: poke=0x40500000:0x40510000 poke=0x40500004:0x40520000 poke=0x40500008:0x40530000
// PON_FIXTURE rims: poke=0x40510044:{0|0x40610000} poke=0x40520044:{0x40620000|0} poke=0x40530044:0x40630000
// PON_FIXTURE rims: poke=0x40610004:int poke=0x40610010:int poke=0x40620004:int poke=0x40620010:int
// PON_FIXTURE rims: poke=0x002EEC54:0x40900000 poke=0x40900410:0x40910000
// PON_TEST: args=ptr,{0|0x40100100|0x40100100|0x40100100},ptr,ptr ret=bool seeds=256 use=rims
// PON_TEST: use=cmd poke=0x4010014C:{0|4|0xFFFFFFFB} poke=0x4040000C:{0|1|0x100}
PON_FUNC(0x00127F7C) bool RimGroup_SetScriptsRunning(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimGroup* group = (RimGroup*)data;
    if (group == NULL)
        return false;
    bool on = cmd->params[1].i != 0;
    if (on)
        group->flags &= ~4;
    else
        group->flags |= 4;
    RimHeader** rims = group->rims;
    for (s32 i = 0; i < group->numRims; i++) {
        RimHeader* header = *rims++;
        if (header->rim != NULL) {
            if (on) {
                Rim_RunState(header->rim)->flags04 &= ~0x10;
                Rim_RunState(header->rim)->flags04 &= ~0x04;
                Rim_RunState(header->rim)->flags12 &= ~0x02;
                RimExecute_Start_0012BF73(g_gamePointers->rimExecute, header->rim);
            } else {
                Rim_RunState(header->rim)->flags04 |= 0x10;
                Rim_RunState(header->rim)->flags12 |= 0x02;
            }
        }
    }
    return true;
}

// 0x0A: group flag 1 on (params[0] != 0) or off.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool use=cmd
// PON_TEST: poke=0x4010014C:{0|1|0xFFFFFFFE} poke=0x40400004:{0|1|0x100}
PON_FUNC(0x0012800F) bool RimGroup_SetFlag1(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimGroup* group = (RimGroup*)data;
    if (group == NULL)
        return false;
    if (cmd->params[0].i != 0)
        group->flags |= 1;
    else
        group->flags &= ~1;
    return true;
}

// ---- registration ------------------------------------------------------------------------
// vftable slot 5: registers the handler of every GROUP command (ids 1-0x0A)
// through the virtual SetFunction.
// PON_TEST: conv=thiscall ret=bool poke=0x4F000100:0x002A59A4
PON_FUNC(0x00128034) bool CGameRimExeGroup::RegisterFunctions() {
    SetFunction(0x01, RimGroup_Hide);
    SetFunction(0x02, RimGroup_Unhide);
    SetFunction(0x03, RimGroup_IsHidden);
    SetFunction(0x04, RimGroup_IsVisible);
    SetFunction(0x05, RimGroup_GetUserValue);
    SetFunction(0x06, RimGroup_SetUserValue);
    SetFunction(0x07, RimGroup_Collision);
    SetFunction(0x08, RimGroup_SetActorGroup);
    SetFunction(0x09, RimGroup_SetScriptsRunning);
    SetFunction(0x0A, RimGroup_SetFlag1);
    return true;
}
