// gameRimExeAI.cpp - CGameRimExeAI, the RIM script commands for actors
// (0x00118AEC-0x00121CA6).
//
// Bounds (observed): gameRimDialogLoader.cpp ends at 0x00118AEB; this file's
// .rdata starts with three float constants and the CGameRimExeAI vftable
// (0x002A0ED0-0x002A0EF7) and runs without another vftable or source path up
// to the same three constants before the CGameRimExeBgObj vftable
// (0x002A4C78); its code ends with CGameRimExeAI::RegisterFunctions
// (0x00120DCE-0x00121CA6), followed by the CGameRimExeBgObj constructor.
// The file name is a hypothesis (see gameRimExeAI.h).
//
// Layout: the constructor, lookup helpers (actors, markers, triggers, path
// nodes, scripts), then one handler per command (registered by
// RegisterFunctions, ids 1-0xFF), each `bool (RimContext*, void*, RimCommand*,
// RimParam* result)`.
#include "gameRimExeAI.h"

#include "Matrix/Shared/General/SX3Player.h"
#include "Matrix/Shared/RIM/gameRimDialogLoader.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"
#include <pon/crt.h>

// ---- externals -------------------------------------------------------------------------
PON_REF(0x0012B5F2, &RimLog_0012B5F2);
PON_REF(0x0012B661, &RimLogQuiet_0012B661);
PON_REF(0x0012B688, &RimLogFrame_0012B688);
PON_REF(0x0009BE11, &RimLockSet::SetLock_0009BE11);
PON_REF(0x0009BE69, &RimLockSet::RemoveLock_0009BE69);
PON_REF(0x00097BE4, &RimAIAgent::ClearActionQueue_00097BE4);
PON_REF(0x00097C7D, &RimAIAgent::CancelMovement_00097C7D);
PON_REF(0x0009A013, &RimAIAgent::Enqueue_0009A013);
PON_REF(0x0006FA41, &RimActorAI::Fn_0006FA41);
PON_REF(0x00070A4C, &RimActorAI::Fn_00070A4C);
PON_REF(0x000772C9, &RimActorAI::Fn_000772C9);
PON_REF(0x000AC5C3, &Actor_SetAction_000AC5C3);
PON_REF(0x000AC5DF, &Actor_SetPosition_000AC5DF);
PON_REF(0x000ACA6C, &Actor_SetHeading_000ACA6C);
PON_REF(0x000AF083, &RimActor::IsPlayer_000AF083);
PON_REF(0x00017DEF, &AngleWrap180_00017DEF);
PON_REF(0x0005544B, &Fn_0005544B);
PON_REF(0x00099FC7, &RimAIAgent::EnqueueMove_00099FC7);
PON_REF(0x0009C0B8, &RimAIMemory::Reset_0009C0B8);
PON_REF(0x0009BDE0, &RimLockSet::HasLock_0009BDE0);
PON_REF(0x0009A053, &RimAIAgent::EnqueuePatrol_0009A053);
PON_REF(0x00097945, &RimAIAgent::Fn_00097945);
PON_REF(0x000849BF, &RimBrainSub64::Fn_000849BF);
PON_REF(0x000849DF, &RimBrainSub64::Fn_000849DF);
PON_REF(0x00087D92, &RimActorBrain::Fn_00087D92);
PON_REF(0x00088A14, &RimActorBrain::Fn_00088A14);
PON_REF(0x000897FC, &RimActorBrain::Fn_000897FC);
PON_REF(0x000FCF5A, &RimActor468::Fn_000FCF5A);
PON_REF(0x00083AD0, &RimActorBrain::IsDead_00083AD0);
PON_REF(0x00092583, &RimActorBrain::Fn_00092583);
PON_REF(0x000B1ACD, &Actor_SpawnFromMarker_000B1ACD);
PON_REF(0x000B64FA, &Actor_Attach_000B64FA);
PON_REF(0x002EEC50, &g_spawning_002EEC50);
PON_REF(0x000C089E, &TriggerLink_Info_000C089E);
PON_REF(0x00019E36, &Vec3_Length_00019E36);
PON_REF(0x000FC8A2, &CollisionWorld_RemoveActor_000FC8A2);
PON_REF(0x000B1E81, &Level_Respawn_000B1E81);
PON_REF(0x0030F780, &g_nimRim_0030F780);
PON_REF(0x0006D51F, &RimActorAI::Unlink_0006D51F);
PON_REF(0x0006DC70, &RimActorAI::Link_0006DC70);
PON_REF(0x000917D4, &RimActorBrain::Fn_000917D4);
PON_REF(0x00083AE5, &RimActorBrain::Fn_00083AE5);
PON_REF(0x0008D745, &RimActorBrain::Fn_0008D745);
PON_REF(0x000629AD, &RimAIAgent::Fn_000629AD);
PON_REF(0x0009C2D5, &RimAIAgent::IsHostile_0009C2D5);
PON_REF(0x0009D177, &RimLockSet::NextAgent_0009D177);
PON_REF(0x0009C7CC, &RimAIAgent9C::Find_0009C7CC);
PON_REF(0x000834CB, &RimActorBrain::Fn_000834CB);
PON_REF(0x000889F9, &RimActorBrain::HeadTrack_000889F9);
PON_REF(0x0009CBA8, &RimLockSet::FindSquad_0009CBA8);
PON_REF(0x0009DFCF, &RimSquad::SetLeader_0009DFCF);
PON_REF(0x0009DFDC, &RimSquad::GetLeader_0009DFDC);
PON_REF(0x0009E4B0, &RimSquad::BeginEntranceManeuver_0009E4B0);
PON_REF(0x0009F399, &RimSquad::BeginManeuver_0009F399);
PON_REF(0x000AE1F8, &RimMarker::Assign_000AE1F8);
PON_REF(0x0009E3FC, &RimSquad::EndManeuver_0009E3FC);
PON_REF(0x0009EAF5, &RimSquad::Merge_0009EAF5);
PON_REF(0x0009DF3A, &RimSquad::Remove_0009DF3A);
PON_REF(0x0009E9E9, &RimSquad::Add_0009E9E9);
PON_REF(0x0009D393, &RimLockSet::GetOrCreateSquad_0009D393);
PON_REF(0x000978C6, &RimAIAgent::SetMode_000978C6);
PON_REF(0x0003A4A5, &PlayerFlags_Fn_0003A4A5);
PON_REF(0x000B5780, &Actor_Fn_000B5780);
PON_REF(0x000B4D13, &Actor_GetDetonator_000B4D13);
PON_REF(0x0003B4D0, &RimInventory::Remove_0003B4D0);
PON_REF(0x000ABDDA, &Actor_Fn_000ABDDA);
PON_REF(0x0001B49B, &CScriptObjects::GetInstance_0001B49B);
PON_REF(0x0001B300, &CScriptObjects::SetFloat_0001B300);
PON_REF(0x0001B32C, &CScriptObjects::GetFloat_0001B32C);
PON_REF(0x0001B1FF, &CScriptObjects::SaveActorPos_0001B1FF);
PON_REF(0x0001B26D, &CScriptObjects::RestoreActorPos_0001B26D);
PON_REF(0x0008016C, &RimActorAI::SetAction_0008016C);
PON_REF(0x00071332, &RimActorAI::StopAction_00071332);
PON_REF(0x0005DF94, &RimActorAI864::Fn_0005DF94);
PON_REF(0x0005E6D0, &RimActorAI864::Fn_0005E6D0);
PON_REF(0x0005E740, &RimActorAI864::Fn_0005E740);
PON_REF(0x00080A50, &RimActorAI::Fn_00080A50);
PON_REF(0x000BF8B8, &Critters_SpawnFlock_000BF8B8);
PON_REF(0x000C0062, &Critters_HasPromoted_000C0062);
PON_REF(0x000AC248, &Actor_PurgeInventory_000AC248);
PON_REF(0x000B4C89, &RimActor::SetHealth_000B4C89);
PON_REF(0x000AF0D4, &RimActor::ResetFocusStun_000AF0D4);
PON_REF(0x000B10D5, &RimActor::Fn_000B10D5);
PON_REF(0x000B3C83, &Actor_PlaySequence_000B3C83);
PON_REF(0x000B3D5A, &Actor_StopSequence_000B3D5A);
PON_REF(0x00022E10, &NP3_EnsureSoundEngine_00022E10);
PON_REF(0x00059611, &Vec3_IsZero_00059611);
PON_REF(0x000AA95C, &RimCameraC4::Fn_000AA95C);
PON_REF(0x000AAA40, &RimCameraC4::Fn_000AAA40);
PON_REF(0x000AB2F4, &RimCameraDC::Fn_000AB2F4);
PON_REF(0x000AB657, &RimCameraDC::Fn_000AB657);
PON_REF(0x002EEC5C, &g_viewport_002EEC5C);
PON_REF(0x0030F7C0, &g_cameraActor_0030F7C0);
PON_REF(0x0012D3C4, &Fn_0012D3C4);
PON_REF(0x000AFC62, &Actor_Fn_000AFC62);
PON_REF(0x000ACE20, &Actor_Fn_000ACE20);
PON_REF(0x0004B3BB, &RimViewportCamera::SetTarget_0004B3BB);
PON_REF(0x000F70E1, &Hud_FlashHealthMeter_000F70E1);
PON_REF(0x000F64E2, &Hud_AttachHealthMeter_000F64E2);
PON_REF(0x000F64A2, &Hud_DetachHealthMeter_000F64A2);
PON_REF(0x000615C2, &RimActorAI864::AddMoodLayer_000615C2);
PON_REF(0x0005FE0C, &RimActorAI864::RemoveMoodLayer_0005FE0C);
PON_REF(0x0005C9E2, &RimActorAI864::FindMoodLayer_0005C9E2);
PON_REF(0x000B3F36, &RimActor::SubtractHealth_000B3F36);
PON_REF(0x0003B089, &RimInventory::GetItem_0003B089);
PON_REF(0x0009DC69, &RimLockSet::ChangeFaction_0009DC69);
PON_REF(0x0009D13E, &Rim_ReportNoAI_0009D13E);
PON_REF(0x00017B23, &RimAIAgent::SetAttribute_00017B23);
PON_REF(0x00019817, &RimAIAgent::ClearAttribute_00019817);
PON_REF(0x0008DB0C, &RimActorBrain::HasLineOfSight_0008DB0C);
PON_REF(0x0008CBAB, &Physics_ActorImpulse_0008CBAB);
PON_REF(0x000C3740, &Physics_BGImpulse_000C3740);
PON_REF(0x00085879, &Actor_LOSBlocked_00085879);
PON_REF(0x0015ED61, &Actor_Fn_0015ED61);
PON_REF(0x0015EAAA, &Actor_Fn_0015EAAA);
PON_REF(0x00098E6A, &RimAIAgent::TetherToActor_00098E6A);
PON_REF(0x00098EE1, &RimAIAgent::TetherToTrigger_00098EE1);
PON_REF(0x00098C7F, &RimAIAgent::Fn_00098C7F);
PON_REF(0x00083571, &RimActorBrain::IsOnCeiling_00083571);
PON_REF(0x0008D271, &RimActorBrain::MeleeOn_0008D271);
PON_REF(0x0008790F, &RimActorBrain::MeleeOff_0008790F);
PON_REF(0x000BEBEE, &Critter_FollowBRPChain_000BEBEE);
PON_REF(0x000BEBC2, &Critter_SetTargetBRP_000BEBC2);
PON_REF(0x00049CFC, &Actor_EquipFromInventory_00049CFC);
PON_REF(0x000B58D2, &Actor_Fn_000B58D2);
PON_REF(0x000BEB9B, &Fn_000BEB9B);
PON_REF(0x00017DC0, &Vec3_DistanceSq_00017DC0);
PON_REF(0x000835F1, &RimActorBrain::IsHoldingWeapon_000835F1);
PON_REF(0x00087547, &RimActorBrain::FindWeapon_00087547);
PON_REF(0x00099AEB, &RimAIAgent::EnqueueAt_00099AEB);
PON_REF(0x0012A113, &Actor_Fn_0012A113);
PON_REF(0x000B4F02, &Actor_Fn_000B4F02);
PON_REF(0x000B59FB, &Actor_Fn_000B59FB);
PON_REF(0x00149747, &CDialogMan::GetInstance_00149747);
PON_REF(0x00149FF9, &CDialogMan::ShoutCustom_00149FF9);
PON_REF(0x00148FDE, &CDialogMan::StifleCustom_00148FDE);
PON_REF(0x0014A0B2, &CDialogMan::ShoutCustom2D_0014A0B2);
PON_REF(0x00149062, &CDialogMan::StifleCustom2D_00149062);
PON_REF(0x001490D8, &CDialogMan::IsShoutingCustom_001490D8);
PON_REF(0x00149182, &CDialogMan::IsShoutingCustom2D_00149182);
PON_REF(0x001486CB, &CDialogMan::ResetRepeatTimeoutGlobal_001486CB);
PON_REF(0x001488C6, &CDialogMan::ResetRepeatTimeout_001488C6);
PON_REF(0x000ABA35, &Actor_Next_000ABA35);
PON_REF(0x0004BDF5, &RandomRange_0004BDF5);
PON_REF(0x00055425, &Fn_00055425);
PON_REF(0x002EED30, &g_flags_002EED30);
PON_REF(0x002FBEA8, &g_nimLocks_002FBEA8);
PON_REF(0x002FBDB0, &g_actionNames_002FBDB0);
PON_REF(0x0027F6FF, &g_emptyString_0027F6FF);

extern RimFaction g_factions_002FBF9C[10];
PON_REF(0x002FBF9C, &g_factions_002FBF9C);

// ---- test fixtures ---------------------------------------------------------------------
// "gp": GamePointers at 0x40900000: actor lists 0x41000000 (two actors, two
// held objects) and 0x41010000 (two actors), player 0x41020000, level
// 0x40980000 with two markers at 0x40990000.
// PON_FIXTURE gp: poke=0x002EEC54:0x40900000 poke=0x4090014C:0x41000000 poke=0x40900150:{0x41010000|0x41010000|0}
// PON_FIXTURE gp: poke=0x40900144:0x41020000 poke=0x4090013C:0x40980000
// PON_FIXTURE gp: poke=0x41000494:{5|6} poke=0x41000498:{0|1|1|0x100} poke=0x41000080:0x41001000
// PON_FIXTURE gp: poke=0x4100041C:{0|0x41003000|0x41003000} poke=0x41000420:{0|0x41004000|0x41004000}
// PON_FIXTURE gp: poke=0x41001494:{7|8} poke=0x41001498:{0|1} poke=0x41001080:0
// PON_FIXTURE gp: poke=0x4100141C:0 poke=0x41001420:0
// PON_FIXTURE gp: poke=0x41003494:{9|10} poke=0x41004494:{10|11}
// PON_FIXTURE gp: poke=0x41010494:{12|13} poke=0x41010498:{0|1} poke=0x41010080:{0|0x41011000}
// PON_FIXTURE gp: poke=0x41011494:14 poke=0x41011498:{0|1} poke=0x41011080:0
// PON_FIXTURE gp: poke=0x40980060:{0|1|2} poke=0x409800B0:0x40990000
// PON_FIXTURE gp: poke=0x40990068:{0x5021|0x7021|0x5822|0x4121} poke=0x4099007C:{15|16}
// PON_FIXTURE gp: poke=0x409900FC:{0x5021|0x7021|0x2121} poke=0x40990110:{16|17}
//
// "zones": the level (0x40980000) with two zones at 0x40B00000: triggers
// (handles 5-7 / 8-9, a type 0xC stops the search), path nodes (handles
// 0x20-0x22 / 0x23) and scripts (handles 0x30-0x31 / 0x32); the current
// script 0x40A00000 with locals 0x40A20000 (triggers 1/3, scripts 0x40/0x41).
// PON_FIXTURE zones: poke=0x002EEC54:0x40900000 poke=0x4090013C:0x40980000
// PON_FIXTURE zones: poke=0x4098004C:{0|1|2|2} poke=0x4098009C:0x40B00000
// PON_FIXTURE zones: poke=0x40B00034:{0|2|3} poke=0x40B0006C:0x40B10000
// PON_FIXTURE zones: poke=0x40B10034:5 poke=0x40B10064:{0|0x000C0000} poke=0x40B100BC:6 poke=0x40B100EC:0
// PON_FIXTURE zones: poke=0x40B10144:7 poke=0x40B10174:{0|0x000C0000}
// PON_FIXTURE zones: poke=0x40B00124:2 poke=0x40B0015C:0x40B20000
// PON_FIXTURE zones: poke=0x40B20034:8 poke=0x40B20064:0 poke=0x40B200BC:9 poke=0x40B200EC:{0|0x000C0000}
// PON_FIXTURE zones: poke=0x40B00054:{0|1|2} poke=0x40B00084:0x40B30000
// PON_FIXTURE zones: poke=0x40B30020:0x20 poke=0x40B3005C:0x21 poke=0x40B00144:{1|0} poke=0x40B00174:0x40B40000
// PON_FIXTURE zones: poke=0x40B40020:0x23
// PON_FIXTURE zones: poke=0x40B0005C:{0|1|2} poke=0x40B00098:0x40B50000
// PON_FIXTURE zones: poke=0x40B50068:0x30 poke=0x40B500E4:0x31 poke=0x40B0014C:1 poke=0x40B00188:0x40B60000
// PON_FIXTURE zones: poke=0x40B60068:0x32
// PON_FIXTURE zones: poke=0x0030F77C:{0|0x40A00000|0x40A00000} poke=0x40A00024:{0|0x40A10000|0x40A10000}
// PON_FIXTURE zones: poke=0x40A1006C:{0|0x40A20000|0x40A20000}
// PON_FIXTURE zones: poke=0x40A20038:{0|0x00010000|0x00020000} poke=0x40A2003C:{0|1|2}
// PON_FIXTURE zones: poke=0x40A2005C:0x40A30000 poke=0x40A30000:0x40A40000 poke=0x40A30004:0x40A50000
// PON_FIXTURE zones: poke=0x40A40034:1 poke=0x40A50034:3
// PON_FIXTURE zones: poke=0x40A20060:0x40A60000 poke=0x40A60000:0x40A70000 poke=0x40A60004:0x40A80000
// PON_FIXTURE zones: poke=0x40A70068:0x40 poke=0x40A80068:0x41
//
// Handler arguments: script instance 0x40000100 (actor handle at +0x1C),
// object 0x40100100, command 0x40200100 with its parameters at 0x40400000,
// result 0x40300100.
// PON_FIXTURE cmd: poke=0x40200108:0x40400000
// "actor": Rim_FindActor finds nothing or the actor at 0x41000000: brain
// 0x41100000 -> agent 0x41200000, class 0x41300000, AI 0x41400000.
// PON_FIXTURE actor: use=cmd stub=0x00118B0A:{0|0x41000000|0x41000000|0x41000000}
// PON_FIXTURE actor: poke=0x4100016C:{0x41100000|0x41100000|0} poke=0x4110005C:{0x41200000|0x41200000|0}
// PON_FIXTURE actor: poke=0x41000144:0x41300000 poke=0x41000178:0x41400000 poke=0x4100014C:{3|77}
// PON_FIXTURE actor: poke=0x41300004:0x6F654E poke=0x41300048:0x41300004

// ---- CGameRimExeAI ---------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00118AEC) CGameRimExeAI::CGameRimExeAI() : CRimExecuteClass("AI") {
    m_numFunctions = 0x100;
}

// ---- lookups ---------------------------------------------------------------------------
// Finds an actor by its script handle in GamePointers' two actor lists. Without
// includeInactive only active actors count; with it, every actor counts and
// (searchHeld) the objects held by active actors of the first list too. A
// level marker "!P"/"!p" with the handle stands for the player's actor.
// PON_TEST: args={5|7|9|10|11|12|14|15|16|99},{0|1|1|0x100},{0|1|1} ret=ptr seeds=512 use=gp
PON_FUNC(0x00118B0A) RimActor* Rim_FindActor(s32 handle, u8 includeInactive, u8 searchHeld) {
    RimActor* actor = (RimActor*)g_gamePointers->m_14C;
    if (includeInactive) {
        for (; actor != NULL; actor = actor->next) {
            if (actor->handle == handle)
                return actor;
            if (searchHeld && actor->active) {
                if (actor->m_420 != NULL && actor->m_420->handle == handle)
                    return actor->m_420;
                if (actor->m_41C != NULL && actor->m_41C->handle == handle)
                    return actor->m_41C;
            }
        }
        for (actor = (RimActor*)g_gamePointers->m_150; actor != NULL; actor = actor->next) {
            if (actor->handle == handle)
                return actor;
        }
    } else {
        for (; actor != NULL; actor = actor->next) {
            if (actor->handle == handle && actor->active)
                return actor;
        }
        for (actor = (RimActor*)g_gamePointers->m_150; actor != NULL; actor = actor->next) {
            if (actor->handle == handle && actor->active)
                return actor;
        }
    }
    RimLevel* level = Rim_Level();
    RimMarker* marker = level->markers;
    for (s32 n = level->numMarkers; n > 0; n--, marker++) {
        if (marker->handle == handle && marker->name[0] == '!' &&
            (marker->name[1] == 'P' || marker->name[1] == 'p'))
            return (RimActor*)g_gamePointers->playerActor;
    }
    return NULL;
}

// PON_TEST: args={15|16|17|99} ret=ptr use=gp poke=0x409800B0:{0x40990000|0x40990000|0}
PON_FUNC(0x00118C29) RimMarker* Rim_FindMarker(s32 handle) {
    RimLevel* level = Rim_Level();
    RimMarker* marker = level->markers;
    for (s32 i = 0; i < level->numMarkers; i++, marker++) {
        if (marker != NULL && marker->handle == handle)
            return marker;
    }
    return NULL;
}

// Triggers of the running script first, then those of every zone (a zone's
// list ends at the first trigger of type 0xC); the zone is stored only for
// zone triggers.
// PON_TEST: args={1|3|5|6|7|8|9|42},{0|0x40C00000} ret=ptr seeds=256 use=zones
PON_FUNC(0x00118C5F) RimTrigger* Rim_FindTrigger(s32 handle, RimZone** zoneOut) {
    if (g_currentRim != NULL && g_currentRim->header != NULL && g_currentRim->header->locals != NULL) {
        RimLocals* locals = g_currentRim->header->locals;
        RimTrigger** triggers = locals->triggers;
        for (s32 n = locals->numTriggers; n > 0; n--) {
            RimTrigger* trigger = *triggers++;
            if (trigger->handle == handle)
                return trigger;
        }
    }
    RimLevel* level = Rim_Level();
    RimZone* zone = level->zones;
    for (s32 i = 0; i < level->numZones; i++, zone++) {
        RimTrigger* trigger = zone->triggers;
        for (s32 j = 0; j < zone->numTriggers && trigger->type != 0xC; j++, trigger++) {
            if (trigger->handle == handle) {
                if (zoneOut != NULL)
                    *zoneOut = zone;
                return trigger;
            }
        }
    }
    RimLog_0012B5F2("Unable to find trigger, by handle %x\n", handle);
    return NULL;
}

// PON_TEST: args={0x20|0x21|0x23|42},{0|0x40C00000} ret=ptr use=zones
PON_FUNC(0x00118D03) RimPathNode* Rim_FindPathNode(s32 handle, RimZone** zoneOut) {
    RimLevel* level = Rim_Level();
    RimZone* zone = level->zones;
    for (s32 i = 0; i < level->numZones; i++, zone++) {
        RimPathNode* node = zone->pathNodes;
        for (s32 j = 0; j < zone->numPathNodes; j++, node++) {
            if (node->handle == handle) {
                if (zoneOut != NULL)
                    *zoneOut = zone;
                return node;
            }
        }
    }
    RimLog_0012B5F2("Unable to find pathnode, by handle %x", handle);
    return NULL;
}

// PON_TEST: args={0x30|0x31|0x32|0x40|0x41|42},{0|0x40C00000} ret=ptr seeds=128 use=zones
PON_FUNC(0x00118D72) RimRimRef* Rim_FindRim(s32 handle, RimZone** zoneOut) {
    if (g_currentRim != NULL && g_currentRim->header != NULL && g_currentRim->header->locals != NULL) {
        RimLocals* locals = g_currentRim->header->locals;
        RimRimRef** rims = locals->rims;
        for (s32 n = locals->numRims; n > 0; n--) {
            RimRimRef* rim = *rims++;
            if (rim->handle == handle)
                return rim;
        }
    }
    RimLevel* level = Rim_Level();
    RimZone* zone = level->zones;
    for (s32 i = 0; i < level->numZones; i++, zone++) {
        RimRimRef* rim = zone->rims;
        for (s32 j = 0; j < zone->numRims; j++, rim++) {
            if (rim->handle == handle) {
                if (zoneOut != NULL)
                    *zoneOut = zone;
                return rim;
            }
        }
    }
    RimLog_0012B5F2("Unable to find rim, by handle %x", handle);
    return NULL;
}

// PON_FIXTURE trig: stub=0x00118C5F:{0|0x40A40000} poke=0x40A40038:float poke=0x40A4003C:float poke=0x40A40040:float
// PON_FIXTURE trig: poke=0x40A40048:float poke=0x40A4004C:float poke=0x40A40050:float
// PON_TEST: args=ptr,int,ptr ret=ptr use=trig
PON_FUNC(0x00118E10) Vec3 Rim_GetTriggerPos(s32 handle, RimZone** zone) {
    Vec3 pos;
    RimTrigger* trigger = Rim_FindTrigger(handle, zone);
    if (trigger != NULL) {
        pos.x = trigger->pos.x;
        pos.y = trigger->pos.y;
        pos.z = trigger->pos.z;
    } else {
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 0.0f;
    }
    return pos;
}

// PON_TEST: args=ptr,int,ptr ret=ptr use=trig
PON_FUNC(0x00118E53) Vec3 Rim_GetTriggerDir(s32 handle, RimZone** zone) {
    Vec3 dir;
    RimTrigger* trigger = Rim_FindTrigger(handle, zone);
    if (trigger != NULL) {
        dir.x = trigger->dir.x;
        dir.y = trigger->dir.y;
        dir.z = trigger->dir.z;
    } else {
        RimLog_0012B5F2("FindTriggerOrientation... bad trigger handle, could not find trigger. Using (1,0,0)");
        dir.x = 1.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    }
    return dir;
}

// Whether one of four AI values is 0 (5-7: only while AI flag 0x800 is set).
// PON_TEST: args=ptr,{0|1|2|3|4|5|6|7|8} ret=bool seeds=128 poke=0x40000278:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x41400260:{0|0x80000000|0x3F800000|0x7FC00000} poke=0x41400264:{0|0x3F800000|0x7FC00000}
// PON_TEST: poke=0x41400268:{0|0x80000000|0x3F800000|0x7FC00000} poke=0x4140026C:{0|0x3F800000|0xFFC00000}
// PON_TEST: poke=0x414005D4:{0|0x800|0xFFFFF7FF}
PON_FUNC(0x00119135) bool Rim_IsAIValueZero(RimActor* actor, s32 which) {
    RimActorAI* ai = actor->ai;
    if (ai == NULL)
        return false;
    f32 value;
    switch (which) {
    case 1:
        value = ai->m_260;
        break;
    case 2:
        value = ai->m_268;
        break;
    case 3:
        value = ai->m_26C;
        break;
    case 4:
        value = ai->m_264;
        break;
    case 5:
        if (!(ai->m_flags5D4 & 0x800))
            return false;
        value = ai->m_260;
        break;
    case 6:
        if (!(ai->m_flags5D4 & 0x800))
            return false;
        value = ai->m_268;
        break;
    case 7:
        if (!(ai->m_flags5D4 & 0x800))
            return false;
        value = ai->m_26C;
        break;
    default:
        return false;
    }
    return value == 0.0f;
}

// ---- command handlers ------------------------------------------------------------------
// 0x8C: focus of the actor given by handle (float; 0 when not found).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x410003D0:float
PON_FUNC(0x001191B0) bool RimAI_GetFocus(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 2;
    result->f = 0.0f;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor != NULL)
        result->f = actor->focus;
    return true;
}

// 0x8D: focus in percent of the maximum (float; 0 when not found).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x40400004:int
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000|0x41400000} poke=0x41400864:{0|0x41600000|0x41600000|0xFFFFFFF0}
// PON_TEST: poke=0x410003D0:float poke=0x410003D4:float
PON_FUNC(0x001191EA) bool RimAI_FocusPercent(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 2;
    result->f = 0.0f;
    s32 handle = cmd->params[0].i;
    RimActor* actor = Rim_FindActor(handle, 0, 0);
    if (actor != NULL && actor->ai != NULL && actor->ai->m_864 != NULL &&
        (u32)actor->ai->m_864 + 0x10 != 0) {
        f32 max = actor->focusMax;
        if (max <= 0.0f)
            RimLog_0012B5F2("Rim command FocusPercent: bad focusEnergyMax on actor %d\n", handle);
        else
            result->f = actor->focus / max * 100.0f;
    }
    return true;
}

// 0x01: the script actor's health (float); 100 and false when not found.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x410003C0:float
PON_FUNC(0x0011926C) bool RimAI_GetHealth(RimContext* ctx, void*, RimCommand*, RimParam* result) {
    result->type = 2;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor != NULL) {
        result->f = actor->health;
        return true;
    }
    result->f = 100.0f;
    return false;
}

// 0x02: queue animation action params[0] (AI command 0x1D, argument params[1]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:int poke=0x4040000C:int
PON_FUNC(0x001192AC) bool RimAI_PlayAnimAction(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    s32 action = cmd->params[0].i;
    RimLog_0012B5F2("RIM PlayAnimAction: %s (%i). Action ID %i \n", actor->m_class->name, actor->id, action);
    actor->brain->agent->Enqueue_0009A013(0x1D, action, cmd->params[1].i, 3);
    return true;
}

// Name of an animation action for the failure messages.
inline const char* Rim_ActionName(s32 action) {
    return g_actionNames_002FBDB0 != NULL ? g_actionNames_002FBDB0[action] : "Unknown";
}

// 0x2F: clear the script actor's AI queue and set animation action params[0]
// at once (flag: params[1] != 0); failure messages when no animation runs.
// PON_FIXTURE inst: poke=0x40400004:{1|2|5} poke=0x4040000C:{0|1|7} poke=0x41400250:{-1|0|3}
// PON_FIXTURE inst: poke=0x414006D4:{0|0|0x41500000} poke=0x002FBDB0:{0|0x41700000|0x0027F6FF}
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor use=inst
PON_FUNC(0x00119322) bool RimAI_PlayAnimActionInstant(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    actor->brain->agent->ClearActionQueue_00097BE4();
    actor->brain->agent->CancelMovement_00097C7D();
    actor->ai->Fn_000772C9(1);
    s32 action = cmd->params[0].i;
    RimLog_0012B5F2("RIM PlayAnimActionInstant: %s (%i), action ID: %i\n", actor->m_class->name, actor->id,
                    action);
    Actor_SetAction_000AC5C3(actor, action, cmd->params[1].i != 0);
    RimActorAI* ai = actor->ai;
    if (ai->m_animState == NULL) {
        if (ai->m_250 != -1)
            RimLogQuiet_0012B661(
                "Actor was in ragdoll when trying to set action %d (action name: %s) for actor %s (entityID %d)",
                cmd->params[0].i, Rim_ActionName(cmd->params[0].i), actor->m_class->name, actor->id);
        else
            RimLogQuiet_0012B661("Failed setting action %d (action name: %s) for actor %s (entityID %d)",
                                 cmd->params[0].i, Rim_ActionName(cmd->params[0].i), actor->m_class->name,
                                 actor->id);
    }
    return true;
}

// Same with the "" test of the action-name table (other inline version).
inline const char* Rim_ActionName2(s32 action) {
    return g_actionNames_002FBDB0 != NULL && (const char*)g_actionNames_002FBDB0 != g_emptyString_0027F6FF
               ? g_actionNames_002FBDB0[action]
               : "Unknown";
}

// 0x71: as 0x2F for the actor params[0] with action params[1] (flag false).
// Original quirk: the failure messages print params[0] (the handle) as the action.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor use=inst
PON_FUNC(0x00119449) bool RimAI_PlayAnimActionActorInstant(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL) {
        RimLog_0012B5F2("rim command PlayAnimActionActorInstant failed, because the targetactor was not found "
                        "(is he not spawned yet?");
        return false;
    }
    actor->brain->agent->ClearActionQueue_00097BE4();
    actor->brain->agent->CancelMovement_00097C7D();
    actor->ai->Fn_000772C9(1);
    s32 action = cmd->params[1].i;
    RimLog_0012B5F2("RIM PlayAnimACtionActorInstant: %s (%i), action ID: %i\n", actor->m_class->name, actor->id,
                    action);
    Actor_SetAction_000AC5C3(actor, action, false);
    RimActorAI* ai = actor->ai;
    if (ai->m_animState == NULL) {
        if (ai->m_250 != -1)
            RimLogQuiet_0012B661(
                "Actor was in ragdoll when trying to set action %d (action name: %s) for actor %s (entityID %d)",
                cmd->params[0].i, Rim_ActionName2(cmd->params[1].i), actor->m_class->name, actor->id);
        else
            RimLogQuiet_0012B661("Failed setting action %d (action name: %s) for actor %s (entityID %d)",
                                 cmd->params[0].i, Rim_ActionName2(cmd->params[1].i), actor->m_class->name,
                                 actor->id);
    }
    return true;
}

