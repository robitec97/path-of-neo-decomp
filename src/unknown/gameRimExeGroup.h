// gameRimExeGroup.h - CGameRimExeGroup, the RIM command executor for object
// groups ("GROUP"), and the view of the group object its handlers use.
//
// File name: hypothesis after gameRimDialogLoader.cpp / CGameRimDialogLoader
// (Matrix\Shared\RIM), as for gameRimExeAI.cpp. The class name comes from RTTI
// (.?AVCGameRimExeGroup@@, vftable 0x002A59A4, base CRimExecuteClass); handler
// names come from their RIM log messages where they have one, else from what
// they do. Field names are descriptive.
#pragma once
#include <pon/pon.h>

#include "unknown/gameRimExeAI.h"
#include "unknown/gameRimExeBgObj.h"

class CGameRimExeGroup : public CRimExecuteClass {
public:
    CGameRimExeGroup();                                    // 0x00127CC8
    // Slot 4 is 0x000A8D8C (`return true`, shared by every CGameRimExe* class).
    virtual bool Initialise() { return true; }
    virtual bool RegisterFunctions();                      // 0x00128034
};

// ---- the group object (second handler argument) ------------------------------------------
// A group of level objects: the same layout as gameRimExeAI.h's RimLocals (the
// group a script header points to with RimHeader::locals), seen here with the
// fields the GROUP commands use.
struct RimGroup {
    char name[0x38];              // 0x00: printed with %s
    s16 numBgObjects;             // 0x38
    s16 numTriggers;              // 0x3A (RimLocals::numTriggers)
    s16 numRims;                  // 0x3C (RimLocals::numRims)
    u8 m_3E[0x4C - 0x3E];
    u32 flags;                    // 0x4C: 1 = command 0x0A, 2 = hidden ("HIDEGROUP"), 4 = scripts stopped
    s32 userValue;                // 0x50: "GROUPSETUSERVALUE" / "GROUPGETUSERVALUE"
    u8 m_54[0x58 - 0x54];
    RimBgObject** bgObjects;      // 0x58: the group's background objects
    RimTrigger** triggers;        // 0x5C (RimLocals::triggers)
    RimHeader** rims;             // 0x60: the group's scripts (RimLocals::rims)
};
PON_OFFSET(RimGroup, numBgObjects, 0x38);
PON_OFFSET(RimGroup, numRims, 0x3C);
PON_OFFSET(RimGroup, flags, 0x4C);
PON_OFFSET(RimGroup, userValue, 0x50);
PON_OFFSET(RimGroup, bgObjects, 0x58);
PON_OFFSET(RimGroup, rims, 0x60);

// The flag bytes of a running script (CRim, RimTypes.h) that the GROUP and RIM
// commands change: the low byte of CRim::flags and the byte at +0x12.
struct RimRunState {
    u8 m_00[4];
    u8 flags04;                   // 0x04: 0x02 cleared by RIMSKIPNEXTWAIT, 0x04 cleared on start,
                                  //       0x08 skip the next wait, 0x10 stopped, 0x20 touched from any
                                  //       direction (no facing test)
    u8 m_05[0x12 - 0x05];
    u8 flags12;                   // 0x12: 0x02 paused (RIMPAUSE, GROUP command 9), cleared on start
};
PON_OFFSET(RimRunState, flags04, 0x04);
PON_OFFSET(RimRunState, flags12, 0x12);
inline RimRunState* Rim_RunState(CRim* rim) {
    return (RimRunState*)rim;
}

// The actor field command 8 sets (gameRimExeAI.h's RimActor::m_4D4, which its
// command 0x9D tests).
struct RimGroupActor {
    u8 m_000[0x4D4];
    RimGroup* group;              // 0x4D4
};
PON_OFFSET(RimGroupActor, group, 0x4D4);

// The RIM runner (GamePointers::rimExecute, CGameRimExecute): starts a script;
// false if it is already active (RpgInterface.cpp's Rpg_RimStart_0012BF73).
bool __thiscall RimExecute_Start_0012BF73(CGameRimExecute* runner, CRim* rim);
