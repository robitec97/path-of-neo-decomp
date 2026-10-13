// RimExecute.cpp - the RIM execution core (0x0012B5F2-0x0012C521): the RIM log,
// CGameRimExecute's overrides, the command executor base CRimExecuteClass and
// the script runner CRimExecute (frames, command blocks, IF chains, waits).
//
// Bounds (observed): the CGameRimExeTrigger file ends with its RegisterFunctions
// at 0x0012B5F1. This file's .rdata (0x002A72A0-0x002A7493: the RIM log's
// formats, the CRimExecuteClass vftable and messages, the runner's messages, the
// SU_LinkList.h path, the CRimExecute vftable and "ActiveRims") has no float
// constants, unlike the CGameRimExe* files before it and rimRunTime.cpp after it
// (0x002A7494). The code ends with CRimExecute::Run (0x0012C41B-0x0012C521):
// 0x0012C522 is the copy constructor of the running script (CRimRunTime:
// rimRunTime.cpp copies scripts as "CRimRunTimeCpy" with it), followed by
// other script methods and the SU_LinkList instances only rimRunTime.cpp uses,
// so rimRunTime.cpp is taken to start there (findings/RimExecute.md). Whether
// the RIM log and CGameRimExecute are a translation unit of their own is not
// known (no marker between them and CRimExecuteClass); the file name is a
// hypothesis.
//
// The runner works on a running script (CRim, RimTypes.h; seen here as RimRun)
// whose frames hold commands (RimCommand); each command belongs to a track
// (RimContext: the object the script drives, or a group of tracks) and is
// executed by the CRimExecuteClass registered for its execution class type.
#define SU_LINKLIST_FILE "z:/m3/code/SG/..\\SU\\SU_LinkList.h"
#include "RimExecute.h"

#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"
#include "unknown/gameRimExeAI.h"
#include <pon/crt.h>

typedef __builtin_va_list va_list;
extern "C" {
int vsprintf(char* buffer, const char* format, va_list args);   // CRT 0x001FACF6
int sprintf(char* buffer, const char* format, ...);             // CRT 0x001FA2C8
char* strcpy(char* dst, const char* src);                       // CRT 0x001FA1D0
}

// ---- views ------------------------------------------------------------------------------
// The script header's fields the runner uses (RimTypes.h's RimHeader).
struct RimRunHeader {
    u8 m_00[0x74];
    void** objects;               // 0x74: object table of scripts with flag 0x400
    s32 soundBank;                // 0x78: the script's sound bank handle (-1: none; gameRimExeSound.cpp)
};
PON_OFFSET(RimRunHeader, objects, 0x74);
PON_OFFSET(RimRunHeader, soundBank, 0x78);

// A running script (RimTypes.h's CRim) as the runner sees it.
enum {
    RIM_LOOP = 0x01,              // restarts at the end (else stops)
    RIM_WAITING = 0x02,           // a WAIT stopped the current frame
    RIM_NO_RESTART = 0x04,        // Start does nothing
    RIM_SKIP_WAIT = 0x08,         // the next WAIT does not wait
    RIM_STOP = 0x10,              // stops at the next CheckEnd
    RIM_OBJECTS = 0x400,          // tracks index the header's object table
};
struct RimRun {
    u8 m_00[4];
    u16 flags;                    // 0x04
    u16 lastFrame;                // 0x06
    f32 time;                     // 0x08
    s16 frame;                    // 0x0C
    s16 prevFrame;                // 0x0E: frame before the last SetFrame
    s16 frameIndex;               // 0x10: index of the current frame record
    u8 flags12;                   // 0x12: 0x02 paused (gameRimExeGroup.h)
    u8 m_13[0x16 - 0x13];
    u16 numFrames;                // 0x16
    u8 m_18[0x1C - 0x18];
    RimFrame* frames;             // 0x1C
    RimFrame* executed;           // 0x20: the frame record executed last (RimTypes.h's m_20)
    RimRunHeader* header;         // 0x24
};
PON_OFFSET(RimRun, flags, 0x04);
PON_OFFSET(RimRun, time, 0x08);
PON_OFFSET(RimRun, frameIndex, 0x10);
PON_OFFSET(RimRun, numFrames, 0x16);
PON_OFFSET(RimRun, executed, 0x20);
PON_OFFSET(RimRun, header, 0x24);

// Command flags (RimCommand::m_04).
enum {
    CMD_SINGLE = 0x01,            // not run on a group's children
    CMD_BUILTIN = 0x04,           // WAIT / SKIPNEXTWAIT: never executed by a class
    CMD_IF = 0x08,                // starts an IF chain (params: type, op, value, then, else, end)
    CMD_CONDITION = 0x10,         // a condition of the IF chain before it
    CMD_BLOCK_END = 0x40,         // last command of an IF branch
    CMD_GROUP = 0x80,             // runs on every child of a group track
    CMD_BREAK = 0x100,            // DebugBreak first
    CMD_DRAW = 0x200,             // compiled-out debug draw at the player (IF: the first condition decides)
    CMD_FALSE = 0x400,            // IF: the condition counts as false
    CMD_SELF = 0x800,             // the track's object without the type test
    CMD_DONE = 0x1000,            // set when the command has been reached
    CMD_BLOCK = 0x2000,           // starts a block run once per child of its group track
    CMD_BLOCK_LAST = 0x4000,      // ends that block
};

// Track fields (gameRimExeAI.h's RimContext): +0x16 bit 0 mutes the track's
// commands; the handle's bits 18-22 are its execution class type - 1; +0x20
// is its object (or the object's index with RIM_OBJECTS); children are tracks.
inline RimContext* Cmd_Track(RimCommand* cmd) {
    return (RimContext*)cmd->m_def;
}
inline s32 Track_Type(RimContext* track) {
    return ((track->actorHandle >> 18) & 0x1F) + 1;
}
inline RimContext* Track_Child(RimContext* track, s32 i) {
    return (RimContext*)track->children[i];
}
inline void* Track_Object(void** objects, RimContext* track) {
    s32 object = track->m_20;
    if (objects == NULL)
        return (void*)object;
    if (object < 0)
        return NULL;
    return objects[object];
}

// Handlers return bool, but the runner passes their result byte on as it is
// (MSVC: al), so they are called through a byte-returning type.
typedef u8 (*RimHandlerByte)(RimContext* ctx, void* obj, RimCommand* cmd, RimParam* result);
inline u8 Rim_CallHandler(RimHandler handler, RimContext* track, void* obj, RimCommand* cmd, RimParam* result) {
    return ((RimHandlerByte)handler)(track, obj, cmd, result);
}