// 0x58: set the frame of the running animation action.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:int
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x414006D4:{0|0x41500000|0x41500000}
// PON_TEST: poke=0x0030F77C:0x40A00000 poke=0x40A00024:0x40A10000 poke=0x40A10000:0x00616263
PON_FUNC(0x00119585) bool RimAI_SetAnimActionFrame(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor != NULL && actor->ai != NULL && actor->ai->m_animState != NULL) {
        actor->ai->m_animState->m_54 = (f32)cmd->params[0].i;
        actor->ai->m_animState->m_58 = (f32)cmd->params[0].i;
        actor->ai->Fn_0006FA41();
        actor->ai->Fn_00070A4C();
        RimLog_0012B5F2("RIM SetAnimActionFrame: %s (%i) Frame %i\n", actor->m_class->name, actor->id,
                        cmd->params[0].i);
        return true;
    }
    RimLog_0012B5F2("Unable to set anim action frame %s\n", g_currentRim->header);
    return false;
}

// 0x16: queue animation action params[0] for params[1] frames (AI command 0x1E).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:int poke=0x4040000C:int
PON_FUNC(0x00119642) bool RimAI_PlayAnimActionFrames(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    actor->brain->agent->Enqueue_0009A013(0x1E, cmd->params[0].i, cmd->params[1].i, 3);
    RimLog_0012B5F2("RIM PlayAnimAction for X frames: %s (%i) \n", actor->m_class->name, actor->id,
                    cmd->params[1].i);
    return true;
}

// Lock 0xFF00 means 0xFFF00.
inline u32 Rim_LockArg(u32 lock) {
    return lock == 0xFF00 ? 0xFFF00 : lock;
}

// Character type filter of the "by character type" lock commands: 0 matches
// everything; a type with a non-zero low byte and bits 16-23 must match
// exactly, otherwise (or also) the low byte of the class's type is compared.
inline bool Rim_MatchCharType(RimActor* actor, s32 type, bool exact) {
    if (type == 0)
        return true;
    if (exact && actor->m_class->charType == type)
        return true;
    return (actor->m_class->charType & 0xFF) == type;
}

// "lists": two actors in GamePointers' first list (0x41000000 -> 0x41001000),
// each with brain / agent / class.
// PON_FIXTURE lists: use=cmd poke=0x002EEC54:0x40900000 poke=0x4090014C:{0|0x41000000|0x41000000}
// PON_FIXTURE lists: poke=0x40900424:0x40E00000 poke=0x41000080:0x41001000 poke=0x41001080:0
// PON_FIXTURE lists: poke=0x4100016C:{0x41100000|0x41100000|0} poke=0x4110005C:{0x41200000|0}
// PON_FIXTURE lists: poke=0x4100116C:0x41110000 poke=0x4111005C:{0x41210000|0x41210000|0}
// PON_FIXTURE lists: poke=0x41000144:0x41300000 poke=0x41001144:0x41310000
// PON_FIXTURE lists: poke=0x41300044:{0|5|0x00050005|0x00030105} poke=0x41310044:{5|0x105|0x00050005}
// PON_FIXTURE lists: poke=0x40400004:{0|5|0x105|0x00050005|0x00050000|0x00030105} poke=0x4040000C:{0xFF00|0x10|0}
// PON_FIXTURE lists: poke=0x40400014:int

// 0x03: set lock params[1] (breaks params[2]) on every actor of a character type.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=lists
PON_FUNC(0x001196B0) bool RimAI_SetLockByType(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 type = cmd->params[0].i;
    u32 breaks = cmd->params[2].i;
    u32 lock = Rim_LockArg(cmd->params[1].i);
    bool exact = (u8)type != 0 && (type & 0xFF0000) != 0;
    for (RimActor* actor = (RimActor*)g_gamePointers->m_14C; actor != NULL; actor = actor->next) {
        if (!Rim_MatchCharType(actor, type, exact))
            continue;
        if (actor->brain == NULL || actor->brain->agent == NULL)
            continue;
        RimLog_0012B5F2("RIM SetLock (by character type): %s (%i), Locks %x Breaks:%x \n", actor->m_class->name,
                        actor->id, lock, breaks);
        actor->brain->agent->SetLock_0009BE11(lock, breaks, g_gamePointers->rimExeAI);
    }
    return true;
}

// 0x17: set lock params[1] (breaks params[2]) on the script actor.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x002EEC54:0x40900000 poke=0x40900424:0x40E00000
// PON_TEST: poke=0x4040000C:{0xFF00|0x10|0} poke=0x40400014:int
PON_FUNC(0x00119777) bool RimAI_SetRIMLockActor(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    u32 breaks = cmd->params[2].i;
    u32 lock = Rim_LockArg(cmd->params[1].i);
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    RimLog_0012B5F2("RIM SetRIMLockActor: %s (%i), Lock:%x  Breaks:%x \n", actor->m_class->name, actor->id, lock,
                    breaks);
    actor->brain->agent->SetLock_0009BE11(lock, breaks, g_gamePointers->rimExeAI);
    return true;
}

// 0x28: set lock params[1] (breaks params[2]) on faction params[0] (0-9).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x002EEC54:0x40900000 poke=0x40900424:0x40E00000
// PON_TEST: poke=0x40400004:{-1|0|3|9|10|0x80000000} poke=0x4040000C:{0xFF00|0x10|0} poke=0x40400014:int
PON_FUNC(0x00119801) bool RimAI_SetRIMLockFaction(RimContext*, void*, RimCommand* cmd, RimParam*) {
    u32 breaks = cmd->params[2].i;
    u32 lock = Rim_LockArg(cmd->params[1].i);
    s32 faction = cmd->params[0].i;
    if (faction >= 10 || faction < 0)
        return false;
    RimLog_0012B5F2("RIM SetRIMLock Faction: Faction #%i, Lock:%x  Breaks:%x \n", faction, lock, breaks);
    g_factions_002FBF9C[faction].SetLock_0009BE11(lock, breaks, g_gamePointers->rimExeAI);
    return true;
}

// 0x04: remove lock params[1] from every actor of a character type.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=lists
PON_FUNC(0x00119864) bool RimAI_BreakLockByType(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 type = cmd->params[0].i;
    u32 lock = Rim_LockArg(cmd->params[1].i);
    bool exact = (u8)type != 0 && (type & 0xFF0000) != 0;
    for (RimActor* actor = (RimActor*)g_gamePointers->m_14C; actor != NULL; actor = actor->next) {
        if (!Rim_MatchCharType(actor, type, exact))
            continue;
        if (actor->brain == NULL || actor->brain->agent == NULL)
            continue;
        RimLog_0012B5F2("RIM Break Lock(by character type): %s (%i), Lock:%x \n", actor->m_class->name, actor->id,
                        lock);
        actor->brain->agent->RemoveLock_0009BE69(lock, g_gamePointers->rimExeAI, 0, 0);
    }
    return true;
}

// 0x18: remove lock params[1] from the script actor.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x002EEC54:0x40900000 poke=0x40900424:0x40E00000
// PON_TEST: poke=0x4040000C:{0xFF00|0x10|0}
PON_FUNC(0x00119928) bool RimAI_BreakLockActor(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    u32 lock = Rim_LockArg(cmd->params[1].i);
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    RimLog_0012B5F2("RIM BreakLock Actor: %s (%i), Lock:%x \n", actor->m_class->name, actor->id, lock);
    actor->brain->agent->RemoveLock_0009BE69(lock, g_gamePointers->rimExeAI, 0, 0);
    return true;
}

// 0x29: remove lock params[1] from faction params[0] (0-9).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x002EEC54:0x40900000 poke=0x40900424:0x40E00000
// PON_TEST: poke=0x40400004:{-1|0|3|9|10|0x80000000} poke=0x4040000C:{0xFF00|0x10|0}
PON_FUNC(0x001199AE) bool RimAI_BreakLockFaction(RimContext*, void*, RimCommand* cmd, RimParam*) {
    u32 lock = Rim_LockArg(cmd->params[1].i);
    s32 faction = cmd->params[0].i;
    if (faction >= 10 || faction < 0)
        return false;
    RimLog_0012B5F2("RIM SetRIMLock Faction: Faction #%i, Lock:%x \n", faction, lock);
    g_factions_002FBF9C[faction].RemoveLock_0009BE69(lock, g_gamePointers->rimExeAI, 0, 0);
    return true;
}

// 0x05: whether the script actor reached its destination (int; the flag is
// cleared when read).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x4000011C:int
// PON_TEST: poke=0x414005D4:{0|0x200|0xFFFFFDFF} poke=0x41200240:{0|1|0xFFFFFFFF|2}
PON_FUNC(0x00119A0E) bool RimAI_AtDestination(RimContext* ctx, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    s32 handle = ctx->actorHandle;
    RimActor* actor = Rim_FindActor(handle, 0, 0);
    if (actor == NULL) {
        RimLogFrame_0012B688("%s could not be found, handle %x", ctx, handle);
        result->i = 0;
        return false;
    }
    if (actor->ai->m_flags5D4 & 0x200)
        RimLogFrame_0012B688("%s, handle %x, is dead, you shouldn't be doing AtDestination checks on dead guys", ctx,
                             handle);
    if (actor->brain == NULL || actor->brain->agent == NULL) {
        result->i = 0;
        return false;
    }
    RimAIAgent* agent = actor->brain->agent;
    result->i = agent->m_flags240 & 1;
    if (result->i != 0) {
        agent->m_flags240 &= ~1u;
        RimLog_0012B5F2("RIM ATDESTINATION: %s\n", actor->m_class->m_48);
    }
    return true;
}

// ---- teleport ----------------------------------------------------------------------------
// Puts the actor on a trigger: position (an inactive actor is only placed), then
// for an active actor the trigger's orientation as heading, the position history
// and AI state; the actor's zone becomes the trigger's zone (when it has one).
// The third argument is not used.
// PON_FIXTURE tele: out=0x00118E10:0@0:float out=0x00118E10:0@4:float out=0x00118E10:0@8:float
// PON_FIXTURE tele: out=0x00118E10:2:{0|0x40C00000} out=0x00118E53:0@0:float out=0x00118E53:0@4:float
// PON_FIXTURE tele: out=0x00118E53:0@8:float out=0x00118E53:2:{0|0x40C10000}
// PON_FIXTURE tele: poke=0x40000598:{0|1|1|0x100} poke=0x40000278:{0x41400000|0x41400000|0}
// PON_FIXTURE tele: poke=0x40000244:0x41300000 poke=0x41300048:0x41300004 poke=0x41300004:0x6F654E
// PON_FIXTURE tele: poke=0x414002E8:float poke=0x400001F4:float
// PON_TEST: args=ptr,int,int ret=void seeds=128 use=tele execute=0x00113018,0x00112C99,0x00017DEF,0x00110A90
PON_FUNC(0x00118EA9) void Rim_Teleport(RimActor* actor, s32 trigger, s32) {
    RimZone* zone = NULL;
    Vec3 pos = Rim_GetTriggerPos(trigger, &zone);
    if (actor->active) {
        actor->ai->Fn_00070A4C();
        Actor_SetPosition_000AC5DF(actor, &pos, 1, 1, 1);
        actor->ai->Fn_0006FA41();
        actor->ai->m_6AC = -1.0f;
    } else {
        Actor_SetPosition_000AC5DF(actor, &pos, 1, 0, 1);
        actor->pos.x = pos.x;
        actor->m_matrix.m[12] = pos.x;
        actor->pos.y = pos.y;
        actor->m_matrix.m[13] = pos.y;
        actor->pos.z = pos.z;
        actor->m_matrix.m[14] = pos.z;
    }
    if (actor->active) {
        Vec3 dir = Rim_GetTriggerDir(trigger, &zone);
        Vec3* back = &actor->ai->m_340;
        back->x = 0.0f - dir.x;
        back->y = 0.0f - dir.y;
        back->z = 0.0f - dir.z;
        f32 angle = (f32)AngleWrap180_00017DEF((f32)(-dir.XZ().HeadingDegrees() - (x87)90.0f));
        Actor_SetHeading_000ACA6C(actor, angle, 1, 1);
        RimLog_0012B5F2("%s has been teleported, and has angle %.1f\n", actor->m_class->name,
                        (double)actor->m_matrix.YawDegrees());
        actor->m_108 = actor->pos;
        actor->m_0D8 = actor->pos;
        actor->m_0F0.x = actor->pos.x;
        actor->m_0F0.y = actor->pos.y;
        actor->m_0F0.z = actor->pos.z;
        actor->ai->Fn_0006FA41();
        Vec3* v = &actor->ai->m_208;
        v->x = 0.0f;
        v->y = 0.0f;
        v->z = 0.0f;
        RimActorAI* ai = actor->ai;
        if (ai != NULL) {
            actor->m_0F0.y = ai->m_2E8 + actor->m_0F0.y + 1.1f;
            actor->m_0FC = actor->m_0F0;
        }
        if (actor->IsPlayer_000AF083())
            Fn_0005544B();
        RimLog_0012B5F2("RIM Teleport: %s, %.0f %.0f %.0f,  angle: %f \n", actor->m_class->m_48, (double)pos.x,
                        (double)pos.y, (double)pos.z, (double)angle);
    }
    if (zone != NULL)
        actor->zone = zone;
}

// ---- movement and turning --------------------------------------------------------------
// "move": the script actor (fixture "actor") and trigger positions /
// orientations written by the Rim_GetTriggerPos / Rim_GetTriggerDir stubs.
// PON_FIXTURE move: use=actor poke=0x41200240:int poke=0x4040000C:int
// PON_FIXTURE move: out=0x00118E10:0@0:float out=0x00118E10:0@4:float out=0x00118E10:0@8:float
// PON_FIXTURE move: out=0x00118E53:0@0:float out=0x00118E53:0@4:float out=0x00118E53:0@8:float
// PON_FIXTURE move: poke=0x0030F77C:0x40A00000 poke=0x40A00004:{0|0x1000|0xEFFF|0xFFFF}

// 0x06: walk to trigger params[1] (AI move 4); logged when the script's flag 0x1000 is set.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=move
PON_FUNC(0x00119AAE) bool RimAI_MoveToTriggerPos(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    actor->brain->agent->m_flags240 &= ~1u;
    Vec3 pos = Rim_GetTriggerPos(cmd->params[1].i, NULL);
    actor->brain->agent->EnqueueMove_00099FC7(4, 0, pos, 0, 3);
    if (g_currentRim->flags & 0x1000)
        RimLog_0012B5F2("RIM MOVETOTRIGGERPOS: %s, %.0f %.0f %.0f\n", actor->m_class->m_48, (double)pos.x,
                        (double)pos.y, (double)pos.z);
    return true;
}

// 0x5B: as 0x06 with mode 8 (exact).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=move
PON_FUNC(0x00119B87) bool RimAI_MoveToTriggerPosExact(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    actor->brain->agent->m_flags240 &= ~1u;
    Vec3 pos = Rim_GetTriggerPos(cmd->params[1].i, NULL);
    actor->brain->agent->EnqueueMove_00099FC7(4, 8, pos, 0, 3);
    if (g_currentRim->flags & 0x1000)
        RimLog_0012B5F2("RIM MOVETOTRIGGERPOS(Exact): %s, %.0f %.0f %.0f\n", actor->m_class->m_48, (double)pos.x,
                        (double)pos.y, (double)pos.z);
    return true;
}

// 0x1B: walk to trigger params[1], then face 1000 units along its orientation.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=move
PON_FUNC(0x00119C61) bool RimAI_MoveToTriggerAndAlign(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    actor->brain->agent->m_flags240 &= ~1u;
    s32 trigger = cmd->params[1].i;
    Vec3 pos = Rim_GetTriggerPos(trigger, NULL);
    actor->brain->agent->EnqueueMove_00099FC7(4, 0, pos, 0, 3);
    Vec3 dir = Rim_GetTriggerDir(trigger, NULL);
    Vec3 face;
    face.x = dir.x * 1000.0f + pos.x;
    face.y = dir.y * 1000.0f + pos.y;
    face.z = dir.z * 1000.0f + pos.z;
    actor->brain->agent->EnqueueMove_00099FC7(0xA, 0, face, 0, 3);
    RimLog_0012B5F2("RIM MOVETOTRIGGERANDALIGN: %s (#%i), %.0f %.0f %.0f Face: %.0f %.0f %.0f\n",
                    actor->m_class->m_48, actor->id, (double)pos.x, (double)pos.y, (double)pos.z, (double)dir.x,
                    (double)dir.y, (double)dir.z);
    return true;
}

// MSVC's float-to-int conversion helper (__ftol2): the low 32 bits of the
// 64-bit truncation.
inline s32 Rim_Ftol(x87 value) {
    return (s32)(s64)value;
}

// 0x25: turn (AI command 9) to the heading of trigger params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=move execute=0x00113018,0x00112C99
PON_FUNC(0x00119DAE) bool RimAI_AlignToTrigger(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    Vec3 dir = Rim_GetTriggerDir(cmd->params[1].i, NULL);
    f32 heading = (f32)dir.XZ().HeadingDegrees();
    actor->brain->agent->Enqueue_0009A013(9, Rim_Ftol(heading), 0, 3);
    RimLog_0012B5F2("RIM ALIGNTOTRIGGER: %s (#%i), %.0f \n", actor->m_class->m_48, actor->id, (double)heading);
    return true;
}

// 0x19: turn to face trigger params[1] (AI move 0xA).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=move
PON_FUNC(0x00119E53) bool RimAI_TurnToTriggerPos(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    Vec3 pos = Rim_GetTriggerPos(cmd->params[1].i, NULL);
    actor->brain->agent->EnqueueMove_00099FC7(0xA, 0, pos, 0, 3);
    RimLog_0012B5F2("RIM TURNTOTRIGGERPOS: %s (#%i), %.0f %.0f %.0f\n", actor->m_class->m_48, actor->id,
                    (double)pos.x, (double)pos.y, (double)pos.z);
    return true;
}

// "two": Rim_FindActor returns the script actor and then the actor params[1]
// (both from the "actor" fixture or a second actor at 0x41800000).
// PON_FIXTURE two: use=cmd stub=0x00118B0A:{0|0x41000000|0x41000000|0x41800000}
// PON_FIXTURE two: poke=0x4100016C:{0x41100000|0x41100000|0} poke=0x4110005C:{0x41200000|0x41200000|0}
// PON_FIXTURE two: poke=0x41000144:0x41300000 poke=0x41000178:0x41400000 poke=0x4100014C:{3|77}
// PON_FIXTURE two: poke=0x41300004:0x6F654E poke=0x41300048:0x41300004
// PON_FIXTURE two: poke=0x4180016C:{0x41900000|0x41900000|0} poke=0x4190005C:{0x41A00000|0x41A00000|0}
// PON_FIXTURE two: poke=0x41800144:0x41B00000 poke=0x4180014C:{4|78} poke=0x41B00004:0x6E697254 poke=0x41B00048:0x41B00004
// PON_FIXTURE two: poke=0x410000CC:float poke=0x410000D0:float poke=0x410000D4:float
// PON_FIXTURE two: poke=0x418000CC:float poke=0x418000D0:float poke=0x418000D4:float
// PON_FIXTURE two: poke=0x40400004:int poke=0x4040000C:int poke=0x41200240:int

// 0x27: turn to face actor params[1] (AI command 0xC with its number).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=two
PON_FUNC(0x00119F18) bool RimAI_TurnToFaceActor(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    RimActor* target = Rim_FindActor(cmd->params[1].i, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL || target == NULL ||
        target->brain == NULL || target->brain->agent == NULL)
        return false;
    actor->brain->agent->Enqueue_0009A013(0xC, target->id, 0, 3);
    RimLog_0012B5F2("RIM TURNTOFaceActor: %s (#%i), %s, %i\n", actor->m_class->m_48, actor->id, target->m_class->m_48,
                    target->id);
    return true;
}

// Heading (degrees) an actor gets to look along `dir`: -heading(dir.xz) - 90, wrapped.
inline x87 Rim_HeadingFromDir(const Vec3* dir) {
    return AngleWrap180_00017DEF((f32)(-dir->XZ().HeadingDegrees() - (x87)90.0f));
}

// 0x31: clear the AI queue and turn at once to face actor params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=two execute=0x00113018,0x00112C99,0x00017DEF
PON_FUNC(0x00119FB1) bool RimAI_TurnToFaceActorInstant(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    RimActor* target = Rim_FindActor(cmd->params[1].i, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL || target == NULL ||
        target->brain == NULL || target->brain->agent == NULL)
        return false;
    actor->brain->agent->ClearActionQueue_00097BE4();
    actor->brain->agent->CancelMovement_00097C7D();
    Vec3 d;
    d.x = target->pos.x - actor->pos.x;
    d.y = target->pos.y - actor->pos.y;
    d.z = target->pos.z - actor->pos.z;
    Actor_SetHeading_000ACA6C(actor, (f32)Rim_HeadingFromDir(&d), 1, 1);
    RimLog_0012B5F2("RIM TURNTOFaceActorInstant: %s (#%i), %s, %i\n", actor->m_class->m_48, actor->id,
                    target->m_class->m_48, target->id);
    return true;
}

// 0x30: clear the AI queue and turn at once to the orientation of trigger params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=move execute=0x00113018,0x00112C99,0x00017DEF
PON_FUNC(0x0011A0D4) bool RimAI_AlignToTriggerInstant(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    actor->brain->agent->ClearActionQueue_00097BE4();
    actor->brain->agent->CancelMovement_00097C7D();
    Vec3 dir = Rim_GetTriggerDir(cmd->params[1].i, NULL);
    x87 heading = Rim_HeadingFromDir(&dir);
    f32 angle = (f32)heading;
    RimLog_0012B5F2("RIM ALIGNTOTRIGGER_Instant: %s(#%i), %.0f \n", actor->m_class->m_48, actor->id,
                    (double)heading);
    Actor_SetHeading_000ACA6C(actor, angle, 1, 1);
    return true;
}

// 0x1E: turn by params[1] degrees (float; AI command 0xB with the truncated value).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:float
PON_FUNC(0x0011A1A0) bool RimAI_TurnXDegrees(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    f32 degrees = cmd->params[1].f;
    actor->brain->agent->Enqueue_0009A013(0xB, (s32)degrees, 0, 3);
    RimLog_0012B5F2("RIM TURNXDEGREES: %s, %.0f \n", actor->m_class->m_48, (double)degrees);
    return true;
}

// 0x1A: turn to heading params[1] (AI command 9).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int
PON_FUNC(0x0011A216) bool RimAI_TurnToRotation(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    s32 heading = cmd->params[1].i;
    actor->brain->agent->Enqueue_0009A013(9, heading, 0, 3);
    RimLog_0012B5F2("RIM TURNTOROTATION: %s, %d \n", actor->m_class->m_48, heading);
    return true;
}

// 0x32: clear the AI queue and set heading params[1] + 90 at once.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int
PON_FUNC(0x0011A27A) bool RimAI_TurnToOrientationInstant(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    f32 heading = (f32)cmd->params[1].i;
    actor->brain->agent->ClearActionQueue_00097BE4();
    actor->brain->agent->CancelMovement_00097C7D();
    heading = heading + 90.0f;
    RimLog_0012B5F2("RIM TurnToOrientation_Instant: %s, %f \n", actor->m_class->m_48, (double)heading);
    Actor_SetHeading_000ACA6C(actor, heading, 1, 1);
    return true;
}

// 0x07: walk to the position of actor params[0] (AI move 7 with its number).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=two
PON_FUNC(0x0011A319) bool RimAI_MoveToActorPosition(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    RimActor* target = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL || target == NULL) {
        RimLog_0012B5F2("MoveToActorPosition: Failed to find actor.\n");
        return false;
    }
    actor->brain->agent->m_flags240 &= ~1u;
    s32 targetId = target->id;
    Vec3 pos = target->pos;
    RimLog_0012B5F2("RIM MoveToActorPosition: %s (%i) To %s (%i) \n", actor->m_class->name, actor->id,
                    target->m_class->name, targetId);
    actor->brain->agent->EnqueueMove_00099FC7(7, targetId, pos, 0, 3);
    return true;
}

// 0x08: target actor params[0] (AI command 1 with its number).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=two
PON_FUNC(0x0011A414) bool RimAI_SetTarget(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    RimActor* target = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (target == NULL)
        return false;
    RimLog_0012B5F2("RIM SetTarget: %s (%i) targeting: %s (%i) \n", actor->m_class->name, actor->id,
                    target->m_class->name, target->id);
    actor->brain->agent->Enqueue_0009A013(1, target->id, 0, 3);
    return true;
}

// 0x1D: clear the target (AI command 1 with -1).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor
PON_FUNC(0x0011A4A9) bool RimAI_ClearTarget(RimContext* ctx, void*, RimCommand*, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    RimLog_0012B5F2("RIM ClearTarget: %s (%i) \n", actor->m_class->name, actor->id);
    actor->brain->agent->Enqueue_0009A013(1, -1, 0, 3);
    return true;
}

// 0x26: reset the AI's memory.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor
PON_FUNC(0x0011A50E) bool RimAI_ResetAIMemory(RimContext* ctx, void*, RimCommand*, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    RimLog_0012B5F2("RIM Reset AI Memory: %s (%i) \n", actor->m_class->name, actor->id);
    actor->brain->agent->memory.Reset_0009C0B8();
    return true;
}

// ---- NIM mode ------------------------------------------------------------------------------
// Turns NIM mode on or off (called from other files, 0x00042E91 and 0x00126FE0).
// On: lock 0xFFFFF on the lock set 0x002FBEA8 and every actor is stopped and
// set to an idle action; off: the lock is removed (with checkLock only if it is
// held) and every actor is released. Without game pointers or a player actor it
// returns false; it still clears GamePointers::nimMode through the (possibly
// NULL) pointer, as the original does.
// PON_FIXTURE nim: poke=0x002EEC54:{0x40900000|0x40900000|0x40900000|0} poke=0x40900144:{0x41000000|0x41000000|0}
// PON_FIXTURE nim: poke=0x40900424:0x40E00000 poke=0x0030F77C:{0|0x40A00000} poke=0x40A00024:0x40A10000
// PON_FIXTURE nim: poke=0x40A10000:0x00616263 poke=0x002EF594:0x40800000 poke=0x40800314:{4|4|0}
// PON_FIXTURE nim: stub=0x000ABA35:{0|0x41000000|0x41800000} stub=0x0009BDE0:{0|1|0x100}
// PON_FIXTURE nim: poke=0x4100016C:{0x41100000|0x41100000|0} poke=0x4110005C:{0x41200000|0x41200000|0}
// PON_FIXTURE nim: poke=0x41000178:0x41400000 poke=0x41000144:0x41300000 poke=0x4130002C:{0x5F|0x5E}
// PON_FIXTURE nim: poke=0x4180016C:{0x41900000|0} poke=0x4190005C:{0x41A00000|0} poke=0x41800178:0x41C00000
// PON_FIXTURE nim: poke=0x41800144:0x41B00000 poke=0x41B0002C:{0x5F|0x5E} poke=0x41000468:0x41D00000
// PON_FIXTURE nim: poke=0x41800468:0x41E00000 poke=0x41000088:int poke=0x41800088:int poke=0x002EED30:int
// The harness counts four argument words for Actor_Next (its cleanup is delayed);
// the last three are register saves.
// PON_TEST: args={0|1|0x100},{0|1|0x200} ret=bool seeds=256 use=nim
// PON_TEST: argmask=0x000ABA35:1:0 argmask=0x000ABA35:2:0 argmask=0x000ABA35:3:0
PON_FUNC(0x0011A571) bool Rim_SetNIMMode(u8 on, u8 checkLock) {
    GamePointers* gp = g_gamePointers;
    if (gp == NULL || gp->playerActor == NULL) {
        __asm__("" : "+r"(gp));   // MSVC stores through the pointer it just found NULL; keep the store
        gp->nimMode = 0;
        return false;
    }
    RimActor* actor = Actor_Next_000ABA35(NULL);
    if (on) {
        g_flags_002EED30 &= ~0x20u;
        if (g_currentRim != NULL)
            RimLog_0012B5F2("Turning NIM mode ***ON*** (Current Rim: %s)\n", g_currentRim->header);
        else
            RimLog_0012B5F2("Turning NIM mode ***");
        g_gamePointers->nimMode = 1;
        ((RimActor*)g_gamePointers->playerActor)->brain->m_flagsB0 |= 0x8000;
        g_nimLocks_002FBEA8.SetLock_0009BE11(0xFFFFF, 0, g_gamePointers->rimExeAI);
        for (; actor != NULL; actor = Actor_Next_000ABA35(actor)) {
            if (actor->brain != NULL) {
                actor->brain->agent->m_flags240 &= ~1u;
                actor->brain->Fn_00087D92(NULL, 1);
                actor->brain->m_64.Fn_000849BF();
                actor->brain->Fn_00088A14(5, 0, 0);
                if (actor->brain->agent != NULL) {
                    actor->brain->agent->ClearActionQueue_00097BE4();
                    actor->brain->agent->CancelMovement_00097C7D();
                }
            }
            actor->ai->Fn_000772C9(0);
            actor->ai->m_6AC = -1.0f;
            s32 action;
            if (g_debugSettings->m_314 == 4)
                action = actor->m_class->type == 0x5F ? 0x30C2 : 0x2B7D;
            else
                action = 1;
            Actor_SetAction_000AC5C3(actor, action, false);
        }
    } else {
        if (g_currentRim != NULL)
            RimLog_0012B5F2("Turning NIM mode ***OFF*** (Current Rim: %s)\n", g_currentRim->header);
        else
            RimLog_0012B5F2("Turning NIM mode ***OFF***");
        g_gamePointers->nimMode = 0;
        ((RimActor*)g_gamePointers->playerActor)->brain->m_flagsB0 &= ~0x8000u;
        if (!checkLock || g_nimLocks_002FBEA8.HasLock_0009BDE0(0xFFFFF, 0, g_gamePointers->rimExeAI))
            g_nimLocks_002FBEA8.RemoveLock_0009BE69(0xFFFFF, g_gamePointers->rimExeAI, 0, 0);
        for (; actor != NULL; actor = Actor_Next_000ABA35(actor)) {
            RimActor468* obj = actor->m_468;
            actor->m_flags88 &= ~0x21u;
            obj->Fn_000FCF5A();
            if (actor->brain != NULL) {
                actor->brain->agent->m_flags240 &= ~1u;
                actor->brain->m_64.Fn_000849DF();
            }
        }
        Fn_00055425();
    }
    return true;
}

// ---- hiding and the AI queue -----------------------------------------------------------
// 0x1C: prepare the script actor for a script: stop hiding, reset the AI and
// set action params[1] (-1: 1). Original quirk: when the actor is not found it
// still goes on with the NULL actor.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:{-1|0|5}
// PON_TEST: poke=0x414005D4:{0|0x80|0x80080|0xFFFFFFFF} poke=0x00000278:0x41400000
PON_FUNC(0x0011A7C0) bool RimAI_PrepareForRim(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor != NULL && actor->brain != NULL && actor->brain->agent != NULL) {
        RimLog_0012B5F2("RIM Prepare For Rim: %s (%i) \n", actor->m_class->name, actor->id);
        actor->brain->agent->m_flags240 &= ~1u;
        actor->brain->Fn_00087D92(NULL, 1);
        actor->ai->m_flags5D4 &= ~0x80000u;
        if (actor->ai->m_flags5D4 & 0x80)
            actor->brain->Fn_000897FC();
        actor->brain->agent->Fn_00097945(0, 0, 0);
    }
    __asm__("" : "+r"(actor));   // MSVC goes on with a NULL actor; keep the accesses
    s32 action = cmd->params[1].i;
    actor->ai->Fn_000772C9(0);
    actor->ai->m_6AC = -1.0f;
    Actor_SetAction_000AC5C3(actor, action == -1 ? 1 : action, false);
    return true;
}

// 0x23: make the script actor leave its hiding place.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x414005D4:{0|0x80|0xFFFFFF7F}
PON_FUNC(0x0011A8AC) bool RimAI_ForceHideExit(RimContext* ctx, void*, RimCommand*, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL)
        return false;
    if (actor->brain != NULL && actor->brain->agent != NULL) {
        if (actor->ai->m_flags5D4 & 0x80) {
            RimLog_0012B5F2("RIM Force Hide Exit: %s (%i) \n", actor->m_class->name, actor->id);
            actor->ai->Fn_000772C9(0);
            actor->ai->m_6AC = -1.0f;
            Actor_SetAction_000AC5C3(actor, 1, false);
            actor->brain->Fn_000897FC();
        } else {
            RimLog_0012B5F2("RIM Force hide exit: %s (%i) (Character wasn't hiding)\n", actor->m_class->name,
                            actor->id);
        }
    }
    return true;
}

