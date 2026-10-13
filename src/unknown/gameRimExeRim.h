// gameRimExeRim.h - CGameRimExeRim, the RIM command executor for scripts
// themselves ("RIM": start, stop, pause, frame, touching tests), and the views
// of the script objects its handlers use.
//
// File name: hypothesis after gameRimDialogLoader.cpp / CGameRimDialogLoader
// (Matrix\Shared\RIM), as for gameRimExeAI.cpp. The class name comes from RTTI
// (.?AVCGameRimExeRim@@, vftable 0x002A5C78, base CRimExecuteClass); handler
// names come from their RIM log messages ("RIMSTART", "RIMTOUCHING",
// "IsRIMActive", ...), else from what they do.
#pragma once
#include <pon/pon.h>

#include "unknown/gameRimExeAI.h"
#include "unknown/gameRimExeGroup.h"

class CGameRimExeRim : public CRimExecuteClass {
public:
    CGameRimExeRim();                                      // 0x001286C5
    // Slot 4 is 0x000A8D8C (`return true`, shared by every CGameRimExe* class).
    virtual bool Initialise() { return true; }
    virtual bool RegisterFunctions();                      // 0x00129361
};

// ---- the script object ------------------------------------------------------------------
// A script placed in the level (0x7C bytes): RimTypes.h's RimHeader and
// gameRimExeAI.h's RimRimRef, seen with the fields the RIM commands use. It is
// the second handler argument of most RIM commands (the script the command
// names, NULL when there is none).
struct RimScript {
    char name[0x44];              // 0x00: printed with %s
    CRim* rim;                    // 0x44: the running script (NULL: none)
    u8 m_48[0x4C - 0x48];
    Vec3 pos;                     // 0x4C
    f32 radius;                   // 0x58: reach, added to the actor's own (touching tests)
    Vec3 dir;                     // 0x5C: actors must face along it (unless flag 0x20 of the script)
    s32 id;                       // 0x68: the handle scripts use
    RimGroup* group;              // 0x6C: the owning group (RimHeader::locals); NULL: the zone owns it
    RimTrigger* trigger;          // 0x70: when set, "touching" means being in this trigger
    u8 m_74[0x78 - 0x74];
    s32 soundWad;                 // 0x78: handle of the script's sound WAD (-1: not loaded;
                                  //       gameRimExeSound.cpp)
};
PON_SIZE(RimScript, 0x7C);
PON_OFFSET(RimScript, rim, 0x44);
PON_OFFSET(RimScript, pos, 0x4C);
PON_OFFSET(RimScript, radius, 0x58);
PON_OFFSET(RimScript, dir, 0x5C);
PON_OFFSET(RimScript, id, 0x68);
PON_OFFSET(RimScript, group, 0x6C);
PON_OFFSET(RimScript, trigger, 0x70);
PON_OFFSET(RimScript, soundWad, 0x78);

// The script fields of a level zone (gameRimExeAI.h's RimZone, 0xF0 bytes).
struct RimScriptZone {
    u8 m_00[0x5C];
    s32 numScripts;               // 0x5C (RimZone::numRims)
    u8 m_60[0x98 - 0x60];
    RimScript* scripts;           // 0x98 (RimZone::rims)
    u8 m_9C[0xDC - 0x9C];
    s32 ownerValue;               // 0xDC: "owner value" of the zone's scripts without a group
    u8 m_E0[0xF0 - 0xE0];
};
PON_SIZE(RimScriptZone, 0xF0);
PON_OFFSET(RimScriptZone, numScripts, 0x5C);
PON_OFFSET(RimScriptZone, scripts, 0x98);
PON_OFFSET(RimScriptZone, ownerValue, 0xDC);

// The actor's reach for the touching tests (beyond gameRimExeAI.h's RimActor).
struct RimTouchActor {
    u8 m_000[0x1AC];
    f32 reach;                    // 0x1AC
};
PON_OFFSET(RimTouchActor, reach, 0x1AC);

// The RIM run-time object at 0x0030F7B4 (rimRunTime.cpp): the level's global
// scripts and the scripts actors run ("ADDACTORRIM" / "REMOVEACTORRIM").
struct RimRunTimeScripts {
    u8 m_00[4];
    s32 numScripts;               // 0x04 (0x0030F7B8)
    RimScript* scripts;           // 0x08 (0x0030F7BC)

    void AddActorRim_0012CC6A(s32 handle, RimActor* actor, s32 a3);    // thiscall, ret 0xC
    bool RemoveActorRim_0012CD6B(s32 handle, RimActor* actor);         // thiscall, ret 8
};
PON_OFFSET(RimRunTimeScripts, numScripts, 0x04);

// The RIM runner (GamePointers::rimExecute, SX2Game.h's CRimExecute) seen
// through its vftable: slot 8 (0x0012BFF3) tells whether a script is in its
// active list.
class RimRunner {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual bool IsActive(CRim* rim);                      // slot 8
};

// The level script's query callback (GamePointers +0x6A4, set by the level
// scripts in Matrix\Scripts; NULL: none).
typedef u8 (*RimLevelQuery)(s32 a, s32 b, s32 c);
struct RimQueryPointers {
    u8 m_000[0x6A4];
    RimLevelQuery levelQuery;     // 0x6A4
};
PON_OFFSET(RimQueryPointers, levelQuery, 0x6A4);

// ---- helpers of this file ---------------------------------------------------------------
void Rim_StartGlobalScripts(s32 handle);                   // 0x00129137
bool Rim_StopGlobalScript(s32 handle);                     // 0x00129198