// The handler result of an IF condition and a block of commands: both have an
// out-of-line empty constructor (identical-code folding: 0x000FA33B, `mov eax,
// ecx`), the block also an empty destructor (0x00023ECD) (config/symbols.d).
struct RimRunResult : RimParam {
    RimRunResult();
};
struct RimRunBlock : RimFrame {
    RimRunBlock();
    ~RimRunBlock();
};

// ---- externals -------------------------------------------------------------------------
PON_REF(0x0030F7C0, &g_cameraActor_0030F7C0);
PON_REF(0x00022E10, &NP3_EnsureSoundEngine_00022E10);
// Sets the script's frame, keeping the previous one (rimRunTime.cpp, thiscall;
// reads only the low word of its argument).
void __thiscall Rim_SetFrame_0012C593(CRim* rim, s16 frame);
PON_REF(0x0012C593, &Rim_SetFrame_0012C593);
// The RIM run-time object (rimRunTime.cpp; same class name as gameRimExeAI.cpp).
class RimRunTime_0030F7B4 {
public:
    void Fn_0012C635();           // runs the scripts queued on it (hypothesis)
    u8 Fn_0012CDF2(CRim* rim);    // stops a script it runs (hypothesis)
};
extern RimRunTime_0030F7B4 g_rimRunTime_0030F7B4;
PON_REF(0x0030F7B4, &g_rimRunTime_0030F7B4);
PON_REF(0x0012C635, &RimRunTime_0030F7B4::Fn_0012C635);
PON_REF(0x0012CDF2, &RimRunTime_0030F7B4::Fn_0012CDF2);
// Frames the script clock advances per update (also written by RIM GLOBAL's
// SetNIM) and the flag that makes the runner resynchronise to the frame it is
// at (set by SetNIM when it unpauses).
extern f32 g_rimFrameStep_002EECC4;
PON_REF(0x002EECC4, &g_rimFrameStep_002EECC4);
extern u8 g_rimResync_0030F778;
PON_REF(0x0030F778, &g_rimResync_0030F778);
// The NP3 sound engine (0x002EA6D8): stop and release a sound bank.
struct RimRunSound {
    void Stop_000CC357(s32 sound, s32 a2, s32 a3, s32 a4);
    void Release_000CC316(s32 sound);
};
extern RimRunSound* g_rimSound_002EA6D8;
PON_REF(0x002EA6D8, &g_rimSound_002EA6D8);
PON_REF(0x000CC357, &RimRunSound::Stop_000CC357);
PON_REF(0x000CC316, &RimRunSound::Release_000CC316);
// The folded empty function (0x00023ECD): a compiled-out debug draw of a sphere
// at the player.
void DebugDraw_00023ECD(s32 a, s32 b, const Vec3* pos, f32 radius, f32 c, f32 d, s32 e, s32 f, f32 g);
PON_REF(0x00023ECD, &DebugDraw_00023ECD);
// Folded SU_LinkList code (SU_LinkList.h).
template <> SULinkNode<CRim*>* SU_LinkList<CRim*>::FindValue(CRim* value, SULinkNode<CRim*>* after);  // 0x0003DF2D
template <> void SU_LinkList<CRim*>::Clear();                                                       // 0x0014A9F7
template <> void SU_LinkList<CRim*>::DeleteNode(SULinkNode<CRim*>* node);                           // 0x0014AA73
PON_REF(0x0003DF2D, &SU_LinkList<CRim*>::FindValue);
PON_REF(0x0014A9F7, &SU_LinkList<CRim*>::Clear);
PON_REF(0x0014AA73, &SU_LinkList<CRim*>::DeleteNode);

// ---- the RIM log -----------------------------------------------------------------------
// PON_TEST: args={0|0x40000100},int,int ret=void poke=0x40000100:0x00006425 poke=0x0030F77C:{0|0x40100000|0x40100000}
// PON_TEST: poke=0x40100124:{0|0x40200000} poke=0x4010010C:int poke=0x002EEC54:0x40900000 poke=0x40900004:int
PON_FUNC(0x0012B5F2) void RimLog_0012B5F2(const char* format, ...) {
    char text[0x400];
    if (format == NULL)
        return;
    va_list args;
    __builtin_va_start(args, format);
    vsprintf(text, format, args);
    CRim* rim = g_currentRim;
    if (rim != NULL && rim->header != NULL)
        RimTrace("(RIM %s, f: %d, gt: %d): %s\n", rim->header, (s32)rim->frame, g_gamePointers->m_004, text);
    else
        RimTrace("(RIM unknown): %s\n", text);
}

// PON_TEST: args={0|0x40000100},int,int ret=void poke=0x40000100:0x00006425
PON_FUNC(0x0012B661) void RimLogQuiet_0012B661(const char* format, ...) {
    char text[0x400];
    if (format == NULL)
        return;
    va_list args;
    __builtin_va_start(args, format);
    vsprintf(text, format, args);
}

// PON_TEST: args={0|0x40000100},int,int ret=void poke=0x40000100:0x00006425 poke=0x0030F77C:{0|0x40100000|0x40100000}
// PON_TEST: poke=0x40100124:{0|0x40200000} poke=0x4010010C:int
PON_FUNC(0x0012B688) void RimLogFrame_0012B688(const char* format, ...) {
    char text[0x400];
    char line[0x400];
    if (format == NULL)
        return;
    va_list args;
    __builtin_va_start(args, format);
    vsprintf(text, format, args);
    CRim* rim = g_currentRim;
    if (rim != NULL && rim->header != NULL)
        sprintf(line, "(RIM %s, frame %d): %s", rim->header, (s32)rim->frame, text);
    else
        sprintf(line, "(RIM unknown): %s", text);
}

// ---- test fixtures ---------------------------------------------------------------------
// The runner is `this` (0x4F000100) with the CRimExecute or CGameRimExecute
// vftable; its active list (+4) holds up to three scripts (nodes 0x40500000..,
// scripts 0x40510000..).
// PON_FIXTURE active: poke=0x4F000104:{0|0x40500000|0x40500000} poke=0x40500000:{0|0x40500100}
// PON_FIXTURE active: poke=0x40500100:{0|0x40500200} poke=0x40500200:0 poke=0x40500008:0x40510000
// PON_FIXTURE active: poke=0x40500108:0x40510100 poke=0x40500208:0x40510200