// 0xD7: set the hide node time limits (params[0], params[1]); while hiding a
// new hide time is drawn at once.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:{-1|5|300} poke=0x4040000C:{-1|7|900}
// PON_TEST: poke=0x41000178:{0x41400000|0x41400000|0} poke=0x414005D4:{0|0x80|0xFFFFFF7F}
PON_FUNC(0x0011A95A) bool RimAI_OverrideHideNodeTime(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->ai == NULL || actor->brain->agent == NULL)
        return false;
    s32 min = cmd->params[0].i;
    s32 max = cmd->params[1].i;
    RimLog_0012B5F2("Overriding Hide nodetime for %s (%i) to Min: %i Max: %i\n", actor->m_class->name, actor->id,
                    min, max);
    actor->brain->hideMin = min;
    actor->brain->hideMax = max;
    if (actor->ai->m_flags5D4 & 0x80) {
        s32 hi = actor->brain->hideMax;
        if (hi == -1)
            hi = 0x4E2;
        s32 lo = actor->brain->hideMin;
        if (lo == -1)
            lo = 0x276;
        actor->brain->agent->hideTime = (f32)RandomRange_0004BDF5(lo, hi);
    }
    return true;
}

// 0x24: queue AI command params[1] with argument params[2].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int poke=0x40400014:int
PON_FUNC(0x0011AA3E) bool RimAI_EnqueueCommand(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    s32 type = cmd->params[1].i;
    s32 arg = cmd->params[2].i;
    RimLog_0012B5F2("RIM Enqueue COmmand: %s (%i)Arg1:%i Arg2: %i \n", actor->m_class->name, actor->id, type, arg);
    actor->brain->agent->Enqueue_0009A013(type, arg, 0, 3);
    return true;
}

// 0x33: as 0x24 for the patrol loop.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int poke=0x40400014:int
PON_FUNC(0x0011AAB3) bool RimAI_EnqueuePatrolCommand(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    s32 type = cmd->params[1].i;
    s32 arg = cmd->params[2].i;
    RimLog_0012B5F2("RIM Enqueue Command, patrol loop: %s (%i)Arg1:%i Arg2: %i \n", actor->m_class->name,
                    actor->id, type, arg);
    actor->brain->agent->EnqueuePatrol_0009A053(type, arg, 0, 3);
    return true;
}

// 0x34: cancel the AI's current action.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor
PON_FUNC(0x0011AB28) bool RimAI_ClearCurrentAction(RimContext* ctx, void*, RimCommand*, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    RimLog_0012B5F2("RIM Clear Currently Processing AI Action: %s (%i) \n", actor->m_class->name, actor->id);
    actor->brain->agent->CancelMovement_00097C7D();
    return true;
}

// 0x35: clear the AI's queue. Returns false in every case (original).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor
PON_FUNC(0x0011AB85) bool RimAI_ClearQueue(RimContext* ctx, void*, RimCommand*, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor != NULL && actor->brain != NULL && actor->brain->agent != NULL) {
        RimLog_0012B5F2("RIM ClearQueue: %s (%i) \n", actor->m_class->name, actor->id);
        actor->brain->agent->ClearActionQueue_00097BE4();
    }
    return false;
}

// 0x09: fire on the target (AI command 0 with params[0]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:int
PON_FUNC(0x0011ABDE) bool RimAI_FireOnTarget(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    RimLog_0012B5F2("RIM Fire on Target: %s (%i) \n", actor->m_class->name, actor->id);
    actor->brain->agent->Enqueue_0009A013(0, cmd->params[0].i, 0, 3);
    return true;
}

// 0x0A: go to the nearest hiding place (AI command 0xD).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41200240:int
PON_FUNC(0x0011AC4A) bool RimAI_GoToNearestHide(RimContext* ctx, void*, RimCommand*, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    actor->brain->agent->m_flags240 &= ~1u;
    RimLog_0012B5F2("RIM Go To Nearest Hide: %s (%i) \n", actor->m_class->name, actor->id);
    actor->brain->agent->Enqueue_0009A013(0xD, 0, 0, 3);
    return true;
}

// ---- counting actors -------------------------------------------------------------------
// "count": GamePointers 0x40900000 with the player 0x41020000 and two actors in
// the first list (classes with character types), brains and agents.
// PON_FIXTURE count: use=cmd poke=0x002EEC54:0x40900000 poke=0x40900144:{0x41020000|0x41020000|0}
// PON_FIXTURE count: poke=0x4090014C:{0|0x41000000|0x41000000} poke=0x41000080:0x41001000 poke=0x41001080:0
// PON_FIXTURE count: poke=0x41000144:0x41300000 poke=0x41001144:0x41310000
// PON_FIXTURE count: poke=0x41300044:{0|5|0x00050005|0x00030105} poke=0x41310044:{5|0x105|0x00050005}
// PON_FIXTURE count: poke=0x40400004:{0|5|0x105|0x00050005|0x00050000|0x00030105}
// PON_FIXTURE count: poke=0x4100016C:0x41100000 poke=0x4110005C:0x41200000 poke=0x4100116C:0x41110000
// PON_FIXTURE count: poke=0x4111005C:0x41210000 poke=0x411001B4:{0|0x41020000} poke=0x411101B4:{0x41020000|1}
// PON_FIXTURE count: poke=0x41200008:{0|0x20|0xFFFFFFDF} poke=0x41210008:{0x20|0} poke=0x4120033C:{0|1|0x100}
// PON_FIXTURE count: poke=0x4121033C:{1|0}
// PON_FIXTURE count: poke=0x410200CC:float poke=0x410200D0:float poke=0x410200D4:float
// PON_FIXTURE count: poke=0x410000CC:float poke=0x410000D0:float poke=0x410000D4:float
// PON_FIXTURE count: poke=0x410010CC:float poke=0x410010D0:float poke=0x410010D4:float

// 0x0B: number of actors of a character type (0: all) within params[1] units
// of the player (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=count poke=0x4040000C:{0|100|300|2000|-500}
PON_FUNC(0x0011ACB8) bool RimAI_CountNearPlayer(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->i = 0;
    result->type = 1;
    s32 type = cmd->params[0].i;
    f32 radius = (f32)cmd->params[1].i;
    f32 radiusSq = radius * radius;
    bool exact = (u8)type != 0 && (type & 0xFF0000) != 0;
    RimActor* player = (RimActor*)g_gamePointers->playerActor;
    f32 px = player->pos.x;
    f32 py = player->pos.y;
    f32 pz = player->pos.z;
    for (RimActor* actor = (RimActor*)g_gamePointers->m_14C; actor != NULL; actor = actor->next) {
        if (!Rim_MatchCharType(actor, type, exact))
            continue;
        f32 dz = pz - actor->pos.z;
        f32 dy = py - actor->pos.y;
        f32 dx = px - actor->pos.x;
        if (radiusSq > dz * dz + dy * dy + dx * dx)
            result->i++;
    }
    return true;
}

// 0x0C: number of actors of a character type in state params[1] (int):
// 0 has a target (brain +0x1B4), 2 within 1300 units (XZ) of the player,
// 3 targets the player within 200, 4 within 200, 5 targets the player between
// 200 and 1300, 6 agent +0x33C, 7 agent flag 0x20, 9 alive; 1, 8: none.
// Nothing is counted without a player actor.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=count poke=0x4040000C:{0|1|2|3|4|5|6|7|8|9|10|-1}
// PON_TEST: execute=0x00113376 stub=0x00083AD0:{0|1|0x100}
PON_FUNC(0x0011AD94) bool RimAI_CountInState(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->i = 0;
    result->type = 1;
    s32 type = cmd->params[0].i;
    s32 state = cmd->params[1].i;
    bool exact = (u8)type != 0 && (type & 0xFF0000) != 0;
    RimActor* player = (RimActor*)g_gamePointers->playerActor;
    if (player == NULL)
        return true;
    for (RimActor* actor = (RimActor*)g_gamePointers->m_14C; actor != NULL; actor = actor->next) {
        if (!Rim_MatchCharType(actor, type, exact))
            continue;
        RimActorBrain* brain = actor->brain;
        switch (state) {
        case 0:
            if (brain->m_1B4 != NULL)
                result->i++;
            break;
        case 2:
            if (Vec3_DistanceSqXZ(&player->pos, &actor->pos) < 1690000.0f)
                result->i++;
            break;
        case 3:
            if (brain->m_1B4 == player && Vec3_DistanceSqXZ(&player->pos, &actor->pos) < 40000.0f)
                result->i++;
            break;
        case 4:
            if (Vec3_DistanceSqXZ(&player->pos, &actor->pos) < 40000.0f)
                result->i++;
            break;
        case 5:
            if (brain->m_1B4 == player && Vec3_DistanceSqXZ(&player->pos, &actor->pos) > 40000.0f &&
                Vec3_DistanceSqXZ(&player->pos, &actor->pos) < 1690000.0f)
                result->i++;
            break;
        case 6:
            if (brain->agent->m_33C)
                result->i++;
            break;
        case 7:
            if (brain->agent->m_flags08 & 0x20)
                result->i++;
            break;
        case 9:
            if (!brain->IsDead_00083AD0())
                result->i++;
            break;
        }
    }
    return true;
}

// 0x0D: sum of the health (truncated) of the actors of a character type (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=count poke=0x410003C0:float poke=0x410013C0:float
PON_FUNC(0x0011AF19) bool RimAI_SumHealth(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->i = 0;
    result->type = 1;
    s32 type = cmd->params[0].i;
    bool exact = (u8)type != 0 && (type & 0xFF0000) != 0;
    for (RimActor* actor = (RimActor*)g_gamePointers->m_14C; actor != NULL; actor = actor->next) {
        if (Rim_MatchCharType(actor, type, exact))
            result->i += (s32)actor->health;
    }
    return true;
}

// 0x0E: whether an actor of a character type holds an object of type
// params[1] (held objects with flag 4 do not count) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=count poke=0x4040000C:{3|4|7}
// PON_TEST: poke=0x41000420:{0|0x41003000} poke=0x4100041C:{0|0x41004000} poke=0x41001420:{0|0x41003000}
// PON_TEST: poke=0x4100141C:0 poke=0x41003088:{0|4|0xFFFFFFFB} poke=0x41004088:{0|4} poke=0x41003148:{3|4}
// PON_TEST: poke=0x41004148:{4|7}
PON_FUNC(0x0011AF92) bool RimAI_HasHeldType(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    s32 type = cmd->params[0].i;
    s32 heldType = cmd->params[1].i;
    bool exact = (u8)type != 0 && (type & 0xFF0000) != 0;
    for (RimActor* actor = (RimActor*)g_gamePointers->m_14C; actor != NULL; actor = actor->next) {
        if (!Rim_MatchCharType(actor, type, exact))
            continue;
        RimActor* held = actor->m_420;
        if (held != NULL && !(held->m_flags88 & 4) && held->type == heldType) {
            result->i = 1;
            break;
        }
        held = actor->m_41C;
        if (held != NULL && !(held->m_flags88 & 4) && held->type == heldType) {
            result->i = 1;
            break;
        }
    }
    return true;
}

// ---- spawning and actor flags ----------------------------------------------------------
// 0x0F: spawn the actor of the marker with the script's handle (or of the
// marker passed as the second argument) and the parts of the unnamed markers
// after it (numbered from the actor's handle + 1). A marker already spawned
// clears flags 0x21 of its actor instead.
// PON_FIXTURE spawn: use=cmd poke=0x002EEC54:0x40900000 poke=0x4090013C:0x40980000 poke=0x409806AC:0
// PON_FIXTURE spawn: stub=0x00118C29:{0|0x40990094|0x40990094|0x40990094} poke=0x40990094:0
// PON_FIXTURE spawn: poke=0x409800B0:{0x40990000|0x40990000|0x40990094} poke=0x40980060:{1|2|3|4|5}
// PON_FIXTURE spawn: poke=0x409900E8:{0|4|0xFFFFFFFB} poke=0x409900F8:{0|0x4000} poke=0x409900FC:{0|0x41|0x41}
// PON_FIXTURE spawn: poke=0x40990190:{0|0x42} poke=0x40990224:0 poke=0x409902B8:0x43
// PON_FIXTURE spawn: stub=0x000B1ACD:{0|0x41000000|0x41000000|0x41800000} poke=0x41000178:{0|0x41400000|0x41400000}
// PON_FIXTURE spawn: poke=0x41000494:{5|9} poke=0x41000498:{0|1} poke=0x4100016C:0x41100000
// PON_FIXTURE spawn: poke=0x0030F77C:0x40A00000 poke=0x40A00024:0x40A10000 poke=0x40A10000:0x00616263
// PON_FIXTURE spawn: poke=0x002EEC50:{0|1|0x55} stub=0x00118B0A:{0|0x41800000}
// PON_TEST: args=ptr,{0|0x40990094},ptr,ptr ret=bool seeds=256 use=spawn poke=0x40900144:{0|1}
// PON_TEST: poke=0x409006AC:{0|1}
PON_FUNC(0x0011B040) bool RimAI_Spawn(RimContext* ctx, void* obj, RimCommand*, RimParam*) {
    RimMarker* marker = Rim_FindMarker(ctx->actorHandle);
    if (marker == NULL) {
        marker = (RimMarker*)obj;
        if (marker == NULL)
            return true;
    }
    if (marker->m_flags54 & 4) {
        RimActor* spawned = Rim_FindActor(marker->handle, 0, 0);
        if (spawned != NULL)
            spawned->m_flags88 &= ~0x21u;
        return true;
    }
    u8 wasSpawning = g_spawning_002EEC50;
    g_spawning_002EEC50 = 1;
    if (marker->name[0] != 0) {
        RimLog_0012B5F2("RIMSPAWN: (%s) %s\n", marker->name, g_currentRim->header);
        RimActor* actor = Actor_SpawnFromMarker_000B1ACD(marker, 1);
        if (actor != NULL) {
            if (g_gamePointers->nimMode != 0)
                actor->brain->Fn_00088A14(5, 0, 0);
            marker->m_flags54 |= 4;
            RimLevel* level = Rim_Level();
            RimMarker* markers = level->markers;
            u32 index = (u32)((u8*)marker - (u8*)markers) / sizeof(RimMarker);
            RimMarker* part = &markers[index + 1];
            s32 handle = actor->handle + 1;
            for (s32 i = index + 1; i < Rim_Level()->numMarkers; i++, part++) {
                if (part->name[0] != 0)
                    break;
                if (actor->ai != NULL) {
                    RimActor* spawned = Actor_SpawnFromMarker_000B1ACD(part, 1);
                    spawned->handle = handle++;
                    Actor_Attach_000B64FA(actor, spawned, 1);
                }
            }
            if (actor->active && (marker->m_flags64 & 0x4000))
                Actor_SetAction_000AC5C3(actor, 0x4048, false);
        }
    }
    g_spawning_002EEC50 = wasSpawning;
    return true;
}

// 0x10: set the script actor's motion level to params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:int
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x41400864:0x41600000
PON_FUNC(0x0011B1AA) bool RimAI_SetMotionLevel(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL)
        return false;
    actor->brain->motionLevel = cmd->params[0].i;
    if (actor->ai != NULL)
        actor->ai->m_864->motionLevel = (u8)cmd->params[0].i;
    RimLog_0012B5F2("RIM Set Motion Level: %s (%i) to %i \n", actor->m_class->name, actor->id,
                    actor->brain->motionLevel);
    return true;
}

// 0x11: set (params[1] != 0) or clear flag 4 of every actor of a character type.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=lists poke=0x4040000C:{0|1|0x100}
// PON_TEST: poke=0x41000088:int poke=0x41001088:int
PON_FUNC(0x0011B228) bool RimAI_SetFlag4ByType(RimContext*, void*, RimCommand* cmd, RimParam*) {
    bool on = cmd->params[1].i != 0;
    s32 type = cmd->params[0].i;
    bool exact = (u8)type != 0 && (type & 0xFF0000) != 0;
    for (RimActor* actor = (RimActor*)g_gamePointers->m_14C; actor != NULL; actor = actor->next) {
        if (!Rim_MatchCharType(actor, type, exact))
            continue;
        if (on)
            actor->m_flags88 |= 4;
        else
            actor->m_flags88 &= ~4u;
    }
    return true;
}

// 0x36: brain call 0x00092583(0x20) for every actor of a character type.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=lists
PON_FUNC(0x0011B2A3) bool RimAI_Brain20ByType(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 type = cmd->params[0].i;
    bool exact = (u8)type != 0 && (type & 0xFF0000) != 0;
    for (RimActor* actor = (RimActor*)g_gamePointers->m_14C; actor != NULL; actor = actor->next) {
        if (Rim_MatchCharType(actor, type, exact))
            actor->brain->Fn_00092583(0x20);
    }
    return true;
}

// 0x13: set (params[1] != 0) or clear flag 4 of the script actor (inactive ones too).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:{0|1|0x100} poke=0x41000088:int
PON_FUNC(0x0011B316) bool RimAI_SetFlag4(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 1, 0);
    if (actor != NULL) {
        if (cmd->params[1].i != 0)
            actor->m_flags88 |= 4;
        else
            actor->m_flags88 &= ~4u;
    }
    return true;
}

// 0x12: clear (params[1] != 0) or set flag 0x20 of the script actor.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:{0|1|0x100} poke=0x41000088:int
PON_FUNC(0x0011B34D) bool RimAI_ClearFlag20(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 1, 0);
    if (actor == NULL)
        return false;
    if (cmd->params[1].i != 0)
        actor->m_flags88 &= ~0x20u;
    else
        actor->m_flags88 |= 0x20;
    return true;
}

// 0x66: clear (params[1] != 0) or set flag 1 of the script actor; setting it
// also clears AI +0x208.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:{0|1|0x100} poke=0x41000088:int
// PON_TEST: poke=0x41000178:{0|0x41400000}
PON_FUNC(0x0011B387) bool RimAI_ClearFlag1(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 1, 0);
    if (actor == NULL)
        return false;
    if (cmd->params[1].i != 0) {
        actor->m_flags88 &= ~1u;
    } else {
        actor->m_flags88 |= 1;
        if (actor->ai != NULL) {
            Vec3* v = &actor->ai->m_208;
            v->x = 0.0f;
            v->y = 0.0f;
            v->z = 0.0f;
        }
    }
    return true;
}

// ---- player control and teleports ----------------------------------------------------
inline RimActor* Rim_Player() {
    return (RimActor*)g_gamePointers->playerActor;
}

// 0x14: RIM control of the player on (params[0] != 0: lock 0xFFFFF on the
// player's AI) or off (unlock, stop the AI).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd poke=0x40400004:{0|1|0x100}
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x40900424:0x40E00000 poke=0x40900144:{0x41000000|0x41000000|0}
// PON_TEST: poke=0x4100016C:{0x41100000|0x41100000|0} poke=0x4110005C:{0x41200000|0x41200000|0}
// PON_TEST: poke=0x411000B0:{0|0x8000|0xFFFF7FFF|0xFFFFFFFF} poke=0x41200240:int
// The log calls' cleanup is delayed: the harness sees three argument words.
// PON_TEST: argmask=0x0012B5F2:1:0 argmask=0x0012B5F2:2:0
PON_FUNC(0x0011B3E1) bool RimAI_PlayerRimControl(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimActor* player = Rim_Player();
    if (player == NULL || player->brain == NULL)
        return true;
    if (cmd->params[0].i != 0) {
        RimLog_0012B5F2("PLAYER RIM CONTROL ON\n");
        RimActorBrain* brain = Rim_Player()->brain;
        if (!(brain->m_flagsB0 & 0x8000)) {
            brain->agent->SetLock_0009BE11(0xFFFFF, 0, g_gamePointers->rimExeAI);
            Rim_Player()->brain->m_flagsB0 |= 0x8000;
        }
    } else {
        RimLog_0012B5F2("PLAYER RIM CONTROL OFF\n");
        if (Rim_Player()->brain->m_flagsB0 & 0x8000) {
            Rim_Player()->brain->m_flagsB0 &= ~0x8000u;
            RimActorBrain* brain = Rim_Player()->brain;
            if (brain->agent != NULL) {
                brain->agent->m_flags240 &= ~1u;
                Rim_Player()->brain->agent->ClearActionQueue_00097BE4();
                Rim_Player()->brain->agent->CancelMovement_00097C7D();
                Rim_Player()->brain->agent->RemoveLock_0009BE69(0xFFFFF, g_gamePointers->rimExeAI, 0, 0);
            }
        }
    }
    return true;
}

// 0x79: teleport actor params[0] (inactive ones too when params[2] != 0) to
// the first child trigger of the script's group flagged "_TRIGrimflagged"; the
// flag is used up.
// PON_FIXTURE group: use=cmd stub=0x00118B0A:{0|0x41000000|0x41000000|0x41000000} poke=0x40400014:{0|1|0x100}
// PON_FIXTURE group: poke=0x40000114:{0|1|2|3|0x00030003} poke=0x40000124:0x40500000
// PON_FIXTURE group: poke=0x40500000:0x40510000 poke=0x40500004:0x40520000 poke=0x40500008:0x40530000
// PON_FIXTURE group: poke=0x40510020:{0|0x40610000} poke=0x40520020:{0x40620000|0} poke=0x40530020:0x40630000
// PON_FIXTURE group: poke=0x40610030:{0|0x02000000|0x22000000} poke=0x40620030:{0x02000000|0|0x22000000|0xFFFFFFFF}
// PON_FIXTURE group: poke=0x40630030:{0x02000000|0x20000000} poke=0x40610084:{0|0x40700000} poke=0x40620084:{0|0x40700000}
// PON_FIXTURE group: poke=0x40630084:0x40700000 poke=0x40700000:{0|0x40710000|0x40710000} poke=0x40710050:int
// PON_FIXTURE group: stub=0x000C089E:{0|0x40720000} poke=0x40720000:int
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=group
PON_FUNC(0x0011B525) bool RimAI_TeleportGroup(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(cmd->params[0].i, cmd->params[2].i != 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("RIM TeleportGroup: actor not found!\n");
        return true;
    }
    s32 count = ctx->numChildren;
    if (count == 0) {
        RimLog_0012B5F2("RIM TeleportGroup: trigger group %s doesn't have any children\n", ctx);
        return true;
    }
    for (s32 i = 0; i < count; i++) {
        RimGroupChild* child = ctx->children[i];
        RimTrigger* trigger = child->trigger;
        if (trigger == NULL) {
            RimLog_0012B5F2("RIM TeleportGroup: trigger %s not found!\n", child);
            continue;
        }
        if (!(trigger->m_flags30 & 0x2000000))
            continue;
        RimLog_0012B5F2("RIM TeleportGroup: _TRIGrimflagged assigned to %s (%x)\n", trigger, trigger->handle);
        trigger->m_flags30 &= ~0x2000000u;
        if (trigger->m_flags30 & 0x20000000)
            trigger->m_flags30 |= 0x200;
        if (trigger->m_84 != NULL && *trigger->m_84 != NULL) {
            RimTriggerLink* link = *trigger->m_84;
            link->m_flags50 &= 0x7F;
            RimTriggerLinkInfo* info = TriggerLink_Info_000C089E(link);
            if (info != NULL)
                info->m_flags02 |= 8;
        }
        Rim_Teleport(actor, trigger->handle, 0);
        return true;
    }
    RimLog_0012B5F2("RIM TeleportGroup: couldn't find a trigger with _TRIGrimflagged in %s\n", ctx);
    return false;
}

// 0x15: teleport the script actor (inactive ones too when params[2] != 0) to
// trigger params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int poke=0x40400014:{0|1|0x100}
PON_FUNC(0x0011B61F) bool RimAI_Teleport(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, cmd->params[2].i != 0, 0);
    if (actor == NULL)
        return false;
    RimLog_0012B5F2("RIM Teleport: %s (%i) \n", actor->m_class->name, actor->id);
    Rim_Teleport(actor, cmd->params[1].i, 0);
    return true;
}

// 0xD9: as 0x15 (the teleport's unused third argument is 1).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int poke=0x40400014:{0|1|0x100}
PON_FUNC(0x0011B67B) bool RimAI_Teleport2(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, cmd->params[2].i != 0, 0);
    if (actor == NULL)
        return false;
    RimLog_0012B5F2("RIM Teleport: %s (%i) \n", actor->m_class->name, actor->id);
    Rim_Teleport(actor, cmd->params[1].i, 1);
    return true;
}

// ---- positions, god mode, killing ----------------------------------------------------------
// 0xFF: pull the script actor back towards trigger params[1]: when the AI's
// position is farther from the trigger than the trigger's radius (+0x54), the
// actor is placed at (trigger - AI position) * (distance - radius) / distance.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x4040000C:int
// PON_TEST: stub=0x00118C5F:{0|0x40A40000|0x40A40000} poke=0x40A40038:float poke=0x40A4003C:float
// PON_TEST: poke=0x40A40040:float poke=0x40A40054:{0|0x3F800000|0x43480000|0x7FC00000|0x447A0000}
// PON_TEST: poke=0x41400070:float poke=0x41400074:float poke=0x41400078:float
PON_FUNC(0x0011B6D7) bool RimAI_PullToTrigger(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL)
        return false;
    RimTrigger* trigger = Rim_FindTrigger(cmd->params[1].i, NULL);
    if (trigger != NULL) {
        RimActorAI* ai = actor->ai;
        Vec3 d;
        d.x = trigger->pos.x - ai->pos.x;
        d.y = trigger->pos.y - ai->pos.y;
        d.z = trigger->pos.z - ai->pos.z;
        f32 length = (f32)Vec3_Length_00019E36(&d);
        if (length > trigger->radius) {
            f32 k = (length - trigger->radius) / length;
            d.x = d.x * k;
            d.y = d.y * k;
            d.z = d.z * k;
            Actor_SetPosition_000AC5DF(actor, &d, 0, 0, 1);
        }
    }
    return true;
}

// 0x64: set (params[1] != 0) or clear AI flag 4 (+0x5F8).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:{0|1|0x100}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x414005F8:int
PON_FUNC(0x0011B7B9) bool RimAI_SetAIFlag5F8(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->ai == NULL)
        return false;
    if (cmd->params[1].i != 0)
        actor->ai->m_flags5F8 |= 4;
    else
        actor->ai->m_flags5F8 &= ~4u;
    return true;
}

// 0x1F: god mode on (params[1] != 0) or off: actor flag 0x40.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:{0|1|0x100} poke=0x41000088:int
PON_FUNC(0x0011B802) bool RimAI_ActorGodMode(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL)
        return false;
    if (cmd->params[1].i != 0)
        actor->m_flags88 |= 0x40;
    else
        actor->m_flags88 &= ~0x40u;
    RimLog_0012B5F2("RIM ActorGodMode  %s (%i)toggles to %i:\n", actor->m_class->name, actor->id,
                    cmd->params[1].i);
    return true;
}

// 0x20: call the AI's function at +0x5F0 with 0x23 (params[1] != 0) or 0x24.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:{0|1|0x100}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x414005F0:0x00017DEF
PON_FUNC(0x0011B85F) bool RimAI_CallAI5F0(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->ai == NULL)
        return false;
    RimActorAI* ai = actor->ai;
    ai->m_5F0(cmd->params[1].i != 0 ? 0x23 : 0x24, ai, 0);
    return true;
}

// The run-time object at 0x0030F7B4 (same declaration as SX3Player.cpp).
class RimRunTime_0030F7B4 {
public:
    void Fn_0012CC6A(f32 a, SX2Actor* actor, s32 c);   // 0x0012CC6A, ret 0xC
};
extern RimRunTime_0030F7B4 g_rimRunTime_0030F7B4;
PON_REF(0x0012CC6A, &RimRunTime_0030F7B4::Fn_0012CC6A);
PON_REF(0x0030F7B4, &g_rimRunTime_0030F7B4);

// 0x21: kill the script actor (not the player while a NIM script runs).
// PON_FIXTURE kill: use=cmd poke=0x4000011C:int stub=0x00118B0A:{0|0x41000000|0x41000000|0x41000000}
// PON_FIXTURE kill: poke=0x41000178:{0|0x41400000|0x41400000|0x41400000} poke=0x002EEC54:0x40900000
// PON_FIXTURE kill: poke=0x40900144:{0x41000000|0x41020000} poke=0x0030F780:{0|0x40A00000}
// PON_FIXTURE kill: poke=0x414005D4:{0|0|0x200|0x400000|0xFFBFFDFF} poke=0x414005F8:{0|4|4|0xFFFFFFFB}
// PON_FIXTURE kill: poke=0x41000468:{0|0x41D00000|0x41D00000} poke=0x41D00040:{0|0|1} poke=0x41400684:{0|0x41E00000}
// PON_FIXTURE kill: poke=0x41400680:{0|0x41E10000} poke=0x409001BC:0x40F00000 poke=0x4100016C:{0|0x41100000}
// PON_FIXTURE kill: stub=0x000AF083:{0|1|0x100} poke=0x002CF220:0x40D00000 poke=0x40D00078:{0|0x10000|0x1000000}
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=512 use=kill
PON_FUNC(0x0011B8AC) bool RimAI_Kill(RimContext* ctx, void*, RimCommand*, RimParam*) {
    s32 handle = ctx->actorHandle;
    RimActor* actor = Rim_FindActor(handle, 0, 0);
    if (actor == NULL || actor->ai == NULL) {
        RimLog_0012B5F2("Kill: Failed to find actor. Failing\n");
        return false;
    }
    if ((RimActor*)g_gamePointers->playerActor == actor && g_nimRim_0030F780 != NULL) {
        RimLog_0012B5F2("ERROR: Trying to kill the player during NIM mode. Bad scripting!");
        return false;
    }
    if (actor->ai->m_flags5D4 & 0x400200) {
        RimLog_0012B5F2("KILL: Trying to kill %d but he's already dead!", handle);
        return true;
    }
    actor->ai->m_flags5D4 |= 0x400000;
    actor->health = 0.0f;
    RimActorAI* ai = actor->ai;
    if ((ai->m_flags5F8 & 4) && actor->m_468 != NULL && actor->m_468->m_40 == 0) {
        if (ai->slave != NULL)
            ai->slave->Unlink_0006D51F();
        if (actor->ai->master != NULL)
            actor->ai->Unlink_0006D51F();
        actor->ai->m_250 = 0;
        CollisionWorld_RemoveActor_000FC8A2(g_gamePointers->collisionWorld, actor);
    }
    if (actor->brain != NULL)
        actor->brain->Fn_000917D4(actor, 0x20);
    if (actor->IsPlayer_000AF083() && g_pPlayer->m_7A)
        g_rimRunTime_0030F7B4.Fn_0012CC6A(-0x1.fb6d5p+87f, (SX2Actor*)actor, -1);
    g_pPlayer->HandleCharacterDeath((SX2Actor*)actor, NULL, 0);
    return true;
}

// ---- links, removal, death, respawn ----------------------------------------------------
// 0x6E: link the top of the script actor's master chain (AI +0x680) with
// actor params[0] as its slave.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=two poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x41800178:{0|0x41C00000|0x41C00000} poke=0x41400680:{0|0x41E00000} poke=0x41E0041C:0x41F00000
// PON_TEST: poke=0x41F00178:0x41F10000 poke=0x41F10680:0 poke=0x41F00144:0x41300000 poke=0x41F0014C:9
// PON_TEST: poke=0x41C00680:{0|0x41E00000} poke=0x41E00680:0
PON_FUNC(0x0011B9E6) bool RimAI_LinkWithSlave(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->ai == NULL)
        return false;
    RimActorAI* ai = actor->ai;
    RimActor* slave = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (slave == NULL || slave->ai == NULL) {
        RimLog_0012B5F2("rim command LinkWithSlave failed, because the targetactor was not found (is he not "
                        "spawned yet?");
        return false;
    }
    for (RimActorAI* master = ai->master; master != NULL; master = actor->ai->master)
        actor = master->actor;
    actor->ai->Link_0006DC70(slave->ai, 0);
    RimLog_0012B5F2("RIM Link with slace: %s (%i). Target:%s (%i)  \n", actor->m_class->name, actor->id,
                    slave->m_class->name, slave->id);
    return true;
}

// 0x56: point the script actor's AI +0x664 at the AI of actor params[0] (NULL when missing).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=two poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x41800178:{0|0x41C00000|0x41C00000}
PON_FUNC(0x0011BAA5) bool RimAI_SetAI664(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->ai == NULL)
        return false;
    RimActorAI* ai = actor->ai;
    RimActor* other = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (other != NULL && other->ai != NULL) {
        ai->m_664 = other->ai;
        return true;
    }
    ai->m_664 = NULL;
    return false;
}

