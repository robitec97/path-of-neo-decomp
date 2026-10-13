// RimExecute.h - the RIM script runner: CRimExecute (RTTI, vftable 0x002A7464)
// and the game's subclass CGameRimExecute (RTTI, vftable 0x00283B3C, created by
// SX2Game.cpp), reconstructed in src/unknown/RimExecute.cpp
// (0x0012B5F2-0x0012C521). The command executor base class CRimExecuteClass is
// declared in unknown/gameRimExeAI.h.
//
// File name: hypothesis from the class names (the run-time file next to it is
// Z:\M3\Code\Matrix\Shared\RIM\rimRunTime.cpp; directory probably
// Matrix\Shared\RIM). Member names are descriptive.
//
// This header must not include gameRimExeAI.h: SX2Game.cpp (which includes it
// through SX2Game.h) declares its own views of the CGameRimExe* classes.
#pragma once
#include <pon/pon.h>

#include "Matrix/Shared/RIM/RimTypes.h"
#include "SU/SU_LinkList.h"

struct RimContext;
class CRimExecuteClass;
// A command handler (same typedef as gameRimExeAI.h).
typedef bool (*RimHandler)(RimContext* ctx, void* obj, RimCommand* cmd, RimParam* result);

// The script runner. It keeps the running scripts ("ActiveRims") and the
// command executors by execution class type (0 GLOBAL, 3 BGOBJ, 4 LIGHT,
// 6 TRIGGER, 7 AI, 12 CAMERA, 13 PARTICLE, 14 SOUND, 15 RIM, 17 SPACEWARP).
class CRimExecute {
public:
    CRimExecute();                                      // 0x0012BF1E
    ~CRimExecute();                                     // 0x0012BF3E: not virtual
    virtual void Wait(CRim* rim, RimFrame* frame);      // slot 0: 0x0012BBA4: wait (unless "skip next wait")
    virtual void Run(CRim* rim);                        // slot 1: 0x0012C41B: runs the script's current frame
    virtual bool Update();                              // slot 2: 0x0012BD47: runs every active script
    virtual void NextFrame(CRim* rim);                  // slot 3: 0x0012B93B
    virtual void OnStop(CRim* rim);                     // slot 4: 0x0016F10B (empty, shared `ret 4`)
    virtual void OnLoop(CRim* rim);                     // slot 5: 0x0016F10B
    virtual bool CheckEnd(CRim* rim);                   // slot 6: 0x0012C014: loops or stops a finished script
    virtual void DebugBreak();                          // slot 7: 0x00023ECD (empty; commands with flag 0x100)
    virtual bool IsActive(CRim* rim);                   // slot 8: 0x0012BFF3

    void Init();                                        // 0x0012B8DD
    void Register(s32 id, CRimExecuteClass* executor);  // 0x0012B90D: m_classes[id] = executor, initialises it
    void Fn_0012BCF9();                                 // 0x0012BCF9: stops every script, frees the executors
                                                        //   (SX2Game.cpp calls it on level unload)
    // These three return the handler's result byte as it is (not normalised to 0 / 1).
    u8 ExecuteGroup(RimHandler handler, RimContext* group, RimCommand* cmd, RimParam* result);    // 0x0012B97B
    u8 Execute(RimContext* track, RimCommand* cmd, RimParam* result);                             // 0x0012BA19
    u8 ExecuteCondGroup(RimHandler handler, RimContext* group, RimCommand* cmd, RimParam* result,
                        s32 type, s32 op, const void* value);                                     // 0x0012BDAD
    bool Start(CRim* rim);                              // 0x0012BF73: false if it is already active
    bool Stop(CRim* rim);                               // 0x0012BFAC
    RimCommand* ExecuteIf(CRim* rim, RimFrame* frame, RimCommand* ifCmd, RimContext* track);      // 0x0012C07F
    bool ExecuteCommands(CRim* rim, RimFrame* frame, RimContext* track);                          // 0x0012C272

    SU_LinkList<CRim*> m_active;        // 0x04: "ActiveRims"
    u32 m_classMask;                    // 0x14: execution class types that run (-1: all)
    f32 m_time;                         // 0x18: script clock in frames (CGameRimExecute::Update)
    s32 m_frame;                        // 0x1C: whole frames of m_time
    s32 m_prevFrame;                    // 0x20: m_frame of the previous update
    void** m_objects;                   // 0x24: while a script runs: its header's object table (flag 0x400)
    CRimExecuteClass* m_classes[0x21];  // 0x28: executors by execution class type
};
PON_SIZE(CRimExecute, 0xAC);
PON_OFFSET(CRimExecute, m_active, 0x04);
PON_OFFSET(CRimExecute, m_classMask, 0x14);
PON_OFFSET(CRimExecute, m_objects, 0x24);
PON_OFFSET(CRimExecute, m_classes, 0x28);

// The game's runner (RTTI CGameRimExecute, vftable 0x00283B3C, emitted with
// SX2Game.cpp, which defines the destructor and Run).
class CGameRimExecute : public CRimExecute {
public:
    CGameRimExecute() {}
    ~CGameRimExecute();                                 // 0x0004062C (SX2Game.cpp)
    virtual void Run(CRim* rim);                        // 0x00040631 (SX2Game.cpp): CRimExecute::Run
    virtual bool Update();                              // 0x0012B6FD: advances the clock, runs each new frame
    virtual void OnStop(CRim* rim);                     // 0x0012B799: stops the script's sound
};
PON_SIZE(CGameRimExecute, 0xAC);

// ---- the RIM log (RimExecute.cpp) ------------------------------------------------------
// Also declared in gameRimExeAI.h (same signatures).
// 0x0012B5F2: formats the message and RIMTRACEs it with the current script's
// name, frame and the game clock (or "(RIM unknown)").
void RimLog_0012B5F2(const char* format, ...);
// 0x0012B661: formats into a local buffer only (output compiled out).
void RimLogQuiet_0012B661(const char* format, ...);
// 0x0012B688: formats, then prefixes the script name and frame into a second
// local buffer (output compiled out).
void RimLogFrame_0012B688(const char* format, ...);