// ---- CGameRimExecute -------------------------------------------------------------------
// Advances the clock by the frame step and runs every active script once per
// whole frame crossed (CRimExecute::Run, called directly), then the run-time
// object's queue; a resynchronisation request stops the catch-up at the frame
// reached. A negative clock restarts at frame 0. Returns whether a frame was
// crossed.
// PON_TEST: conv=thiscall ret=bool seeds=256 use=active poke=0x4F000100:0x00283B3C
// PON_TEST: poke=0x002EECC4:{0|0x3F800000|0x40400000|0x3F000000|0xC1200000|0x40200000}
// PON_TEST: poke=0x4F000118:{0|0x3F800000|0x40A00000|0x3F4CCCCD} poke=0x4F00011C:{0|1|5|-1}
// PON_TEST: poke=0x0030F778:{0|0|1} poke=0x0030F77C:int
PON_FUNC(0x0012B6FD) bool CGameRimExecute::Update() {
    f32 time = g_rimFrameStep_002EECC4 + m_time;
    m_prevFrame = m_frame;
    m_time = time;
    m_frame = (s32)time;
    if (m_frame < 0) {
        m_prevFrame = -1;
        m_frame = 0;
    }
    bool ran = false;
    if (m_frame != m_prevFrame) {
        ran = true;
        for (s32 frame = m_prevFrame + 1; frame <= m_frame; frame++) {
            for (SULinkNode<CRim*>* node = m_active.m_head; node != NULL;) {
                CRim* rim = node->m_data;
                node = node->m_next;
                CRimExecute::Run(rim);
            }
            g_rimRunTime_0030F7B4.Fn_0012C635();
            if (g_rimResync_0030F778) {
                f32 t = (f32)frame;
                g_rimResync_0030F778 = 0;
                m_time = t;
                m_frame = (s32)t;
                break;
            }
        }
    }
    g_currentRim = NULL;
    return ran;
}

// Stops and releases the script's sound bank (header +0x78) before the base
// OnStop.
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x40000124:0x40100000 poke=0x40100078:{-1|5|0x1234}
// PON_TEST: poke=0x002EA6D8:0x40D00000
PON_FUNC(0x0012B799) void CGameRimExecute::OnStop(CRim* rimIn) {
    RimRun* rim = (RimRun*)rimIn;
    NP3_EnsureSoundEngine_00022E10();
    RimRunSound* sound = g_rimSound_002EA6D8;
    if (rim->header->soundBank != -1) {
        sound->Stop_000CC357(rim->header->soundBank, 0, 0, 0);
        sound->Release_000CC316(rim->header->soundBank);
        rim->header->soundBank = -1;
    }
    CRimExecute::OnStop(rimIn);
}

// ---- built-in commands -----------------------------------------------------------------
// WAIT: id 0x10 with CMD_BUILTIN.
// PON_TEST: conv=thiscall ret=bool poke=0x4F000100:{0x00100000|0x00200000|0x00110000|0} poke=0x4F000104:{0|4|0xFFFB|0xFFFF}
PON_FUNC(0x0012B7E7) bool __thiscall RimCmd_IsWait(RimCommand* cmd) {
    return cmd->id == 0x10 && (cmd->m_04 & CMD_BUILTIN);
}

// SKIPNEXTWAIT: id 0x20 with CMD_BUILTIN (sets RIM_SKIP_WAIT).
// PON_TEST: conv=thiscall ret=bool poke=0x4F000100:{0x00100000|0x00200000|0x00210000|0} poke=0x4F000104:{0|4|0xFFFB|0xFFFF}
PON_FUNC(0x0012B7FA) bool __thiscall RimCmd_IsSkipNextWait(RimCommand* cmd) {
    return cmd->id == 0x20 && (cmd->m_04 & CMD_BUILTIN);
}

// ---- CRimExecuteClass ------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x40000100:0x52454754 poke=0x40000104:0x00524547 execute=0x001FA1D0
PON_FUNC(0x0012B80D) CRimExecuteClass::CRimExecuteClass(const char* name) {
    strcpy(m_name, name);
    m_numFunctions = 0;
    m_functions = NULL;
}

// PON_TEST: conv=thiscall args={0|1|5|0x20|-1|0x7FFFFFFF} ret=int poke=0x4F000100:0x002A6B1C
// PON_TEST: poke=0x4F000104:{0|2|6|0x20} poke=0x4F000108:0x40100000 poke=0x40100004:{0|0x12A50C}
// PON_TEST: poke=0x40100014:{0|0x12AE57}
PON_FUNC(0x0012B833) RimHandler CRimExecuteClass::GetFunction(s32 id) {
    RimHandler handler = NULL;
    if (id < m_numFunctions) {
        handler = m_functions[id];
        if (handler == NULL)
            Trace(id);
    }
    return handler;
}

// PON_TEST: conv=thiscall ret=bool poke=0x4F000108:{0|0x40100000} poke=0x002EFB0C:0x7C100000
PON_FUNC(0x0012B854) bool CRimExecuteClass::FreeFunctions() {
    if (m_functions == NULL)
        return false;
    g_pfnFree(m_functions);
    m_functions = NULL;
    m_numFunctions = 0;
    return true;
}

// PON_TEST: conv=thiscall ret=bool poke=0x4F000104:{0|1|0x20|0x100} poke=0x002EFB00:0x7C100000
// PON_TEST: stub=0x7C100000:{0|0x40100000|0x40100000}
PON_FUNC(0x0012B876) bool CRimExecuteClass::AllocFunctions() {
    if (m_numFunctions == 0)
        return false;
    m_functions = (RimHandler*)g_pfnAlloc(m_numFunctions * 4, "RimExecuteAllocFunctions");
    if (m_functions == NULL)
        return false;
    memset(m_functions, 0, m_numFunctions * 4);
    return true;
}

// PON_TEST: conv=thiscall args={0|3|0x1F},int ret=bool poke=0x4F000108:0x40100000
PON_FUNC(0x0012B8B2) bool CRimExecuteClass::SetFunction(s32 id, RimHandler handler) {
    m_functions[id] = handler;
    return true;
}

// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x0012B8C5) void CRimExecuteClass::Trace(s32 opcode) {
    RimTrace("Missing OpCode %d in ExecuteClass %s\n", opcode, m_name);
}

// ---- CRimExecute -----------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0012B8DD) void CRimExecute::Init() {
    memset(m_classes, 0, sizeof(m_classes));
    m_classMask = 0xFFFFFFFF;
    m_frame = 0;
    m_prevFrame = -1;
    m_objects = NULL;
    m_time = 0.0f;
}