// 0x22: remove the script actor (inactive ones too): weapons and dead actors
// are marked removed (+0x94 = -1, +0x98 = -1), others get brain call 0x20.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor stub=0x0004996A:{0|1|0x100}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x414005D4:{0|0x200|0x400000|0xFFBFFDFF}
PON_FUNC(0x0011BAFF) bool RimAI_Remove(RimContext* ctx, void*, RimCommand*, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 1, 0);
    if (actor == NULL)
        return false;
    if (!Weapon_IsWeapon(actor->m_class->type)) {
        if (actor->brain == NULL)
            return false;
        RimLog_0012B5F2("RIM REMOVE:: ID:%i , Name: %s\n", actor->id, actor->m_class->name);
        if (actor->ai == NULL || !(actor->ai->m_flags5D4 & 0x400200)) {
            actor->brain->Fn_00092583(0x20);
            return true;
        }
    }
    actor->m_094 = -1;
    actor->m_098 = -1.0f;
    return true;
}

// 0x2A: whether the script actor is dead (int; the player also counts while
// dying, flag 0x400000); 1 when it is not found.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x414005D4:{0|0x200|0x400000|0xFFBFFDFF} poke=0x002EEC54:0x40900000
// PON_TEST: poke=0x40900144:{0x41000000|0x41020000}
PON_FUNC(0x0011BB96) bool RimAI_IsDead(RimContext* ctx, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 1;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor != NULL && actor->ai != NULL) {
        if (actor == Rim_Player())
            result->i = (actor->ai->m_flags5D4 & 0x400200) != 0;
        else
            result->i = (actor->ai->m_flags5D4 >> 9) & 1;
    }
    return true;
}

// 0x2B: respawn the dead actor of marker params[0] at marker params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x40400004:int poke=0x4040000C:int
// PON_TEST: stub=0x00118C29:{0|0x40990000|0x40990000} poke=0x40990058:int stub=0x000B1E81:{0|1}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x414005D4:{0|0x200|0xFFFFFDFF}
// PON_TEST: poke=0x41000094:{0|1|-1} poke=0x002EEC54:0x40900000 poke=0x4090013C:0x40980000
// PON_TEST: poke=0x002EEC50:{0|1|0x55}
PON_FUNC(0x0011BBF9) bool RimAI_ReSpawnActor(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    s32 handle = params[0].i;
    RimMarker* from = Rim_FindMarker(handle);
    if (from == NULL) {
        RimLog_0012B5F2("RIM ReSpawnActor: failed to find FROM marker\n");
        return true;
    }
    s32 fromIndex = from->m_58;
    RimActor* actor = Rim_FindActor(handle, 0, 0);
    if (actor != NULL && actor->ai != NULL && !(actor->ai->m_flags5D4 & 0x200) && actor->m_094 >= 0) {
        RimLog_0012B5F2("RIM ReSpawnActor: this actor is not dead! not respawning\n");
        return true;
    }
    RimMarker* to = Rim_FindMarker(params[1].i);
    if (to == NULL) {
        RimLog_0012B5F2("RIM ReSpawnActor: failed to find marker\n");
        return true;
    }
    u8 wasSpawning = g_spawning_002EEC50;
    g_spawning_002EEC50 = 1;
    void* spawned = Level_Respawn_000B1E81(g_gamePointers->m_13C, fromIndex, to->m_58);
    g_spawning_002EEC50 = wasSpawning;
    if (spawned != NULL)
        return true;
    RimLog_0012B5F2("RIM ReSpawnActor: failed to spawn actor\n");
    return false;
}

// 0x5C: silent alarm: the script actor's AI becomes aware of every agent of
// the group 0x002FBEA8 it is hostile to, and targets the one its +0x9C finds
// (false without +0x9C).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor stub=0x00083AE5:{0|0|1|0x100}
// PON_TEST: stub=0x0009D177:{0|0x41A00000|0x41A10000} stub=0x0009C2D5:{0|1|0x100} poke=0x41A00280:0x41B00000
// PON_TEST: poke=0x41A10280:0x41B10000 poke=0x41200280:0x41100000 poke=0x4120009C:{0|0x41C00000}
// PON_TEST: stub=0x0009C7CC:{0|0x41A00000} poke=0x41B00060:0x41D00000
PON_FUNC(0x0011BCB4) bool RimAI_SilentAlarm(RimContext* ctx, void*, RimCommand*, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->Fn_00083AE5())
        return false;
    RimAIAgent* agent = actor->brain->agent;
    agent->Fn_000629AD(0x10);
    for (RimAIAgent* other = g_nimLocks_002FBEA8.NextAgent_0009D177(NULL); other != NULL;
         other = g_nimLocks_002FBEA8.NextAgent_0009D177(other)) {
        if (agent->IsHostile_0009C2D5(other))
            agent->brain->Fn_0008D745(other->brain);
    }
    if (agent->m_9C == NULL)
        return false;
    RimAIAgent* target = agent->m_9C->Find_0009C7CC(agent, 0, 0.0f, 0);
    if (target != NULL) {
        agent->brain->Fn_00087D92(target->brain->actor, 0);
        agent->Fn_000629AD(2);
    }
    RimLog_0012B5F2("RIM SilentAlarm: #%d is aware of all enemies\n", actor->id);
    return true;
}

// 0x4D: as 0x2B (ReSpawnActor) with its own messages.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x40400004:int poke=0x4040000C:int
// PON_TEST: stub=0x00118C29:{0|0x40990000|0x40990000} poke=0x40990058:int stub=0x000B1E81:{0|1}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x414005D4:{0|0x200|0xFFFFFDFF}
// PON_TEST: poke=0x41000094:{0|1|-1} poke=0x002EEC54:0x40900000 poke=0x4090013C:0x40980000
// PON_TEST: poke=0x002EEC50:{0|1|0x55}
PON_FUNC(0x0011BD90) bool RimAI_ReSpawnMarker(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    s32 handle = params[0].i;
    RimMarker* from = Rim_FindMarker(handle);
    if (from == NULL) {
        RimLog_0012B5F2("RIM ReSpawnMarker: failed to find FROM marker\n");
        return true;
    }
    s32 fromIndex = from->m_58;
    RimActor* actor = Rim_FindActor(handle, 0, 0);
    if (actor != NULL && actor->ai != NULL && !(actor->ai->m_flags5D4 & 0x200) && actor->m_094 >= 0) {
        RimLog_0012B5F2("RIM ReSpawnMarker: this actor is not dead! not respawning\n");
        return true;
    }
    RimMarker* to = Rim_FindMarker(params[1].i);
    if (to == NULL) {
        RimLog_0012B5F2("RIM ReSpawnMarker: failed to find TO marker\n");
        return true;
    }
    u8 wasSpawning = g_spawning_002EEC50;
    g_spawning_002EEC50 = 1;
    void* spawned = Level_Respawn_000B1E81(g_gamePointers->m_13C, fromIndex, to->m_58);
    g_spawning_002EEC50 = wasSpawning;
    if (spawned != NULL)
        return true;
    RimLog_0012B5F2("RIM ReSpawnMarker: failed to spawn actor\n");
    return false;
}

// 0x2C: go to hide node params[1] (AI command 0x10 with the node's handle).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int stub=0x00118D03:{0|0x40A40000|0x40A40000}
// PON_TEST: poke=0x40A40020:int poke=0x41200240:int
PON_FUNC(0x0011BE4B) bool RimAI_GotoHideNode(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL)
        return false;
    RimPathNode* node = Rim_FindPathNode(cmd->params[1].i, NULL);
    if (node == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    actor->brain->agent->m_flags240 &= ~1u;
    actor->brain->agent->Enqueue_0009A013(0x10, 0, node->handle, 3);
    RimLog_0012B5F2("RIM GOTOHIDENODE: %s\n", actor->m_class->m_48);
    return true;
}

// 0x2D: walk to script position params[1]; with params[2] != 0 also face
// 1000 units along its orientation. Original: the script reference is not
// tested for NULL.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x4040000C:int poke=0x40400014:{0|1}
// PON_TEST: stub=0x00118D72:0x40A40000 poke=0x40A4004C:float poke=0x40A40050:float poke=0x40A40054:float
// PON_TEST: poke=0x40A4005C:float poke=0x40A40060:float poke=0x40A40064:float poke=0x41200240:int
PON_FUNC(0x0011BECA) bool RimAI_MoveToRim(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    actor->brain->agent->m_flags240 &= ~1u;
    RimRimRef* rim = Rim_FindRim(cmd->params[1].i, NULL);
    actor->brain->agent->EnqueueMove_00099FC7(4, 0, rim->pos, 0, 3);
    if (cmd->params[2].i != 0) {
        Vec3 face;
        face.x = rim->dir.x * 1000.0f + rim->pos.x;
        face.y = rim->pos.y + rim->dir.y * 1000.0f;
        face.z = rim->dir.z * 1000.0f + rim->pos.z;
        actor->brain->agent->EnqueueMove_00099FC7(0xA, 0, face, 0, 3);
        RimLog_0012B5F2("RIM MOVETORIMANDALIGN: %s, %.0f %.0f %.0f Face: %.0f %.0f %.0f\n", actor->m_class->m_48,
                        (double)rim->pos.x, (double)rim->pos.y, (double)rim->pos.z, (double)rim->dir.x,
                        (double)rim->dir.y, (double)rim->dir.z);
    } else {
        RimLog_0012B5F2("RIM MOVETORIM: %s, %.0f %.0f %.0f \n", actor->m_class->m_48, (double)rim->pos.x,
                        (double)rim->pos.y, (double)rim->pos.z);
    }
    return true;
}

// 0x37: +0x94 of actor params[0] (int; -1 when not found).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000094:int
PON_FUNC(0x0011C032) bool RimAI_Get094(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->i = -1;
    result->type = 1;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor != NULL)
        result->i = actor->m_094;
    return true;
}

// 0x38: +0x98 of actor params[0] (float; 0 when not found).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000098:float
PON_FUNC(0x0011C068) bool RimAI_Get098(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 2;
    result->f = 0.0f;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor != NULL)
        result->f = actor->m_098;
    return true;
}

// 0x39: whether actor params[0]'s AI has all bits params[1] in +0x84 | +0x8C (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x4040000C:{0|1|6|0x80000000}
// PON_TEST: poke=0x41200084:{0|1|2|0x80000004} poke=0x4120008C:{0|4|0x80000000}
PON_FUNC(0x0011C0A2) bool RimAI_HasAIBits(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[0].i, 0, 0);
    if (actor != NULL && actor->brain != NULL && actor->brain->agent != NULL) {
        RimAIAgent* agent = actor->brain->agent;
        u32 mask = params[1].i;
        if (((agent->m_8C | agent->m_84) & mask) == mask)
            result->i = 1;
    }
    return true;
}

// ---- brain values, head tracking ------------------------------------------------------
// 0x3A: brain +0xC8 of actor params[0] = |params[1] * 11.378| (float; the
// product in x87, through the CRT fabs), and its truncation into AI +0x864 +0x202.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x4040000C:float
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x41400864:{0|0x41600000} execute=0x001F9F1B
PON_FUNC(0x0011C0FC) bool RimAI_SetBrainC8(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[0].i, 0, 0);
    if (actor == NULL || actor->brain == NULL)
        return false;
    f32 value = (f32)fabs((double)((x87)params[1].f * (x87)11.378));
    actor->brain->m_C8 = value;
    RimActorAI* ai = actor->ai;
    if (ai != NULL && ai->m_864 != NULL)
        ai->m_864->m_202 = (s16)(s32)value;
    return true;
}

// 0x3B: whether the script actor's running animation action is params[0] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:{3|-2|0x10003}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x414006D4:{0|0x41500000|0x41500000}
// PON_TEST: poke=0x41500034:0x41510000 poke=0x41510000:{0x00030000|0xFFFE0000|0}
PON_FUNC(0x0011C173) bool RimAI_IsAnimAction(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor != NULL && actor->ai != NULL && actor->ai->m_animState != NULL) {
        if (actor->ai->m_animState->action->id == cmd->params[0].i)
            result->i = 1;
    }
    return true;
}

// 0x3C: brain call 0x000834CB(0).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor
PON_FUNC(0x0011C1C9) bool RimAI_Brain834CB(RimContext* ctx, void*, RimCommand*, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor != NULL && actor->brain != NULL)
        actor->brain->Fn_000834CB(0);
    return true;
}

// 0x3D: +0x29C of squad params[0] (int; 0 when it does not exist).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int stub=0x0009CBA8:{0|0x41200000}
// PON_TEST: poke=0x4120029C:int
PON_FUNC(0x0011C1F4) bool RimAI_GetSquad29C(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->i = 0;
    result->type = 1;
    RimSquad* squad = g_nimLocks_002FBEA8.FindSquad_0009CBA8(cmd->params[0].i);
    if (squad != NULL)
        result->i = squad->m_29C;
    return true;
}

// 0x3E: agent +0x278 = (params[0] == 0).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:{0|1|0x100} poke=0x41200278:int
PON_FUNC(0x0011C228) bool RimAI_SetAgent278(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    actor->brain->agent->m_278 = cmd->params[0].i == 0;
    return true;
}

// 0x3F: brain +0xAC = params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:int
PON_FUNC(0x0011C26A) bool RimAI_SetBrainAC(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL)
        return false;
    actor->brain->m_AC = cmd->params[0].i;
    return true;
}

// 0x40: head-track actor params[0] for params[1] frames.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=two poke=0x40000100:0x00747874
PON_FUNC(0x0011C2A1) bool RimAI_HeadTrack(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    RimParam* params = cmd->params;
    RimActor* target = Rim_FindActor(params[0].i, 0, 0);
    if (actor == NULL || actor->brain == NULL || target == NULL)
        return false;
    s32 frames = params[1].i;
    RimLog_0012B5F2("HeadTrack: [%s] %s(%i) -> %s(%i)\n", ctx, actor->m_class->name, actor->id,
                    target->m_class->name, target->id);
    actor->brain->HeadTrack_000889F9(4, target, frames);
    return true;
}

// 0x41: head-track trigger params[0] for params[1] frames.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x4040000C:int
// PON_TEST: stub=0x00118C5F:{0|0x40A40000|0x40A40000} poke=0x40A40038:float poke=0x40A4003C:float
// PON_TEST: poke=0x40A40040:float
PON_FUNC(0x0011C32A) bool RimAI_HeadTrackAtTrigger(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    RimTrigger* trigger = Rim_FindTrigger(cmd->params[0].i, NULL);
    if (trigger == NULL)
        return false;
    Vec3 pos = trigger->pos;
    s32 frames = cmd->params[1].i;
    if (actor == NULL || actor->brain == NULL)
        return false;
    actor->brain->HeadTrack_000889F9(3, trigger, frames);
    RimLog_0012B5F2("RIM HeadTrackAtTrigger: %s, %.0f %.0f %.0f. Frames: %i\n", actor->m_class->m_48, (double)pos.x,
                    (double)pos.y, (double)pos.z, frames);
    return true;
}

// 0x42: head-track angle params[0] for params[1] frames. Original quirk: the
// angle is logged as a double for %i.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:{0|45|-90|16777217|0x7FFFFFFF}
// PON_TEST: poke=0x4040000C:int
PON_FUNC(0x0011C3CD) bool RimAI_HeadTrackAtAngle(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    f32 angle = (f32)cmd->params[0].i;
    s32 frames = cmd->params[1].i;
    if (actor == NULL || actor->brain == NULL)
        return false;
    actor->brain->Fn_00088A14(2, (s32)angle, frames);
    RimLog_0012B5F2("RIM HeadTrackAtAngle: %s, Angle:%i Frames: %i\n", actor->m_class->m_48, (double)angle, frames);
    return true;
}

// 0x43: clear brain +0x94 and +0x90.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor
PON_FUNC(0x0011C43D) bool RimAI_ClearBrain94(RimContext* ctx, void*, RimCommand*, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL)
        return false;
    RimActorBrain* brain = actor->brain;
    brain->m_94 = 0;
    brain->m_64.m_2C = 0;
    return true;
}

// 0x49: head tracking off after params[1] frames.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int
PON_FUNC(0x0011C472) bool RimAI_HeadTrackOff(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL)
        return false;
    s32 frames = cmd->params[1].i;
    actor->brain->Fn_00088A14(5, 0, frames);
    RimLog_0012B5F2("RIM HeadTrackOff. Frames = %i\n", frames);
    return true;
}

// 0x44: AI +0x2A0 of actor params[0] = trigger params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: stub=0x00118C5F:{0|0x40A40000|0x40A40000}
PON_FUNC(0x0011C4BC) bool RimAI_SetAITrigger(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[0].i, 0, 0);
    if (actor == NULL || actor->ai == NULL)
        return false;
    RimTrigger* trigger = Rim_FindTrigger(params[1].i, NULL);
    if (trigger == NULL)
        return false;
    actor->ai->m_2A0 = trigger;
    return true;
}

// 0x47: set bits params[1] in +0xA0 of actor params[0] (needs an AI).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x4040000C:int poke=0x410000A0:int
PON_FUNC(0x0011C508) bool RimAI_SetFlagsA0(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[0].i, 0, 0);
    if (actor == NULL || actor->ai == NULL)
        return false;
    actor->m_flagsA0 |= params[1].i;
    return true;
}

// 0x46: clear bits params[1] in +0xA0 of actor params[0] (needs an AI).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x4040000C:int poke=0x410000A0:int
PON_FUNC(0x0011C53D) bool RimAI_ClearFlagsA0(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[0].i, 0, 0);
    if (actor == NULL || actor->ai == NULL)
        return false;
    actor->m_flagsA0 &= ~params[1].i;
    return true;
}

// ---- camera commands ---------------------------------------------------------------------
// "cam": the camera actor override 0x0030F7C0 (none, NULL, or the actor
// 0x41000000), else the script actor (inactive ones too); parameters 0-9 and
// the viewport's camera set.
// PON_FIXTURE cam: use=cmd poke=0x0030F7C0:{0|0|0x40C00000|0x40C00000} poke=0x40C00000:{0|0x41000000|0x41000000}
// PON_FIXTURE cam: stub=0x00118B0A:{0|0x41000000|0x41000000} poke=0x410000CC:float poke=0x410000D0:float
// PON_FIXTURE cam: poke=0x410000D4:float poke=0x002EEC5C:0x40880000 poke=0x408804BC:0x40890000
// PON_FIXTURE cam: poke=0x40400004:int poke=0x4040000C:int poke=0x40400014:float poke=0x4040001C:float
// PON_FIXTURE cam: poke=0x40400024:int poke=0x4040002C:float poke=0x40400034:{-1|0|5} poke=0x4040003C:int
// PON_FIXTURE cam: poke=0x40400044:float poke=0x4040004C:float

// Actor of the camera commands: the override's actor (NULL fails) or the script actor.
inline RimActor* Rim_CameraActor(RimContext* ctx) {
    if (g_cameraActor_0030F7C0 == NULL)
        return Rim_FindActor(ctx->actorHandle, 1, 0);
    return *g_cameraActor_0030F7C0;
}

// 0xE6: camera command on viewport cameras +0xC4 with the actor's position.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cam
PON_FUNC(0x0011C574) bool RimAI_CameraE6(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_CameraActor(ctx);
    if (actor == NULL)
        return false;
    RimParam* params = cmd->params;
    s32 p1 = params[1].i;
    f32 p2 = params[2].f;
    s32 p6 = params[6].i;
    s32 p0 = params[0].i;
    f32 p3 = params[3].f;
    s32 p4 = params[4].i;
    f32 p5 = params[5].f;
    s32 p7 = params[7].i;
    if (p6 >= 0)
        p7 = Fn_0012D3C4(p6);
    g_viewport_002EEC5C->cameras->m_C4.Fn_000AA95C(actor, p0, p1, actor->pos, p2, p3, p4, p5, p7, p6);
    return true;
}

// 0xE7: camera command on viewport cameras +0xC4.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cam
PON_FUNC(0x0011C653) bool RimAI_CameraE7(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_CameraActor(ctx);
    if (actor == NULL)
        return false;
    g_viewport_002EEC5C->cameras->m_C4.Fn_000AAA40(actor, cmd->params[0].i, cmd->params[1].i);
    return true;
}

// 0xF2: camera command on viewport cameras +0xDC with the actor's position.
// MSVC reuses 0x0012D3C4's argument slot for the next call: the harness sees
// four argument words.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cam
// PON_TEST: argmask=0x0012D3C4:1:0 argmask=0x0012D3C4:2:0 argmask=0x0012D3C4:3:0
PON_FUNC(0x0011C6A0) bool RimAI_CameraF2(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_CameraActor(ctx);
    if (actor == NULL)
        return false;
    RimParam* params = cmd->params;
    s32 p1 = params[1].i;
    f32 p2 = params[2].f;
    s32 p0 = params[0].i;
    f32 p3 = params[3].f;
    s32 p4 = params[4].i;
    s32 p5 = params[5].i;
    f32 p6 = params[6].f;
    s32 r = Fn_0012D3C4(params[7].i);
    g_viewport_002EEC5C->cameras->m_DC.Fn_000AB2F4(actor, p0, p1, actor->pos, p2, p3, p4, p5, p6, r,
                                                     cmd->params[8].f, cmd->params[9].f);
    return true;
}

// 0xF3: camera command on viewport cameras +0xDC.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cam
PON_FUNC(0x0011C786) bool RimAI_CameraF3(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_CameraActor(ctx);
    if (actor == NULL)
        return false;
    g_viewport_002EEC5C->cameras->m_DC.Fn_000AB657(actor, cmd->params[0].i);
    return true;
}

// 0x4A: actor call 0x000AFC62(params[1], params[0], params[2] != 0, 0) on the
// script actor (inactive ones too).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cam poke=0x40400014:{0|1|0x100}
PON_FUNC(0x0011C7D0) bool RimAI_ActorAFC62(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 1, 0);
    if (actor == NULL)
        return false;
    RimParam* params = cmd->params;
    Actor_Fn_000AFC62(actor, params[1].i, params[0].i, params[2].i != 0, 0);
    return true;
}

// 0x4B: actor call 0x000ACE20(params[0], params[1]) on the camera actor (true
// without one when the override is set).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cam
PON_FUNC(0x0011C80F) bool RimAI_ActorACE20(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor;
    if (g_cameraActor_0030F7C0 == NULL) {
        actor = Rim_FindActor(ctx->actorHandle, 1, 0);
        if (actor == NULL)
            return false;
    } else {
        actor = *g_cameraActor_0030F7C0;
        if (actor == NULL)
            return true;
    }
    Actor_Fn_000ACE20(actor, cmd->params[0].i, cmd->params[1].i);
    return true;
}

// 0x4C: actor call 0x000ACE20(-1, -1) on the camera actor (the override's
// actor is not tested for NULL).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cam
PON_FUNC(0x0011C850) bool RimAI_ActorACE20Reset(RimContext* ctx, void*, RimCommand*, RimParam*) {
    RimActor* actor;
    if (g_cameraActor_0030F7C0 == NULL) {
        actor = Rim_FindActor(ctx->actorHandle, 1, 0);
        if (actor == NULL)
            return false;
    } else {
        actor = *g_cameraActor_0030F7C0;
    }
    Actor_Fn_000ACE20(actor, -1, -1);
    return true;
}

// ---- player flags ----------------------------------------------------------------------
// 0x48: set player flag params[0]; a newly set unlock updates the player's +0x44.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int stub=0x00047D78:{0|1|0x100}
// PON_TEST: stub=0x0004818F:{0|1|0x100}
PON_FUNC(0x0011C88A) bool RimAI_SetPlayerFlag(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 flag = cmd->params[0].i;
    if (!g_pPlayer->IsFlag98Set(flag) && g_pPlayer->IsUnlockAhead(flag))
        g_pPlayer->UpdateValue44();
    g_pPlayer->SetFlag98(cmd->params[0].i);
    return true;
}

// 0x73: clear player flag params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int
PON_FUNC(0x0011C8D7) bool RimAI_ClearPlayerFlag(RimContext*, void*, RimCommand* cmd, RimParam*) {
    g_pPlayer->ClearFlag98(cmd->params[0].i);
    return true;
}

// 0xA3: player flag params[0] (0x2A-0x2F: the second flag set) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|0x29|0x2A|0x2F|0x30|-1}
// PON_TEST: stub=0x00047D78:{0|1|0x100} stub=0x00047DAB:{0|1|0x100}
PON_FUNC(0x0011C8EF) bool RimAI_IsPlayerFlagSet(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    s32 flag = cmd->params[0].i;
    bool set;
    if (flag >= 0x2A && flag <= 0x2F)
        set = g_pPlayer->IsFlag94Set(flag);
    else
        set = g_pPlayer->IsFlag98Set(flag);
    result->i = (u8)set;
    return true;
}

// 0xBB: the script actor's sound distance multiplier (one float parameter).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40200104:{0x00010000|0x00020000|0x00010001}
// PON_TEST: poke=0x40400000:{2|1} poke=0x40400004:float
PON_FUNC(0x0011C92F) bool RimAI_SetSoundMinMaxDistanceMultiplier(RimContext* ctx, void*, RimCommand* cmd,
                                                                  RimParam*) {
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimSetSoundMinMaxDistanceMultiplier():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* param = cmd->params;
    if (param->type != 2) {
        RimLog_0012B5F2("RimSetSoundMinMaxDistanceMultiplier():  Incorrect parameter type passed!\n");
        return false;
    }
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("RimSetSoundMinMaxDistanceMultiplier():  Failed to find actor!\n");
        return false;
    }
    actor->soundDistanceScale = param->f;
    return true;
}

// ---- dialog ------------------------------------------------------------------------------
// The custom-line commands check for exactly one integer parameter.
// "dlg": one parameter (type 1 or other), the script actor, the dialog
// manager's results and the game flag 0x10 (dialog preloading).
// PON_FIXTURE dlg: use=actor poke=0x40200104:{0x00010000|0x00010000|0x00020000} poke=0x40400000:{1|1|2}
// PON_FIXTURE dlg: poke=0x40400004:int poke=0x4000011C:int poke=0x414005D4:{0|0x200|0xFFFFFDFF}
// PON_FIXTURE dlg: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x002EEC54:0x40900000 poke=0x40900000:{0|0x10|0xFFFFFFEF}
// PON_FIXTURE dlg: poke=0x0030F77C:0x40A00000

// 0x4E: the script actor shouts custom line params[0] (not when dead); then
// the dialog loader looks ahead when the game flag 0x10 is set.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=dlg stub=0x00149FF9:{0|1|0x100}
PON_FUNC(0x0011C98B) bool RimAI_ShoutCustom(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimShoutCustom():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* param = cmd->params;
    if (param->type != 1) {
        RimLog_0012B5F2("RimShoutCustom():  Incorrect parameter type passed!\n");
        return false;
    }
    s32 handle = ctx->actorHandle;
    RimActor* actor = Rim_FindActor(handle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("RimShoutCustom():  Failed to find actor!\n");
        return false;
    }
    if (actor->ai != NULL && (actor->ai->m_flags5D4 & 0x200)) {
        RimLog_0012B5F2("RimShoutCustom():  Dead actor %d is being asked to play a custom line!\n", handle);
        return false;
    }
    if (!CDialogMan::GetInstance_00149747()->ShoutCustom_00149FF9(actor, param->i))
        return false;
    if (g_gamePointers->m_000 & 0x10)
        CGameRimDialogLoader::GetInstance()->LoadAhead(g_currentRim);
    return true;
}

// 0x4F: stop the script actor's custom line params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=dlg stub=0x00148FDE:{0|1|0x100}
PON_FUNC(0x0011CA3A) bool RimAI_StifleCustom(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimStifleCustom():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* param = cmd->params;
    if (param->type != 1) {
        RimLog_0012B5F2("RimStifleCustom():  Incorrect parameter type passed!\n");
        return false;
    }
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("RimStifleCustom():  Failed to find actor!\n");
        return false;
    }
    if (!CDialogMan::GetInstance_00149747()->StifleCustom_00148FDE(actor, param->i)) {
        RimLog_0012B5F2("RimStifleCustom():  Stifle failed!\n");
        return false;
    }
    return true;
}

// 0x50: stop custom line params[0] for every actor.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=dlg stub=0x00148FDE:{0|1|0x100}
PON_FUNC(0x0011CAA8) bool RimAI_StifleCustomAllActors(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimStifleCustomAllActors():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* param = cmd->params;
    if (param->type != 1) {
        RimLog_0012B5F2("RimStifleCustomAllActors():  Incorrect parameter type passed!\n");
        return false;
    }
    if (!CDialogMan::GetInstance_00149747()->StifleCustom_00148FDE(NULL, param->i)) {
        RimLog_0012B5F2("RimStifleCustomAllActors():  Stifle failed!\n");
        return false;
    }
    return true;
}

// 0x51: play custom line params[0] without position (2D); then the dialog
// loader looks ahead when the game flag 0x10 is set.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=dlg stub=0x0014A0B2:{0|1|0x100}
PON_FUNC(0x0011CAEF) bool RimAI_ShoutCustom2D(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimShoutCustom2D():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* param = cmd->params;
    if (param->type != 1) {
        RimLog_0012B5F2("RimShoutCustom2D():  Incorrect parameter type passed!\n");
        return false;
    }
    if (!CDialogMan::GetInstance_00149747()->ShoutCustom2D_0014A0B2(param->i))
        return false;
    if (g_gamePointers->m_000 & 0x10)
        CGameRimDialogLoader::GetInstance()->LoadAhead(g_currentRim);
    return true;
}

// 0x52: stop the 2D custom line params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=dlg stub=0x00149062:{0|1|0x100}
PON_FUNC(0x0011CB4B) bool RimAI_StifleCustom2D(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimStifleCustom2D():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* param = cmd->params;
    if (param->type != 1) {
        RimLog_0012B5F2("RimStifleCustom2D():  Incorrect parameter type passed!\n");
        return false;
    }
    if (!CDialogMan::GetInstance_00149747()->StifleCustom2D_00149062(param->i)) {
        RimLog_0012B5F2("RimStifleCustom2D():  Stifle failed!\n");
        return false;
    }
    return true;
}

// 0x53: whether the script actor is shouting custom line params[0] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=dlg stub=0x001490D8:{0|1|0x100}
// PON_TEST: out=0x001490D8:2:int
PON_FUNC(0x0011CB90) bool RimAI_GetIsShoutingCustom(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    s32 shouting = 0;
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimGetIsShoutingCustom():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* param = cmd->params;
    if (param->type != 1) {
        RimLog_0012B5F2("RimGetIsShoutingCustom():  Incorrect parameter type passed!\n");
        return false;
    }
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("RimGetIsShoutingCustom():  Failed to find actor!\n");
        return false;
    }
    if (!CDialogMan::GetInstance_00149747()->IsShoutingCustom_001490D8(actor, param->i, &shouting)) {
        RimLog_0012B5F2("RimGetIsShoutingCustom():  Failed to get shouting status!\n");
        return false;
    }
    result->i = shouting;
    return true;
}

// 0x54: whether any actor is shouting custom line params[0] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=dlg stub=0x001490D8:{0|1|0x100} out=0x001490D8:2:int
PON_FUNC(0x0011CC1C) bool RimAI_GetIsShoutingCustomAllActors(RimContext*, void*, RimCommand* cmd,
                                                             RimParam* result) {
    result->type = 0;
    result->i = 0;
    s32 shouting = 0;
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimGetIsShoutingCustomAllActors():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* param = cmd->params;
    if (param->type != 1) {
        RimLog_0012B5F2("RimGetIsShoutingCustomAllActors():  Incorrect parameter type passed!\n");
        return false;
    }
    if (!CDialogMan::GetInstance_00149747()->IsShoutingCustom_001490D8(NULL, param->i, &shouting)) {
        RimLog_0012B5F2("RimGetIsShoutingCustomAllActors():  Failed to get shouting status!\n");
        return false;
    }
    result->i = shouting;
    return true;
}

// 0x55: whether the 2D custom line params[0] is playing (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=dlg stub=0x00149182:{0|1|0x100} out=0x00149182:1:int
PON_FUNC(0x0011CC81) bool RimAI_GetIsShoutingCustom2D(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    s32 shouting = 0;
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimGetIsShoutingCustom2D():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* param = cmd->params;
    if (param->type != 1) {
        RimLog_0012B5F2("RimGetIsShoutingCustom2D():  Incorrect parameter type passed!\n");
        return false;
    }
    if (!CDialogMan::GetInstance_00149747()->IsShoutingCustom2D_00149182(param->i, &shouting)) {
        RimLog_0012B5F2("RimGetIsShoutingCustom2D():  Failed to get shouting status!\n");
        return false;
    }
    result->i = shouting;
    return true;
}

// 0x5F: reset the global repeat timeout of line params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=dlg stub=0x001486CB:{0|1|0x100}
PON_FUNC(0x0011CCE5) bool RimAI_ResetRepeatTimeoutGlobal(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimResetRepeatTimeoutGlobal():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* param = cmd->params;
    if (param->type != 1) {
        RimLog_0012B5F2("RimResetRepeatTimeoutGlobal():  Incorrect parameter type passed!\n");
        return false;
    }
    if (!CDialogMan::GetInstance_00149747()->ResetRepeatTimeoutGlobal_001486CB(param->i)) {
        RimLog_0012B5F2("RimResetRepeatTimeoutGlobal():  Failed to reset global repeat timeout!\n");
        return false;
    }
    return true;
}

// 0x60: reset the repeat timeout of (params[0], params[1]) (two integers).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=dlg stub=0x001488C6:{0|1|0x100}
// PON_TEST: poke=0x40200104:{0x00020000|0x00020000|0x00010000} poke=0x40400008:{1|1|0} poke=0x4040000C:int
PON_FUNC(0x0011CD2A) bool RimAI_ResetRepeatTimeout(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 2) {
        RimLog_0012B5F2("RimResetRepeatTimeout():  Incorrect number of parameters!\n");
        return false;
    }
    if (cmd->params[0].type != 1 || cmd->params[1].type != 1) {
        RimLog_0012B5F2("RimResetRepeatTimeout():  Incorrect parameter type passed!\n");
        return false;
    }
    RimParam* params = cmd->params;
    if (!CDialogMan::GetInstance_00149747()->ResetRepeatTimeout_001488C6(params[0].i, params[1].i)) {
        RimLog_0012B5F2("RimResetRepeatTimeout():  Failed to reset repeat timeout!\n");
        return false;
    }
    return true;
}

// ---- health ------------------------------------------------------------------------------
// 0x59: health of actor params[0] relative to its maximum (float; 0 when not found).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x40400004:int
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000|0x41400000} poke=0x41400864:{0|0x41600000|0x41600000|0xFFFFFFF0}
// PON_TEST: poke=0x410003C0:float poke=0x41600028:{0|-5|100|3}
PON_FUNC(0x0011CD7C) bool RimAI_HealthPercent(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 2;
    result->f = 0.0f;
    s32 handle = cmd->params[0].i;
    RimActor* actor = Rim_FindActor(handle, 0, 0);
    if (actor != NULL && actor->ai != NULL && actor->ai->m_864 != NULL && (u32)actor->ai->m_864 + 0x10 != 0) {
        f32 max = (f32)actor->ai->m_864->hpMax;
        if (max <= 0.0f)
            RimLog_0012B5F2("Rim command HealthPercent: bad HpMax on actor %d\n", handle);
        else
            result->f = actor->health / max;
    }
    return true;
}

// 0x5A: put actor params[0] on trigger params[1] (true when the actor is missing).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x4040000C:int
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} stub=0x00118C5F:{0|0x40A40000|0x40A40000}
// PON_TEST: poke=0x40A40038:float poke=0x40A4003C:float poke=0x40A40040:float
PON_FUNC(0x0011CDF5) bool RimAI_DoLongJumpToTrigger(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[0].i, 0, 0);
    if (actor == NULL || actor->ai == NULL)
        return true;
    RimTrigger* trigger = Rim_FindTrigger(params[1].i, NULL);
    if (trigger == NULL) {
        RimLog_0012B5F2("Rim command DoLongJumpToTrigger: bad trigger id for destination. id: %d\n",
                        cmd->params[1].i);
        return false;
    }
    Vec3 pos;
    pos.x = trigger->pos.x;
    pos.y = trigger->pos.y;
    pos.z = trigger->pos.z;
    RimLog_0012B5F2("Rim command DoLongJumpToTrigger: %s (%i) to (%i, %i, %i)\n", actor->m_class->name, actor->id,
                    (s32)pos.x, (s32)pos.y, (s32)pos.z);
    Actor_SetPosition_000AC5DF(actor, &pos, 1, 0, 1);
    return true;
}

// 0x5D: the viewport camera (+0x234) targets actor params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x002EEC5C:0x40880000
PON_FUNC(0x0011CEB1) bool RimAI_CameraTarget(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor != NULL && actor->ai != NULL)
        g_viewport_002EEC5C->camera.SetTarget_0004B3BB(actor);
    return true;
}

// 0xDE: flash health meter params[1] (0-5) with params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x4040000C:{-1|0|5|6}
PON_FUNC(0x0011CEE9) bool RimAI_FlashHealthMeter(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    s32 slot = params[1].i;
    if (slot >= 0 && slot < 6) {
        Hud_FlashHealthMeter_000F70E1(slot, params[0].i);
        return true;
    }
    RimLog_0012B5F2("Rim command FlashHealthMeter: Invalid Slot.  Must be value between 0 and %d.", 5);
    return false;
}

// 0xDC: health meter params[2] (0-5) shows actor params[1] (params[0] != 0) or is hidden.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x40400004:{0|1} poke=0x4040000C:int
// PON_TEST: poke=0x40400014:{-1|0|5|6} poke=0x41000178:{0|0x41400000|0x41400000} poke=0x41000148:int
PON_FUNC(0x0011CF1A) bool RimAI_AttachHealthMeter(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    s32 slot = params[2].i;
    if (slot < 0 || slot >= 6) {
        RimLog_0012B5F2("Rim command AttachHealthMeter: Invalid Slot.  Must be value between 0 and %d.", 5);
        return false;
    }
    RimActor* actor = Rim_FindActor(params[1].i, 0, 0);
    if (actor == NULL || actor->ai == NULL) {
        RimLog_0012B5F2("Rim command AttachHealthMeter: couldn't find actor");
        return false;
    }
    if (params[0].i != 0)
        Hud_AttachHealthMeter_000F64E2(actor->type, actor->id, 0, slot, 0);
    else
        Hud_DetachHealthMeter_000F64A2(slot);
    return true;
}

// 0x61: health meter 0 shows actor params[1] (params[0] != 0) or is hidden.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:{0|1} poke=0x4040000C:int
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x41000148:int
PON_FUNC(0x0011CF94) bool RimAI_MakeHealthMeter(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[1].i, 0, 0);
    if (actor == NULL || actor->ai == NULL) {
        RimLog_0012B5F2("Rim command MakeHealthMeter: couldn't find actor");
        return false;
    }
    if (params[0].i != 0)
        Hud_AttachHealthMeter_000F64E2(actor->type, actor->id, 0, 0, 0);
    else
        Hud_DetachHealthMeter_000F64A2(0);
    return true;
}

// 0x8E: health meter params[3] (0-5) shows actor params[1] with params[2] and
// params[4] (params[0] != 0) or is hidden.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x40400004:{0|1} poke=0x4040000C:int
// PON_TEST: poke=0x40400014:int poke=0x4040001C:{-1|0|5|6} poke=0x40400024:int
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x41000148:int
PON_FUNC(0x0011CFF0) bool RimAI_MakeHealthMeterEx(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    s32 slot = params[3].i;
    if (slot < 0 || slot >= 6) {
        RimLog_0012B5F2("Rim command MakeHealthMeterEx: Invalid Slot.  Must be value between 0 and %d.", 5);
        return false;
    }
    RimActor* actor = Rim_FindActor(params[1].i, 0, 0);
    if (actor == NULL || actor->ai == NULL) {
        RimLog_0012B5F2("Rim command MakeHealthMeterEx: couldn't find actor");
        return false;
    }
    if (params[0].i != 0)
        Hud_AttachHealthMeter_000F64E2(actor->type, actor->id, params[2].i, slot, params[4].i);
    else
        Hud_DetachHealthMeter_000F64A2(slot);
    return true;
}

// 0x63: whether actor params[0] has a weapon drawn (int). Original bug: with
// only a left-hand object (+0x41C) it tests the flags of the NULL right one.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x41000420:{0|0x41003000}
// PON_TEST: poke=0x4100041C:{0|0x41004000} poke=0x41003088:{0|4|0xFFFFFFFB} poke=0x00000088:{0|4}
PON_FUNC(0x0011D072) bool RimAI_HasWeaponDrawn(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    s32 handle = cmd->params[0].i;
    RimActor* actor = Rim_FindActor(handle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command HasWeaponDrawn, could not find actor id %d", handle);
        return true;
    }
    RimActor* weapon = actor->m_420;
    if (weapon != NULL || actor->m_41C != NULL) {
        __asm__("" : "+r"(weapon));   // MSVC tests the right-hand object even when it is NULL
        if (!(weapon->m_flags88 & 4))
            result->i = 1;
    }
    return true;
}

// 0xA6: whether actor params[0] holds an object of type params[1] drawn (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x4040000C:{3|4|7}
// PON_TEST: poke=0x41000420:{0|0x41003000} poke=0x4100041C:{0|0x41004000} poke=0x41003088:{0|4|0xFFFFFFFB}
// PON_TEST: poke=0x41004088:{0|4} poke=0x41003148:{3|4} poke=0x41004148:{4|7}
PON_FUNC(0x0011D0D0) bool RimAI_HasSpecificWeaponDrawn(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimParam* params = cmd->params;
    s32 handle = params[0].i;
    RimActor* actor = Rim_FindActor(handle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command HasSpecificWeaponDrawn, could not find actor id %d", handle);
        return true;
    }
    s32 type = params[1].i;
    RimActor* held = actor->m_420;
    if (held != NULL && held->type == type && !(held->m_flags88 & 4))
        result->i = 1;
    held = actor->m_41C;
    if (held != NULL && held->type == type && !(held->m_flags88 & 4))
        result->i = 1;
    return true;
}

// 0x65: add mood layer params[0] (not -1) to the script actor's FightAI.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:{-1|0|3} poke=0x4040000C:int
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x41400864:{0|0x41600000|0x41600000}
PON_FUNC(0x0011D150) bool RimAI_AddMoodLayer(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    RimParam* params = cmd->params;
    s32 layer = params[0].i;
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command AddMoodLayer, could not find actor id %d\n", params[1].i);
        return true;
    }
    if (layer != -1 && actor->ai != NULL && actor->ai->m_864 != NULL) {
        actor->ai->m_864->AddMoodLayer_000615C2(layer, 1);
        RimLog_0012B5F2("Added Mood Layer %i\n", cmd->params[0].i);
    }
    return true;
}

// 0x7E: remove mood layer params[0] (not -1) from the script actor's FightAI.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:{-1|0|3}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x41400864:{0|0x41600000|0x41600000}
PON_FUNC(0x0011D1B5) bool RimAI_RemoveMoodLayer(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    s32 layer = cmd->params[0].i;
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command RemoveMoodLayer, could not find actor!\n");
        return true;
    }
    if (layer != -1 && actor->ai != NULL && actor->ai->m_864 != NULL) {
        actor->ai->m_864->RemoveMoodLayer_0005FE0C(layer);
        RimLog_0012B5F2("Removed Mood layer %i\n", cmd->params[0].i);
    }
    return true;
}

// 0xC1: remove every mood layer of actor params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x41400864:{0|0x41600000|0x41600000}
PON_FUNC(0x0011D21A) bool RimAI_RemoveAllMoodLayers(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command RemoveAllMoodLayer, could not find actor!\n");
        return true;
    }
    if (actor->ai != NULL && actor->ai->m_864 != NULL) {
        actor->ai->m_864->RemoveMoodLayer_0005FE0C(-1);
        RimLog_0012B5F2("Removed All moodlayers Mood layers for actor %i\n", actor->id);
    } else {
        RimLog_0012B5F2("Rim:RemoveAllMoodLayer, actor has no FightAI\n");
    }
    return true;
}

// 0xB8: whether the script actor's FightAI has mood layer params[0] (int).
// The not-found message's %d gets no argument (original).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:{-1|0|3} stub=0x0005C9E2:{-1|0|2}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x41400864:{0|0x41600000|0x41600000}
PON_FUNC(0x0011D27D) bool RimAI_HasMood(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    s32 layer = cmd->params[0].i;
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command HASMOOD, could not find actor id %d");
        return true;
    }
    if (layer != -1 && actor->ai != NULL && actor->ai->m_864 != NULL)
        result->i = actor->ai->m_864->FindMoodLayer_0005C9E2(layer) != -1;
    return true;
}

// ---- weapons, health -------------------------------------------------------------------
// Sets a weapon's ammunition: up to its clip size in the clip, the rest in the reserve.
// PON_TEST: args=ptr,{0|5|30|31|100|-3} ret=void poke=0x4000053C:0x40600000 poke=0x40600128:0x40610000
// PON_TEST: poke=0x40610030:{0|30|100} poke=0x4060009C:int
PON_FUNC(0x0011D2E8) void Rim_SetWeaponAmmo(RimActor* weapon, s32 count) {
    if (count <= weapon->weaponFX->record->clipSize) {
        weapon->weaponFX->ammo = (s16)count;
        weapon->weaponFX->reserve = 0;
        return;
    }
    s32 extra = count - weapon->weaponFX->record->clipSize;
    weapon->weaponFX->ammo = (s16)(count - extra);
    weapon->weaponFX->reserve = (s16)extra;
}

// 0x68: set the ammunition of the script actor's weapons (not the player's).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x40400004:int
// PON_TEST: poke=0x41000420:{0|0x41003000|0x41003000} poke=0x4100041C:{0|0x41004000|0x41003000}
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x40900144:{0x41020000|0x41020000|0x41000000}
PON_FUNC(0x0011D349) bool RimAI_SetAmmoCount(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command SetAmmoCount, could not find actor\n");
        return false;
    }
    RimActor* weapon = actor->m_420;
    if (weapon == NULL) {
        RimLog_0012B5F2("Rim command SetAmmoCount, could not find actor's weapon\n");
        return false;
    }
    s32 count = cmd->params[0].i;
    if (actor == Rim_Player()) {
        RimLog_0012B5F2("Rim command SetAmmoCount doesn't work for the player\n");
        return false;
    }
    Rim_SetWeaponAmmo(weapon, count);
    RimActor* left = actor->m_41C;
    if (left != NULL && left != actor->m_420)
        Rim_SetWeaponAmmo(left, count);
    return true;
}

// 0x69: whether the player's state (CSX3Player +8) is params[0] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|3|4} poke=0x002CF220:0x40D00000
// PON_TEST: poke=0x40D00008:{0|3|4}
PON_FUNC(0x0011D3D4) bool RimAI_IsPlayerState(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = g_pPlayer->m_state == cmd->params[0].i;
    return true;
}

// 0x6A: set the script actor's health to params[0] (float) times HpMax.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x40400004:float
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000|0x41400000} poke=0x41400864:{0|0x41600000|0x41600000|0xFFFFFFF0}
// PON_TEST: poke=0x41600028:{0|-5|100|3}
PON_FUNC(0x0011D3FA) bool RimAI_SetHealthPercent(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor != NULL && actor->ai != NULL && actor->ai->m_864 != NULL && (u32)actor->ai->m_864 + 0x10 != 0) {
        f32 health = (f32)actor->ai->m_864->hpMax * cmd->params[0].f;
        actor->health = health;
        actor->m_3C4 = health;
        return true;
    }
    RimLog_0012B5F2("Rim command SetHealthPercent: couldn't find actor or other info\n");
    return false;
}

// 0x96: subtract params[0] (float) from the script actor's health.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x40400004:float
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000|0x41400000} poke=0x41400864:{0|0x41600000|0x41600000|0xFFFFFFF0}
PON_FUNC(0x0011D45E) bool RimAI_SubtractHealth(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor != NULL && actor->ai != NULL && actor->ai->m_864 != NULL && (u32)actor->ai->m_864 + 0x10 != 0) {
        actor->SubtractHealth_000B3F36(cmd->params[0].f);
        if (actor->ai != NULL)
            actor->ai->m_6E0 = 0;
        return true;
    }
    RimLog_0012B5F2("Rim command SubtractHealth: couldn't find actor or other info\n");
    return false;
}

// 0x67: target the player (AI command 1 with the player's number).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x002EEC54:0x40900000
// PON_TEST: poke=0x40900144:{0|0x41020000|0x41020000} poke=0x4102014C:int
PON_FUNC(0x0011D4CA) bool RimAI_TargetPlayer(RimContext* ctx, void*, RimCommand*, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    RimActor* player = Rim_Player();
    if (player == NULL)
        return false;
    actor->brain->agent->Enqueue_0009A013(1, player->id, 0, 3);
    return true;
}

// 0x6F: whether actor params[0] holds anything (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000420:{0|0x41003000} poke=0x4100041C:{0|0x41004000}
PON_FUNC(0x0011D51B) bool RimAI_HasAnyWeapon(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command HasAnyWeapon: Failed to find actor\n");
        return false;
    }
    if (actor->m_420 != NULL || actor->m_41C != NULL)
        result->i = 1;
    return true;
}

// 0x70: whether actor params[0] has an item of type params[1] in its first
// four inventory slots (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x4040000C:{3|4}
// PON_TEST: poke=0x41000440:0x41700000 stub=0x0003B089:{0|0x41003000|0x41004000} poke=0x41003148:{3|5}
// PON_TEST: poke=0x41004148:{5|4}
PON_FUNC(0x0011D56B) bool RimAI_HasSpecificItem(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[0].i, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command HasSpecificItem: Failed to find actor\n");
        return true;
    }
    s32 type = params[1].i;
    for (s32 i = 0; i < 4; i++) {
        RimActor* item = actor->inventory->GetItem_0003B089(NULL, i, 1);
        if (item != NULL && item->type == type) {
            result->i = 1;
            break;
        }
    }
    return true;
}

// 0x72: move the script actor's AI to faction params[0] and reset its target and memory.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:int
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000}
PON_FUNC(0x0011D5E1) bool RimAI_ChangeFaction(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command ChangeFaction: Failed to find actor\n");
        return false;
    }
    s32 faction = cmd->params[0].i;
    if (actor->brain == NULL || actor->brain->agent == NULL) {
        Rim_ReportNoAI_0009D13E(actor->id);
        return false;
    }
    g_nimLocks_002FBEA8.ChangeFaction_0009DC69(actor->brain->agent, faction);
    actor->brain->Fn_00087D92(NULL, 0);
    actor->brain->agent->memory.Reset_0009C0B8();
    RimLog_0012B5F2("RIM - Changed faction for Actor: %i to Faction ID: %i\n", actor->id, faction);
    if (actor->ai != NULL) {
        actor->ai->m_664 = NULL;
        actor->ai->m_66C = 0;
        actor->ai->m_660 = NULL;
        actor->ai->m_668 = 0;
        actor->ai->m_670 = 0;
    }
    return true;
}

// 0x74: set (params[1] != 0) or clear AI attribute params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:int poke=0x4040000C:{0|1}
PON_FUNC(0x0011D6CF) bool RimAI_SetAttribute(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command SetAttribute: Failed to find actor\n");
        return false;
    }
    if (actor->brain != NULL && actor->brain->agent != NULL) {
        RimAIAgent* agent = actor->brain->agent;
        s32 attribute = cmd->params[0].i;
        if (cmd->params[1].i != 0)
            agent->SetAttribute_00017B23(attribute);
        else
            agent->ClearAttribute_00019817(attribute);
        return true;
    }
    Rim_ReportNoAI_0009D13E(actor->id);
    RimLog_0012B5F2("Rim command SetAttribute: AI Struct missing from actor\n");
    return false;
}

// 0x75: whether the script actor targets actor params[0] (brain target or AI +0x660) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x40400004:{5|6}
// PON_TEST: poke=0x411001B4:{0|0x41800000} poke=0x41800494:{5|7} poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x41400660:{0|0x41C00000} poke=0x41C0041C:0x41900000 poke=0x41900494:{6|8}
PON_FUNC(0x0011D739) bool RimAI_IsTargetingActor(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command IsTargetingActor: could not find actor (self)");
        return true;
    }
    if (actor->brain != NULL && actor->brain->m_1B4 != NULL &&
        actor->brain->m_1B4->handle == cmd->params[0].i) {
        result->i = 1;
        return true;
    }
    if (actor->ai != NULL && actor->ai->m_660 != NULL && actor->ai->m_660->actor->handle == cmd->params[0].i)
        result->i = 1;
    return true;
}

// 0x94: whether the script actor targets the player (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x002EEC54:0x40900000
// PON_TEST: poke=0x40900144:{0x41020000|0x41800000} poke=0x411001B4:{0|0x41020000|0x41030000}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x41400660:{0|0x41C00000}
// PON_TEST: poke=0x41C0041C:{0x41020000|0x41800000}
PON_FUNC(0x0011D7C3) bool RimAI_IsTargetingPlayer(RimContext* ctx, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command IsTargetingPlayer: could not find actor (self)");
        return true;
    }
    if (actor->brain != NULL && actor->brain->m_1B4 != NULL && actor->brain->m_1B4 == Rim_Player()) {
        result->i = 1;
        return true;
    }
    if (actor->ai != NULL && actor->ai->m_660 != NULL && actor->ai->m_660->actor == Rim_Player())
        result->i = 1;
    return true;
}

// 0x76: whether the camera actor (or the script actor) is stunned (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cam poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x414002B8:{0|0x3F800000|0xBF800000|0x7FC00000}
PON_FUNC(0x0011D841) bool RimAI_IsStunned(RimContext* ctx, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActorAI* ai;
    if (g_cameraActor_0030F7C0 != NULL) {
        ai = (*g_cameraActor_0030F7C0)->ai;
    } else {
        RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
        if (actor == NULL) {
            RimLog_0012B5F2("Rim command IsStunned : could not find actor");
            return true;
        }
        ai = actor->ai;
        if (ai == NULL)
            return true;
    }
    result->i = ai->stun > 0.0f;
    return true;
}

// ---- AI state queries, impulses ------------------------------------------------------
// 0x77: whether the script actor is bullet-dodging (AI flag 0x1000000) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x414005D4:{0|0x1000000|0xFEFFFFFF}
PON_FUNC(0x0011D8A9) bool RimAI_IsBulletDodging(RimContext* ctx, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL)
        RimLog_0012B5F2("Rim command IsBulletDodging : could not find actor");
    else if (actor->ai != NULL && (actor->ai->m_flags5D4 & 0x1000000))
        result->i = 1;
    return true;
}

// 0x78: whether the script actor is in focus (AI flag 0x100) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x414005D4:{0|0x100|0xFFFFFEFF}
PON_FUNC(0x0011D8F7) bool RimAI_IsInFocus(RimContext* ctx, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL)
        RimLog_0012B5F2("Rim command IsInFocus : could not find actor");
    else if (actor->ai != NULL && (actor->ai->m_flags5D4 & 0x100))
        result->i = 1;
    return true;
}

// 0x7A: physics impulse on the script actor at its position (params[0],
// params[1] floats; params[2]-[4] flags), strengths 100.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:float poke=0x4040000C:float
// PON_TEST: poke=0x40400014:{0|1} poke=0x4040001C:{0|1} poke=0x40400024:{0|1} poke=0x410000CC:float
// PON_TEST: poke=0x410000D0:float poke=0x410000D4:float poke=0x002EEC54:0x40900000
PON_FUNC(0x0011D945) bool RimAI_ActorImpulse(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command ActorImpulse : could not find actor");
        return true;
    }
    RimParam* params = cmd->params;
    f32 a = params[0].f;
    f32 b = params[1].f;
    bool flag2 = params[2].i != 0;
    bool flag3 = cmd->params[3].i != 0;
    bool flag4 = cmd->params[4].i != 0;
    Physics_ActorImpulse_0008CBAB(g_gamePointers, actor, a, b, actor->pos, (s32)b, flag2, b, 100.0f, 100.0f, flag3,
                                  flag4);
    return true;
}

// 0x7B: physics impulse on a background object at the script actor's position.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:float poke=0x4040000C:float
// PON_TEST: poke=0x40400014:float poke=0x002EEC54:0x40900000
PON_FUNC(0x0011DA15) bool RimAI_BGImpulse(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command BGImpulse : could not find actor");
        return true;
    }
    RimParam* params = cmd->params;
    Physics_BGImpulse_000C3740(g_gamePointers, actor, params[0].f, params[1].f, &actor->pos, params[2].f, 0, 0, 0);
    return true;
}

// 0x7C: whether the script actor sees its target (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x411001B4:{0|0x41800000} stub=0x0008DB0C:{0|1|0x100}
PON_FUNC(0x0011DA74) bool RimAI_HasLOSToTarget(RimContext* ctx, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command HasLOSToTarget : could not find actor");
        return true;
    }
    RimActorBrain* brain = actor->brain;
    if (brain != NULL && brain->m_1B4 != NULL && brain->HasLineOfSight_0008DB0C(brain->m_1B4))
        result->i = 1;
    return true;
}

// 0xAA: whether actors params[0] and params[1] see each other (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=two stub=0x00085879:{0|1|0x100}
PON_FUNC(0x0011DAD3) bool RimAI_HasLOSBetween(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimParam* params = cmd->params;
    RimActor* a = Rim_FindActor(params[0].i, 0, 0);
    if (a == NULL) {
        RimLog_0012B5F2("Rim command HasLOSToTarget : could not find Actor1\n");
        return false;
    }
    RimActor* b = Rim_FindActor(params[1].i, 0, 0);
    if (b == NULL) {
        RimLog_0012B5F2("Rim command HasLOSToTarget : could not find Actor2\n");
        return false;
    }
    result->i = Actor_LOSBlocked_00085879(a, b, 0) == 0;
    return true;
}

// 0x89: whether actor params[1]'s AI flags have any of the bits params[0] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:{0|0x200|0x100100}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x414005D4:{0|0x200|0x100000}
PON_FUNC(0x0011DB44) bool RimAI_CheckStateActor(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[1].i, 0, 0);
    if (actor == NULL)
        RimLog_0012B5F2("Rim command CheckStateActor : could not find actor");
    else if (actor->ai != NULL && (params[0].i & actor->ai->m_flags5D4))
        result->i = 1;
    return true;
}

// 0x7D: whether the script actor's AI flags have any of the bits params[0] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:{0|0x200|0x100100}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x414005D4:{0|0x200|0x100000}
PON_FUNC(0x0011DB99) bool RimAI_CheckState(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL)
        RimLog_0012B5F2("Rim command CheckState : could not find actor");
    else if (actor->ai != NULL && (actor->ai->m_flags5D4 & cmd->params[0].i))
        result->i = 1;
    return true;
}

// ---- weapons, fading, tethers ----------------------------------------------------------
// 0x7F: make the script actor drop its weapon (AI function +0x5F0 with 9).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x414005F0:0x00017DEF
PON_FUNC(0x0011DBF0) bool RimAI_DropWeapon(RimContext* ctx, void*, RimCommand*, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command DropWeapon : could not find actor");
    } else if (actor->ai != NULL) {
        RimActorAI* ai = actor->ai;
        ai->m_5F0(9, ai, 0);
    }
    return true;
}

// Fade target: params[1] percent of 128 (from 127 up: 128).
inline void Rim_SetFade(RimActor* actor, RimParam* params) {
    actor->fadeTarget = params[1].f * 1.28f;
    if (actor->fadeTarget >= 127.0f)
        actor->fadeTarget = 128.0f;
}

// 0x80: fade the script actor (inactive ones too when params[3] != 0) to
// params[1] over params[2] frames.
// PON_FIXTURE fade: use=actor poke=0x4040000C:{0|0x42C80000|0x42C60000|0x42C60001|0x7FC00000|0xC2C80000}
// PON_FIXTURE fade: poke=0x40400014:{0|5|-3} poke=0x4040001C:{0|1|0x100}
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=fade
PON_FUNC(0x0011DC33) bool RimAI_ActorFade(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, params[3].i != 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command ActorFade : could not find actor");
        return true;
    }
    Rim_SetFade(actor, params);
    actor->fadeFrames = (f32)cmd->params[2].i;
    if (actor->fadeFrames == 0.0f)
        actor->fadeCurrent = actor->fadeTarget;
    RimLog_0012B5F2("Rim command ActorFade  %i over %i frames\n", (double)actor->fadeTarget, (double)actor->fadeFrames);
    return true;
}

// 0xDB: as 0x80, also setting actor flag 0x400 (+0x8C) (cross-fade).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=fade poke=0x4100008C:int
PON_FUNC(0x0011DCE5) bool RimAI_ActorCrossFade(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, params[3].i != 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command ActorFade : could not find actor");
        return true;
    }
    Rim_SetFade(actor, params);
    actor->fadeFrames = (f32)cmd->params[2].i;
    if (actor->fadeFrames == 0.0f)
        actor->fadeCurrent = actor->fadeTarget;
    actor->m_flags8C |= 0x400;
    RimLog_0012B5F2("Rim command ActorCrossFade  %i over %i frames\n", (double)actor->fadeTarget,
                    (double)actor->fadeFrames);
    return true;
}

// 0x86: weapon drop of the script actor (inactive ones too): 0x0015ED61 with
// game flag 0x400 set (params[1] != 0) or 0x0015EAAA. The not-found message
// says DropWeapon.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:{0|1} poke=0x002EEC54:0x40900000
// PON_TEST: poke=0x40900000:int
PON_FUNC(0x0011DDA3) bool RimAI_DropWeapon2(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 1, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command DropWeapon : could not find actor");
    } else if (cmd->params[1].i != 0) {
        g_gamePointers->m_000 |= 0x400;
        Actor_Fn_0015ED61(actor);
    } else {
        Actor_Fn_0015EAAA(actor);
    }
    return true;
}

// 0x81: tether the script actor to actor params[1] with radius params[2]; an
// active goal its brain still has is cancelled.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=two poke=0x40400014:int poke=0x41200008:{0|1|0xFFFFFFFE}
// PON_TEST: poke=0x41100314:{0|0x80|0x7F} stub=0x00098C7F:{0|1|0x100}
PON_FUNC(0x0011DDEE) bool RimAI_TetherToActor(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL)
        return false;
    RimAIAgent* agent = actor->brain->agent;
    if (agent == NULL)
        return false;
    RimParam* params = cmd->params;
    RimActor* target = Rim_FindActor(params[1].i, 0, 0);
    s32 radius = params[2].i;
    if (target == NULL)
        return false;
    agent->TetherToActor_00098E6A(target, radius);
    RimLog_0012B5F2("Tethered actor %s (%i) to actor %i with %i radius\n", actor->m_class->name, actor->id,
                    target->id, radius);
    if (agent->m_flags08 & 1) {
        RimActorBrain* brain = actor->brain;
        if (!agent->Fn_00098C7F(brain->m_214, brain->m_314, 0.0f)) {
            agent->Fn_00097945(0, 0, 0);
            RimTrace("Warning! old destination found in tethered subject's brain. Goal is now canceled\n");
        }
    }
    return true;
}

// 0x82: tether the script actor to trigger params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor stub=0x00118C5F:{0|0x40A40000|0x40A40000}
PON_FUNC(0x0011DEC6) bool RimAI_TetherToTrigger(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    RimTrigger* trigger = Rim_FindTrigger(cmd->params[1].i, NULL);
    if (trigger == NULL)
        return false;
    actor->brain->agent->TetherToTrigger_00098EE1(trigger);
    RimLog_0012B5F2("Tethered actor %s (%i) to Trigger %s \n", actor->m_class->name, actor->id, trigger);
    return true;
}

// 0x83: break the script actor's tether.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor
PON_FUNC(0x0011DF40) bool RimAI_BreakTether(RimContext* ctx, void*, RimCommand*, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    RimAIAgent* agent = actor->brain->agent;
    agent->tether6D0 = 0;
    agent->tetherTrigger = NULL;
    agent->tether6DA = 0;
    RimLog_0012B5F2("Breaking Tether on %s (%i)\n", actor->m_class->name, actor->id);
    return true;
}

// 0xEC: whether params[2] (float) reaches one of the four AI values of
// 0x00119135 (int; which = params[1], 5-7 only with AI flag 0x800).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x4040000C:{0|1|2|3|4|5|6|7|8}
// PON_TEST: poke=0x40400014:{0|0x3F800000|0x7FC00000|0xBF800000} poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x41400260:{0|0x3F800000|0x7FC00000} poke=0x41400264:{0|0x40000000} poke=0x41400268:{0|0x3F000000}
// PON_TEST: poke=0x4140026C:{0x3F800000|0xFFC00000} poke=0x414005D4:{0|0x800}
PON_FUNC(0x0011DFA0) bool RimAI_IsPerformingAttackItemLess(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL || actor->ai == NULL) {
        RimLog_0012B5F2("Rim command IsPerformingAttackItemLess: Failed to find actor\n");
        return true;
    }
    RimActorAI* ai = actor->ai;
    RimParam* params = cmd->params;
    f32 value = params[2].f;
    f32 limit;
    switch (params[1].i) {
    case 1:
        limit = ai->m_260;
        break;
    case 2:
        limit = ai->m_268;
        break;
    case 3:
        limit = ai->m_26C;
        break;
    case 4:
        limit = ai->m_264;
        break;
    case 5:
        if (!(ai->m_flags5D4 & 0x800))
            return true;
        limit = ai->m_260;
        break;
    case 6:
        if (!(ai->m_flags5D4 & 0x800))
            return true;
        limit = ai->m_268;
        break;
    case 7:
        if (!(ai->m_flags5D4 & 0x800))
            return true;
        limit = ai->m_26C;
        break;
    default:
        return true;
    }
    if (value >= limit)
        result->i = 1;
    return true;
}