// Registers an executor under its execution class type: when it initialises,
// its handler table is allocated and filled.
// PON_TEST: conv=thiscall args={0|6|0x20},{0|0x40100000|0x40100000} ret=void poke=0x40100000:0x002A6B1C
// PON_TEST: stub=0x000A8D8C:{0|1|0x100|2}
PON_FUNC(0x0012B90D) void CRimExecute::Register(s32 id, CRimExecuteClass* executor) {
    m_classes[id] = executor;
    if (executor != NULL && executor->Initialise()) {
        executor->AllocFunctions();
        executor->RegisterFunctions();
    }
}

// Ends a frame: a waiting script stays on it (and runs it again), else the
// script moves to the next frame; then CheckEnd.
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000100:0x002A7464 poke=0x40000104:int poke=0x4000010C:int
PON_FUNC(0x0012B93B) void CRimExecute::NextFrame(CRim* rimIn) {
    RimRun* rim = (RimRun*)rimIn;
    u16 flags = rim->flags;
    if (flags & RIM_WAITING) {
        rim->executed = NULL;
        rim->flags = flags & ~RIM_WAITING;
    } else {
        Rim_SetFrame_0012C593(rimIn, rim->frame + 1);
    }
    CheckEnd(rimIn);
}

// Runs a command on every child track of a group (recursively); children of
// another type are reported, children without an object skipped. Returns the
// last handler's result (true without one).
// PON_FIXTURE grp: poke=0x40100114:{0|1|2|3} poke=0x40100124:0x40110000 poke=0x40110000:0x40120000
// PON_FIXTURE grp: poke=0x40110004:0x40120100 poke=0x40110008:0x40120200
// PON_FIXTURE grp: poke=0x40120014:{0|0|1} poke=0x40120024:0x40130000 poke=0x40130000:0x40140000
// PON_FIXTURE grp: poke=0x40140014:0 poke=0x4014001C:{0x00140000|0x00180000} poke=0x40140020:{0|0x40150000|1}
// PON_FIXTURE grp: poke=0x4012001C:{0x00140000|0x00180000|0x00140000} poke=0x40120020:{0|0x40150000|1|2|-1}
// PON_FIXTURE grp: poke=0x40120114:0 poke=0x4012011C:{0x00140000|0x01540000} poke=0x40120120:{0|0x40150100|3}
// PON_FIXTURE grp: poke=0x40120214:0 poke=0x4012021C:0x00140000 poke=0x40120220:{0x40150200|0}
// PON_FIXTURE grp: poke=0x4F000124:{0|0|0x40160000} poke=0x40160004:{0|0x40170000} poke=0x40160008:0x40170100
// PON_FIXTURE grp: poke=0x4016000C:0x40170200 poke=0x40200100:{6|5|6}
// PON_TEST: conv=thiscall args=0x7C100000,ptr,ptr,ptr ret=bool seeds=256 use=grp stub=0x7C100000:{0|1|0x100|2}
PON_FUNC(0x0012B97B) u8 CRimExecute::ExecuteGroup(RimHandler handler, RimContext* group, RimCommand* cmd,
                                                   RimParam* result) {
    u8 ok = true;
    for (s32 i = 0; i < group->numChildren; i++) {
        RimContext* child = Track_Child(group, i);
        if (child->numChildren != 0) {
            ok = ExecuteGroup(handler, child, cmd, result);
        } else if (Track_Type(child) != (s16)cmd->m_00) {
            RimLog_0012B5F2("RIM ERROR: no/wrong itemhandle for child track: %s\n", child);
        } else {
            void* object = Track_Object(m_objects, child);
            if (object != NULL)
                ok = Rim_CallHandler(handler, child, object, cmd, result);
        }
    }
    return ok;
}

// Executes one command for a track: through the executor of its execution
// class type, on the track's object (CMD_SELF), on every child of a group
// track (CMD_GROUP), or on the track's object when the track has the command's
// type (AI commands also run on any track while a camera actor is set).
// Built-in commands fail; disabled types succeed without running.
// PON_FIXTURE exe: poke=0x4F000100:0x002A7464 poke=0x40100100:{0x00060006|0x00070007|0x00200006|0x00060020}
// PON_FIXTURE exe: poke=0x40100104:{0|0x80|0x81|0x800|0x100|0x200|4|0x880} poke=0x4F000114:{-1|-1|0x40}
// PON_FIXTURE exe: poke=0x4F000140:{0|0x40300000|0x40300000} poke=0x4F000144:{0|0x40300000|0x40300000}
// PON_FIXTURE exe: stub=0x0012B833:{0|0x7C100000|0x7C100000} stub=0x7C100000:{0|1|0x100|2}
// PON_FIXTURE exe: poke=0x40000114:{0|0|2} poke=0x4000011C:{0x00140000|0x00180000|0x00100000}
// PON_FIXTURE exe: poke=0x40000120:{0|0x40150000|3|-1} poke=0x4F000124:{0|0x40160000} poke=0x40160000:0x40170000
// PON_FIXTURE exe: poke=0x4016000C:0x40170300 poke=0x0030F7C0:{0|0x40180000} poke=0x002EEC54:0x40900000
// PON_FIXTURE exe: poke=0x40900144:0x40A00000
// PON_TEST: conv=thiscall args=ptr,ptr,{0|0x40200100} ret=bool seeds=512 use=exe
PON_FUNC(0x0012BA19) u8 CRimExecute::Execute(RimContext* track, RimCommand* cmd, RimParam* result) {
    if (cmd->m_04 & CMD_BREAK)
        DebugBreak();
    u16 flags = cmd->m_04;
    if (flags & CMD_BUILTIN)
        return false;
    if (flags & CMD_DRAW) {
        RimActor* player = (RimActor*)g_gamePointers->playerActor;
        DebugDraw_00023ECD(1, 0, &player->pos, 100.0f, 0.0f, 0.0f, 0, 0, 5.0f);
    }
    s32 type = (s16)cmd->m_00;
    if (!(m_classMask & (1 << type)))
        return true;
    CRimExecuteClass* executor = m_classes[type];
    if (executor == NULL) {
        if (result != NULL) {
            result->type = 0;
            result->i = 0;
        }
        RimTrace("ERROR! No Execute Class for type %d\n", (s16)cmd->m_00);
        return false;
    }
    RimHandler handler = executor->GetFunction(cmd->id);
    if (handler == NULL) {
        RimTrace("RIMWARNING: missing function in %s, opcode %d\n", executor->m_name, cmd->id);
        return false;
    }
    flags = cmd->m_04;
    if (flags & CMD_SELF)
        return Rim_CallHandler(handler, track, Track_Object(m_objects, track), cmd, result);
    if (track->numChildren != 0 && (flags & CMD_GROUP) && !(cmd->m_04 & CMD_SINGLE))
        return ExecuteGroup(handler, track, cmd, result);
    if (Track_Type(track) != (s16)cmd->m_00 && !(g_cameraActor_0030F7C0 != NULL && cmd->m_00 == 7)) {
        RimLog_0012B5F2("RIM ERROR: No/wrong itemhandle for: %s\n", track);
        return false;
    }
    return Rim_CallHandler(handler, track, Track_Object(m_objects, track), cmd, result);
}