// ---- attack queries, melee, critters ---------------------------------------------------
// 0x84: whether one of the four AI values of 0x00119135 is 0 for the script
// actor (int; inline twin of Rim_IsAIValueZero).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x40400004:{0|1|2|3|4|5|6|7|8}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x41400260:{0|0x3F800000|0x7FC00000}
// PON_TEST: poke=0x41400264:{0|0x40000000} poke=0x41400268:{0|0x80000000|0x3F000000}
// PON_TEST: poke=0x4140026C:{0|0xFFC00000} poke=0x414005D4:{0|0x800}
PON_FUNC(0x0011E048) bool RimAI_IsPerformingAttack(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->ai == NULL) {
        RimLog_0012B5F2("Rim command IsPerformingAttack: Failed to find actor\n");
        return true;
    }
    RimActorAI* ai = actor->ai;
    f32 value;
    switch (cmd->params[0].i) {
    case 1:
        value = ai->m_260;
        break;
    case 2:
        value = ai->m_268;
        break;
    case 3:
        value = ai->m_26C;
        break;
    case 4:
        value = ai->m_264;
        break;
    case 5:
        if (!(ai->m_flags5D4 & 0x800))
            return true;
        value = ai->m_260;
        break;
    case 6:
        if (!(ai->m_flags5D4 & 0x800))
            return true;
        value = ai->m_268;
        break;
    case 7:
        if (!(ai->m_flags5D4 & 0x800))
            return true;
        value = ai->m_26C;
        break;
    default:
        return true;
    }
    if (value == 0.0f)
        result->i = 1;
    return true;
}

// 0x85: whether the script actor is on the ceiling (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor stub=0x00083571:{0|1|0x100}
PON_FUNC(0x0011E0FF) bool RimAI_IsOnCeiling(RimContext* ctx, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor != NULL && actor->brain != NULL)
        result->i = (u8)actor->brain->IsOnCeiling_00083571();
    else
        RimLog_0012B5F2("Rim command IsOnCeiling: Failed to find actor\n");
    return true;
}

// 0x88: melee on (params[1] != 0) or off for the script actor.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:{0|1|0x100}
PON_FUNC(0x0011E14A) bool RimAI_SetMelee(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    bool on = cmd->params[1].i != 0;
    if (actor == NULL || actor->brain == NULL)
        return false;
    RimLog_0012B5F2("Setting AI %s (%i) melee value to %s\n", actor->m_class->name, actor->id, on ? "true" : "false");
    if (on)
        actor->brain->MeleeOn_0008D271(0);
    else
        actor->brain->MeleeOff_0008790F(0);
    return true;
}

// 0x87: whether the script actor's +0xA0 has any of the bits params[0] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:{0|1|6} poke=0x410000A0:{0|2|4}
PON_FUNC(0x0011E1CB) bool RimAI_CheckInputFlag(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor != NULL && actor->brain != NULL)
        result->i = (actor->m_flagsA0 & cmd->params[0].i) != 0;
    else
        RimLog_0012B5F2("Rim command CheckInputFlag: Failed to find actor\n");
    return true;
}

// 0x8A: whether actor params[0] was last damaged with type params[1] and at
// most params[2] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x4040000C:{1|2} poke=0x40400014:{0|5|10}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x41400868:{1|2} poke=0x4140086C:{0x40A00000|0x7FC00000|0}
PON_FUNC(0x0011E220) bool RimAI_LastDamageType(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL || actor->ai == NULL) {
        RimLog_0012B5F2("Rim command LastDamageType: Failed to find actor\n");
        return true;
    }
    RimParam* params = cmd->params;
    RimActorAI* ai = actor->ai;
    if (ai->lastDamageType == params[1].i && (f32)params[2].i >= ai->lastDamage)
        result->i = 1;
    return true;
}

// 0x8B: critter params[3] follows a BRP chain (params[0], params[1], params[2] float).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:int poke=0x4040000C:int poke=0x40400014:float
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000}
PON_FUNC(0x0011E285) bool RimAI_CritterFollowBRPChain(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(cmd->params[3].i, 0, 0);
    if (actor == NULL || actor->ai == NULL) {
        RimLog_0012B5F2("Rim command CritterFollowBRPChain: Failed to find actor\n");
        return false;
    }
    RimParam* params = cmd->params;
    Critter_FollowBRPChain_000BEBEE(params[0].i, actor, params[1].i, params[2].f, 1);
    return true;
}

// 0xE9: critter params[1] targets BRP (params[0], params[2]; flag params[3]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:int poke=0x40400014:int
// PON_TEST: poke=0x4040001C:{0|1} poke=0x41000178:{0|0x41400000|0x41400000}
PON_FUNC(0x0011E2D7) bool RimAI_CritterSetTargetBRP(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[1].i, 0, 0);
    if (actor == NULL || actor->ai == NULL) {
        RimLog_0012B5F2("Rim command CritterSetTargetBRP: Failed to find actor\n");
        return false;
    }
    Critter_SetTargetBRP_000BEBC2(params[0].i, actor, params[2].i, 1.0f, params[3].i != 0);
    return true;
}

// "pair": Rim_FindActor returns two actors (0x41000000 / 0x41800000, or none),
// whose AI values 0x00119135 reads (run for real: the caller keeps EDX across it).
// PON_FIXTURE pair: use=cmd stub=0x00118B0A:{0|0x41000000|0x41800000|0x41800000} execute=0x00119135
// PON_FIXTURE pair: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x41800178:{0|0x41C00000|0x41C00000}
// PON_FIXTURE pair: poke=0x41400260:{0|0x3F800000} poke=0x41400268:{0|0x3F800000} poke=0x4140026C:{0|0x3F800000}
// PON_FIXTURE pair: poke=0x41C00260:{0|0x3F800000} poke=0x41C00268:{0|0x3F800000} poke=0x41C0026C:{0|0x3F800000}
// PON_FIXTURE pair: poke=0x414005D4:{0|0x800} poke=0x41C005D4:{0|0x800} poke=0x40400014:{0|1|2|3|7}

// 0x8F: whether actors params[0] and params[1] both have AI value params[2] at 0 (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=pair
PON_FUNC(0x0011E32F) bool RimAI_CheckSimultaneousAttack(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimParam* params = cmd->params;
    RimActor* a = Rim_FindActor(params[0].i, 0, 0);
    RimActor* b = Rim_FindActor(params[1].i, 0, 0);
    s32 which = params[2].i;
    if (a == NULL || b == NULL) {
        RimLog_0012B5F2("Rim command CheckSimultaneousAttack: Failed to find actor\n");
        return true;
    }
    result->i = Rim_IsAIValueZero(a, which) && Rim_IsAIValueZero(b, which);
    return true;
}

// 0x90: whether actors params[0] and params[1] both have AI value 3 or 7 at 0 (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=pair
PON_FUNC(0x0011E3A1) bool RimAI_CheckForPowerBubble(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimParam* params = cmd->params;
    RimActor* a = Rim_FindActor(params[0].i, 0, 0);
    RimActor* b = Rim_FindActor(params[1].i, 0, 0);
    if (a == NULL || b == NULL) {
        RimLog_0012B5F2("Rim command CheckForPowerBubble: Failed to find actor\n");
        return true;
    }
    if ((Rim_IsAIValueZero(a, 3) || Rim_IsAIValueZero(a, 7)) &&
        (Rim_IsAIValueZero(b, 3) || Rim_IsAIValueZero(b, 7)))
        result->i = 1;
    return true;
}

// ---- picking things up, distances -----------------------------------------------------------
// 0x91: make the script actor hold item params[0] (inactive ones too); with
// params[1] != 0 it is equipped first (AI function 0x23, 0x000B58D2).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=two poke=0x4040000C:{0|1}
// PON_TEST: poke=0x41000178:0x41400000 poke=0x414005F0:0x00017DEF stub=0x000B64FA:{0|1|0x100}
// PON_TEST: stub=0x000AF083:{0|1} poke=0x002EEC54:0x40900000 poke=0x40900000:{0|0x10}
PON_FUNC(0x0011E433) bool RimAI_ForcePickup(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    RimParam* params = cmd->params;
    RimActor* item = Rim_FindActor(params[0].i, 1, 0);
    bool equip = params[1].i != 0;
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command ForcePickup: actor not found\n");
        return true;
    }
    if (item == NULL) {
        RimLog_0012B5F2("Rim command ForcePickup: item not found\n");
        return true;
    }
    RimLog_0012B5F2("Forcing Character: %s (%i) to hold %s\n", actor->m_class->name, actor->id, item->m_class->name);
    if (equip) {
        RimActorAI* ai = actor->ai;
        ai->m_5F0(0x23, ai, 0);
        Actor_Fn_000B58D2(actor, 0);
    }
    if (!Actor_Attach_000B64FA(actor, item, equip)) {
        RimLog_0012B5F2("Failure in ForcePickup.  Item not picked up\n");
        return false;
    }
    if (!actor->IsPlayer_000AF083() || (g_gamePointers->m_000 & 0x10))
        Actor_EquipFromInventory_00049CFC(actor, item->m_class->type);
    return true;
}

// 0x9E: the script actor goes for a weapon within 100 units (unless it holds one).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor stub=0x000835F1:{0|1|0x100}
// PON_TEST: stub=0x00087547:{0|0x41800000} poke=0x41800144:0x41300000 poke=0x418000CC:float
PON_FUNC(0x0011E51E) bool RimAI_PickupAWeapon(RimContext* ctx, void*, RimCommand*, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL) {
        RimLog_0012B5F2("Rim command Pickup A Weapon: actor not found\n");
        return true;
    }
    if (actor->brain->IsHoldingWeapon_000835F1()) {
        RimLog_0012B5F2("RIM:Pickup A Weapon: Character: %s (%i) Already holding a weapon. Not picking up anything\n",
                        actor->m_class->name, actor->id);
        return true;
    }
    RimActor* weapon = actor->brain->FindWeapon_00087547(100);
    if (weapon != NULL) {
        actor->brain->agent->EnqueueAt_00099AEB(weapon->pos, 10, 0);
        actor->brain->m_30C = weapon;
        RimLog_0012B5F2("RIM:Pickup A Weapon: Character: %s (%i) is going to pickup %s\n", actor->m_class->name,
                        actor->id, weapon->m_class->name);
    } else {
        RimLog_0012B5F2("RIM:Pickup A Weapon: Character: %s (%i) Could not find anything to pick up\n",
                        actor->m_class->name, actor->id);
    }
    return true;
}

// 0x93: stun actor params[0] for params[1] * 2 (and clear FightAI +0x428/+0x42C).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x41400864:{0|0x41600000}
PON_FUNC(0x0011E612) bool RimAI_Stun(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[0].i, 0, 0);
    if (actor != NULL && actor->ai != NULL) {
        actor->ai->stun = (f32)(params[1].i << 1);
        if (actor->ai->m_864 != NULL) {
            actor->ai->m_864->m_428 = 0;
            actor->ai->m_864->m_42C = 0;
        }
    }
    return true;
}

// 0x95: set (params[2] != 0) or clear bit params[1] of actor params[0]'s
// running animation (+0x44).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:{0|5|31|33} poke=0x40400014:{0|1}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x414006D4:{0|0x41500000} poke=0x41500044:int
PON_FUNC(0x0011E67E) bool RimAI_SetAnimFlag(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor != NULL && actor->ai != NULL && actor->ai->m_animState != NULL) {
        RimParam* params = cmd->params;
        RimAnimState* anim = actor->ai->m_animState;
        u32 bit = 1u << (params[1].i & 31);
        if (params[2].i != 0)
            anim->m_flags44 |= bit;
        else
            anim->m_flags44 &= ~bit;
    }
    return true;
}

// 0x92: call 0x000BEB9B(params[0], actor params[2], params[1] float).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:int poke=0x4040000C:float
PON_FUNC(0x0011E6D7) bool RimAI_Fn_BEB9B(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(cmd->params[2].i, 0, 0);
    if (actor == NULL)
        return false;
    RimParam* params = cmd->params;
    Fn_000BEB9B(params[0].i, actor, params[1].f);
    return true;
}

// Which of b and c is nearer to a: 1 = b, 2 = c, 0 = equal (or NaN).
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=128 execute=0x00017DC0 poke=0x40000100:float poke=0x40000104:float
// PON_TEST: poke=0x40000108:float poke=0x40100100:{0|0x3F800000} poke=0x40100104:float poke=0x40100108:float
// PON_TEST: poke=0x40200100:{0|0x3F800000} poke=0x40200104:float poke=0x40200108:{0|0x7FC00000}
PON_FUNC(0x0011E710) s32 Rim_NearerOf(const Vec3* a, const Vec3* b, const Vec3* c) {
    f32 db = (f32)Vec3_DistanceSq_00017DC0(a, b);
    f32 dc = (f32)Vec3_DistanceSq_00017DC0(a, c);
    if (dc > db)
        return 1;
    if (db > dc)
        return 2;
    return 0;
}

// 0x97: which of triggers params[0] / params[1] is nearer to the script actor (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor stub=0x00118C5F:{0|0x40A40000|0x40A50000}
// PON_TEST: stub=0x0011E710:{0|1|2}
PON_FUNC(0x0011E759) bool RimAI_NearerTrigger(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 1;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor != NULL) {
        RimTrigger* a = Rim_FindTrigger(cmd->params[0].i, NULL);
        RimTrigger* b = Rim_FindTrigger(cmd->params[1].i, NULL);
        if (a != NULL && b != NULL)
            result->i = Rim_NearerOf(&actor->pos, &a->pos, &b->pos);
    }
    return true;
}

// 0x99: which of actors params[0] / params[1] is nearer to the script actor (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=two stub=0x0011E710:{0|1|2}
PON_FUNC(0x0011E7D0) bool RimAI_NearerActor(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 1;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor != NULL) {
        RimParam* params = cmd->params;
        RimActor* a = Rim_FindActor(params[0].i, 0, 0);
        RimActor* b = Rim_FindActor(params[1].i, 0, 0);
        if (a != NULL && b != NULL)
            result->i = Rim_NearerOf(&actor->pos, &a->pos, &b->pos);
    }
    return true;
}

// ---- existence, ranges, drawing weapons -------------------------------------------------
// 0x9A: whether the script actor exists (inactive ones too when params[1] != 0) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:{0|1|0x100}
PON_FUNC(0x0011E84E) bool RimAI_ActorExists(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = Rim_FindActor(ctx->actorHandle, cmd->params[1].i != 0, 0) != NULL;
    return true;
}

// 0x9B: whether actor params[0] is within params[1] units of the script actor (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=two poke=0x4040000C:{0|5|100|-1}
PON_FUNC(0x0011E884) bool RimAI_IsWithinRange(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL)
        return true;
    RimParam* params = cmd->params;
    RimActor* other = Rim_FindActor(params[0].i, 0, 0);
    s32 range = params[1].i;
    if (other == NULL)
        return true;
    Vec3 d;
    d.x = actor->pos.x - other->pos.x;
    d.y = actor->pos.y - other->pos.y;
    d.z = actor->pos.z - other->pos.z;
    x87 length = Vec3_Length_00019E36(&d);
    result->i = (x87)range >= length;
    return true;
}

// 0x9D: whether the script actor's +0x4D4 or +0x4D8 is set (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x410004D4:{0|1} poke=0x410004D8:{0|7}
PON_FUNC(0x0011E93A) bool RimAI_Has4D4(RimContext* ctx, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL)
        return false;
    if (actor->m_4D8 != 0 || actor->m_4D4 != 0)
        result->i = 1;
    return true;
}

// 0x9F: actor call 0x0012A113 with trigger params[1] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor stub=0x00118C5F:{0|0x40A40000|0x40A40000}
// PON_TEST: stub=0x0012A113:{0|1|0x100}
PON_FUNC(0x0011E97B) bool RimAI_ActorTrigger12A113(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor != NULL) {
        RimTrigger* trigger = Rim_FindTrigger(cmd->params[1].i, NULL);
        if (trigger != NULL)
            result->i = (u8)Actor_Fn_0012A113(actor, trigger);
    }
    return true;
}

// 0xA0: whether bit params[1] of actor params[0]'s running animation (+0x44) is set (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:{0|5|31|33}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x414006D4:{0|0x41500000} poke=0x41500044:int
PON_FUNC(0x0011E9CC) bool RimAI_GetAnimFlag(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[0].i, 0, 0);
    if (actor != NULL && actor->ai != NULL && actor->ai->m_animState != NULL) {
        if (actor->ai->m_animState->m_flags44 & (1u << (params[1].i & 31)))
            result->i = 1;
    }
    return true;
}

// 0xA1: mark marker params[0] as not spawned.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd stub=0x00118C29:{0|0x40990000} poke=0x40990054:int
PON_FUNC(0x0011EA20) bool RimAI_ResetMarker(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimMarker* marker = Rim_FindMarker(cmd->params[0].i);
    if (marker == NULL)
        return false;
    marker->m_flags54 &= ~4u;
    return true;
}

// 0xA2: actor params[0]'s +0x15C / +0x160 = params[1] / params[2] (as floats).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int poke=0x40400014:int
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000}
PON_FUNC(0x0011EA3E) bool RimAI_Set15C(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor != NULL && actor->ai != NULL) {
        RimParam* params = cmd->params;
        s32 b = params[2].i;
        actor->m_15C = (f32)params[1].i;
        actor->m_160 = (f32)b;
    }
    return true;
}

// 0xA4: draw (params[1] != 0) the inventory weapon of type params[0], else the
// first one with weapon state; or put the drawn weapon away.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x40400004:{3|4} poke=0x4040000C:{0|1}
// PON_TEST: poke=0x41000440:0x41700000 stub=0x0003B089:{0|0x41003000|0x41004000} poke=0x41003148:{3|5}
// PON_TEST: poke=0x41004148:{5|4} poke=0x4100343C:{0|0x41005000} poke=0x4100443C:{0|0x41006000}
// PON_TEST: poke=0x41000420:{0|0x41004000} poke=0x41000178:0x41400000 poke=0x414005D4:int
PON_FUNC(0x0011EA85) bool RimAI_DrawWeapon(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("RIM DrawWeapon: actor not found! \n");
        return true;
    }
    RimParam* params = cmd->params;
    if (params[1].i == 0) {
        if (actor->m_420 != NULL)
            Actor_Fn_000B58D2(actor, 0);
        return true;
    }
    s32 type = params[0].i;
    RimActor* item;
    s32 i;
    for (i = 0; i < 4; i++) {
        item = actor->inventory->GetItem_0003B089(NULL, i, 1);
        if (item != NULL && item->type == type)
            goto found;
    }
    for (i = 0; i < 4; i++) {
        item = actor->inventory->GetItem_0003B089(NULL, i, 1);
        if (item != NULL && item->weaponFX != NULL)
            goto found;
    }
    return true;
found:
    actor->m_434 = 1;
    if (actor->m_420 != NULL)
        Actor_Fn_000B58D2(actor, 0);
    Actor_Fn_000B4F02(actor, item, 1);
    Actor_Fn_000B59FB(actor, item, 1, 1, -1);
    actor->ai->m_flags5D4 &= 0xFDEFFF7A;
    actor->ai->m_flags5D4 |= 0x100000;
    return true;
}

// 0xA5: whether the script actor exists, inactive ones too (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor
PON_FUNC(0x0011EB7B) bool RimAI_ActorExistsAny(RimContext* ctx, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = Rim_FindActor(ctx->actorHandle, 1, 0) != NULL;
    return true;
}

// ---- misc, spawning at actors, squads --------------------------------------------------
// 0xA7: not implemented.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x0011EBA5) bool RimAI_NYI(RimContext*, void*, RimCommand*, RimParam*) {
    RimLog_0012B5F2("This function is NYI\n");
    return true;
}

// 0xA8: whether actor params[0] was last damaged by actor params[1] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=two poke=0x411001DC:{0|0x41800000|0x41000000}
PON_FUNC(0x0011EBB3) bool RimAI_LastDamagedBy(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimParam* params = cmd->params;
    s32 handle = params[0].i;
    RimActor* actor = Rim_FindActor(handle, 0, 0);
    if (actor == NULL || actor->brain == NULL) {
        RimLog_0012B5F2("LastDamagedBy: failed to find actor %d\n", handle);
        return false;
    }
    RimActor* by = actor->brain->lastDamagedBy;
    if (by == NULL)
        return true;
    s32 otherHandle = params[1].i;
    RimActor* other = Rim_FindActor(otherHandle, 0, 0);
    if (other == NULL) {
        RimLog_0012B5F2("LastDamagedBy: failed to find actor %d\n", otherHandle);
        return false;
    }
    if (by == other)
        result->i = 1;
    return true;
}

// 0xA9: whether the script actor uses up ammunition (brain +0x188 = params[0] != 0).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:{0|1|0x100}
PON_FUNC(0x0011EC30) bool RimAI_UseAmmo(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL) {
        RimLog_0012B5F2("RIM UseAmmo: actor not found!\n");
        return false;
    }
    actor->brain->useAmmo = cmd->params[0].i != 0;
    return true;
}

// 0xAB: spawn the actor of marker params[0] (which must not exist yet) at the
// position, orientation and zone of actor params[1], through a copy of the marker.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd stub=0x00118B0A:{0|0|0x41000000|0x41000000}
// PON_TEST: stub=0x00118C29:{0|0x40990000|0x40990000} poke=0x41000120:float poke=0x41000124:float
// PON_TEST: poke=0x41000128:float poke=0x410001A0:0x41F00000 poke=0x41F00004:int
// PON_TEST: stub=0x000B1ACD:{0|0x41800000} poke=0x002EEC50:{0|1|0x55}
PON_FUNC(0x0011EC76) bool RimAI_SpawnAtActorPosition(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    s32 handle = params[0].i;
    if (Rim_FindActor(handle, 0, 0) != NULL) {
        RimLog_0012B5F2("SpawnAtActorPosition: Actor %d already exists! Failing\n", handle);
        return false;
    }
    RimMarker* marker = Rim_FindMarker(handle);
    if (marker == NULL) {
        RimLog_0012B5F2("SpawnAtActorPosition: Failed to find marker %d. Failing\n", handle);
        return false;
    }
    s32 targetHandle = params[1].i;
    RimActor* target = Rim_FindActor(targetHandle, 0, 0);
    if (target == NULL) {
        RimLog_0012B5F2("SpawnAtActorPosition: Failed to find target actor %d! Failing\n", targetHandle);
        return false;
    }
    RimMarker local;
    local.Assign_000AE1F8(*marker);
    local.pos.x = target->m_120.x;
    local.pos.y = target->m_120.y;
    local.pos.z = target->m_120.z;
    local.zone = target->zone->number;
    local.matrix = target->m_matrix;
    local.matrix.m[12] = local.pos.x;
    local.matrix.m[13] = local.pos.y;
    local.matrix.m[14] = local.pos.z;
    u8 wasSpawning = g_spawning_002EEC50;
    g_spawning_002EEC50 = 1;
    RimActor* spawned = Actor_SpawnFromMarker_000B1ACD(&local, 1);
    g_spawning_002EEC50 = wasSpawning;
    if (spawned == NULL) {
        RimLog_0012B5F2("SpawnAtActorPosition: SX2SpawnMarker failed\n");
        return false;
    }
    return true;
}

// 0xAC: set the script actor's melee vortex (brain +0x31C) to params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:int
PON_FUNC(0x0011ED83) bool RimAI_OverrideMeleeVortex(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL) {
        RimLog_0012B5F2("RIM Override Melee Vortex: actor not found!\n");
        return false;
    }
    s32 vortex = cmd->params[0].i;
    actor->brain->meleeVortex = (f32)vortex;
    RimLog_0012B5F2("RIM OverrideMeleeVortex: %s(#%i) Melee Vortex set to %i \n", actor->m_class->m_48, actor->id,
                    vortex);
    return true;
}

// "squad": the group 0x002FBEA8 finds squad params[0] (or not).
// PON_FIXTURE squad: use=actor poke=0x40400004:int stub=0x0009CBA8:{0|0x41A00000|0x41A00000}

// 0xAD: actor params[1] becomes the leader of squad params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=squad
PON_FUNC(0x0011EDE8) bool RimAI_SquadForceLeader(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 number = cmd->params[0].i;
    RimSquad* squad = g_nimLocks_002FBEA8.FindSquad_0009CBA8(number);
    if (squad == NULL) {
        RimLog_0012B5F2("RIM SquadForceLeader: Squad %i does not currently exist!\n", number);
        return false;
    }
    RimActor* actor = Rim_FindActor(cmd->params[1].i, 0, 0);
    if (actor == NULL || actor->brain == NULL) {
        RimLog_0012B5F2("RIM SquadForceLeader: Designated actor not found!\n");
        return false;
    }
    squad->SetLeader_0009DFCF(actor->brain->agent);
    RimLog_0012B5F2("RIM SquadForceLeader: %s(#%i) is now Captain of squad %i \n", actor->m_class->m_48, actor->id,
                    number);
    return true;
}

// 0xAE: squad params[0] enters from trigger params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=squad stub=0x00118C5F:{0|0x40A40000|0x40A40000}
// PON_TEST: poke=0x40A40038:float poke=0x40A4003C:float poke=0x40A40040:float
PON_FUNC(0x0011EE72) bool RimAI_SquadBeginEntranceManeuver(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 number = cmd->params[0].i;
    RimSquad* squad = g_nimLocks_002FBEA8.FindSquad_0009CBA8(number);
    if (squad == NULL) {
        RimLog_0012B5F2("RIM SquadBeginEntranceManeuver: Squad %i does not currently exist!\n", number);
        return false;
    }
    RimTrigger* trigger = Rim_FindTrigger(cmd->params[1].i, NULL);
    if (trigger == NULL) {
        RimLog_0012B5F2("RIM SquadBegingEntranceManeuver: trigger not found!\n");
        return false;
    }
    squad->BeginEntranceManeuver_0009E4B0(trigger);
    RimLog_0012B5F2("RIM SquadBeginEntranceManeuver: Squad %i Doing Entrance Maneuver from trigger with center "
                    "(%i,%i,%i)\n",
                    number, (s32)trigger->pos.x, (s32)trigger->pos.y, (s32)trigger->pos.z);
    return true;
}

// 0xBD: squad params[0] performs maneuver params[1] (options params[2]) from
// its leader's position.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=squad poke=0x4040000C:int poke=0x40400014:int
// PON_TEST: stub=0x0009DFDC:0x41200000 poke=0x41200280:0x41100000 poke=0x41100060:0x41000000
// PON_TEST: poke=0x410000CC:float poke=0x410000D0:float poke=0x410000D4:float
PON_FUNC(0x0011EEF1) bool RimAI_SquadBeginManeuver(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 number = cmd->params[0].i;
    RimSquad* squad = g_nimLocks_002FBEA8.FindSquad_0009CBA8(number);
    if (squad == NULL) {
        RimLog_0012B5F2("RIM SquadBeginManeuver: Squad %i does not currently exist!\n", number);
        return false;
    }
    s32 maneuver = cmd->params[1].i;
    Vec3 pos = squad->GetLeader_0009DFDC()->brain->actor->pos;
    s32 options = cmd->params[2].i;
    RimLog_0012B5F2("RIM SquadBeginManeuver: Squad %i Doing Maneuver %i, Options: %i\n", number, maneuver, options);
    squad->BeginManeuver_0009F399(maneuver, pos, options, 0);
    return true;
}

// 0xAF: end squad params[0]'s maneuver.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=squad
PON_FUNC(0x0011EFA9) bool RimAI_SquadEndManeuver(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 number = cmd->params[0].i;
    RimSquad* squad = g_nimLocks_002FBEA8.FindSquad_0009CBA8(number);
    if (squad == NULL) {
        RimLog_0012B5F2("RIM SquadEndManeuver: Squad %i does not currently exist!\n", number);
        return false;
    }
    squad->EndManeuver_0009E3FC();
    return true;
}

// 0xB0: squad params[0] swallows squad params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=squad poke=0x4040000C:int stub=0x0009EAF5:{0|1|0x100}
PON_FUNC(0x0011EFDF) bool RimAI_SquadMergeTwoIntoOne(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 first = cmd->params[0].i;
    RimSquad* squad = g_nimLocks_002FBEA8.FindSquad_0009CBA8(first);
    if (squad == NULL) {
        RimLog_0012B5F2("RIM SquadMergeTwoIntoOne: 1st Squad (%i) does not currently exist!\n", first);
        return false;
    }
    s32 second = cmd->params[1].i;
    RimSquad* other = g_nimLocks_002FBEA8.FindSquad_0009CBA8(second);
    if (other == NULL) {
        RimLog_0012B5F2("RIM SquadMergeTwoIntoOne: 2nd Squad (%i) does not currently exist!\n", second);
        return false;
    }
    if (squad->Merge_0009EAF5(other))
        RimLog_0012B5F2("RIM SquadMergeTwoIntoOne: Squad %i has swallowed Squad %i\n", first, second);
    else
        RimLog_0012B5F2("RIM SquadMergeTwoIntoOne: Merge of Squad %i and Squad %i coudl not be performed\n", first,
                        second);
    return true;
}

// 0xBF: whether squad params[0] is in a maneuver (params[1] == 0xFF) or its
// in-maneuver state equals params[1] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=squad poke=0x4040000C:{0|1|2|0xFF}
// PON_TEST: poke=0x41A0023C:{0|1|5}
PON_FUNC(0x0011F054) bool RimAI_SquadIsInManeuver(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    s32 number = cmd->params[0].i;
    RimSquad* squad = g_nimLocks_002FBEA8.FindSquad_0009CBA8(number);
    if (squad == NULL) {
        RimLog_0012B5F2("RIM SquadIsInManeuver: Squad (%i) does not currently exist!\n", number);
        return false;
    }
    s32 state = cmd->params[1].i;
    if (state == 0xFF)
        result->i = squad->maneuver != 0;
    else
        result->i = (squad->maneuver != 0) == state;
    return true;
}

// 0xC0: move the script actor's AI into squad params[1] (created when needed).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x4040000C:int
// PON_TEST: stub=0x0009D393:{0|0x41A00000|0x41A00000} poke=0x4120027C:{0|0x41A10000} poke=0x41A10298:int
PON_FUNC(0x0011F0C7) bool RimAI_SquadTransferActorToSquad(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    RimAIAgent* agent;
    if (actor == NULL || actor->brain == NULL || (agent = actor->brain->agent) == NULL) {
        RimLog_0012B5F2("SquadTransferActorToSquad: Failed to find actor %d. Failing!\n", cmd->params[0].i);
        return false;
    }
    s32 number = cmd->params[1].i;
    RimSquad* squad = g_nimLocks_002FBEA8.GetOrCreateSquad_0009D393(number, agent->m_98);
    if (squad == NULL) {
        RimLog_0012B5F2("RIM SquadTransferActorToSquad: Squad Creation failed|! (%i)\n", number);
        return false;
    }
    if (agent->squad != NULL) {
        RimLog_0012B5F2("RIM SquadTransferActorToSquad: %s (%i) moved to Squad %i, left old squad %i\n",
                        actor->m_class->name, actor->id, number, agent->squad->number);
        agent->squad->Remove_0009DF3A(agent);
    } else {
        RimLog_0012B5F2("RIM SquadTransferActorToSquad: %s (%i) joined Squad %i (no old squad)\n",
                        actor->m_class->name, actor->id, number);
    }
    squad->Add_0009E9E9(agent);
    return true;
}

// 0xBE: put the script actor's AI back into normal mode (from modes 1 and 3).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x412002A8:{0|1|2|3}
PON_FUNC(0x0011F1AE) bool RimAI_AIReturnToNormalMode(RimContext* ctx, void*, RimCommand*, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL) {
        RimLog_0012B5F2("RIM AIReturnToNormalMode: actor not found!\n");
        return false;
    }
    RimLog_0012B5F2("RIM AIReturnToNormalMode: %s (%i): ", actor->m_class->name, actor->id);
    RimAIAgent* agent = actor->brain->agent;
    s32 mode = agent->mode;
    if (mode == 3 || mode == 1) {
        agent->SetMode_000978C6(0, -1);
        RimLog_0012B5F2("Mode set to normal\n");
    } else {
        RimLog_0012B5F2("No mode change\n");
    }
    return true;
}