// WAIT: the script waits unless "skip next wait" was set (cleared with it).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void poke=0x40000104:int
PON_FUNC(0x0012BBA4) void CRimExecute::Wait(CRim* rimIn, RimFrame*) {
    RimRun* rim = (RimRun*)rimIn;
    u16 flags = rim->flags;
    if (flags & RIM_SKIP_WAIT)
        flags &= ~(RIM_SKIP_WAIT | RIM_WAITING);
    else
        flags |= RIM_WAITING;
    rim->flags = flags;
}

// IF conditions: `result op value` (0 ==, 1 <, 2 >, 3 <=, 4 >=, 5 !=; others
// false), integers or floats (NaN: only != is true).
// PON_TEST: args=ptr,ptr,{0|1|2|3|4|5|6|-1} ret=bool seeds=256 poke=0x40000100:{0|1|-1|5|0x80000000}
// PON_TEST: poke=0x40100100:{0|1|-1|5|0x80000000}
PON_FUNC(0x0012BBC1) bool Rim_CompareInt(const s32* value, const s32* result, s32 op) {
    switch (op) {
    case 0:
        return *result == *value;
    case 1:
        return *result < *value;
    case 2:
        return *result > *value;
    case 3:
        return *result <= *value;
    case 4:
        return *result >= *value;
    case 5:
        return *result != *value;
    }
    return false;
}

// PON_TEST: args=ptr,ptr,{0|1|2|3|4|5|6|-1} ret=bool seeds=512
// PON_TEST: poke=0x40000100:{0|0x3F800000|0xBF800000|0x7FC00000|0x80000000|0x3F800001}
// PON_TEST: poke=0x40100100:{0|0x3F800000|0xBF800000|0x7FC00000|0x80000000|0x3F800001}
PON_FUNC(0x0012BC47) bool Rim_CompareFloat(const f32* value, const f32* result, s32 op) {
    switch (op) {
    case 0:
        return *result == *value;
    case 1:
        return *result < *value;
    case 2:
        return *result > *value;
    case 3:
        return *result <= *value;
    case 4:
        return *result >= *value;
    case 5:
        return *result != *value;
    }
    return false;
}

// SU_LinkList<CRim*> node allocation (line 333 of SU_LinkList.h, included from
// SG's directory).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr stub=0x00046D5B:{0x40300000|0x40300100}
template <> PON_FUNC(0x0012BCCE) SULinkNode<CRim*>* SU_LinkList<CRim*>::NewNode(Node* prev, Node* next, const char* name) {
    return NewNodeBody(prev, next, name);
}

// Stops every active script (OnStop), empties the list and frees the
// handler tables of the executors that initialise (their slots are cleared;
// the executors are not deleted). SX2Game.cpp calls it on level unload.
// PON_TEST: conv=thiscall ret=void seeds=128 use=active poke=0x4F000100:0x00283B3C
// PON_TEST: poke=0x4F000128:{0|0x40300000} poke=0x4F00012C:0 poke=0x4F000130:0 poke=0x4F000134:0
// PON_TEST: poke=0x4F000138:0 poke=0x4F00013C:0 poke=0x4F000140:{0|0x40300100} poke=0x4F000144:0
// PON_TEST: poke=0x4F000148:0 poke=0x4F00014C:0 poke=0x4F000150:0 poke=0x4F000154:0 poke=0x4F000158:0
// PON_TEST: poke=0x4F00015C:0 poke=0x4F000160:0 poke=0x4F000164:0 poke=0x4F000168:0 poke=0x4F00016C:0
// PON_TEST: poke=0x4F000170:0 poke=0x4F000174:0 poke=0x4F000178:0 poke=0x4F00017C:0 poke=0x4F000180:0
// PON_TEST: poke=0x4F000184:0 poke=0x4F000188:0 poke=0x4F00018C:0 poke=0x4F000190:0 poke=0x4F000194:0
// PON_TEST: poke=0x4F000198:0 poke=0x4F00019C:0 poke=0x4F0001A0:0 poke=0x4F0001A4:0
// PON_TEST: poke=0x4F0001A8:{0|0x40300200}
// PON_TEST: poke=0x40300000:0x002A6B1C poke=0x40300100:0x002A6B1C poke=0x40300200:0x002A6B1C
// PON_TEST: stub=0x000A8D8C:{0|1|0x100|2}
PON_FUNC(0x0012BCF9) void CRimExecute::Fn_0012BCF9() {
    for (SULinkNode<CRim*>* node = m_active.m_head; node != NULL;) {
        CRim* rim = node->m_data;
        node = node->m_next;
        OnStop(rim);
    }
    m_active.Clear();
    for (s32 i = 0; i < 0x21; i++) {
        if (m_classes[i] != NULL && m_classes[i]->Initialise()) {
            m_classes[i]->FreeFunctions();
            m_classes[i] = NULL;
        }
    }
}

// Runs every active script (virtual Run).
// PON_TEST: conv=thiscall ret=bool use=active poke=0x4F000100:0x002A7464 poke=0x0030F77C:int
PON_FUNC(0x0012BD47) bool CRimExecute::Update() {
    for (SULinkNode<CRim*>* node = m_active.m_head; node != NULL;) {
        CRim* rim = node->m_data;
        node = node->m_next;
        Run(rim);
    }
    g_currentRim = NULL;
    return true;
}

// Compares a handler result (type 0 / 1 integer, 2 float) with an IF value.
// PON_TEST: args={0|1|2|3|-1},{0|1|5},ptr,ptr ret=bool seeds=128 execute=0x0012BBC1,0x0012BC47
// PON_TEST: poke=0x40200100:{0|1|0x3F800000} poke=0x40300104:{0|1|0x3F800000}
PON_FUNC(0x0012BD6D) u8 Rim_CompareParam(s32 type, s32 op, const void* value, RimParam* result) {
    switch (type) {
    case 0:
    case 1:
        return Rim_CompareInt((const s32*)value, &result->i, op);
    case 2:
        return Rim_CompareFloat((const f32*)value, &result->f, op);
    }
    return false;
}