// 0xB1: set (params[1] != 0) or clear ability flags params[0] of the script actor's brain.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:int poke=0x4040000C:{0|1} poke=0x411002D4:int
PON_FUNC(0x0011F23B) bool RimAI_SetAbilityFlag(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL) {
        RimLog_0012B5F2("SetAbilityFlag: Failed to find actor %d. Failing!\n", cmd->params[0].i);
        return false;
    }
    RimActorBrain* brain = actor->brain;
    u32 flags = cmd->params[0].i;
    if (cmd->params[1].i != 0)
        brain->abilityFlags |= flags;
    else
        brain->abilityFlags &= ~flags;
    RimLog_0012B5F2("RIM SetAbilityFlag: %s (%i). SetAbilityFlag %i: (%s)\n", actor->m_class->name, actor->id,
                    cmd->params[0].i, cmd->params[1].i != 0 ? "Added" : "Removed");
    return true;
}

// 0xB3: set (params[1] != 0) or clear behaviour flags params[0] of the script actor's brain.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:int poke=0x4040000C:{0|1} poke=0x411002D8:int
PON_FUNC(0x0011F2D3) bool RimAI_SetBehaviorFlag(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL) {
        RimLog_0012B5F2("SetBehaviorFlag: Failed to find actor %d. Failing!\n", cmd->params[0].i);
        return false;
    }
    RimActorBrain* brain = actor->brain;
    u32 flags = cmd->params[0].i;
    if (cmd->params[1].i != 0)
        brain->behaviorFlags |= flags;
    else
        brain->behaviorFlags &= ~flags;
    RimLog_0012B5F2("RIM SetBehaviorFlag: %s (%i). SetBehaviorFlag %i: (%s)\n", actor->m_class->name, actor->id,
                    cmd->params[0].i, cmd->params[1].i != 0 ? "Added" : "Removed");
    return true;
}

// 0xB4: CheckAbilityFlag (int). Original bug: the test is inverted - a found
// actor fails, and without one it reads the brain of the NULL actor (+0x16C).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=actor poke=0x40400004:{0|1|6} poke=0x0000016C:{0|0x41100000}
// PON_TEST: poke=0x411002D4:{0|2|4}
PON_FUNC(0x0011F36B) bool RimAI_CheckAbilityFlag(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        __asm__("" : "+r"(actor));   // the original goes on with the NULL actor
        RimActorBrain* brain = actor->brain;
        if (brain != NULL) {
            if (brain->abilityFlags & cmd->params[0].i)
                result->i = 1;
            return true;
        }
    }
    RimLog_0012B5F2("CheckAbilityFlag: Failed to find actor %d. Failing!\n", cmd->params[0].i);
    return false;
}

// 0xB5: whether the script actor's brain has any of the behaviour flags params[0] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:{0|1|6} poke=0x411002D8:{0|2|4}
PON_FUNC(0x0011F3CE) bool RimAI_CheckBehaviorFlag(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL) {
        RimLog_0012B5F2("CheckBehaviorFlag: Failed to find actor %d. Failing!\n", cmd->params[0].i);
        return false;
    }
    if (actor->brain->behaviorFlags & cmd->params[0].i)
        result->i = 1;
    return true;
}

// 0xB6: the script actor's voice = params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:int
PON_FUNC(0x0011F432) bool RimAI_AssignVoice(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL) {
        RimLog_0012B5F2("AssignVoice: Failed to find actor %d. Failing!\n", cmd->params[0].i);
        return false;
    }
    actor->voice = cmd->params[0].i;
    RimLog_0012B5F2("RIM AssignVoice: %s (%i), voice: %i\n", actor->m_class->name, actor->id, cmd->params[0].i);
    return true;
}

// 0xB7: lock every player move (0x0003A4A5 on the player's flag set +0x98).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002CF220:0x40D00000
PON_FUNC(0x0011F4A1) bool RimAI_LockAllPlayerMoves(RimContext*, void*, RimCommand*, RimParam*) {
    RimLog_0012B5F2("RIM: LockAllPlayerMoves\n");
    PlayerFlags_Fn_0003A4A5(&g_pPlayer->m_flags98);
    return true;
}

// 0xB9: the player's AI +0x35C = its height (+0x74).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002EEC54:0x40900000 poke=0x40900144:0x41000000
// PON_TEST: poke=0x41000178:0x41400000 poke=0x41400074:float
PON_FUNC(0x0011F4C0) bool RimAI_StorePlayerHeight(RimContext*, void*, RimCommand*, RimParam*) {
    RimActorAI* ai = Rim_Player()->ai;
    ai->m_35C = ai->pos.y;
    return true;
}

// 0xBC: whether the script actor was damaged this frame (int; the flag is cleared).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000090:{0|2|0xFFFFFFFF|1}
PON_FUNC(0x0011F4DD) bool RimAI_WasDamagedThisFrame(RimContext* ctx, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    s32 handle = ctx->actorHandle;
    RimActor* actor = Rim_FindActor(handle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("WasDamagedThisFrame: Failed to find actor %d. Failing!\n", handle);
        return false;
    }
    result->i = (actor->m_flags90 >> 1) & 1;
    actor->m_flags90 &= ~2u;
    return true;
}

// 0xC2: show (params[0] != 0) or hide the prop the script actor holds (+0x41C, category 1).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x40400004:{0|1}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x4100041C:{0|0x41004000} poke=0x41004144:{0|0x41310000}
// PON_TEST: poke=0x41310028:{1|2} poke=0x41004088:int
PON_FUNC(0x0011F52A) bool RimAI_ShowProps(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    s32 handle = ctx->actorHandle;
    RimActor* actor = Rim_FindActor(handle, 0, 0);
    if (actor == NULL || actor->ai == NULL) {
        RimLog_0012B5F2("ShowProps: Failed to find actor %d. Failing!\n", handle);
        return false;
    }
    RimActor* prop = actor->m_41C;
    if (prop != NULL && prop->m_class != NULL && prop->m_class->category == 1) {
        if (cmd->params[0].i != 0)
            prop->m_flags88 &= ~4u;
        else
            prop->m_flags88 |= 4;
        Actor_Fn_000B5780(actor);
    }
    return true;
}

// 0xC3: fight messages of actor params[0]: set params[1], clear params[2]
// (and its +0x10000 twin); params[3] != 0 also sets params[1] + 0x10000.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x4040000C:{0|1|0x20}
// PON_TEST: poke=0x40400014:{0|2|0x40} poke=0x4040001C:{0|1} poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x41400864:0x41600000 poke=0x41600440:int
PON_FUNC(0x0011F59F) bool RimAI_SetFightMessage(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL || actor->ai == NULL) {
        RimLog_0012B5F2("SetFightMessage: Failed to find actor\n");
        return false;
    }
    RimParam* params = cmd->params;
    u32 clear = params[2].i;
    u32 set = params[1].i;
    bool twin = params[3].i != 0;
    actor->ai->m_864->fightMessages |= set;
    actor->ai->m_864->fightMessages &= ~clear;
    if (clear != 0)
        actor->ai->m_864->fightMessages &= ~(clear + 0x10000);
    if (twin && set != 0)
        actor->ai->m_864->fightMessages |= set + 0x10000;
    return true;
}

// 0xC4: number of enemies in melee with actor params[0] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x410004A8:{0|0x41F00000} poke=0x41F001CC:{0|3|0xFF}
PON_FUNC(0x0011F657) bool RimAI_NumEnemiesInMelee(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->i = 0;
    result->type = 1;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL || actor->ai == NULL) {
        RimLog_0012B5F2("NumEnemiesInMelee: Failed to find actor. Failing\n");
        return false;
    }
    if (actor->melee != NULL)
        result->i = actor->melee->numEnemies;
    return true;
}

// ---- ragdolls, misc flags, saved health ------------------------------------------------
// 0xC5: as Kill (0x21) for actor params[0] ("MakeRagdoll" messages).
// PON_FIXTURE rag: use=cmd poke=0x40400004:int stub=0x00118B0A:{0|0x41000000|0x41000000|0x41000000}
// PON_FIXTURE rag: poke=0x41000178:{0|0x41400000|0x41400000|0x41400000} poke=0x002EEC54:0x40900000
// PON_FIXTURE rag: poke=0x40900144:{0x41000000|0x41020000} poke=0x0030F780:{0|0x40A00000}
// PON_FIXTURE rag: poke=0x414005D4:{0|0|0x200|0x400000|0xFFBFFDFF} poke=0x414005F8:{0|4|4|0xFFFFFFFB}
// PON_FIXTURE rag: poke=0x41000468:{0|0x41D00000|0x41D00000} poke=0x41D00040:{0|0|1} poke=0x41400684:{0|0x41E00000}
// PON_FIXTURE rag: poke=0x41400680:{0|0x41E10000} poke=0x409001BC:0x40F00000 poke=0x4100016C:{0|0x41100000}
// PON_FIXTURE rag: stub=0x000AF083:{0|1|0x100} poke=0x002CF220:0x40D00000 poke=0x40D00078:{0|0x10000|0x1000000}
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=512 use=rag
PON_FUNC(0x0011F6B0) bool RimAI_MakeRagdoll(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 handle = cmd->params[0].i;
    RimActor* actor = Rim_FindActor(handle, 0, 0);
    if (actor == NULL || actor->ai == NULL) {
        RimLog_0012B5F2("MakeRagdoll: Failed to find actor. Failing\n");
        return false;
    }
    if ((RimActor*)g_gamePointers->playerActor == actor && g_nimRim_0030F780 != NULL) {
        RimLog_0012B5F2("ERROR: Trying to kill the player during NIM mode. Bad scripting!");
        return false;
    }
    if (actor->ai->m_flags5D4 & 0x400200) {
        RimLog_0012B5F2("MakeRagdoll: Trying to kill %d but he's already dead!", handle);
        return true;
    }
    actor->ai->m_flags5D4 |= 0x400000;
    actor->health = 0.0f;
    RimActorAI* ai = actor->ai;
    if ((ai->m_flags5F8 & 4) && actor->m_468 != NULL && actor->m_468->m_40 == 0) {
        if (ai->slave != NULL)
            ai->slave->Unlink_0006D51F();
        if (actor->ai->master != NULL)
            actor->ai->Unlink_0006D51F();
        actor->ai->m_250 = 0;
        CollisionWorld_RemoveActor_000FC8A2(g_gamePointers->collisionWorld, actor);
    }
    if (actor->brain != NULL)
        actor->brain->Fn_000917D4(actor, 0x20);
    if (actor->IsPlayer_000AF083() && g_pPlayer->m_7A)
        g_rimRunTime_0030F7B4.Fn_0012CC6A(-0x1.fb6d5p+87f, (SX2Actor*)actor, -1);
    g_pPlayer->HandleCharacterDeath((SX2Actor*)actor, NULL, 0);
    return true;
}

// 0xC6: set (params[2] != 0) or clear misc flags params[1] of the script
// actor (0x20 is refused); flag 8 uses up an empty detonator (type 0xB0).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=actor poke=0x4040000C:{0|8|0x20|0x18|0x108}
// PON_TEST: poke=0x40400014:{0|1} poke=0x410004C8:int stub=0x000B4D13:{0|0x41003000|0x41003000}
// PON_TEST: poke=0x41003144:0x41310000 poke=0x4131002C:{0xB0|0xB0|0xB1} poke=0x4100343C:0x41600000
// PON_TEST: poke=0x4160009C:{0|0|1|0x10000} poke=0x41000440:0x41700000 poke=0x4100042C:{0|0x41003000}
// PON_TEST: poke=0x41000428:{0|0x41003000} poke=0x41000178:0x41400000 poke=0x414005D8:int poke=0x41000088:int
PON_FUNC(0x0011F7ED) bool RimAI_SetActorMiscFlag(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("SetActorMiscFlag: Failed to find actor. Failing\n");
        return false;
    }
    RimParam* params = cmd->params;
    u32 flags = params[1].i;
    bool on = params[2].i != 0;
    if (flags & 0x20) {
        RimLog_0012B5F2("SetActorMiscFlag: Dipshite tried to set a flag it shouldn't\n");
        return false;
    }
    if (on)
        actor->miscFlags |= flags;
    else
        actor->miscFlags &= ~flags;
    if (flags & 8) {
        RimActor* detonator = Actor_GetDetonator_000B4D13(actor);
        if (detonator != NULL && detonator->m_class->type == 0xB0) {
            if (detonator->weaponFX->ammo == 0) {
                actor->inventory->Remove_0003B4D0(actor, detonator, 1, 0, 0);
                if (actor->m_42C == detonator || actor->m_428 == detonator) {
                    actor->m_428 = NULL;
                    actor->m_42C = NULL;
                }
                actor->ai->m_flags5D8 &= 0xFF01BFFF;
                actor->m_flags88 &= ~0x800u;
                Actor_Fn_000ABDDA(detonator, 0, 0);
            }
        } else {
            RimLogQuiet_0012B661("SetActorMiscFlag: Cannot detonate with detonator\n");
        }
    }
    return true;
}

// 0xC7: whether the script actor has any of the misc flags params[1] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:{0|1|6} poke=0x410004C8:{0|2|4}
PON_FUNC(0x0011F8E1) bool RimAI_GetActorMiscFlag(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("GetActorMiscFlag: Failed to find actor. Failing\n");
        return false;
    }
    result->i = (actor->miscFlags & cmd->params[1].i) != 0;
    return true;
}

// 0xC8: weapon decay override (misc flag 0x100) on (params[1] != 0) or off.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:{0|1} poke=0x410004C8:int
PON_FUNC(0x0011F930) bool RimAI_WeaponDecayOverride(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("WeaponDecayOverride: Failed to find actor. Failing\n");
        return false;
    }
    if (cmd->params[1].i != 0)
        actor->miscFlags |= 0x100;
    else
        actor->miscFlags &= ~0x100u;
    return true;
}

// 0xC9: store actor params[0]'s health in script slot params[1].
// Original quirk: without the actor it still reads the NULL actor's health.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int poke=0x410003C0:float
// PON_TEST: poke=0x000003C0:float stub=0x0001B49B:0x41800000
PON_FUNC(0x0011F975) bool RimAI_SaveHealth(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL)
        RimLog_0012B5F2("SaveHealth: Failed to find actor. Failing\n");
    __asm__("" : "+r"(actor));   // goes on with a NULL actor
    f32 health = actor->health;
    CScriptObjects::GetInstance_0001B49B()->SetFloat_0001B300(cmd->params[1].i, health);
    return true;
}

// 0xCA: actor params[0]'s health = script slot params[1] (NULL actor: as 0xC9).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int stub=0x0001B49B:0x41800000
PON_FUNC(0x0011F9BF) bool RimAI_RestoreSavedHealth(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL)
        RimLog_0012B5F2("RestoreSavedHealth: Failed to find actor. Failing\n");
    __asm__("" : "+r"(actor));   // goes on with a NULL actor
    actor->health = CScriptObjects::GetInstance_0001B49B()->GetFloat_0001B32C(cmd->params[1].i);
    return true;
}

// ---- positions, inventories, ribbons, time scale ------------------------------------------
// 0xCB: the script actor's +0x448 / +0x44A = params[1] / params[2] (the actor
// is not tested for NULL).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int poke=0x40400014:int
PON_FUNC(0x0011FA05) bool RimAI_Set448(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    actor->m_448 = (s16)cmd->params[1].i;
    actor->m_44A = (s16)cmd->params[2].i;
    return true;
}

// 0xCC: save actor params[0]'s position in script slot params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int
PON_FUNC(0x0011FA3B) bool RimAI_SaveActorPos(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[0].i, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("SaveActorPos: Failed to find actor. Failing\n");
        return false;
    }
    CScriptObjects::GetInstance_0001B49B()->SaveActorPos_0001B1FF(actor, params[1].i);
    return true;
}

// 0xCD: restore actor params[0]'s position from script slot params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int
PON_FUNC(0x0011FA79) bool RimAI_RestoreActorPos(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[0].i, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("RestoreActorPos: Failed to find actor. Failing\n");
        return false;
    }
    CScriptObjects::GetInstance_0001B49B()->RestoreActorPos_0001B26D(actor, params[1].i);
    return true;
}

// 0xCE: whether actor params[0]'s inventory is full (3 items) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000440:0x41700000 poke=0x41700028:{2|3|4}
PON_FUNC(0x0011FAB7) bool RimAI_IsInventoryFull(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("IsInventoryFull: Failed to find actor. Failing\n");
        return false;
    }
    result->i = actor->inventory->count == 3;
    return true;
}

// 0xCF: ribbon trail of melee weapon params[0] (inactive ones too): on
// (params[1] != 0) with params[2]-[4], or off; the RibbonFX block is
// allocated on first use. The not-found message gets a surplus argument.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x4040000C:{0|1} poke=0x40400014:int
// PON_TEST: poke=0x4040001C:int poke=0x40400024:int poke=0x4100043C:{0|0x41600000|0x41600000}
// PON_TEST: poke=0x41600130:{0|0x41610000} stub=0x00046AC8:0x41620000 poke=0x002EFB00:0x00046AC8
PON_FUNC(0x0011FB02) bool RimAI_RibbonEffect(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    s32 handle = params[0].i;
    RimActor* actor = Rim_FindActor(handle, 1, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("RibbonEffect: Failed to find actor. Failing\n", handle);
        return false;
    }
    bool on = params[1].i != 0;
    s32 a = cmd->params[2].i;
    s32 b = cmd->params[3].i;
    s32 c = cmd->params[4].i;
    if (actor->weaponFX == NULL) {
        RimLog_0012B5F2("RibbonEffect: was intended for melee weapons only\n");
        return true;
    }
    if (actor->weaponFX->ribbon == NULL) {
        actor->weaponFX->ribbon = (RimRibbonFX*)g_pfnAlloc(0xE14, "RibbonFX");
        memset(actor->weaponFX->ribbon, 0, 0xE14);
    }
    RimRibbonFX* ribbon = actor->weaponFX->ribbon;
    if (on) {
        ribbon->m_00 = a;
        actor->weaponFX->ribbon->m_04 = b;
        actor->weaponFX->ribbon->m_0C = c;
        actor->weaponFX->ribbon->m_10 = -1;
    } else {
        ribbon->m_0C = -1;
    }
    return true;
}

// 0xD0: time scale params[2] for params[1] frames on the script actor's AI
// (logged, with the frames read as a float, when the script's flag 0x1000 is set).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int poke=0x40400014:int
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x0030F77C:0x40A00000 poke=0x40A00004:{0|0x1000}
PON_FUNC(0x0011FC02) bool RimAI_TimeScaleActor(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("TimeScaleActor: Failed to find actor. Failing\n");
        return false;
    }
    if (actor->ai != NULL) {
        actor->ai->timeScaleFrames = cmd->params[1].i;
        actor->ai->timeScale = (f32)cmd->params[2].i;
        if (g_currentRim->flags & 0x1000)
            RimLog_0012B5F2("TimeScaleActor: handle %x, %f, %d frames\n", ctx->actorHandle,
                            (double)actor->ai->timeScaleFramesAsFloat, (double)actor->ai->timeScale);
    }
    return true;
}

// 0xD1: weapon pickup percent (agent +0x2DC) of actor params[0] = params[1] (float, truncated).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:float
PON_FUNC(0x0011FCA1) bool RimAI_SetWeaponPickupPercent(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[0].i, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL) {
        RimLog_0012B5F2("SetWeaponPickupPercent: Failed to find actor. Failing\n");
        return false;
    }
    actor->brain->agent->weaponPickupPercent = (s32)params[1].f;
    return true;
}

// 0xD2: whether actor params[0] is tethered to trigger params[1] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor stub=0x00118C5F:{0|0x40A40000|0x40A40000}
// PON_TEST: poke=0x412006CC:{0|0x40A40000}
PON_FUNC(0x0011FCEB) bool RimAI_IsTetheredToTrigger(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[0].i, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("IsTetheredToTrigger: Failed to find actor. Failing\n");
        return false;
    }
    if (actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    RimTrigger* trigger = Rim_FindTrigger(params[1].i, NULL);
    if (trigger == NULL) {
        RimLog_0012B5F2("IsTetheredToTrigger: Failed to find trigger. Failing\n");
        return false;
    }
    if (actor->brain->agent->tetherTrigger == trigger)
        result->i = 1;
    return true;
}

// ---- jumps, grenades, move counts, ammunition ----------------------------------------------
// 0xF4: make actor params[0] use jump trigger params[1] (AI move 0x35).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor stub=0x00118C5F:{0|0x40A40000|0x40A40000}
// PON_TEST: poke=0x40A40034:int poke=0x40A40038:float poke=0x40A4003C:float poke=0x40A40040:float
PON_FUNC(0x0011FD69) bool RimAI_ForceJump(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[0].i, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    RimTrigger* trigger = Rim_FindTrigger(params[1].i, NULL);
    if (trigger == NULL)
        return false;
    RimLog_0012B5F2("Forcing actor %s (%i) to use jump trigger: %s \n", actor->m_class->name, actor->id, trigger);
    actor->brain->agent->EnqueueMove_00099FC7(0x35, trigger->handle, trigger->pos, 0, 3);
    return true;
}

// 0xD3: grenades of actor params[0]: number params[1], type params[2].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int poke=0x40400014:int
PON_FUNC(0x0011FDFC) bool RimAI_GrenadeSetNumAndType(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL) {
        RimLog_0012B5F2("RIM GrenadeSetNumAndType: could not find character\n");
        return false;
    }
    s32 type = cmd->params[2].i;
    s32 number = cmd->params[1].i;
    RimLog_0012B5F2("RIM GrenadeSetNumAndType: %s (%i), Number:%i  type:%i \n", actor->m_class->name, actor->id,
                    number, type);
    actor->brain->grenadeCount = number;
    actor->brain->grenadeType = type;
    return true;
}

// 0xD4: actor params[0] throws a grenade at its target (one more grenade; AI command 0x2D).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41100324:int
PON_FUNC(0x0011FE7F) bool RimAI_GrenadeThrowAtTarget(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL) {
        RimLog_0012B5F2("RIM GrenadeThrowAtTarget: could not find character\n");
        return false;
    }
    RimLog_0012B5F2("RIM GrenadeThrowAtTarget: %s (%i), \n", actor->m_class->name, actor->id);
    actor->brain->grenadeCount++;
    actor->brain->agent->Enqueue_0009A013(0x2D, 0x34, 0, 3);
    return true;
}

// 0xD5: the player's move count params[0] (0-3: CSX3Player +0x1AC-+0x1B8) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|1|2|3|4|-1} poke=0x002CF220:0x40D00000
// PON_TEST: poke=0x40D001AC:int poke=0x40D001B0:int poke=0x40D001B4:int poke=0x40D001B8:int
PON_FUNC(0x0011FEFE) bool RimAI_GetMoveCount(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->i = 0;
    result->type = 1;
    s32 count;
    switch (cmd->params[0].i) {
    case 0:
        count = g_pPlayer->m_1AC;
        break;
    case 1:
        count = g_pPlayer->m_1B0;
        break;
    case 2:
        count = g_pPlayer->m_1B4;
        break;
    case 3:
        count = g_pPlayer->m_1B8;
        break;
    default:
        RimLog_0012B5F2("RIM GetMoveCount: Somehow an illegal move type got in here. Failing.\n");
        return false;
    }
    result->i = count;
    return true;
}

// 0xD6: ammunition (clip + reserve) of actor params[0]'s weapons (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000420:{0|0x41003000|0x41003000}
// PON_TEST: poke=0x4100041C:{0|0x41004000} poke=0x4100343C:0x41600000 poke=0x4100443C:0x41610000
// PON_TEST: poke=0x4160009C:int poke=0x4161009C:int
PON_FUNC(0x0011FF6E) bool RimAI_AmmoInArmedWeapon(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 1;
    result->i = 0;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("RIM AmmoInArmedWeapon: could not find character. Failing.\n");
        return false;
    }
    if (actor->m_420 == NULL) {
        RimLog_0012B5F2("RIM AmmoInArmedWeapon: No weapon in the right hand. Failing.\n");
        return false;
    }
    s32 ammo = actor->m_420->weaponFX->ammo;
    result->i = ammo;
    ammo += actor->m_420->weaponFX->reserve;
    result->i = ammo;
    if (actor->m_41C != NULL) {
        ammo += actor->m_41C->weaponFX->ammo;
        result->i = ammo;
        result->i = actor->m_41C->weaponFX->reserve + ammo;
    }
    return true;
}

// 0xD8: particle effect (params[0], params[1], flag params[2]) on the left
// (params[3] != 0) and / or right (params[4] != 0) weapon of the script actor.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x40400004:int poke=0x4040000C:int
// PON_TEST: poke=0x40400014:{0|1} poke=0x4040001C:{0|1} poke=0x40400024:{0|1} poke=0x4100041C:{0|0x41004000}
// PON_TEST: poke=0x41000420:{0|0x41003000}
PON_FUNC(0x00120013) bool RimAI_ParticleToWeapon(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 1, 0);
    if (actor == NULL)
        return false;
    RimParam* params = cmd->params;
    if (params[3].i != 0) {
        RimActor* left = actor->m_41C;
        if (left == NULL)
            RimLog_0012B5F2("RIM ParticleToWeapon: No weapon in the left hand\n");
        else
            Actor_Fn_000AFC62(left, cmd->params[0].i, cmd->params[1].i, params[2].i != 0, 0);
    }
    if (cmd->params[4].i != 0) {
        RimActor* right = actor->m_420;
        if (right == NULL)
            RimLog_0012B5F2("RIM ParticleToWeapon: No weapon in the right hand\n");
        else
            Actor_Fn_000AFC62(right, cmd->params[0].i, cmd->params[1].i, cmd->params[2].i != 0, 0);
    }
    return true;
}

// 0xDA: run-time call 0x0012CC6A(params[1], the script actor (inactive ones too), params[2]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:float poke=0x40400014:int
PON_FUNC(0x001200B0) bool RimAI_RunTime12CC6A(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 1, 0);
    if (actor == NULL)
        return false;
    RimParam* params = cmd->params;
    g_rimRunTime_0030F7B4.Fn_0012CC6A(params[1].f, (SX2Actor*)actor, params[2].i);
    return true;
}

// ---- secondary / primary animation actions --------------------------------------------------
// 0xDD: set (params[0] != 0) or clear actor flag 0x1000 of the script actor (inactive ones too).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:{0|1} poke=0x41000088:int
PON_FUNC(0x001200E5) bool RimAI_SetFlag1000(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 1, 0);
    if (actor == NULL)
        return false;
    if (cmd->params[0].i != 0)
        actor->m_flags88 |= 0x1000;
    else
        actor->m_flags88 &= ~0x1000u;
    return true;
}

// Stops every secondary action of `ai` that shares a mask bit with `started`.
inline void Rim_StopConflictingActions(RimActorAI* ai, RimActor* actor, RimAnimState* started) {
    RimAnimState* state = ai->m_animState->next;
    RimAnimState* next = state != NULL ? state->next : NULL;
    while (state != NULL) {
        if (state != started && state->def != NULL &&
            (state->def->m_1C->mask & started->def->m_1C->mask))
            actor->ai->StopAction_00071332(state);
        state = next;
        next = next != NULL ? next->next : NULL;
    }
}

// 0xDF: start secondary action params[0] on the script actor.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:int
PON_FUNC(0x0012011F) bool RimAI_AddSecondary(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    s32 action = cmd->params[0].i;
    RimLog_0012B5F2("RIM AddSecondary: %s (%i), action ID: %i\n", actor->m_class->name, actor->id, action);
    actor->ai->SetAction_0008016C(action, -1, 0, 0);
    return true;
}

// 0xE0: start secondary action params[1] on actor params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int
PON_FUNC(0x0012018C) bool RimAI_AddSecondaryActor(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[0].i, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL) {
        RimLog_0012B5F2("rim command AddSecondaryActor failed, because the targetactor was not found (is he not "
                        "spawned yet?");
        return false;
    }
    s32 action = params[1].i;
    RimLog_0012B5F2("RIM AddSecondaryActor: %s (%i), action ID: %i\n", actor->m_class->name, actor->id, action);
    actor->ai->SetAction_0008016C(action, -1, 0, 0);
    return true;
}

// "sec": the started action 0x41500000 (or none), the primary action
// 0x41510000 with two secondary ones (0x41520000 -> 0x41530000) and masks.
// PON_FIXTURE sec: use=actor poke=0x41000178:0x41400000 stub=0x0008016C:{0|0x41500000|0x41500000}
// PON_FIXTURE sec: poke=0x41500038:{0|0x41600000|0x41600000} poke=0x4160001C:0x41610000 poke=0x41610008:{1|6}
// PON_FIXTURE sec: poke=0x414006D4:0x41510000 poke=0x41510208:{0|0x41520000|0x41520000}
// PON_FIXTURE sec: poke=0x41520208:{0|0x41530000|0x41500000} poke=0x41530208:0 poke=0x41520038:{0|0x41620000}
// PON_FIXTURE sec: poke=0x4162001C:0x41630000 poke=0x41630008:{0|2|4} poke=0x41530038:0x41640000
// PON_FIXTURE sec: poke=0x4164001C:0x41650000 poke=0x41650008:{1|8} poke=0x41500208:0

// 0xE4: start secondary action params[0] at once on the script actor:
// running secondary actions with a common mask bit are stopped.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=sec poke=0x40400004:int
PON_FUNC(0x00120200) bool RimAI_AddSecondaryInstant(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    s32 action = cmd->params[0].i;
    RimLog_0012B5F2("RIM AddSecondaryInstant: %s (%i), action ID: %i\n", actor->m_class->name, actor->id, action);
    RimAnimState* started = actor->ai->SetAction_0008016C(action, -1, 0, 0);
    if (started != NULL && started->def != NULL) {
        started->m_50 = 1.0f;
        started->m_48 = 1.0f;
        Rim_StopConflictingActions(actor->ai, actor, started);
    }
    return true;
}

// 0xE5: as 0xE4 for actor params[0] with action params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=sec poke=0x4040000C:int
PON_FUNC(0x001202F2) bool RimAI_AddSecondaryActorInstant(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[0].i, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL) {
        RimLog_0012B5F2("rim command AddSecondaryActorInstant failed, because the targetactor was not found (is he not "
                        "spawned yet?");
        return false;
    }
    s32 action = params[1].i;
    RimLog_0012B5F2("RIM AddSecondaryActorInstant: %s (%i), action ID: %i\n", actor->m_class->name, actor->id,
                    action);
    RimAnimState* started = actor->ai->SetAction_0008016C(action, -1, 0, 0);
    if (started != NULL && started->def != NULL) {
        started->m_50 = 1.0f;
        started->m_48 = 1.0f;
        Rim_StopConflictingActions(actor->ai, actor, started);
    }
    return true;
}

// 0xE1: change the script actor's primary action to params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:int
PON_FUNC(0x001203ED) bool RimAI_ChangePrimaryAction(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return false;
    s32 action = cmd->params[0].i;
    RimLog_0012B5F2("RIM ChangePrimaryAction: %s (%i), action ID: %i\n", actor->m_class->name, actor->id, action);
    actor->ai->SetAction_0008016C(action, -1, 1, 1);
    return true;
}

// 0xE3: change actor params[0]'s primary action to params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x4040000C:int
PON_FUNC(0x0012045A) bool RimAI_ChangePrimaryActionActor(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActor(params[0].i, 0, 0);
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL) {
        RimLog_0012B5F2("rim command ChangePrimaryActionActor failed, because the targetactor was not found (is he "
                        "not spawned yet?");
        return false;
    }
    s32 action = params[1].i;
    RimLog_0012B5F2("RIM ChangePrimaryActionActor: %s (%i), action ID: %i\n", actor->m_class->name, actor->id,
                    action);
    actor->ai->SetAction_0008016C(action, -1, 1, 1);
    return true;
}

// 0xE8: whether actor params[0] is linked, or (with AI flag 4) its FightAI
// reports one of three states (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x41400864:{0|0x41600000|0x41600000} poke=0x41400684:{0|0|0|1} poke=0x41400680:{0|0|0|1}
// PON_TEST: poke=0x414005D4:{0|4|0xFFFFFFFB} stub=0x0005DF94:{0|0|1} stub=0x0005E6D0:{0|0|0x100|1}
// PON_TEST: stub=0x0005E740:{0|1}
PON_FUNC(0x001204CF) bool RimAI_IsInFightState(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL || actor->ai == NULL)
        return true;
    RimActorAI864* fight = actor->ai->m_864;
    if (fight == NULL)
        return true;
    RimActorAI* ai = actor->ai;
    if (ai->slave == NULL && ai->master == NULL) {
        if (!(ai->m_flags5D4 & 4))
            return true;
        if (!fight->Fn_0005DF94(-1) && !fight->Fn_0005E6D0(actor->ai) && !fight->Fn_0005E740(actor->ai))
            return true;
    }
    result->i = 1;
    return true;
}