// An IF condition on a group track: true as soon as one child track of the
// command's type (with an object) gives a result that compares true; children
// of a matching child are searched too. The handler is looked up when none is
// given. Returns the last result otherwise.
// PON_FIXTURE cgrp: poke=0x40200100:{0x00010006|0x00010007|0x00010021}
// PON_TEST: conv=thiscall args={0|0x7C100000|0x7C100000},ptr,ptr,ptr,int,int,ptr ret=bool seeds=512 use=grp use=cgrp
// PON_TEST: poke=0x4F000114:{-1|-1|0x80} poke=0x4F000140:{0|0x40300000|0x40300000} poke=0x40300000:0x002A6B1C
// PON_TEST: stub=0x0012B833:{0|0x7C100000|0x7C100000} stub=0x7C100000:{0|1|0x100|2} stub=0x0012BD6D:{0|1|0x100|2}
PON_FUNC(0x0012BDAD) u8 CRimExecute::ExecuteCondGroup(RimHandler handler, RimContext* group, RimCommand* cmd,
                                                       RimParam* result, s32 type, s32 op, const void* value) {
    if (handler == NULL) {
        s32 t = (s16)cmd->m_00;
        if (!(m_classMask & (1 << t)))
            return false;
        CRimExecuteClass* executor = m_classes[t];
        if (executor == NULL) {
            RimTrace("RIMWARNING: missing execute class %d\n", t);
            return false;
        }
        handler = executor->GetFunction(cmd->id);
        if (handler == NULL) {
            RimTrace("RIMWARNING: missing function in %s, opcode %d\n", executor->m_name, cmd->id);
            return false;
        }
    }
    u8 ok = false;
    for (s32 i = 0; i < group->numChildren; i++) {
        RimContext* child = Track_Child(group, i);
        if (Track_Type(child) != (s16)cmd->m_00)
            continue;
        if (child->m_20 != 0) {
            ok = Rim_CallHandler(handler, child, Track_Object(m_objects, child), cmd, result);
            if (ok) {
                ok = Rim_CompareParam(type, op, value, result);
                if (ok)
                    return ok;
            }
        }
        if (child->numChildren != 0)
            ok = ExecuteCondGroup(handler, child, cmd, result, type, op, value);
    }
    return ok;
}

// SU_LinkList<CRim*> append by value ("ActiveRims").
// PON_TEST: conv=thiscall args=int,ptr ret=ptr poke=0x4F000104:{0|0x40500000} stub=0x0012BCCE:{0x40300000|0x40300100}
template <> PON_FUNC(0x0012BEBD) SULinkNode<CRim*>* SU_LinkList<CRim*>::AddTailValue(CRim* value, const char* name) {
    return AddTailValueBody(value, name);
}

// SU_LinkList::Remove, shared by identical-code folding with the other
// instances (MoviePlayer.cpp, ...): unlinks the node and deletes it.
// PON_TEST: conv=thiscall args={0x40500000|0x40500100|0x40500200} ret=void poke=0x4F000100:{0x40500000|0x40500100}
// PON_TEST: poke=0x4F000104:{0x40500200|0x40500100} poke=0x40500000:0x40500100 poke=0x40500004:0x40600000
// PON_TEST: poke=0x40500100:0x40500200 poke=0x40500104:0x40500000 poke=0x40500200:0x40600100
// PON_TEST: poke=0x40500204:0x40500100
template <> PON_FUNC(0x0012BEE9) void SU_LinkList<CRim*>::Remove(Node* node) {
    RemoveBody(node);
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0012BF1E) CRimExecute::CRimExecute() {
    Init();
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0012BF3E) CRimExecute::~CRimExecute() {
    Fn_0012BCF9();
}

// Adds a script to the active list unless it is there already (false) or it
// does not restart (RIM_NO_RESTART: true without adding).
// PON_TEST: conv=thiscall args=ptr ret=bool poke=0x40000104:{0|4|0xFFFB|0xFFFF} stub=0x0003DF2D:{0|0x40500000}
PON_FUNC(0x0012BF73) bool CRimExecute::Start(CRim* rim) {
    if (((RimRun*)rim)->flags & RIM_NO_RESTART)
        return true;
    if (m_active.FindValue(rim, NULL) != NULL)
        return false;
    m_active.AddTailValue(rim, "ActiveRims");
    return true;
}

// Stops an active script (OnStop, removed from the list); others are passed
// to the run-time object.
// PON_TEST: conv=thiscall args=ptr ret=bool poke=0x4F000100:0x00283B3C stub=0x0003DF2D:{0|0x40500000}
// PON_TEST: stub=0x0012CDF2:{0|1|0x100|2}
PON_FUNC(0x0012BFAC) bool CRimExecute::Stop(CRim* rim) {
    SULinkNode<CRim*>* node = m_active.FindValue(rim, NULL);
    if (node == NULL)
        return g_rimRunTime_0030F7B4.Fn_0012CDF2(rim) != 0;
    OnStop(rim);
    m_active.Remove(node);
    return true;
}

// PON_TEST: conv=thiscall args={0|0x40000100} ret=bool stub=0x0003DF2D:{0|0x40500000}
PON_FUNC(0x0012BFF3) bool CRimExecute::IsActive(CRim* rim) {
    if (rim == NULL)
        return false;
    return m_active.FindValue(rim, NULL) != NULL;
}

// A script past its last frame loops (OnLoop, back to frame 0) or stops; a
// script asked to stop is rewound (unless paused) and stopped.
// PON_TEST: conv=thiscall args=ptr ret=bool seeds=256 poke=0x4F000100:0x00283B3C
// PON_TEST: poke=0x40000104:{0|1|0x10|0x11|0x00050000|0x00050001|0x00050011|0xFFFF0001}
// PON_TEST: poke=0x4000010C:{0|5|6|-1|0x7FFF} poke=0x40000110:{0|0x00020000|0x00FD0000} stub=0x0012BFAC:{0|1|0x100}
PON_FUNC(0x0012C014) bool CRimExecute::CheckEnd(CRim* rimIn) {
    RimRun* rim = (RimRun*)rimIn;
    if (rim->frame > (s32)rim->lastFrame) {
        if (!(rim->flags & RIM_LOOP))
            return Stop(rimIn);
        OnLoop(rimIn);
        rim->prevFrame = -1;
        rim->frame = 0;
        rim->time = 0.0f;
        rim->executed = NULL;
        rim->frameIndex = 0;
    }
    if (rim->flags & RIM_STOP) {
        if (!(rim->flags12 & 2)) {
            rim->prevFrame = -1;
            rim->frame = 0;
            rim->frameIndex = 0;
            rim->executed = NULL;
        }
        return Stop(rimIn);
    }
    return false;
}