// ---- critters, inventories, tie-ups, stuns -------------------------------------------------
// 0xEB: spawn critter flock params[0] from a BRP (params[1], [2], [4], [5]
// float, [6]-[8] position) at actor params[3] (inactive ones too; the call is
// made even without the actor).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:int poke=0x4040000C:int poke=0x40400014:int
// PON_TEST: poke=0x4040001C:int poke=0x40400024:int poke=0x4040002C:float poke=0x40400034:float
// PON_TEST: poke=0x4040003C:float poke=0x40400044:float
PON_FUNC(0x00120566) bool RimAI_CrittersSpawnFlockFromBRP(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(cmd->params[3].i, 1, 0);
    if (actor == NULL)
        RimLog_0012B5F2("CrittersSpawnFlockFromBRP failed:  actor was not found (is he not spawned yet?)");
    RimParam* params = cmd->params;
    s32 flock = params[0].i;
    Vec3 pos;
    pos.x = params[6].f;
    pos.y = params[7].f;
    pos.z = params[8].f;
    Critters_SpawnFlock_000BF8B8(flock, params[1].i, params[2].i, actor, params[4].i, params[5].f, pos);
    RimLog_0012B5F2("CrittersSpawnFlockFromBRP successful (flock %d)\n", flock);
    return true;
}

// 0xEF: empty actor params[0]'s inventory.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x41000440:{0|0x41700000}
PON_FUNC(0x001205E6) bool RimAI_PurgeInventory(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 handle = cmd->params[0].i;
    RimActor* actor = Rim_FindActor(handle, 0, 0);
    if (actor == NULL || actor->ai == NULL) {
        RimLog_0012B5F2("PurgeInventory failed to find actor %d. Failing.\n", handle);
        return false;
    }
    if (actor->inventory == NULL) {
        RimLog_0012B5F2("PurgeInventory failed to find actor %d's inventory. Failing.\n", handle);
        return false;
    }
    Actor_PurgeInventory_000AC248(actor);
    return true;
}

// 0xF1: whether the script actor is the flight tie-up actor while the tie-up is active (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x4090051C:{0x41000000|0x41020000} poke=0x40900520:{0|1|0xFFFFFFFE}
PON_FUNC(0x00120637) bool RimAI_IsFlightActorInTieUp(RimContext* ctx, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    s32 handle = ctx->actorHandle;
    RimActor* actor = Rim_FindActor(handle, 0, 0);
    if (actor == NULL || actor->ai == NULL) {
        RimLog_0012B5F2("IsFlightActorInTieUp failed to find actor %d. Failing.\n", handle);
        return false;
    }
    if ((RimActor*)g_gamePointers->tieUpActor == actor && (g_gamePointers->tieUpFlags & 1))
        result->i = 1;
    return true;
}

// 0xF0: whether a critter of flock params[1] within range params[0] was
// promoted for marker params[2]; the "smith" actor of the marker then takes
// over (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=two poke=0x40400004:float
// PON_TEST: poke=0x4040000C:{0|5|16777217} poke=0x40400014:int stub=0x00118C29:{0|0x40990000}
// PON_TEST: stub=0x000C0062:{0|1|1|0x101|2} poke=0x41000178:{0|0x41400000|0x41400000} poke=0x41800178:0x41C00000
PON_FUNC(0x00120696) bool RimAI_CrittersHasPromotedAtRange(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    s32 handle = ctx->actorHandle;
    RimActor* actor = Rim_FindActor(handle, 0, 0);
    if (actor == NULL || actor->ai == NULL) {
        RimLog_0012B5F2("CrittersHasPromotedAtRange failed to find actor %d. Failing.\n", handle);
        return false;
    }
    RimParam* params = cmd->params;
    s32 markerHandle = params[2].i;
    f32 range = params[0].f;
    f32 flock = (f32)params[1].i;
    RimMarker* marker = Rim_FindMarker(markerHandle);
    if (Critters_HasPromoted_000C0062((s32)flock, range, marker) == 1) {
        RimActor* smith = Rim_FindActor(markerHandle, 0, 0);
        if (smith != NULL) {
            smith->m_flags88 |= 0x20;
            Vec3* dst = &smith->ai->m_1FC;
            dst->x = actor->pos.x;
            dst->y = actor->pos.y;
            dst->z = actor->pos.z;
            smith->ai->SetAction_0008016C(0x4031, -1, 1, 0);
            smith->ai->Fn_00080A50();
            RimLog_0012B5F2("Promoted Smithling to Smith from flock %d\n", (double)flock);
        }
        result->i = 1;
    }
    return true;
}

// 0xF5: whether the camera actor (or the script actor) is short-stunned (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cam poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x414002B4:{0|0x3F800000|0xBF800000|0x7FC00000}
PON_FUNC(0x00120790) bool RimAI_IsShortStunned(RimContext* ctx, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActorAI* ai;
    if (g_cameraActor_0030F7C0 != NULL) {
        ai = (*g_cameraActor_0030F7C0)->ai;
    } else {
        RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
        if (actor == NULL) {
            RimLog_0012B5F2("Rim command IsShortStunned : could not find actor");
            return true;
        }
        ai = actor->ai;
        if (ai == NULL)
            return true;
    }
    result->i = ai->shortStun > 0.0f;
    return true;
}

// 0xF7: whether the script actor's AI +0x250 is negative (int; false otherwise).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x41400250:{-1|0|5}
PON_FUNC(0x001207F8) bool RimAI_Is250Negative(RimContext* ctx, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->ai == NULL || actor->ai->m_250 >= 0)
        return false;
    result->i = 1;
    return true;
}

// 0xF8: whether the camera actor's (or the script actor's) AI flags +0x5D8
// have any of the bits params[0] (int; false otherwise).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cam poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x414005D8:{0|2|4} poke=0x40400004:{0|2|6}
PON_FUNC(0x00120839) bool RimAI_CheckAIFlags5D8(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_CameraActor(ctx);
    if (actor == NULL || actor->ai == NULL || !(actor->ai->m_flags5D8 & cmd->params[0].i))
        return false;
    result->i = 1;
    return true;
}

// 0xF9: whether actor params[0]'s FightAI +0x3B0 is set (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x41400864:{0|0x41600000} poke=0x416003B0:{0|1|0x100}
PON_FUNC(0x00120893) bool RimAI_IsFight3B0(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor != NULL && actor->ai != NULL && actor->ai->m_864 != NULL && actor->ai->m_864->m_3B0)
        result->i = 1;
    return true;
}

// 0xFA: the script actor's AI +0x608 = params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x41000178:{0|0x41400000|0x41400000}
PON_FUNC(0x001208E0) bool RimAI_SetAI608(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL || actor->ai == NULL)
        return false;
    actor->ai->m_608 = cmd->params[0].i;
    return true;
}

// 0xFB: reset actor params[0]'s focus stun.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor
PON_FUNC(0x00120917) bool RimAI_ResetFocusStun(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 handle = cmd->params[0].i;
    RimActor* actor = Rim_FindActor(handle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("ResetFocusStun: Couldn't find actor %d. Failing", handle);
        return false;
    }
    actor->ResetFocusStun_000AF0D4();
    return true;
}

// 0xFC: whether actor params[0] is the player and 0x000B10D5 holds (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor stub=0x000AF083:{0|1|0x100} stub=0x000B10D5:{0|1|0x100}
PON_FUNC(0x0012094F) bool RimAI_IsPlayerB10D5(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor != NULL && actor->IsPlayer_000AF083() && actor->Fn_000B10D5())
        result->i = 1;
    return true;
}

// Actor params[0] (handle 0: none).
inline RimActor* Rim_FindActorOrNone(s32 handle) {
    return handle != 0 ? Rim_FindActor(handle, 0, 0) : NULL;
}

// 0xFD: clear (params[1] != 0) or set misc flag 0x800 of actor params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:{0|5} poke=0x4040000C:{0|1} poke=0x410004C8:int
PON_FUNC(0x0012099A) bool RimAI_SetMiscFlag800(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActorOrNone(params[0].i);
    if (actor == NULL)
        return false;
    if (params[1].i == 0)
        actor->miscFlags |= 0x800;
    else
        actor->miscFlags &= ~0x800u;
    return true;
}

// 0xFE: clear (params[1] != 0) or set misc flag 0x2000 of actor params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=actor poke=0x40400004:{0|5} poke=0x4040000C:{0|1} poke=0x410004C8:int
PON_FUNC(0x001209DC) bool RimAI_SetMiscFlag2000(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    RimActor* actor = Rim_FindActorOrNone(params[0].i);
    if (actor == NULL)
        return false;
    if (params[1].i == 0)
        actor->miscFlags |= 0x2000;
    else
        actor->miscFlags &= ~0x2000u;
    return true;
}

// 0x6B: add params[0] (float) to the script actor's health, up to HpMax.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=actor poke=0x40400004:float poke=0x410003C0:float
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000|0x41400000} poke=0x41400864:{0|0x41600000|0x41600000|0xFFFFFFF0}
// PON_TEST: poke=0x41600028:{0|-5|100|3}
PON_FUNC(0x00120A1E) bool RimAI_AddHealth(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor != NULL && actor->ai != NULL && actor->ai->m_864 != NULL && (u32)actor->ai->m_864 + 0x10 != 0) {
        RimActorAI864* fight = actor->ai->m_864;
        f32 health = cmd->params[0].f + actor->health;
        f32 max = (f32)fight->hpMax;
        if (!(max > health))
            health = max;
        actor->SetHealth_000B4C89(health);
        return true;
    }
    RimLog_0012B5F2("Rim command AddHealth: couldn't find actor or other info\n");
    return false;
}

// ---- morphing, sequences ---------------------------------------------------------------------
// Removes an actor that is replaced: brain call 0x20 (or +0x94 = -1 without a
// brain), and its number becomes -1.
inline void Rim_RemoveForMorph(RimActor* actor) {
    if (actor->brain != NULL)
        actor->brain->Fn_00092583(0x20);
    else
        actor->m_094 = -1;
    actor->id = -1;
}

// 0x6D: morph actor params[1] into the actor of marker params[0]: both actors
// are removed and the source marker's actor (and its parts) is spawned where
// the target actor was (or at the target marker when that position is 0).
// The target's zone and matrix are only read when it exists (else they are
// never used: the position stays 0); the reconstruction starts the zone at 0.
// PON_FIXTURE morph: use=cmd poke=0x40400004:int poke=0x4040000C:int poke=0x002EEC54:0x40900000
// PON_FIXTURE morph: poke=0x4090013C:0x40980000 poke=0x409800B0:0x40990000 poke=0x40980060:{1|2|3}
// PON_FIXTURE morph: stub=0x00118B0A:{0|0x41000000|0x41800000} poke=0x410000CC:float poke=0x410000D0:float
// PON_FIXTURE morph: poke=0x410000D4:float poke=0x410001A0:0x41F00000 poke=0x41F00004:int
// PON_FIXTURE morph: poke=0x4100016C:{0|0x41100000} poke=0x4180016C:{0|0x41900000}
// PON_FIXTURE morph: stub=0x00118C29:{0|0x40990000|0x40990000|0x40990094} poke=0x40990000:float poke=0x40990050:int
// PON_FIXTURE morph: poke=0x409900FC:{0|0|0x41} poke=0x40990190:0x42 stub=0x00059611:{0|1|0x100}
// PON_FIXTURE morph: stub=0x000B1ACD:{0|0x41A00000|0x41A00000|0x41A10000} poke=0x41A00178:{0|0x41C00000}
// PON_FIXTURE morph: poke=0x41A00494:{5|9} poke=0x002EEC50:{0|1|0x55}
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=morph
PON_FUNC(0x00120A9A) bool RimAI_MorphCharacter(RimContext*, void*, RimCommand* cmd, RimParam*) {
    Vec3 pos;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    s32 zone = 0;
    Mat4 matrix;
    RimActor* target = Rim_FindActor(cmd->params[1].i, 0, 0);
    if (target != NULL) {
        pos.x = target->pos.x;
        pos.y = target->pos.y;
        pos.z = target->pos.z;
        zone = target->zone->number;
        matrix = target->m_matrix;
        Rim_RemoveForMorph(target);
    }
    RimParam* params = cmd->params;
    s32 targetHandle = params[1].i;
    RimMarker* targetMarker = Rim_FindMarker(targetHandle);
    if (targetMarker == NULL) {
        RimLog_0012B5F2("MorphCharacter: Failed to find TARGET marker for %d. wtf?\n", targetHandle);
        return false;
    }
    RimActor* source = Rim_FindActor(params[0].i, 0, 0);
    if (source != NULL)
        Rim_RemoveForMorph(source);
    s32 sourceHandle = cmd->params[0].i;
    RimMarker* sourceMarker = Rim_FindMarker(sourceHandle);
    if (sourceMarker == NULL) {
        RimLog_0012B5F2("MorphCharacter: Failed to find SOURCE marker for %d. wtf?\n", sourceHandle);
        return false;
    }
    RimMarker local;
    local.Assign_000AE1F8(*sourceMarker);
    const Mat4* orientation;
    if (Vec3_IsZero_00059611(&pos)) {
        local.pos.x = targetMarker->pos.x;
        local.pos.y = targetMarker->pos.y;
        local.pos.z = targetMarker->pos.z;
        local.zone = targetMarker->zone;
        orientation = &targetMarker->matrix;
    } else {
        local.pos.x = pos.x;
        local.pos.y = pos.y;
        local.pos.z = pos.z;
        local.zone = (u16)zone;
        orientation = &matrix;
    }
    local.matrix = *orientation;
    u8 wasSpawning = g_spawning_002EEC50;
    g_spawning_002EEC50 = 1;
    RimActor* spawned = Actor_SpawnFromMarker_000B1ACD(&local, 1);
    if (spawned == NULL) {
        g_spawning_002EEC50 = wasSpawning;
        RimLog_0012B5F2("MorphCharacter: SX2SpawnMarker failed\n");
        return false;
    }
    RimLevel* level = Rim_Level();
    RimMarker* markers = level->markers;
    u32 index = (u32)((u8*)sourceMarker - (u8*)markers) / sizeof(RimMarker);
    RimMarker* part = &markers[index + 1];
    s32 handle = spawned->handle + 1;
    for (s32 i = index + 1; i < Rim_Level()->numMarkers; i++, part++) {
        if (part->name[0] != 0)
            break;
        if (spawned->ai != NULL) {
            RimActor* piece = Actor_SpawnFromMarker_000B1ACD(part, 1);
            piece->handle = handle++;
            Actor_Attach_000B64FA(spawned, piece, 1);
        }
    }
    g_spawning_002EEC50 = wasSpawning;
    return true;
}

// 0xED: play animation sequence params[0] on the camera actor or the script actor.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cam poke=0x40200104:{0x00010000|0x00010000|0x00020000}
// PON_TEST: poke=0x40400000:{1|1|2}
PON_FUNC(0x00120CF2) bool RimAI_PlaySequenceOnActor(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    NP3_EnsureSoundEngine_00022E10();
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimPlaySequenceOnActor():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* param = cmd->params;
    if (param->type != 1) {
        RimLog_0012B5F2("RimPlaySequenceOnActor():  Incorrect parameter type passed!\n");
        return false;
    }
    s32 sequence = param->i;
    RimActor* actor = g_cameraActor_0030F7C0 != NULL ? *g_cameraActor_0030F7C0
                                                      : Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("RimPlaySequenceOnActor():  Failed to find actor!\n");
        return false;
    }
    Actor_PlaySequence_000B3C83(actor, sequence);
    return true;
}

// 0xF6: stop animation sequence params[0] on the camera actor or the script actor.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cam poke=0x40200104:{0x00010000|0x00010000|0x00020000}
// PON_TEST: poke=0x40400000:{1|1|2}
PON_FUNC(0x00120D60) bool RimAI_StopSequenceOnActor(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    NP3_EnsureSoundEngine_00022E10();
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimStopSequenceOnActor():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* param = cmd->params;
    if (param->type != 1) {
        RimLog_0012B5F2("RimStopSequenceOnActor():  Incorrect parameter type passed!\n");
        return false;
    }
    s32 sequence = param->i;
    RimActor* actor = g_cameraActor_0030F7C0 != NULL ? *g_cameraActor_0030F7C0
                                                      : Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("RimStopSequenceOnActor():  Failed to find actor!\n");
        return false;
    }
    Actor_StopSequence_000B3D5A(actor, sequence);
    return true;
}

// ---- registration ------------------------------------------------------------------------
// The handler of commands 0x5E, 0x6C and 0xEA: 0x000A8D8C (`return true`, the
// body shared by the CGameRimExe* slot 4 and other code; identical code folding).
bool Rim_ReturnTrue_000A8D8C(RimContext* ctx, void* obj, RimCommand* cmd, RimParam* result);
PON_REF(0x000A8D8C, &Rim_ReturnTrue_000A8D8C);

// vftable slot 5: registers the handler of every AI command (ids 1-0xFF
// without 0x2E, 0x45, 0x57, 0x62, 0x98, 0x9C, 0xB2, 0xBA, 0xE2, 0xEE) through
// the virtual SetFunction.
// PON_TEST: conv=thiscall ret=bool poke=0x4F000100:0x002A0EE0
PON_FUNC(0x00120DCE) bool CGameRimExeAI::RegisterFunctions() {
    SetFunction(0x01, RimAI_GetHealth);
    SetFunction(0x02, RimAI_PlayAnimAction);
    SetFunction(0x03, RimAI_SetLockByType);
    SetFunction(0x04, RimAI_BreakLockByType);
    SetFunction(0x05, RimAI_AtDestination);
    SetFunction(0x06, RimAI_MoveToTriggerPos);
    SetFunction(0x5B, RimAI_MoveToTriggerPosExact);
    SetFunction(0x07, RimAI_MoveToActorPosition);
    SetFunction(0x08, RimAI_SetTarget);
    SetFunction(0x1D, RimAI_ClearTarget);
    SetFunction(0x09, RimAI_FireOnTarget);
    SetFunction(0x0A, RimAI_GoToNearestHide);
    SetFunction(0x0B, RimAI_CountNearPlayer);
    SetFunction(0x0C, RimAI_CountInState);
    SetFunction(0x0D, RimAI_SumHealth);
    SetFunction(0x0E, RimAI_HasHeldType);
    SetFunction(0x0F, RimAI_Spawn);
    SetFunction(0x10, RimAI_SetMotionLevel);
    SetFunction(0x11, RimAI_SetFlag4ByType);
    SetFunction(0x12, RimAI_ClearFlag20);
    SetFunction(0x13, RimAI_SetFlag4);
    SetFunction(0x14, RimAI_PlayerRimControl);
    SetFunction(0x15, RimAI_Teleport);
    SetFunction(0x18, RimAI_BreakLockActor);
    SetFunction(0x17, RimAI_SetRIMLockActor);
    SetFunction(0x16, RimAI_PlayAnimActionFrames);
    SetFunction(0x19, RimAI_TurnToTriggerPos);
    SetFunction(0x1A, RimAI_TurnToRotation);
    SetFunction(0x1E, RimAI_TurnXDegrees);
    SetFunction(0x1B, RimAI_MoveToTriggerAndAlign);
    SetFunction(0x25, RimAI_AlignToTrigger);
    SetFunction(0x1C, RimAI_PrepareForRim);
    SetFunction(0x1F, RimAI_ActorGodMode);
    SetFunction(0x20, RimAI_CallAI5F0);
    SetFunction(0x21, RimAI_Kill);
    SetFunction(0x22, RimAI_Remove);
    SetFunction(0x23, RimAI_ForceHideExit);
    SetFunction(0x24, RimAI_EnqueueCommand);
    SetFunction(0x26, RimAI_ResetAIMemory);
    SetFunction(0x27, RimAI_TurnToFaceActor);
    SetFunction(0x28, RimAI_SetRIMLockFaction);
    SetFunction(0x29, RimAI_BreakLockFaction);
    SetFunction(0x2A, RimAI_IsDead);
    SetFunction(0x2B, RimAI_ReSpawnActor);
    SetFunction(0x2C, RimAI_GotoHideNode);
    SetFunction(0x2D, RimAI_MoveToRim);
    SetFunction(0x2F, RimAI_PlayAnimActionInstant);
    SetFunction(0x30, RimAI_AlignToTriggerInstant);
    SetFunction(0x31, RimAI_TurnToFaceActorInstant);
    SetFunction(0x32, RimAI_TurnToOrientationInstant);
    SetFunction(0x33, RimAI_EnqueuePatrolCommand);
    SetFunction(0x34, RimAI_ClearCurrentAction);
    SetFunction(0x35, RimAI_ClearQueue);
    SetFunction(0x36, RimAI_Brain20ByType);
    SetFunction(0x37, RimAI_Get094);
    SetFunction(0x38, RimAI_Get098);
    SetFunction(0x39, RimAI_HasAIBits);
    SetFunction(0x3A, RimAI_SetBrainC8);
    SetFunction(0x3B, RimAI_IsAnimAction);
    SetFunction(0x3C, RimAI_Brain834CB);
    SetFunction(0x3D, RimAI_GetSquad29C);
    SetFunction(0x3E, RimAI_SetAgent278);
    SetFunction(0x3F, RimAI_SetBrainAC);
    SetFunction(0x40, RimAI_HeadTrack);
    SetFunction(0x41, RimAI_HeadTrackAtTrigger);
    SetFunction(0x42, RimAI_HeadTrackAtAngle);
    SetFunction(0x43, RimAI_ClearBrain94);
    SetFunction(0x49, RimAI_HeadTrackOff);
    SetFunction(0x44, RimAI_SetAITrigger);
    SetFunction(0x47, RimAI_SetFlagsA0);
    SetFunction(0x46, RimAI_ClearFlagsA0);
    SetFunction(0x48, RimAI_SetPlayerFlag);
    SetFunction(0x73, RimAI_ClearPlayerFlag);
    SetFunction(0x4A, RimAI_ActorAFC62);
    SetFunction(0x4B, RimAI_ActorACE20);
    SetFunction(0x4C, RimAI_ActorACE20Reset);
    SetFunction(0x4D, RimAI_ReSpawnMarker);
    SetFunction(0x5C, RimAI_SilentAlarm);
    SetFunction(0x4E, RimAI_ShoutCustom);
    SetFunction(0x4F, RimAI_StifleCustom);
    SetFunction(0x50, RimAI_StifleCustomAllActors);
    SetFunction(0x51, RimAI_ShoutCustom2D);
    SetFunction(0x52, RimAI_StifleCustom2D);
    SetFunction(0x53, RimAI_GetIsShoutingCustom);
    SetFunction(0x54, RimAI_GetIsShoutingCustomAllActors);
    SetFunction(0x55, RimAI_GetIsShoutingCustom2D);
    SetFunction(0x5F, RimAI_ResetRepeatTimeoutGlobal);
    SetFunction(0x60, RimAI_ResetRepeatTimeout);
    SetFunction(0x56, RimAI_SetAI664);
    SetFunction(0x58, RimAI_SetAnimActionFrame);
    SetFunction(0x59, RimAI_HealthPercent);
    SetFunction(0x5A, RimAI_DoLongJumpToTrigger);
    SetFunction(0x5D, RimAI_CameraTarget);
    SetFunction(0x5E, Rim_ReturnTrue_000A8D8C);
    SetFunction(0x61, RimAI_MakeHealthMeter);
    SetFunction(0x63, RimAI_HasWeaponDrawn);
    SetFunction(0x64, RimAI_SetAIFlag5F8);
    SetFunction(0x65, RimAI_AddMoodLayer);
    SetFunction(0x66, RimAI_ClearFlag1);
    SetFunction(0x68, RimAI_SetAmmoCount);
    SetFunction(0x69, RimAI_IsPlayerState);
    SetFunction(0x6A, RimAI_SetHealthPercent);
    SetFunction(0x6B, RimAI_AddHealth);
    SetFunction(0x6C, Rim_ReturnTrue_000A8D8C);
    SetFunction(0x6D, RimAI_MorphCharacter);
    SetFunction(0x6E, RimAI_LinkWithSlave);
    SetFunction(0x67, RimAI_TargetPlayer);
    SetFunction(0x6F, RimAI_HasAnyWeapon);
    SetFunction(0x70, RimAI_HasSpecificItem);
    SetFunction(0x71, RimAI_PlayAnimActionActorInstant);
    SetFunction(0x72, RimAI_ChangeFaction);
    SetFunction(0x74, RimAI_SetAttribute);
    SetFunction(0x75, RimAI_IsTargetingActor);
    SetFunction(0x76, RimAI_IsStunned);
    SetFunction(0x77, RimAI_IsBulletDodging);
    SetFunction(0x78, RimAI_IsInFocus);
    SetFunction(0x79, RimAI_TeleportGroup);
    SetFunction(0x7A, RimAI_ActorImpulse);
    SetFunction(0x7B, RimAI_BGImpulse);
    SetFunction(0x7C, RimAI_HasLOSToTarget);
    SetFunction(0x7D, RimAI_CheckState);
    SetFunction(0x89, RimAI_CheckStateActor);
    SetFunction(0x7E, RimAI_RemoveMoodLayer);
    SetFunction(0x7F, RimAI_DropWeapon);
    SetFunction(0x80, RimAI_ActorFade);
    SetFunction(0x81, RimAI_TetherToActor);
    SetFunction(0x82, RimAI_TetherToTrigger);
    SetFunction(0x83, RimAI_BreakTether);
    SetFunction(0x84, RimAI_IsPerformingAttack);
    SetFunction(0x85, RimAI_IsOnCeiling);
    SetFunction(0x88, RimAI_SetMelee);
    SetFunction(0x86, RimAI_DropWeapon2);
    SetFunction(0x87, RimAI_CheckInputFlag);
    SetFunction(0x8A, RimAI_LastDamageType);
    SetFunction(0x8B, RimAI_CritterFollowBRPChain);
    SetFunction(0xE9, RimAI_CritterSetTargetBRP);
    SetFunction(0x8C, RimAI_GetFocus);
    SetFunction(0x8D, RimAI_FocusPercent);
    SetFunction(0x8E, RimAI_MakeHealthMeterEx);
    SetFunction(0x8F, RimAI_CheckSimultaneousAttack);
    SetFunction(0x90, RimAI_CheckForPowerBubble);
    SetFunction(0x91, RimAI_ForcePickup);
    SetFunction(0x9E, RimAI_PickupAWeapon);
    SetFunction(0x93, RimAI_Stun);
    SetFunction(0x94, RimAI_IsTargetingPlayer);
    SetFunction(0x95, RimAI_SetAnimFlag);
    SetFunction(0x96, RimAI_SubtractHealth);
    SetFunction(0x92, RimAI_Fn_BEB9B);
    SetFunction(0x97, RimAI_NearerTrigger);
    SetFunction(0x99, RimAI_NearerActor);
    SetFunction(0x9A, RimAI_ActorExists);
    SetFunction(0x9B, RimAI_IsWithinRange);
    SetFunction(0x9D, RimAI_Has4D4);
    SetFunction(0x9F, RimAI_ActorTrigger12A113);
    SetFunction(0xA0, RimAI_GetAnimFlag);
    SetFunction(0xA1, RimAI_ResetMarker);
    SetFunction(0xA2, RimAI_Set15C);
    SetFunction(0xA4, RimAI_DrawWeapon);
    SetFunction(0xA3, RimAI_IsPlayerFlagSet);
    SetFunction(0xA5, RimAI_ActorExistsAny);
    SetFunction(0xA6, RimAI_HasSpecificWeaponDrawn);
    SetFunction(0xA7, RimAI_NYI);
    SetFunction(0xA8, RimAI_LastDamagedBy);
    SetFunction(0xA9, RimAI_UseAmmo);
    SetFunction(0xAA, RimAI_HasLOSBetween);
    SetFunction(0xAB, RimAI_SpawnAtActorPosition);
    SetFunction(0xAC, RimAI_OverrideMeleeVortex);
    SetFunction(0xAD, RimAI_SquadForceLeader);
    SetFunction(0xAE, RimAI_SquadBeginEntranceManeuver);
    SetFunction(0xAF, RimAI_SquadEndManeuver);
    SetFunction(0xB0, RimAI_SquadMergeTwoIntoOne);
    SetFunction(0xBD, RimAI_SquadBeginManeuver);
    SetFunction(0xBE, RimAI_AIReturnToNormalMode);
    SetFunction(0xB1, RimAI_SetAbilityFlag);
    SetFunction(0xB3, RimAI_SetBehaviorFlag);
    SetFunction(0xB4, RimAI_CheckAbilityFlag);
    SetFunction(0xB5, RimAI_CheckBehaviorFlag);
    SetFunction(0xB6, RimAI_AssignVoice);
    SetFunction(0xB7, RimAI_LockAllPlayerMoves);
    SetFunction(0xB8, RimAI_HasMood);
    SetFunction(0xC1, RimAI_RemoveAllMoodLayers);
    SetFunction(0xB9, RimAI_StorePlayerHeight);
    SetFunction(0xBB, RimAI_SetSoundMinMaxDistanceMultiplier);
    SetFunction(0xBF, RimAI_SquadIsInManeuver);
    SetFunction(0xC0, RimAI_SquadTransferActorToSquad);
    SetFunction(0xBC, RimAI_WasDamagedThisFrame);
    SetFunction(0xC2, RimAI_ShowProps);
    SetFunction(0xC3, RimAI_SetFightMessage);
    SetFunction(0xC4, RimAI_NumEnemiesInMelee);
    SetFunction(0xC5, RimAI_MakeRagdoll);
    SetFunction(0xC6, RimAI_SetActorMiscFlag);
    SetFunction(0xC7, RimAI_GetActorMiscFlag);
    SetFunction(0xC8, RimAI_WeaponDecayOverride);
    SetFunction(0xC9, RimAI_SaveHealth);
    SetFunction(0xCA, RimAI_RestoreSavedHealth);
    SetFunction(0xCB, RimAI_Set448);
    SetFunction(0xCC, RimAI_SaveActorPos);
    SetFunction(0xCD, RimAI_RestoreActorPos);
    SetFunction(0xCE, RimAI_IsInventoryFull);
    SetFunction(0xCF, RimAI_RibbonEffect);
    SetFunction(0xD0, RimAI_TimeScaleActor);
    SetFunction(0xD1, RimAI_SetWeaponPickupPercent);
    SetFunction(0xD2, RimAI_IsTetheredToTrigger);
    SetFunction(0xD3, RimAI_GrenadeSetNumAndType);
    SetFunction(0xD4, RimAI_GrenadeThrowAtTarget);
    SetFunction(0xD5, RimAI_GetMoveCount);
    SetFunction(0xD6, RimAI_AmmoInArmedWeapon);
    SetFunction(0xD8, RimAI_ParticleToWeapon);
    SetFunction(0xD7, RimAI_OverrideHideNodeTime);
    SetFunction(0xD9, RimAI_Teleport2);
    SetFunction(0xDA, RimAI_RunTime12CC6A);
    SetFunction(0xDC, RimAI_AttachHealthMeter);
    SetFunction(0xDD, RimAI_SetFlag1000);
    SetFunction(0xDE, RimAI_FlashHealthMeter);
    SetFunction(0xDB, RimAI_ActorCrossFade);
    SetFunction(0xE1, RimAI_ChangePrimaryAction);
    SetFunction(0xE3, RimAI_ChangePrimaryActionActor);
    SetFunction(0xDF, RimAI_AddSecondary);
    SetFunction(0xE0, RimAI_AddSecondaryActor);
    SetFunction(0xE4, RimAI_AddSecondaryInstant);
    SetFunction(0xE5, RimAI_AddSecondaryActorInstant);
    SetFunction(0xE6, RimAI_CameraE6);
    SetFunction(0xE7, RimAI_CameraE7);
    SetFunction(0xF2, RimAI_CameraF2);
    SetFunction(0xF3, RimAI_CameraF3);
    SetFunction(0xE8, RimAI_IsInFightState);
    SetFunction(0xEA, Rim_ReturnTrue_000A8D8C);
    SetFunction(0xEB, RimAI_CrittersSpawnFlockFromBRP);
    SetFunction(0xEC, RimAI_IsPerformingAttackItemLess);
    SetFunction(0xED, RimAI_PlaySequenceOnActor);
    SetFunction(0xF6, RimAI_StopSequenceOnActor);
    SetFunction(0xEF, RimAI_PurgeInventory);
    SetFunction(0xF0, RimAI_CrittersHasPromotedAtRange);
    SetFunction(0xF4, RimAI_ForceJump);
    SetFunction(0xF1, RimAI_IsFlightActorInTieUp);
    SetFunction(0xF5, RimAI_IsShortStunned);
    SetFunction(0xF7, RimAI_Is250Negative);
    SetFunction(0xF8, RimAI_CheckAIFlags5D8);
    SetFunction(0xF9, RimAI_IsFight3B0);
    SetFunction(0xFA, RimAI_SetAI608);
    SetFunction(0xFB, RimAI_ResetFocusStun);
    SetFunction(0xFC, RimAI_IsPlayerB10D5);
    SetFunction(0xFD, RimAI_SetMiscFlag800);
    SetFunction(0xFE, RimAI_SetMiscFlag2000);
    SetFunction(0xFF, RimAI_PullToTrigger);
    return true;
}