// "cmds": the frame 0x40100100 (frame number, up to six commands at
// 0x40700000, 16 bytes each) of the script 0x40000100; the commands' types /
// ids (WAIT 0x10, SKIPNEXTWAIT 0x20), flags, parameters (0x40780000: the IF's
// type, op, value, then / else / end targets) and tracks (0x40800000: a group
// of two, or 0x40800100 muted or not). The predicates run for real (WAIT in
// ExecuteIf's test only: stubbed, a WAIT does not stop the frame by itself);
// the nested IF commands (parameters 0x40790000) only jump forwards, as
// ExecuteIf's recursive calls run for real.
// PON_FIXTURE cmds: poke=0x4F000100:0x002A7464 poke=0x40000104:{0|0|2|8|0x0A}
// PON_FIXTURE cmds: poke=0x40100100:{0x00060005|0x00040002|0x00010001|0x00000007|0x00060000}
// PON_FIXTURE cmds: poke=0x40100104:0x40700000 execute=0x0012B7E7,0x0012B7FA
// PON_FIXTURE cmds: poke=0x40700000:{0x00050007|0x00100006|0x00200006|0x00050006}
// PON_FIXTURE cmds: poke=0x40700004:{0|8|0x2000|0x2008|0x4|0x104|0x208|0x408}
// PON_FIXTURE cmds: poke=0x40700010:{0x00050007|0x00100006|0x00200006|0x00050006}
// PON_FIXTURE cmds: poke=0x40700014:{0x10|0x90|0x18|0x4000|0x4|0x104|0x40|0}
// PON_FIXTURE cmds: poke=0x40700020:{0x00050007|0x00100006|0x00200006|0x00050006}
// PON_FIXTURE cmds: poke=0x40700024:{0x10|0x50|0x4010|0x4|0x2000|8|0x40|0}
// PON_FIXTURE cmds: poke=0x40700030:{0x00050007|0x00100006|0x00200006|0x00050006}
// PON_FIXTURE cmds: poke=0x40700034:{0|0x4000|0x4|0x104|0x40|8|0x10}
// PON_FIXTURE cmds: poke=0x40700040:{0x00050007|0x00100006|0x00200006} poke=0x40700044:{0|0x4|0x40|0x4000}
// PON_FIXTURE cmds: poke=0x40700050:{0x00050007|0x00100006|0x00200006} poke=0x40700054:{0|0x4|0x40} poke=0x40700064:0
// PON_FIXTURE cmds: poke=0x40700008:0x40780000 poke=0x40700018:0x40790000 poke=0x40700028:0x40790000
// PON_FIXTURE cmds: poke=0x40700038:0x40790000 poke=0x40700048:0x40790000 poke=0x40700058:0x40790000
// PON_FIXTURE cmds: poke=0x40790004:{0|1|2} poke=0x4079000C:{0|4} poke=0x40790014:1
// PON_FIXTURE cmds: poke=0x4079001C:{0|0x40700040|0x40700050} poke=0x40790024:{0|0x40700050|0x40700040}
// PON_FIXTURE cmds: poke=0x4079002C:0x40700060
// PON_FIXTURE cmds: poke=0x4070000C:{0x40800000|0x40800100} poke=0x4070001C:{0x40800000|0x40800100}
// PON_FIXTURE cmds: poke=0x4070002C:{0x40800000|0x40800100} poke=0x4070003C:{0x40800000|0x40800100}
// PON_FIXTURE cmds: poke=0x4070004C:0x40800100 poke=0x4070005C:0x40800000
// PON_FIXTURE cmds: poke=0x40780004:{0|1|2} poke=0x4078000C:{0|1|5} poke=0x40780014:{0|1}
// PON_FIXTURE cmds: poke=0x4078001C:{0|0x40700020|0x40700030|0x40700020}
// PON_FIXTURE cmds: poke=0x40780024:{0|0x40700030|0x40700040|0x40700010}
// PON_FIXTURE cmds: poke=0x4078002C:{0|0x40700050|0x40700060|0}
// PON_FIXTURE cmds: poke=0x40800014:{0|2|0x00010002|2} poke=0x40800024:0x40810000 poke=0x40810000:0x40820000
// PON_FIXTURE cmds: poke=0x40810004:0x40820100 poke=0x40800114:{0|0x00010000|0|1}
// PON_FIXTURE cmds: poke=0x40800124:0x40810000 stub=0x0012BA19:{0|1|0x100|2}

// An IF chain: the conditions after the IF command (CMD_CONDITION; a nested
// CMD_IF starts a new condition set) run until one is true (CMD_FALSE: never;
// CMD_DRAW on the condition set: the first decides), then the commands from the
// "then" target (params[3]) or else the "else" target (params[4]) run up to the
// end (params[5], else the frame's end), a CMD_BLOCK_END command or a WAIT that
// waits. Returns the end.
// PON_TEST: conv=thiscall args=ptr,ptr,0x40700000,{0|0x40800000} ret=int seeds=1024 use=cmds execute=0x0012BBA4
// PON_TEST: stub=0x0012BDAD:{0|1|0x100|2} stub=0x0012BD6D:{0|1|0x100|2}
PON_FUNC(0x0012C07F) RimCommand* CRimExecute::ExecuteIf(CRim* rimIn, RimFrame* frame, RimCommand* ifCmd,
                                                       RimContext* track) {
    RimRun* rim = (RimRun*)rimIn;
    RimCommand* target = (RimCommand*)ifCmd->params[4].i;
    RimRunResult result;
    RimCommand* cond = ifCmd;
    RimCommand* cmd = ifCmd + 1;
    while (cmd->m_04 & CMD_CONDITION) {
        cmd->m_04 |= CMD_DONE;
        u16 flags = cmd->m_04;
        if (flags & CMD_IF) {
            cond = cmd;
            cmd++;
            continue;
        }
        RimContext* t = track != NULL ? track : Cmd_Track(cmd);
        RimParam* params = cond->params;
        s32 type = params[0].i;
        s32 op = params[1].i;
        const void* value = &params[2].i;
        u8 ok = 0;
        if (t->numChildren != 0 && (flags & CMD_GROUP))
            ok = ExecuteCondGroup(NULL, t, cmd, &result, type, op, value);
        else if (Execute(t, cmd, &result))
            ok = Rim_CompareParam(type, op, value, &result);
        u16 condFlags = cond->m_04;
        cmd++;
        if (condFlags & CMD_DRAW)
            goto chosen;
        if (condFlags & CMD_FALSE)
            ok = 0;
        if (ok)
            goto chosen;
    }
    goto run;
chosen:
    target = (RimCommand*)ifCmd->params[3].i;
run:
    RimCommand* end = (RimCommand*)ifCmd->params[5].i;
    if (end == NULL)
        end = frame->commands + frame->numCommands;
    for (RimCommand* c = target; c != NULL;) {
        if (c >= end || (rim->flags & RIM_WAITING))
            break;
        c->m_04 |= CMD_DONE;
        u16 flags = c->m_04;
        if (flags & CMD_IF) {
            c = ExecuteIf(rimIn, frame, c, track);
            continue;
        }
        if (RimCmd_IsWait(c)) {
            if (flags & CMD_BREAK)
                DebugBreak();
            u32 skip = rim->flags & RIM_SKIP_WAIT;
            Wait(rimIn, frame);
            c++;
            if (skip == 0)
                break;
            continue;
        }
        if (RimCmd_IsSkipNextWait(c)) {
            if (flags & CMD_BREAK)
                DebugBreak();
            rim->flags |= RIM_SKIP_WAIT;
        } else {
            Execute(track != NULL ? track : Cmd_Track(c), c, NULL);
        }
        if (c->m_04 & CMD_BLOCK_END)
            break;
        c++;
    }
    return end;
}

// Executes a frame's commands until a WAIT waits: skips muted tracks, runs
// CMD_BLOCK blocks once per child of the group track, IF chains, WAIT /
// SKIPNEXTWAIT and other commands (on `track` when given).
// PON_TEST: conv=thiscall args=ptr,ptr,{0|0x40800000} ret=bool seeds=1024 use=cmds
// PON_TEST: stub=0x0012C07F:{0|0x40700040|0x40700060}
PON_FUNC(0x0012C272) bool CRimExecute::ExecuteCommands(CRim* rimIn, RimFrame* frame, RimContext* track) {
    RimRun* rim = (RimRun*)rimIn;
    RimCommand* cmd = frame->commands;
    RimCommand* end = cmd + frame->numCommands;
    while (cmd < end) {
        if (rim->flags & RIM_WAITING)
            break;
        if (((u8*)Cmd_Track(cmd))[0x16] & 1) {
            cmd++;
            continue;
        }
        cmd->m_04 |= CMD_DONE;
        u16 flags = cmd->m_04;
        if ((flags & CMD_BLOCK) && track == NULL) {
            RimRunBlock block;
            block.frame = frame->frame;
            block.numCommands = 0;
            block.commands = cmd;
            for (RimCommand* c = cmd; c < end; c++) {
                block.numCommands++;
                if (c->m_04 & CMD_BLOCK_LAST)
                    break;
            }
            RimContext* group = Cmd_Track(cmd);
            for (s32 i = 0; i < group->numChildren; i++) {
                ExecuteCommands(rimIn, &block, Track_Child(group, i));
                if (rim->flags & RIM_WAITING)
                    break;
            }
            block.commands = NULL;
            cmd += block.numCommands;
            continue;
        }
        if (flags & CMD_IF) {
            cmd = ExecuteIf(rimIn, frame, cmd, track);
            if (cmd == NULL)
                break;
            continue;
        }
        if (RimCmd_IsWait(cmd)) {
            if (cmd->m_04 & CMD_BREAK)
                DebugBreak();
            u32 skip = rim->flags & RIM_SKIP_WAIT;
            Wait(rimIn, frame);
            cmd++;
            if (skip == 0)
                break;
            continue;
        }
        if (RimCmd_IsSkipNextWait(cmd)) {
            if (cmd->m_04 & CMD_BREAK)
                DebugBreak();
            rim->flags |= RIM_SKIP_WAIT;
        } else {
            Execute(track != NULL ? track : Cmd_Track(cmd), cmd, NULL);
        }
        cmd++;
    }
    return true;
}

// Runs the script's current frame record once (the frame record is searched
// again when the frame went backwards), then NextFrame. While it runs, the
// script is g_currentRim and, with RIM_OBJECTS, its header's object table is
// the runner's.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=1024 poke=0x4F000100:0x002A7464
// PON_TEST: poke=0x40000104:{0|2|0x400|0x402|0x404} poke=0x40000124:{0|0x40610000} poke=0x40610074:{0|0x40620000}
// PON_TEST: poke=0x4000010C:{0x00050003|0x00030005|0x00020002|0x00000007|0x00040001|0xFFFF0000|0x00060007|0x00080007}
// PON_TEST: poke=0x40000110:{0|1|2|3|5|0xFFFF} poke=0x40000114:{0x00030000|0x00010000|0x00040000|0|0x00050000}
// PON_TEST: poke=0x4000011C:0x40600000 poke=0x40000120:{0|0x40600008|0x40600000|0x40600010}
// PON_TEST: poke=0x40600000:{0|1} poke=0x40600008:{2|3} poke=0x40600010:{4|5} poke=0x40600018:{6|8}
// PON_TEST: poke=0x40600020:0x7FFF
PON_FUNC(0x0012C41B) void CRimExecute::Run(CRim* rimIn) {
    RimRun* rim = (RimRun*)rimIn;
    g_currentRim = rimIn;
    m_objects = NULL;
    if ((rim->flags & RIM_OBJECTS) && rim->header != NULL)
        m_objects = rim->header->objects;
    u16 flags = rim->flags;
    if (!(flags & RIM_WAITING))
        rim->flags = flags & ~RIM_WAITING;
    if (rim->frameIndex >= (s32)rim->numFrames)
        rim->frameIndex = rim->numFrames - 1;
    s16 frame = rim->frame;
    if (frame < rim->prevFrame) {
        RimFrame* fr = rim->frames;
        s32 index = 0;
        if (frame >= (s32)fr->frame && rim->numFrames - 1 > 0) {
            do {
                if (frame >= (s32)fr[0].frame && frame < (s32)fr[1].frame)
                    break;
                index++;
                fr++;
            } while ((s32)(u16)index < rim->numFrames - 1);
        }
        rim->prevFrame = frame;
        rim->frameIndex = (s16)index;
    }
    RimFrame* current = &rim->frames[rim->frameIndex];
    if (frame >= (s32)current->frame && rim->executed != current) {
        rim->executed = current;
        ExecuteCommands(rimIn, current, NULL);
        if (rim->flags & RIM_WAITING)
            rim->executed = NULL;
        else if (rim->frameIndex < (s32)rim->numFrames)
            rim->frameIndex = rim->frameIndex + 1;
    }
    NextFrame(rimIn);
    m_objects = NULL;
}
